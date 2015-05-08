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

#include <linux/module.h>
#include <linux/slab.h>

#include "mtk_vcodec_intr.h"
#include "mtk_vcodec_util.h"

#include "vdec_h264_decode.h"

#define NON_IDR_SLICE				0x01
#define IDR_SLICE				0x05
#define H264_PPS				0x08

#define BUF_HDR_PARSING_SZ			1024
#define BUF_PREDICTION_SZ			(32 * 1024)
#define BUF_PP_SZ				(30 * 4096)
#define BUF_LD_SZ				(15 * 4096)

#define MB_UNIT_SZ				16
#define HW_MB_STORE_SZ				64

int mtk_temp_dbg_level = 0;
module_param(mtk_temp_dbg_level, int, 0644);

const unsigned int WAIT_INTR_TIMEOUT = 200;

static unsigned int get_mv_buf_size(unsigned int width, unsigned int height)
{
	return HW_MB_STORE_SZ * (width/MB_UNIT_SZ) * (height/MB_UNIT_SZ);
}

static int alloc_mv_buf(struct vdec_h264_inst *inst, struct vdec_pic_info *pic,
			bool free)
{
	int i;
	int err;
	struct mtk_vcodec_mem *mem = NULL;
	unsigned int buf_sz;

	buf_sz = get_mv_buf_size(pic->buf_w, pic->buf_h);

	for (i = 0; i < H264_MAX_FB_NUM; i++) {
		mem = &inst->mv_buf[i];
		if (free)
			mtk_vcodec_mem_free(inst->ctx, mem);
		mem->size = buf_sz;
		err = mtk_vcodec_mem_alloc(inst->ctx, mem);
		if (err) {
			H264_DEC_LOGE(inst, "failed to allocate mv buf\n");
			return -ENOMEM;
		}
		inst->vsi->mv_buf_dma[i] = mem->dma_addr;
	}

	return 0;
}

static void free_all_working_buf(struct vdec_h264_inst *inst)
{
	int i;
	struct mtk_vcodec_mem *mem = NULL;

	H264_DEC_LOG_IN(inst);

	inst->vsi->ppl_buf_dma = 0;
	mem = &inst->ppl_buf;
	if (mem->va)
		mtk_vcodec_mem_free(inst->ctx, mem);

	for (i = 0; i < H264_MAX_FB_NUM; i++) {
		inst->vsi->mv_buf_dma[i] = 0;
		mem = &inst->mv_buf[i];
		if (mem->va)
			mtk_vcodec_mem_free(inst->ctx, mem);
	}
}

static int allocate_all_working_buf(struct vdec_h264_inst *inst,
				    struct vdec_pic_info *pic)
{
	int err = 0;

	inst->ppl_buf.size = BUF_PREDICTION_SZ + BUF_PP_SZ + BUF_LD_SZ;
	err = mtk_vcodec_mem_alloc(inst->ctx, &inst->ppl_buf);
	if (err) {
		H264_DEC_LOGE(inst, "failed to allocate ppl buf\n");
		return -ENOMEM;
	}

	inst->vsi->ppl_buf_dma = inst->ppl_buf.dma_addr;
	return alloc_mv_buf(inst, pic, false);
}

static void put_fb_to_free(struct vdec_h264_inst *inst, struct vdec_fb *fb)
{
	struct h264_ring_fb_list *list;

	list = &inst->vsi->list_free;
	if (list->count == H264_MAX_FB_NUM) {
		H264_DEC_LOGE(inst, "[FB] put fb free_list full\n");
		return;
	}

	H264_DEC_LOGD(inst, "[FB] put fb into free_list @(%p, %llx)\n",
		      fb->base.va, (u64)fb->base.dma_addr);

	list->fb_list[list->write_idx].vdec_fb_va = (u64)fb;
	list->write_idx = (list->write_idx == H264_MAX_FB_NUM - 1) ?
			  0 : list->write_idx + 1;
	list->count++;
}

static int vdec_h264_init(struct mtk_vcodec_ctx *ctx,
			  struct mtk_vcodec_mem *bs, unsigned long *h_vdec,
			  struct vdec_pic_info *pic)
{
	struct vdec_h264_inst *inst = NULL;
	int err;

	inst = kzalloc(sizeof(*inst), GFP_KERNEL);
	if (!inst)
		return -ENOMEM;

	inst->ctx = ctx;
	inst->dev = mtk_vcodec_get_plat_dev(ctx);
	inst->ctx_id = mtk_vcodec_get_ctx_id(ctx);

	H264_DEC_LOGD(inst, "bs va=%p dma=%llx sz=0x%lx", bs->va,
		      (u64)bs->dma_addr, bs->size);

	err = vdec_h264_vpu_init(inst, (u64)bs->dma_addr, bs->size);
	if (err) {
		H264_DEC_LOGE(inst, "vdec_h264 init err=%d\n", err);
		goto error;
	}

	err = vdec_h264_vpu_get_param((void *)inst, VDEC_H264_GET_PIC_INFO,
				      pic);
	if (err)
		goto error;

	err = allocate_all_working_buf(inst, pic);
	if (err)
		goto error;

	H264_DEC_LOGD(inst, "H264 Instance >> %p", inst);

	*h_vdec = (unsigned long)inst;
	return 0;
error:
	free_all_working_buf(inst);
	kfree(inst);

	return err;
}

static int vdec_h264_deinit(unsigned long h_vdec)
{
	struct vdec_h264_inst *inst = (struct vdec_h264_inst *)h_vdec;

	H264_DEC_LOG_IN(inst);

	vdec_h264_vpu_deinit(inst);
	free_all_working_buf(inst);

	kfree(inst);
	return 0;
}

