// SPDX-License-Identifier: GPL-2.0

/*
 * Memory Mapped IO clock driver
 *
 * Copyright 2022 Google LLC.
 */

#include <linux/clk-provider.h>
#include <linux/io.h>
#include <linux/module.h>
#include <linux/of_address.h>
#include <linux/platform_device.h>

struct mmio_clk {
	struct clk_hw hw;
	void __iomem *base;
};

static inline struct mmio_clk *to_mmio_clk(struct clk_hw *hw)
{
	return container_of(hw, struct mmio_clk, hw);
}

static unsigned long mmio_clk_recalc_rate(struct clk_hw *hw,
					  unsigned long parent_rate)
{
	return readl(to_mmio_clk(hw)->base);
}

static long mmio_clk_round_rate(struct clk_hw *hw, unsigned long rate,
				unsigned long *parent_rate)
{
	return rate;
}

static int mmio_clk_set_rate(struct clk_hw *hw, unsigned long rate,
			     unsigned long parent_rate)
{
	writel(rate, to_mmio_clk(hw)->base);

	return 0;
}

static const struct clk_ops mmio_clk_ops = {
	.recalc_rate = mmio_clk_recalc_rate,
	.round_rate = mmio_clk_round_rate,
	.set_rate = mmio_clk_set_rate,
};

static void of_mmio_clk_hw_unregister(void *data)
{
	clk_hw_unregister(data);
}

static void of_mmio_clk_del_provider(void *data)
{
	of_clk_del_provider(data);
}

static int of_mmio_clk_probe(struct platform_device *pdev)
{
	struct mmio_clk *clk;
	struct clk_init_data init = {};
	struct device *dev = &pdev->dev;
	struct device_node *np = dev->of_node;
	int ret;

	clk = devm_kzalloc(dev, sizeof(*clk), GFP_KERNEL);
	if (!clk)
		return -ENOMEM;

	init.name = np->full_name;
	init.ops = &mmio_clk_ops;

	clk->hw.init = &init;
	clk->base = devm_of_iomap(dev, np, 0, NULL);
	if (!clk->base) {
		dev_err(dev, "Failed to map memory\n");
		return -EINVAL;
	}

	ret = of_clk_hw_register(np, &clk->hw);
	if (ret)
		return dev_err_probe(dev, ret, "Couldn't register clock\n");
	ret = devm_add_action_or_reset(dev, of_mmio_clk_hw_unregister, &clk->hw);
	if (ret)
		return ret;

	ret = of_clk_add_hw_provider(np, of_clk_hw_simple_get, &clk->hw);
	if (ret)
		return dev_err_probe(dev, ret, "Couldn't add HW provider\n");
	ret = devm_add_action_or_reset(dev, of_mmio_clk_del_provider, np);

	return ret;
}

static const struct of_device_id of_mmio_clk_ids[] = {
	{ .compatible = "mmio-clock" },
	{ }
};
MODULE_DEVICE_TABLE(of, of_mmio_clk_ids);

static struct platform_driver of_mmio_clk_driver = {
	.driver = {
		.name = "of_mmio_clk",
		.of_match_table = of_mmio_clk_ids,
	},
	.probe = of_mmio_clk_probe,
};
module_platform_driver(of_mmio_clk_driver);

MODULE_AUTHOR("Douglas Anderson <dianders@chromium.org>");
MODULE_DESCRIPTION("Memory Mapped IO clock driver");
MODULE_LICENSE("GPL v2");
