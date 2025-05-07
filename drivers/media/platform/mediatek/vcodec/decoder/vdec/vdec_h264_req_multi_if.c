// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2022 MediaTek Inc.
 * Author: Yunfei Dong <yunfei.dong@mediatek.com>
 */

#include <linux/module.h>
#include <linux/slab.h>
#include <media/v4l2-h264.h>
#include <media/v4l2-mem2mem.h>
#include <media/videobuf2-dma-contig.h>

#include "../mtk_vcodec_dec.h"
#include "../../common/mtk_vcodec_intr.h"
#include "../vdec_drv_base.h"
#include "../vdec_drv_if.h"
#include "../vdec_vpu_if.h"
#include "vdec_h264_req_common.h"
#include "../../common/mtk_vcodec_fw_vcp.h"

/**
 * enum vdec_h264_core_dec_err_type  - core decode error type
 *
 * @TRANS_BUFFER_FULL: trans buffer is full
 * @SLICE_HEADER_FULL: slice header buffer is full
 */
enum vdec_h264_core_dec_err_type {
	TRANS_BUFFER_FULL = 1,
	SLICE_HEADER_FULL,
};

/**
 * struct vdec_h264_slice_lat_dec_param  - parameters for decode current frame
 *
 * @sps:		h264 sps syntax parameters
 * @pps:		h264 pps syntax parameters
 * @slice_header:	h264 slice header syntax parameters
 * @scaling_matrix:	h264 scaling list parameters
 * @decode_params:	decoder parameters of each frame used for hardware decode
 * @h264_dpb_info:	dpb reference list
 */
struct vdec_h264_slice_lat_dec_param {
	struct mtk_h264_sps_param sps;
	struct mtk_h264_pps_param pps;
	struct mtk_h264_slice_hd_param slice_header;
	struct slice_api_h264_scaling_matrix scaling_matrix;
	struct slice_api_h264_decode_param decode_params;
	struct mtk_h264_dpb_info h264_dpb_info[V4L2_H264_NUM_DPB_ENTRIES];
};

/**
 * struct vdec_h264_slice_info_ex - extend decode information
 *
 * @nal_info:		nal info of current picture
 * @timeout:		Decode timeout: 1 timeout, 0 no timeout
 * @bs_buf_size:	bitstream size
 * @bs_buf_addr:	bitstream buffer dma address
 * @y_fb_dma:		Y frame buffer dma address
 * @c_fb_dma:		C frame buffer dma address
 * @vdec_fb_va:	VDEC frame buffer struct virtual address
 * @crc:		Used to check whether hardware's status is right
 */
struct vdec_h264_slice_info_ex {
	u64 wdma_end_addr_offset;
	u16 nal_info;
	u16 timeout;
	u64 vdec_fb_va;
	u32 crc[8];
	u32 reserved;
};

/**
 * struct vdec_h264_slice_info - decode information
 *
 * @nal_info:		nal info of current picture
 * @timeout:		Decode timeout: 1 timeout, 0 no timeount
 * @bs_buf_size:	bitstream size
 * @bs_buf_addr:	bitstream buffer dma address
 * @y_fb_dma:		Y frame buffer dma address
 * @c_fb_dma:		C frame buffer dma address
 * @vdec_fb_va:	VDEC frame buffer struct virtual address
 * @crc:		Used to check whether hardware's status is right
 */
struct vdec_h264_slice_info {
	u16 nal_info;
	u16 timeout;
	u32 bs_buf_size;
	u64 bs_buf_addr;
	u64 y_fb_dma;
	u64 c_fb_dma;
	u64 vdec_fb_va;
	u32 crc[8];
};

/*
 * struct vdec_h264_slice_mem - memory address and size
 */
struct vdec_h264_slice_mem {
	union {
		u64 buf;
		u64 dma_addr;
	};
	union {
		size_t size;
		u64 dma_addr_end;
	};
};

/**
 * struct vdec_h264_slice_fb - frame buffer for decoding
 * @y:  current y buffer address info
 * @c:  current c buffer address info
 */
struct vdec_h264_slice_fb {
	struct vdec_h264_slice_mem y;
	struct vdec_h264_slice_mem c;
};

/**
 * struct vdec_h264_slice_vsi_ex - extend shared memory for decode information exchange
 *        between SCP and Host.
 *
 * @wdma_err_addr:		wdma error dma address
 * @wdma_start_addr:		wdma start dma address
 * @wdma_end_addr:		wdma end dma address
 * @slice_bc_start_addr:	slice bc start dma address
 * @slice_bc_end_addr:		slice bc end dma address
 * @row_info_start_addr:	row info start dma address
 * @row_info_end_addr:		row info end dma address
 * @trans_start:		trans start dma address
 * @trans_end:			trans end dma address
 * @wdma_end_addr_offset:	wdma end address offset
 *
 * @mv_buf_dma:		HW working motion vector buffer
 *				dma address (AP-W, VPU-R)
 * @dec:			decode information (AP-R, VPU-W)
 * @h264_slice_params:		decode parameters for hw used
 */
struct vdec_h264_slice_vsi_ex {
	/* LAT dec addr */
	struct vdec_h264_slice_mem bs;
	struct vdec_h264_slice_fb fb;

	struct vdec_h264_slice_mem ube;
	struct vdec_h264_slice_mem trans;
	struct vdec_h264_slice_mem row_info;
	struct vdec_h264_slice_mem err_map;
	struct vdec_h264_slice_mem slice_bc;

	struct vdec_h264_slice_mem mv_buf_dma[H264_MAX_MV_NUM];
	struct vdec_h264_slice_info_ex dec;
	struct vdec_h264_slice_lat_dec_param h264_slice_params;
};

/**
 * struct vdec_h264_slice_vsi - shared memory for decode information exchange
 *        between SCP and Host.
 *
 * @wdma_err_addr:		wdma error dma address
 * @wdma_start_addr:		wdma start dma address
 * @wdma_end_addr:		wdma end dma address
 * @slice_bc_start_addr:	slice bc start dma address
 * @slice_bc_end_addr:		slice bc end dma address
 * @row_info_start_addr:	row info start dma address
 * @row_info_end_addr:		row info end dma address
 * @trans_start:		trans start dma address
 * @trans_end:			trans end dma address
 * @wdma_end_addr_offset:	wdma end address offset
 *
 * @mv_buf_dma:		HW working motion vector buffer
 *				dma address (AP-W, VPU-R)
 * @dec:			decode information (AP-R, VPU-W)
 * @h264_slice_params:		decode parameters for hw used
 */
struct vdec_h264_slice_vsi {
	/* LAT dec addr */
	u64 wdma_err_addr;
	u64 wdma_start_addr;
	u64 wdma_end_addr;
	u64 slice_bc_start_addr;
	u64 slice_bc_end_addr;
	u64 row_info_start_addr;
	u64 row_info_end_addr;
	u64 trans_start;
	u64 trans_end;
	u64 wdma_end_addr_offset;

	u64 mv_buf_dma[H264_MAX_MV_NUM];
	struct vdec_h264_slice_info dec;
	struct vdec_h264_slice_lat_dec_param h264_slice_params;
};

/**
 * struct vdec_h264_slice_share_info - shared information used to exchange
 *                                     message between lat and core
 *
 * @sps:		sequence header information from user space
 * @dec_params:	decoder params from user space
 * @h264_slice_params:	decoder params used for hardware
 * @trans_start:	trans start dma address
 * @trans_end:		trans end dma address
 * @nal_info:		nal info of current picture
 */
struct vdec_h264_slice_share_info {
	struct v4l2_ctrl_h264_sps sps;
	struct v4l2_ctrl_h264_decode_params dec_params;
	struct vdec_h264_slice_lat_dec_param h264_slice_params;
	u64 trans_start;
	u64 trans_end;
	u16 nal_info;
};

/**
 * struct vdec_h264_slice_inst - h264 decoder instance
 *
 * @slice_dec_num:	Number of frames to be decoded
 * @ctx:		point to mtk_vcodec_dec_ctx
 * @pred_buf:		HW working prediction buffer
 * @mv_buf:		HW working motion vector buffer
 * @vpu:		VPU instance
 * @vsi_ex:		extend vsi used for lat
 * @vsi_core_ex:	extend vsi used for core
 *
 * @vsi_ctx_ex:	Local extend vsi data for this decoding context
 * @h264_slice_param:	the parameters that hardware use to decode
 *
 * @resolution_changed:resolution changed
 * @realloc_mv_buf:	reallocate mv buffer
 * @cap_num_planes:	number of capture queue plane
 *
 * @dpb:		decoded picture buffer used to store reference
 *			buffer information
 *@is_field_bitstream:	is field bitstream
 */
struct vdec_h264_slice_inst {
	unsigned int slice_dec_num;
	struct mtk_vcodec_dec_ctx *ctx;
	struct mtk_vcodec_mem pred_buf;
	struct mtk_vcodec_mem mv_buf[H264_MAX_MV_NUM];
	struct vdec_vpu_inst vpu;
	union {
		struct vdec_h264_slice_vsi_ex *vsi_ex;
		struct vdec_h264_slice_vsi *vsi;
	};
	union {
		struct vdec_h264_slice_vsi_ex *vsi_core_ex;
		struct vdec_h264_slice_vsi *vsi_core;
	};

	union {
		struct vdec_h264_slice_vsi_ex vsi_ctx_ex;
		struct vdec_h264_slice_vsi vsi_ctx;
	};
	struct vdec_h264_slice_lat_dec_param h264_slice_param;

