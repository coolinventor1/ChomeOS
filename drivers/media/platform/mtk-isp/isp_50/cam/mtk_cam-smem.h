/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2018 MediaTek Inc.
 * Author: Frederic Chen <frederic.chen@mediatek.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */

#ifndef __MTK_CAM_ISP_SMEM_H
#define __MTK_CAM_ISP_SMEM_H

#include <linux/dma-mapping.h>

#include "mtk_cam.h"

int mtk_cam_reserved_memory_init(struct isp_p1_device *p1_dev);
dma_addr_t mtk_cam_smem_iova_to_scp_addr(struct device *smem_dev,
					 dma_addr_t iova);

#endif

