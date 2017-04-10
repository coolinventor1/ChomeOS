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
 */

#include <linux/module.h>
#include <media/v4l2-ioctl.h>
#include "ipu3-mem2mem2.h"

MODULE_AUTHOR("Tianshu Qiu <tian.shu.qiu@intel.com>");
MODULE_AUTHOR("Jian Xu Zheng <jian.xu.zheng@intel.com>");
MODULE_AUTHOR("Yuning Pu <yuning.pu@intel.com>");
MODULE_AUTHOR("Tuukka Toivonen <tuukka.toivonen@intel.com>");
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("V4L2 mem-to-mem multistream framework");

#define V4L2_M2M2_MAX_BUFFERS		32

/******************** v4l2_subdev_ops ********************/

static int mem2mem2_subdev_s_stream(struct v4l2_subdev *sd, int enable)
{
	struct ipu3_mem2mem2_device *m2m2 =
	    container_of(sd, struct ipu3_mem2mem2_device, subdev);
	int r = 0;

	if (m2m2->ops && m2m2->ops->s_stream)
		r = m2m2->ops->s_stream(m2m2, enable);

	if (!r)
		m2m2->streaming = enable;

	return r;
}

static int mem2mem2_subdev_get_fmt(struct v4l2_subdev *sd,
				   struct v4l2_subdev_pad_config *cfg,
				   struct v4l2_subdev_format *format)
{
	struct ipu3_mem2mem2_device *m2m2 =
	    container_of(sd, struct ipu3_mem2mem2_device, subdev);
	u32 pad = format->pad;

	if (pad >= m2m2->num_nodes)
		return -EINVAL;

	format->format = m2m2->nodes[pad].pad_fmt[format->which];

	return 0;
}

static int mem2mem2_subdev_set_fmt(struct v4l2_subdev *sd,
				   struct v4l2_subdev_pad_config *cfg,
				   struct v4l2_subdev_format *format)
{
	struct ipu3_mem2mem2_device *m2m2 =
	    container_of(sd, struct ipu3_mem2mem2_device, subdev);
	u32 pad = format->pad;

	if (pad >= m2m2->num_nodes)
		return -EINVAL;

	m2m2->nodes[pad].pad_fmt[format->which] = format->format;

	return 0;
}

/******************** media_entity_operations ********************/

static int mem2mem2_media_link_setup(struct media_entity *entity,
				     const struct media_pad *local,
				     const struct media_pad *remote, u32 flags)
{
	struct ipu3_mem2mem2_device *m2m2 =
	    container_of(entity, struct ipu3_mem2mem2_device, subdev.entity);
	u32 pad = local->index;

#if LINUX_VERSION_CODE < KERNEL_VERSION(4, 5, 0)
	WARN_ON(entity->type != MEDIA_ENT_T_V4L2_SUBDEV);
#endif
	WARN_ON(pad >= m2m2->num_nodes);

	m2m2->nodes[pad].enabled = !!(flags & MEDIA_LNK_FL_ENABLED);

	return 0;
}

/******************** vb2_ops ********************/

static int mem2mem2_vb2_buf_init(struct vb2_buffer *vb)
{
	struct ipu3_mem2mem2_device *m2m2 = vb2_get_drv_priv(vb->vb2_queue);
	struct ipu3_mem2mem2_node *node =
	    container_of(vb->vb2_queue, struct ipu3_mem2mem2_node, vbq);

	if (m2m2->ops && m2m2->ops->buf_init)
		return m2m2->ops->buf_init(m2m2, node - m2m2->nodes, vb);

	return 0;
}

static int mem2mem2_vb2_buf_prepare(struct vb2_buffer *vb)
{
	struct ipu3_mem2mem2_device *m2m2 = vb2_get_drv_priv(vb->vb2_queue);
	struct ipu3_mem2mem2_node *node =
	    container_of(vb->vb2_queue, struct ipu3_mem2mem2_node, vbq);

	if (vb2_plane_size(vb, 0) < node->vdev_fmt.fmt.pix.sizeimage)
		return -EINVAL;

	if (m2m2->ops && m2m2->ops->buf_prepare)
		return m2m2->ops->buf_prepare(m2m2, node - m2m2->nodes, vb);

	return 0;
}

