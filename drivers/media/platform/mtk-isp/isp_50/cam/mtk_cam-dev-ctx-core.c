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

static unsigned int align_packetd_out_size(__u32 size, unsigned int pix_mode,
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
		"main width(%d), fmt(0x%0x), pix_mode(%d), stride(%d)\n",
		width, fmt, pix_mode, stride);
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
		"packed width(%d), fmt(0x%0x), pix_mode(%d), stride(%d)\n",
		width, fmt, pix_mode, stride);

	return stride;
}

static __u32 cal_img_stride(struct device *dev, int queue_id, __u32 width,
			    __u32 fmt)
{
	/* Currently, only support one_pixel_mode */
	if (queue_id == MTK_CAM_CTX_P1_MAIN_STREAM_OUT)
		return cal_main_stream_stride(dev, width, fmt, one_pixel_mode);
	else if (queue_id == MTK_CAM_CTX_P1_PACKED_BIN_OUT)
		return cal_packed_out_stride(dev, width, fmt, one_pixel_mode);

	return 0;
}

static struct mtk_cam_ctx_format
*mtk_cam_ctx_find_fmt(struct mtk_cam_ctx_queue *queue, u32 format)
{
	int i;
	struct mtk_cam_ctx_format *ctx_fmt;

	pr_debug("fmt to find(%x)\n", format);
	for (i = 0; i < queue->desc.num_fmts; i++) {
		ctx_fmt = &queue->desc.fmts[i];
		if (queue->desc.image) {
			pr_debug("idx(%d), pixelformat(%x), fmt(%x)\n",
				 i, ctx_fmt->fmt.img.pixelformat, format);
			if (ctx_fmt->fmt.img.pixelformat == format)
				return ctx_fmt;
		} else {
			if (ctx_fmt->fmt.meta.dataformat == format)
				return ctx_fmt;
		}
	}

	return NULL;
}

/* The helper to configure the device context */
int mtk_cam_ctx_core_queue_setup(struct mtk_cam_ctx *ctx,
				 struct mtk_cam_ctx_queues_setting *setting)
{
	int queue_idx = 0;
	int i = 0;

	/* Setup the output queue */
	for (i = 0; i < setting->total_output_queues; i++) {
		struct mtk_cam_ctx_queue_desc *queue_desc =
			&setting->output_queue_descs[i];
		ctx->queue[queue_idx].desc = *queue_desc;
		queue_idx++;
	}

	/* Setup the capture queue */
	for (i = 0; i < setting->total_capture_queues; i++) {
		struct mtk_cam_ctx_queue_desc *queue_desc =
			&setting->capture_queue_descs[i];
		ctx->queue[queue_idx].desc = *queue_desc;
		queue_idx++;
	}
	ctx->dev_node_num = queue_idx;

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
	struct mtk_cam_dev_stat_event_data *evt_stat_data =
		(void *)event.u.data;

	memset(&event, 0, sizeof(event));
	evt_stat_data->frame_seq_no = stat->frame_seq_no;
	evt_stat_data->irq_status_mask = stat->irq_status_mask;
	evt_stat_data->dma_status_mask = stat->dma_status_mask;

	event.type = V4L2_EVENT_MTK_CAM_ENGINE_STATE;
	v4l2_event_queue_fh(&dev_ctx->fh->vfh, &event);

	memset(&event, 0, sizeof(event));
	event.type = V4L2_EVENT_FRAME_SYNC;
	event.u.frame_sync.frame_sequence = stat->frame_seq_no;
	v4l2_event_queue(cam_dev->mem2mem2.subdev.devnode, &event);

	return 0;
}

static void set_img_fmt(struct device *dev,
			struct v4l2_pix_format_mplane *mfmt_to_fill,
			struct mtk_cam_ctx_format *ctx_fmt,
			int queue_id)
{
	int i;
	__u32 bpl, sizeimage, imagsize;

	mfmt_to_fill->pixelformat = ctx_fmt->fmt.img.pixelformat;
	mfmt_to_fill->num_planes = ctx_fmt->fmt.img.num_planes;

	dev_dbg(dev, "%s: Fmt(0x%x),w(%d),h(%d)\n",
		__func__,
		mfmt_to_fill->pixelformat,
		mfmt_to_fill->width,
		mfmt_to_fill->height);

	/* Todo: checks on camera capability resolution */
	imagsize = 0;
	for (i = 0 ; i < mfmt_to_fill->num_planes; ++i) {
		bpl = cal_img_stride(dev,
				     queue_id,
				     mfmt_to_fill->width,
				     mfmt_to_fill->pixelformat);
		sizeimage = bpl * mfmt_to_fill->height;
		imagsize += sizeimage;
		mfmt_to_fill->plane_fmt[i].bytesperline = bpl;
		mfmt_to_fill->plane_fmt[i].sizeimage = sizeimage;
		dev_dbg(dev, "plane(%d):bpl(%d),sizeimage(%u)\n",
			i,  bpl, mfmt_to_fill->plane_fmt[i].sizeimage);
	}
	if (mfmt_to_fill->num_planes == 1)
		mfmt_to_fill->plane_fmt[0].sizeimage = imagsize;
}

static void set_meta_fmt(struct v4l2_meta_format *metafmt_to_fill,
			 struct mtk_cam_ctx_format *ctx_fmt)
{
	metafmt_to_fill->dataformat = ctx_fmt->fmt.meta.dataformat;
	metafmt_to_fill->buffersize = ctx_fmt->fmt.meta.buffersize;
}

