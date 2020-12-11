// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2020 MediaTek Inc.
 * Author: Yunfei Dong <yunfei.dong@mediatek.com>
 */

#include <linux/module.h>
#include <linux/slab.h>
#include <media/v4l2-mem2mem.h>
#include <media/h264-ctrls.h>
#include <media/v4l2-h264.h>
#include <media/videobuf2-dma-contig.h>

#include "../vdec_drv_if.h"
#include "../mtk_vcodec_util.h"
#include "../mtk_vcodec_dec.h"
#include "../mtk_vcodec_intr.h"
#include "../vdec_vpu_if.h"
#include "../vdec_drv_base.h"
#include "../mtk_vcodec_msg_queue.h"
#include "vdec_h264_req_common.h"

//#define dump_data

/**
 * struct mtk_h264_dec_slice_param  - parameters for decode current frame
 */
struct mtk_h264_dec_slice_param {
	struct mtk_h264_sps_param			sps;
	struct mtk_h264_pps_param			pps;
	struct mtk_h264_slice_hd_param      slice_header;
	struct slice_api_h264_scaling_matrix		scaling_matrix;
	struct slice_api_h264_decode_param		decode_params;
	struct mtk_h264_dpb_info h264_dpb_info[16];
};

/**
 * struct vdec_h264_dec_info - decode information
 * @dpb_sz		: decoding picture buffer size
 * @resolution_changed  : resoltion change happen
 * @realloc_mv_buf	: flag to notify driver to re-allocate mv buffer
 * @cap_num_planes	: number planes of capture buffer
 * @nal_info		: nal info of current picture
 * @timeout		: Decode timeout: 1 timeout, 0 no timeount
 * @bs_buf_size	: bitstream size
 * @bs_buf_addr	: bitstream buffer dma address
 * @y_fb_dma		: Y frame buffer dma address
 * @c_fb_dma		: C frame buffer dma address
 * @vdec_fb_va		: VDEC frame buffer struct virtual address
 */
struct vdec_h264_dec_info {
	uint16_t nal_info;
	uint16_t timeout;
	uint32_t bs_buf_size;
	uint64_t bs_buf_addr;
	uint64_t y_fb_dma;
	uint64_t c_fb_dma;
	uint64_t vdec_fb_va;
	uint32_t crc[8];
};

/**
 * struct vdec_h264_vsi - shared memory for decode information exchange
 *                        between VPU and Host.
 *                        The memory is allocated by VPU then mapping to Host
 *                        in vpu_dec_init() and freed in vpu_dec_deinit()
 *                        by VPU.
 *                        AP-W/R : AP is writer/reader on this item
 *                        VPU-W/R: VPU is write/reader on this item
 * @wdma_err_addr	: wdma error dma address
 * @wdma_start_addr	: wdma start dma address
 * @wdma_end_addr	: wdma end dma address
 * @slice_bc_start_addr	: slice bc start dma address
 * @slice_bc_end_addr	: slice bc end dma address
 * @trans_start	: trans start dma address
 * @trans_end	: trans end dma address
 * @wdma_end_addr_offset	: wdma end address offset
 * @mv_buf_dma	: HW working motion vector buffer dma address (AP-W, VPU-R)
 * @dec	: decode information (AP-R, VPU-W)
 * @pic	: picture information (AP-R, VPU-W)
 * @crop	: crop information (AP-R, VPU-W)
 * @h264_slice_params         : decode parameters for hw used
 */
struct vdec_h264_vsi {
	//LAT dec addr
	uint64_t  wdma_err_addr;
	uint64_t  wdma_start_addr;
	uint64_t  wdma_end_addr;
	uint64_t  slice_bc_start_addr;
	uint64_t  slice_bc_end_addr;
	uint64_t  trans_start;
	uint64_t  trans_end;
	uint64_t  wdma_end_addr_offset;

	uint64_t mv_buf_dma[H264_MAX_MV_NUM];
	struct vdec_h264_dec_info dec;
	//struct vdec_pic_info pic;
	//struct v4l2_rect crop;
	struct mtk_h264_dec_slice_param h264_slice_params;
};

