/* Copyright 2014 The Chromium OS Authors. All rights reserved.
 * Use of this source code is governed by a BSD-style license that can be
 * found in the LICENSE file.
 */

#include "rk3288_vpu_hw.h"
#include "rk3288_vpu_hw_h264d.h"
#include <linux/types.h>
#include <linux/sort.h>
#include "rk3288_vpu_regs.h"

#include "rk3288_vpu_common.h"

#define REG_NUM_9190_DEC                        (60)
#define REG_NUM_9190_PP                         (41)
#define REG_NUM_9190_DEC_PP                     (REG_NUM_9190_DEC \
                                                +REG_NUM_9190_PP)


#define DEBUG_PR(type, param)	\
	do {	\
		if (sizeof(type)==1){	\
			pr_info("*_*"#param": 0x%02x\n", param);	\
		} else if (sizeof(type)==2) {	\
			pr_info("*_*"#param": 0x%04x\n", param);	\
		} else if (sizeof(type)==4) { \
			pr_info("*_*"#param": 0x%08x\n", param); \
		}	\
	} while(0)

void dump_sps(struct v4l2_ctrl_h264_sps *sps)
{
	DEBUG_PR(uint8_t, sps->profile_idc);
	DEBUG_PR(uint8_t, sps->constraint_set_flags);
	DEBUG_PR(uint8_t, sps->level_idc);
	DEBUG_PR(uint8_t, sps->seq_parameter_set_id);
	DEBUG_PR(uint8_t, sps->chroma_format_idc);
	DEBUG_PR(uint8_t, sps->bit_depth_luma_minus8);
	DEBUG_PR(uint8_t, sps->bit_depth_chroma_minus8);
	DEBUG_PR(uint8_t, sps->log2_max_frame_num_minus4);
	DEBUG_PR(uint8_t, sps->pic_order_cnt_type);
	DEBUG_PR(uint8_t, sps->log2_max_pic_order_cnt_lsb_minus4);
	DEBUG_PR(int32_t, sps->offset_for_non_ref_pic);
	DEBUG_PR(int32_t, sps->offset_for_top_to_bottom_field);
	DEBUG_PR(uint8_t, sps->num_ref_frames_in_pic_order_cnt_cycle);
	DEBUG_PR(uint8_t, sps->max_num_ref_frames);
	DEBUG_PR(uint16_t, sps->pic_width_in_mbs_minus1);
	DEBUG_PR(uint16_t, sps->pic_height_in_map_units_minus1);
	DEBUG_PR(uint8_t, sps->flags);
	//DEBUG_PR_S(sps->offset_for_ref_frame, sps->offset_for_ref_frame);
}

void dump_pps(struct v4l2_ctrl_h264_pps *pps)
{
	DEBUG_PR(uint8_t, pps->pic_parameter_set_id);
	DEBUG_PR(uint8_t, pps->seq_parameter_set_id);
	DEBUG_PR(uint8_t, pps->num_ref_idx_l0_default_active_minus1);
	DEBUG_PR(uint8_t, pps->num_ref_idx_l1_default_active_minus1);
	DEBUG_PR(uint8_t, pps->weighted_bipred_idc);
	DEBUG_PR(int8_t, pps->pic_init_qp_minus26);
	DEBUG_PR(int8_t, pps->pic_init_qs_minus26);
	DEBUG_PR(int8_t, pps->chroma_qp_index_offset);
	DEBUG_PR(int8_t, pps->second_chroma_qp_index_offset);
	DEBUG_PR(uint8_t, pps->flags);
}

void dump_slice(struct v4l2_ctrl_h264_slice_param *slice)
{
	DEBUG_PR(uint32_t, slice->header_bit_size);
	DEBUG_PR(uint16_t, slice->first_mb_in_slice);
	DEBUG_PR(uint8_t, slice->slice_type);
	DEBUG_PR(uint8_t, slice->pic_parameter_set_id);
	DEBUG_PR(uint8_t, slice->colour_plane_id);
	DEBUG_PR(uint16_t, slice->frame_num);
	DEBUG_PR(uint16_t, slice->idr_pic_id);
	DEBUG_PR(uint16_t, slice->pic_order_cnt_lsb);
	DEBUG_PR(int32_t, slice->delta_pic_order_cnt_bottom);
	DEBUG_PR(int32_t, slice->delta_pic_order_cnt0);
	DEBUG_PR(int32_t, slice->delta_pic_order_cnt1);
	DEBUG_PR(uint8_t, slice->redundant_pic_cnt);

	DEBUG_PR(uint32_t, slice->dec_ref_pic_marking_bitsize);
	DEBUG_PR(uint8_t, slice->cabac_init_idc);
	DEBUG_PR(int8_t, slice->slice_qp_delta);
	DEBUG_PR(int8_t, slice->slice_qs_delta);
	DEBUG_PR(uint8_t, slice->disable_deblocking_filter_idc);
	DEBUG_PR(int8_t, slice->slice_alpha_c0_offset_div2);
	DEBUG_PR(int8_t, slice->slice_beta_offset_div2);
	DEBUG_PR(uint32_t, slice->slice_group_change_cycle);
	DEBUG_PR(uint8_t, slice->num_ref_idx_l0_active_minus1);
	DEBUG_PR(uint8_t, slice->num_ref_idx_l1_active_minus1);
	DEBUG_PR(uint8_t, slice->flags);
}

void dump_dec(struct v4l2_ctrl_h264_decode_param *dec)
{
	u32 i = 0;
	DEBUG_PR(uint32_t, dec->num_slices);
	DEBUG_PR(uint8_t, dec->idr_pic_flag);
	DEBUG_PR(uint8_t, dec->nal_ref_idc);
	for (i = 0; i < 16; i++) {
		DEBUG_PR(uint8_t, dec->ref_pic_list_p0[i]);
	}
	for (i = 0; i < 16; i++) {
		DEBUG_PR(uint8_t, dec->ref_pic_list_b0[i]);
	}
	for (i = 0; i < 16; i++) {
		DEBUG_PR(uint8_t, dec->ref_pic_list_b1[i]);
	}
}

#define REGS_VALUES(pre, post) \
	{pre##post##_BASE, pre##post##_MASK, pre##post##_LSB}

#define REGS_ARRAY16_DEFINITION(name) \
	REGS_##name##_VALUES(0), REGS_##name##_VALUES(1),	\
	REGS_##name##_VALUES(2), REGS_##name##_VALUES(3),	\
	REGS_##name##_VALUES(4), REGS_##name##_VALUES(5),	\
	REGS_##name##_VALUES(6), REGS_##name##_VALUES(7),	\
	REGS_##name##_VALUES(8), REGS_##name##_VALUES(9),	\
	REGS_##name##_VALUES(10), REGS_##name##_VALUES(11),	\
	REGS_##name##_VALUES(12), REGS_##name##_VALUES(13),	\
	REGS_##name##_VALUES(14), REGS_##name##_VALUES(15)

#define REGS_LIST0_VALUES(index) \
	REGS_VALUES(HWIF_BINIT_RLIST_F, index)

#define REGS_LIST1_VALUES(index) \
	REGS_VALUES(HWIF_BINIT_RLIST_B, index)

#define REGS_LISTP_VALUES(index) \
	REGS_VALUES(HWIF_PINIT_RLIST_F, index)

static const u32 regs_list0[16][3] = {
	REGS_ARRAY16_DEFINITION(LIST0)
};

static const u32 regs_list1[16][3] = {
	REGS_ARRAY16_DEFINITION(LIST1)
};

static const u32 regs_listP[16][3] = {
	REGS_ARRAY16_DEFINITION(LISTP)
};

static void regs_write_lists(u32 *regs, uint8_t *listP,
		uint8_t *list0, uint8_t *list1)
{
	int i = 0;
	for(; i < 16; i++) {
		RK3288_REGS_WR(regs, regs_listP[i][0], regs_listP[i][1],
				regs_listP[i][2], listP[i]);
		RK3288_REGS_WR(regs, regs_list0[i][0], regs_list0[i][1],
				regs_list0[i][2], list0[i]);
		RK3288_REGS_WR(regs, regs_list1[i][0], regs_list1[i][1],
				regs_list1[i][2], list1[i]);
	}
}

#define REGS_REF_BASE_VALUES(index) \
	REGS_VALUES(HWIF_REFER, index##_BASE)

#define REGS_PIC_NUM_VALUES(index) \
	REGS_VALUES(HWIF_REFER, index##_NBR)

static const u32 regs_ref_base[16][3] = {
	REGS_ARRAY16_DEFINITION(REF_BASE)
};

static const u32 regs_pic_num[16][3] = {
	REGS_ARRAY16_DEFINITION(PIC_NUM)
};

#define H264D_TBL_SIZE sizeof(struct rk3288_vpu_h264d_priv_tbl)

int rk3288_vpu_h264d_init(struct rk3288_vpu_ctx *ctx)
{
	struct rk3288_vpu_dev *vpu = ctx->dev;
	ctx->hw.h264d.priv_tbl_buf = dma_alloc_coherent(vpu->dev,
		H264D_TBL_SIZE, &ctx->hw.h264d.priv_tbl_buf_dma, GFP_KERNEL);
	if (!ctx->hw.h264d.priv_tbl_buf) {
		vpu_err("allocate h264 priv_tbl_buf failed\n");
		return -ENOMEM;
	}
	return 0;
}

void rk3288_vpu_h264d_exit(struct rk3288_vpu_ctx *ctx)
{
	dma_free_coherent(ctx->dev->dev, H264D_TBL_SIZE,
		ctx->hw.h264d.priv_tbl_buf, ctx->hw.h264d.priv_tbl_buf_dma);
}

extern void rk3288_vpu_decode(struct rk3288_vpu_dev *vpu, const u32 *regs);/* TODO, remove this */

void rk3288_vpu_h264d_run(struct rk3288_vpu_ctx *ctx)
{
	u32 need_mvs	= 0;
	u32 mono_chrome	= 0;
	u32 i;
	u32 longterm_flags = 0;
	u32 valid_flags = 0;

	struct v4l2_ctrl_h264_sps *sps = ctx->run.h264d.sps;
	struct v4l2_ctrl_h264_pps *pps = ctx->run.h264d.pps;
	struct v4l2_ctrl_h264_slice_param *slice = ctx->run.h264d.slice_param;
	struct v4l2_ctrl_h264_decode_param *dec_param = ctx->run.h264d.decode_param;
	struct v4l2_h264_dpb_entry *pics = dec_param->dpb;

	u32 regs[REG_NUM_9190_DEC_PP];
	u8 frame_mbs_only_flag = (sps->flags & V4L2_H264_SPS_FLAG_FRAME_MBS_ONLY) ? 1 : 0;
	u8 mb_adaptive_frame_field_flag = (sps->flags & V4L2_H264_SPS_FLAG_MB_ADAPTIVE_FRAME_FIELD) ? 1 : 0;
	u8 direct_8x8_inference_flag = (sps->flags & V4L2_H264_SPS_FLAG_DIRECT_8X8_INFERENCE) ? 1 : 0;
	u8 entropy_coding_mode_flag = (pps->flags & V4L2_H264_PPS_FLAG_ENTROPY_CODING_MODE) ? 1 : 0;
	u8 weighted_pred_flag = (pps->flags & V4L2_H264_PPS_FLAG_WEIGHTED_PRED) ? 1 : 0;
	u8 deblocking_filter_control_present_flag = (pps->flags & V4L2_H264_PPS_FLAG_DEBLOCKING_FILTER_CONTROL_PRESENT) ? 1 : 0;
	u8 constrained_intra_pred_flag = (pps->flags & V4L2_H264_PPS_FLAG_CONSTRAINED_INTRA_PRED) ? 1 : 0;
	u8 redundant_pic_cnt_present_flag = (pps->flags & V4L2_H264_PPS_FLAG_REDUNDANT_PIC_CNT_PRESENT) ? 1 : 0;
	u8 transform_8x8_mode_flag = (pps->flags & V4L2_H264_PPS_FLAG_TRANSFORM_8X8_MODE) ? 1 : 0;
	u8 pic_scaling_matrix_present_flag = (pps->flags & V4L2_H264_PPS_FLAG_PIC_SCALING_MATRIX_PRESENT) ? 1 : 0;
	u8 field_pic_flag = (slice->flags & V4L2_SLICE_FLAG_FIELD_PIC) ? 1 : 0;
	u8 bottom_field_flag = (slice->flags & V4L2_SLICE_FLAG_BOTTOM_FIELD) ? 1 : 0;
	memset(regs, 0, sizeof(regs));
	vpu_debug_enter();
	dump_sps(sps);
	dump_pps(pps);
	dump_slice(slice);
	dump_dec(dec_param);
	/* hardware basic info init */
	RK3288_REGS_WRITE(regs, HWIF_DEC_TIMEOUT_E, 		1);
	RK3288_REGS_WRITE(regs, HWIF_DEC_OUT_ENDIAN, 		1);
	RK3288_REGS_WRITE(regs, HWIF_DEC_STRENDIAN_E,		1);
	RK3288_REGS_WRITE(regs, HWIF_DEC_MAX_BURST,		16);
	RK3288_REGS_WRITE(regs, HWIF_APF_THRESHOLD,		8);

	RK3288_REGS_WRITE(regs, HWIF_DEC_OUTSWAP32_E,		1);
	RK3288_REGS_WRITE(regs, HWIF_DEC_INSWAP32_E,		1);
	RK3288_REGS_WRITE(regs, HWIF_DEC_STRSWAP32_E,		1);
	RK3288_REGS_WRITE(regs, HWIF_DEC_TIMEOUT_E,		1);
	RK3288_REGS_WRITE(regs, HWIF_DEC_CLK_GATE_E,		1);
	RK3288_REGS_WRITE(regs, HWIF_DEC_E,			1);

	/* set AXI RW IDs */
	RK3288_REGS_WRITE(regs, HWIF_DEC_AXI_RD_ID,		0xff);
	RK3288_REGS_WRITE(regs, HWIF_DEC_AXI_WR_ID,		0xff);

	/* global define */
	RK3288_REGS_WRITE(regs, HWIF_PRED_BC_TAP_0_0,		1);
	RK3288_REGS_WRITE(regs, HWIF_PRED_BC_TAP_0_1,		(u32) (-5));
	RK3288_REGS_WRITE(regs, HWIF_PRED_BC_TAP_0_2,		20);

	/* sps info */
	need_mvs	= (sps->profile_idc > 66)?(1):(0);
	mono_chrome	= (sps->chroma_format_idc == 0);
	RK3288_REGS_WRITE(regs, HWIF_BLACKWHITE_E,
		sps->profile_idc >= 100 && sps->chroma_format_idc == 0);
	RK3288_REGS_WRITE(regs, HWIF_FIELDPIC_FLAG_E, !frame_mbs_only_flag);
	RK3288_REGS_WRITE(regs, HWIF_SEQ_MBAFF_E, mb_adaptive_frame_field_flag);
	RK3288_REGS_WRITE(regs, HWIF_REF_FRAMES,
		sps->max_num_ref_frames);
	{
		u32 max_frame_num = 1 << (sps->log2_max_pic_order_cnt_lsb_minus4 + 4);
		u32 frame_num_len = 0;
		while (max_frame_num >> frame_num_len)
		    frame_num_len++;
		frame_num_len--;
		RK3288_REGS_WRITE(regs, HWIF_FRAMENUM_LEN,
			frame_num_len);
		vpu_debug(7, "reg%02d bit %02d HWIF_FRAMENUM_LEN %d\n",
			HWIF_FRAMENUM_LEN_BASE,HWIF_FRAMENUM_LEN_LSB,frame_num_len);
	}
	RK3288_REGS_WRITE(regs, HWIF_PIC_MB_WIDTH,
		sps->pic_width_in_mbs_minus1 + 1);
	RK3288_REGS_WRITE(regs, HWIF_PIC_MB_HEIGHT_P,
		sps->pic_height_in_map_units_minus1 + 1);
	RK3288_REGS_WRITE(regs, HWIF_DIR_8X8_INFER_E, direct_8x8_inference_flag);
	RK3288_REGS_WRITE(regs, HWIF_PICORD_COUNT_E,
		need_mvs);

	/* pps info */
	RK3288_REGS_WRITE(regs, HWIF_CABAC_E, entropy_coding_mode_flag);
	RK3288_REGS_WRITE(regs, HWIF_REFIDX0_ACTIVE,
		pps->num_ref_idx_l0_default_active_minus1 + 1);
	RK3288_REGS_WRITE(regs, HWIF_REFIDX1_ACTIVE,
		pps->num_ref_idx_l1_default_active_minus1 + 1);
	RK3288_REGS_WRITE(regs, HWIF_WEIGHT_PRED_E, weighted_pred_flag);
	RK3288_REGS_WRITE(regs, HWIF_WEIGHT_BIPR_IDC, pps->weighted_bipred_idc);
	RK3288_REGS_WRITE(regs, HWIF_INIT_QP, pps->pic_init_qp_minus26 + 26);
	RK3288_REGS_WRITE(regs, HWIF_CH_QP_OFFSET,
		pps->chroma_qp_index_offset);
	RK3288_REGS_WRITE(regs, HWIF_CH_QP_OFFSET2, pps->second_chroma_qp_index_offset);


  	RK3288_REGS_WRITE(regs, HWIF_FILT_CTRL_PRES, deblocking_filter_control_present_flag);
	RK3288_REGS_WRITE(regs, HWIF_CONST_INTRA_E, constrained_intra_pred_flag);
	RK3288_REGS_WRITE(regs, HWIF_RDPIC_CNT_PRES, redundant_pic_cnt_present_flag);
	RK3288_REGS_WRITE(regs, HWIF_8X8TRANS_FLAG_E, transform_8x8_mode_flag);
	RK3288_REGS_WRITE(regs, HWIF_TYPE1_QUANT_E, pic_scaling_matrix_present_flag);

	/*
	 TODO, we need three table in dec_param.
	for (i = 0; i < 17; i++) {
		vpu_debug(3, "poc [%02d]: %08x %08x\n", i,
			dec_param->pri_tbls.poc[i*2+0],
			dec_param->pri_tbls.poc[i*2+1]);
	}

	memcpy(ctx->hw.h264d.priv_tbl_buf, &dec_param->pri_tbls,
		sizeof(struct rk3288_vpu_h264d_priv_tbl));
	*/

	regs_write_lists(regs, dec_param->ref_pic_list_p0,
		dec_param->ref_pic_list_b0, dec_param->ref_pic_list_b1);
	/*
	 * TODO: add longterm flag and valid flags to header
	 */
	for (i = 0; i < 16; i++) {
		valid_flags    <<= 1;
		longterm_flags <<= 1;
		if (pics[i].flags & V4L2_H264_DPB_ENTRY_FLAG_ACTIVE)
			valid_flags    |= 1;
		if (pics[i].flags & V4L2_H264_DPB_ENTRY_FLAG_LONG_TERM)
			longterm_flags |= 1;
	}
	valid_flags    <<= 16;
	longterm_flags <<= 16;
	RK3288_REGS_WRITE(regs, HWIF_REFER_LTERM_E, longterm_flags);
	RK3288_REGS_WRITE(regs, HWIF_REFER_VALID_E, valid_flags);

	for(i = 0; i < 16; i++) {
		if (pics[i].flags & V4L2_H264_DPB_ENTRY_FLAG_ACTIVE) {
			if (pics[i].flags & V4L2_H264_DPB_ENTRY_FLAG_LONG_TERM) {
				RK3288_REGS_WR(regs, regs_pic_num[i][0],
						     regs_pic_num[i][1],
						     regs_pic_num[i][2],
						     pics[i].pic_num);
			} else {
				RK3288_REGS_WR(regs, regs_pic_num[i][0],
						     regs_pic_num[i][1],
						     regs_pic_num[i][2],
						     pics[i].frame_num);
			}
		}
	}

	/* slice header info */
	RK3288_REGS_WRITE(regs, HWIF_PPS_ID,
		slice->pic_parameter_set_id);
	RK3288_REGS_WRITE(regs, HWIF_FRAMENUM,
		slice->frame_num);


	RK3288_REGS_WRITE(regs, HWIF_PIC_INTERLACE_E,!frame_mbs_only_flag &&
		(mb_adaptive_frame_field_flag|| field_pic_flag));
	RK3288_REGS_WRITE(regs, HWIF_PIC_FIELDMODE_E,
		field_pic_flag);
	vpu_debug(7, "reg%02d bit %02d HWIF_PIC_FIELDMODE_E %d\n",
		HWIF_PIC_FIELDMODE_E_BASE,HWIF_PIC_FIELDMODE_E_LSB, field_pic_flag);

	RK3288_REGS_WRITE(regs, HWIF_PIC_TOPFIELD_E,
		!bottom_field_flag);
	RK3288_REGS_WRITE(regs, HWIF_IDR_PIC_E,
		dec_param->idr_pic_flag);
	RK3288_REGS_WRITE(regs, HWIF_IDR_PIC_ID,
		slice->idr_pic_id);
	RK3288_REGS_WRITE(regs, HWIF_REFPIC_MK_LEN,
		slice->dec_ref_pic_marking_bitsize);
	/* TODO: need poc bitsize */
	RK3288_REGS_WRITE(regs, HWIF_POC_LENGTH,
		0/* slice->dec_poc_bitsize */);

	/* memory info */
	/* TODO RK3288_REGS_WRITE(regs, HWIF_START_CODE_E,
		slice->dec_have_start_code_flag); */

	RK3288_REGS_WRITE(regs, HWIF_CH_8PIX_ILEAV_E, 0);
	RK3288_REGS_WRITE(regs, HWIF_STRM_START_BIT,
		0/*TODO, not 0, should be replaced by slice->slice_data_offset */);
	RK3288_REGS_WRITE(regs, HWIF_RLC_VLC_BASE,
		ctx->src_buf[0]);
	RK3288_REGS_WRITE(regs, HWIF_DEC_OUT_BASE,
		ctx->dst_buf);
	if (need_mvs) {
		u32 pic_width_in_mbs = sps->pic_width_in_mbs_minus1 + 1;
		u32 pic_height_in_map_units = sps->pic_height_in_map_units_minus1 + 1;
		u32 pic_size_in_mbs = pic_width_in_mbs
			* pic_height_in_map_units;
		u32 mv_offset = pic_size_in_mbs * 256 * 3 / 2
			+(bottom_field_flag ? (pic_width_in_mbs * 32) : 0);
		RK3288_REGS_WRITE(regs, HWIF_DIR_MV_BASE,
			ctx->dst_buf + mv_offset);
		RK3288_REGS_WRITE(regs, HWIF_WRITE_MVS_E, 1);
	}

	/* TODO, fill dpb buffer address, need status[2] */
	/*
	for (i = 0; i < 16; i++) {
		if (((dpb[i].status[0] > PIC_NON_EXISTING) &&
		     (dpb[i].status[0] != PIC_EMPTY)) &&
		    ((dpb[i].status[1] > PIC_NON_EXISTING) &&
		     (dpb[i].status[1] != PIC_EMPTY))) {
			RK3288_REGS_WR(regs,
				regs_ref_base[i][0],
				regs_ref_base[i][1],
				regs_ref_base[i][2],
				ctx->run.h264d.dpb_buf[i]);
		} else {
			RK3288_REGS_WR(regs,
				regs_ref_base[i][0],
				regs_ref_base[i][1],
				regs_ref_base[i][2],
				ctx->dst_buf);
		}
	}
	*/
	for(i = 0; i < 16; i++) {
		if (pics[i].flags & V4L2_H264_DPB_ENTRY_FLAG_ACTIVE) {
			RK3288_REGS_WR(regs,
				regs_ref_base[i][0],
				regs_ref_base[i][1],
				regs_ref_base[i][2],
				ctx->run.h264d.dpb_buf[i]);
		} else {
			RK3288_REGS_WR(regs,
				regs_ref_base[i][0],
				regs_ref_base[i][1],
				regs_ref_base[i][2],
				ctx->dst_buf);
		}
	}

	RK3288_REGS_WRITE(regs, HWIF_STREAM_LEN,  ctx->src_size[0]);
	RK3288_REGS_WRITE(regs, HWIF_QTABLE_BASE,
		ctx->hw.h264d.priv_tbl_buf_dma);

	/* Start the hardware. */
	rk3288_vpu_decode(ctx->dev, regs);
	vpu_debug_leave();
}
