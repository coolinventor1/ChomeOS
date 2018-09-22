// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2018 MediaTek Inc.
 * Author: Frederic Chen <frederic.chen@mediatek.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */

#include <linux/device.h>
#include <linux/platform_device.h>
#include <media/videobuf2-dma-contig.h>
#include <linux/dma-mapping.h>
#include <media/v4l2-event.h>

#include "mtk_cam.h"
#include "mtk_cam-dev.h"
#include "mtk_cam-v4l2-util.h"
#include "mtk_cam-smem.h"

static __u32 get_pixel_byte_by_fmt(__u32 fmt)
{
	switch (fmt) {
	case V4L2_PIX_FMT_MTISP_U8:
	case V4L2_PIX_FMT_MTISP_B8:
	case V4L2_PIX_FMT_MTISP_F8:
		return 8;
	case V4L2_PIX_FMT_MTISP_U10:
	case V4L2_PIX_FMT_MTISP_B10:
	case V4L2_PIX_FMT_MTISP_F10:
		return 10;
	case V4L2_PIX_FMT_MTISP_U12:
	case V4L2_PIX_FMT_MTISP_B12:
	case V4L2_PIX_FMT_MTISP_F12:
		return 12;
	case V4L2_PIX_FMT_MTISP_U14:
	case V4L2_PIX_FMT_MTISP_B14:
	case V4L2_PIX_FMT_MTISP_F14:
		return 14;
	default:
		return 0;
	}
}

static __u32 align_main_stream_size(__u32 size, unsigned int pix_mode)
{
	switch (pix_mode) {
	case default_pixel_mode:
	case four_pixel_mode:
		return ALIGN(size, 8);
	case two_pixel_mode:
		return ALIGN(size, 4);
	case one_pixel_mode:
		return ALIGN(size, 2);
	default:
		break;
	}
	return 0;
}

static unsigned int align_packetd_out_size(__u32 size,
					   unsigned int pix_mode,
					   __u32 fmt)
{
	switch (pix_mode) {
	case default_pixel_mode:
	case four_pixel_mode:
		return ALIGN(size, 16);
	case two_pixel_mode:
		return ALIGN(size, 8);
	case one_pixel_mode:
		if (fmt == V4L2_PIX_FMT_MTISP_F10)
			return ALIGN(size, 4);
		else
			return ALIGN(size, 8);
	default:
		return ALIGN(size, 16);
	}
	return 0;
}

static __u32 cal_main_stream_stride(struct device *dev,
				    __u32 width,
				    __u32 fmt,
				    __u32 pix_mode)
{
	__u32 stride;
	__u32 pixel_byte = get_pixel_byte_by_fmt(fmt);

	width = ALIGN(width, 4);
	stride = ALIGN(DIV_ROUND_UP(width * pixel_byte, 8), 2);
	/* expand stride, instead of shrink width */
	stride = align_main_stream_size(stride, pix_mode);

	dev_dbg(dev,
		"main width:%d, pix_mode:%d, stride:%d\n",
		width, pix_mode, stride);
	return stride;
}

static __u32 cal_packed_out_stride(struct device *dev,
				   __u32 width,
				   __u32 fmt,
				   __u32 pix_mode)
{
	__u32 stride;
	__u32 pixel_byte = get_pixel_byte_by_fmt(fmt);

	width = ALIGN(width, 4);
	stride = DIV_ROUND_UP(width * 3, 2);
	stride = DIV_ROUND_UP(stride * pixel_byte, 8);
	/* expand stride, instead of shrink width */
	stride = align_packetd_out_size(stride, pix_mode, fmt);

	dev_dbg(dev,
		"packed width:%d, pix_mode:%d, stride:%d\n",
		width, pix_mode, stride);

	return stride;
}

static __u32 cal_img_stride(struct device *dev,
			    int node_id,
			    __u32 width,
			    __u32 fmt)
{
	/* Currently, only support one_pixel_mode */
	if (node_id == MTK_CAM_P1_MAIN_STREAM_OUT)
		return cal_main_stream_stride(dev, width, fmt, one_pixel_mode);
	else if (node_id == MTK_CAM_P1_PACKED_BIN_OUT)
		return cal_packed_out_stride(dev, width, fmt, one_pixel_mode);

	return 0;
}

