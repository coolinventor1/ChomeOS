/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2018 Mediatek Corporation.
 * Copyright (c) 2017 Intel Corporation.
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

#ifndef __MTK_CAM_DEV_H__
#define __MTK_CAM_DEV_H__

#include <linux/platform_device.h>
#include <linux/spinlock.h>
#include <linux/version.h>
#include <media/v4l2-device.h>
#include <media/videobuf2-v4l2.h>

#include "mtk_cam-ctx.h"

#define MTK_CAM_DEV_NODE_MAX		MTK_CAM_DEV_NODES
#define MTK_CAM_DEV_P1_NAME		"MTK-ISP-P1-V4L2"

/* Input video nodes */
#define MTK_CAM_P1_META_IN_0		0
#define MTK_CAM_P1_TOTAL_OUTPUT		1

/* Output video nodes */
#define MTK_CAM_P1_MAIN_STREAM_OUT	1
#define MTK_CAM_P1_PACKED_BIN_OUT	2
#define MTK_CAM_P1_META_OUT_0		3
#define MTK_CAM_P1_META_OUT_1		4
#define MTK_CAM_P1_META_OUT_2		5
#define MTK_CAM_P1_META_OUT_3		6
#define MTK_CAM_P1_TOTAL_CAPTURE	6

struct mtk_cam_dev_buffer {
	struct vb2_v4l2_buffer	vbb;
	struct list_head	list;
	/* Intenal part */
	dma_addr_t		daddr;
	dma_addr_t		scp_addr;
};

/*
 * struct mtk_cam_video_device - Mediatek video device structure.
 *
 * @id:		Id for mtk_cam_dev_node_desc or mem2mem2_nodes array
 * @enabled:	Indicate the device is enabled or not
 * @vdev_fmt:	The V4L2 format of video device
 * @vdev_apd:	The media pad graph object of video device
 * @vbq:	A videobuf queue of video device
 * @desc:	The node attributes of video device
 * @ctrl_handler:	The control handler of video device
 * @pending_list:	List for pending buffers before enqueuing into driver
 * @lock:	Serializes vb2 queue and video device operations.
 * @slock:	Protect for pending_list.
 *
 */
struct mtk_cam_video_device {
	unsigned int id;
	unsigned int enabled;
	struct v4l2_format vdev_fmt;
	struct video_device vdev;
	struct media_pad vdev_pad;
	struct vb2_queue vbq;
	struct mtk_cam_dev_node_desc desc;
	struct v4l2_ctrl_handler ctrl_handler;
	struct list_head pending_list;
	/* Used for vbq & vdev */
	struct mutex lock;
	/* protect for pending_list */
	spinlock_t slock;
};

/*
 * struct mtk_cam_dev - Mediatek camera device structure.
 *
 * @pdev:	Pointer to platform device
 * @smem_pdev:	Pointer to shared memory platform device
 * @pipeline:	Media pipeline information
 * @media_dev:	Media device
 * @subdev:	The V4L2 sub-device
 * @v4l2_dev:	The V4L2 device driver
 * @notifier:	The v4l2_device notifier data
 * @subdev_pads: Pointer to the number of media pads of this sub-device
 * @ctrl_handler: The control handler
 * @mem2mem2_nodes: The array list of mtk_cam_video_device
 * @seninf:	Pointer to the seninf sub-device
 * @sensor:	Pointer to the active sensor V4L2 sub-device when streaming on
 * @streaming:	Indicate the overall streaming status is on or off
 * @dev_node_num: The number of supported V4L2 video device nodes
 * @request_fd:	The file descriptor of request API
 * @request_count: The buffer count of request API
 *
 * Below is the graph topology for Camera IO connection.
 * sensor 1 (main) --> sensor IF --> P1 sub-device
 * sensor 2 (sub)  -->
 *
 */
struct mtk_cam_dev {
	struct platform_device *pdev;
	struct platform_device *smem_pdev;
	struct media_pipeline pipeline;
	struct media_device media_dev;
	struct v4l2_subdev subdev;
	struct v4l2_device v4l2_dev;
	struct v4l2_async_notifier notifier;
	struct media_pad *subdev_pads;
	struct v4l2_ctrl_handler ctrl_handler;
	struct mtk_cam_video_device mem2mem2_nodes[MTK_CAM_DEV_NODE_MAX];
	struct v4l2_subdev *seninf;
	struct v4l2_subdev *sensor;
	unsigned int streaming;
	unsigned int dev_node_num;
	int request_fd;
	unsigned int request_count;
};

int mtk_cam_dev_core_init(struct platform_device *pdev,
			  struct mtk_cam_dev *cam_dev);
int mtk_cam_v4l2_register(struct device *dev,
			  struct media_device *media_dev,
			  struct v4l2_device *v4l2_dev,
			  struct v4l2_ctrl_handler *ctrl_handler);
int mtk_cam_v4l2_unregister(struct mtk_cam_dev *cam_dev);
int mtk_cam_mem2mem2_v4l2_register(struct mtk_cam_dev *cam_dev);
int mtk_cam_v4l2_async_register(struct mtk_cam_dev *cam_dev);
void mtk_cam_v4l2_async_unregister(struct mtk_cam_dev *cam_dev);
int mtk_cam_dev_queue_buffers(struct mtk_cam_dev *cam_dev);
int mtk_cam_dev_core_release(struct platform_device *pdev,
			     struct mtk_cam_dev *cam_dev);

static inline struct mtk_cam_video_device *
file_to_mtk_cam_node(struct file *__file)
{
	return container_of(video_devdata(__file),
		struct mtk_cam_video_device, vdev);
}

static inline struct mtk_cam_dev *
mtk_cam_subdev_to_dev(struct v4l2_subdev *__sd)
{
	return container_of(__sd,
		struct mtk_cam_dev, subdev);
}

static inline struct mtk_cam_video_device *
mtk_cam_vbq_to_vdev(struct vb2_queue *__vq)
{
	return container_of(__vq,
		struct mtk_cam_video_device, vbq);
}

static inline struct mtk_cam_dev_buffer *
mtk_cam_vb2_buf_to_dev_buf(struct vb2_buffer *__vb)
{
	return container_of(__vb,
		struct mtk_cam_dev_buffer, vbb.vb2_buf);
}

#endif /* __MTK_CAM_DEV_H__ */
