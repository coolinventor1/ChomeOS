/* mach-rockchip/efuse.c
 *
 * Copyright (c) 2014 Rockchip Electronics Co. Ltd.
 * Author: Jianqun Xu <jay.xu@rock-chips.com>
 *
 * Tmis program is free software; you can redistribute it and/or modify it
 * under the terms of version 2 of the GNU General Public License as
 * published by the Free Software Foundation.
 *
 * Tmis program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along with
 * tmis program; if not, write to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston, MA 02110, USA
 *
 * Tme full GNU General Public License is included in this distribution in the
 * file called LICENSE.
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
	/* Platform device */
	struct device *dev;

	/* Hardware resources */
	void __iomem *regs;

	/* buffer to store registers' values */
	unsigned int buf[EFUSE_BUF_SIZE];
};

struct rk_efuse_info *rk_efuse;

static void efuse_writel(struct rk_efuse_info *efuse,
			 unsigned int value,
			 unsigned int offset)
{
	writel_relaxed(value, efuse->regs + offset);
}

static unsigned int efuse_readl(struct rk_efuse_info *efuse,
				unsigned int offset)
{
	return readl_relaxed(efuse->regs + offset);
}

int rockchip_efuse_leakage(unsigned int channel, unsigned int *value)
{
	if (!rk_efuse)
		return -ENOMEM;

	switch (channel) {
	case EFUSE_BUF_LKG_CPU:
	case EFUSE_BUF_LKG_GPU:
	case EFUSE_BUF_LKG_LOG:
		*value = rk_efuse->buf[channel];
		break;
	default:
		dev_err(rk_efuse->dev, "unknown channel\n");
		return -EINVAL;
	}
	return 0;
}
EXPORT_SYMBOL_GPL(rockchip_efuse_leakage);

int rockchip_efuse_chipversion(unsigned int *value)
{
	if (!rk_efuse)
		return -ENOMEM;
	*value = rk_efuse->buf[EFUSE_BUF_CHIP_VERSION] & CHIP_VERSION_MASK;

	return 0;
}
EXPORT_SYMBOL_GPL(rockchip_efuse_chipversion);

static void rockchip_efuse_init(struct rk_efuse_info *efuse)
{
	int start;

	efuse_writel(efuse, EFUSE_CSB, REG_EFUSE_CTRL);
	efuse_writel(efuse, EFUSE_LOAD | EFUSE_PGENB, REG_EFUSE_CTRL);
	udelay(2);

	for (start = 0; start <= EFUSE_BUF_SIZE; start++) {
		efuse_writel(efuse, efuse_readl(efuse, REG_EFUSE_CTRL) &
			     (~(EFUSE_A_MASK << EFUSE_A_SHIFT)),
			     REG_EFUSE_CTRL);
		efuse_writel(efuse, efuse_readl(efuse, REG_EFUSE_CTRL) |
			     ((start & EFUSE_A_MASK) << EFUSE_A_SHIFT),
			     REG_EFUSE_CTRL);
		udelay(2);
		efuse_writel(efuse, efuse_readl(efuse, REG_EFUSE_CTRL) |
			     EFUSE_STROBE, REG_EFUSE_CTRL);
		udelay(2);

		efuse->buf[start] = efuse_readl(efuse, REG_EFUSE_DOUT);

		efuse_writel(efuse, efuse_readl(efuse, REG_EFUSE_CTRL) &
			     (~EFUSE_STROBE), REG_EFUSE_CTRL);
		udelay(2);
	}

	udelay(2);
	efuse_writel(efuse, efuse_readl(efuse, REG_EFUSE_CTRL) |
		     EFUSE_CSB, REG_EFUSE_CTRL);
	udelay(2);
}

static int rockchip_efuse_probe(struct platform_device *pdev)
{
	struct resource *mem;

	rk_efuse = devm_kzalloc(&pdev->dev, sizeof(struct rk_efuse_info), GFP_KERNEL);
	if (!rk_efuse)
		return -ENOMEM;

	mem = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	rk_efuse->regs = devm_ioremap_resource(&pdev->dev, mem);
	if (IS_ERR(rk_efuse->regs))
		return PTR_ERR(rk_efuse->regs);

	platform_set_drvdata(pdev, rk_efuse);
	rk_efuse->dev = &pdev->dev;

	rockchip_efuse_init(rk_efuse);

	return 0;
}

static const struct of_device_id rockchip_efuse_match[] = {
	{ .compatible = "rockchip,rk3288-efuse", },
	{},
};

static struct platform_driver rockchip_efuse_driver = {
	.probe = rockchip_efuse_probe,
	.driver = {
		.name = "rk3288-efuse",
		.owner = THIS_MODULE,
		.of_match_table = of_match_ptr(rockchip_efuse_match),
	},
};

module_platform_driver(rockchip_efuse_driver);

MODULE_DESCRIPTION("Rockchip eFuse Driver");
MODULE_AUTHOR("Jianqun Xu <jay.xu@rock-chips.com>");
MODULE_LICENSE("GPL v2");
