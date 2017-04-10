/*
 * Copyright (c) 2017 Intel Corporation.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License version
 * 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * Based on Intel IPU4 driver.
 *
 */

#include <linux/delay.h>
#include <linux/interrupt.h>
#include <linux/module.h>
#include <linux/pm_runtime.h>
#include <media/videobuf2-dma-sg.h>

#include "ipu3-mem2mem2.h"
#include "ipu3-css.h"
#include "ipu3-dmamap.h"
#include "ipu3-mmu.h"

#define IMGU_NAME			"ipu3-imgu"
#define IMGU_PCI_ID			0x1919
#define IMGU_PCI_BAR			0
#define IMGU_DMA_MASK			DMA_BIT_MASK(39)
#define IMGU_MAX_QUEUE_DEPTH		(2 + 2)

/*
 * The semantics of the driver is that whenever there is a buffer available in
 * master queue, the driver queues a buffer also to all other active nodes.
 * If user space hasn't provided a buffer to all other video nodes first,
 * the driver gets an internal dummy buffer and queues it.
 */
#define IMGU_QUEUE_MASTER		IPU3_CSS_QUEUE_IN

#define IMGU_NODE_IN			0 /* Input RAW image */
#define IMGU_NODE_PARAMS		1 /* Input parameters */
#define IMGU_NODE_OUT			2 /* Main output for still or video */
#define IMGU_NODE_VF			3 /* Preview */
#define IMGU_NODE_PV			4 /* Postview for still capture */
#define IMGU_NODE_STAT_3A		5 /* 3A statistics */
#define IMGU_NODE_STAT_DVS		6 /* DVS statistics */
#define IMGU_NODE_STAT_LACE		7 /* Lace statistics */
#define IMGU_NODE_NUM			8

struct imgu_buffer {
	struct ipu3_mem2mem2_buffer m2m2_buf;	/* Must be the first field */
	struct ipu3_css_buffer css_buf;
};

/*
 * imgu_device -- ImgU SkyCam device
 * This struct associates PCI device interface with other function
 * groups like mem2mem2 device and css driver.
 */
struct imgu_device {
	struct pci_dev *pci_dev;
	void __iomem *base;

	/* Internally enabled queues */
	struct {
		size_t dummybuf_size;
		void *dummybuf_vaddr;
		dma_addr_t dummybuf_daddr;
		struct ipu3_css_buffer dummybufs[IMGU_MAX_QUEUE_DEPTH];
	} queues[IPU3_CSS_QUEUES];
	struct ipu3_mem2mem2_node mem2mem2_nodes[IMGU_NODE_NUM];
	bool queue_enabled[IMGU_NODE_NUM];

	/* Delegate v4l2 support to mem2mem2 */
	struct ipu3_mem2mem2_device mem2mem2;
	/* To use BAR */
	struct ipu3_mmu mmu;
	/* Mostly hw specific */
	struct ipu3_css css;
	struct mutex lock; /* To protect buffer list - coarse-grained */
	struct {
		struct v4l2_rect eff;
		struct v4l2_rect bds;
	} rect;
};

struct imgu_node_mapping {
	int css_queue;
	const char *name;
};

static struct imgu_node_mapping const imgu_node_map[IMGU_NODE_NUM] = {
	[IMGU_NODE_IN] = {IPU3_CSS_QUEUE_IN, "input"},
	[IMGU_NODE_PARAMS] = {IPU3_CSS_QUEUE_PARAMS, "parameters"},
	[IMGU_NODE_OUT] = {IPU3_CSS_QUEUE_OUT, "output"},
	[IMGU_NODE_VF] = {IPU3_CSS_QUEUE_VF, "vf"},
	[IMGU_NODE_PV] = {IPU3_CSS_QUEUE_VF, "pv"},
	[IMGU_NODE_STAT_3A] = {IPU3_CSS_QUEUE_STAT_3A, "3a stat"},
	[IMGU_NODE_STAT_DVS] = {IPU3_CSS_QUEUE_STAT_DVS, "dvs stat"},
	[IMGU_NODE_STAT_LACE] = {IPU3_CSS_QUEUE_STAT_LACE, "lace stat"},
};

static int imgu_map_node(struct imgu_device *imgu, int css_queue)
{
	int i;

	if (css_queue == IPU3_CSS_QUEUE_VF)
		return (imgu->css.pipe_id == IPU3_CSS_PIPE_ID_VIDEO) ?
			IMGU_NODE_VF : IMGU_NODE_PV;

	for (i = 0; i < IMGU_NODE_NUM; i++)
		if (imgu_node_map[i].css_queue == css_queue)
			return i;

	return -EINVAL;
}

/**************** Dummy buffers ****************/

static void imgu_dummybufs_cleanup(struct imgu_device *imgu)
{
	int q;

	for (q = 0; q < IPU3_CSS_QUEUES; q++) {
		if (imgu->queues[q].dummybuf_vaddr)
			dma_free_coherent(imgu->mmu.dev,
					  imgu->queues[q].dummybuf_size,
					  imgu->queues[q].dummybuf_vaddr,
					  imgu->queues[q].dummybuf_daddr);
		imgu->queues[q].dummybuf_vaddr = NULL;
	}
}