	unsigned int resolution_changed;
	unsigned int realloc_mv_buf;
	unsigned int cap_num_planes;

	struct v4l2_h264_dpb_entry dpb[16];
	bool is_field_bitstream;
};

static int vdec_h264_slice_fill_decode_parameters(struct vdec_h264_slice_inst *inst,
						  struct vdec_h264_slice_share_info *share_info,
						  struct vdec_h264_slice_lat_dec_param *slice_data)
{
	const struct v4l2_ctrl_h264_decode_params *dec_params;
	const struct v4l2_ctrl_h264_scaling_matrix *src_matrix;
	const struct v4l2_ctrl_h264_sps *sps;
	const struct v4l2_ctrl_h264_pps *pps;

	dec_params =
		mtk_vdec_h264_get_ctrl_ptr(inst->ctx, V4L2_CID_STATELESS_H264_DECODE_PARAMS);
	if (IS_ERR(dec_params))
		return PTR_ERR(dec_params);

	src_matrix =
		mtk_vdec_h264_get_ctrl_ptr(inst->ctx, V4L2_CID_STATELESS_H264_SCALING_MATRIX);
	if (IS_ERR(src_matrix))
		return PTR_ERR(src_matrix);

	sps = mtk_vdec_h264_get_ctrl_ptr(inst->ctx, V4L2_CID_STATELESS_H264_SPS);
	if (IS_ERR(sps))
		return PTR_ERR(sps);

	pps = mtk_vdec_h264_get_ctrl_ptr(inst->ctx, V4L2_CID_STATELESS_H264_PPS);
	if (IS_ERR(pps))
		return PTR_ERR(pps);

	if (dec_params->flags & V4L2_H264_DECODE_PARAM_FLAG_FIELD_PIC) {
		mtk_vdec_err(inst->ctx, "No support for H.264 field decoding.");
		inst->is_field_bitstream = true;
		return -EINVAL;
	}

	mtk_vdec_h264_copy_sps_params(&slice_data->sps, sps);
	mtk_vdec_h264_copy_pps_params(&slice_data->pps, pps);
	mtk_vdec_h264_copy_scaling_matrix(&slice_data->scaling_matrix, src_matrix);

	memcpy(&share_info->sps, sps, sizeof(*sps));
	memcpy(&share_info->dec_params, dec_params, sizeof(*dec_params));

	return 0;
}

static int get_vdec_sig_decode_parameters(struct vdec_h264_slice_inst *inst)
{
	const struct v4l2_ctrl_h264_decode_params *dec_params;
	const struct v4l2_ctrl_h264_sps *sps;
	const struct v4l2_ctrl_h264_pps *pps;
	const struct v4l2_ctrl_h264_scaling_matrix *scaling_matrix;
	struct vdec_h264_slice_lat_dec_param *slice_param = &inst->h264_slice_param;
	struct v4l2_h264_reflist_builder reflist_builder;
	struct v4l2_h264_reference v4l2_p0_reflist[V4L2_H264_REF_LIST_LEN];
	struct v4l2_h264_reference v4l2_b0_reflist[V4L2_H264_REF_LIST_LEN];
	struct v4l2_h264_reference v4l2_b1_reflist[V4L2_H264_REF_LIST_LEN];
	u8 *p0_reflist = slice_param->decode_params.ref_pic_list_p0;
	u8 *b0_reflist = slice_param->decode_params.ref_pic_list_b0;
	u8 *b1_reflist = slice_param->decode_params.ref_pic_list_b1;

	dec_params =
		mtk_vdec_h264_get_ctrl_ptr(inst->ctx, V4L2_CID_STATELESS_H264_DECODE_PARAMS);
	if (IS_ERR(dec_params))
		return PTR_ERR(dec_params);

	sps = mtk_vdec_h264_get_ctrl_ptr(inst->ctx, V4L2_CID_STATELESS_H264_SPS);
	if (IS_ERR(sps))
		return PTR_ERR(sps);

	pps = mtk_vdec_h264_get_ctrl_ptr(inst->ctx, V4L2_CID_STATELESS_H264_PPS);
	if (IS_ERR(pps))
		return PTR_ERR(pps);

	scaling_matrix =
		mtk_vdec_h264_get_ctrl_ptr(inst->ctx, V4L2_CID_STATELESS_H264_SCALING_MATRIX);
	if (IS_ERR(scaling_matrix))
		return PTR_ERR(scaling_matrix);

	mtk_vdec_h264_update_dpb(dec_params, inst->dpb);

	mtk_vdec_h264_copy_sps_params(&slice_param->sps, sps);
	mtk_vdec_h264_copy_pps_params(&slice_param->pps, pps);
	mtk_vdec_h264_copy_scaling_matrix(&slice_param->scaling_matrix, scaling_matrix);

	mtk_vdec_h264_copy_decode_params(&slice_param->decode_params, dec_params, inst->dpb);
	mtk_vdec_h264_fill_dpb_info(inst->ctx, &slice_param->decode_params,
				    slice_param->h264_dpb_info);

	/* Build the reference lists */
	v4l2_h264_init_reflist_builder(&reflist_builder, dec_params, sps, inst->dpb);
	v4l2_h264_build_p_ref_list(&reflist_builder, v4l2_p0_reflist);
	v4l2_h264_build_b_ref_lists(&reflist_builder, v4l2_b0_reflist, v4l2_b1_reflist);

	/* Adapt the built lists to the firmware's expectations */
	mtk_vdec_h264_get_ref_list(p0_reflist, v4l2_p0_reflist, reflist_builder.num_valid);
	mtk_vdec_h264_get_ref_list(b0_reflist, v4l2_b0_reflist, reflist_builder.num_valid);
	mtk_vdec_h264_get_ref_list(b1_reflist, v4l2_b1_reflist, reflist_builder.num_valid);

	return 0;
}

static void vdec_h264_slice_fill_decode_reflist(struct vdec_h264_slice_inst *inst,
						struct vdec_h264_slice_lat_dec_param *slice_param,
						struct vdec_h264_slice_share_info *share_info)
{
	struct v4l2_ctrl_h264_decode_params *dec_params = &share_info->dec_params;
	struct v4l2_ctrl_h264_sps *sps = &share_info->sps;
	struct v4l2_h264_reflist_builder reflist_builder;
	struct v4l2_h264_reference v4l2_p0_reflist[V4L2_H264_REF_LIST_LEN];
	struct v4l2_h264_reference v4l2_b0_reflist[V4L2_H264_REF_LIST_LEN];
	struct v4l2_h264_reference v4l2_b1_reflist[V4L2_H264_REF_LIST_LEN];
	u8 *p0_reflist = slice_param->decode_params.ref_pic_list_p0;
	u8 *b0_reflist = slice_param->decode_params.ref_pic_list_b0;
	u8 *b1_reflist = slice_param->decode_params.ref_pic_list_b1;

	mtk_vdec_h264_update_dpb(dec_params, inst->dpb);

	mtk_vdec_h264_copy_decode_params(&slice_param->decode_params, dec_params,
					 inst->dpb);
	mtk_vdec_h264_fill_dpb_info(inst->ctx, &slice_param->decode_params,
				    slice_param->h264_dpb_info);

	mtk_v4l2_vdec_dbg(3, inst->ctx, "cur poc = %d\n", dec_params->bottom_field_order_cnt);
	/* Build the reference lists */
	v4l2_h264_init_reflist_builder(&reflist_builder, dec_params, sps,
				       inst->dpb);
	v4l2_h264_build_p_ref_list(&reflist_builder, v4l2_p0_reflist);
	v4l2_h264_build_b_ref_lists(&reflist_builder, v4l2_b0_reflist, v4l2_b1_reflist);

	/* Adapt the built lists to the firmware's expectations */
	mtk_vdec_h264_get_ref_list(p0_reflist, v4l2_p0_reflist, reflist_builder.num_valid);
	mtk_vdec_h264_get_ref_list(b0_reflist, v4l2_b0_reflist, reflist_builder.num_valid);
	mtk_vdec_h264_get_ref_list(b1_reflist, v4l2_b1_reflist, reflist_builder.num_valid);
}

static int vdec_h264_slice_alloc_mv_buf(struct vdec_h264_slice_inst *inst,
					struct vdec_pic_info *pic)
{
	unsigned int buf_sz = mtk_vdec_h264_get_mv_buf_size(pic->buf_w, pic->buf_h);
	struct mtk_vcodec_mem *mem;
	int i, err;

	mtk_v4l2_vdec_dbg(3, inst->ctx, "size = 0x%x", buf_sz);
	for (i = 0; i < H264_MAX_MV_NUM; i++) {
		mem = &inst->mv_buf[i];
		if (mem->va)
			mtk_vcodec_mem_free(inst->ctx, mem);
		mem->size = buf_sz;
		err = mtk_vcodec_mem_alloc(inst->ctx, mem);
		if (err) {
			mtk_vdec_err(inst->ctx, "failed to allocate mv buf");
			return err;
		}
	}

	return 0;
}

static void vdec_h264_slice_free_mv_buf(struct vdec_h264_slice_inst *inst)
{
	int i;
	struct mtk_vcodec_mem *mem;

	for (i = 0; i < H264_MAX_MV_NUM; i++) {
		mem = &inst->mv_buf[i];
		if (mem->va)
			mtk_vcodec_mem_free(inst->ctx, mem);
	}
}

