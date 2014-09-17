#include <linux/slab.h>
#include <linux/vmalloc.h>
#include <linux/delay.h>
#include <linux/sched.h>
#include <linux/stddef.h>

#include "vpu_global.h"
#include "include/vpu_type.h"
#include "vcodec_service.h"
//#include "include/vpu.h"
#include "../../reg_gen/rk_vdpu_regs.h"
#include "../../reg_gen/rk_reg_gen_wrapper.h"

struct rk_video_work {
	struct work_struct my_work;

	struct rk_vcodec_ctx *ictx;
	void *priv;
	void *param; /* @param prototype according to VPU_WORK_TYPE */
};

/** vpu registers api */
static int vpu_client_init(enum VPU_CLIENT_TYPE type)
{
	int session = vcodec_create_session();

	if (session != 0)
		vcodec_set_client_type(type, session);

	return session;
}

static int vpu_client_release(int socket)
{
	return vcodec_reclaim_session(socket);
}

static int vpu_client_send_reg(int socket, uint32_t *regs, uint32_t nregs)
{
	struct vpu_req req;

	/*nregs *= sizeof(RK_U32);*/
	req.req = regs;
	req.size = nregs;

	return vcodec_set_reg(&req, socket);
}

static int vpu_client_wait_result(int socket, uint32_t *regs, uint32_t nregs,
			      enum VPU_CMD_TYPE *cmd, int32_t *len)
{
	struct vpu_req req;
	int ret;

	nregs *= sizeof(uint32_t);
	req.req = regs;
	req.size = nregs;

	ret = vcodec_get_reg(&req, socket);
	if (ret) {
		vpu_err("VPUClient: ioctl VPU_IOC_GET_REG failed ret %d\n",
			ret);
		*cmd = VPU_SEND_CONFIG_ACK_FAIL;
	} else {
		*cmd = VPU_SEND_CONFIG_ACK_OK;
	}
	return ret;
}

int vpu_client_get_hw_cfg(int socket, uint32_t *cfg, uint32_t cfg_size)
{
	struct vpu_req req;

	req.req = cfg;
	req.size = cfg_size;

	return vcodec_get_hwcfg(&req, socket);
}

static int vpu_client_get_iommu_status(void)
{
	return 0;
}

/** vpu work api */
static void rockchip_vpu_task_func(struct work_struct *work)
{
	struct rk_video_work *my_work = container_of(work,
						     struct rk_video_work,
						     my_work);
	switch (my_work->ictx->type) {
	case RK_VPU_CODEC_H264D:
	case RK_VPU_CODEC_VP8D:
		{
			struct vpu_work_decode *dec_in
			    = (struct vpu_work_decode *)my_work->param;
			struct rk_vcodec_ctx *vpu_ctx
			    = (struct rk_vcodec_ctx *)my_work->ictx;

			enum VPU_CMD_TYPE cmd_type;
			int len;
			int32_t ret;

			struct rk_vdpu_regs *regs = rk_vpu_hnd_get_regs(dec_in->hnd);

			vpu_client_send_reg(vpu_ctx->session_id, regs->regs_base, regs->regs_size);
			ret = vpu_client_wait_result(vpu_ctx->session_id,
						     regs->regs_base, regs->regs_size,
						     &cmd_type, &len);

			dec_in->extra_info.priv = vpu_ctx;

			vpu_ctx->work_done(VPU_WORK_DONE_TYPE_REGS, &dec_in->extra_info);

			kfree(dec_in);
		}
		break;
	case RK_VPU_CODEC_H264E:
	case RK_VPU_CODEC_VP8E:
		{

		}
		break;
	default:
		vpu_err("unknown vpu work type %d\n", my_work->ictx->type);
		break;
	}

	kfree(my_work->param);
	kfree(my_work);
}

static int vdpu_h264d_para_offset_tbl[16] = {
	offsetof(struct rk_v4l2_h264d_para, sps),
	offsetof(struct rk_v4l2_h264d_para, pps),
	offsetof(struct rk_v4l2_h264d_para, scaling),
	offsetof(struct rk_v4l2_h264d_para, wpf),
	offsetof(struct rk_v4l2_h264d_para, wpt),
	offsetof(struct rk_v4l2_h264d_para, slice),
	offsetof(struct rk_v4l2_h264d_para, dpb),
	offsetof(struct rk_v4l2_h264d_para, refers),
	offsetof(struct rk_v4l2_h264d_para, strm),
	offsetof(struct rk_v4l2_h264d_para, strm_len),
	offsetof(struct rk_v4l2_h264d_para, recon_idx),
	sizeof(struct rk_v4l2_h264d_para)
};

static RK_S32 vpu_init_work(enum vpu_codec_mode mode,
	struct rk_vcodec_ctx *vpu_ctx, void *param)
{
	enum VPU_CLIENT_TYPE client_type;

