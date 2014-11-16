#include "rk_reg_gen_wrapper.h"
#include "rk_vdpu_regs.h"
#include "rk_vdpu_reg_gen.h"

struct rk_vpu_para_set {
	struct rk_vpu_info_sps*			sps;
	struct rk_vpu_info_pps*			pps;
	struct rk_vpu_info_scaling*		scaling;
	struct rk_vpu_info_slice*		slice;
	struct rk_vpu_info_dpb*			dpb;
	struct rk_vpu_info_mem*			mem;
};

static int32_t convert_v4l2_to_vpu(struct rk_v4l2_para_set* v4l2, struct rk_vpu_para_set *vpu)
{
	return 0;
}

int32_t rk_v4l2_info_proc_wrapper(struct rk_v4l2_para_set* v4l2)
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

	rk_vpu_send_info(vpu_set.sps, vpu_set.pps, vpu_set.dpb, vpu_set.mem,
			 vpu_set.slice, vpu_set.scaling, v4l2->regs);

	return 0;
}

