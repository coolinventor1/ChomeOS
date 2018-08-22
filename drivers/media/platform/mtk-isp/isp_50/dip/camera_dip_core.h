// SPDX-License-Identifier: GPL-2.0 WITH Linux-syscall-note
/*
 * Copyright (C) 2018 MediaTek Inc.
 * Author: Holmes Chiou <holmes.chiou@mediatek.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */

#ifndef __CAMERA_DIP_CORE_H
#define __CAMERA_DIP_CORE_H

#include <linux/clk.h>


#include "mtk-img-ipi.h"


#define DIP_DEV_MAJOR_NUMBER    251
#define DIP_MAGIC               'D'

enum dip_user_state {
	DIP_STATE_INIT	= 0,
	DIP_STATE_STREAMON,
	DIP_STATE_STREAMOFF
};


struct dip_gceparams {
	struct img_frameparam frameparam;
	struct img_config gceparam;
	struct list_head list_entry;
};

struct dip_user_id {
	struct list_head list_entry;
	u16 id;
	u32 num;
	u16 state;
};

struct dip_subframe {
	struct img_addr buffer;
	struct sg_table table;
	struct img_sw_addr config_data;
	struct img_addr tuning_buf;
	struct list_head list_entry;
};

struct dip_queue {
	struct list_head queue;
	struct mutex queuelock;
	u32 queueCnt;
};


struct dip_thread {
	struct task_struct *thread;
	wait_queue_head_t wq;
};

struct mtk_dip_work {
	struct list_head	    list_entry;
	struct work_struct          frame_work;
	struct img_ipi_frameparam   frameparams;
	struct mtk_dip_ctx          *dip_ctx;
	struct dip_user_id          *user_id;
};

struct mtk_mdpcb_work {
	struct work_struct		frame_work;
	struct img_ipi_frameparam	*frameparams;
};


struct DIP_CLK_STRUCT {
	struct clk *DIP_IMG_LARB5;
	struct clk *DIP_IMG_DIP;
};

struct mtk_dip_ctx {
	struct dip_queue dip_gcejoblist;


	/* Allocate from the CM4 reserved memory pool */
	/* size = Sizeof(subFrame) */
	/* len = DIP_MAX_QUEUE_LEN */
	/* Must fill the freesFBlist in driver init */
	struct dip_queue dip_freebufferlist;

	struct dip_queue dip_usedbufferlist;

	struct dip_thread dip_runner_thread;

	struct dip_queue dip_useridlist;
	struct dip_queue dip_worklist;
	struct workqueue_struct *composer_wq;
	wait_queue_head_t composing_wq;
	wait_queue_head_t flushing_wq;
	atomic_t num_composing;	/* increase after ipi */

	/* increase after calling MDP driver */
	atomic_t num_running;


	/*MDP/GCE callback workqueue */
	struct workqueue_struct *mdpcb_workqueue;

	/* for V4L2 common driver  */
	void (*v4l2cb)(void *, struct platform_device *pdev);
	struct platform_device *v4l2_pdev;

	/* for MDP driver  */
	struct platform_device *mdp_pdev;

	/* for VPU driver  */
	struct platform_device *vpu_pdev;

	phys_addr_t scp_workingbuf_addr;

	atomic_t dip_enque_cnt;     /* increase after enqueue */
	atomic_t dip_stream_cnt;    /* increase after Stream ON, decrease when Stream OFF */
	atomic_t dip_user_cnt;      /* increase after open, decrease when close */
};


struct dip_device {
	struct platform_device *pdev;

	struct DIP_CLK_STRUCT dip_clk;

	struct device *larb_dev;

	dev_t dip_devno;
	struct cdev   dip_cdev;
	struct class *dip_class;

	struct mtk_dip_ctx dip_ctx;
};

#endif /* __CAMERA_DIP_CORE_H */