struct v4l2_format *
mtk_cam_ctx_find_fmt(struct mtk_cam_ctx_node_desc *desc, u32 format)
{
	int i;
	struct v4l2_format *ctx_fmt;

	for (i = 0; i < desc->num_fmts; i++) {
		ctx_fmt = &desc->fmts[i];
		if (ctx_fmt->fmt.pix_mp.pixelformat == format)
			return ctx_fmt;
	}

	return NULL;
}

/* The helper to configure the device context */
int mtk_cam_ctx_core_queue_setup(struct mtk_cam_ctx *ctx,
				 struct mtk_cam_ctx_queues_setting *setting)
{
	int i;
	int node_idx;

	node_idx = 0;

	/* Setup the output queue */
	for (i = 0; i < setting->total_output_nodes; i++)
		ctx->descs[node_idx++] = setting->output_node_descs[i];

	/* Setup the capture queue */
	for (i = 0; i < setting->total_capture_nodes; i++)
		ctx->descs[node_idx++] = setting->capture_node_descs[i];

	ctx->dev_node_num = node_idx;

	return 0;
}

int mtk_cam_ctx_core_job_finish(struct mtk_cam_ctx *dev_ctx,
				struct mtk_cam_ctx_finish_param *fram_param)
{
	struct mtk_cam_dev_buffer *buf, *b0;

	if (!dev_ctx->streaming)
		return 0;

	dev_dbg(&dev_ctx->pdev->dev,
		"job recvied request fd(%d), frame_seq(%d) state(%d)\n",
		fram_param->request_fd,
		fram_param->frame_seq_no,
		fram_param->state);

	/*
	 * Set the buffer's VB2 status so that the user can dequeue
	 * the buffer.
	 */
	list_for_each_entry_safe(buf, b0, fram_param->list_buf, list) {
		list_del(&buf->list);
		buf->vbb.vb2_buf.timestamp = ktime_get_ns();
		buf->vbb.sequence = fram_param->frame_seq_no;
		vb2_buffer_done(&buf->vbb.vb2_buf, fram_param->state);
	}

	return 0;
}

int mtk_cam_ctx_queue_event_dev_state(struct mtk_cam_ctx *dev_ctx,
				      struct mtk_cam_dev_stat_event_data *stat)
{
	struct v4l2_event event;
	struct mtk_cam_dev *cam_dev = mtk_cam_ctx_to_dev(dev_ctx);

	memset(&event, 0, sizeof(event));
	event.type = V4L2_EVENT_FRAME_SYNC;
	event.u.frame_sync.frame_sequence = stat->frame_seq_no;
	v4l2_event_queue(cam_dev->subdev.devnode, &event);

	return 0;
}

/* Calcuate mplane pix format */
void mtk_cam_ctx_cal_mplane_pix_fmt(struct device *dev,
				    struct v4l2_pix_format_mplane *dest_fmt,
				    int node_id)
{
	int i;
	__u32 bpl, sizeimage, imagsize;

	imagsize = 0;
	for (i = 0 ; i < dest_fmt->num_planes; ++i) {
		bpl = cal_img_stride(dev,
				     node_id,
				     dest_fmt->width,
				     dest_fmt->pixelformat);
		sizeimage = bpl * dest_fmt->height;
		imagsize += sizeimage;
		dest_fmt->plane_fmt[i].bytesperline = bpl;
		dest_fmt->plane_fmt[i].sizeimage = sizeimage;
		memset(dest_fmt->plane_fmt[i].reserved,
		       0, sizeof(dest_fmt->plane_fmt[i].reserved));
		dev_dbg(dev, "plane:%d,bpl:%d,sizeimage:%u\n",
			i,  bpl, dest_fmt->plane_fmt[i].sizeimage);
	}
	if (dest_fmt->num_planes == 1)
		dest_fmt->plane_fmt[0].sizeimage = imagsize;
}