/* Transfer buffer ownership to me */
static void mem2mem2_vb2_buf_queue(struct vb2_buffer *vb)
{
	struct ipu3_mem2mem2_device *m2m2 = vb2_get_drv_priv(vb->vb2_queue);
	struct ipu3_mem2mem2_node *node =
	    container_of(vb->vb2_queue, struct ipu3_mem2mem2_node, vbq);
	struct ipu3_mem2mem2_buffer *b =
	    container_of(vb, struct ipu3_mem2mem2_buffer, vbb.vb2_buf);

	list_add_tail(&b->list, &node->buffers);

	if (m2m2->ops && m2m2->ops->buf_queue)
		m2m2->ops->buf_queue(m2m2, node - m2m2->nodes, vb);
}

/* Called on each DQBUF */
static void mem2mem2_vb2_buf_finish(struct vb2_buffer *vb)
{
	struct ipu3_mem2mem2_device *m2m2 = vb2_get_drv_priv(vb->vb2_queue);
	struct ipu3_mem2mem2_node *node =
	    container_of(vb->vb2_queue, struct ipu3_mem2mem2_node, vbq);

	if (m2m2->ops && m2m2->ops->buf_finish)
		m2m2->ops->buf_finish(m2m2, node - m2m2->nodes, vb);
}

/* Called when each buffer is freed */
static void mem2mem2_vb2_buf_cleanup(struct vb2_buffer *vb)
{
	struct ipu3_mem2mem2_device *m2m2 = vb2_get_drv_priv(vb->vb2_queue);
	struct ipu3_mem2mem2_node *node =
	    container_of(vb->vb2_queue, struct ipu3_mem2mem2_node, vbq);

	if (m2m2->ops && m2m2->ops->buf_cleanup)
		m2m2->ops->buf_cleanup(m2m2, node - m2m2->nodes, vb);
}

#if LINUX_VERSION_CODE < KERNEL_VERSION(4, 5, 0)
static int mem2mem2_vb2_queue_setup(struct vb2_queue *vq, const void *parg,
				    unsigned int *num_buffers,
				    unsigned int *num_planes,
				    unsigned int sizes[], void *alloc_ctxs[])
#else
static int mem2mem2_vb2_queue_setup(struct vb2_queue *vq,
				    unsigned int *num_buffers,
				    unsigned int *num_planes,
				    unsigned int sizes[],
				    struct device *alloc_devs[])
#endif
{
	struct ipu3_mem2mem2_device *m2m2 = vb2_get_drv_priv(vq);
	struct ipu3_mem2mem2_node *node =
	    container_of(vq, struct ipu3_mem2mem2_node, vbq);
	const struct v4l2_format *fmt = &node->vdev_fmt;
	const struct v4l2_pix_format *pix = &fmt->fmt.pix;

	sizes[0] = pix->sizeimage;
#if LINUX_VERSION_CODE < KERNEL_VERSION(4, 5, 0)
	alloc_ctxs[0] = m2m2->vb2_alloc_ctx;
#else
	alloc_devs[0] = m2m2->vb2_alloc_dev;
#endif

	*num_planes = 1;
	*num_buffers = clamp_val(*num_buffers, 1, V4L2_M2M2_MAX_BUFFERS);

	/* Initialize buffer queue */

	INIT_LIST_HEAD(&node->buffers);

	return 0;
}

/* Check if all enabled video nodes are streaming, exception ignored */
static bool mem2mem2_all_nodes_streaming(struct ipu3_mem2mem2_device *m2m2,
					 struct ipu3_mem2mem2_node *except)
{
	int i;

	for (i = 0; i < m2m2->num_nodes; i++) {
		struct ipu3_mem2mem2_node *node = &m2m2->nodes[i];

		if (node == except)
			continue;
		if (node->enabled && !vb2_start_streaming_called(&node->vbq))
			return false;
	}

	return true;
}

static void mem2mem2_return_all_buffers(struct ipu3_mem2mem2_device *m2m2,
					struct ipu3_mem2mem2_node *node,
					enum vb2_buffer_state state)
{
	struct ipu3_mem2mem2_buffer *b, *b0;

	/* Return all buffers */
	list_for_each_entry_safe(b, b0, &node->buffers, list) {
		list_del(&b->list);
		vb2_buffer_done(&b->vbb.vb2_buf, state);
	}
}