static void vdec_h264_slice_get_pic_info(struct vdec_h264_slice_inst *inst)
{
	struct mtk_vcodec_dec_ctx *ctx = inst->ctx;
	u32 data[3];

	data[0] = ctx->picinfo.pic_w;
	data[1] = ctx->picinfo.pic_h;
	data[2] = ctx->capture_fourcc;
	vpu_dec_get_param(&inst->vpu, data, 3, GET_PARAM_PIC_INFO);

	ctx->picinfo.buf_w = ALIGN(ctx->picinfo.pic_w, VCODEC_DEC_ALIGNED_64);
	ctx->picinfo.buf_h = ALIGN(ctx->picinfo.pic_h, VCODEC_DEC_ALIGNED_64);
	ctx->picinfo.fb_sz[0] = inst->vpu.fb_sz[0];
	ctx->picinfo.fb_sz[1] = inst->vpu.fb_sz[1];
	inst->cap_num_planes =
		ctx->q_data[MTK_Q_DATA_DST].fmt->num_planes;

	mtk_vdec_debug(ctx, "pic(%d, %d), buf(%d, %d)",
		       ctx->picinfo.pic_w, ctx->picinfo.pic_h,
		       ctx->picinfo.buf_w, ctx->picinfo.buf_h);
	mtk_vdec_debug(ctx, "Y/C(%d, %d)", ctx->picinfo.fb_sz[0],
		       ctx->picinfo.fb_sz[1]);

	if (ctx->last_decoded_picinfo.pic_w != ctx->picinfo.pic_w ||
	    ctx->last_decoded_picinfo.pic_h != ctx->picinfo.pic_h) {
		inst->resolution_changed = true;
		if (ctx->last_decoded_picinfo.buf_w != ctx->picinfo.buf_w ||
		    ctx->last_decoded_picinfo.buf_h != ctx->picinfo.buf_h)
			inst->realloc_mv_buf = true;

		mtk_v4l2_vdec_dbg(1, inst->ctx, "resChg: (%d %d) : old(%d, %d) -> new(%d, %d)",
				  inst->resolution_changed,
				  inst->realloc_mv_buf,
				  ctx->last_decoded_picinfo.pic_w,
				  ctx->last_decoded_picinfo.pic_h,
				  ctx->picinfo.pic_w, ctx->picinfo.pic_h);
	}
}

static void vdec_h264_slice_get_crop_info(struct vdec_h264_slice_inst *inst,
					  struct v4l2_rect *cr)
{
	cr->left = 0;
	cr->top = 0;
	cr->width = inst->ctx->picinfo.pic_w;
	cr->height = inst->ctx->picinfo.pic_h;

	mtk_vdec_debug(inst->ctx, "l=%d, t=%d, w=%d, h=%d",
		       cr->left, cr->top, cr->width, cr->height);
}

static void vdec_h264_slice_setup_lat_buffer(struct vdec_h264_slice_inst *inst,
					     struct mtk_vcodec_mem *bs,
					     struct vdec_lat_buf *lat_buf)
{
	struct mtk_vcodec_mem *mem;
	int i;

	inst->vsi_ex->bs.dma_addr = (u64)bs->dma_addr;
	inst->vsi_ex->bs.size = bs->size;

	for (i = 0; i < H264_MAX_MV_NUM; i++) {
		mem = &inst->mv_buf[i];
		inst->vsi_ex->mv_buf_dma[i].dma_addr = mem->dma_addr;
		inst->vsi_ex->mv_buf_dma[i].size = mem->size;
	}
	inst->vsi_ex->ube.dma_addr = lat_buf->ctx->msg_queue.wdma_addr.dma_addr;
	inst->vsi_ex->ube.size = lat_buf->ctx->msg_queue.wdma_addr.size;

	inst->vsi_ex->row_info.dma_addr = 0;
	inst->vsi_ex->row_info.size = 0;

	inst->vsi_ex->err_map.dma_addr = lat_buf->wdma_err_addr.dma_addr;
	inst->vsi_ex->err_map.size = lat_buf->wdma_err_addr.size;

	inst->vsi_ex->slice_bc.dma_addr = lat_buf->slice_bc_addr.dma_addr;
	inst->vsi_ex->slice_bc.size = lat_buf->slice_bc_addr.size;

	inst->vsi_ex->trans.dma_addr_end = inst->ctx->msg_queue.wdma_rptr_addr;
	inst->vsi_ex->trans.dma_addr = inst->ctx->msg_queue.wdma_wptr_addr;
}

static int vdec_h264_slice_setup_core_buffer(struct vdec_h264_slice_inst *inst,
					     struct vdec_h264_slice_share_info *share_info,
					     struct vdec_lat_buf *lat_buf)
{
	struct mtk_vcodec_mem *mem;
	struct mtk_vcodec_dec_ctx *ctx = inst->ctx;
	struct vb2_v4l2_buffer *vb2_v4l2;
	struct vdec_fb *fb;
	u64 y_fb_dma, c_fb_dma = 0;
	int i;

	fb = ctx->dev->vdec_pdata->get_cap_buffer(ctx);
	if (!fb) {
		mtk_vdec_err(ctx, "fb buffer is NULL");
		return -EBUSY;
	}

	y_fb_dma = (u64)fb->base_y.dma_addr;
	if (!ctx->is_secure_playback) {
		if (ctx->q_data[MTK_Q_DATA_DST].fmt->num_planes == 1)
			c_fb_dma =
				y_fb_dma + inst->ctx->picinfo.buf_w * inst->ctx->picinfo.buf_h;
		else
			c_fb_dma = (u64)fb->base_c.dma_addr;
	}

	mtk_vdec_debug(ctx, "[h264-core] y/c addr = 0x%llx 0x%llx", y_fb_dma, c_fb_dma);

	inst->vsi_core_ex->fb.y.dma_addr = y_fb_dma;
	inst->vsi_core_ex->fb.y.size = ctx->picinfo.fb_sz[0];
	inst->vsi_core_ex->fb.c.dma_addr = c_fb_dma;
	inst->vsi_core_ex->fb.c.size = ctx->picinfo.fb_sz[1];

	inst->vsi_core_ex->dec.vdec_fb_va = (unsigned long)fb;
	inst->vsi_core_ex->dec.nal_info = share_info->nal_info;

	inst->vsi_core_ex->ube.dma_addr = lat_buf->ctx->msg_queue.wdma_addr.dma_addr;
	inst->vsi_core_ex->ube.size = lat_buf->ctx->msg_queue.wdma_addr.size;

	inst->vsi_core_ex->err_map.dma_addr = lat_buf->wdma_err_addr.dma_addr;
	inst->vsi_core_ex->err_map.size = lat_buf->wdma_err_addr.size;

	inst->vsi_core_ex->slice_bc.dma_addr = lat_buf->slice_bc_addr.dma_addr;
	inst->vsi_core_ex->slice_bc.size = lat_buf->slice_bc_addr.size;

	inst->vsi_core_ex->row_info.dma_addr = 0;
	inst->vsi_core_ex->row_info.size = 0;

	inst->vsi_core_ex->trans.dma_addr = share_info->trans_start;
	inst->vsi_core_ex->trans.dma_addr_end = share_info->trans_end;

	for (i = 0; i < H264_MAX_MV_NUM; i++) {
		mem = &inst->mv_buf[i];
		inst->vsi_core_ex->mv_buf_dma[i].dma_addr = mem->dma_addr;
		inst->vsi_core_ex->mv_buf_dma[i].size = mem->size;
	}

	vb2_v4l2 = v4l2_m2m_next_dst_buf(ctx->m2m_ctx);
	v4l2_m2m_buf_copy_metadata(&lat_buf->ts_info, vb2_v4l2, true);

	return 0;
}

static int vdec_h264_slice_init(struct mtk_vcodec_dec_ctx *ctx)
{
	struct vdec_h264_slice_inst *inst;
	enum mtk_vcodec_fw_type fw_type;
	int err, vsi_size;
	unsigned char *temp;

	inst = kzalloc(sizeof(*inst), GFP_KERNEL);
	if (!inst)
		return -ENOMEM;

	inst->ctx = ctx;

	fw_type = inst->ctx->dev->fw_handler->type;
	inst->vpu.id = mtk_vcodec_fw_get_ipi_id(fw_type, MTK_VDEC_LAT0, ctx->is_secure_playback);
	inst->vpu.core_id = mtk_vcodec_fw_get_ipi_id(fw_type, MTK_VDEC_CORE,
						     ctx->is_secure_playback);
	inst->vpu.ctx = ctx;
	inst->vpu.codec_type = ctx->current_codec;
	inst->vpu.capture_type = ctx->capture_fourcc;

	err = vpu_dec_init(&inst->vpu);
	if (err) {
		mtk_vdec_err(ctx, "vdec_h264 init err=%d", err);
		goto error_free_inst;
	}

	if (ctx->is_secure_playback) {
		inst->vsi_ex = inst->vpu.vsi;
		inst->vsi_core_ex = mtk_vcodec_dec_get_shm_buffer_va(ctx->dev, MTK_VDEC_CORE,
								     OPTEE_DATA_INDEX);
	} else if (mtk_vcodec_fw_get_type(ctx->dev->fw_handler) == VCP) {
		inst->vsi_ex = inst->vpu.vsi;
		inst->vsi_core_ex = mtk_vcodec_vcp_get_vsi(ctx->dev->fw_handler, 0);
	} else {
		if (IS_VDEC_SUPPORT_EX(ctx->dev->dec_capability)) {
			vsi_size = sizeof(struct vdec_h264_slice_vsi_ex);

			vsi_size = round_up(vsi_size, VCODEC_DEC_ALIGNED_64);
			inst->vsi_ex = inst->vpu.vsi;
			temp = (unsigned char *)inst->vsi_ex;
			inst->vsi_core_ex = (struct vdec_h264_slice_vsi_ex *)(temp + vsi_size);
		} else {
			vsi_size = sizeof(struct vdec_h264_slice_vsi);

			vsi_size = round_up(vsi_size, VCODEC_DEC_ALIGNED_64);
			inst->vsi = inst->vpu.vsi;
			temp = (unsigned char *)inst->vsi;
			inst->vsi_core = (struct vdec_h264_slice_vsi *)(temp + vsi_size);
		}
	}
	inst->resolution_changed = true;
	inst->realloc_mv_buf = true;

	mtk_vdec_debug(ctx, "lat struct size = %d,%d,%d,%d vsi: %d\n",
		       (int)sizeof(struct mtk_h264_sps_param),
		       (int)sizeof(struct mtk_h264_pps_param),
		       (int)sizeof(struct vdec_h264_slice_lat_dec_param),
		       (int)sizeof(struct mtk_h264_dpb_info),
		       vsi_size);
	mtk_vdec_debug(ctx, "lat H264 instance >> %p, codec_type = 0x%x",
		       inst, inst->vpu.codec_type);

	ctx->drv_handle = inst;
	return 0;

error_free_inst:
	kfree(inst);
	return err;
}

