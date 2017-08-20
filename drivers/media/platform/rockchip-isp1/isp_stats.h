/*
 * Rockchip isp1 driver
 *
 * Copyright (C) 2017 Rockchip Electronics Co., Ltd. 
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#ifndef _RKISP1_ISP_STATS_H
#define _RKISP1_ISP_STATS_H

#include <media/rkisp1-config.h>
#include "common.h"

struct rkisp1_isp_stats_vdev;
struct rkisp1_device;

enum rkisp1_isp_readout_cmd {
	RKISP1_ISP_READOUT_MEAS,
	/* TODO: metadata */
	RKISP1_ISP_READOUT_META,
};

struct rkisp1_isp_readout_work {
	struct work_struct work;
	struct rkisp1_isp_stats_vdev *stats_vdev;

	unsigned int frame_id;
	enum rkisp1_isp_readout_cmd readout;
	struct vb2_buffer *vb;
	unsigned int stream_id;
};

struct rkisp1_isp_stats_vdev {
	struct rkisp1_vdev_node vnode;
	struct cifisp_stat_buffer meas_stats;

	struct rkisp1_device *dev;

	/* ISP statistics related */
	spinlock_t irq_lock;
	struct list_head stat;		/* stats buffer list */

	bool streamon;

	unsigned int frame_id;

	struct timeval vs_t;	/* updated each frame */
	struct timeval fi_t;	/* updated each frame */
	struct workqueue_struct *readout_wq;
};

void rkisp1_stats_frame_in(struct rkisp1_isp_stats_vdev *stats_vdev,
			   const struct timeval *fi_t);

void rkisp1_stats_v_start(struct rkisp1_isp_stats_vdev *stats_vdev,
			  const struct timeval *vs_t);

int rkisp1_stats_isr(struct rkisp1_isp_stats_vdev *stats_vdev, u32 isp_mis);

int rkisp1_register_stats_vdev(struct rkisp1_isp_stats_vdev *stats_vdev,
			       struct v4l2_device *v4l2_dev,
			       struct rkisp1_device *dev);

void rkisp1_unregister_stats_vdev(struct rkisp1_isp_stats_vdev *stats_vdev);

#endif /* _RKISP1_ISP_STATS_H */
