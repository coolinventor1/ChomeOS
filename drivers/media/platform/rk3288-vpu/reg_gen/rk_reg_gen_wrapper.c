#include "rk_vdpu_reg_gen.h"
#include "rk_reg_gen_wrapper.h"

struct rk_vpu_para_set {
	struct rk_vpu_info_sps*			sps;
	struct rk_vpu_info_pps*			pps;
	struct rk_vpu_info_scaling*		scaling;
	struct rk_vpu_info_slice*		slice;
	struct rk_vpu_info_dpb*			dpb;
	struct rk_vpu_info_mem*			mem;
};

#define GET_TYPE_PTR(hnd, offset, type)		(type *)((void*)(hnd)+(offset))

#define RK_VPU_H264D_REGS_SIZE			(60 * sizeof(uint32_t))
#define RK_VPU_H264D_POCS_SIZE			(34 * sizeof(int32_t))
#define RK_VPU_H264D_SCALING_SIZE		(6  * 16 + 2 * 64)
/*
 * regs : register file descriptor information
 * pocs : picture order counter
 * scale: scaling list table
 */
struct rk_vdpu_h264d_hw_ctx {
	struct rk_vdpu_regs*	regs;
	int32_t*		pocs;
	uint8_t*		scale;
};

int32_t rk_vpu_get_hw_ctx_hdr(struct rk_vdpu_hw_ctx_hdr *hdr, enum vpu_codec_mode type)
{
	int32_t ret = 0;
	// TODO: hardware information detection, use vpu_service api to detect HW version
	hdr->magic   = 0x12345678;
	switch (type) {
	case RK_VPU_CODEC_H264D : {
		// buffer length definition
		hdr->len     = sizeof(struct rk_vdpu_h264d_hw_ctx)	// context info size
			+ RK_VPU_H264D_REGS_SIZE			// register file size
			+ RK_VPU_H264D_POCS_SIZE			// poc buffer size
			+ RK_VPU_H264D_SCALING_SIZE;			// scaling table size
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
	uint32_t offset = sizeof(struct rk_vdpu_hw_ctx_hdr);
	struct rk_vdpu_h264d_hw_ctx *ctx = GET_TYPE_PTR(hnd, offset, struct rk_vdpu_h264d_hw_ctx);
	offset += sizeof(struct rk_vdpu_h264d_hw_ctx);
	ctx->regs = GET_TYPE_PTR(hnd, offset, struct rk_vdpu_regs);
	offset += sizeof(struct rk_vdpu_regs);
	ctx->regs->regs_size = RK_VPU_H264D_REGS_SIZE;
	ctx->regs->regs_base = GET_TYPE_PTR(hnd, offset, uint32_t);
	offset += RK_VPU_H264D_REGS_SIZE;
	ctx->pocs = GET_TYPE_PTR(hnd, offset, int32_t);
	offset += RK_VPU_H264D_POCS_SIZE;
	ctx->scale = GET_TYPE_PTR(hnd, offset, uint8_t);

	return 0;
}

static int32_t convert_v4l2_to_vpu(struct rk_v4l2_h264d_para* v4l2, struct rk_vpu_para_set *vpu)
{
	return 0;
}

static int32_t rk_v4l2_set_h264d_ctx(vpu_ctx_hnd hnd, struct rk_v4l2_h264d_para* v4l2)
{
	struct rk_vpu_info_sps		sps;
	struct rk_vpu_info_pps		pps;
	struct rk_vpu_info_scaling	scaling;
	struct rk_vpu_info_slice	slice;
	struct rk_vpu_info_dpb		dpb;
	struct rk_vpu_info_mem		mem;

	struct rk_vpu_para_set vpu_set;
	vpu_set.sps	= &sps;
	vpu_set.pps	= &pps;
	vpu_set.scaling	= &scaling;
	vpu_set.slice	= &slice;
	vpu_set.dpb	= &dpb;
	vpu_set.mem	= &mem;

	convert_v4l2_to_vpu(v4l2, &vpu_set);

	rk_vpu_h264d_reg_gen(vpu_set.sps, vpu_set.pps, vpu_set.dpb, vpu_set.mem,
			 vpu_set.slice, vpu_set.scaling, rk_vpu_hnd_get_regs(hnd));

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
		struct rk_vdpu_h264d_hw_ctx* ctx = GET_TYPE_PTR(hdr, sizeof(*hdr), struct rk_vdpu_h264d_hw_ctx);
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

