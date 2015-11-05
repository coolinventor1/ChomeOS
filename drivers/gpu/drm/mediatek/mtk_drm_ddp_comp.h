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

#ifndef MTK_DRM_DDP_COMP_H
#define MTK_DRM_DDP_COMP_H

#include <linux/io.h>

struct device_node;

enum mtk_ddp_comp_type {
	MTK_DISP_OVL,
	MTK_DISP_RDMA,
	MTK_DISP_WDMA,
	MTK_DISP_COLOR,
	MTK_DISP_AAL,
	MTK_DISP_GAMMA,
	MTK_DISP_UFOE,
	MTK_DSI,
	MTK_DPI,
	MTK_DISP_PWM,
	MTK_DISP_MUTEX,
	MTK_DISP_OD,
	MTK_DDP_COMP_TYPE_MAX,
};

enum mtk_ddp_comp_id {
	DDP_COMPONENT_AAL,
	DDP_COMPONENT_COLOR0,
	DDP_COMPONENT_COLOR1,
	DDP_COMPONENT_DPI0,
	DDP_COMPONENT_DSI0,
	DDP_COMPONENT_DSI1,
	DDP_COMPONENT_GAMMA,
	DDP_COMPONENT_OD,
	DDP_COMPONENT_OVL0,
	DDP_COMPONENT_OVL1,
	DDP_COMPONENT_PWM0,
	DDP_COMPONENT_RDMA0,
	DDP_COMPONENT_RDMA1,
	DDP_COMPONENT_RDMA2,
	DDP_COMPONENT_UFOE,
	DDP_COMPONENT_WDMA0,
	DDP_COMPONENT_WDMA1,
	DDP_COMPONENT_ID_MAX,
};

struct cmdq_rec;
struct mtk_ddp_comp_funcs {
	enum mtk_ddp_comp_id comp_id;
	void (*comp_config)(void __iomem *ovl_base,
			unsigned int w, unsigned int h, unsigned int vrefresh,
			struct cmdq_rec *handle);
	void (*comp_power_on)(void __iomem *ovl_base, struct cmdq_rec *handle);
	void (*comp_power_off)(void __iomem *ovl_base, struct cmdq_rec *handle);
	void (*comp_enable_vblank)(void __iomem *ovl_base,
			struct cmdq_rec *handle);
	void (*comp_disable_vblank)(void __iomem *ovl_base,
			struct cmdq_rec *handle);
	void (*comp_clear_vblank)(void __iomem *ovl_base,
			struct cmdq_rec *handle);
	void (*comp_layer_on)(void __iomem *ovl_base, unsigned int idx,
			struct cmdq_rec *handle);
	void (*comp_layer_off)(void __iomem *ovl_base, unsigned int idx,
			struct cmdq_rec *handle);
	void (*comp_layer_config)(void __iomem *ovl_base, unsigned int idx,
			unsigned int addr, unsigned int pitch, unsigned int fmt,
			int x, int y, unsigned int size,
			struct cmdq_rec *handle);
};

struct mtk_ddp_comp {
	struct clk *clk;
	void __iomem *regs;
	int irq;
	const struct mtk_ddp_comp_funcs *funcs;
};

int mtk_ddp_comp_get_id(struct device_node *node,
			enum mtk_ddp_comp_type comp_type);
int mtk_ddp_comp_init(struct device_node *node, struct mtk_ddp_comp *comp,
		      enum mtk_ddp_comp_id comp_id);

#endif /* MTK_DRM_DDP_COMP_H */