static void vdec_h264_slice_deinit(void *h_vdec)
{
	struct vdec_h264_slice_inst *inst = h_vdec;

	vpu_dec_deinit(&inst->vpu);
	vdec_h264_slice_free_mv_buf(inst);
	vdec_msg_queue_deinit(&inst->ctx->msg_queue, inst->ctx);

	kfree(inst);
}

#if 1
static void h264_dump_buffer(struct vb2_buffer *src_buf, int num, int mum1)
{
	void *va;
	struct file *fp;
	loff_t pos;
	int ret, i;
	size_t size;
	char name[50] = {0};

	snprintf(name, sizeof(name), "/tmp/decoder_dump_%d_%d.yuv", num, mum1);
	fp = filp_open(name, O_RDWR|O_CREAT, 0644);
	if (IS_ERR(fp)) {
		ret = PTR_ERR(fp);
		pr_err("open file failed, err = %d\n", ret);
		return;
	}

	pos = fp->f_pos;
	for (i = 0; i < src_buf->num_planes; i++) {
		va = vb2_plane_vaddr(src_buf, i) +
			   src_buf->planes[i].data_offset;
		size = (size_t)(src_buf->planes[i].bytesused-
				src_buf->planes[i].data_offset);
		kernel_write(fp, va, size, &pos);
	}
	fp->f_pos = pos;
	filp_close(fp, NULL);
}
#endif

const int y_crc[90][4] = {{0x61ace0e0, 0x83ceb75f, 0x35259fc1, 0x7ce49bbe},
{0xa285875e, 0xe4b576c4, 0x19cde34d, 0x4c3f1593},
{0xc09a17c8, 0x5c96ff56, 0x5a81f884, 0x5405cb4b},
{0xd4a426aa, 0x6620d89c, 0x7ba16733, 0x397f423d},
{0xfef531a9, 0x1f8b3d94, 0x9ad2b39f, 0x8faa5e41},
{0x7a0bf59d, 0x275a6e55, 0x470c8ff3, 0xdeb4b83b},
{0x8cf53800, 0x51ccc34e, 0x5221994e, 0x0bab6057},
{0x6eefd87e, 0x9075d681, 0x82150813, 0xfd9ea32b},
{0x1499b503, 0x5503f54d, 0x33acd684, 0xa8ddb6bb},
{0x214b1c13, 0xc920c0c7, 0x5001b237, 0x011413cd},
{0x5173acbd, 0x0c7329aa, 0xa6e2b0af, 0x7c72d8fa},
{0x38aab279, 0x016897f2, 0xeca1a921, 0xda91ece5},
{0xee291fe2, 0x2c58da44, 0xfd3aa4f2, 0x883c4bb0},
{0xb882f57f, 0x0caeff86, 0xe755a1f8, 0xdc29d1e6},
{0xf567a701, 0xadb96e8b, 0x21e23c9b, 0x178f1072},
{0x35814c0e, 0xfb3da48a, 0xd3e6e933, 0xeea93582},
{0x2211957b, 0x7dc15969, 0xd399b316, 0x9c50663d},
{0x1347dc62, 0xddd197de, 0x40ac8eff, 0xc5ac8571},
{0xa93918ba, 0x7aae4a3c, 0xb574cbcc, 0xe3059f01},
{0xf55c3fd1, 0x21fb8db5, 0x67d97a6a, 0xda4d0632},
{0x6feb1bb3, 0x1ffbef92, 0xa497bbc6, 0x10ec15ce},
{0xfeec6468, 0xfcf842fa, 0x09e9143b, 0x859c69b8},
{0xfe70aeb5, 0x7c93db6a, 0xeb89ea50, 0x8a4c3432},
{0x5bf6bafa, 0x373facf8, 0xab5d047d, 0x3b8f278a},
{0x47116a5d, 0x0623b551, 0x441724ef, 0x89fb9718},
{0x0e9a81cb, 0x8cc2d469, 0x59f3a7dc, 0x59717063},
{0xbd3fd09a, 0x50917b22, 0x0d27622d, 0x05936399},
{0x225d6731, 0x780b353d, 0xef99e231, 0x0871054d},
{0xa0d84d79, 0x0d35e801, 0x8dae269c, 0x90b85444},
{0xa370c882, 0x4c36fd4f, 0x5902e183, 0x86b98ceb},
{0x3ef24889, 0x85b061a2, 0x50d9c7a3, 0x8fd560ae},
{0x9d317169, 0x38b37526, 0x62ae5ee5, 0xc64669c8},
{0x80af5c06, 0x9c834c21, 0xb11a2721, 0xf1906959},
{0x28fd6e92, 0x59f84a12, 0x4352867d, 0xd52df5a1},
{0x34ac5ad0, 0x0aafc8d4, 0x93fcfe76, 0x87d6c23b},
{0x50056a5e, 0xf5f770f0, 0x1dede1b9, 0xaba4e204},
{0x0677fa87, 0x7874e351, 0x30b58fde, 0x5db825c6},
{0x6485cf18, 0xeaf783e0, 0x2c06d81d, 0xc504ab71},
{0x3d6dafc8, 0xd484862d, 0x368f2e79, 0xba392898},
{0x736f70ec, 0xb91b477e, 0xf5582363, 0x99d30dae},
{0xc86cb783, 0x64d685f1, 0x3dfbeaac, 0x326bc41f},
{0x243c290b, 0x16f9b63f, 0x3e59cb7f, 0xc6540e05},
{0x4ff81ae6, 0xb394f18a, 0x11b934dc, 0x8d8d7969},
{0xb9ac0c7f, 0x33df843b, 0xff49e291, 0xe9fc9ad2},
{0xac9acb1e, 0x0d588202, 0xc0af3bbc, 0x40010e39},
{0x26ba07c8, 0xbf3c5033, 0xb4a20f02, 0xa4df53ee},
{0xd7c43002, 0x97e7a0c2, 0x4ff97ba0, 0x06d737a9},
{0x08a17abf, 0x0a9d28c7, 0x1cee9390, 0x28832a2e},
{0x295b7ef1, 0xf8668ca9, 0xbec95d3a, 0x6eec6c9b},
{0xacaa89a3, 0xed0a51a1, 0xcc34fa40, 0xd1d90973},
{0x696f9ab4, 0xf63c7c4c, 0x0f44f464, 0x23624c77},
{0x8ed464fa, 0x5c9c6ee2, 0x2dd09a0a, 0xaab01a55},
{0x591e6e3a, 0x5c2d34ba, 0xa846034f, 0xe24c3f55},
{0x7aeb0031, 0x1f6dace3, 0x65c29fe3, 0x2999b766},
{0xc92cc056, 0x6bf86ed4, 0x30c87c10, 0xb53a12a1},
{0x398331d0, 0xb373c48f, 0x7dccab27, 0x6ece6705},
{0xfb87c30a, 0x111c5680, 0xac6b05d1, 0x484d41b1},
{0xe30e2a3a, 0x226f71bc, 0xded17acd, 0x2eb79eb5},
{0x4ea32506, 0xd535f58d, 0x480ca0bb, 0xce946215},
{0x2302320d, 0x2a3476ae, 0xdeabcad4, 0x65185763},
{0xd5c032b0, 0x6b5d671b, 0xa0248242, 0x4c855348},
{0xddfee95a, 0x7e275235, 0xdddc6203, 0xdf167dce},
{0x56bfa137, 0xb2f9e297, 0x713c9777, 0x6712c48e},
{0x3c2f3776, 0xac30b8f3, 0x4033e17d, 0x1bfa0b4d},
{0x74d6c4df, 0xa3e0d9c8, 0xdd92193b, 0xe3d67df4},
{0xef02a5f5, 0xe5f2a890, 0xb530b685, 0x27f49c3a},
{0x71d76418, 0x601e7291, 0x76ea1750, 0x345ad36d},
{0xdee05407, 0x63b81321, 0xca1f6ec2, 0x83ad1a41},
{0x039a2324, 0x74612af5, 0xf138a749, 0x9136fc82},
{0xb1f0ddf4, 0x3b7c3e7b, 0xdbbdee47, 0xf3bbf438},
{0xad1511fe, 0x8aa34f97, 0x8feb39d6, 0xd9816712},
{0x100eaa1a, 0x84ffab29, 0x082b79cf, 0xaa1fa426},
{0x44186164, 0x35c8d606, 0xc563d883, 0x5f3544b2},
{0xa0ebb599, 0xcc7de08f, 0xb2e05ee8, 0xf2b0e036},
{0xa8e3e253, 0x6ece9c20, 0x9ac3e844, 0xb3d5c49a},
{0x3a89f21a, 0xdce5598d, 0x8ba79997, 0xe6164591},
{0xba14887f, 0xf5b2b5d4, 0xd17024c7, 0x2ff9fff5},
{0xae809706, 0x0074f59c, 0x419b3cb6, 0x8c80aff5},
{0xbf9859a0, 0x6e4d3524, 0xf6cf1f4a, 0xff5e66b6},
{0x6b8165cc, 0x05aacd32, 0xfd6180d3, 0x60b57d58},
{0x536c43b9, 0xd6b41efb, 0xe1765616, 0x415edfba},
{0x63f9e920, 0xf3d6e06e, 0x04d3fac6, 0x98de5152},
{0xb9613d3a, 0x859bc22f, 0xc72ed4dd, 0x4fcd4b4f},
{0x50ca1cc7, 0x4a1e0de8, 0xe4c2259c, 0x5c24029d},
{0xb57f72cd, 0xfd67602b, 0x159fcba0, 0x79dcc448},
{0x74938d83, 0x1230e647, 0x91a1a122, 0x97ec02fe},
{0x3c0fa87e, 0xe119e9d1, 0xc37cf497, 0x641abb0c},
{0xc26bebd1, 0x037ef9ed, 0xde5e9765, 0xe62a2bdc},
{0xf3d41087, 0xbe2995ef, 0x76adeeb3, 0x1bdebf5d},
{0x83944b26, 0x07a79631, 0xeece078b, 0x5d475f0d}};

