#include "rk_vdpu_reg_gen.h"
#include "rk_reg_gen_wrapper.h"

#ifndef membersize
#define membersize(TYPE, MEMBER) 		(sizeof(((TYPE *)0)->MEMBER))
#endif

struct rk_vpu_para_set {
	struct rk_vpu_info_sps*			sps;
	struct rk_vpu_info_pps*			pps;
	struct rk_vpu_info_scaling*		scaling;
	struct rk_vpu_info_slice*		slice;
	struct rk_vpu_info_dpb*			dpb;
	struct rk_vpu_info_mem*			mem;
};

/*
 * helper structure in h264d_ctx storage
 * NOTE: there is not poc and scaling list in storage, they are written to memory directly
 */
struct rk_vpu_h264d_hnd {
	struct rk_vdpu_hw_ctx_hdr		hdr;
	struct rk_vdpu_h264d_hw_ctx		ctx;

	// intermedia data
	struct rk_vpu_info_sps			sps;
	struct rk_vpu_info_pps			pps;
	struct rk_vpu_info_scaling		scaling;
	struct rk_vpu_info_slice		slice;
	struct rk_vpu_info_dpb			dpb;
	struct rk_vpu_info_mem			mem;

	// hardware configure data
	struct rk_vdpu_regs			regs_info;
	uint32_t				regs_file[60];
};

#define RK_VPU_H264D_REGS_SIZE			(membersize(struct rk_vpu_h264d_hnd, regs))

#define GET_TYPE_PTR(hnd, offset, type)		(type *)((void*)(hnd)+(offset))

int32_t rk_vpu_get_hw_ctx_hdr(struct rk_vdpu_hw_ctx_hdr *hdr, enum vpu_codec_mode type)
{
	int32_t ret = 0;
	// TODO: hardware information detection, use vpu_service api to detect HW version
	hdr->magic   = 0x12345678;
	switch (type) {
	case RK_VPU_CODEC_H264D : {
		// buffer length definition
		hdr->len = sizeof(struct rk_vpu_h264d_hnd);
	} break;
	case RK_VPU_CODEC_VP8D : {
	} break;
	case RK_VPU_CODEC_H264E : {
	} break;
	case RK_VPU_CODEC_VP8E : {
	} break;
	default : {
		ret = -1;
	} break;
	}
	if (ret == 0) {
		hdr->type = type;
	} else {
		hdr->type = RK_VPU_CODEC_NONE;
	}
	return ret;
}


static int32_t rk_v4l2_build_h264d_ctx(vpu_ctx_hnd hnd)
{
	struct rk_vpu_h264d_hnd *h264_hnd = (struct rk_vpu_h264d_hnd *)hnd;
	struct rk_vdpu_h264d_hw_ctx *ctx = &h264_hnd->ctx;
	struct rk_vdpu_regs* regs;
	ctx->sps	= &h264_hnd->sps;
	ctx->pps	= &h264_hnd->pps;
	ctx->scaling	= &h264_hnd->scaling;
	ctx->slice	= &h264_hnd->slice;
	ctx->dpb	= &h264_hnd->dpb;
	ctx->mem	= &h264_hnd->mem;
	ctx->regs	= &h264_hnd->regs_info;

	regs		= ctx->regs;
	regs->regs_base	= h264_hnd->regs_file;
	regs->regs_size = sizeof(h264_hnd->regs_file);
	regs->regs_log  = 0;

	return 0;
}

/*
 * translate input v4l2 interface to required context
 */
static int32_t convert_v4l2_to_vpu(struct rk_v4l2_h264d_para* v4l2, struct rk_vdpu_h264d_hw_ctx* ctx)
{
	// TODO: 1. setup all sps/pps/scaling/slice code related information
	// TODO: 2. get input stream address and detect stream type
	// TODO: 3. check dpb buffers' address and fill
	// TODO: 4. separate reconstruct picture buffer into pix / mv / cabac buffer and get address
	/*
	 * recon buffer layout:
	 * ------------
	 * |   pixel  |
	 * ------------
	 * |  mv_info |
	 * ------------
	 * |   cabac  |
	 * ------------
	 * |   pocs   |
	 * ------------
	 * |  scaling |
	 * ------------
	 */

	return 0;
}

static int32_t rk_v4l2_set_h264d_ctx(vpu_ctx_hnd hnd, struct rk_v4l2_h264d_para* v4l2)
{
	struct rk_vpu_h264d_hnd *h264_hnd = (struct rk_vpu_h264d_hnd *)hnd;
	struct rk_vdpu_h264d_hw_ctx *ctx = &h264_hnd->ctx;

	convert_v4l2_to_vpu(v4l2, ctx);

	rk_vpu_h264d_reg_gen(ctx);

	return 0;
}

int32_t rk_vpu_create_hw_ctx_hnd(vpu_ctx_hnd hnd, struct rk_vdpu_hw_ctx_hdr *hdr, union rk_v4l2_para_set* para)
{
	int32_t ret = 0;

	// TODO: check hnd/hdr/para is valid

	// save header to handle beginning
	memcpy(hnd, hdr, sizeof(struct rk_vdpu_hw_ctx_hdr));

	// create hardware context structure first
	//
	// ------------
	// |  header  |
	// ------------
	// |  pointer |
	// ------------
	// |  storage |
	// ------------
	//
	switch (hdr->type) {
	case RK_VPU_CODEC_H264D : {
		rk_v4l2_build_h264d_ctx(hnd);
	} break;
	case RK_VPU_CODEC_VP8D : {
	} break;
	case RK_VPU_CODEC_H264E : {
	} break;
	case RK_VPU_CODEC_VP8E : {
	} break;
	default : {
		ret = -1;
	} break;
	}

	// run different handle initial process by type
	switch (hdr->type) {
	case RK_VPU_CODEC_H264D : {
		rk_v4l2_set_h264d_ctx(hnd, &para->h264d);
	} break;
	case RK_VPU_CODEC_VP8D : {
	} break;
	case RK_VPU_CODEC_H264E : {
	} break;
	case RK_VPU_CODEC_VP8E : {
	} break;
	default : {
		ret = -1;
	} break;
	}

	return ret;
}

struct rk_vdpu_regs* rk_vpu_hnd_get_regs(vpu_ctx_hnd hnd)
{
	struct rk_vdpu_regs* regs = NULL;
	struct rk_vdpu_hw_ctx_hdr *hdr = (struct rk_vdpu_hw_ctx_hdr *)hnd;
	switch (hdr->type) {
	case RK_VPU_CODEC_H264D : {
		struct rk_vpu_h264d_hnd *h264_hnd = (struct rk_vpu_h264d_hnd *)hnd;
		struct rk_vdpu_h264d_hw_ctx *ctx = &h264_hnd->ctx;
		regs = ctx->regs;
	} break;
	case RK_VPU_CODEC_VP8D : {
	} break;
	case RK_VPU_CODEC_H264E : {
	} break;
	case RK_VPU_CODEC_VP8E : {
	} break;
	default : {
	} break;
	}
	return regs;
}

