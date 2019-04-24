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

#include <linux/device.h>
#include <linux/types.h>
#include <linux/videodev2.h>
#include <media/v4l2-ctrls.h>
#include <media/videobuf2-core.h>
#include <media/v4l2-subdev.h>

#define MTK_CAM_DEV_NODES			11
#define MTK_CAM_DEV_FRAME_BUNDLE_BUFFER_MAX	MTK_CAM_DEV_NODES

struct mtk_cam_dev;

/*
 * struct mtk_cam_dev_node_desc - node attributes
 *
 * @id:		 id of the context queue
 * @name:	 media entity name
 * @description: descritpion of node
 * @cap:	 mapped to V4L2 capabilities
 * @buf_type:	 mapped to V4L2 buffer type
 * @dma_port:	 the dma port associated to the buffer
 * @link_flags:	 default media link flags
 * @smem_alloc:	 using the cam_smem_drv as alloc ctx or not
 * @capture:	 true for capture queue (device to user)
 *		 false for output queue (from user to device)
 * @image:	 true for image node, false for meta node
 * @num_fmts:	 the number of supported formats
 * @default_fmt_idx: default format of this node
 * @max_buf_count: maximum V4L2 buffer count
 * @ioctl_ops:  mapped to v4l2_ioctl_ops
 * @fmts:	supported format
 *
 */
struct mtk_cam_dev_node_desc {
	u8 id;
	char *name;
	char *description;
	u32 cap;
	u32 buf_type;
	u32 dma_port;
	u32 link_flags;
	u8 smem_alloc:1;
	u8 capture:1;
	u8 image:1;
	u8 num_fmts;
	u8 default_fmt_idx;
	u8 max_buf_count;
	const struct v4l2_ioctl_ops *ioctl_ops;
	struct v4l2_format *fmts;
};

/* Attributes setup by device owner */
struct mtk_cam_dev_queues_setting {
	struct mtk_cam_dev_node_desc *output_node_descs;
	unsigned int total_output_nodes;
	struct mtk_cam_dev_node_desc *capture_node_descs;
	unsigned int total_capture_nodes;
};

struct mtk_cam_dev_start_param {
	int request_fd;
	struct mtk_cam_dev_buffer*
		buffers[MTK_CAM_DEV_FRAME_BUNDLE_BUFFER_MAX];
};

struct mtk_cam_dev_finish_param {
	int request_fd;
	unsigned int frame_seq_no;
	unsigned int state;
	struct list_head *list_buf;
};

/* For v4l2 event data, must smaller than 64 bytes */
struct mtk_cam_dev_stat_event_data {
	__u32 frame_seq_no;
	__u32 meta0_vb2_index;
	__u32 meta1_vb2_index;
	__u32 irq_status_mask;
	__u32 dma_status_mask;
};

int mtk_cam_dev_core_queue_setup(struct mtk_cam_dev *cam_dev,
				 struct mtk_cam_dev_queues_setting *setting);
int mtk_cam_dev_core_job_finish(struct mtk_cam_dev *cam_dev,
				struct mtk_cam_dev_finish_param *param);
int mtk_cam_dev_queue_event_dev_state(struct mtk_cam_dev *cam_dev,
				      struct mtk_cam_dev_stat_event_data *stat);
void mtk_cam_dev_fmt_set_img(struct device *dev,
			     struct v4l2_pix_format_mplane *dest_fmt,
			     struct v4l2_pix_format_mplane *src_fmt,
			     unsigned int node_id);
struct v4l2_format *
mtk_cam_dev_find_fmt(struct mtk_cam_dev_node_desc *queue_desc, u32 format);
void mtk_cam_dev_load_default_fmt(struct device *dev,
				  struct mtk_cam_dev_node_desc *queue,
				  struct v4l2_format *dest_fmt);
void mtk_cam_dev_cal_mplane_pix_fmt(struct device *dev,
				    struct v4l2_pix_format_mplane *dest_fmt,
				    unsigned int node_id);
#endif /*__MTK_CAM_CTX_H__*/