static int imgu_dummybufs_init(struct imgu_device *imgu)
{
	int q, b, node;

	/* Allocate a dummy buffer for each queue where buffer is optional */
	for (q = 0; q < IPU3_CSS_QUEUES; q++) {
		node = imgu_map_node(imgu, q);
		if (!imgu->queue_enabled[node] || q == IMGU_QUEUE_MASTER) {
			/*
			 * Do not enable dummy buffers for master queue,
			 * always require that real buffers from user are
			 * available.
			 */
			imgu->queues[q].dummybuf_vaddr = NULL;
			continue;
		}
		if (!imgu->mem2mem2.nodes[IMGU_NODE_VF].enabled &&
			!imgu->mem2mem2.nodes[IMGU_NODE_PV].enabled &&
			q == IPU3_CSS_QUEUE_VF) {
			/*
			 * Do not enable dummy buffers for VF/PV if it is not
			 * requested by the user.
			 */
			imgu->queues[q].dummybuf_vaddr = NULL;
			continue;
		}

		imgu->queues[q].dummybuf_size =
		    imgu->mem2mem2.nodes[node].vdev_fmt.fmt.pix.sizeimage;
		imgu->queues[q].dummybuf_vaddr =
		    dma_alloc_coherent(imgu->mmu.dev,
				       imgu->queues[q].dummybuf_size,
				       &imgu->queues[q].dummybuf_daddr,
				       GFP_KERNEL);
		if (!imgu->queues[q].dummybuf_vaddr) {
			imgu_dummybufs_cleanup(imgu);
			return -ENOMEM;
		}

		for (b = 0; b < IMGU_MAX_QUEUE_DEPTH; b++)
			ipu3_css_buf_init(&imgu->queues[q].dummybufs[b], q,
					  imgu->queues[q].dummybuf_daddr);
	}

	return 0;
}

/* May be called from atomic context */
static struct ipu3_css_buffer *imgu_dummybufs_get(struct imgu_device *imgu,
						  int queue)
{
	int b;

	/* dummybufs are not allocated for master q */
	if (queue == IPU3_CSS_QUEUE_IN)
		return NULL;

	/* dummybuf is NULL, it should not be allocated here */
	if (WARN_ON(!imgu->queues[queue].dummybuf_vaddr))
		return NULL;

	for (b = 0; b < IMGU_MAX_QUEUE_DEPTH; b++)
		if (ipu3_css_buf_state(&imgu->queues[queue].dummybufs[b]) !=
		    IPU3_CSS_BUFFER_QUEUED)
			break;

	if (b >= IMGU_MAX_QUEUE_DEPTH)
		return NULL;

	ipu3_css_buf_init(&imgu->queues[queue].dummybufs[b], queue,
			  imgu->queues[queue].dummybuf_daddr);

	return &imgu->queues[queue].dummybufs[b];
}

/* Check if given buffer is a dummy buffer */
static bool imgu_dummybufs_check(struct imgu_device *imgu,
				 struct ipu3_css_buffer *buf)
{
	int q = buf->queue;
	int b;

	for (b = 0; b < IMGU_MAX_QUEUE_DEPTH; b++)
		if (buf == &imgu->queues[q].dummybufs[b])
			break;

	return b < IMGU_MAX_QUEUE_DEPTH;
}

/**************** ipu3_mem2mem2_ops ****************/

#define IMGU_QUEUE_FIRST_INPUT		IPU3_CSS_QUEUE_OUT

static void imgu_buffer_done(struct imgu_device *imgu,
			     struct vb2_buffer *vb, enum vb2_buffer_state state)
{
	struct vb2_v4l2_buffer *buf =
		container_of(vb, struct vb2_v4l2_buffer, vb2_buf);

	buf->flags = V4L2_BUF_FLAG_DONE;

	mutex_lock(&imgu->lock);
	ipu3_mem2mem2_buffer_done(vb, state);
	mutex_unlock(&imgu->lock);
}

/*
 * Set input/output format. Unless it is just a try, this also resets
 * selections (ie. effective and BDS resolutions) to defaults.
 */
