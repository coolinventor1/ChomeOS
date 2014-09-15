#ifndef __VPU_H__
#define __VPU_H__

#include <linux/workqueue.h>
#include <linux/mm.h>

#include "vpu_type.h"
#include "../vpu_global.h"

struct rk_video_work {
	struct work_struct my_work;

	struct rk_vcodec_ctx *ictx;
	void *priv;
	void *param; /* @param prototype according to VPU_WORK_TYPE */
};

int32_t vpu_client_init(enum VPU_CLIENT_TYPE type);
int32_t vpu_client_release(int socket);
int32_t vpu_client_send_reg(int socket, uint32_t *regs, uint32_t nregs);
int32_t vpu_client_wait_result(int socket, uint32_t *regs, uint32_t nregs,
			      enum VPU_CMD_TYPE *cmd, int32_t *len);
int32_t vpu_client_get_hw_cfg(int socket, uint32_t *cfg, uint32_t cfg_size);
int32_t vpu_client_get_iommu_status(void);

struct vpu_component_ops {
	struct rk_vcodec_ctx *(*alloc_ctx) (void);
	void (*free_ctx) (struct rk_vcodec_ctx *ctx);
};

struct vpu_component {
	enum VPU_WORK_TYPE type;
	struct vpu_component_ops *ops;
	struct list_head vpu_lnk;
};

int32_t vpu_component_register(struct vpu_component *comp);
void vpu_component_unregister(struct vpu_component *comp);

#define ctx_to_codec(ctx, type) container_of(ctx, type, ctx)

#endif				/* __VPU_H__ */
