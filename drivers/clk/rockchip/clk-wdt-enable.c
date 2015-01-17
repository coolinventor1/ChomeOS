/*
 * Copyright (c) 2014, Fuzhou Rockchip Electronics Co., Ltd
 *
 * Author:lunxue dai <dlx@rock-chips.com>
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 *
 * This program is distributed in the hope it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 */

#include <linux/slab.h>
#include <linux/clk-provider.h>
#include <linux/mfd/syscon.h>
#include <linux/regmap.h>
#include "clk.h"

struct rockchip_wdt_clock {
	struct clk_hw	hw;
	struct regmap *sgrf_regmap;
};

#define to_wdt_clock(_hw) container_of(_hw, struct rockchip_wdt_clock, hw)
#define RK3288_SGRF_SOC_CON0    (0x0000)
#define PCLK_WDT_EN_MASK           BIT(6)
#define PCLK_WDT_ENABLE              (1)
#define PCLK_WDT_DISABLE            (0)

static int rockchip_wdt_clk_enable(struct clk_hw *hw)
{
	struct rockchip_wdt_clock *wdt_clock = to_wdt_clock(hw);

	/* Set watch Dog software clock gating valid.*/
	return regmap_update_bits(wdt_clock->sgrf_regmap, RK3288_SGRF_SOC_CON0, PCLK_WDT_EN_MASK, PCLK_WDT_ENABLE);
}

static void rockchip_wdt_clk_disable(struct clk_hw *hw)
{
	struct rockchip_wdt_clock *wdt_clock = to_wdt_clock(hw);

	/* Set watch Dog software clock gating invalid.*/
	regmap_update_bits(wdt_clock->sgrf_regmap, RK3288_SGRF_SOC_CON0, PCLK_WDT_EN_MASK, PCLK_WDT_DISABLE);

	return ;
}

static const struct clk_ops rockchip_wdt_clk_ops = {
	.enable          = rockchip_wdt_clk_enable,
	.disable         = rockchip_wdt_clk_disable,
};

struct clk *rockchip_clk_register_wdt(const char *name,
				const char **parent_names, u8 num_parents)
{
	struct clk_init_data init;
	struct rockchip_wdt_clock *wdt_clock;
	struct clk *clk;
		
	wdt_clock = kmalloc(sizeof(*wdt_clock), GFP_KERNEL);
	if (!wdt_clock)
		return NULL;

	wdt_clock->sgrf_regmap = syscon_regmap_lookup_by_compatible("rockchip,rk3288-sgrf");
        if (IS_ERR(wdt_clock->sgrf_regmap)) {
		goto err_free;
        }

	init.num_parents = num_parents;
	init.parent_names = parent_names;
	init.ops = &rockchip_wdt_clk_ops;

	wdt_clock->hw.init = &init;
	if (name)
		init.name = name;

	clk = clk_register(NULL, &wdt_clock->hw);
	if (IS_ERR(clk))
		goto err_free;

	return clk;

err_free:
	kfree(wdt_clock);
	return NULL;
}