static int imgu_mem2mem2_fmt(struct ipu3_mem2mem2_device *m2m2_dev,
			     int node, struct v4l2_format *f, bool try)
{
	struct imgu_device *imgu =
	    container_of(m2m2_dev, struct imgu_device, mem2mem2);
	struct v4l2_pix_format try_fmts[IPU3_CSS_QUEUES];
	struct v4l2_pix_format *fmts[IPU3_CSS_QUEUES];
	struct v4l2_rect *rects[IPU3_CSS_RECTS] = { NULL };
	int i, r;

	dev_dbg(&imgu->pci_dev->dev,
		"set format for %s. res = %dx%d fmt = 0x%x\n",
		imgu_node_map[node].name,
		f->fmt.pix.width, f->fmt.pix.height, f->fmt.pix.pixelformat);

	if (m2m2_dev->nodes[IMGU_NODE_PV].enabled &&
	    m2m2_dev->nodes[IMGU_NODE_VF].enabled) {
		dev_err(&imgu->pci_dev->dev,
			"vf and pv should not be both enabled\n");
		return -EINVAL;
	}

	if (m2m2_dev->nodes[IMGU_NODE_PV].enabled)
		imgu->css.pipe_id  = IPU3_CSS_PIPE_ID_CAPTURE;
	else
		imgu->css.pipe_id = IPU3_CSS_PIPE_ID_VIDEO;

	for (i = 0; i < IPU3_CSS_QUEUES; i++) {
		int inode = imgu_map_node(imgu, i);

		if (inode < 0)
			return -EINVAL;
		if (try) {
			try_fmts[i] = m2m2_dev->nodes[inode].vdev_fmt.fmt.pix;
			fmts[i] = &try_fmts[i];
		} else {
			fmts[i] = &m2m2_dev->nodes[inode].vdev_fmt.fmt.pix;
		}

		/* CSS expects some format on OUT queue */
		if (i != IPU3_CSS_QUEUE_OUT &&
		    !m2m2_dev->nodes[inode].enabled && inode != node)
			fmts[i] = NULL;
	}

	if (!try) {
		memset(&imgu->rect, 0, sizeof(imgu->rect));
		rects[IPU3_CSS_RECT_EFFECTIVE] = &imgu->rect.eff;
		rects[IPU3_CSS_RECT_BDS] = &imgu->rect.bds;
	}

	/*
	 * ipu3_mem2mem2 doesn't set the node to the value given by user
	 * before we return success from this function, so set it here.
	 */
	*fmts[imgu_node_map[node].css_queue] = f->fmt.pix;

	if (try)
		r = ipu3_css_fmt_try(&imgu->css, fmts, rects);
	else
		r = ipu3_css_fmt_set(&imgu->css, fmts, rects);

	/* fmt_try returns the binary number in the firmware blob */
	return r < 0 ? r : 0;
}

static int imgu_mem2mem2_g_selection(struct ipu3_mem2mem2_device *m2m2_dev,
				     int node, struct v4l2_selection *s)
{
	const struct imgu_device *const imgu =
		container_of(m2m2_dev, struct imgu_device, mem2mem2);
	const struct v4l2_pix_format *const in =
		&m2m2_dev->nodes[IPU3_CSS_QUEUE_IN].vdev_fmt.fmt.pix;
	const struct v4l2_pix_format *const out =
		&m2m2_dev->nodes[IPU3_CSS_QUEUE_OUT].vdev_fmt.fmt.pix;
	const struct v4l2_pix_format *const vf =
		&m2m2_dev->nodes[IPU3_CSS_QUEUE_VF].vdev_fmt.fmt.pix;

	s->r.left = 0;
	s->r.top  = 0;

	if (node == IPU3_CSS_QUEUE_IN) {
		switch (s->target) {
		case V4L2_SEL_TGT_CROP:
		case V4L2_SEL_TGT_COMPOSE_DEFAULT:
		case V4L2_SEL_TGT_COMPOSE_BOUNDS:
			s->r = imgu->rect.eff;
			break;
		case V4L2_SEL_TGT_CROP_DEFAULT:
		case V4L2_SEL_TGT_CROP_BOUNDS:
		case V4L2_SEL_TGT_NATIVE_SIZE:
			s->r.width  = in->width;
			s->r.height = in->height;
			break;
		case V4L2_SEL_TGT_COMPOSE:
		case V4L2_SEL_TGT_COMPOSE_PADDED:
			s->r = imgu->rect.bds;
			break;
		default:
			return -EINVAL;
		}
	} else if (node == IPU3_CSS_QUEUE_OUT) {
		switch (s->target) {
		case V4L2_SEL_TGT_CROP:
		case V4L2_SEL_TGT_CROP_DEFAULT:
		case V4L2_SEL_TGT_CROP_BOUNDS:
		case V4L2_SEL_TGT_COMPOSE:
		case V4L2_SEL_TGT_COMPOSE_DEFAULT:
		case V4L2_SEL_TGT_COMPOSE_BOUNDS:
		case V4L2_SEL_TGT_COMPOSE_PADDED:
			s->r.width  = out->width;
			s->r.height = out->height;
			break;
		case V4L2_SEL_TGT_NATIVE_SIZE:
			s->r = imgu->rect.bds;
			break;
		default:
			return -EINVAL;
		}
	} else if (node == IPU3_CSS_QUEUE_VF) {
		switch (s->target) {
		case V4L2_SEL_TGT_CROP:
		case V4L2_SEL_TGT_CROP_DEFAULT:
		case V4L2_SEL_TGT_CROP_BOUNDS:
		case V4L2_SEL_TGT_NATIVE_SIZE:
			s->r.width  = out->width;
			s->r.height = out->height;
			break;
		case V4L2_SEL_TGT_COMPOSE:
		case V4L2_SEL_TGT_COMPOSE_DEFAULT:
		case V4L2_SEL_TGT_COMPOSE_BOUNDS:
		case V4L2_SEL_TGT_COMPOSE_PADDED:
			s->r.width  = vf->width;
			s->r.height = vf->height;
			break;
		default:
			return -EINVAL;
		}
	} else
		return -ENOIOCTLCMD;

	return 0;
}

