// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2018 Mediatek Corporation.
 * Copyright (c) 2017 Intel Corporation.
 * Copyright (C) 2017 Google, Inc.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License version
 * 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * MTK_CAM-dev is highly based on Intel IPU3 ImgU driver.
 *
 */

#include <linux/module.h>
#include <linux/device.h>
#include <linux/pm_runtime.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>
#include <linux/videodev2.h>
#include <media/v4l2-ioctl.h>
#include <media/v4l2-event.h>
#include <media/videobuf2-dma-contig.h>
#include "mtk_cam.h"
#include "mtk_cam-dev.h"
#include "mtk_cam-smem.h"
#include "mtk_cam-v4l2-util.h"

static const struct v4l2_ioctl_ops mtk_cam_v4l2_vcap_ioctl_ops = {
	.vidioc_querycap = mtk_cam_videoc_querycap,
	.vidioc_enum_framesizes = mtk_cam_enum_framesizes,
	.vidioc_enum_fmt_vid_cap_mplane = mtk_cam_videoc_enum_fmt,
	.vidioc_g_fmt_vid_cap_mplane = mtk_cam_videoc_g_fmt,
	.vidioc_s_fmt_vid_cap_mplane = mtk_cam_videoc_s_fmt,
	.vidioc_try_fmt_vid_cap_mplane = mtk_cam_videoc_try_fmt,
	.vidioc_enum_input = mtk_cam_vidioc_enum_input,
	.vidioc_g_input = mtk_cam_vidioc_g_input,
	.vidioc_s_input = mtk_cam_vidioc_s_input,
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
	.vidioc_subscribe_event = mtk_cam_vidioc_subscribe_event,
	.vidioc_unsubscribe_event = v4l2_event_unsubscribe,
};