void mtk_cam_ctx_fmt_set_img(struct device *dev,
			     struct v4l2_pix_format_mplane *dest_fmt,
			     struct v4l2_pix_format_mplane *src_fmt,
			     int node_id)
{
	dest_fmt->width = src_fmt->width;
	dest_fmt->height = src_fmt->height;
	dest_fmt->pixelformat = src_fmt->pixelformat;
	dest_fmt->field = src_fmt->field;
	dest_fmt->colorspace = src_fmt->colorspace;
	dest_fmt->num_planes = src_fmt->num_planes;
	/* Use default */
	dest_fmt->ycbcr_enc = V4L2_YCBCR_ENC_DEFAULT;
	dest_fmt->quantization = V4L2_QUANTIZATION_DEFAULT;
	dest_fmt->xfer_func =
		V4L2_MAP_XFER_FUNC_DEFAULT(dest_fmt->colorspace);
	memset(dest_fmt->reserved, 0, sizeof(dest_fmt->reserved));

	dev_dbg(dev, "%s: Dest Fmt:%c%c%c%c, w*h:%d*%d\n",
		__func__,
		(dest_fmt->pixelformat & 0xFF),
		(dest_fmt->pixelformat >> 8) & 0xFF,
		(dest_fmt->pixelformat >> 16) & 0xFF,
		(dest_fmt->pixelformat >> 24) & 0xFF,
		dest_fmt->width,
		dest_fmt->height);

	mtk_cam_ctx_cal_mplane_pix_fmt(dev, dest_fmt, node_id);
}

/* Get the default format setting */
void mtk_cam_ctx_load_default_fmt(struct device *dev,
				  struct mtk_cam_ctx_node_desc *queue_desc,
				  struct v4l2_format *dest)
{
	struct v4l2_format *default_fmt =
		&queue_desc->fmts[queue_desc->default_fmt_idx];

	dest->type = queue_desc->buf_type;

	/* Configure default format based on node type */
	if (queue_desc->image) {
		mtk_cam_ctx_fmt_set_img(dev,
					&dest->fmt.pix_mp,
					&default_fmt->fmt.pix_mp,
					queue_desc->id);
	} else {
		dest->fmt.meta.dataformat = default_fmt->fmt.meta.dataformat;
		dest->fmt.meta.buffersize = default_fmt->fmt.meta.buffersize;
	}
}

int mtk_cam_ctx_streamon(struct mtk_cam_ctx *dev_ctx)
{
	struct device *dev = &dev_ctx->pdev->dev;
	int ret;

	if (dev_ctx->streaming) {
		dev_warn(dev, "dev(0x%pK), already stream on\n", dev);
		return -EBUSY;
	}

	dev_dbg(dev, "streamon: dev(0x%llx)\n", (long long)dev);
	ret = mtk_isp_streamon(dev);
	if (ret) {
		dev_err(dev, "streamon: dev(0x%pK) failed\n", dev);
		return -EBUSY;
	}
	dev_ctx->streaming = true;

	return ret;
}

int mtk_cam_ctx_streamoff(struct mtk_cam_ctx *dev_ctx)
{
	struct device *dev = &dev_ctx->pdev->dev;
	int ret;

	if (!dev_ctx)
		return -EINVAL;

	if (!dev_ctx->streaming) {
		dev_warn(dev, "dev(0x%pK) is already stream off\n", dev);
		return -EBUSY;
	}

	dev_dbg(dev, "streamoff: dev(0x%pK)\n", dev);
	ret = mtk_isp_streamoff(dev);

	if (ret) {
		dev_warn(dev, "dev(0x%pK) streamoff: failed\n", dev);
		return -EBUSY;
	}
	dev_ctx->streaming = false;

	return 0;
}

int mtk_cam_ctx_open(struct mtk_cam_ctx *dev_ctx)
{
	struct mtk_cam_dev *cam_dev = mtk_cam_ctx_to_dev(dev_ctx);
	struct device *dev = &dev_ctx->pdev->dev;
	struct mtk_cam_ctx_open_param params;
	int i;

	if (!dev_ctx)
		return -EINVAL;

	/* Get the enabled DMA ports */
	for (i = 0; i < cam_dev->ctx.dev_node_num; i++) {
		if (cam_dev->mem2mem2_nodes[i].enabled)
			params.enabled_dma_ports |=
				cam_dev->mem2mem2_nodes[i].desc->dma_port;
	}

	dev_ctx->request_fd = -1;
	dev_ctx->request_count = 0;

	dev_dbg(dev, "open device: (0x%pK)\n", dev);

	mtk_isp_open(dev, &params);

	return 0;
}

int mtk_cam_ctx_release(struct mtk_cam_ctx *dev_ctx)
{
	struct device *dev = &dev_ctx->pdev->dev;

	if (!dev_ctx)
		return -EINVAL;

	dev_dbg(dev, "release: (0x%pK)\n", dev);
	mtk_isp_release(dev);
	return 0;
}
