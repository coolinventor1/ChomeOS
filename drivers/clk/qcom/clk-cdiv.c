/*
 * Copyright (c) 2014, The Linux Foundation. All rights reserved.
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include <linux/kernel.h>
#include <linux/bitops.h>
#include <linux/err.h>
#include <linux/regmap.h>

#include "clk-cdiv.h"


static inline struct clk_regmap_div *to_clk_regmap_div(struct clk_hw *hw)
{
	return container_of(to_clk_regmap(hw), struct clk_regmap_div, clkr);
}

static long div_round_rate(struct clk_hw *hw, unsigned long rate,
			   unsigned long *prate)
{
	struct clk_regmap_div *clkd = to_clk_regmap_div(hw);
	unsigned long div;

	div = DIV_ROUND_UP(*prate, rate);

	if (div > BIT(clkd->width))
		div = BIT(clkd->width);

	if (div == 0)
		div = 1;

	return *prate / div;
}

static int div_set_rate(struct clk_hw *hw, unsigned long rate,
			unsigned long parent_rate)
{
	struct clk_regmap_div *clkd = to_clk_regmap_div(hw);
	struct clk_regmap *clkr = to_clk_regmap(hw);
	unsigned long div;

	div = parent_rate / rate;

	if (div > BIT(clkd->width))
		div = BIT(clkd->width);

	div -= 1;
	div <<= clkd->shift;

	regmap_update_bits(clkr->regmap, clkd->reg,
			   (BIT(clkd->width) - 1) << clkd->shift,
			   div);

	return 0;
}

static unsigned long div_recalc_rate(struct clk_hw *hw,
				     unsigned long parent_rate)
{
	struct clk_regmap_div *clkd = to_clk_regmap_div(hw);
	struct clk_regmap *clkr = to_clk_regmap(hw);
	unsigned int div;

	regmap_read(clkr->regmap, clkd->reg, &div);

	div >>= clkd->shift;
	div &= BIT(clkd->width) - 1;
	div += 1;

	return parent_rate / div;
}

const struct clk_ops clk_regmap_div_ops = {
	.enable = clk_enable_regmap,
	.disable = clk_disable_regmap,
	.round_rate = div_round_rate,
	.set_rate = div_set_rate,
	.recalc_rate = div_recalc_rate,
};
EXPORT_SYMBOL_GPL(clk_regmap_div_ops);