static int imgu_mem2mem2_s_selection(struct ipu3_mem2mem2_device *m2m2_dev,
			             int node, struct v4l2_selection *s)
{
	struct imgu_device *const imgu =
		container_of(m2m2_dev, struct imgu_device, mem2mem2);
	struct v4l2_pix_format *fmts[IPU3_CSS_QUEUES];
	struct v4l2_rect *rects[IPU3_CSS_RECTS] = { NULL };
	struct v4l2_rect *rect = NULL;
	int i, r;

	for (i = 0; i < IPU3_CSS_QUEUES; i++) {
		fmts[i] = &m2m2_dev->nodes[i].vdev_fmt.fmt.pix;

		/* CSS expects some format on OUT queue */
		if (i != IPU3_CSS_QUEUE_OUT && !m2m2_dev->nodes[i].enabled)
			fmts[i] = NULL;
	}
	rects[IPU3_CSS_RECT_EFFECTIVE] = &imgu->rect.eff;
	rects[IPU3_CSS_RECT_BDS] = &imgu->rect.bds;

	if (node == IPU3_CSS_QUEUE_IN) {
		switch (s->target) {
		case V4L2_SEL_TGT_CROP:
			rect = &imgu->rect.eff;
			break;
		case V4L2_SEL_TGT_COMPOSE:
			rect = &imgu->rect.bds;
			break;
		}
	} else if (node != IPU3_CSS_QUEUE_OUT && node != IPU3_CSS_QUEUE_VF)
		return -ENOIOCTLCMD;

	if (!rect)
		return -EINVAL;

	*rect = s->r;
	r = ipu3_css_fmt_set(&imgu->css, fmts, rects);
	s->r = *rect;

	return r;
}

static struct ipu3_css_buffer *imgu_queue_getbuf(struct imgu_device *imgu,
						 int node)
{
	struct imgu_buffer *buf;
	int queue = imgu_node_map[node].css_queue;

	if (queue < 0) {
		dev_err(&imgu->pci_dev->dev, "Invalid imgu node.\n");
		return NULL;
	}

	/* Find first free buffer from the node */
	list_for_each_entry(buf,
			    &imgu->mem2mem2.nodes[node].buffers,
			    m2m2_buf.list) {
		if (ipu3_css_buf_state(&buf->css_buf) == IPU3_CSS_BUFFER_NEW)
			return &buf->css_buf;
	}

	/* There were no free buffers, try to return a dummy buffer */

	return imgu_dummybufs_get(imgu, queue);
}

/*
 * Queue as many buffers to CSS as possible. If all buffers don't fit into
 * CSS buffer queues, they remain unqueued and will be queued later.
 */
static int imgu_queue_buffers(struct imgu_device *imgu, bool initial)
{
	int node, r = 0;
	struct imgu_buffer *ibuf;

	mutex_lock(&imgu->lock);
	/* Buffer set is queued to FW only when input buffer is ready */
	if (!imgu_queue_getbuf(imgu, IMGU_NODE_IN)) {
		mutex_unlock(&imgu->lock);
		return 0;
	}
	for (node = IMGU_NODE_IN + 1; 1; node = (node + 1) % IMGU_NODE_NUM) {
		if (node == IMGU_NODE_VF &&
		    (imgu->css.pipe_id == IPU3_CSS_PIPE_ID_CAPTURE ||
			!imgu->mem2mem2.nodes[IMGU_NODE_VF].enabled)) {
			continue;
		} else if (node == IMGU_NODE_PV &&
		    (imgu->css.pipe_id == IPU3_CSS_PIPE_ID_VIDEO ||
			!imgu->mem2mem2.nodes[IMGU_NODE_PV].enabled)) {
			continue;
		} else if (imgu->queue_enabled[node]) {
			struct ipu3_css_buffer *buf =
			    imgu_queue_getbuf(imgu, node);
			int dummy;

			if (!buf)
				break;

			r = ipu3_css_buf_queue(&imgu->css, buf);
			if (r)
				break;
			dummy = imgu_dummybufs_check(imgu, buf);
			if (!dummy)
				ibuf = container_of(buf,
					struct imgu_buffer, css_buf);
			dev_dbg(&imgu->pci_dev->dev,
				"queue %s %s buffer %d to css da: 0x%08x\n",
				dummy ? "dummy" : "user",
				imgu_node_map[node].name,
				dummy ? 0 : ibuf->m2m2_buf.vbb.vb2_buf.index,
				(u32)buf->daddr);
		}
		if (node == IMGU_NODE_IN &&
		    !imgu_queue_getbuf(imgu, IMGU_NODE_IN))
			break;
	}
	mutex_unlock(&imgu->lock);

	if (r && r != -EBUSY)
		goto failed;

	return 0;

failed:
	/*
	 * On error, mark all buffers as failed which are not
	 * yet queued to CSS.
	 */
	dev_err(&imgu->pci_dev->dev,
		"failed to queue buffer to CSS on queue %i (%d)\n",
		node, r);

	if (initial)
		/* If we were called from streamon(), no need to finish bufs */
		return r;

	for (node = 0; node < IMGU_NODE_NUM; node++) {
		struct imgu_buffer *buf, *buf0;

		if (!imgu->queue_enabled[node])
			continue;	/* Skip disabled queues */

		mutex_lock(&imgu->lock);
		list_for_each_entry_safe(buf, buf0,
			&imgu->mem2mem2.nodes[node].buffers,
			 m2m2_buf.list) {
			if (ipu3_css_buf_state(&buf->css_buf) ==
			    IPU3_CSS_BUFFER_QUEUED)
				continue;	/* Was already queued, skip */

			ipu3_mem2mem2_buffer_done(&buf->m2m2_buf.vbb.vb2_buf,
						  VB2_BUF_STATE_ERROR);
		}
		mutex_unlock(&imgu->lock);
	}

	return r;
}