struct vdec_h264_share_info {
	struct v4l2_ctrl_h264_sps sps;
	struct v4l2_ctrl_h264_slice_params slice_header;
	struct v4l2_ctrl_h264_decode_params dec_params;
	struct vdec_h264_vsi share_vsi;
};

/**
 * struct vdec_h264_slice_inst - h264 decoder instance
 * @num_nalu : how many nalus be decoded
 * @ctx      : point to mtk_vcodec_ctx
 * @pred_buf : HW working predication buffer
 * @mv_buf   : HW working motion vector buffer
 * @vpu      : VPU instance
 * @vsi      : VPU area shared with VPU
 * @vsi_ctx  : Local VSI data for this decoding context
 */
struct vdec_h264_slice_inst {
	unsigned int num_nalu;
	struct mtk_vcodec_ctx *ctx;
	struct mtk_vcodec_mem pred_buf;
	struct mtk_vcodec_mem mv_buf[H264_MAX_MV_NUM];
	struct vdec_vpu_inst vpu;
	struct vdec_h264_vsi *vsi;
	struct vdec_h264_vsi *vsi_core;
	struct vdec_h264_vsi vsi_ctx;

	unsigned int resolution_changed;
	unsigned int realloc_mv_buf;
	unsigned int cap_num_planes;
};

static void get_vdec_decode_parameters(struct vdec_h264_slice_inst *inst,
	struct vdec_h264_share_info *share_info)
{
	struct mtk_h264_dec_slice_param *slice_param = &inst->vsi->h264_slice_params;
	const struct v4l2_ctrl_h264_decode_params *dec_params =
		get_ctrl_ptr(inst->ctx, V4L2_CID_MPEG_VIDEO_H264_DECODE_PARAMS);
	const struct v4l2_ctrl_h264_slice_params *slice_header =
		get_ctrl_ptr(inst->ctx, V4L2_CID_MPEG_VIDEO_H264_SLICE_PARAMS);
	const struct v4l2_ctrl_h264_scaling_matrix *src_matrix =
		get_ctrl_ptr(inst->ctx, V4L2_CID_MPEG_VIDEO_H264_SCALING_MATRIX);
	const struct v4l2_ctrl_h264_sps *sps =
		get_ctrl_ptr(inst->ctx, V4L2_CID_MPEG_VIDEO_H264_SPS);
	const struct v4l2_ctrl_h264_pps *pps =
		get_ctrl_ptr(inst->ctx, V4L2_CID_MPEG_VIDEO_H264_PPS);

	get_h264_sps_params(&slice_param->sps,sps);
	get_h264_pps_params(&slice_param->pps, pps);
	get_h264_scaling_matrix(&slice_param->scaling_matrix, src_matrix);
	get_h264_slice_hd_params(&slice_param->slice_header, slice_header);

	share_info->sps = *sps;
	share_info->slice_header = *slice_header;
	share_info->dec_params = *dec_params;
	//memcpy(&share_info->sps, sps, sizeof(*sps));
	//memcpy(&share_info->slice_header, slice_header, sizeof(*slice_header));
	//memcpy(&share_info->dec_params, dec_params, sizeof(*dec_params));
}

void get_vdec_decode_reflist(struct mtk_vcodec_ctx *ctx,
	struct mtk_h264_dec_slice_param *slice_param,
	struct vdec_h264_share_info *share_info)
{
	struct v4l2_ctrl_h264_decode_params *dec_params = &share_info->dec_params;
	struct v4l2_ctrl_h264_slice_params *slice_header = &share_info->slice_header;
	struct v4l2_ctrl_h264_sps *sps = &share_info->sps;
	struct v4l2_h264_reflist_builder reflist_builder;
	struct v4l2_ctrl_h264_decode_params fixed_params = *dec_params;
	struct v4l2_h264_dpb_entry dpb[16];

	update_dpb(dec_params, dpb);
	memcpy(fixed_params.dpb, dpb, sizeof(dpb));

