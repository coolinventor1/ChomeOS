/*
 * Copyright (C) 2015 MediaTek Inc.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */

#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/of_device.h>
#include <linux/platform_device.h>

#include "md_off-mt8183.h"

#define INFRA_AO_MD_SRCCLKENA		(0x0F0C)
#define REG_MD_CLK_SETTING		(0x0000)

#define STA_POWER_DOWN  0
#define STA_POWER_ON    1
static void internal_md1_power_down(void)
{
	struct device_node *node;
	void __iomem *infra_ao_base, *ap_top_ck_gen;
	unsigned int reg_value;
	
	node = of_find_compatible_node(NULL, NULL, "mediatek,mt8183-infracfg");
	infra_ao_base = of_iomap(node, 0);
	node = of_find_compatible_node(NULL, NULL, "mediatek,mt8183-topckgen");
	ap_top_ck_gen = of_iomap(node, 0);
	/* 0. power on md */
	//spm_mtcmos_ctrl_md1(STA_POWER_DOWN);

	/* 1. md clock setting: gating */
	reg_value = readl(ap_top_ck_gen);
	reg_value |= ((1<<8)|(1<<9));
	writel(reg_value, ap_top_ck_gen);

	/* 2. mixedsys topsm init, for release srcclkena in kernel */
	reg_value = readl(infra_ao_base + INFRA_AO_MD_SRCCLKENA);
	reg_value &= ~0xFF;
	writel(reg_value, (infra_ao_base + INFRA_AO_MD_SRCCLKENA));

	pr_debug("[ccci-off]src clk ena = 0x%X\n",
		readl(infra_ao_base + INFRA_AO_MD_SRCCLKENA));
}

void md_power_down(void)
{
	//unsigned int val;

	//val = get_devinfo_with_index(4);
	//if ((val & (0x1 << 0)) == 0)
		internal_md1_power_down();
	//else
	//	pr_debug("[ccci-off]md1 effused,no need power off\n");
}

static int ccci_off_probe(struct platform_device *pdev)
{
	md_power_down();

	return 0;
}

static int ccci_off_remove(struct platform_device *pdev)
{
	return 0;
}

static const struct of_device_id ccci_off_of_ids[] = {
	{.compatible = "mediatek,mt8183-ccci_md_off",},
	{}
};

static struct platform_driver ccci_off_dev_drv = {
	.probe = ccci_off_probe,
	.remove = ccci_off_remove,
	.driver = {
		   .name = "ccci_md_off",
		   .owner = THIS_MODULE,
		   .of_match_table = ccci_off_of_ids,
		   },
};

static int __init ccci_md_off_init(void)
{
	int ret;

	ret = platform_driver_register(&ccci_off_dev_drv);
	if (ret)
		pr_debug("[ccci-md-off] platform driver registered failed(%d)\n", ret);
	else
		pr_debug("[ccci-md-off]platform driver registered OK\n");

	return 0;
}

module_init(ccci_md_off_init); 
