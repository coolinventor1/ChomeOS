#ifndef _RK_REG_GEN_WRAPPER_H_
#define _RK_REG_GEN_WRAPPER_H_

#include <linux/kernel.h>
#include <linux/videodev2.h>
#include "rk_vdpu_regs.h"

struct rk_vdpu_hw_ctx_hdr {
	uint32_t		magic;
	enum vpu_codec_mode	type;
	uint16_t		len;
};

#define vpu_ctx_hnd					void*

struct rk_v4l2_h264d_para {
	// codec information
	struct v4l2_ctrl_h264_sps			sps;
	struct v4l2_ctrl_h264_pps			pps;
	struct v4l2_ctrl_h264_scaling_matrix		scaling;
	struct v4l2_h264_weight_factors			wpf;
	struct v4l2_h264_pred_weight_table		wpt;
	struct v4l2_ctrl_h264_slice_param		slice;
	struct v4l2_ctrl_h264_decode_param		dpb;

	// resource information
	struct rk_vpu_addr_pair*			refers;
	struct rk_vpu_addr_pair				strm;
	int32_t						strm_len;
	int32_t						recon_idx;
};

struct rk_v4l2_h264e_para {
};

struct rk_v4l2_vp8d_para {
};

struct rk_v4l2_vp8e_para {
};

union rk_v4l2_para_set {
	struct rk_v4l2_h264d_para			h264d;
	struct rk_v4l2_h264e_para			h264e;
	struct rk_v4l2_vp8d_para			vp8d;
	struct rk_v4l2_vp8e_para			vp8e;
};

/*
 * get hardware context buffer length and hardware type
 */
int32_t rk_vpu_get_hw_ctx_hdr(struct rk_vdpu_hw_ctx_hdr *hdr, enum vpu_codec_mode type, int32_t reg_len);

/*
 * create contex handle by initial parameter set and header information
 */
int32_t rk_vpu_create_hw_ctx_hnd(vpu_ctx_hnd hnd, struct rk_vdpu_hw_ctx_hdr *hdr, union rk_v4l2_para_set* para);

/*
 * get register file base from handle
 */
struct rk_vdpu_regs* rk_vpu_hnd_get_regs(vpu_ctx_hnd hnd);

/*
 * usage sample:
 *
 * vpu_ctx_hnd *hnd = NULL;
 * struct rk_vdpu_hw_ctx_hdr hdr;
 * rk_vpu_get_hw_ctx_hdr(&hdr, RK_VPU_CODEC_H264_DEC);
 * hnd = malloc(hdr->len);
 * rk_vpu_create_hw_ctx_hnd(hnd, &hdr, ...);
 *
 */

#endif /* _RK_REG_GEN_WRAPPER_H_ */