static int mem2mem2_vb2_start_streaming(struct vb2_queue *vq,
					unsigned int count)
{
	struct ipu3_mem2mem2_device *m2m2 = vb2_get_drv_priv(vq);
	struct ipu3_mem2mem2_node *node =
	    container_of(vq, struct ipu3_mem2mem2_node, vbq);
	int r;

	if (m2m2->streaming) {
		r = -EBUSY;
		goto fail_return_bufs;
	}

	if (!node->enabled) {
		r = -EINVAL;
		goto fail_return_bufs;
	}
#if LINUX_VERSION_CODE < KERNEL_VERSION(4, 5, 0)
	r = media_entity_pipeline_start(&node->vdev.entity, &m2m2->pipeline);
#else
	r = media_pipeline_start(&node->vdev.entity, &m2m2->pipeline);
#endif
	if (r < 0)
		goto fail_return_bufs;

	if (!mem2mem2_all_nodes_streaming(m2m2, node))
		return 0;

	/* Start streaming of the whole pipeline now */

	r = v4l2_subdev_call(&m2m2->subdev, video, s_stream, 1);
	if (r < 0)
		goto fail_stop_pipeline;

	return 0;

fail_stop_pipeline:
#if LINUX_VERSION_CODE < KERNEL_VERSION(4, 5, 0)
	media_entity_pipeline_stop(&node->vdev.entity);
#else
	media_pipeline_stop(&node->vdev.entity);
#endif
fail_return_bufs:
	mem2mem2_return_all_buffers(m2m2, node, VB2_BUF_STATE_QUEUED);

	return r;
}

static void mem2mem2_vb2_stop_streaming(struct vb2_queue *vq)
{
	struct ipu3_mem2mem2_device *m2m2 = vb2_get_drv_priv(vq);
	struct ipu3_mem2mem2_node *node =
	    container_of(vq, struct ipu3_mem2mem2_node, vbq);
	int r;

	WARN_ON(!node->enabled);

	/* Was this the first node with streaming disabled? */
	if (mem2mem2_all_nodes_streaming(m2m2, node)) {
		/* Yes, really stop streaming now */
		r = v4l2_subdev_call(&m2m2->subdev, video, s_stream, 0);
		if (r)
			dev_err(m2m2->dev, "failed to stop streaming\n");
	}

	mem2mem2_return_all_buffers(m2m2, node, VB2_BUF_STATE_ERROR);
#if LINUX_VERSION_CODE < KERNEL_VERSION(4, 5, 0)
	media_entity_pipeline_stop(&node->vdev.entity);
#else
	media_pipeline_stop(&node->vdev.entity);
#endif
}

/******************** v4l2_ioctl_ops ********************/

static int mem2mem2_v4l2_querycap(struct file *file, void *fh,
				  struct v4l2_capability *cap)
{
	struct ipu3_mem2mem2_device *m2m2 = video_drvdata(file);
	struct ipu3_mem2mem2_node *node = container_of(video_devdata(file),
						       struct
						       ipu3_mem2mem2_node,
						       vdev);

	strlcpy(cap->driver, m2m2->name, sizeof(cap->driver));
	strlcpy(cap->card, m2m2->model, sizeof(cap->card));
	snprintf(cap->bus_info, sizeof(cap->bus_info), "%s", node->name);
	cap->device_caps = V4L2_CAP_STREAMING;
	cap->device_caps |= node->output ?
	    V4L2_CAP_VIDEO_OUTPUT : V4L2_CAP_VIDEO_CAPTURE;
	cap->capabilities = cap->device_caps | V4L2_CAP_DEVICE_CAPS;

	return 0;
}

/* Propagate forward always the format from the CIO2 subdev */
static int mem2mem2_v4l2_g_fmt(struct file *file, void *fh,
			       struct v4l2_format *f)
{
	struct ipu3_mem2mem2_node *node = container_of(video_devdata(file),
						       struct
						       ipu3_mem2mem2_node,
						       vdev);
	f->fmt = node->vdev_fmt.fmt;

	return 0;
}

static int mem2mem2_v4l2_try_fmt(struct file *file, void *fh,
				 struct v4l2_format *f)
{
	struct ipu3_mem2mem2_device *m2m2 = video_drvdata(file);
	struct ipu3_mem2mem2_node *node = container_of(video_devdata(file),
						       struct
						       ipu3_mem2mem2_node,
						       vdev);

