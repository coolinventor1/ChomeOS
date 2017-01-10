/*
 * Copyright (c) 2016, Fuzhou Rockchip Electronics Co., Ltd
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

#include <linux/err.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/mfd/syscon.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_fdt.h>
#include <linux/platform_device.h>
#include <linux/regmap.h>
#include <linux/slab.h>
#include <linux/timer.h>
#include <linux/devfreq-event.h>

#include "rockchip-noc.h"

#define TIMER_POLLING_MS	200

static inline void noc_regmap_write(struct regmap *map,
				    int reg, int offset, int val)
{
	regmap_write(map, reg + offset, val);
}

static inline void noc_regmap_read(struct regmap *map,
				   int reg, int offset, int *val)
{
	regmap_read(map, reg + offset, val);
}

static void rockchip_noc_scail(struct rockchip_noc_info *info)
{
	struct regmap *regmap = info->regmap;
	int time_ms = info->polling_ms;
	int counter0, counter1, i;
	u64 counter, bandwidth;

	for (i = 0; i < info->num; i++) {
		noc_regmap_read(regmap, info->regs[i],
				PROBE_COUNTERS_0_VAL, &counter0);
		noc_regmap_read(regmap, info->regs[i],
				PROBE_COUNTERS_1_VAL, &counter1);

		counter = (counter0 & 0xffff) | ((counter1 & 0xffff) << 16);
		bandwidth = ((counter * 1000) / time_ms) >> 20;
		info->bw[i] = bandwidth;

		pr_debug("PROBE: %x; BW: %u MB/s\n", info->regs[i],
			 info->bw[i]);
	}
}

static void rockchip_noc_timer(unsigned long data)
{
	struct rockchip_noc_info *info = (void *)data;
	struct regmap *regmap = info->regmap;
	int i;

	for (i = 0; i < info->num; i++)
		noc_regmap_write(regmap, info->regs[i],
				 PROBE_STATGO, 0);

	rockchip_noc_scail(info);
	mod_timer(&info->timer, jiffies +
		  msecs_to_jiffies(info->polling_ms));

	for (i = 0; i < info->num; i++)
		noc_regmap_write(regmap, info->regs[i],
				 PROBE_STATGO, START_GO);
}

static int rockchip_noc_enable(struct devfreq_event_dev *edev)
{
	struct rockchip_noc_info *info = devfreq_event_get_drvdata(edev);
	struct regmap *regmap = info->regmap;
	int i;

	for (i = 0; i < info->num; i++) {
		noc_regmap_write(regmap, info->regs[i],
				 PROBE_MAINCTL, START_EN);
		noc_regmap_write(regmap, info->regs[i],
				 PROBE_CFGCTL, GLOBAL_EN);
		noc_regmap_write(regmap, info->regs[i],
				 PROBE_COUNTERS_0_SRC, INT_EVENT(BYTE));
		noc_regmap_write(regmap, info->regs[i],
				 PROBE_COUNTERS_1_SRC, INT_EVENT(CHAIN));
		noc_regmap_write(regmap, info->regs[i],
				 PROBE_STATGO, START_GO);
	}

	return 0;
}

static int rockchip_noc_disable(struct devfreq_event_dev *edev)
{
	struct rockchip_noc_info *info = devfreq_event_get_drvdata(edev);
	struct regmap *regmap = info->regmap;
	int i;

	for (i = 0; i < info->num; i++) {
		noc_regmap_write(regmap, info->regs[i],
				 PROBE_MAINCTL, 0);
		noc_regmap_write(regmap, info->regs[i],
				 PROBE_CFGCTL, 0);
		noc_regmap_write(regmap, info->regs[i],
				 PROBE_COUNTERS_0_SRC, INT_EVENT(OFF));
		noc_regmap_write(regmap, info->regs[i],
				 PROBE_COUNTERS_1_SRC, INT_EVENT(OFF));
		noc_regmap_write(regmap, info->regs[i],
				 PROBE_STATGO, 0);
	}

	return 0;
}

static int of_get_noc_probes(struct device_node *np,
			     struct rockchip_noc_info *info)
{
	struct device *dev = info->dev;
	struct device_node *node;
	int i;
	u64 reg;

	info->num = of_get_child_count(np);
	if (info->num == 0)
		return -EINVAL;

	if (info->num > MAX_PROBE_MAX_NUM)
		info->num = MAX_PROBE_MAX_NUM;

	info->regs = devm_kcalloc(dev, info->num, sizeof(*info->regs),
				  GFP_KERNEL);
	if (!info->regs)
		return -ENOMEM;

	i = 0;
	for_each_child_of_node(np, node) {
		of_property_read_u64(node, "reg", &reg);
		info->regs[i++] = reg;
		of_node_put(node);
	}

	of_node_put(np);
	return 0;
}

static int rockchip_noc_parse_dt(struct rockchip_noc_info *info)
{
	struct device *dev = info->dev;
	struct device_node *np = dev->of_node;
	int ret;

	if (!np) {
		dev_err(dev, "failed to find devicetree node\n");
		return -EINVAL;
	}

	info->regmap = syscon_node_to_regmap(np);
	if (IS_ERR_OR_NULL(info->regmap)) {
		dev_err(dev, "failed to map memory region\n");
		return -ENOMEM;
	}

	ret = of_get_noc_probes(np, info);
	if (ret < 0) {
		dev_err(dev, "failed to parse noc dt node\n");
		return ret;
	}

	return 0;
}

static int rockchip_noc_set_event(struct devfreq_event_dev *edev)
{
	return 0;
}

static int rockchip_noc_get_event(struct devfreq_event_dev *edev,
				  struct devfreq_event_data *edata)
{
	return 0;
}

static const struct devfreq_event_ops rockchip_noc_ops = {
	.disable = rockchip_noc_disable,
	.enable = rockchip_noc_enable,
	.get_event = rockchip_noc_get_event,
	.set_event = rockchip_noc_set_event,
};

static const struct of_device_id rockchip_noc_id_match[] = {
	{ .compatible = "rockchip,rk3399-noc" },
	{ },
};

static int rockchip_noc_probe(struct platform_device *pdev)
{
	struct device_node *np = pdev->dev.of_node;
	struct devfreq_event_desc *desc;
	struct rockchip_noc_info *info;
	int ret;

	info = devm_kzalloc(&pdev->dev, sizeof(info), GFP_KERNEL);
	if (!info)
		return -ENOMEM;

	info->dev = &pdev->dev;

	ret = rockchip_noc_parse_dt(info);
	if (ret < 0) {
		dev_err(&pdev->dev, "failed to parse dt node\n");
		return ret;
	}

	desc = devm_kzalloc(&pdev->dev, sizeof(*desc), GFP_KERNEL);
	if (!desc)
		return -ENOMEM;

	desc->ops = &rockchip_noc_ops;
	desc->driver_data = info;
	desc->name = np->name;
	info->desc = desc;
	info->edev = devm_devfreq_event_add_edev(&pdev->dev, desc);
	if (IS_ERR(info->edev)) {
		dev_err(&pdev->dev, "failed to add devfreq-event device\n");
		return PTR_ERR(info->edev);
	}

	platform_set_drvdata(pdev, info);

	info->polling_ms = TIMER_POLLING_MS;
	setup_timer(&info->timer, rockchip_noc_timer, (unsigned long)info);
	mod_timer(&info->timer,
		  jiffies + msecs_to_jiffies(info->polling_ms));

	return 0;
}

static int rockchip_noc_remove(struct platform_device *pdev)
{
	struct rockchip_noc_info *info = platform_get_drvdata(pdev);

	del_timer(&info->timer);
	return 0;
}

static struct platform_driver rockchip_noc_driver = {
	.probe = rockchip_noc_probe,
	.remove = rockchip_noc_remove,
	.driver = {
		.name = "rockchip-noc",
		.of_match_table = rockchip_noc_id_match,
	},
};
module_platform_driver(rockchip_noc_driver);

MODULE_LICENSE("GPL v2");
MODULE_AUTHOR("Jay.xu@rock-chips.com");
MODULE_DESCRIPTION("Rockchip NoC driver");