	switch (mode) {
	case RK_VPU_CODEC_H264E:
	case RK_VPU_CODEC_VP8E:
		client_type = VPU_ENC;
		break;
	case RK_VPU_CODEC_H264D:
	case RK_VPU_CODEC_VP8D:
		client_type = VPU_DEC;
		break;
	default:
		client_type = VPU_TYPE_BUTT;
	}

	switch (mode) {
	case RK_VPU_CODEC_H264D:
		{
			struct rk_v4l2_h264d_para *para =
				kzalloc(sizeof(struct rk_v4l2_h264d_para),
					GFP_KERNEL);
			if (para)
				vpu_ctx->codec_priv = para;
			else
				goto fail;
		}
		break;
	default:
		;
	}

	vpu_ctx->type = mode;
	vpu_ctx->init = true;
	vpu_ctx->session_id = vpu_client_init(client_type);
	vpu_ctx->vpu_wq = create_singlethread_workqueue("vpu work queue");
	if (vpu_ctx->vpu_wq == NULL) {
		vpu_err("create vpu work queue failed\n");
		return -EINVAL;
	}

	return 0;
fail:
	return -ENOMEM;
}

#define ELEM_LEN(idx, tbl)		(tbl[idx + 1] - tbl[idx])

static void vpu_store_codec_param(struct rk_vcodec_ctx *ctx, struct vpu_api_store_param *param)
{
	int *offset_tbl;
	int elem_idx = param->data_type;

	switch (param->mode) {
	case RK_VPU_CODEC_H264D:
		offset_tbl = vdpu_h264d_para_offset_tbl;
		break;
	default:
		;
	}

	memcpy(ctx->codec_priv + offset_tbl[elem_idx], param->param,
	       ELEM_LEN(elem_idx, offset_tbl));
}

static int32_t vpu_send_cmd(struct rk_vcodec_ctx *ctx, enum VPU_API_CMD cmd,
			   void *param_in, void *param_out)
{
	int ret = 0;

	switch ((int)ctx->type) {
	case VPU_API_STORE_CODEC_PARAM:
		vpu_store_codec_param(ctx, param_in);
		break;
	case VPU_API_GEN_REGS:
		{
			struct vpu_api_gen_regs *gen_regs =
				(struct vpu_api_gen_regs *)param_in;
			ret = rk_vpu_create_hw_ctx_hnd(*gen_regs->hnd, gen_regs->hdr,
						       ctx->codec_priv);
		}
		break;
	case VPU_API_GET_REGS_LEN:
		{
			struct vpu_dec_conf dec_conf;
			ret = vpu_client_get_hw_cfg(ctx->session_id, (uint32_t *)&dec_conf, sizeof(struct vpu_dec_conf));
			*(int*)param_out = dec_conf.regs_len;
		}
		break;
	default:
		;
	}

	return ret;
}

static int32_t vpu_send_work(struct rk_vcodec_ctx *vpu_ctx, void *param)
{
	int ret = 0;
	struct rk_video_work *work = NULL;

	work = kzalloc(sizeof(struct rk_video_work), GFP_KERNEL);
	if (work == NULL) {
		vpu_err("allocate failed\n");
		return -ENOMEM;
	}

	INIT_WORK(&work->my_work, rockchip_vpu_task_func);
	work->ictx = vpu_ctx;

	switch (vpu_ctx->type) {
	case RK_VPU_CODEC_H264D:
	case RK_VPU_CODEC_VP8D:
		{
			struct vpu_work_decode *input
			    = kzalloc(sizeof(struct vpu_work_decode),
				      GFP_KERNEL);

			if (input)
				memcpy(input, param,
				       sizeof(struct vpu_work_decode));
			work->param = input;
		}
		break;
	case RK_VPU_CODEC_H264E:
	case RK_VPU_CODEC_VP8E:
		{

		}
		break;
	default:
		vpu_err("unknown vpu work type %d\n", vpu_ctx->type);
		kfree(work);
		return -1;
	}

	ret = queue_work(vpu_ctx->vpu_wq, &work->my_work);
	if (ret < 0) {
		vpu_err("queue work failed\n");
		kfree(work);
	}

	return 0;
}

static int32_t vpu_finish_work(struct rk_vcodec_ctx *ctx)
{
	return 0;
}

static int32_t vpu_deinit_work(struct rk_vcodec_ctx *ctx)
{
	if (ctx == NULL) {
		vpu_err("_invalidate input parameter\n");
		return -EINVAL;
	}

	kfree(ctx->codec_priv);
	destroy_workqueue(ctx->vpu_wq);
	vpu_client_release(ctx->session_id);
	return 0;
}

struct vpu_ops vpu_ops_impl = {
	.init = vpu_init_work,
	.send_cmd = vpu_send_cmd,
	.send_work = vpu_send_work,
	.finish_work = vpu_finish_work,
	.deinit = vpu_deinit_work,
};

struct vpu_ops *rk_vpu_get_ops()
{
	return &vpu_ops_impl;
}
