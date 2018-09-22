/* SPDX-License-Identifier: GPL-2.0 */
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

#ifndef __MTK_CAM_CTX_H__
#define __MTK_CAM_CTX_H__

#include <linux/types.h>
#include <linux/videodev2.h>
#include <media/v4l2-ctrls.h>
#include <media/videobuf2-core.h>
#include <media/v4l2-subdev.h>
#include "mtk_cam-v4l2-util.h"

#define MTK_CAM_CTX_QUEUES			16
#define MTK_CAM_CTX_FRAME_BUNDLE_BUFFER_MAX	MTK_CAM_CTX_QUEUES
#define MTK_CAM_CTX_DESC_MAX			MTK_CAM_CTX_QUEUES

struct mtk_cam_ctx;
struct mtk_cam_ctx_open_param;
struct mtk_cam_ctx_start_param;
struct mtk_cam_ctx_finish_param;

/*
 * struct mtk_cam_ctx_queue_desc - queue attributes
 *				setup by device context owner
 * @id:		id of the context queue
 * @name:		media entity name
 * @capture:	true for capture queue (device to user)
 *				false for output queue (from user to device)
 * @image:		Using the cam_smem_drv as alloc ctx or not
 * @smem_alloc:	true for image, false for meta data
 * @dma_port:	the dma port associated to the buffer
 * @mtk_cam_ctx_format:	supported format
 * @num_fmts:	the number of supported formats
 * @default_fmt_idx: default format of this queue
 */
struct mtk_cam_ctx_queue_desc {
	int id;
	char *name;
	int capture;
	int image;
	int smem_alloc;
	unsigned int dma_port;
	struct mtk_cam_ctx_format *fmts;
	int num_fmts;
	int default_fmt_idx;
	int max_buf_count;
};

struct mtk_cam_ctx_format {
	union {
		struct v4l2_meta_format meta;
		struct v4l2_pix_format_mplane img;
	} fmt;
};

union mtk_v4l2_fmt {
	struct v4l2_pix_format_mplane pix_mp;
	struct v4l2_meta_format	meta;
};

/* Attributes setup by device context owner */
struct mtk_cam_ctx_queues_setting {
	struct mtk_cam_ctx_queue_desc *output_queue_descs;
	int total_output_queues;
	struct mtk_cam_ctx_queue_desc *capture_queue_descs;
	int total_capture_queues;
};

struct mtk_cam_ctx_queue {
	union mtk_v4l2_fmt fmt;
	struct mtk_cam_ctx_format *ctx_fmt;
	struct mtk_cam_ctx_queue_desc desc;
	struct v4l2_ctrl_handler ctrl_handler;
};

struct mtk_cam_ctx {
	struct platform_device *pdev;
	struct platform_device *smem_pdev;
	char *device_name;
	unsigned int dev_node_num;
	struct mtk_cam_ctx_queue queue[MTK_CAM_CTX_QUEUES];
	struct v4l2_ctrl_handler ctrl_handler;
	int streaming;
	void *default_vb2_alloc_ctx;
	void *smem_vb2_alloc_ctx;
	struct v4l2_subdev_fh *fh;
	int request_fd;
	int request_count;
};

struct mtk_cam_ctx_open_param {
	unsigned int enabled_dma_ports;
};

struct mtk_cam_ctx_start_param {
	unsigned int request_fd;
	struct mtk_cam_dev_buffer*
		buffers[MTK_CAM_CTX_FRAME_BUNDLE_BUFFER_MAX];
};

struct mtk_cam_ctx_finish_param {
	struct list_head *list_buf;
	unsigned int request_fd;
	unsigned int frame_seq_no;
	unsigned int state;
};

int mtk_cam_ctx_core_queue_setup
	(struct mtk_cam_ctx *ctx,
	 struct mtk_cam_ctx_queues_setting *queues_setting);
int mtk_cam_ctx_core_job_finish(struct mtk_cam_ctx *ctx,
				struct mtk_cam_ctx_finish_param *param);
int mtk_cam_ctx_queue_event_dev_state
	(struct mtk_cam_ctx *dev_ctx,
	 struct mtk_cam_dev_stat_event_data *stat);
int mtk_cam_ctx_fmt_set_img
	(struct mtk_cam_ctx *dev_ctx, int queue_id,
	 struct v4l2_pix_format_mplane *user_fmt,
	 struct v4l2_pix_format_mplane *node_fmt);
int mtk_cam_ctx_load_default_fmt
	(struct device *dev,
	 struct mtk_cam_ctx_queue *queue,
	 struct v4l2_format *fmt_to_fill,
	 int queue_id);
int mtk_cam_ctx_streamon(struct mtk_cam_ctx *dev_ctx);
int mtk_cam_ctx_streamoff(struct mtk_cam_ctx *dev_ctx);
int mtk_cam_ctx_release(struct mtk_cam_ctx *dev_ctx);
int mtk_cam_ctx_open(struct mtk_cam_ctx *dev_ctx);
#endif /*__MTK_CAM_CTX_H__*/