static void imgu_mem2mem2_buf_queue(struct ipu3_mem2mem2_device *m2m2_dev,
				    int node, struct vb2_buffer *vb)
{
	struct imgu_device *imgu =
		container_of(m2m2_dev, struct imgu_device, mem2mem2);
	int queue = imgu_node_map[node].css_queue;

	dev_dbg(&imgu->pci_dev->dev,
		"queue user %s buffer %d to driver\n",
		imgu_node_map[node].name,
		vb->index);
	if (queue < 0) {
		dev_err(&imgu->pci_dev->dev, "Invalid imgu node.\n");
		return;
	}

	if (queue == IPU3_CSS_QUEUE_PARAMS) {
		unsigned int need_bytes = sizeof(struct ipu3_uapi_params);
		struct vb2_v4l2_buffer *buf =
			container_of(vb, struct vb2_v4l2_buffer, vb2_buf);
		int r = -EINVAL;

		if (vb2_get_plane_payload(vb, 0) >= need_bytes)
			r = ipu3_css_set_parameters(&imgu->css,
						    vb2_plane_vaddr(vb, 0),
						    NULL, 0, NULL, 0);
		buf->flags = V4L2_BUF_FLAG_DONE;
		vb2_buffer_done(vb, r == 0 ? VB2_BUF_STATE_DONE
					   : VB2_BUF_STATE_ERROR);
	} else {
		struct imgu_buffer *buf = container_of(vb,
				struct imgu_buffer, m2m2_buf.vbb.vb2_buf);
		struct sg_table *sg = vb2_dma_sg_plane_desc(vb, 0);

		mutex_lock(&imgu->lock);
		ipu3_css_buf_init(&buf->css_buf, queue,
			sg_dma_address(sg->sgl));
		list_add_tail(&buf->m2m2_buf.list,
			&m2m2_dev->nodes[node].buffers);
		mutex_unlock(&imgu->lock);

		if (imgu->mem2mem2.streaming)
			imgu_queue_buffers(imgu, false);
	}
}

static int imgu_mem2mem2_s_stream(struct ipu3_mem2mem2_device *m2m2_dev,
				  int enable)
{
	struct imgu_device *imgu =
	    container_of(m2m2_dev, struct imgu_device, mem2mem2);
	struct device *dev = &imgu->pci_dev->dev;
	struct v4l2_pix_format *fmts[IPU3_CSS_QUEUES];
	struct v4l2_rect *rects[IPU3_CSS_RECTS] = { NULL };
	int i, r, node;

	if (!enable) {
		/* Stop streaming */
		dev_dbg(dev, "stream off\n");
		mutex_lock(&imgu->lock);
		ipu3_css_stop_streaming(&imgu->css);
		mutex_unlock(&imgu->lock);
		imgu_dummybufs_cleanup(imgu);
		pm_runtime_put(dev);

		return 0;
	}

	/* Start streaming */

	dev_dbg(dev, "stream on\n");
	for (i = 0; i < IMGU_NODE_NUM; i++)
		imgu->queue_enabled[i] = m2m2_dev->nodes[i].enabled;

	/*
	 * CSS library expects that the following queues (except lace) are
	 * always enabled; if buffers are not provided to some of the
	 * queues, it stalls due to lack of buffers.
	 * Force the queues to be enabled and if the user really hasn't
	 * enabled them, use dummy buffers.
	 */
	imgu->queue_enabled[IMGU_NODE_OUT] = true;
	imgu->queue_enabled[IMGU_NODE_VF] = true;
	imgu->queue_enabled[IMGU_NODE_PV] = true;
	imgu->queue_enabled[IMGU_NODE_STAT_3A] = true;
	imgu->queue_enabled[IMGU_NODE_STAT_DVS] = true;
	imgu->queue_enabled[IMGU_NODE_STAT_LACE] = false;

	/* This is handled specially */
	imgu->queue_enabled[IPU3_CSS_QUEUE_PARAMS] = false;

	/* Initialize CSS formats */
	for (i = 0; i < IPU3_CSS_QUEUES; i++) {
		node = imgu_map_node(imgu, i);
		if (node < 0)
			continue;
		fmts[i] = imgu->queue_enabled[node] ?
		    &m2m2_dev->nodes[node].vdev_fmt.fmt.pix : NULL;
	}

	/* Enable VF output only when VF or PV queue requested by user */
	if (!m2m2_dev->nodes[IMGU_NODE_VF].enabled &&
		!m2m2_dev->nodes[IMGU_NODE_PV].enabled)
		imgu->css.vf_output_en = 0;
	else
		imgu->css.vf_output_en = 1;

	rects[IPU3_CSS_RECT_EFFECTIVE] = &imgu->rect.eff;
	rects[IPU3_CSS_RECT_BDS] = &imgu->rect.bds;

	r = ipu3_css_fmt_set(&imgu->css, fmts, rects);
	if (r) {
		dev_err(dev, "failed to set initial formats (%d)", r);
		goto fail_fmt_set;
	}

	/* Set Power */
	r = pm_runtime_get_sync(dev);
	if (r < 0) {
		dev_err(dev, "failed to set imgu power\n");
		pm_runtime_put(dev);
		return r;
	}

	/* Start CSS streaming */
	r = ipu3_css_start_streaming(&imgu->css);
	if (r) {
		dev_err(dev, "failed to start css streaming (%d)", r);
		goto fail_fmt_set;
	}

	/* Initialize dummy buffers */
	r = imgu_dummybufs_init(imgu);
	if (r) {
		dev_err(dev, "failed to initialize dummy buffers (%d)", r);
		goto fail_dummybufs;
	}

	/* Queue as many buffers from queue as possible */
	r = imgu_queue_buffers(imgu, true);
	if (r) {
		dev_err(dev, "failed to queue initial buffers (%d)", r);
		goto fail_queueing;
	}

	return 0;

fail_queueing:
	imgu_dummybufs_cleanup(imgu);
fail_dummybufs:
	ipu3_css_stop_streaming(&imgu->css);
fail_fmt_set:

	return r;
}