	if (m2m2->ops && m2m2->ops->fmt)
		return m2m2->ops->fmt(m2m2, node - m2m2->nodes, f, true);

	return 0;
}

static int mem2mem2_v4l2_s_fmt(struct file *file, void *fh,
			       struct v4l2_format *f)
{
	struct ipu3_mem2mem2_device *m2m2 = video_drvdata(file);
	struct ipu3_mem2mem2_node *node = container_of(video_devdata(file),
						       struct
						       ipu3_mem2mem2_node,
						       vdev);
	int r = 0;

	if (m2m2->ops && m2m2->ops->fmt)
		r = m2m2->ops->fmt(m2m2, node - m2m2->nodes, f, false);

	if (!r)
		f->fmt = node->vdev_fmt.fmt;

	return r;
}

static int mem2mem2_v4l2_g_selection(struct file *file, void *fh,
				     struct v4l2_selection *s)
{
	struct ipu3_mem2mem2_device *m2m2 = video_drvdata(file);
	struct ipu3_mem2mem2_node *node = container_of(video_devdata(file),
					struct ipu3_mem2mem2_node, vdev);

	if (!m2m2->ops || !m2m2->ops->g_selection)
		return -ENOIOCTLCMD;

	if (s->type != node->vdev_fmt.type)
		return -EINVAL;

	return m2m2->ops->g_selection(m2m2, node - m2m2->nodes, s);
}

static int mem2mem2_v4l2_s_selection(struct file *file, void *fh,
				     struct v4l2_selection *s)
{
	struct ipu3_mem2mem2_device *m2m2 = video_drvdata(file);
	struct ipu3_mem2mem2_node *node = container_of(video_devdata(file),
					struct ipu3_mem2mem2_node, vdev);

	if (!m2m2->ops || !m2m2->ops->g_selection)
		return -ENOIOCTLCMD;

	if (s->type != node->vdev_fmt.type)
		return -EINVAL;

	return m2m2->ops->s_selection(m2m2, node - m2m2->nodes, s);
}

/******************** function pointers ********************/

static const struct v4l2_subdev_video_ops mem2mem2_subdev_video_ops = {
	.s_stream = mem2mem2_subdev_s_stream,
};

static const struct v4l2_subdev_pad_ops mem2mem2_subdev_pad_ops = {
	.link_validate = v4l2_subdev_link_validate_default,
	.get_fmt = mem2mem2_subdev_get_fmt,
	.set_fmt = mem2mem2_subdev_set_fmt,
};

static const struct v4l2_subdev_ops mem2mem2_subdev_ops = {
	.video = &mem2mem2_subdev_video_ops,
	.pad = &mem2mem2_subdev_pad_ops,
};

static const struct media_entity_operations mem2mem2_media_ops = {
	.link_setup = mem2mem2_media_link_setup,
	.link_validate = v4l2_subdev_link_validate,
};

/****************** vb2_ops of the Q ********************/

static const struct vb2_ops mem2mem2_vb2_ops = {
	.buf_init = mem2mem2_vb2_buf_init,
	.buf_prepare = mem2mem2_vb2_buf_prepare,
	.buf_queue = mem2mem2_vb2_buf_queue,
	.buf_finish = mem2mem2_vb2_buf_finish,
	.buf_cleanup = mem2mem2_vb2_buf_cleanup,
	.queue_setup = mem2mem2_vb2_queue_setup,
	.start_streaming = mem2mem2_vb2_start_streaming,
	.stop_streaming = mem2mem2_vb2_stop_streaming,

	.wait_prepare = vb2_ops_wait_prepare,
	.wait_finish = vb2_ops_wait_finish,
};

/****************** v4l2_file_operations *****************/

static const struct v4l2_file_operations mem2mem2_v4l2_fops = {
	.unlocked_ioctl = video_ioctl2,
	.open = v4l2_fh_open,
	.release = vb2_fop_release,
	.poll = vb2_fop_poll,
	.mmap = vb2_fop_mmap,
};

/******************** v4l2_ioctl_ops ********************/

