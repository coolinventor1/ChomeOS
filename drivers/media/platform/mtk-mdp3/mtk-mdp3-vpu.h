/*
 * Copyright (c) 2018 MediaTek Inc.
 * Author: Ping-Hsun Wu <ping-hsun.wu@mediatek.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#ifndef __MTK_MDP3_VPU_H__
#define __MTK_MDP3_VPU_H__

#include <linux/platform_device.h>
#include "mtk-img-ipi.h"

enum mdp_ipi_result {
	MDP_IPI_SUCCESS	= 0,
	MDP_IPI_ENOMEM	= 12,
	MDP_IPI_EBUSY	= 16,
	MDP_IPI_EINVAL	= 22,
	MDP_IPI_EMINST	= 24,
	MDP_IPI_ERANGE	= 34,
	MDP_IPI_NR_ERRNO,

	MDP_IPI_EOTHER	= MDP_IPI_NR_ERRNO,
	MDP_IPI_PATH_CANT_MERGE,
	MDP_IPI_OP_FAIL,
};

struct mdp_ipi_init_msg {
	uint32_t	status;
	uint64_t	drv_data;
	uint32_t	inst_addr;	/* [out] VPU instance address */
} __attribute__ ((__packed__));

struct mdp_ipi_deinit_msg {
	uint32_t	status;
	uint64_t	drv_data;
	uint64_t	ap_inst_addr;
	uint32_t	inst_addr;
} __attribute__ ((__packed__));

struct mdp_vpu {
	struct mutex		*lock;
	struct platform_device	*pdev;
	struct img_config	*config;
	uint32_t		inst_addr;
	int32_t			failure;
};

int mdp_vpu_register(struct platform_device *pdev);
void mdp_vpu_unregister(struct platform_device *pdev);
int mdp_vpu_init(struct mdp_vpu *vpu, struct platform_device *pdev,
	struct mutex *lock);
int mdp_vpu_deinit(struct mdp_vpu *vpu);
int mdp_vpu_process(struct mdp_vpu *vpu, struct img_ipi_frameparam *param);

#endif  /* __MTK_MDP3_VPU_H__ */