	get_h264_decode_params(&slice_param->decode_params, &fixed_params);
	mtk_v4l2_debug(3, "cur poc = %d\n", fixed_params.bottom_field_order_cnt);
	get_h264_dpb_list(ctx, &slice_param->decode_params,
		slice_param->h264_dpb_info);
	/* The firmware expects unused reference list entries to be set to 32 */
	memset_io(slice_param->decode_params.ref_pic_list_p0, 32,
	       sizeof(slice_param->decode_params.ref_pic_list_p0));
	memset_io(slice_param->decode_params.ref_pic_list_b0, 32,
	       sizeof(slice_param->decode_params.ref_pic_list_b0));
	memset_io(slice_param->decode_params.ref_pic_list_b1, 32,
	       sizeof(slice_param->decode_params.ref_pic_list_b1));

	/* Build the reference frames lists */
	v4l2_h264_init_reflist_builder(&reflist_builder, dec_params,
				       slice_header, sps, dpb);
	v4l2_h264_build_p_ref_list(&reflist_builder,
			 slice_param->decode_params.ref_pic_list_p0);
	v4l2_h264_build_b_ref_lists(&reflist_builder,
			  slice_param->decode_params.ref_pic_list_b0,
			  slice_param->decode_params.ref_pic_list_b1);

}

static int alloc_mv_buf(struct vdec_h264_slice_inst *inst,
	struct vdec_pic_info *pic)
{
	int i;
	int err;
	struct mtk_vcodec_mem *mem = NULL;
	unsigned int buf_sz = get_mv_buf_size(pic->buf_w, pic->buf_h);

	mtk_v4l2_debug(3, "size = 0x%lx", buf_sz);
	for (i = 0; i < H264_MAX_MV_NUM; i++) {
		mem = &inst->mv_buf[i];
		if (mem->va)
			mtk_vcodec_mem_free(inst->ctx, mem);
		mem->size = buf_sz;
		err = mtk_vcodec_mem_alloc(inst->ctx, mem);
		if (err) {
			mtk_vcodec_err(inst, "failed to allocate mv buf");
			return err;
		}
		//inst->vsi_ctx.mv_buf_dma[i] = mem->dma_addr;
	}

	return 0;
}

static void free_mv_buf(struct vdec_h264_slice_inst *inst)
{
	int i;
	struct mtk_vcodec_mem *mem = NULL;

	for (i = 0; i < H264_MAX_MV_NUM; i++) {
		inst->vsi_ctx.mv_buf_dma[i] = 0;
		mem = &inst->mv_buf[i];
		if (mem->va)
			mtk_vcodec_mem_free(inst->ctx, mem);
	}
}

static void get_pic_info(struct vdec_h264_slice_inst *inst,
			 struct vdec_pic_info *pic)
{
	struct mtk_vcodec_ctx *ctx = inst->ctx;

	ctx->picinfo.buf_w = (ctx->picinfo.pic_w + 15) & 0xFFFFFFF0;
	ctx->picinfo.buf_h = (ctx->picinfo.pic_h + 31) & 0xFFFFFFE0;
	ctx->picinfo.fb_sz[0] = ctx->picinfo.buf_w * ctx->picinfo.buf_h;
	ctx->picinfo.fb_sz[1] = ctx->picinfo.fb_sz[0] >> 1;
	inst->cap_num_planes =
		ctx->q_data[MTK_Q_DATA_DST].fmt->num_planes;

	pic = &ctx->picinfo;
	mtk_vcodec_debug(inst, "pic(%d, %d), buf(%d, %d)",
			 ctx->picinfo.pic_w, ctx->picinfo.pic_h,
			 ctx->picinfo.buf_w, ctx->picinfo.buf_h);
	mtk_vcodec_debug(inst, "Y/C(%d, %d)", ctx->picinfo.fb_sz[0],
		ctx->picinfo.fb_sz[1]);