static int find_start_code(unsigned char *data, unsigned int data_sz)
{
	if (data_sz >= 3 && data[0] == 0 && data[1] == 0 && data[2] == 1)
		return 3;

	if (data_sz >= 4 && data[0] == 0 && data[1] == 0 && data[2] == 0 &&
	    data[3] == 1)
		return 4;

	return -1;
}

static int vdec_h264_decode(unsigned long h_vdec, struct mtk_vcodec_mem *bs,
			    struct vdec_fb *fb, bool *res_chg)
{
	struct vdec_h264_inst *inst = (struct vdec_h264_inst *)h_vdec;
	int idx = 0;
	int err = 0;
	unsigned int nal_start;
	unsigned int nal_type;
	unsigned char *buf;
	unsigned int buf_sz;
	uint64_t vdec_fb_va;
	uint64_t fb_dma;

	fb_dma = fb ? (u64)fb->base.dma_addr : 0;
	vdec_fb_va = (u64)fb;

	H264_DEC_LOGD(inst, "\n ### [%d]+ FB dma=%llx va=%p\n",
		      inst->num_nalu, fb_dma, fb);

	/* bs NULL means flush decoder */
	if (bs == NULL) {
		vdec_h264_vpu_dec_start(inst, 0, 0, 0, fb_dma, vdec_fb_va,
					res_chg);
		return 0;
	}

	buf = (unsigned char *)bs->va;
	buf_sz = bs->size;
	idx = find_start_code(buf, buf_sz);
	if (idx < 0)
		goto err_free_fb_out;

	nal_start = buf[idx];
	nal_type = NAL_TYPE(buf[idx]);
	H264_DEC_LOGD(inst, "\n -- NALU[%d] type %d --\n", inst->num_nalu,
		      nal_type);

	if (nal_type == H264_PPS) {
		if (buf_sz > BUF_HDR_PARSING_SZ) {
			err = -EILSEQ;
			goto err_free_fb_out;
		}
		buf_sz -= idx;
		memcpy(inst->vpu.hdr_bs_buf, buf+idx, buf_sz);
	}

	err = vdec_h264_vpu_dec_start(inst, buf_sz, nal_start,
				      (u64)bs->dma_addr, fb_dma, vdec_fb_va,
				      res_chg);
	if (err) {
		H264_DEC_LOGE(inst, "dec_start err = %d\n", err);
		goto err_free_fb_out;
	}

	if (*res_chg) {
		struct vdec_pic_info pic;

		err = vdec_h264_vpu_get_param(inst, VDEC_H264_GET_PIC_INFO,
					      &pic);
		if (err)
			return err;

		err = alloc_mv_buf(inst, &pic, true);
		if (err)
			return err;
	}

	if (nal_type == NON_IDR_SLICE || nal_type == IDR_SLICE) {
		/* wait decoder done interrupt */
		mtk_vcodec_wait_for_done_ctx(inst->ctx, MTK_INST_IRQ_RECEIVED,
					     WAIT_INTR_TIMEOUT, true);
		vdec_h264_vpu_dec_end(inst);
	}

	H264_DEC_LOGD(inst, "\n ### [%d]-", inst->num_nalu);
	inst->num_nalu++;
	return 0;

err_free_fb_out:
	put_fb_to_free(inst, fb);
	return err;
}

static void vdec_h264_get_fb(struct vdec_h264_inst *inst,
			     struct h264_ring_fb_list *list,
			     char *list_name, struct vdec_fb **fb)
{
	unsigned long vdec_fb_va;

	if (list->count == 0) {
		H264_DEC_LOGD(inst, "[FB] there is no fb on %s list",
			      list_name);
		*fb = NULL;
		return;
	}

	H264_DEC_LOGD(inst, "[FB] get fb poc=%d %llx from %s list",
		      list->fb_list[list->read_idx].poc,
		      list->fb_list[list->read_idx].vdec_fb_va, list_name);

	vdec_fb_va = (unsigned long)list->fb_list[list->read_idx].vdec_fb_va;
	*fb = (struct vdec_fb *)vdec_fb_va;
	list->read_idx = (list->read_idx == H264_MAX_FB_NUM - 1) ?
			 0 : list->read_idx + 1;
	list->count--;
}

static int vdec_h264_get_param(unsigned long h_vdec,
			       enum vdec_get_param_type type, void *out)
{
	struct vdec_h264_inst *inst = (struct vdec_h264_inst *)h_vdec;
	unsigned int param_id;

	H264_DEC_LOG_IN(inst);

	switch (type) {
	case GET_PARAM_DISP_FRAME_BUFFER:
		vdec_h264_get_fb(inst, &inst->vsi->list_disp, "disp", out);
		return 0;

	case GET_PARAM_FREE_FRAME_BUFFER:
		vdec_h264_get_fb(inst, &inst->vsi->list_free, "free", out);
		return 0;

	case GET_PARAM_PIC_INFO:
		param_id = VDEC_H264_GET_PIC_INFO;
		break;

	case GET_PARAM_DPB_SIZE:
		param_id = VDEC_H264_GET_DPB_SIZE;
		break;

	case GET_PARAM_CROP_INFO:
		param_id = VDEC_H264_GET_CROP_INFO;
		break;

	default:
		H264_DEC_LOGE(inst, "invalid get parameter type=%d\n", type);
		return -EINVAL;
	}

	return vdec_h264_vpu_get_param(inst, param_id, out);
}

static struct vdec_common_if vdec_h264_if = {
	vdec_h264_init,
	vdec_h264_decode,
	vdec_h264_get_param,
	vdec_h264_deinit,
};

struct vdec_common_if *get_h264_dec_comm_if(void)
{
	return &vdec_h264_if;
}