static const struct v4l2_ioctl_ops mem2mem2_v4l2_ioctl_ops = {
	.vidioc_querycap = mem2mem2_v4l2_querycap,

	.vidioc_g_fmt_vid_cap = mem2mem2_v4l2_g_fmt,
	.vidioc_s_fmt_vid_cap = mem2mem2_v4l2_s_fmt,
	.vidioc_try_fmt_vid_cap = mem2mem2_v4l2_try_fmt,

	.vidioc_g_selection = mem2mem2_v4l2_g_selection,
	.vidioc_s_selection = mem2mem2_v4l2_s_selection,

	.vidioc_g_fmt_vid_out = mem2mem2_v4l2_g_fmt,
	.vidioc_s_fmt_vid_out = mem2mem2_v4l2_s_fmt,
	.vidioc_try_fmt_vid_out = mem2mem2_v4l2_try_fmt,

	/* buffer queue management */
	.vidioc_reqbufs = vb2_ioctl_reqbufs,
	.vidioc_create_bufs = vb2_ioctl_create_bufs,
	.vidioc_prepare_buf = vb2_ioctl_prepare_buf,
	.vidioc_querybuf = vb2_ioctl_querybuf,
	.vidioc_qbuf = vb2_ioctl_qbuf,
	.vidioc_dqbuf = vb2_ioctl_dqbuf,
	.vidioc_streamon = vb2_ioctl_streamon,
	.vidioc_streamoff = vb2_ioctl_streamoff,
	.vidioc_expbuf = vb2_ioctl_expbuf,
};

/******************** Framework registration ********************/

