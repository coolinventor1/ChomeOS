#ifndef _RK_REG_GEN_WRAPPER_H_
#define _RK_REG_GEN_WRAPPER_H_

#include <linux/kernel.h>
#include "../v4l2_slice_interface.h"
#include "../vpu/common/vpu_global.h"

struct rk_v4l2_para_set {
	struct v4l2_h264_sps*			sps;
	struct v4l2_h264_pps*			pps;
	struct v4l2_h264_scaling_matrix*	scaling;
	struct v4l2_h264_weight_factors*	wpf;
	struct v4l2_h264_pred_weight_table*	wpt;
	struct v4l2_h264_slice_param*		slice;
	struct v4l2_h264_decode_param*		dpb;
	struct rk_vdpu_regs*			regs;

	// TODO:  stream buffer info and picture queue info
	struct rk_vpu_addr_pair *pic_queue;
	struct rk_vpu_addr_pair strm;
};

int32_t rk_v4l2_info_proc_wrapper(struct rk_v4l2_para_set* v4l2);


#endif /* _RK_REG_GEN_WRAPPER_H_ */

