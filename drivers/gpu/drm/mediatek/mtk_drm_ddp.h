/*
 * Copyright (c) 2015 MediaTek Inc.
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

#ifndef MTK_DRM_DDP_H
#define MTK_DRM_DDP_H

#include "mtk_drm_ddp_comp.h"

struct regmap;
struct device;

struct mtk_ddp {
	struct device			*dev;
	struct drm_device		*drm_dev;

	struct clk			*mutex_disp_clk;
	void __iomem			*mutex_regs;
};
void mtk_ddp_update_comp_to_path(void __iomem *config_regs);
void mtk_ddp_add_comp_to_path(void __iomem *config_regs, unsigned int pipe,
			      enum mtk_ddp_comp_type cur,
			      enum mtk_ddp_comp_type next);
void mtk_ddp_add_comp_to_mutex(struct device *dev, unsigned int pipe,
			       enum mtk_ddp_comp_type cur,
			       enum mtk_ddp_comp_type next);
void mtk_ddp_clock_on(struct device *dev);
void mtk_ddp_clock_off(struct device *dev);

#endif /* MTK_DRM_DDP_H */
