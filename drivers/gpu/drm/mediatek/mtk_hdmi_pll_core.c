/*
 * Copyright (c) 2014 MediaTek Inc.
 * Author: Jie Qiu <jie.qiu@mediatek.com>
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
#include <linux/delay.h>
#include <linux/io.h>
#include <linux/mfd/syscon.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/types.h>
#include <linux/list.h>
#include <linux/slab.h>
#include "mtk_hdmi_pll.h"

static LIST_HEAD(plls);

struct mtk_hdmi_pll * mtk_hdmi_pll_create(struct device *dev, struct mtk_hdmi_pll_ops *ops)
{
	struct mtk_hdmi_pll * pll;

	pll = devm_kzalloc(dev, sizeof(*pll), GFP_KERNEL);
	if(!pll)
		return ERR_PTR(-ENOMEM);

	pll->dev = dev;
	pll->ops = ops;
	pll->data = NULL;

	return pll;
}
int mtk_hdmi_pll_register(struct mtk_hdmi_pll *pll)
{
	if(!pll)
		return -EINVAL;

	list_add_tail(&pll->list, &plls);
	return 0;
}
int mtk_hdmi_pll_enable(struct mtk_hdmi_pll *pll)
{
	if(!pll && !pll->ops && !pll->ops->enable)
		return -EINVAL;

	return pll->ops->enable(pll);
}
int mtk_hdmi_pll_disable(struct mtk_hdmi_pll *pll)
{
	if(!pll && !pll->ops && !pll->ops->disable)
		return -EINVAL;

	return pll->ops->disable(pll);
}
int mtk_hdmi_pll_config(struct mtk_hdmi_pll *pll, u32 clock, enum hdmi_display_color_depth depth)
{
	if(!pll && !pll->ops && !pll->ops->config)
		return -EINVAL;

	return pll->ops->config(pll, clock, depth);
}
struct mtk_hdmi_pll * mtk_hdmi_pll_get(struct device_node *np)
{
	struct mtk_hdmi_pll *pll;
	list_for_each_entry(pll, &plls, list) {
		if (pll->dev->of_node== np) {
			return pll;
		}
	}
	return ERR_PTR(-ENODEV);
}
void mtk_hdmi_pll_destory(struct mtk_hdmi_pll * pll)
{
	kfree(pll);
}

