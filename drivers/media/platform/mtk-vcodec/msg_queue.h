/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2016 MediaTek Inc.
 * Author: PC Chen <pc.chen@mediatek.com>
 *         Tiffany Lin <tiffany.lin@mediatek.com>
 */

#ifndef _MTK_MSG_QUEUE_H_
#define _MTK_MSG_QUEUE_H_
#include <linux/sched.h>
#include "mtk_vcodec_util.h"
#include <linux/semaphore.h>
#include <media/videobuf2-v4l2.h>
#include <linux/slab.h>

#define NUM_BUFFER_COUNT 2
#define VDEC_LAT_SLICE_HEADER_SZ    (640 * 1024)        /*alloc 2k*/
#define VDEC_ERR_MAP_SZ_AVC         ((8192 / 16) * (4352 / 16) / 8)

struct mtk_vdec_lat_buf;
struct mtk_vcodec_ctx;
struct mtk_vcodec_dev;
typedef int (*core_decode_t)(struct mtk_vdec_lat_buf *lat_buf);

struct mtk_vdec_lat_buf {
	//LAT bs dec addr
	//struct mtk_vcodec_mem bs_buf_addr;
	struct mtk_vcodec_mem wdma_err_addr;
	struct mtk_vcodec_mem slice_bc_addr;
	struct vb2_v4l2_buffer ts_info;
	//uint64_t bs_buf_addr;
	//uint64_t bs_buf_size;
	//LAT dec addr
	//uint64_t wdma_err_addr;
	//uint64_t wdma_start_addr;
	//uint64_t wdma_end_addr;
	//uint64_t slice_bc_start_addr;
	//uint64_t slice_bc_end_addr;
	void *private_data;
	struct mtk_vcodec_ctx *ctx;
	core_decode_t core_decode;
	struct list_head lat_list;
	struct list_head core_list;
};

struct mtk_vdec_msg_queue {
	struct mtk_vdec_lat_buf lat_buf[NUM_BUFFER_COUNT];

	struct mtk_vcodec_mem wdma_addr;
	uint64_t wdma_rptr_addr;
	uint64_t wdma_wptr_addr;

	wait_queue_head_t lat_read;
	struct list_head	lat_queue;
	struct mutex		lat_lock;
	int num_lat;
	bool init_ok;
};

int mtk_vdec_init_msg_queue (
	struct mtk_vcodec_ctx *ctx,
	struct mtk_vdec_msg_queue *msg_queue,
	core_decode_t core_decode,
	int private_size);

struct mtk_vdec_lat_buf *mtk_vdec_get_lat_buf (struct mtk_vdec_msg_queue *msg_queue);

struct mtk_vdec_lat_buf *mtk_vdec_get_core_buf (struct mtk_vcodec_dev *dev);

void mtk_queue_buf_to_core (struct mtk_vcodec_dev *dev,
	struct mtk_vdec_lat_buf *buf);

void mtk_queue_buf_to_lat(struct mtk_vdec_lat_buf *buf);

void mtk_deinit_msg_queue (
	struct mtk_vcodec_ctx *ctx,
	struct mtk_vdec_msg_queue *msg_queue);

int mtk_vdec_core(void *data);
int mtk_vdec_dump_buffer(unsigned char *buffer, unsigned int size, unsigned char *filename);
int mtk_vdec_read_buffer(unsigned char *buffer, unsigned int size, unsigned char *filename);
void mtk_lat_buf_is_full (struct mtk_vdec_msg_queue *msg_queue);

void mtk_update_ube_rptr (struct mtk_vdec_msg_queue *msg_queue,
	uint64_t ube_rptr);
void mtk_update_ube_wptr (struct mtk_vdec_msg_queue *msg_queue,
	uint64_t ube_wptr);

#endif

