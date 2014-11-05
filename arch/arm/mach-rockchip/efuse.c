/* mach-rockchip/efuse.c
 *
 * Copyright (c) 2014 Rockchip Electronics Co. Ltd.
 * Author: Jianqun Xu<jay.xu@rock-chips.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * modify it under the terms of the GNU General Public License version 2 as
 */

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/device.h>
#include <linux/delay.h>
#include <linux/platform_device.h>
#include <linux/of_address.h>
#include <linux/io.h>

#include "efuse.h"

struct rk_efuse_info {
	struct device *dev;

	/* Hardware resources */
	void __iomem *regs;

	u32 buf[32];
};

struct rk_efuse_info *rk_efuse_inf;

static inline void efuse_writel(u32 value, unsigned int offset)
{
	writel(value, rk_efuse_inf->regs + offset);
}

static inline u32 efuse_readl(unsigned int offset)
{
	return readl(rk_efuse_inf->regs + offset);
}

void rockchip_efuse_info(void)
{
	struct rk_efuse_info *efuse = rk_efuse_inf;

	dev_info(efuse->dev, "efuse version %d\n", rockchip_efuse_version());
	dev_info(efuse->dev, "cpu leakage %d\n", rockchip_efuse_leakage(0));
	dev_info(efuse->dev, "gpu leakage %d\n", rockchip_efuse_leakage(1));
}

static inline u32 rockchip_efuse_version(void)
{
	return rk_efuse_inf->buf[4] & (~(0x1 << 3));
}

static inline u32 rockchip_efuse_leakage(int channel)
{
	if ((channel < 0) || (channel > 2)) {
		dev_err(&rk_efuse_inf->dev, "unknown channel\n");
		return -1;
	}

	return rk_efuse_inf->buf[23+channel];
}

static int rockchip_efuse_read(u32 start, u32 end, u32 *buf)
{
	int ret = 0;

	efuse_writel(EFUSE_CSB, REG_EFUSE_CTRL);
	efuse_writel(EFUSE_LOAD | EFUSE_PGENB, REG_EFUSE_CTRL);
	udelay(2);

	do {
		efuse_writel(efuse_readl(REG_EFUSE_CTRL) &
			     (~(EFUSE_A_MASK << EFUSE_A_SHIFT)),
			     REG_EFUSE_CTRL);
		efuse_writel(efuse_readl(REG_EFUSE_CTRL) |
			     ((start & EFUSE_A_MASK) << EFUSE_A_SHIFT),
			     REG_EFUSE_CTRL);
		udelay(2);
		efuse_writel(efuse_readl(REG_EFUSE_CTRL) |
			     EFUSE_STROBE, REG_EFUSE_CTRL);
		udelay(2);

		*buf = efuse_readl(REG_EFUSE_DOUT);

		efuse_writel(efuse_readl(REG_EFUSE_CTRL) &
			     (~EFUSE_STROBE), REG_EFUSE_CTRL);
		udelay(2);

		buf++;
		start++;
	} while (--end);

	udelay(2);
	efuse_writel(efuse_readl(REG_EFUSE_CTRL) | EFUSE_CSB, REG_EFUSE_CTRL);
	udelay(1);
	ret = end - start;

	return ret;
}

static int rockchip_efuse_probe(struct platform_device *pdev)
{
	struct rk_efuse_info *efuse;
	struct resource *mem;
	int ret = 0;

	efuse = devm_kzalloc(&pdev->dev, sizeof(*efuse), GFP_KERNEL);
	if (!efuse)
		return -ENOMEM;

	mem = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	efuse->regs = devm_ioremap_resource(&pdev->dev, mem);
	if (IS_ERR(efuse->regs))
		return PTR_ERR(efuse->regs);

	efuse->dev = &pdev->dev;
	rk_efuse_inf = efuse;

	ret = rockchip_efuse_read(0, 32, rk_efuse_inf->buf);
	if (ret == 0)
		dev_err(&pdev->dev, "Failed to read efuse\n");

	rockchip_efuse_info();

	return 0;
}

static int rockchip_efuse_remove(struct platform_device *pdev)
{
	return 0;
}

static const struct of_device_id rockchip_efuse_match[] = {
	{ .compatible = "rockchip,rk3288-efuse", },
	{},
};

static struct platform_driver rockchip_efuse_driver = {
	.probe = rockchip_efuse_probe,
	.remove = rockchip_efuse_remove,
	.driver = {
		.name = "rk3288-efuse",
		.owner = THIS_MODULE,
		.of_match_table = of_match_ptr(rockchip_efuse_match),
	},
};

module_platform_driver(rockchip_efuse_driver);

MODULE_DESCRIPTION("Rockchip eFuse Driver");
MODULE_AUTHOR("jianqun xu<jay.xu@rock-chips.com>");
MODULE_LICENSE("GPL v2");