static int vdec_h264_slice_core_decode_ex(struct vdec_lat_buf *lat_buf)
{
	int err, timeout;
	struct mtk_vcodec_dec_ctx *ctx = lat_buf->ctx;
	struct vdec_h264_slice_inst *inst = ctx->drv_handle;
	struct vdec_h264_slice_share_info *share_info = lat_buf->private_data;
	struct vdec_vpu_inst *vpu = &inst->vpu;
	struct mtk_h264_dpb_info *dpb_info;
	int i, j, k;

	struct vb2_queue *vq;
	struct vb2_buffer *vb;

	mtk_vdec_debug(ctx, "[h264-core] vdec_h264 core decode");
	memcpy(&inst->vsi_core_ex->h264_slice_params, &share_info->h264_slice_params,
	       sizeof(share_info->h264_slice_params));

	err = vdec_h264_slice_setup_core_buffer(inst, share_info, lat_buf);
	if (err)
		goto vdec_dec_end;

	vdec_h264_slice_fill_decode_reflist(inst, &inst->vsi_core_ex->h264_slice_params,
					    share_info);
	err = vpu_dec_core(vpu);
	if (err) {
		mtk_vdec_err(ctx, "core decode err=%d", err);
		goto vdec_dec_end;
	}

	if (!ctx->is_secure_playback) {
		/* wait decoder done interrupt */
		timeout = mtk_vcodec_wait_for_done_ctx(inst->ctx, MTK_INST_IRQ_RECEIVED,
						       WAIT_INTR_TIMEOUT_MS, MTK_VDEC_CORE);
		if (timeout)
			mtk_vdec_err(ctx, "core decode timeout: pic_%d", ctx->decoded_frame_cnt);
		inst->vsi_core_ex->dec.timeout = !!timeout;

		vpu_dec_core_end(vpu);

		for (i = 0; i < 4; i++) {
			if (y_crc[ctx->decoded_frame_cnt][i] != inst->vsi_core_ex->dec.crc[i]) {
				mtk_vdec_err(ctx, "core decode frame(%d) y_crc(%d) garbage\n", ctx->decoded_frame_cnt, i);
				for (j = 0; j < V4L2_H264_NUM_DPB_ENTRIES; j++) {
					dpb_info = &(inst->vsi_core_ex->h264_slice_params.h264_dpb_info[j]);
					if (dpb_info->reference_flag) {
						vq = v4l2_m2m_get_vq(ctx->m2m_ctx, V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE);
						for (k = 0; k < VB2_MAX_FRAME; k++) {
							vb = vq->bufs[k];
							if (dpb_info->y_dma_addr == vb2_dma_contig_plane_dma_addr(vb, 0))
								h264_dump_buffer(vb, ctx->decoded_frame_cnt, j);
							break;
						}
					}
				}
				break;
			}
		}
	}

	mtk_vdec_debug(ctx, "pic[%d] crc: 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x",
		       ctx->decoded_frame_cnt,
		       inst->vsi_core_ex->dec.crc[0], inst->vsi_core_ex->dec.crc[1],
		       inst->vsi_core_ex->dec.crc[2], inst->vsi_core_ex->dec.crc[3],
		       inst->vsi_core_ex->dec.crc[4], inst->vsi_core_ex->dec.crc[5],
		       inst->vsi_core_ex->dec.crc[6], inst->vsi_core_ex->dec.crc[7]);

vdec_dec_end:
	vdec_msg_queue_update_ube_rptr(&lat_buf->ctx->msg_queue, share_info->trans_end);
	ctx->dev->vdec_pdata->cap_to_disp(ctx, !!err, lat_buf->vb2_v4l2_src);
	mtk_vdec_debug(ctx, "core decode done err=%d", err);
	ctx->decoded_frame_cnt++;
	return 0;
}

static int vdec_h264_slice_core_decode(struct vdec_lat_buf *lat_buf)
{
	struct vdec_fb *fb;
	u64 vdec_fb_va;
	u64 y_fb_dma, c_fb_dma;
	int err, timeout, i;
	struct mtk_vcodec_dec_ctx *ctx = lat_buf->ctx;
	struct vdec_h264_slice_inst *inst = ctx->drv_handle;
	struct vb2_v4l2_buffer *vb2_v4l2;
	struct vdec_h264_slice_share_info *share_info = lat_buf->private_data;
	struct mtk_vcodec_mem *mem;
	struct vdec_vpu_inst *vpu = &inst->vpu;

	mtk_vdec_debug(ctx, "[h264-core] vdec_h264 core decode");
	memcpy(&inst->vsi_core->h264_slice_params, &share_info->h264_slice_params,
	       sizeof(share_info->h264_slice_params));

	fb = ctx->dev->vdec_pdata->get_cap_buffer(ctx);
	if (!fb) {
		err = -EBUSY;
		mtk_vdec_err(ctx, "fb buffer is NULL");
		goto vdec_dec_end;
	}

	vdec_fb_va = (unsigned long)fb;
	y_fb_dma = (u64)fb->base_y.dma_addr;
	if (ctx->q_data[MTK_Q_DATA_DST].fmt->num_planes == 1)
		c_fb_dma =
			y_fb_dma + inst->ctx->picinfo.buf_w * inst->ctx->picinfo.buf_h;
	else
		c_fb_dma = (u64)fb->base_c.dma_addr;

	mtk_vdec_debug(ctx, "[h264-core] y/c addr = 0x%llx 0x%llx", y_fb_dma, c_fb_dma);

	inst->vsi_core->dec.y_fb_dma = y_fb_dma;
	inst->vsi_core->dec.c_fb_dma = c_fb_dma;
	inst->vsi_core->dec.vdec_fb_va = vdec_fb_va;
	inst->vsi_core->dec.nal_info = share_info->nal_info;
	inst->vsi_core->wdma_start_addr =
		lat_buf->ctx->msg_queue.wdma_addr.dma_addr;
	inst->vsi_core->wdma_end_addr =
		lat_buf->ctx->msg_queue.wdma_addr.dma_addr +
		lat_buf->ctx->msg_queue.wdma_addr.size;
	inst->vsi_core->wdma_err_addr = lat_buf->wdma_err_addr.dma_addr;
	inst->vsi_core->slice_bc_start_addr = lat_buf->slice_bc_addr.dma_addr;
	inst->vsi_core->slice_bc_end_addr = lat_buf->slice_bc_addr.dma_addr +
		lat_buf->slice_bc_addr.size;
	inst->vsi_core->trans_start = share_info->trans_start;
	inst->vsi_core->trans_end = share_info->trans_end;
	for (i = 0; i < H264_MAX_MV_NUM; i++) {
		mem = &inst->mv_buf[i];
		inst->vsi_core->mv_buf_dma[i] = mem->dma_addr;
	}

	vb2_v4l2 = v4l2_m2m_next_dst_buf(ctx->m2m_ctx);
	v4l2_m2m_buf_copy_metadata(&lat_buf->ts_info, vb2_v4l2, true);

	vdec_h264_slice_fill_decode_reflist(inst, &inst->vsi_core->h264_slice_params,
					    share_info);

	err = vpu_dec_core(vpu);
	if (err) {
		mtk_vdec_err(ctx, "core decode err=%d", err);
		goto vdec_dec_end;
	}

	/* wait decoder done interrupt */
	timeout = mtk_vcodec_wait_for_done_ctx(inst->ctx, MTK_INST_IRQ_RECEIVED,
					       WAIT_INTR_TIMEOUT_MS, MTK_VDEC_CORE);
	if (timeout)
		mtk_vdec_err(ctx, "core decode timeout: pic_%d", ctx->decoded_frame_cnt);
	inst->vsi_core->dec.timeout = !!timeout;

	vpu_dec_core_end(vpu);
	mtk_vdec_debug(ctx, "pic[%d] crc: 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x",
		       ctx->decoded_frame_cnt,
		       inst->vsi_core->dec.crc[0], inst->vsi_core->dec.crc[1],
		       inst->vsi_core->dec.crc[2], inst->vsi_core->dec.crc[3],
		       inst->vsi_core->dec.crc[4], inst->vsi_core->dec.crc[5],
		       inst->vsi_core->dec.crc[6], inst->vsi_core->dec.crc[7]);

vdec_dec_end:
	vdec_msg_queue_update_ube_rptr(&lat_buf->ctx->msg_queue, share_info->trans_end);
	ctx->dev->vdec_pdata->cap_to_disp(ctx, !!err, lat_buf->vb2_v4l2_src);
	mtk_vdec_debug(ctx, "core decode done err=%d", err);
	ctx->decoded_frame_cnt++;
	return 0;
}