	if ((ctx->last_decoded_picinfo.pic_w != ctx->picinfo.pic_w) ||
		(ctx->last_decoded_picinfo.pic_h != ctx->picinfo.pic_h)) {
		inst->resolution_changed = true;
		if ((ctx->last_decoded_picinfo.buf_w != ctx->picinfo.buf_w) ||
			(ctx->last_decoded_picinfo.buf_h != ctx->picinfo.buf_h))
			inst->realloc_mv_buf = true;

		mtk_v4l2_debug(1, "ResChg: (%d %d) : old(%d, %d) -> new(%d, %d)",
			inst->resolution_changed,
			inst->realloc_mv_buf,
			ctx->last_decoded_picinfo.pic_w,
			ctx->last_decoded_picinfo.pic_h,
			ctx->picinfo.pic_w, ctx->picinfo.pic_h);
	}
}

static void get_crop_info(struct vdec_h264_slice_inst *inst,
	struct v4l2_rect *cr)
{
	cr->left = 0;
	cr->top = 0;
	cr->width = inst->ctx->picinfo.pic_w;
	cr->height = inst->ctx->picinfo.pic_h;

	mtk_vcodec_debug(inst, "l=%d, t=%d, w=%d, h=%d",
			 cr->left, cr->top, cr->width, cr->height);
}

static void get_dpb_size(struct vdec_h264_slice_inst *inst,
	unsigned int *dpb_sz)
{
	*dpb_sz = 6;
	mtk_vcodec_debug(inst, "sz=%d", *dpb_sz);
}

static int vdec_h264_slice_init(struct mtk_vcodec_ctx *ctx)
{
	struct vdec_h264_slice_inst *inst = NULL;
	int err;

	inst = kzalloc(sizeof(*inst), GFP_KERNEL);
	if (!inst)
		return -ENOMEM;

	inst->ctx = ctx;

	inst->vpu.id = SCP_IPI_VDEC_LAT;
	inst->vpu.core_id = SCP_IPI_VDEC_CORE;
	inst->vpu.ctx = ctx;
	inst->vpu.codec_type = ctx->current_codec;

	err = vpu_dec_init(&inst->vpu);
	if (err) {
		mtk_vcodec_err(inst, "vdec_h264 init err=%d", err);
		goto error_free_inst;
	}

	inst->vsi = (struct vdec_h264_vsi *)inst->vpu.vsi;
	inst->vsi_core = (struct vdec_h264_vsi *)&(((unsigned char*)inst->vpu.vsi)[(sizeof(struct vdec_h264_vsi) + 1023) / 1024 * 1024]);
	//memcpy(&inst->vsi_ctx, inst->vsi, sizeof(inst->vsi_ctx));
	inst->resolution_changed = true;
	inst->realloc_mv_buf = true;
	inst->ctx->msg_queue.init_ok = false;

	mtk_vcodec_debug(inst, "lat struct size = %d,%d,%d,%d vsi: %d\n",
		sizeof(struct mtk_h264_sps_param),
		sizeof(struct mtk_h264_pps_param),
		sizeof(struct mtk_h264_dec_slice_param),
		sizeof(struct mtk_h264_dpb_info),
		(sizeof(struct vdec_h264_vsi) + 1023) / 1024 * 1024);
	mtk_vcodec_debug(inst, "lat H264 Instance >> %p, codec_type = 0x%x", inst, inst->vpu.codec_type);

	ctx->drv_handle = inst;
	return 0;

error_free_inst:
	kfree(inst);
	return err;
}

static void vdec_h264_slice_deinit(void *h_vdec)
{
	struct vdec_h264_slice_inst *inst =
		(struct vdec_h264_slice_inst *)h_vdec;

	mtk_vcodec_debug_enter(inst);

	vpu_dec_deinit(&inst->vpu);
	free_mv_buf(inst);
	mtk_deinit_msg_queue(inst->ctx, &inst->ctx->msg_queue);

	kfree(inst);
}