static const struct v4l2_ioctl_ops mtk_cam_v4l2_vout_ioctl_ops = {
	.vidioc_querycap = mtk_cam_videoc_querycap,
	.vidioc_enum_framesizes = mtk_cam_enum_framesizes,
	.vidioc_enum_fmt_vid_out_mplane = mtk_cam_videoc_enum_fmt,
	.vidioc_g_fmt_vid_out_mplane = mtk_cam_videoc_g_fmt,
	.vidioc_s_fmt_vid_out_mplane = mtk_cam_videoc_s_fmt,
	.vidioc_try_fmt_vid_out_mplane = mtk_cam_videoc_try_fmt,
	.vidioc_enum_input = mtk_cam_vidioc_enum_input,
	.vidioc_g_input = mtk_cam_vidioc_g_input,
	.vidioc_s_input = mtk_cam_vidioc_s_input,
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

static  const struct v4l2_ioctl_ops mtk_cam_v4l2_meta_cap_ioctl_ops = {
	.vidioc_querycap = mtk_cam_videoc_querycap,
	.vidioc_enum_fmt_meta_cap = mtk_cam_meta_enum_format,
	.vidioc_g_fmt_meta_cap = mtk_cam_videoc_g_meta_fmt,
	.vidioc_s_fmt_meta_cap = mtk_cam_videoc_g_meta_fmt,
	.vidioc_try_fmt_meta_cap = mtk_cam_videoc_g_meta_fmt,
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

static  const struct v4l2_ioctl_ops mtk_cam_v4l2_meta_out_ioctl_ops = {
	.vidioc_querycap = mtk_cam_videoc_querycap,
	.vidioc_enum_fmt_meta_out = mtk_cam_meta_enum_format,
	.vidioc_g_fmt_meta_out = mtk_cam_videoc_g_meta_fmt,
	.vidioc_s_fmt_meta_out = mtk_cam_videoc_g_meta_fmt,
	.vidioc_try_fmt_meta_out = mtk_cam_videoc_g_meta_fmt,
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

static struct v4l2_format meta_fmts[] = {
	{
		.fmt.meta = {
			.dataformat = V4L2_META_FMT_MTISP_PARAMS,
			.buffersize = 128 * PAGE_SIZE,
		},
	},
	{
		.fmt.meta = {
			.dataformat = V4L2_META_FMT_MTISP_3A,
			.buffersize = 300 * PAGE_SIZE,
		},
	},
	{
		.fmt.meta = {
			.dataformat = V4L2_META_FMT_MTISP_AF,
			.buffersize = 160 * PAGE_SIZE,
		},
	},
	{
		.fmt.meta = {
			.dataformat = V4L2_META_FMT_MTISP_LCS,
			.buffersize = 72 * PAGE_SIZE,
		},
	},
	{
		.fmt.meta = {
			.dataformat = V4L2_META_FMT_MTISP_LMV,
			.buffersize = 256,
		},
	},
};

/* Need to update mtk_cam_dev_fmt_set_img for default format configuration */
static struct v4l2_format stream_out_fmts[] = {
	{
		.fmt.pix_mp = {
			.width = IMG_MAX_WIDTH,
			.height = IMG_MAX_HEIGHT,
			.pixelformat = V4L2_PIX_FMT_MTISP_B8,
			.field = V4L2_FIELD_NONE,
			.colorspace = V4L2_COLORSPACE_SRGB,
			.num_planes = 1,
		},
	},
	{
		.fmt.pix_mp = {
			.width = IMG_MAX_WIDTH,
			.height = IMG_MAX_HEIGHT,
			.pixelformat = V4L2_PIX_FMT_MTISP_B10,
			.field = V4L2_FIELD_NONE,
			.colorspace = V4L2_COLORSPACE_SRGB,
			.num_planes = 1,
		},
	},
	{
		.fmt.pix_mp = {
			.width = IMG_MAX_WIDTH,
			.height = IMG_MAX_HEIGHT,
			.pixelformat = V4L2_PIX_FMT_MTISP_B12,
			.field = V4L2_FIELD_NONE,
			.colorspace = V4L2_COLORSPACE_SRGB,
			.num_planes = 1,
		},
	},
	{
		.fmt.pix_mp = {
			.width = IMG_MAX_WIDTH,
			.height = IMG_MAX_HEIGHT,
			.pixelformat = V4L2_PIX_FMT_MTISP_B14,
			.field = V4L2_FIELD_NONE,
			.colorspace = V4L2_COLORSPACE_SRGB,
			.num_planes = 1,
		},
	},
};

static struct v4l2_format bin_out_fmts[] = {
	{
		.fmt.pix_mp = {
			.width = RRZ_MAX_WIDTH,
			.height = RRZ_MAX_HEIGHT,
			.pixelformat = V4L2_PIX_FMT_MTISP_F8,
			.field = V4L2_FIELD_NONE,
			.colorspace = V4L2_COLORSPACE_RAW,
			.num_planes = 1,
		},
	},
	{
		.fmt.pix_mp = {
			.width = RRZ_MAX_WIDTH,
			.height = RRZ_MAX_HEIGHT,
			.pixelformat = V4L2_PIX_FMT_MTISP_F10,
			.field = V4L2_FIELD_NONE,
			.colorspace = V4L2_COLORSPACE_RAW,
			.num_planes = 1,
		},
	},
	{
		.fmt.pix_mp = {
			.width = RRZ_MAX_WIDTH,
			.height = RRZ_MAX_HEIGHT,
			.pixelformat = V4L2_PIX_FMT_MTISP_F12,
			.field = V4L2_FIELD_NONE,
			.colorspace = V4L2_COLORSPACE_RAW,
			.num_planes = 1,
		},
	},
	{
		.fmt.pix_mp = {
			.width = RRZ_MAX_WIDTH,
			.height = RRZ_MAX_HEIGHT,
			.pixelformat = V4L2_PIX_FMT_MTISP_F14,
			.field = V4L2_FIELD_NONE,
			.colorspace = V4L2_COLORSPACE_RAW,
			.num_planes = 1,
		},
	},
};

static struct mtk_cam_dev_node_desc
	output_queues[MTK_CAM_P1_TOTAL_OUTPUT] = {
	{
		.id = MTK_CAM_P1_META_IN_0,
		.name = "meta input",
		.description = "ISP tuning parameters",
		.cap = V4L2_CAP_META_OUTPUT,
		.buf_type = V4L2_BUF_TYPE_META_OUTPUT,
		.link_flags = 0,
		.capture = false,
		.image = false,
		.smem_alloc = true,
		.fmts = meta_fmts,
		.num_fmts = ARRAY_SIZE(meta_fmts),
		.default_fmt_idx = 0,
		.max_buf_count = 10,
		.ioctl_ops = &mtk_cam_v4l2_meta_out_ioctl_ops,
	},
};

static struct mtk_cam_dev_node_desc
	capture_queues[MTK_CAM_P1_TOTAL_CAPTURE] = {
	{
		.id = MTK_CAM_P1_MAIN_STREAM_OUT,
		.name = "main stream",
		.cap = V4L2_CAP_VIDEO_CAPTURE_MPLANE,
		.buf_type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE,
		.link_flags = 0,
		.capture = true,
		.image = true,
		.smem_alloc = false,
		.dma_port = R_IMGO,
		.fmts = stream_out_fmts,
		.num_fmts = ARRAY_SIZE(stream_out_fmts),
		.default_fmt_idx = 0,
		.ioctl_ops = &mtk_cam_v4l2_vcap_ioctl_ops,
	},
	{
		.id = MTK_CAM_P1_PACKED_BIN_OUT,
		.name = "packed out",
		.cap = V4L2_CAP_VIDEO_CAPTURE_MPLANE,
		.buf_type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE,
		.link_flags = 0,
		.capture = true,
		.image = true,
		.smem_alloc = false,
		.dma_port = R_RRZO,
		.fmts = bin_out_fmts,
		.num_fmts = ARRAY_SIZE(bin_out_fmts),
		.default_fmt_idx = 1,
		.ioctl_ops = &mtk_cam_v4l2_vcap_ioctl_ops,
	},
	{
		.id = MTK_CAM_P1_META_OUT_0,
		.name = "partial meta 0",
		.description = "AE/AWB histogram",
		.cap = V4L2_CAP_META_CAPTURE,
		.buf_type = V4L2_BUF_TYPE_META_CAPTURE,
		.link_flags = 0,
		.capture = true,
		.image = false,
		.smem_alloc = false,
		.dma_port = R_AAO | R_FLKO | R_PSO,
		.fmts = meta_fmts,
		.num_fmts = ARRAY_SIZE(meta_fmts),
		.default_fmt_idx = 1,
		.max_buf_count = 5,
		.ioctl_ops = &mtk_cam_v4l2_meta_cap_ioctl_ops,
	},
	{
		.id = MTK_CAM_P1_META_OUT_1,
		.name = "partial meta 1",
		.description = "AF histogram",
		.cap = V4L2_CAP_META_CAPTURE,
		.buf_type = V4L2_BUF_TYPE_META_CAPTURE,
		.link_flags = 0,
		.capture = true,
		.image = false,
		.smem_alloc = false,
		.dma_port = R_AFO,
		.fmts = meta_fmts,
		.num_fmts = ARRAY_SIZE(meta_fmts),
		.default_fmt_idx = 2,
		.max_buf_count = 5,
		.ioctl_ops = &mtk_cam_v4l2_meta_cap_ioctl_ops,
	},
	{
		.id = MTK_CAM_P1_META_OUT_2,
		.name = "partial meta 2",
		.description = "Local contrast enhanced statistics",
		.cap = V4L2_CAP_META_CAPTURE,
		.buf_type = V4L2_BUF_TYPE_META_CAPTURE,
		.link_flags = MEDIA_LNK_FL_DYNAMIC,
		.capture = true,
		.image = false,
		.smem_alloc = false,
		.dma_port = R_LCSO,
		.fmts = meta_fmts,
		.num_fmts = ARRAY_SIZE(meta_fmts),
		.default_fmt_idx = 3,
		.max_buf_count = 10,
		.ioctl_ops = &mtk_cam_v4l2_meta_cap_ioctl_ops,
	},
	{
		.id = MTK_CAM_P1_META_OUT_3,
		.name = "partial meta 3",
		.description = "Local motion vector histogram",
		.cap = V4L2_CAP_META_CAPTURE,
		.buf_type = V4L2_BUF_TYPE_META_CAPTURE,
		.link_flags = MEDIA_LNK_FL_DYNAMIC,
		.capture = true,
		.image = false,
		.smem_alloc = false,
		.dma_port = R_LMVO,
		.fmts = meta_fmts,
		.num_fmts = ARRAY_SIZE(meta_fmts),
		.default_fmt_idx = 4,
		.max_buf_count = 10,
		.ioctl_ops = &mtk_cam_v4l2_meta_cap_ioctl_ops,
	},
};

static struct mtk_cam_dev_queues_setting queues_setting = {
	.output_node_descs = output_queues,
	.total_output_nodes = MTK_CAM_P1_TOTAL_OUTPUT,
	.capture_node_descs = capture_queues,
	.total_capture_nodes = MTK_CAM_P1_TOTAL_CAPTURE,
};

static struct platform_device *
mtk_cam_dev_of_find_smem_dev(struct platform_device *pdev)
{
	struct device_node *smem_dev_node;

	smem_dev_node = of_parse_phandle(pdev->dev.of_node,
					 "smem_device", 0);
	if (!smem_dev_node) {
		dev_err(&pdev->dev,
			"failed to find isp smem device for (%s)\n",
			pdev->name);
		return NULL;
	}

	dev_dbg(&pdev->dev, "smem of node found, try to discovery device\n");
	return of_find_device_by_node(smem_dev_node);
}

/* Initliaze a mtk_cam_dev representing a completed HW ISP device. */
static int mtk_cam_dev_init(struct mtk_cam_dev *cam_dev,
			    struct platform_device *pdev)
{
	int ret;

	/* v4l2 sub-device registration */
	dev_info(&cam_dev->pdev->dev, "mem2mem2.name: %s\n",
		 MTK_CAM_DEV_P1_NAME);
	ret = mtk_cam_mem2mem2_v4l2_register(cam_dev);
	if (ret) {
		dev_err(&cam_dev->pdev->dev,
			"failed to create V4L2 devices (%d)\n", ret);
		goto failed_mem2mem2;
	}

	ret = mtk_cam_v4l2_async_register(cam_dev);
	if (ret) {
		dev_err(&cam_dev->pdev->dev, "v4l2 async init failed\n");
		goto failed_async;
	}

	return 0;

failed_mem2mem2:
failed_async:
	return ret;
}

/* Get a free buffer from a video node */
static struct mtk_cam_dev_buffer *
mtk_cam_dev_get_pending_buf(struct mtk_cam_dev *cam_dev, int node)
{
	struct mtk_cam_dev_buffer *buf;
	struct mtk_cam_video_device *vdev;

	if (node > cam_dev->dev_node_num || node < 0) {
		dev_err(&cam_dev->pdev->dev, "Invalid mtk_cam_dev node.\n");
		return NULL;
	}
	vdev = &cam_dev->mem2mem2_nodes[node];

	spin_lock(&vdev->slock);
	buf = list_first_entry_or_null(&vdev->pending_list,
				       struct mtk_cam_dev_buffer,
				       list);
	if (!buf) {
		spin_unlock(&vdev->slock);
		return NULL;
	}

	list_del(&buf->list);
	spin_unlock(&vdev->slock);

	return buf;
}

int mtk_cam_dev_queue_req_buffers(struct mtk_cam_dev *cam_dev)
{
	unsigned int node;
	const int mtk_cam_dev_node_num = cam_dev->dev_node_num;
	struct device *dev = &cam_dev->pdev->dev;
	struct mtk_cam_dev_start_param s_param;
	struct mtk_cam_dev_buffer *buf;

	memset(&s_param, 0, sizeof(struct mtk_cam_dev_start_param));

	dev_dbg(dev, "%s\n", __func__);

	if (!cam_dev->streaming) {
		dev_warn(dev, "%s: stream off, no enqueue\n", __func__);
		return 0;
	}

	/*
	 * To check all buffers that are queued by request APIs.
	 */
	if (cam_dev->request_count) {
		dev_warn(dev, "%s: need other buffers(count:%d)\n",
			 __func__, cam_dev->request_count);
		return 0;
	}

	/* Check all enabled nodes to collect its buffer  */
	for (node = 0; node < mtk_cam_dev_node_num; node++) {
		if (!cam_dev->mem2mem2_nodes[node].enabled)
			continue;

		dev_dbg(dev, "Check node:%d, queue:%d\n",
			node, cam_dev->mem2mem2_nodes[node].enabled);

		buf = mtk_cam_dev_get_pending_buf(cam_dev, node);
		if (!buf) {
			dev_warn(dev, "No available buffer of enabled node %d\n",
				 node);
			continue;
		}

		if (buf->vbb.request_fd == -1) {
			dev_dbg(dev, "not a sync buffer");
			continue;
		}

		buf->daddr =
			vb2_dma_contig_plane_dma_addr(&buf->vbb.vb2_buf, 0);
		if (cam_dev->mem2mem2_nodes[node].desc.smem_alloc) {
			buf->scp_addr = mtk_cam_smem_iova_to_scp_addr
				(&cam_dev->smem_pdev->dev,
				buf->daddr);
		} else {
			buf->scp_addr = 0;
		}

		dev_dbg(dev,
			"frame request_fd(%d) vb2_buf_idx(%d) state(%d) daddr:0x%pK scp_addr:0x%pK",
			buf->vbb.request_fd,
			buf->vbb.vb2_buf.index,
			buf->vbb.vb2_buf.state,
			buf->daddr,
			buf->scp_addr);

		if (buf->vbb.request_fd > 0 && s_param.request_fd == 0)
			s_param.request_fd = buf->vbb.request_fd;

		s_param.buffers[node] = buf;
	}

	/* Trigger en-queued job to driver */
	mtk_isp_req_enqueue(dev, &s_param);

	return 0;
}

int mtk_cam_dev_core_init(struct platform_device *pdev,
			  struct mtk_cam_dev *cam_dev)
{
	struct platform_device *smem_dev;

	smem_dev = mtk_cam_dev_of_find_smem_dev(pdev);
	if (!smem_dev) {
		dev_err(&pdev->dev, "failed to find smem_dev\n");
		return -EINVAL;
	}

	cam_dev->pdev = pdev;
	cam_dev->smem_pdev = smem_dev;

	mtk_cam_dev_core_queue_setup(cam_dev, &queues_setting);
	mtk_cam_dev_init(cam_dev, pdev);

	return 0;
}

int mtk_cam_dev_core_release(struct platform_device *pdev,
			     struct mtk_cam_dev *cam_dev)
{
	mtk_cam_v4l2_async_unregister(cam_dev);
	mtk_cam_v4l2_unregister(cam_dev);

	return 0;
}