/*
 * imgu_mem2mem2_ops - used by v4l2 and vb2
 */
static const struct ipu3_mem2mem2_ops imgu_mem2mem2_ops = {
	.owner = THIS_MODULE,
	.fmt = imgu_mem2mem2_fmt,
	.g_selection = imgu_mem2mem2_g_selection,
	.s_selection = imgu_mem2mem2_s_selection,
	.buf_queue = imgu_mem2mem2_buf_queue,
	.s_stream = imgu_mem2mem2_s_stream,
};

static int imgu_mem2mem2_init(struct imgu_device *imgu)
{
	struct v4l2_pix_format *fmts[IPU3_CSS_QUEUES];
	struct v4l2_rect *rects[IPU3_CSS_RECTS] = { NULL };
	int r, i;

	imgu->mem2mem2.name = IMGU_NAME ":0";
	imgu->mem2mem2.model = IMGU_NAME;
	imgu->mem2mem2.num_nodes = IMGU_NODE_NUM;
#if LINUX_VERSION_CODE < KERNEL_VERSION(4, 5, 0)
	imgu->mem2mem2.vb2_alloc_ctx = vb2_dma_sg_init_ctx(imgu->mmu.dev);
	if (IS_ERR(imgu->mem2mem2.vb2_alloc_ctx))
		return PTR_ERR(imgu->mem2mem2.vb2_alloc_ctx);
#else
	imgu->mem2mem2.vb2_alloc_dev = imgu->mmu.dev;
	/* FIXME: media_name not defined */
	/* imgu->mem2mem2.media_name = IMGU_NAME; */
#endif
	imgu->mem2mem2.vb2_mem_ops = &vb2_dma_sg_memops;
	imgu->mem2mem2.ops = &imgu_mem2mem2_ops;
	imgu->mem2mem2.buf_struct_size = sizeof(struct imgu_buffer);
	imgu->mem2mem2.ctrl_handler = ipu3_css_ctrl_handler(&imgu->css);
	imgu->mem2mem2.nodes = imgu->mem2mem2_nodes;
	imgu->mem2mem2.dev = &imgu->pci_dev->dev;

	for (i = 0; i < IMGU_NODE_NUM; i++) {
		imgu->mem2mem2.nodes[i].name = imgu_node_map[i].name;
		imgu->mem2mem2.nodes[i].output = i < IMGU_QUEUE_FIRST_INPUT;
		imgu->mem2mem2.nodes[i].immutable = false;
		imgu->mem2mem2.nodes[i].enabled = false;
		fmts[imgu_node_map[i].css_queue] =
		    &imgu->mem2mem2.nodes[i].vdev_fmt.fmt.pix;
		atomic_set(&imgu->mem2mem2.nodes[i].sequence, 0);
	}

	/* Master queue is always enabled */
	imgu->mem2mem2.nodes[IMGU_QUEUE_MASTER].immutable = true;
	imgu->mem2mem2.nodes[IMGU_QUEUE_MASTER].enabled = true;

	r = ipu3_mem2mem2_register(&imgu->mem2mem2);
	if (r) {
#if LINUX_VERSION_CODE < KERNEL_VERSION(4, 5, 0)
		vb2_dma_sg_cleanup_ctx(imgu->mem2mem2.vb2_alloc_ctx);
		imgu->mem2mem2.vb2_alloc_ctx = NULL;
#else
		imgu->mem2mem2.vb2_alloc_dev = NULL;
#endif
		return r;
	}

	/* Set initial formats and initialize formats of video nodes */
	rects[IPU3_CSS_RECT_EFFECTIVE] = &imgu->rect.eff;
	rects[IPU3_CSS_RECT_BDS] = &imgu->rect.bds;
	ipu3_css_fmt_set(&imgu->css, fmts, rects);

	return 0;
}

static void imgu_mem2mem2_exit(struct imgu_device *imgu)
{
	ipu3_mem2mem2_unregister(&imgu->mem2mem2);
#if LINUX_VERSION_CODE < KERNEL_VERSION(4, 5, 0)
	vb2_dma_sg_cleanup_ctx(imgu->mem2mem2.vb2_alloc_ctx);
	imgu->mem2mem2.vb2_alloc_ctx = NULL;
#else
	imgu->mem2mem2.vb2_alloc_dev = NULL;
#endif
}

