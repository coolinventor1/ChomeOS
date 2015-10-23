/*
 * Copyright (c) 2015, NVIDIA Corporation.  All rights reserved.
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 *
 * This program is distributed in the hope it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef _VI_H_
#define _VI_H_

#include "drm.h"

#define T12_VI_CFG_CG_CTRL				0xb8
#define T12_CG_2ND_LEVEL_EN				(1 << 0)

#define T12_VI_CSI_0_SW_RESET				0x100
#define T12_VI_CSI_0_SW_RESET_SHADOW_RESET		(1 << 0)
#define T12_VI_CSI_0_SW_RESET_SENSORCTL_RESET		(1 << 1)
#define T12_VI_CSI_0_SW_RESET_PF_RESET			(1 << 2)
#define T12_VI_CSI_0_SW_RESET_MCINTF_RESET		(1 << 3)
#define T12_VI_CSI_0_SW_RESET_ISPINTF_RESET		(1 << 4)

#define T12_VI_CSI_0_CSI_IMAGE_DT			0x120

#define T12_VI_CSI_1_SW_RESET				0x200
#define T12_VI_CSI_1_SW_RESET_SHADOW_RESET		(1 << 0)
#define T12_VI_CSI_1_SW_RESET_SENSORCTL_RESET		(1 << 1)
#define T12_VI_CSI_1_SW_RESET_PF_RESET			(1 << 2)
#define T12_VI_CSI_1_SW_RESET_MCINTF_RESET		(1 << 3)
#define T12_VI_CSI_1_SW_RESET_ISPINTF_RESET		(1 << 4)

#define T12_VI_CSI_1_CSI_IMAGE_DT			0x220

#define T12_CSI_CSI_SW_SENSOR_A_RESET			0x858
#define T12_CSI_CSI_SW_SENSOR_A_RESET_SENSOR_A_RESET	(1 << 0)

#define T12_CSI_CSI_SW_SENSOR_B_RESET			0x88c
#define T12_CSI_CSI_SW_SENSOR_B_RESET_SENSOR_B_RESET	(1 << 0)

#define T12_CSI_CSICIL_SW_SENSOR_A_RESET		0x94c
#define T12_CSI_CSICIL_SW_SENSOR_A_RESET_SENSOR_A_RESET	(1 << 0)

#define T12_CSI_CSICIL_SW_SENSOR_B_RESET		0x980
#define T12_CSI_CSICIL_SW_SENSOR_B_RESET_SENSOR_B_RESET	(1 << 0)

/* VI IRQ registers */
#define VI_CFG_INTERRUPT_MASK_0				0x8c
#define VI_CFG_INTERRUPT_STATUS_0			0x98

#define CSI_CSI_PIXEL_PARSER_A_INTERRUPT_MASK_0		0x850
#define CSI_CSI_PIXEL_PARSER_A_STATUS_0			0x854
#define PPA_FIFO_OVRF					(1 << 5)

#define CSI_CSI_PIXEL_PARSER_B_INTERRUPT_MASK_0		0x884
#define CSI_CSI_PIXEL_PARSER_B_STATUS_0			0x888
#define PPB_FIFO_OVRF					(1 << 5)

#define VI_CSI_0_ERROR_STATUS				0x184
#define VI_CSI_1_ERROR_STATUS				0x284
#define VI_CSI_0_WD_CTRL				0x18c
#define VI_CSI_1_WD_CTRL				0x28c
#define VI_CSI_0_ERROR_INT_MASK_0			0x188
#define VI_CSI_1_ERROR_INT_MASK_0			0x288

#define VI_CSI_2_ERROR_STATUS				0x384
#define VI_CSI_3_ERROR_STATUS				0x484
#define VI_CSI_2_WD_CTRL				0x38c
#define VI_CSI_3_WD_CTRL				0x48c
#define VI_CSI_2_ERROR_INT_MASK_0			0x388
#define VI_CSI_3_ERROR_INT_MASK_0			0x488

#define CSI1_CSI_PIXEL_PARSER_A_INTERRUPT_MASK_0	0x1050
#define CSI1_CSI_PIXEL_PARSER_A_STATUS_0		0x1054
#define CSI1_CSI_PIXEL_PARSER_B_INTERRUPT_MASK_0	0x1084
#define CSI1_CSI_PIXEL_PARSER_B_STATUS_0		0x1088
#define CSI2_CSI_PIXEL_PARSER_A_INTERRUPT_MASK_0	0x1850
#define CSI2_CSI_PIXEL_PARSER_A_STATUS_0		0x1854
#define CSI2_CSI_PIXEL_PARSER_B_INTERRUPT_MASK_0	0x1884
#define CSI2_CSI_PIXEL_PARSER_B_STATUS_0		0x1888

#define NUM_VI_WATCHDOG					4

typedef void (*callback)(void *);

struct tegra_vi_stats {
	atomic_t overflow;
};

struct vi_config {
	u32 class_id;
	int powergate_id;
};

struct vi {
	struct tegra_drm_client client;

	void __iomem *regs;

	struct host1x_channel *channel;
	struct device *dev;
	struct platform_device *ndev;
	struct clk *clk;
	struct clk *plld_clk;
	struct reset_control *rst;
	struct regulator *reg;

	struct notifier_block slcg_notifier;

	struct iommu_domain *domain;

	int vi_irq;
	struct dentry *debugdir;
	struct tegra_vi_stats vi_out;
	struct workqueue_struct *vi_workqueue;
	struct work_struct stats_work;
	struct work_struct mfi_cb_work;

	/* Platform configuration */
	struct vi_config *config;
};

int tegra_vi_register_mfi_cb(callback cb, void *cb_arg);
int tegra_vi_unregister_mfi_cb(void);

struct vi *to_vi(struct tegra_drm_client *client);
u32 vi_readl(struct vi *vi, u32 r);
void vi_writel(struct vi *vi, u32 v, u32 r);

#endif /* _VI_H_ */
