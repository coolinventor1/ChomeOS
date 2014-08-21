/*
 * Clkout driver for Rockchip RK808
 *
 * Copyright (c) 2014, Fuzhou Rockchip Electronics Co., Ltd
 *
 * Author: Chris Zhong <zyw@rock-chips.com>
 * Author: Zhang Qing <zhangqing@rock-chips.com>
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
 */

#include <linux/clk.h>
#include <linux/clk-provider.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/platform_device.h>
#include <linux/mfd/rk808.h>
#include <linux/i2c.h>

struct rk808_clk {
	struct rk808 *rk808;
	struct clk_onecell_data clk_data;
	struct clk_hw		clkout1_hw;
	struct clk_hw		clkout2_hw;
};

static unsigned long rk808_clkout_recalc_rate(struct clk_hw *hw,
					      unsigned long parent_rate)
{
	return 32768;
}

static int rk808_clkout1_is_prepared(struct clk_hw *hw)
{
	return 1;
}

static int rk808_clkout2_control(struct clk_hw *hw, bool enable)
{
	struct rk808_clk *rk808_clk = container_of(hw, struct rk808_clk,
						   clkout2_hw);
	struct rk808 *rk808 = rk808_clk->rk808;

	return regmap_update_bits(rk808->regmap, RK808_CLK32OUT_REG,
				  CLK32KOUT2_EN, enable ? CLK32KOUT2_EN : 0);
}

static int rk808_clkout2_prepare(struct clk_hw *hw)
{
	return rk808_clkout2_control(hw, 1);
}

static void rk808_clkout2_unprepare(struct clk_hw *hw)
{
	rk808_clkout2_control(hw, 0);
}

static int rk808_clkout2_is_prepared(struct clk_hw *hw)
{
	struct rk808_clk *rk808_clk = container_of(hw, struct rk808_clk,
						   clkout2_hw);
	struct rk808 *rk808 = rk808_clk->rk808;
	uint32_t val;

	int ret = regmap_read(rk808->regmap, RK808_CLK32OUT_REG, &val);

	if (ret < 0)
		return ret;

	return (val & CLK32KOUT2_EN) ? 1 : 0;
}

static const struct clk_ops rk808_clkout1_ops = {
	.is_prepared = rk808_clkout1_is_prepared,
	.recalc_rate = rk808_clkout_recalc_rate,
};

static const struct clk_ops rk808_clkout2_ops = {
	.prepare = rk808_clkout2_prepare,
	.unprepare = rk808_clkout2_unprepare,
	.is_prepared = rk808_clkout2_is_prepared,
	.recalc_rate = rk808_clkout_recalc_rate,
};

static int rk808_clk_probe(struct platform_device *pdev)
{
	struct rk808 *rk808 = dev_get_drvdata(pdev->dev.parent);
	struct i2c_client *client = rk808->i2c;
	struct device_node *node = client->dev.of_node;
	struct clk_init_data init;
	struct clk **clk_table;
	struct rk808_clk *rk808_clk;

	rk808_clk = devm_kzalloc(&pdev->dev, sizeof(*rk808_clk), GFP_KERNEL);
	if (!rk808_clk)
		return -ENOMEM;

	rk808_clk->rk808 = rk808;

	clk_table = devm_kzalloc(&client->dev,
				 2*sizeof(struct clk *), GFP_KERNEL);
	if (!clk_table)
		return -ENOMEM;

	init.flags = CLK_IS_ROOT;
	init.parent_names = NULL;
	init.num_parents = 0;
	init.name = "rk808-clkout1";
	init.ops = &rk808_clkout1_ops;
	rk808_clk->clkout1_hw.init = &init;
	clk_table[0] = devm_clk_register(&pdev->dev, &rk808_clk->clkout1_hw);

	init.name = "rk808-clkout2";
	init.ops = &rk808_clkout2_ops;
	rk808_clk->clkout2_hw.init = &init;
	clk_table[1] = devm_clk_register(&pdev->dev, &rk808_clk->clkout2_hw);

	rk808_clk->clk_data.clks = clk_table;
	rk808_clk->clk_data.clk_num = 2;
	of_clk_add_provider(node, of_clk_src_onecell_get, clk_table);

	return 0;
}

static struct platform_driver rk808_clk_driver = {
	.probe = rk808_clk_probe,
	.driver		= {
		.name	= "rk808-clkout",
		.owner	= THIS_MODULE,
	},
};

module_platform_driver(rk808_clk_driver);

MODULE_DESCRIPTION("Clkout driver for the rk808 series PMICs");
MODULE_AUTHOR("Chris Zhong <zyw@rock-chips.com>");
MODULE_AUTHOR("Zhang Qing <zhanqging@rock-chips.com>");
MODULE_LICENSE("GPL");
MODULE_ALIAS("platform:rk808-clk");