/**************** PCI interface ****************/

static irqreturn_t imgu_isr_threaded(int irq, void *imgu_ptr)
{
	struct imgu_device *imgu = imgu_ptr;

	/* Dequeue / queue buffers */

	do {
		u64 ns = ktime_get_ns();
		struct ipu3_css_buffer *b;
		struct imgu_buffer *buf;
		int q, node;
		bool dummy;

		do {
			mutex_lock(&imgu->lock);
			b = ipu3_css_buf_dequeue(&imgu->css);
			mutex_unlock(&imgu->lock);
		} while (PTR_ERR(b) == -EAGAIN);

		if (IS_ERR_OR_NULL(b)) {
			if (!b || PTR_ERR(b) == -EBUSY)	/* All done */
				break;
			dev_err(&imgu->pci_dev->dev,
				"failed to dequeue buffers (%ld)\n",
				PTR_ERR(b));
			break;
		}

		q = b->queue;
		node = imgu_map_node(imgu, q);
		if (node < 0) {
			dev_err(&imgu->pci_dev->dev, "Invalid css queue.\n");
			break;
		}
		dummy = imgu_dummybufs_check(imgu, b);
		if (!dummy)
			buf = container_of(b, struct imgu_buffer, css_buf);
		dev_dbg(&imgu->pci_dev->dev,
			"dequeue %s %s buffer %d from css\n",
			dummy ? "dummy" : "user",
			imgu_node_map[node].name,
			dummy ? 0 : buf->m2m2_buf.vbb.vb2_buf.index);

		if (dummy)
			/* It was a dummy buffer, skip it */
			continue;

		/* Fill vb2 buffer entries and tell it's ready */
		if (!imgu->mem2mem2.nodes[node].output) {
			int bytes = imgu->mem2mem2.nodes[node].
					vdev_fmt.fmt.pix.sizeimage;

			vb2_set_plane_payload(&buf->m2m2_buf.vbb.vb2_buf, 0,
					      bytes);
#if LINUX_VERSION_CODE < KERNEL_VERSION(4, 5, 0)
			buf->m2m2_buf.vbb.timestamp.tv_sec = ns / 1000000000;
			ns -= buf->m2m2_buf.vbb.timestamp.tv_sec * 1000000000;
			buf->m2m2_buf.vbb.timestamp.tv_usec = ns / 1000;
#else
			buf->m2m2_buf.vbb.vb2_buf.timestamp = ns;
#endif
			buf->m2m2_buf.vbb.field = V4L2_FIELD_NONE;
			memset(&buf->m2m2_buf.vbb.timecode, 0,
			       sizeof(buf->m2m2_buf.vbb.timecode));
			buf->m2m2_buf.vbb.sequence =
				atomic_inc_return(
				&imgu->mem2mem2.nodes[node].sequence);
		}
		imgu_buffer_done(imgu, &buf->m2m2_buf.vbb.vb2_buf,
				 ipu3_css_buf_state(&buf->css_buf) ==
				 IPU3_CSS_BUFFER_DONE ?
				 VB2_BUF_STATE_DONE : VB2_BUF_STATE_ERROR);
	} while (1);

	/* Try to queue more buffers for CSS */
	imgu_queue_buffers(imgu, false);
	return IRQ_NONE;
}

irqreturn_t imgu_isr(int irq, void *imgu_ptr)
{
	struct imgu_device *imgu = imgu_ptr;
	irqreturn_t r = IRQ_HANDLED;

	/* acknowledge interruption */
	if (ipu3_css_irq_ack(&imgu->css) >= 0)
		r = IRQ_NONE;

	if (!imgu->mem2mem2.streaming)
		return r;

	return IRQ_WAKE_THREAD;
}

static int imgu_pci_config_setup(struct pci_dev *dev)
{
	u16 pci_command;
	int r = pci_enable_msi(dev);

	if (r) {
		dev_err(&dev->dev, "failed to enable MSI (%d)\n", r);
		return r;
	}

	pci_read_config_word(dev, PCI_COMMAND, &pci_command);
	pci_command |= PCI_COMMAND_MEMORY | PCI_COMMAND_MASTER |
	    PCI_COMMAND_INTX_DISABLE;
	pci_write_config_word(dev, PCI_COMMAND, pci_command);

	return 0;
}