static int vdec_h264_slice_core_decode(struct mtk_vdec_lat_buf *lat_buf)
{
	struct vdec_fb *fb;
	uint64_t vdec_fb_va;
	uint64_t y_fb_dma, c_fb_dma;
	int err = 0, timeout = 0;
	struct vdec_vpu_inst *vpu;
	struct mtk_video_dec_buf *dst_buf_info;
	struct mtk_vcodec_ctx *ctx = lat_buf->ctx;
	struct vdec_h264_slice_inst *inst =
		(struct vdec_h264_slice_inst *)ctx->drv_handle;
	struct vb2_v4l2_buffer *vb2_v4l2;
	struct vdec_h264_share_info *share_info;
#ifdef dump_data
	unsigned char file_name[128];
#endif
	unsigned long start_time, end_time;

	mtk_vcodec_debug(inst, "[h264-core] vdec_h264 core decode");
	share_info = (struct vdec_h264_share_info *)lat_buf->private_data;

	memcpy(inst->vsi_core, &share_info->share_vsi, sizeof(*inst->vsi_core));
	fb = ctx->dev->vdec_pdata->get_cap_buffer(ctx);
	vpu = &inst->vpu;
	dst_buf_info = container_of(fb, struct mtk_video_dec_buf, frame_buffer);
	vdec_fb_va = (u64)(uintptr_t)fb;
	y_fb_dma = fb ? (u64)fb->base_y.dma_addr : 0;

	if (ctx->q_data[MTK_Q_DATA_DST].fmt->num_planes == 1) {
		c_fb_dma = y_fb_dma + inst->ctx->picinfo.buf_w * inst->ctx->picinfo.buf_h;
	} else
		c_fb_dma = fb ? (u64)fb->base_c.dma_addr : 0;

	mtk_vcodec_debug(inst, "[h264-core] y/c addr = 0x%x 0x%x", y_fb_dma,
		c_fb_dma);

	inst->vsi_core->dec.y_fb_dma = y_fb_dma;
	inst->vsi_core->dec.c_fb_dma = c_fb_dma;
	inst->vsi_core->dec.vdec_fb_va = vdec_fb_va;
	inst->vsi_core->wdma_start_addr = lat_buf->ctx->msg_queue.wdma_addr.dma_addr;
	inst->vsi_core->wdma_end_addr = lat_buf->ctx->msg_queue.wdma_addr.dma_addr + lat_buf->ctx->msg_queue.wdma_addr.size;
	inst->vsi_core->wdma_err_addr = lat_buf->wdma_err_addr.dma_addr;
	inst->vsi_core->slice_bc_start_addr = lat_buf->slice_bc_addr.dma_addr;
	inst->vsi_core->slice_bc_end_addr = lat_buf->slice_bc_addr.dma_addr + lat_buf->slice_bc_addr.size;

	vb2_v4l2 = v4l2_m2m_next_dst_buf(ctx->m2m_ctx);

	vb2_v4l2->vb2_buf.timestamp = lat_buf->ts_info.vb2_buf.timestamp;
	vb2_v4l2->timecode = lat_buf->ts_info.timecode;
	vb2_v4l2->field = lat_buf->ts_info.field;
	vb2_v4l2->flags = lat_buf->ts_info.flags;
	vb2_v4l2->vb2_buf.copied_timestamp = lat_buf->ts_info.vb2_buf.copied_timestamp;

	get_vdec_decode_reflist(ctx, &inst->vsi_core->h264_slice_params, share_info);
	err = vpu_dec_core(vpu);
	if (err)
		mtk_vcodec_err(inst, "[h264-core] core decode err=%d", err);
	start_time = mtk_vcodec_get_time();

	/* wait decoder done interrupt */
	timeout = mtk_vcodec_wait_for_core_done_ctx(inst->ctx,
					   MTK_INST_IRQ_RECEIVED,
					   WAIT_INTR_TIMEOUT_MS);
	if (timeout)
		mtk_vcodec_err(inst, "Core decode timeout: pic_%d", ctx->decoded_frame_cnt);
	inst->vsi_core->dec.timeout = timeout ? 1 : 0;
	end_time = mtk_vcodec_get_delta_time(start_time);
	mtk_v4l2_debug(1, "wait decode time = %ld", end_time);

	vpu_dec_core_end(vpu);

	mtk_vcodec_debug(inst, "[h264-core y_crc] 0x%x 0x%x 0x%x 0x%x",
		inst->vsi_core->dec.crc[0],
		inst->vsi_core->dec.crc[1],
		inst->vsi_core->dec.crc[2],
		inst->vsi_core->dec.crc[3]);

	mtk_vcodec_debug(inst, "[h264-core c_crc] 0x%x 0x%x 0x%x 0x%x",
			inst->vsi_core->dec.crc[4],
			inst->vsi_core->dec.crc[5],
			inst->vsi_core->dec.crc[6],
			inst->vsi_core->dec.crc[7]);

	mtk_update_ube_rptr(&lat_buf->ctx->msg_queue, inst->vsi_core->trans_end);
	ctx->dev->vdec_pdata->cap_to_disp(ctx, fb, 0);
	mtk_vcodec_debug(inst, "[h264-core] core decode done err=%d", err);
	ctx->decoded_frame_cnt++;

	return 0;
}