/* Get the default format setting */
int mtk_cam_ctx_load_default_fmt(struct device *dev,
				 struct mtk_cam_ctx_queue *queue,
				 struct v4l2_format *fmt_to_fill,
				 int queue_id)
{
	struct mtk_cam_ctx_format *ctx_fmt;

	if (queue->desc.num_fmts == 0)
		return -EINVAL;

	ctx_fmt	= &queue->desc.fmts[queue->desc.default_fmt_idx];

	/* Check the type of the buffer */
	if (queue->desc.image) {
		struct v4l2_pix_format_mplane *node_fmt =
			&fmt_to_fill->fmt.pix_mp;

		if (queue->desc.capture) {
			fmt_to_fill->type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
			node_fmt->width = ctx_fmt->fmt.img.width;
			node_fmt->height = ctx_fmt->fmt.img.height;
		} else {
			fmt_to_fill->type = V4L2_BUF_TYPE_VIDEO_OUTPUT_MPLANE;
			node_fmt->width = ctx_fmt->fmt.img.width;
			node_fmt->height = ctx_fmt->fmt.img.height;
		}
		set_img_fmt(dev, node_fmt, ctx_fmt, queue_id);
	}	else {
		/* meta buffer type */
		struct v4l2_meta_format *node_fmt = &fmt_to_fill->fmt.meta;

		if (queue->desc.capture)
			fmt_to_fill->type = V4L2_BUF_TYPE_META_CAPTURE;
		else
			fmt_to_fill->type = V4L2_BUF_TYPE_META_OUTPUT;
		set_meta_fmt(node_fmt, ctx_fmt);
	}
	return 0;
}

int mtk_cam_ctx_fmt_set_img(struct mtk_cam_ctx *dev_ctx,
			    int queue_id,
			    struct v4l2_pix_format_mplane *user_fmt,
			    struct v4l2_pix_format_mplane *node_fmt)
{
	struct mtk_cam_ctx_queue *queue;
	struct mtk_cam_ctx_format *ctx_fmt;

	if (!user_fmt || !node_fmt)
		return -EINVAL;

	if (queue_id >= dev_ctx->dev_node_num) {
		dev_err(&dev_ctx->pdev->dev, "Invalid queue id:%d\n", queue_id);
		return -EINVAL;
	}
	queue = &dev_ctx->queue[queue_id];

	ctx_fmt = mtk_cam_ctx_find_fmt(queue, user_fmt->pixelformat);
	if (!ctx_fmt)
		return -EINVAL;

	queue->ctx_fmt = ctx_fmt;
	node_fmt->width = user_fmt->width;
	node_fmt->height = user_fmt->height;
	set_img_fmt(&dev_ctx->pdev->dev, node_fmt, ctx_fmt, queue_id);
	*user_fmt = *node_fmt;

	return 0;
}

int mtk_cam_ctx_streamon(struct mtk_cam_ctx *dev_ctx)
{
	struct device *dev = &dev_ctx->pdev->dev;
	int ret;

	if (dev_ctx->streaming) {
		dev_warn(dev, "stream on failed, dev(0x%llx), already stream on\n",
			 (long long)dev);
		return -EBUSY;
	}

	dev_dbg(dev, "streamon: dev(0x%llx)\n", (long long)dev);
	ret = mtk_isp_streamon(dev);
	if (ret) {
		dev_err(dev, "streamon: dev(0x%llx) failed, notified by context\n",
			(long long)dev);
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
		dev_warn(dev, "dev(0x%llx) is already stream off\n",
			 (long long)dev);
		return -EBUSY;
	}

	dev_dbg(dev, "streamoff: dev(0x%llx)\n",
		(long long)dev);
	ret = mtk_isp_streamoff(dev);

	if (ret) {
		dev_warn(dev, "dev(0x%llx) streamoff: failed\n",
			 (long long)dev);
		return -EBUSY;
	}
	dev_ctx->streaming = false;

	return 0;
}

int mtk_cam_ctx_open(struct mtk_cam_ctx *dev_ctx)
{
	struct mtk_cam_dev *isp_dev = mtk_cam_ctx_to_dev(dev_ctx);
	struct device *dev = &dev_ctx->pdev->dev;
	struct mtk_cam_ctx_open_param params = {0};
	int i = 0;

	if (!dev_ctx)
		return -EINVAL;

	/* Get the enabled DMA ports */
	for (i = 0; i < isp_dev->ctx.dev_node_num; i++) {
		if (isp_dev->mem2mem2.nodes[i].enabled)
			params.enabled_dma_ports |=
				dev_ctx->queue[i].desc.dma_port;
	}

	dev_ctx->request_fd = -1;
	dev_ctx->request_count = 0;

	dev_dbg(dev, "open device: (0x%llx)\n", (long long)dev);

	mtk_isp_open(dev, &params);

	return 0;
}

int mtk_cam_ctx_release(struct mtk_cam_ctx *dev_ctx)
{
	struct device *dev = &dev_ctx->pdev->dev;

	if (!dev_ctx)
		return -EINVAL;

	dev_dbg(dev, "release: (0x%llx)\n", (long long)dev);
	mtk_isp_release(dev);
	return 0;
}
