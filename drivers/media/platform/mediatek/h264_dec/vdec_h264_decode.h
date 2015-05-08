/*
 * Copyright (c) 2015 MediaTek Inc.
 * Author: PC Chen <pc.chen@mediatek.com>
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

#ifndef _VDEC_H264_DECODE_
#define _VDEC_H264_DECODE_

#include "mtk_vcodec_util.h"

#include "vdec_drv_base.h"
#include "vdec_h264_vpu.h"

/* todo - need consolidate */
extern int mtk_temp_dbg_level;

#define mtk_h264_dec_debug(level, fmt, args...)\
	do {\
		if (mtk_temp_dbg_level >= level)\
			pr_info("<vdec_h264> level=%d %s,%d: " fmt "\n",\
				level, __func__, __LINE__,\
				##args);\
	} while (0)

#define mtk_h264_dec_err(fmt, args...)\
	pr_err("<vdec_h264>[err] %s:%d: " fmt "\n", __func__, __LINE__, ##args)

#define H264_DEC_LOGE(h, fmt, ...)\
	mtk_h264_dec_err("[%d] "fmt, (h)->ctx_id, ##__VA_ARGS__)

#define H264_DEC_LOGD(h, fmt, ...)\
	mtk_h264_dec_debug(1, "[%d] "fmt, (h)->ctx_id, ##__VA_ARGS__)

#define H264_DEC_LOG_IN(h)\
	mtk_h264_dec_debug(2, "[%d]+ ", (h)->ctx_id)

#define H264_DEC_LOG_OUT(h)\
	mtk_h264_dec_debug(2, "[%d]- ", (h)->ctx_id)

#define H264_MAX_FB_NUM				17
#define NAL_TYPE(value)				((value) & 0x1F)

/**
 * struct h264_fb - h264 decode frame buffer information
 * @vdec_fb_va  : virtual address of struct vdec_fb
 * @fb_dma      : dma address of frame buffer
 * @poc         : picture order count of frame buffer
 * @reserved    : for 8 bytes alignment
 */
struct h264_fb {
	uint64_t vdec_fb_va;
	uint64_t fb_dma;
	int32_t poc;
	uint32_t reserved;
};

/**
 * struct h264_ring_fb_list - ring frame buffer list
 * @fb_list   : frame buffer arrary
 * @read_idx  : read index
 * @write_idx : write index
 * @count     : buffer count in list
 */
struct h264_ring_fb_list {
	struct h264_fb fb_list[H264_MAX_FB_NUM];
	unsigned int read_idx;
	unsigned int write_idx;
	unsigned int count;
	unsigned int reserved;
};

/**
 * struct vdec_h264_vsi - shared memory for decode information exchange
 *                        between VPU and Host.
 *                        The memory is allocated by VPU and mapping to Host
 *                        in vpu_dec_init()
 * @ppl_buf_dma : HW working buffer ppl dma address
 * @mv_buf_dma  : HW working buffer mv dma address
 * @list_free   : free frame buffer ring list
 * @list_disp   : display frame buffer ring list
 */
struct vdec_h264_vsi {
	uint64_t ppl_buf_dma;
	uint64_t mv_buf_dma[H264_MAX_FB_NUM];
	struct h264_ring_fb_list list_free;
	struct h264_ring_fb_list list_disp;
};

/**
 * struct vdec_h264_inst - h264 decoder instance
 * @ctx_id   : mtk_vcodec_ctx context id
 * @ctx      : point to mtk_vcodec_ctx
 * @num_nalu : how many nalus be decoded
 * @ppl_buf  : HW working buffer for ppl
 * @mv_buf   : HW working buffer for mv
 * @vsi      : VPU shared information
 * @vpu      : VPU instance
 */
struct vdec_h264_inst {
	int ctx_id;
	void *ctx;
	unsigned int num_nalu;
	struct platform_device *dev;
	struct mtk_vcodec_mem ppl_buf;
	struct mtk_vcodec_mem mv_buf[H264_MAX_FB_NUM];
	struct vdec_h264_vsi *vsi;
	struct vdec_h264_vpu_inst vpu;
#ifdef DBG_VDEC_H264
	struct vdec_pic_info pic;
#endif
};

struct vdec_common_if *get_h264_dec_comm_if(void);

#endif