static int vdec_h264_slice_decode(void *h_vdec, struct mtk_vcodec_mem *bs,
				  struct vdec_fb *fb, bool *res_chg)
{
	struct vdec_h264_slice_inst *inst =
		(struct vdec_h264_slice_inst *)h_vdec;
	struct vdec_vpu_inst *vpu = &inst->vpu;
	struct mtk_video_dec_buf *src_buf_info;
	int nal_start_idx = 0, err = 0, timeout = 0;
	unsigned int nal_type, data[2], i;
	struct mtk_vdec_lat_buf *lat_buf = NULL;
	struct vdec_h264_share_info *share_info;
	unsigned char *buf;
	struct mtk_vcodec_mem *mem = NULL;

	mtk_vcodec_debug(inst, "+ [%d] ", ++inst->num_nalu);
	inst->ctx->irq_time++;
	inst->ctx->start[inst->ctx->irq_time] = mtk_vcodec_get_time();

	if (!inst->ctx->msg_queue.init_ok &&
		mtk_vdec_init_msg_queue(inst->ctx, &inst->ctx->msg_queue,
		vdec_h264_slice_core_decode, sizeof(*share_info)))
		goto err_free_fb_out;

	/* bs NULL means flush decoder */
	if (bs == NULL) {
		mtk_lat_buf_is_full(&inst->ctx->msg_queue);
		return vpu_dec_reset(vpu);
	}

	lat_buf = mtk_vdec_get_lat_buf(&inst->ctx->msg_queue);
	if (lat_buf == NULL) {
		mtk_vcodec_err(inst, "Failed to get lat buffer");
		return -1;
	}
	share_info = (struct vdec_h264_share_info *)lat_buf->private_data;
	src_buf_info = container_of(bs, struct mtk_video_dec_buf, bs_buffer);

	buf = (unsigned char *)bs->va;
	nal_start_idx = find_start_code(buf, bs->size);
	if (nal_start_idx < 0)
		goto err_free_fb_out;

	inst->vsi->dec.nal_info = buf[nal_start_idx];
	nal_type = NAL_TYPE(buf[nal_start_idx]);
	mtk_vcodec_debug(inst, "\n + NALU[%d] type %d +\n", inst->num_nalu,
			 nal_type);

	inst->vsi->dec.bs_buf_addr = (uint64_t)bs->dma_addr;
	inst->vsi->dec.bs_buf_size = bs->size;

	v4l2_m2m_buf_copy_metadata(&src_buf_info->m2m_buf.vb,
					   &lat_buf->ts_info, true);

