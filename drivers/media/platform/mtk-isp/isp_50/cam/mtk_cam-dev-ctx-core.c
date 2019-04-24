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
#include "mtk_cam-ctx.h"
#include "mtk_cam-dev.h"
#include "mtk_cam-v4l2-util.h"
#include "mtk_cam-smem.h"

static __u32 get_pixel_byte_by_fmt(__u32 pix_fmt)
{
	switch (pix_fmt) {
	case V4L2_PIX_FMT_MTISP_B8:
	case V4L2_PIX_FMT_MTISP_F8:
		return 8;
	case V4L2_PIX_FMT_MTISP_B10:
	case V4L2_PIX_FMT_MTISP_F10:
		return 10;
	case V4L2_PIX_FMT_MTISP_B12:
	case V4L2_PIX_FMT_MTISP_F12:
		return 12;
	case V4L2_PIX_FMT_MTISP_B14:
	case V4L2_PIX_FMT_MTISP_F14:
		return 14;
	case V4L2_PIX_FMT_MTISP_U8:
	case V4L2_PIX_FMT_MTISP_U10:
	case V4L2_PIX_FMT_MTISP_U12:
	case V4L2_PIX_FMT_MTISP_U14:
		return 16;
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
				    __u32 pix_fmt,
				    __u32 pix_mode)
{
	__u32 stride;
	__u32 pixel_byte = get_pixel_byte_by_fmt(pix_fmt);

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
				   __u32 pix_fmt,
				   __u32 pix_mode)
{
	__u32 stride;
	__u32 pixel_byte = get_pixel_byte_by_fmt(pix_fmt);

	width = ALIGN(width, 4);
	stride = DIV_ROUND_UP(width * 3, 2);
	stride = DIV_ROUND_UP(stride * pixel_byte, 8);
	/* expand stride, instead of shrink width */
	stride = align_packetd_out_size(stride, pix_mode, pix_fmt);

	dev_dbg(dev,
		"packed width:%d, pix_mode:%d, stride:%d\n",
		width, pix_mode, stride);

	return stride;
}

static __u32 cal_img_stride(struct device *dev,
			    int node_id,
			    __u32 width,
			    __u32 pix_fmt)
{
	__u32 bpl;

	/* Currently, only support one_pixel_mode */
	if (node_id == MTK_CAM_P1_MAIN_STREAM_OUT)
		bpl = cal_main_stream_stride(dev, width, pix_fmt,
					     one_pixel_mode);
	else if (node_id == MTK_CAM_P1_PACKED_BIN_OUT)
		bpl = cal_packed_out_stride(dev, width, pix_fmt,
					    one_pixel_mode);

	/* For DIP HW constrained, it needs 4 byte alignment */
	bpl = ALIGN(bpl, 4);

	return bpl;
}

struct v4l2_format *
mtk_cam_dev_find_fmt(struct mtk_cam_dev_node_desc *desc, u32 format)
{
	unsigned int i;
	struct v4l2_format *dev_fmt;

	for (i = 0; i < desc->num_fmts; i++) {
		dev_fmt = &desc->fmts[i];
		if (dev_fmt->fmt.pix_mp.pixelformat == format)
			return dev_fmt;
	}

	return NULL;
}

/* The helper to configure the device context */
int mtk_cam_dev_core_queue_setup(struct mtk_cam_dev *cam_dev,
				 struct mtk_cam_dev_queues_setting *setting)
{
	unsigned int i, node_idx;

	node_idx = 0;

	/* Setup the output queue */
	for (i = 0; i < setting->total_output_nodes; i++)
		cam_dev->mem2mem2_nodes[node_idx++].desc =
			setting->output_node_descs[i];

	/* Setup the capture queue */
	for (i = 0; i < setting->total_capture_nodes; i++)
		cam_dev->mem2mem2_nodes[node_idx++].desc =
			setting->capture_node_descs[i];

	cam_dev->dev_node_num = node_idx;

	return 0;
}

int mtk_cam_dev_core_job_finish(struct mtk_cam_dev *cam_dev,
				struct mtk_cam_dev_finish_param *fram_param)
{
	struct mtk_cam_dev_buffer *buf, *b0;
	__u32 seq_no;

	seq_no = fram_param->frame_seq_no;

	if (!cam_dev->streaming)
		return 0;

	dev_dbg(&cam_dev->pdev->dev,
		"job recvied request fd(%d), frame_seq(%d) state(%d)\n",
		fram_param->request_fd,
		fram_param->frame_seq_no,
		fram_param->state);

	/*
	 * Set the buffer's VB2 status so that the user can dequeue
	 * the buffer.
	 */
	list_for_each_entry_safe(buf, b0, fram_param->list_buf, list) {
		if (buf->vbb.request_fd == -1)
			break;

		list_del(&buf->list);
		buf->vbb.vb2_buf.timestamp = ktime_get_ns();
		buf->vbb.sequence = seq_no;
		if (buf->vbb.vb2_buf.state == VB2_BUF_STATE_ACTIVE)
			vb2_buffer_done(&buf->vbb.vb2_buf, fram_param->state);
	}

	return 0;
}

int mtk_cam_dev_queue_event_dev_state(struct mtk_cam_dev *cam_dev,
				      struct mtk_cam_dev_stat_event_data *stat)
{
	struct v4l2_event event;

	memset(&event, 0, sizeof(event));
	event.type = V4L2_EVENT_FRAME_SYNC;
	event.u.frame_sync.frame_sequence = stat->frame_seq_no;
	v4l2_event_queue(cam_dev->subdev.devnode, &event);

	return 0;
}

/* Calcuate mplane pix format */
void mtk_cam_dev_cal_mplane_pix_fmt(struct device *dev,
				    struct v4l2_pix_format_mplane *dest_fmt,
				    unsigned int node_id)
{
	unsigned int i;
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

void mtk_cam_dev_fmt_set_img(struct device *dev,
			     struct v4l2_pix_format_mplane *dest_fmt,
			     struct v4l2_pix_format_mplane *src_fmt,
			     unsigned int node_id)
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

	mtk_cam_dev_cal_mplane_pix_fmt(dev, dest_fmt, node_id);
}

/* Get the default format setting */
void mtk_cam_dev_load_default_fmt(struct device *dev,
				  struct mtk_cam_dev_node_desc *queue_desc,
				  struct v4l2_format *dest)
{
	struct v4l2_format *default_fmt =
		&queue_desc->fmts[queue_desc->default_fmt_idx];

	dest->type = queue_desc->buf_type;

	/* Configure default format based on node type */
	if (queue_desc->image) {
		mtk_cam_dev_fmt_set_img(dev,
					&dest->fmt.pix_mp,
					&default_fmt->fmt.pix_mp,
					queue_desc->id);
	} else {
		dest->fmt.meta.dataformat = default_fmt->fmt.meta.dataformat;
		dest->fmt.meta.buffersize = default_fmt->fmt.meta.buffersize;
	}
}
