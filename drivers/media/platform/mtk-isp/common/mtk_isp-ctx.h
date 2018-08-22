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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */


#ifndef __MTK_ISP_CTX_H__
#define __MTK_ISP_CTX_H__

#include <linux/types.h>
#include <linux/videodev2.h>
#include <media/v4l2-ctrls.h>
#include <media/videobuf2-core.h>
#include <media/v4l2-subdev.h>
#include "mtk_isp-v4l2.h"

#define MTK_ISP_CTX_QUEUES (16)
#define MTK_ISP_CTX_FRAME_BUNDLE_BUFFER_MAX (MTK_ISP_CTX_QUEUES)
#define MTK_ISP_CTX_DESC_MAX (MTK_ISP_CTX_QUEUES)

#define MTK_ISP_CTX_MODE_DEBUG_BYPASS_JOB_TRIGGER (1)
#define MTK_ISP_CTX_MODE_DEBUG_BYPASS_ALL (2)

#define MTK_ISP_GET_CTX_ID_FROM_SEQUENCE(sequence) \
	(sequence>>16 & 0x0000FFFF)

#define MTK_ISP_CTX_META_BUF_DEFAULT_SIZE (320U)

struct mtk_isp_ctx;
struct mtk_isp_ctx_open_param;
struct mtk_isp_ctx_start_param;



/* struct mtk_isp_ctx_ops - background hardware driver ops */
/* sdefines background driver specific callback APIs  */
/* slike start stream. */

struct mtk_isp_ctx_ops {
	int (*open)(struct platform_device *pdev,
		struct mtk_isp_ctx_open_param *param);
	int (*release)(struct platform_device *pdev);
	int (*start)(struct platform_device *pdev,
		struct mtk_isp_ctx_start_param *param);
	int (*register_finished_cb)(struct platform_device *pdev,
		struct platform_device *v4l2_pdev,
		void (*func)(void*, struct platform_device*));
	int (*streamon)(struct platform_device *pdev, unsigned short);
	int (*streamoff)(struct platform_device *pdev, unsigned short);
};

/* Attributes setup by device context owner */
struct mtk_isp_ctx_queue_desc {
	int id;	/* id of the context queue */
	char *name;
	/* Will be exported to media entity name */
	bool capture;
	/* true for capture queue (device to user), false for output queue */
	/* (from user to device) */
	bool image;
	/* true for image, false for meta data */
	unsigned int dma_port; /*The dma port associated to the buffer*/
	/* Supported format */
	struct mtk_isp_ctx_format *fmts;
	int num_fmts;
	/* Default format of this queue */
	int default_fmt_idx;
};

/* Supported format and the information used for */
/* size calculation */
struct mtk_isp_ctx_meta_format {
	u32 dataformat;
	u32 max_buffer_size;
	u8 flags;
};

/* MDP module's private format definitation */
/* (the same as struct mdp_format) */
/* It will be removed and changed to MDP's external interface */
/* after the integration with MDP module. */
struct mtk_isp_ctx_mdp_format {
	u32	pixelformat;
	u32	mdp_color;
	u8	depth[VIDEO_MAX_PLANES];
	u8	row_depth[VIDEO_MAX_PLANES];
	u8	num_planes;
	u8	walign;
	u8	halign;
	u8	salign;
	u32	flags;
};

struct mtk_isp_ctx_format {
	union {
		struct mtk_isp_ctx_meta_format meta;
		struct mtk_isp_ctx_mdp_format img;
	} fmt;
};

/* Attributes setup by device context owner */
struct mtk_isp_ctx_queues_setting {
	int master;
	/* The master input node to trigger the frame data enqueue */
	struct mtk_isp_ctx_queue_desc *output_queue_descs;
	int total_output_queues;
	struct mtk_isp_ctx_queue_desc *capture_queue_descs;
	int total_capture_queues;
};


struct mtk_isp_ctx_queue_attr {
	int master;
	int input_offset;
	int total_num;
};

/* Video node context. Since we use */
/* mtk_isp_ctx_frame_bundle to manage enqueued */
/* buffers by frame now, we don't use bufs filed of */
/* mtk_isp_ctx_queue now */
struct mtk_isp_ctx_queue {
	union {
		struct v4l2_pix_format_mplane img;
		struct v4l2_meta_format meta;
	} fmt;
	/* Currently we used in standard v4l2 image format */
	/* in the device context */
	unsigned int width_pad;	/* bytesperline, reserved */
	struct mtk_isp_ctx_queue_desc desc;
	struct list_head bufs; /* Reserved, not used now */
};