	get_vdec_decode_parameters(inst, share_info);
	*res_chg = inst->resolution_changed;
	if (*res_chg) {
		mtk_vcodec_debug(inst, "- resolution changed -");
		if (inst->realloc_mv_buf) {
			err = alloc_mv_buf(inst, &(inst->ctx->picinfo));
			inst->realloc_mv_buf = false;
			if (err)
				goto err_free_fb_out;
		}
		*res_chg = false;
	}
	for (i = 0; i < H264_MAX_MV_NUM; i++) {
		mem = &inst->mv_buf[i];
		inst->vsi->mv_buf_dma[i] = mem->dma_addr;
	}
	inst->vsi->wdma_start_addr = lat_buf->ctx->msg_queue.wdma_addr.dma_addr;
	inst->vsi->wdma_end_addr = lat_buf->ctx->msg_queue.wdma_addr.dma_addr + lat_buf->ctx->msg_queue.wdma_addr.size;
	inst->vsi->wdma_err_addr = lat_buf->wdma_err_addr.dma_addr;
	inst->vsi->slice_bc_start_addr = lat_buf->slice_bc_addr.dma_addr;
	inst->vsi->slice_bc_end_addr = lat_buf->slice_bc_addr.dma_addr + lat_buf->slice_bc_addr.size;

	inst->vsi->trans_end = inst->ctx->msg_queue.wdma_rptr_addr;
	inst->vsi->trans_start = inst->ctx->msg_queue.wdma_wptr_addr;
	mtk_vcodec_debug(inst, "Lat: trans(0x%llx 0x%llx) err:0x%llx slice(0x%llx 0x%llx) rprt((0x%llx 0x%llx))",
		inst->vsi->wdma_start_addr,
		inst->vsi->wdma_end_addr,
		inst->vsi->wdma_err_addr,
		inst->vsi->slice_bc_start_addr,
		inst->vsi->slice_bc_end_addr,
		inst->vsi->trans_start,
		inst->vsi->trans_end);
	//memcpy(&inst->vsi->dec, &inst->vsi_ctx.dec, sizeof(inst->vsi->dec));
	//memcpy(&inst->vsi->pic, &inst->vsi_ctx.pic, sizeof(inst->vsi->pic));
	//memcpy(&inst->vsi->crop, &inst->vsi_ctx.crop, sizeof(inst->vsi->crop));
	//memcpy(&inst->vsi->h264_slice_params, &inst->vsi_ctx.h264_slice_params, sizeof(inst->vsi->h264_slice_params));
	/*inst->vsi->wdma_err_addr = inst->vsi_ctx.wdma_err_addr;
	inst->vsi->wdma_start_addr = inst->vsi_ctx.wdma_start_addr;
	inst->vsi->wdma_end_addr = inst->vsi_ctx.wdma_end_addr;
	inst->vsi->slice_bc_start_addr = inst->vsi_ctx.slice_bc_start_addr;
	inst->vsi->slice_bc_end_addr = inst->vsi_ctx.slice_bc_end_addr;
	inst->vsi->trans_start = inst->vsi_ctx.trans_start;
	inst->vsi->trans_end = inst->vsi_ctx.trans_end;
	inst->vsi->wdma_end_addr_offset = inst->vsi_ctx.wdma_end_addr_offset;*/

	err = vpu_dec_start(vpu, data, 2);
	if (err)
		mtk_vcodec_debug(inst, "\n lat decode start -\n");
	inst->ctx->time0[inst->ctx->irq_time] = mtk_vcodec_get_time();

