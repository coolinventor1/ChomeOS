/*
 *************************************************************************
 * Rockchip driver for CIF ISP 1.0
 * (Based on Intel driver for sofiaxxx)
 *
 * Copyright (C) 2015 Intel Mobile Communications GmbH
 * Copyright (C) 2016 Fuzhou Rockchip Electronics Co., Ltd.
 *
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *************************************************************************
 */

#ifndef _CIF_ISP10_PATH_VIDEO_H
#define _CIF_ISP10_PATH_VIDEO_H

#include "cif_isp10_common.h"
#include "cif_isp10_pltfrm.h"

struct cif_isp10_device;

struct cif_isp10_mi_path_config {
	struct cif_isp10_frm_fmt output;
	u32 llength;
	u32 curr_buff_addr;
	u32 next_buff_addr;
	u32 cb_offs;
	u32 cr_offs;
	u32 y_size;
	u32 cb_size;
	u32 cr_size;
	bool busy;
};

struct cif_isp10_mi_config {
	bool raw_enable;
	u32 async_updt;
	//struct cif_isp10_mi_path_config mp;
	//struct cif_isp10_mi_path_config sp;
	//struct cif_isp10_mi_path_config dma;
};

struct cif_isp10_buffer {
	struct vb2_v4l2_buffer vb;
	struct list_head queue;
};

struct cif_isp10_stream {
	struct cif_isp10_vdev_node vnode;
	struct cif_isp10_mi_path_config path_cfg;
	enum cif_isp10_stream_id id;
	enum cif_isp10_state state;
	enum cif_isp10_state saved_state;
	struct list_head buf_queue;
	struct cif_isp10_buffer *curr_buf;
	struct cif_isp10_buffer *next_buf;
	bool updt_cfg;
	bool stall;
	bool stop;
	bool restart;
	CIF_ISP10_PLTFRM_EVENT done;
};

struct cif_isp10_stream_vdevs {
	struct cif_isp10_stream mp_vdev;
	struct cif_isp10_stream sp_vdev;
	struct cif_isp10_mi_config mi_config;
	spinlock_t vbq_lock;	/* spinlock for videobuf queues */
};


int cif_isp10_register_videodev(struct cif_isp10_device *dev,
				enum cif_isp10_stream_id stream_id);
				
void cif_isp10_unregister_videodev(struct cif_isp10_device *dev,
				   enum cif_isp10_stream_id stream_id);

void cif_isp10_v4l2_event(struct cif_isp10_device *dev, __u32 frame_sequence);

void cif_isp10_init_video_output_formats(void);

int cif_isp10_mi_isr(unsigned int mi_mis, void *cntxt);

int cif_isp10_stream_init(struct cif_isp10_device *dev, u32 stream_ids);
int cif_isp10_stream_release(struct cif_isp10_device *dev, int stream_ids);

int cif_isp10_streamon(struct cif_isp10_device *dev, u32 stream_ids);
int cif_isp10_streamoff(struct cif_isp10_device *dev, u32 stream_ids);

#endif