enum mtk_isp_ctx_frame_bundle_state {
	MTK_ISP_CTX_FRAME_NEW,	/* Not allocated */
	MTK_ISP_CTX_FRAME_PREPARED, /* Allocated but has not be processed */
	MTK_ISP_CTX_FRAME_PROCESSING,	/* Queued, waiting to be filled */
};

/* The definiation is compatible with DIP driver's state definiation */
/* currently and will be decoupled after further integration */
enum mtk_isp_ctx_frame_data_state {
	MTK_ISP_CTX_FRAME_DATA_EMPTY = 0, /* FRAME_STATE_INIT */
	MTK_ISP_CTX_FRAME_DATA_DONE = 3, /* FRAME_STATE_DONE */
	MTK_ISP_CTX_FRAME_DATA_STREAMOFF_DONE = 4, /*FRAME_STATE_STREAMOFF*/
	MTK_ISP_CTX_FRAME_DATA_ERROR = 5, /*FRAME_STATE_ERROR*/
};

struct mtk_isp_ctx_frame_bundle {
	struct mtk_isp_ctx_buffer*
		buffers[MTK_ISP_CTX_FRAME_BUNDLE_BUFFER_MAX];
	int id;
	int num_img_capture_bufs;
	int num_img_output_bufs;
	int num_meta_capture_bufs;
	int num_meta_output_bufs;
	int last_index;
	int state;
	struct list_head list;
};

struct mtk_isp_ctx_frame_bundle_list {
	struct list_head list;
};

struct mtk_isp_ctx {
	struct platform_device *pdev;
	struct platform_device *proc_device;
	struct v4l2_ctrl_handler ctrl_handler;
	/* buffer queues will be added later */
	unsigned short ctx_id;
	char *device_name;
	const struct mtk_isp_ctx_ops *ops;
	struct mtk_isp_dev_node_mapping *mtk_isp_dev_node_map;
	unsigned int dev_node_num;
	/* mtk_isp_ctx_queue is the context for the video nodes */
	struct mtk_isp_ctx_queue queue[MTK_ISP_CTX_QUEUES];
	struct mtk_isp_ctx_queue_attr queues_attr;
	atomic_t frame_param_sequence;
	bool streaming;
	void *img_vb2_alloc_ctx;
	void *smem_vb2_alloc_ctx;
	struct v4l2_subdev_fh *fh;
	struct mtk_isp_ctx_frame_bundle frame_bundles[VB2_MAX_FRAME];
	struct mtk_isp_ctx_frame_bundle_list processing_frames;
	int num_frame_bundle;
	int mode; /* Reserved for debug mode */
	spinlock_t qlock;
};

enum mtk_isp_ctx_buffer_state {
	MTK_ISP_CTX_BUFFER_NEW,
	MTK_ISP_CTX_BUFFER_PROCESSING,
	MTK_ISP_CTX_BUFFER_DONE,
	MTK_ISP_CTX_BUFFER_FAILED,
};

struct mtk_isp_ctx_buffer {
	union {
		struct v4l2_pix_format pix;
		struct v4l2_meta_format	meta;
	} fmt;
	bool capture;
	bool image;
	int frame_id;
	dma_addr_t daddr;
	void *vaddr;
	unsigned int queue;
	enum mtk_isp_ctx_buffer_state state;
	struct list_head list;
};

struct mtk_isp_ctx_setting {
	struct mtk_isp_ctx_ops *ops;
	char *device_name;
};

struct mtk_isp_ctx_desc {
	char *proc_dev_phandle;
	/* The context device's compatble string name in device tree*/
	int (*init)(struct mtk_isp_ctx *ctx);
	/* configure the core functions of the device context */
};

struct mtk_isp_ctx_init_table {
	int total_dev_ctx;
	struct mtk_isp_ctx_desc *ctx_desc_tbl;
};


struct mtk_isp_ctx_open_param {
	/* Bitmask used to notify that the DMA port is enabled or not */
	unsigned int enabled_dma_ports;
};

struct mtk_isp_ctx_start_param {
	/* carry buffer information of the frame */
	struct mtk_isp_ctx_frame_bundle *frame_bundle;
};