static int imgu_pci_probe(struct pci_dev *pci_dev,
			  const struct pci_device_id *id)
{
	struct imgu_device *imgu;
	phys_addr_t phys;
	unsigned long phys_len;
	void __iomem *const *iomap;
	int r;

	imgu = devm_kzalloc(&pci_dev->dev, sizeof(*imgu), GFP_KERNEL);
	if (!imgu)
		return -ENOMEM;

	imgu->pci_dev = pci_dev;

	r = pcim_enable_device(pci_dev);
	if (r) {
		dev_err(&pci_dev->dev, "failed to enable device (%d)\n", r);
		return r;
	}

	dev_info(&pci_dev->dev, "device 0x%x (rev: 0x%x)\n",
		 pci_dev->device, pci_dev->revision);

	phys = pci_resource_start(pci_dev, IMGU_PCI_BAR);
	phys_len = pci_resource_len(pci_dev, IMGU_PCI_BAR);

	r = pcim_iomap_regions(pci_dev, 1 << IMGU_PCI_BAR, pci_name(pci_dev));
	if (r) {
		dev_err(&pci_dev->dev, "failed to remap I/O memory (%d)\n", r);
		return r;
	}
	dev_info(&pci_dev->dev, "physical base address 0x%llx, %lu bytes\n",
		 phys, phys_len);
	imgu->css.igmu_iomem_length = phys_len;
	iomap = pcim_iomap_table(pci_dev);
	if (!iomap) {
		dev_err(&pci_dev->dev, "failed to iomap table\n");
		return -ENODEV;
	}

	imgu->base = iomap[IMGU_PCI_BAR];
	dev_info(&pci_dev->dev, "mapped as: 0x%p\n", imgu->base);

	pci_set_drvdata(pci_dev, imgu);

	pci_set_master(pci_dev);

	r = pci_set_dma_mask(pci_dev, IMGU_DMA_MASK);
	if (!r)
		r = pci_set_consistent_dma_mask(pci_dev, IMGU_DMA_MASK);
	if (r) {
		dev_err(&pci_dev->dev, "failed to set DMA mask (%d)\n", r);
		return r;
	}

	r = imgu_pci_config_setup(pci_dev);
	if (r)
		return r;

	mutex_init(&imgu->lock);

	r = ipu3_mmu_init(&imgu->mmu, imgu->base, &pci_dev->dev);
	if (r) {
		dev_err(&pci_dev->dev, "failed to initialize MMU (%d)\n", r);
		goto failed_mmu;
	}

#if LINUX_VERSION_CODE < KERNEL_VERSION(4, 5, 0)
	imgu->mmu.dev->archdata.dma_ops = &ipu3_dmamap_ops;
#else
	imgu->mmu.dev->dma_ops = &ipu3_dmamap_ops;
#endif
	/* ISP programming */
	r = ipu3_css_init(imgu->mmu.dev, &imgu->css,
			  imgu->base, imgu->mmu.pgtbl);
	if (r) {
		dev_err(&pci_dev->dev, "failed to initialize CSS (%d)\n", r);
		goto failed_css;
	}

	/* v4l2 sub-device registration */
	r = imgu_mem2mem2_init(imgu);
	if (r) {
		dev_err(&pci_dev->dev, "failed to create V4L2 devices (%d)\n",
			r);
		goto failed_mem2mem2;
	}

	r = devm_request_threaded_irq(&pci_dev->dev, pci_dev->irq,
				imgu_isr, imgu_isr_threaded,
				IRQF_SHARED, IMGU_NAME, imgu);

	if (r) {
		dev_err(&pci_dev->dev, "failed to request IRQ (%d)\n", r);
		return r;
	}

	pm_runtime_put_noidle(&pci_dev->dev);
	pm_runtime_allow(&pci_dev->dev);

	return 0;

failed_mem2mem2:
	ipu3_css_cleanup(&imgu->css);
failed_css:
	ipu3_mmu_exit(&imgu->mmu);
failed_mmu:
	mutex_destroy(&imgu->lock);
	return r;
}

static void imgu_pci_remove(struct pci_dev *pci_dev)
{
	struct imgu_device *imgu = pci_get_drvdata(pci_dev);

	imgu_mem2mem2_exit(imgu);
	ipu3_css_cleanup(&imgu->css);
	ipu3_mmu_exit(&imgu->mmu);
	mutex_destroy(&imgu->lock);

	pm_runtime_forbid(&pci_dev->dev);
	pm_runtime_get_noresume(&pci_dev->dev);
}

static int imgu_runtime_suspend(struct device *dev)
{
	struct pci_dev *pci_dev = to_pci_dev(dev);
	struct imgu_device *imgu = pci_get_drvdata(pci_dev);

	return ipu3_css_set_powerdown(&imgu->css);
}

static int imgu_runtime_resume(struct device *dev)
{
	struct pci_dev *pci_dev = to_pci_dev(dev);
	struct imgu_device *imgu = pci_get_drvdata(pci_dev);

	return ipu3_css_set_powerup(&imgu->css);
}

static const struct dev_pm_ops imgu_pm_ops = {
	SET_RUNTIME_PM_OPS(&imgu_runtime_suspend,
			&imgu_runtime_resume,
			NULL)
};
static const struct pci_device_id imgu_pci_tbl[] = {
	{PCI_DEVICE(PCI_VENDOR_ID_INTEL, IMGU_PCI_ID)},
	{0,}
};

MODULE_DEVICE_TABLE(pci, imgu_pci_tbl);

static struct pci_driver imgu_pci_driver = {
	.name = IMGU_NAME,
	.id_table = imgu_pci_tbl,
	.probe = imgu_pci_probe,
	.remove = imgu_pci_remove,
	.driver = {
		.pm = &imgu_pm_ops,
	},
};

module_pci_driver(imgu_pci_driver);

MODULE_AUTHOR("Tianshu Qiu <tian.shu.qiu@intel.com>");
MODULE_AUTHOR("Jian Xu Zheng <jian.xu.zheng@intel.com>");
MODULE_AUTHOR("Yuning Pu <yuning.pu@intel.com>");
MODULE_AUTHOR("Tuukka Toivonen <tuukka.toivonen@intel.com>");
MODULE_AUTHOR("Intel");
MODULE_LICENSE("GPL");
