/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright (c) 2016 MediaTek Inc.
 * Author: Ming Hsiu Tsai <minghsiu.tsai@mediatek.com>
 */

#ifndef __MTK_MDP_COMP_H__
#define __MTK_MDP_COMP_H__

/**
 * struct mtk_mdp_comp - the MDP's function component data
 * @node:	list node to track sibing MDP components
 * @clk:	clocks required for component
<<<<<<< HEAD
 * @regs:	Mapped address of component registers.
 * @larb_dev:	SMI device required for component
 * @type:	component type
=======
>>>>>>> 52c00af8e294 (BACKPORT: FROMLIST: mtk-mdp: add driver to probe mdp components)
 */
struct mtk_mdp_comp {
	struct list_head	node;
	struct clk		*clk[2];
	void __iomem		*regs;
	struct device		*larb_dev;
};

int mtk_mdp_comp_init(struct mtk_mdp_comp *comp, struct device *dev);

void mtk_mdp_comp_clock_on(struct device *dev, struct mtk_mdp_comp *comp);
void mtk_mdp_comp_clock_off(struct device *dev, struct mtk_mdp_comp *comp);

extern struct platform_driver mtk_mdp_component_driver;

#endif /* __MTK_MDP_COMP_H__ */