struct mtk_isp_ctx_start_param_wrapper {
	struct mtk_isp_ctx_start_param param;
	/* Private fields */
	/* Don't change any field outside mtk_isp-dev-ctx-core */
	/* Since it may corrupt the common framework */
	struct mtk_isp_ctx *ctx;
};

/* Must be the same as struct img_timeval used in MDP module */
struct mtk_isp_ctx_img_timeval {
	int32_t	tv_sec;
	int32_t	tv_usec;
} __attribute__ ((__packed__));


struct mtk_isp_ctx_finish_param {
	__u32			frame_id;
	/* Reserved for HW requirement */
	__u32			reserved_1;
	/* Reserved for HW requirement */
	struct mtk_isp_ctx_img_timeval	timestamp;
	__u8			reserved_2; /* Reserved*/
	__u8			state;
};

extern bool mtk_isp_ctx_is_streaming(struct mtk_isp_ctx *ctx);
extern void mtk_isp_ctx_core_job_finish_cb(void  *param,
	struct platform_device *v4l2_pdev);
extern int mtk_isp_ctx_core_init(struct mtk_isp_ctx *ctx,
	struct platform_device *pdev, int ctx_id,
	struct mtk_isp_ctx_desc *ctx_desc,
	struct platform_device *proc_pdev,
	struct platform_device *smem_pdev);
extern int mtk_isp_ctx_core_exit(struct mtk_isp_ctx *ctx);
extern void mtk_isp_ctx_buf_init(struct mtk_isp_ctx_buffer *b,
	unsigned int queue, dma_addr_t daddr);
extern enum mtk_isp_ctx_buffer_state
	mtk_isp_ctx_get_buffer_state(struct mtk_isp_ctx_buffer *b);
extern int mtk_isp_ctx_next_global_frame_sequence
	(struct mtk_isp_ctx *ctx, int locked);
extern int mtk_isp_ctx_core_steup
	(struct mtk_isp_ctx *ctx, struct mtk_isp_ctx_setting *ctx_setting);
extern int mtk_isp_ctx_core_queue_setup(struct mtk_isp_ctx *ctx,
	struct mtk_isp_ctx_queues_setting *queues_setting);
extern int mtk_isp_ctx_core_finish_param_init(void *param,
	int frame_id, int state);
extern int mtk_isp_ctx_param_queue_event_dev_state
	(struct mtk_isp_ctx_start_param *param,
	struct mtk_isp_dev_stat_event_data *stat);
extern void mtk_isp_ctx_frame_bundle_add
	(struct mtk_isp_ctx *ctx,
	struct mtk_isp_ctx_frame_bundle *bundle,
	struct mtk_isp_ctx_buffer *ctx_buf);
extern int mtk_isp_ctx_finish_frame(struct mtk_isp_ctx *dev_ctx,
	struct mtk_isp_ctx_frame_bundle *frame_bundle, int done);
extern int mtk_isp_ctx_frame_bundle_init
	(struct mtk_isp_ctx_frame_bundle *frame_bundle);
extern int mtk_isp_ctx_trigger_job
	(struct mtk_isp_ctx *dev_ctx,
	struct mtk_isp_ctx_frame_bundle *bundle_data);
extern void mtk_isp_ctx_queue_event_frame_done
	(struct mtk_isp_ctx *dev_ctx,
	struct mtk_isp_dev_stat_event_data *stat);
extern int mtk_isp_ctx_fmt_set_img
	(struct mtk_isp_ctx *dev_ctx, int queue_id,
	struct v4l2_pix_format_mplane *user_fmt,
	struct v4l2_pix_format_mplane *node_fmt);
extern int mtk_isp_ctx_fmt_set_meta
	(struct mtk_isp_ctx *dev_ctx, int queue_id,
	struct v4l2_meta_format *user_fmt,
	struct v4l2_meta_format *node_fmt);
extern int mtk_isp_ctx_format_load_default_fmt(
	struct mtk_isp_ctx_queue *queue,
	struct v4l2_format *fmt_to_fill);
extern int mtk_isp_ctx_streamon(struct mtk_isp_ctx *dev_ctx);
extern int mtk_isp_ctx_streamoff(struct mtk_isp_ctx *dev_ctx);
extern int mtk_isp_ctx_release(struct mtk_isp_ctx *dev_ctx);
extern int mtk_isp_ctx_open(struct mtk_isp_ctx *dev_ctx);
#endif /*__MTK_ISP_CTX_H__*/