	if (nal_type == NAL_NON_IDR_SLICE || nal_type == NAL_IDR_SLICE) {
		/* wait decoder done interrupt */
		timeout = mtk_vcodec_wait_for_done_ctx(inst->ctx,
						   MTK_INST_IRQ_RECEIVED,
						   WAIT_INTR_TIMEOUT_MS);
		inst->vsi->dec.timeout = timeout ? 1 : 0;
	}
	inst->ctx->time6[inst->ctx->irq_time] = mtk_vcodec_get_time();
	err = vpu_dec_end(vpu);
	mb();
	if (err == 2 || timeout || (err == 1 && inst->ctx->msg_queue.wdma_rptr_addr ==
		inst->ctx->msg_queue.wdma_wptr_addr)) {
		err = -1;
		goto err_free_fb_out;
	} else if (err == 1){
		goto err_free_fb_out;
	}
	mb();
	inst->vsi->trans_end = inst->ctx->msg_queue.wdma_addr.dma_addr + inst->vsi->wdma_end_addr_offset;
	inst->vsi->trans_start = inst->ctx->msg_queue.wdma_wptr_addr;
	mtk_update_ube_wptr(&lat_buf->ctx->msg_queue, inst->vsi->wdma_end_addr_offset);
	if (inst->vsi->trans_end == inst->vsi->trans_start) {
		mtk_vcodec_err(inst, "trans(0x%llx 0x%llx) wdma:0x%llx offset:0x%llx",
			inst->vsi->trans_start,
			inst->vsi->trans_end,
			inst->ctx->msg_queue.wdma_addr.dma_addr,
			inst->vsi->wdma_end_addr_offset);
		mtk_vcodec_err(inst, "trans(0x%llx 0x%llx) wdma:0x%llx offset:0x%llx",
			inst->vsi->trans_start,
			inst->vsi->trans_end,
			inst->ctx->msg_queue.wdma_addr.dma_addr,
			inst->vsi->wdma_end_addr_offset);
		mtk_vcodec_err(inst, "trans(0x%llx 0x%llx) wdma:0x%llx offset:0x%llx",
			inst->vsi->trans_start,
			inst->vsi->trans_end,
			inst->ctx->msg_queue.wdma_addr.dma_addr,
			inst->vsi->wdma_end_addr_offset);
		mtk_vcodec_err(inst, "trans(0x%llx 0x%llx) wdma:0x%llx offset:0x%llx",
			inst->vsi->trans_start,
			inst->vsi->trans_end,
			inst->ctx->msg_queue.wdma_addr.dma_addr,
			inst->vsi->wdma_end_addr_offset);
		mtk_vcodec_err(inst, "trans(0x%llx 0x%llx) wdma:0x%llx offset:0x%llx",
			inst->vsi->trans_start,
			inst->vsi->trans_end,
			inst->ctx->msg_queue.wdma_addr.dma_addr,
			inst->vsi->wdma_end_addr_offset);
	}
	memcpy(&share_info->share_vsi, inst->vsi, sizeof(inst->vsi_ctx));
	mtk_queue_buf_to_core(inst->ctx->dev, lat_buf);
	mtk_vcodec_debug(inst, "- NALU[%d] type=%d -\n", inst->num_nalu,
			 nal_type);
	
	inst->ctx->time7[inst->ctx->irq_time] = mtk_vcodec_get_time();
	if (inst->vsi->trans_end == inst->vsi->trans_start) {
		mtk_vcodec_err(inst, "trans(0x%llx 0x%llx) wdma:0x%llx offset:0x%llx",
			inst->vsi->trans_start,
			inst->vsi->trans_end,
			inst->ctx->msg_queue.wdma_addr.dma_addr,
			inst->vsi->wdma_end_addr_offset);
	}
	return err;

err_free_fb_out:
	if (lat_buf != NULL)
		mtk_queue_buf_to_lat(lat_buf);
	mtk_vcodec_err(inst, "- NALU[%d] err=%d -\n", inst->num_nalu, err);
	return err;
}

static int vdec_h264_slice_get_param(void *h_vdec,
			       enum vdec_get_param_type type, void *out)
{
	struct vdec_h264_slice_inst *inst =
		(struct vdec_h264_slice_inst *)h_vdec;

	switch (type) {
	case GET_PARAM_PIC_INFO:
		get_pic_info(inst, out);
		break;

	case GET_PARAM_DPB_SIZE:
		get_dpb_size(inst, out);
		break;

	case GET_PARAM_CROP_INFO:
		get_crop_info(inst, out);
		break;

	default:
		mtk_vcodec_err(inst, "invalid get parameter type=%d", type);
		return -EINVAL;
	}

	return 0;
}

const struct vdec_common_if vdec_h264_slice_lat_if = {
	.init		= vdec_h264_slice_init,
	.decode		= vdec_h264_slice_decode,
	.get_param	= vdec_h264_slice_get_param,
	.deinit		= vdec_h264_slice_deinit,
};