static void vdec_h264_insert_startcode(struct mtk_vcodec_dec_dev *vcodec_dev, unsigned char *buf,
				       size_t *bs_size, struct mtk_h264_pps_param *pps)
{
	struct device *dev = &vcodec_dev->plat_dev->dev;

	/* Need to add pending data at the end of bitstream when bs_sz is small than
	 * 20 bytes for cavlc bitstream, or lat will decode fail. This pending data is
	 * useful for mt8192 and mt8195 platform.
	 *
	 * cavlc bitstream when entropy_coding_mode_flag is false.
	 */
	if (pps->entropy_coding_mode_flag || *bs_size > 20 ||
	    !(of_device_is_compatible(dev->of_node, "mediatek,mt8192-vcodec-dec") ||
	    of_device_is_compatible(dev->of_node, "mediatek,mt8195-vcodec-dec")))
		return;

	buf[*bs_size] = 0;
	buf[*bs_size + 1] = 0;
	buf[*bs_size + 2] = 1;
	buf[*bs_size + 3] = 0xff;
	(*bs_size) += 4;
}

static int vdec_h264_slice_lat_decode_ex(void *h_vdec, struct mtk_vcodec_mem *bs,
					 struct vdec_fb *fb, bool *res_chg)
{
	struct vdec_h264_slice_inst *inst = h_vdec;
	struct vdec_vpu_inst *vpu = &inst->vpu;
	struct mtk_video_dec_buf *src_buf_info;
	int err, timeout = 0;
	unsigned int data[2];
	struct vdec_lat_buf *lat_buf;
	struct vdec_h264_slice_share_info *share_info;

	if (vdec_msg_queue_init(&inst->ctx->msg_queue, inst->ctx,
				vdec_h264_slice_core_decode_ex,
				sizeof(*share_info)))
		return -ENOMEM;

	/* bs NULL means flush decoder */
	if (!bs) {
		vdec_msg_queue_wait_lat_buf_full(&inst->ctx->msg_queue);
		return vpu_dec_reset(vpu);
	}

	if (inst->is_field_bitstream)
		return -EINVAL;

	lat_buf = vdec_msg_queue_dqbuf(&inst->ctx->msg_queue.lat_ctx);
	if (!lat_buf) {
		mtk_vdec_debug(inst->ctx, "failed to get lat buffer");
		return -EAGAIN;
	}
	share_info = lat_buf->private_data;
	src_buf_info = container_of(bs, struct mtk_video_dec_buf, bs_buffer);

	lat_buf->vb2_v4l2_src = &src_buf_info->m2m_buf.vb;
	v4l2_m2m_buf_copy_metadata(&src_buf_info->m2m_buf.vb, &lat_buf->ts_info, true);

	err = vdec_h264_slice_fill_decode_parameters(inst, share_info,
						     &inst->vsi_ex->h264_slice_params);
	if (err)
		goto err_free_fb_out;

	if (!inst->ctx->is_secure_playback)
		vdec_h264_insert_startcode(inst->ctx->dev, bs->va, &bs->size,
					   &share_info->h264_slice_params.pps);

	*res_chg = inst->resolution_changed;
	if (inst->resolution_changed) {
		mtk_vdec_debug(inst->ctx, "- resolution changed -");
		if (inst->realloc_mv_buf) {
			err = vdec_h264_slice_alloc_mv_buf(inst, &inst->ctx->picinfo);
			inst->realloc_mv_buf = false;
			if (err)
				goto err_free_fb_out;
		}
		inst->resolution_changed = false;
	}

	vdec_h264_slice_setup_lat_buffer(inst, bs, lat_buf);
	mtk_vdec_debug(inst->ctx, "lat:trans(0x%llx 0x%lx) err:0x%llx",
		       inst->vsi_ex->ube.dma_addr, (unsigned long)inst->vsi_ex->ube.size,
		       inst->vsi_ex->err_map.dma_addr);

	mtk_vdec_debug(inst->ctx, "slice(0x%llx 0x%lx) rprt((0x%llx 0x%llx))",
		       inst->vsi_ex->slice_bc.dma_addr, (unsigned long)inst->vsi_ex->slice_bc.size,
		       inst->vsi_ex->trans.dma_addr, inst->vsi_ex->trans.dma_addr_end);

	err = vpu_dec_start(vpu, data, 2);
	if (err) {
		mtk_vdec_debug(inst->ctx, "lat decode err: %d", err);
		goto err_free_fb_out;
	}

	if (inst->ctx->is_secure_playback)
		share_info->trans_end = inst->vsi_ex->dec.wdma_end_addr_offset;
	else
		share_info->trans_end = inst->ctx->msg_queue.wdma_addr.dma_addr +
			inst->vsi_ex->dec.wdma_end_addr_offset;

	share_info->trans_start = inst->ctx->msg_queue.wdma_wptr_addr;
	share_info->nal_info = inst->vsi_ex->dec.nal_info;

	if (IS_VDEC_INNER_RACING(inst->ctx->dev->dec_capability)) {
		memcpy(&share_info->h264_slice_params, &inst->vsi_ex->h264_slice_params,
		       sizeof(share_info->h264_slice_params));
		vdec_msg_queue_qbuf(&inst->ctx->msg_queue.core_ctx, lat_buf);
	}

	if (!inst->ctx->is_secure_playback) {
		/* wait decoder done interrupt */
		timeout = mtk_vcodec_wait_for_done_ctx(inst->ctx, MTK_INST_IRQ_RECEIVED,
						       WAIT_INTR_TIMEOUT_MS, MTK_VDEC_LAT0);
		if (timeout)
			mtk_vdec_err(inst->ctx, "lat decode timeout: pic_%d", inst->slice_dec_num);
		inst->vsi_ex->dec.timeout = !!timeout;

		err = vpu_dec_end(vpu);
	}
	if (err == SLICE_HEADER_FULL || err == TRANS_BUFFER_FULL) {
		if (!IS_VDEC_INNER_RACING(inst->ctx->dev->dec_capability))
			vdec_msg_queue_qbuf(&inst->ctx->msg_queue.lat_ctx, lat_buf);
		inst->slice_dec_num++;
		mtk_vdec_err(inst->ctx, "lat dec fail: pic_%d err:%d", inst->slice_dec_num, err);
		return -EINVAL;
	}

	if (inst->ctx->is_secure_playback)
		share_info->trans_end = inst->vsi_ex->dec.wdma_end_addr_offset;
	else
		share_info->trans_end = inst->ctx->msg_queue.wdma_addr.dma_addr +
			inst->vsi_ex->dec.wdma_end_addr_offset;
	vdec_msg_queue_update_ube_wptr(&lat_buf->ctx->msg_queue, share_info->trans_end);

	if (!IS_VDEC_INNER_RACING(inst->ctx->dev->dec_capability)) {
		memcpy(&share_info->h264_slice_params, &inst->vsi_ex->h264_slice_params,
		       sizeof(share_info->h264_slice_params));
		vdec_msg_queue_qbuf(&inst->ctx->msg_queue.core_ctx, lat_buf);
	}
	mtk_vdec_debug(inst->ctx, "dec num: %d lat crc: 0x%x 0x%x 0x%x", inst->slice_dec_num,
		       inst->vsi_ex->dec.crc[0], inst->vsi_ex->dec.crc[1],
		       inst->vsi_ex->dec.crc[2]);

	if (!inst->ctx->is_secure_playback)
		memset(bs->va, 0, bs->size);

	inst->slice_dec_num++;
	return 0;
err_free_fb_out:
	vdec_msg_queue_qbuf(&inst->ctx->msg_queue.lat_ctx, lat_buf);
	mtk_vdec_err(inst->ctx, "slice dec number: %d err: %d", inst->slice_dec_num, err);
	return err;
}

static int vdec_h264_slice_lat_decode(void *h_vdec, struct mtk_vcodec_mem *bs,
				      struct vdec_fb *fb, bool *res_chg)
{
	struct vdec_h264_slice_inst *inst = h_vdec;
	struct vdec_vpu_inst *vpu = &inst->vpu;
	struct mtk_video_dec_buf *src_buf_info;
	int nal_start_idx, err, timeout = 0, i;
	unsigned int data[2];
	struct vdec_lat_buf *lat_buf;
	struct vdec_h264_slice_share_info *share_info;
	unsigned char *buf;
	struct mtk_vcodec_mem *mem;

