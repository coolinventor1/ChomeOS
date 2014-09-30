/*
 * Pistachio general peripheral control
 *
 * Copyright (C) 2014 Google, Inc.
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 */

#include <linux/init.h>
#include <linux/io.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/spinlock.h>

#include <soc/img/pistachio.h>

#define CR_PERIP_DMA_ROUTE_SEL(ch)	(0x120 + ((ch) / 4) * 0x4)
#define CR_PERIP_DMA_SEL_MASK		0x3f
#define CR_PERIP_DMA_SEL_SHIFT(ch)	(((ch) % 4) * 8)

static void __iomem *perip_base;
static DEFINE_SPINLOCK(perip_lock);

static inline unsigned long perip_readl(unsigned int reg)
{
	return readl(perip_base + reg);
}

static inline void perip_writel(unsigned int val, unsigned int reg)
{
	writel(val, perip_base + reg);
}

static void pistachio_mdc_route(unsigned int chan, unsigned int periph)
{
	unsigned long val, flags;

	spin_lock_irqsave(&perip_lock, flags);
	val = perip_readl(CR_PERIP_DMA_ROUTE_SEL(chan));
	val &= ~(CR_PERIP_DMA_SEL_MASK << CR_PERIP_DMA_SEL_SHIFT(chan));
	val |= periph << CR_PERIP_DMA_SEL_SHIFT(chan);
	perip_writel(val, CR_PERIP_DMA_ROUTE_SEL(chan));
	spin_unlock_irqrestore(&perip_lock, flags);
}

void pistachio_mdc_enable(unsigned int chan, unsigned int periph)
{
	pistachio_mdc_route(chan, periph);
}
EXPORT_SYMBOL_GPL(pistachio_mdc_enable);

void pistachio_mdc_disable(unsigned int chan)
{
	pistachio_mdc_route(chan, 0);
}
EXPORT_SYMBOL_GPL(pistachio_mdc_disable);

static int pistachio_cr_perip_probe(struct platform_device *pdev)
{
	struct resource *res;
	void __iomem *regs;

	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	regs = devm_ioremap_resource(&pdev->dev, res);
	if (IS_ERR(regs)) {
		dev_err(&pdev->dev, "Failed to map perip registers\n");
		return PTR_ERR(regs);
	}
	perip_base = regs;

	return 0;
}

static struct of_device_id pistachio_cr_perip_of_match[] = {
	{ .compatible = "img,pistachio-cr-perip", .data = NULL, },
	{ },
};
MODULE_DEVICE_TABLE(of, pistachio_cr_perip_of_match);

static struct platform_driver pistachio_cr_perip_driver = {
	.driver = {
		.name = "pistachio-cr-perip",
		.of_match_table = pistachio_cr_perip_of_match,
	},
	.probe = pistachio_cr_perip_probe,
};

static int __init pistachio_cr_perip_init(void)
{
	return platform_driver_register(&pistachio_cr_perip_driver);
}
postcore_initcall(pistachio_cr_perip_init);

static void __exit pistachio_cr_perip_exit(void)
{
	platform_driver_unregister(&pistachio_cr_perip_driver);
}
module_exit(pistachio_cr_perip_exit);