int ipu3_mem2mem2_register(struct ipu3_mem2mem2_device *m2m2)
{
	int i, j, r;

	/* Initialize miscellaneous variables */
	m2m2->streaming = false;
	m2m2->v4l2_file_ops = mem2mem2_v4l2_fops;
	m2m2->v4l2_file_ops.owner = m2m2->ops ? m2m2->ops->owner : NULL;

	/* Set up media device */
	m2m2->media_dev.dev = m2m2->dev;
	strlcpy(m2m2->media_dev.model, m2m2->model,
		sizeof(m2m2->media_dev.model));
	snprintf(m2m2->media_dev.bus_info, sizeof(m2m2->media_dev.bus_info),
		 "%s", dev_name(m2m2->dev));
	m2m2->media_dev.driver_version = LINUX_VERSION_CODE;
	m2m2->media_dev.hw_revision = 0;
	r = media_device_register(&m2m2->media_dev);
	if (r) {
		dev_err(m2m2->dev, "failed to register media device (%d)\n", r);
		goto fail_media_dev;
	}

	/* Set up v4l2 device */
	m2m2->v4l2_dev.mdev = &m2m2->media_dev;
	m2m2->v4l2_dev.ctrl_handler = m2m2->ctrl_handler;
	r = v4l2_device_register(m2m2->dev, &m2m2->v4l2_dev);
	if (r) {
		dev_err(m2m2->dev, "failed to register V4L2 device (%d)\n", r);
		goto fail_v4l2_dev;
	}

	/* Initialize subdev media entity */
	m2m2->subdev_pads =
	    kzalloc(m2m2->num_nodes * sizeof(*m2m2->subdev_pads), GFP_KERNEL);
	if (!m2m2->subdev_pads) {
		r = -ENOMEM;
		goto fail_subdev_pads;
	}
#if LINUX_VERSION_CODE < KERNEL_VERSION(4, 5, 0)
	r = media_entity_init(&m2m2->subdev.entity, m2m2->num_nodes,
			      m2m2->subdev_pads, 0);
#else
	r = media_entity_pads_init(&m2m2->subdev.entity, m2m2->num_nodes,
				   m2m2->subdev_pads);
#endif
	if (r) {
		dev_err(m2m2->dev,
			"failed initialize subdev media entity (%d)\n", r);
		goto fail_media_entity;
	}
	m2m2->subdev.entity.ops = &mem2mem2_media_ops;
	for (i = 0; i < m2m2->num_nodes; i++) {
		m2m2->subdev_pads[i].flags = m2m2->nodes[i].output ?
		    MEDIA_PAD_FL_SINK : MEDIA_PAD_FL_SOURCE;
	}

	/* Initialize subdev */
	v4l2_subdev_init(&m2m2->subdev, &mem2mem2_subdev_ops);
	m2m2->subdev.flags = V4L2_SUBDEV_FL_HAS_DEVNODE;
	m2m2->subdev.owner = m2m2->ops ? m2m2->ops->owner : NULL;
	snprintf(m2m2->subdev.name, sizeof(m2m2->subdev.name),
		 "%s", m2m2->name);
	v4l2_set_subdevdata(&m2m2->subdev, m2m2);
	m2m2->subdev.ctrl_handler = m2m2->ctrl_handler;
	r = v4l2_device_register_subdev(&m2m2->v4l2_dev, &m2m2->subdev);
	if (r) {
		dev_err(m2m2->dev, "failed initialize subdev (%d)\n", r);
		goto fail_subdev;
	}
	r = v4l2_device_register_subdev_nodes(&m2m2->v4l2_dev);
	if (r) {
		dev_err(m2m2->dev, "failed to register subdevs (%d)\n", r);
		goto fail_subdevs;
	}

	/* Create video nodes and links */
	for (i = 0; i < m2m2->num_nodes; i++) {
		struct ipu3_mem2mem2_node *node = &m2m2->nodes[i];
		struct video_device *vdev = &node->vdev;
		struct vb2_queue *vbq = &node->vbq;
		struct v4l2_mbus_framefmt *fmt;
		u32 flags;

		/* Initialize miscellaneous variables */
		mutex_init(&node->lock);
		INIT_LIST_HEAD(&node->buffers);

		/* Initialize formats to default values */
		for (j = 0; j < ARRAY_SIZE(node->pad_fmt); j++) {
			fmt = &node->pad_fmt[j];
			fmt->width = 352;
			fmt->height = 288;
			fmt->code = MEDIA_BUS_FMT_UYVY8_2X8;
			fmt->field = V4L2_FIELD_NONE;
			fmt->colorspace = V4L2_COLORSPACE_RAW;
			fmt->ycbcr_enc = V4L2_YCBCR_ENC_DEFAULT;
			fmt->quantization = V4L2_QUANTIZATION_DEFAULT;
			fmt->xfer_func = V4L2_XFER_FUNC_DEFAULT;
		}
		fmt = &node->pad_fmt[V4L2_SUBDEV_FORMAT_ACTIVE];
		node->vdev_fmt.type = node->output ?
		    V4L2_BUF_TYPE_VIDEO_OUTPUT : V4L2_BUF_TYPE_VIDEO_CAPTURE;
		node->vdev_fmt.fmt.pix.width = fmt->width;
		node->vdev_fmt.fmt.pix.height = fmt->height;
		node->vdev_fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_YUYV;
		node->vdev_fmt.fmt.pix.field = fmt->field;
		node->vdev_fmt.fmt.pix.bytesperline = fmt->width * 2;
		node->vdev_fmt.fmt.pix.sizeimage =
		    node->vdev_fmt.fmt.pix.bytesperline * fmt->height;
		node->vdev_fmt.fmt.pix.colorspace = fmt->colorspace;
		node->vdev_fmt.fmt.pix.priv = 0;
		node->vdev_fmt.fmt.pix.flags = 0;
		node->vdev_fmt.fmt.pix.ycbcr_enc = fmt->ycbcr_enc;
		node->vdev_fmt.fmt.pix.quantization = fmt->quantization;
		node->vdev_fmt.fmt.pix.xfer_func = fmt->xfer_func;

		/* Initialize media entities */
#if LINUX_VERSION_CODE < KERNEL_VERSION(4, 5, 0)
		r = media_entity_init(&vdev->entity, 1, &node->vdev_pad, 0);
#else
		r = media_entity_pads_init(&vdev->entity, 1, &node->vdev_pad);
#endif
		if (r) {
			dev_err(m2m2->dev,
				"failed initialize media entity (%d)\n", r);
			goto fail_vdev_media_entity;
		}
		node->vdev_pad.flags = node->output ?
		    MEDIA_PAD_FL_SOURCE : MEDIA_PAD_FL_SINK;
		vdev->entity.ops = NULL;

		/* Initialize vbq */
		vbq->type = node->output ?
		    V4L2_BUF_TYPE_VIDEO_OUTPUT : V4L2_BUF_TYPE_VIDEO_CAPTURE;
		vbq->io_modes = VB2_USERPTR | VB2_MMAP;
		vbq->ops = &mem2mem2_vb2_ops;
		vbq->mem_ops = m2m2->vb2_mem_ops;
		if (m2m2->buf_struct_size <= 0)
			m2m2->buf_struct_size =
			    sizeof(struct ipu3_mem2mem2_buffer);
		vbq->buf_struct_size = m2m2->buf_struct_size;
		vbq->timestamp_flags = V4L2_BUF_FLAG_TIMESTAMP_MONOTONIC;
		vbq->min_buffers_needed = 0;	/* Can streamon w/o buffers */
		vbq->drv_priv = m2m2;
		vbq->lock = &node->lock;
		r = vb2_queue_init(vbq);
		if (r) {
			dev_err(m2m2->dev,
				"failed to initialize video queue (%d)\n", r);
			goto fail_vdev;
		}

		/* Initialize vdev */
		strlcpy(vdev->name, node->name, sizeof(vdev->name));
		vdev->release = video_device_release_empty;
		vdev->fops = &m2m2->v4l2_file_ops;
		vdev->ioctl_ops = &mem2mem2_v4l2_ioctl_ops;
		vdev->lock = &node->lock;
		vdev->v4l2_dev = &m2m2->v4l2_dev;
		vdev->queue = &node->vbq;
		vdev->vfl_dir = node->output ? VFL_DIR_TX : VFL_DIR_RX;
		video_set_drvdata(vdev, m2m2);
		r = video_register_device(vdev, VFL_TYPE_GRABBER, -1);
		if (r) {
			dev_err(m2m2->dev,
				"failed to register video device (%d)\n", r);
			goto fail_vdev;
		}

		/* Create link between video node and the subdev pad */
		flags = 0;
		if (node->enabled)
			flags |= MEDIA_LNK_FL_ENABLED;
		if (node->immutable)
			flags |= MEDIA_LNK_FL_IMMUTABLE;
		if (node->output) {
#if LINUX_VERSION_CODE < KERNEL_VERSION(4, 5, 0)
			r = media_entity_create_link(
#else
			r = media_create_pad_link(
#endif
							 &vdev->entity, 0,
							 &m2m2->subdev.entity,
							 i, flags);
		} else {
#if LINUX_VERSION_CODE < KERNEL_VERSION(4, 5, 0)
			r = media_entity_create_link(
#else
			r = media_create_pad_link(
#endif
							 &m2m2->subdev.entity,
							 i, &vdev->entity, 0,
							 flags);
		}
		if (r)
			goto fail_link;

	}

	return 0;

	for (; i >= 0; i--) {
fail_link:
		video_unregister_device(&m2m2->nodes[i].vdev);
fail_vdev:
		media_entity_cleanup(&m2m2->nodes[i].vdev.entity);
fail_vdev_media_entity:
		mutex_destroy(&m2m2->nodes[i].lock);
	}
fail_subdevs:
	v4l2_device_unregister_subdev(&m2m2->subdev);
fail_subdev:
	media_entity_cleanup(&m2m2->subdev.entity);
fail_media_entity:
	kfree(m2m2->subdev_pads);
fail_subdev_pads:
	v4l2_device_unregister(&m2m2->v4l2_dev);
fail_v4l2_dev:
	media_device_unregister(&m2m2->media_dev);
fail_media_dev:

	return r;
}
EXPORT_SYMBOL_GPL(ipu3_mem2mem2_register);

int ipu3_mem2mem2_unregister(struct ipu3_mem2mem2_device *m2m2)
{
	int i;

	for (i = 0; i < m2m2->num_nodes; i++) {
		video_unregister_device(&m2m2->nodes[i].vdev);
		media_entity_cleanup(&m2m2->nodes[i].vdev.entity);
		mutex_destroy(&m2m2->nodes[i].lock);
	}

	v4l2_device_unregister_subdev(&m2m2->subdev);
	media_entity_cleanup(&m2m2->subdev.entity);
	kfree(m2m2->subdev_pads);
	v4l2_device_unregister(&m2m2->v4l2_dev);
	media_device_unregister(&m2m2->media_dev);

	return 0;
}
EXPORT_SYMBOL_GPL(ipu3_mem2mem2_unregister);

void ipu3_mem2mem2_buffer_done(struct vb2_buffer *vb,
			       enum vb2_buffer_state state)
{
	struct ipu3_mem2mem2_buffer *b =
	    container_of(vb, struct ipu3_mem2mem2_buffer, vbb.vb2_buf);

	list_del(&b->list);
	vb2_buffer_done(&b->vbb.vb2_buf, state);
};
EXPORT_SYMBOL_GPL(ipu3_mem2mem2_buffer_done);