	if (vdec_msg_queue_init(&inst->ctx->msg_queue, inst->ctx,
				vdec_h264_slice_core_decode,
				sizeof(*share_info)))
		return -ENOMEM;

	/* bs NULL means flush decoder */
	if (!bs) {
		vdec_msg_queue_wait_lat_buf_full(&inst->ctx->msg_queue);
		return vpu_dec_reset(vpu);
	}

	if (inst->is_field_bitstream)
		return -EINVAL;

	lat_buf = vdec_msg_queue_dqbuf(&inst->ctx->msg_queue.lat_ctx);
	if (!lat_buf) {
		mtk_vdec_debug(inst->ctx, "failed to get lat buffer");
		return -EAGAIN;
	}
	share_info = lat_buf->private_data;
	src_buf_info = container_of(bs, struct mtk_video_dec_buf, bs_buffer);

	buf = (unsigned char *)bs->va;
	nal_start_idx = mtk_vdec_h264_find_start_code(buf, bs->size);
	if (nal_start_idx < 0) {
		err = -EINVAL;
		goto err_free_fb_out;
	}

	inst->vsi->dec.nal_info = buf[nal_start_idx];
	lat_buf->vb2_v4l2_src = &src_buf_info->m2m_buf.vb;
	v4l2_m2m_buf_copy_metadata(&src_buf_info->m2m_buf.vb, &lat_buf->ts_info, true);

	err = vdec_h264_slice_fill_decode_parameters(inst, share_info,
						     &inst->vsi->h264_slice_params);
	if (err)
		goto err_free_fb_out;

	vdec_h264_insert_startcode(inst->ctx->dev, buf, &bs->size,
				   &share_info->h264_slice_params.pps);

	inst->vsi->dec.bs_buf_addr = (uint64_t)bs->dma_addr;
	inst->vsi->dec.bs_buf_size = bs->size;

	*res_chg = inst->resolution_changed;
	if (inst->resolution_changed) {
		mtk_vdec_debug(inst->ctx, "- resolution changed -");
		if (inst->realloc_mv_buf) {
			err = vdec_h264_slice_alloc_mv_buf(inst, &inst->ctx->picinfo);
			inst->realloc_mv_buf = false;
			if (err)
				goto err_free_fb_out;
		}
		inst->resolution_changed = false;
	}
	for (i = 0; i < H264_MAX_MV_NUM; i++) {
		mem = &inst->mv_buf[i];
		inst->vsi->mv_buf_dma[i] = mem->dma_addr;
	}
	inst->vsi->wdma_start_addr = lat_buf->ctx->msg_queue.wdma_addr.dma_addr;
	inst->vsi->wdma_end_addr = lat_buf->ctx->msg_queue.wdma_addr.dma_addr +
		lat_buf->ctx->msg_queue.wdma_addr.size;
	inst->vsi->wdma_err_addr = lat_buf->wdma_err_addr.dma_addr;
	inst->vsi->slice_bc_start_addr = lat_buf->slice_bc_addr.dma_addr;
	inst->vsi->slice_bc_end_addr = lat_buf->slice_bc_addr.dma_addr +
		lat_buf->slice_bc_addr.size;

	inst->vsi->trans_end = inst->ctx->msg_queue.wdma_rptr_addr;
	inst->vsi->trans_start = inst->ctx->msg_queue.wdma_wptr_addr;
	mtk_vdec_debug(inst->ctx, "lat:trans(0x%llx 0x%llx) err:0x%llx",
		       inst->vsi->wdma_start_addr,
		       inst->vsi->wdma_end_addr,
		       inst->vsi->wdma_err_addr);

	mtk_vdec_debug(inst->ctx, "slice(0x%llx 0x%llx) rprt((0x%llx 0x%llx))",
		       inst->vsi->slice_bc_start_addr,
		       inst->vsi->slice_bc_end_addr,
		       inst->vsi->trans_start,
		       inst->vsi->trans_end);
	err = vpu_dec_start(vpu, data, 2);
	if (err) {
		mtk_vdec_debug(inst->ctx, "lat decode err: %d", err);
		goto err_free_fb_out;
	}

	share_info->trans_end = inst->ctx->msg_queue.wdma_addr.dma_addr +
		inst->vsi->wdma_end_addr_offset;
	share_info->trans_start = inst->ctx->msg_queue.wdma_wptr_addr;
	share_info->nal_info = inst->vsi->dec.nal_info;

	if (IS_VDEC_INNER_RACING(inst->ctx->dev->dec_capability)) {
		memcpy(&share_info->h264_slice_params, &inst->vsi->h264_slice_params,
		       sizeof(share_info->h264_slice_params));
		vdec_msg_queue_qbuf(&inst->ctx->msg_queue.core_ctx, lat_buf);
	}

	/* wait decoder done interrupt */
	timeout = mtk_vcodec_wait_for_done_ctx(inst->ctx, MTK_INST_IRQ_RECEIVED,
					       WAIT_INTR_TIMEOUT_MS, MTK_VDEC_LAT0);
	if (timeout)
		mtk_vdec_err(inst->ctx, "lat decode timeout: pic_%d", inst->slice_dec_num);
	inst->vsi->dec.timeout = !!timeout;

	err = vpu_dec_end(vpu);
	if (err == SLICE_HEADER_FULL || err == TRANS_BUFFER_FULL) {
		if (!IS_VDEC_INNER_RACING(inst->ctx->dev->dec_capability))
			vdec_msg_queue_qbuf(&inst->ctx->msg_queue.lat_ctx, lat_buf);
		inst->slice_dec_num++;
		mtk_vdec_err(inst->ctx, "lat dec fail: pic_%d err:%d", inst->slice_dec_num, err);
		return -EINVAL;
	}

	share_info->trans_end = inst->ctx->msg_queue.wdma_addr.dma_addr +
		inst->vsi->wdma_end_addr_offset;
	vdec_msg_queue_update_ube_wptr(&lat_buf->ctx->msg_queue, share_info->trans_end);

	if (!IS_VDEC_INNER_RACING(inst->ctx->dev->dec_capability)) {
		memcpy(&share_info->h264_slice_params, &inst->vsi->h264_slice_params,
		       sizeof(share_info->h264_slice_params));
		vdec_msg_queue_qbuf(&inst->ctx->msg_queue.core_ctx, lat_buf);
	}
	mtk_vdec_debug(inst->ctx, "dec num: %d lat crc: 0x%x 0x%x 0x%x", inst->slice_dec_num,
		       inst->vsi->dec.crc[0], inst->vsi->dec.crc[1], inst->vsi->dec.crc[2]);

	inst->slice_dec_num++;
	return 0;
err_free_fb_out:
	vdec_msg_queue_qbuf(&inst->ctx->msg_queue.lat_ctx, lat_buf);
	mtk_vdec_err(inst->ctx, "slice dec number: %d err: %d", inst->slice_dec_num, err);
	return err;
}

static int vdec_h264_slice_single_decode_ex(void *h_vdec, struct mtk_vcodec_mem *bs,
					    struct vdec_fb *unused, bool *res_chg)
{
	struct vdec_h264_slice_inst *inst = h_vdec;
	struct vdec_vpu_inst *vpu = &inst->vpu;
	struct mtk_video_dec_buf *src_buf_info, *dst_buf_info;
	struct vdec_fb *fb;
	unsigned char *buf;
	unsigned int data[2], i;
	u64 y_fb_dma, c_fb_dma;
	struct mtk_vcodec_mem *mem;
	int err, nal_start_idx;

	/* bs NULL means flush decoder */
	if (!bs)
		return vpu_dec_reset(vpu);

	fb = inst->ctx->dev->vdec_pdata->get_cap_buffer(inst->ctx);
	if (!fb) {
		mtk_vdec_err(inst->ctx, "fb buffer is NULL");
		return -ENOMEM;
	}

	src_buf_info = container_of(bs, struct mtk_video_dec_buf, bs_buffer);
	dst_buf_info = container_of(fb, struct mtk_video_dec_buf, frame_buffer);

	y_fb_dma = fb->base_y.dma_addr;
	c_fb_dma = fb->base_c.dma_addr;
	mtk_vdec_debug(inst->ctx, "[h264-dec] [%d] y_dma=%llx c_dma=%llx",
		       inst->ctx->decoded_frame_cnt, y_fb_dma, c_fb_dma);

	inst->vsi_ctx_ex.bs.dma_addr = (u64)bs->dma_addr;
	inst->vsi_ctx_ex.bs.size = bs->size;
	inst->vsi_ctx_ex.fb.y.dma_addr = y_fb_dma;
	inst->vsi_ctx_ex.fb.c.dma_addr = c_fb_dma;
	inst->vsi_ctx_ex.dec.vdec_fb_va = (u64)(uintptr_t)fb;

	v4l2_m2m_buf_copy_metadata(&src_buf_info->m2m_buf.vb,
				   &dst_buf_info->m2m_buf.vb, true);
	err = get_vdec_sig_decode_parameters(inst);
	if (err)
		goto err_free_fb_out;

	memcpy(&inst->vsi_ctx_ex.h264_slice_params, &inst->h264_slice_param,
	       sizeof(inst->vsi_ctx_ex.h264_slice_params));

	buf = (unsigned char *)bs->va;
	nal_start_idx = mtk_vdec_h264_find_start_code(buf, bs->size);
	if (nal_start_idx < 0) {
		err = -EINVAL;
		goto err_free_fb_out;
	}
	inst->vsi_ctx_ex.dec.nal_info = buf[nal_start_idx];

	*res_chg = inst->resolution_changed;
	if (inst->resolution_changed) {
		mtk_vdec_debug(inst->ctx, "- resolution changed -");
		if (inst->realloc_mv_buf) {
			err = vdec_h264_slice_alloc_mv_buf(inst, &inst->ctx->picinfo);
			inst->realloc_mv_buf = false;
			if (err)
				goto err_free_fb_out;
		}
		inst->resolution_changed = false;

		for (i = 0; i < H264_MAX_MV_NUM; i++) {
			mem = &inst->mv_buf[i];
			inst->vsi_ctx_ex.mv_buf_dma[i].dma_addr = mem->dma_addr;
		}
	}

	memcpy(inst->vpu.vsi, &inst->vsi_ctx_ex, sizeof(inst->vsi_ctx_ex));
	err = vpu_dec_start(vpu, data, 2);
	if (err)
		goto err_free_fb_out;

	if (!inst->ctx->is_secure_playback) {
		/* wait decoder done interrupt */
		err = mtk_vcodec_wait_for_done_ctx(inst->ctx, MTK_INST_IRQ_RECEIVED,
						   WAIT_INTR_TIMEOUT_MS, MTK_VDEC_CORE);
		if (err)
			mtk_vdec_err(inst->ctx, "decode timeout: pic_%d",
				     inst->ctx->decoded_frame_cnt);

		inst->vsi_ex->dec.timeout = !!err;
		err = vpu_dec_end(vpu);
		if (err)
			goto err_free_fb_out;
	}

	memcpy(&inst->vsi_ctx_ex, inst->vpu.vsi, sizeof(inst->vsi_ctx_ex));
	mtk_vdec_debug(inst->ctx, "pic[%d] crc: 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x",
		       inst->ctx->decoded_frame_cnt,
		       inst->vsi_ctx_ex.dec.crc[0], inst->vsi_ctx_ex.dec.crc[1],
		       inst->vsi_ctx_ex.dec.crc[2], inst->vsi_ctx_ex.dec.crc[3],
		       inst->vsi_ctx_ex.dec.crc[4], inst->vsi_ctx_ex.dec.crc[5],
		       inst->vsi_ctx_ex.dec.crc[6], inst->vsi_ctx_ex.dec.crc[7]);

	inst->ctx->decoded_frame_cnt++;
	return 0;

err_free_fb_out:
	mtk_vdec_err(inst->ctx, "dec frame number: %d err: %d", inst->ctx->decoded_frame_cnt, err);
	return err;
}

static int vdec_h264_slice_single_decode(void *h_vdec, struct mtk_vcodec_mem *bs,
					 struct vdec_fb *unused, bool *res_chg)
{
	struct vdec_h264_slice_inst *inst = h_vdec;
	struct vdec_vpu_inst *vpu = &inst->vpu;
	struct mtk_video_dec_buf *src_buf_info, *dst_buf_info;
	struct vdec_fb *fb;
	unsigned char *buf;
	unsigned int data[2], i;
	u64 y_fb_dma, c_fb_dma;
	struct mtk_vcodec_mem *mem;
	int err, nal_start_idx;

	/* bs NULL means flush decoder */
	if (!bs)
		return vpu_dec_reset(vpu);

	fb = inst->ctx->dev->vdec_pdata->get_cap_buffer(inst->ctx);
	src_buf_info = container_of(bs, struct mtk_video_dec_buf, bs_buffer);
	dst_buf_info = container_of(fb, struct mtk_video_dec_buf, frame_buffer);

	y_fb_dma = fb ? (u64)fb->base_y.dma_addr : 0;
	c_fb_dma = fb ? (u64)fb->base_c.dma_addr : 0;
	mtk_vdec_debug(inst->ctx, "[h264-dec] [%d] y_dma=%llx c_dma=%llx",
		       inst->ctx->decoded_frame_cnt, y_fb_dma, c_fb_dma);

	inst->vsi_ctx.dec.bs_buf_addr = (u64)bs->dma_addr;
	inst->vsi_ctx.dec.bs_buf_size = bs->size;
	inst->vsi_ctx.dec.y_fb_dma = y_fb_dma;
	inst->vsi_ctx.dec.c_fb_dma = c_fb_dma;
	inst->vsi_ctx.dec.vdec_fb_va = (u64)(uintptr_t)fb;

	v4l2_m2m_buf_copy_metadata(&src_buf_info->m2m_buf.vb,
				   &dst_buf_info->m2m_buf.vb, true);
	err = get_vdec_sig_decode_parameters(inst);
	if (err)
		goto err_free_fb_out;

	memcpy(&inst->vsi_ctx.h264_slice_params, &inst->h264_slice_param,
	       sizeof(inst->vsi_ctx.h264_slice_params));

	buf = (unsigned char *)bs->va;
	nal_start_idx = mtk_vdec_h264_find_start_code(buf, bs->size);
	if (nal_start_idx < 0) {
		err = -EINVAL;
		goto err_free_fb_out;
	}
	inst->vsi_ctx.dec.nal_info = buf[nal_start_idx];

	*res_chg = inst->resolution_changed;
	if (inst->resolution_changed) {
		mtk_vdec_debug(inst->ctx, "- resolution changed -");
		if (inst->realloc_mv_buf) {
			err = vdec_h264_slice_alloc_mv_buf(inst, &inst->ctx->picinfo);
			inst->realloc_mv_buf = false;
			if (err)
				goto err_free_fb_out;
		}
		inst->resolution_changed = false;

		for (i = 0; i < H264_MAX_MV_NUM; i++) {
			mem = &inst->mv_buf[i];
			inst->vsi_ctx.mv_buf_dma[i] = mem->dma_addr;
		}
	}

	memcpy(inst->vpu.vsi, &inst->vsi_ctx, sizeof(inst->vsi_ctx));
	err = vpu_dec_start(vpu, data, 2);
	if (err)
		goto err_free_fb_out;

	/* wait decoder done interrupt */
	err = mtk_vcodec_wait_for_done_ctx(inst->ctx, MTK_INST_IRQ_RECEIVED,
					   WAIT_INTR_TIMEOUT_MS, MTK_VDEC_CORE);
	if (err)
		mtk_vdec_err(inst->ctx, "decode timeout: pic_%d", inst->ctx->decoded_frame_cnt);

	inst->vsi->dec.timeout = !!err;
	err = vpu_dec_end(vpu);
	if (err)
		goto err_free_fb_out;

	memcpy(&inst->vsi_ctx, inst->vpu.vsi, sizeof(inst->vsi_ctx));
	mtk_vdec_debug(inst->ctx, "pic[%d] crc: 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x",
		       inst->ctx->decoded_frame_cnt,
		       inst->vsi_ctx.dec.crc[0], inst->vsi_ctx.dec.crc[1],
		       inst->vsi_ctx.dec.crc[2], inst->vsi_ctx.dec.crc[3],
		       inst->vsi_ctx.dec.crc[4], inst->vsi_ctx.dec.crc[5],
		       inst->vsi_ctx.dec.crc[6], inst->vsi_ctx.dec.crc[7]);

	inst->ctx->decoded_frame_cnt++;
	return 0;

err_free_fb_out:
	mtk_vdec_err(inst->ctx, "dec frame number: %d err: %d", inst->ctx->decoded_frame_cnt, err);
	return err;
}

static int vdec_h264_slice_decode(void *h_vdec, struct mtk_vcodec_mem *bs,
				  struct vdec_fb *unused, bool *res_chg)
{
	struct vdec_h264_slice_inst *inst = h_vdec;
	int ret;

	if (!h_vdec)
		return -EINVAL;

	if (inst->ctx->dev->vdec_pdata->hw_arch == MTK_VDEC_PURE_SINGLE_CORE) {
		if (IS_VDEC_SUPPORT_EX(inst->ctx->dev->dec_capability))
			ret = vdec_h264_slice_single_decode_ex(h_vdec, bs, unused, res_chg);
		else
			ret = vdec_h264_slice_single_decode(h_vdec, bs, unused, res_chg);

		return ret;
	}

	if (IS_VDEC_SUPPORT_EX(inst->ctx->dev->dec_capability))
		ret = vdec_h264_slice_lat_decode_ex(h_vdec, bs, unused, res_chg);
	else
		ret = vdec_h264_slice_lat_decode(h_vdec, bs, unused, res_chg);

	return ret;
}

static int vdec_h264_slice_get_param(void *h_vdec, enum vdec_get_param_type type,
				     void *out)
{
	struct vdec_h264_slice_inst *inst = h_vdec;

	switch (type) {
	case GET_PARAM_PIC_INFO:
		vdec_h264_slice_get_pic_info(inst);
		break;
	case GET_PARAM_DPB_SIZE:
		*(unsigned int *)out = 6;
		break;
	case GET_PARAM_CROP_INFO:
		vdec_h264_slice_get_crop_info(inst, out);
		break;
	default:
		mtk_vdec_err(inst->ctx, "invalid get parameter type=%d", type);
		return -EINVAL;
	}
	return 0;
}

const struct vdec_common_if vdec_h264_slice_multi_if = {
	.init		= vdec_h264_slice_init,
	.decode		= vdec_h264_slice_decode,
	.get_param	= vdec_h264_slice_get_param,
	.deinit		= vdec_h264_slice_deinit,
};
