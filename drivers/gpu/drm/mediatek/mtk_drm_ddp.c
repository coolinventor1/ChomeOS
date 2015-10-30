/*
 * Copyright (c) 2015 MediaTek Inc.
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

#include <drm/drmP.h>
#include <linux/clk.h>
#include <linux/component.h>
#include <linux/of_device.h>
#include <linux/platform_device.h>
#include <linux/regmap.h>

#include "mtk_drm_crtc.h"
#include "mtk_drm_ddp.h"
#include "mtk_drm_ddp_comp.h"

#define DISP_REG_CONFIG_DISP_OVL0_MOUT_EN	0x040
#define DISP_REG_CONFIG_DISP_OVL1_MOUT_EN	0x044
#define DISP_REG_CONFIG_DISP_OD_MOUT_EN		0x048
#define DISP_REG_CONFIG_DISP_GAMMA_MOUT_EN	0x04c
#define DISP_REG_CONFIG_DISP_UFOE_MOUT_EN	0x050
#define DISP_REG_CONFIG_DISP_COLOR0_SEL_IN	0x084
#define DISP_REG_CONFIG_DISP_COLOR1_SEL_IN	0x088
#define DISP_REG_CONFIG_DPI_SEL_IN		    0x0ac
#define DISP_REG_CONFIG_DISP_RDMA1_MOUT_EN	0x0c8
#define DISP_REG_CONFIG_MMSYS_CG_CON0		0x100
#define DISP_REG_CONFIG_DISP_WDMA0_SEL_IN	0x098

#define DISP_REG_MUTEX_EN(n)	(0x20 + 0x20 * n)
#define DISP_REG_MUTEX_RST(n)	(0x28 + 0x20 * n)
#define DISP_REG_MUTEX_MOD(n)	(0x2c + 0x20 * n)
#define DISP_REG_MUTEX_SOF(n)	(0x30 + 0x20 * n)

#define MUTEX_MOD_OVL0		11
#define MUTEX_MOD_OVL1		12
#define MUTEX_MOD_RDMA0		13
#define MUTEX_MOD_RDMA1		14
#define MUTEX_MOD_WDMA0     16
#define MUTEX_MOD_COLOR0	18
#define MUTEX_MOD_COLOR1	19
#define MUTEX_MOD_AAL		20
#define MUTEX_MOD_GAMMA		21
#define MUTEX_MOD_UFOE		22
#define MUTEX_MOD_PWM0		23
#define MUTEX_MOD_OD		25

#define MUTEX_SOF_DSI0		1
#define MUTEX_SOF_DPI0		3

#define OVL0_MOUT_EN_COLOR0	0x1
#define OD_MOUT_EN_RDMA0	0x1
#define UFOE_MOUT_EN_DSI0	0x1
#define COLOR0_SEL_IN_OVL0	0x1
#define OVL1_MOUT_EN_COLOR1	0x1
#define GAMMA_MOUT_EN_RDMA1	0x1
#define RDMA1_MOUT_DPI0		0x2
#define DPI0_SEL_IN_RDMA1	0x1
#define COLOR1_SEL_IN_OVL1	0x1
#define UFOE_MOUT_EN_WDMA0  0x8
#define WDMA0_SEL_IN_UFOE	0x2


static const unsigned int mutex_mod[DDP_COMPONENT_TYPE_MAX] = {
	[DDP_COMPONENT_AAL] = MUTEX_MOD_AAL,
	[DDP_COMPONENT_COLOR0] = MUTEX_MOD_COLOR0,
	[DDP_COMPONENT_COLOR1] = MUTEX_MOD_COLOR1,
	[DDP_COMPONENT_GAMMA] = MUTEX_MOD_GAMMA,
	[DDP_COMPONENT_OD] = MUTEX_MOD_OD,
	[DDP_COMPONENT_OVL0] = MUTEX_MOD_OVL0,
	[DDP_COMPONENT_OVL1] = MUTEX_MOD_OVL1,
	[DDP_COMPONENT_PWM0] = MUTEX_MOD_PWM0,
	[DDP_COMPONENT_RDMA0] = MUTEX_MOD_RDMA0,
	[DDP_COMPONENT_RDMA1] = MUTEX_MOD_RDMA1,
	[DDP_COMPONENT_UFOE] = MUTEX_MOD_UFOE,
	[DDP_COMPONENT_WDMA0] = MUTEX_MOD_WDMA0,
};
void mtk_ddp_update_comp_to_path(void __iomem *config_regs)
{
	unsigned int addr, value, reg1, reg2;

	addr = DISP_REG_CONFIG_DISP_WDMA0_SEL_IN;
	value = WDMA0_SEL_IN_UFOE;

	reg1 = readl(config_regs + addr) | value;
	writel(reg1, config_regs + addr);

	addr = DISP_REG_CONFIG_DISP_UFOE_MOUT_EN;
	value = UFOE_MOUT_EN_WDMA0;

	reg2 = readl(config_regs + addr) | value;
	writel(reg2, config_regs + addr);

}

void mtk_ddp_add_comp_to_path(void __iomem *config_regs, unsigned int pipe,
			      enum mtk_ddp_comp_type cur,
			      enum mtk_ddp_comp_type next)
{
	unsigned int addr, value;

	if (cur == DDP_COMPONENT_OVL0 && next == DDP_COMPONENT_COLOR0) {
		addr = DISP_REG_CONFIG_DISP_OVL0_MOUT_EN;
		value = OVL0_MOUT_EN_COLOR0;
	} else if (cur == DDP_COMPONENT_OD && next == DDP_COMPONENT_RDMA0) {
		addr = DISP_REG_CONFIG_DISP_OD_MOUT_EN;
		value = OD_MOUT_EN_RDMA0;
	} else if (cur == DDP_COMPONENT_UFOE && next == DDP_COMPONENT_DSI0) {
		addr = DISP_REG_CONFIG_DISP_UFOE_MOUT_EN;
		value = UFOE_MOUT_EN_DSI0;
	} else if (cur == DDP_COMPONENT_OVL1 && next == DDP_COMPONENT_COLOR1) {
		addr = DISP_REG_CONFIG_DISP_OVL1_MOUT_EN;
		value = OVL1_MOUT_EN_COLOR1;
	} else if (cur == DDP_COMPONENT_GAMMA && next == DDP_COMPONENT_RDMA1) {
		addr = DISP_REG_CONFIG_DISP_GAMMA_MOUT_EN;
		value = GAMMA_MOUT_EN_RDMA1;
	} else if (cur == DDP_COMPONENT_RDMA1 && next == DDP_COMPONENT_DPI0) {
		addr = DISP_REG_CONFIG_DISP_RDMA1_MOUT_EN;
		value = RDMA1_MOUT_DPI0;
	} else {
		value = 0;
	}
	if (value) {
		unsigned int reg = readl(config_regs + addr) | value;

		writel(reg, config_regs + addr);
	}

	if (cur == DDP_COMPONENT_OVL0 && next == DDP_COMPONENT_COLOR0) {
		addr = DISP_REG_CONFIG_DISP_COLOR0_SEL_IN;
		value = COLOR0_SEL_IN_OVL0;
	} else if (cur == DDP_COMPONENT_RDMA1 && next == DDP_COMPONENT_DPI0) {
		addr = DISP_REG_CONFIG_DPI_SEL_IN;
		value = DPI0_SEL_IN_RDMA1;
	} else if (cur == DDP_COMPONENT_OVL1 && next == DDP_COMPONENT_COLOR1) {
		addr = DISP_REG_CONFIG_DISP_COLOR1_SEL_IN;
		value = COLOR1_SEL_IN_OVL1;
	} else {
		value = 0;
	}
	if (value) {
		unsigned int reg = readl(config_regs + addr) | value;

		writel(reg, config_regs + addr);
	}
}

void mtk_ddp_add_comp_to_mutex(struct device *dev, unsigned int pipe,
			       enum mtk_ddp_comp_type cur,
			       enum mtk_ddp_comp_type next)
{
	struct mtk_ddp *ddp = dev_get_drvdata(dev);
	unsigned int reg;

	reg = readl(ddp->mutex_regs + DISP_REG_MUTEX_MOD(pipe));
	reg |= BIT(mutex_mod[cur]) | BIT(mutex_mod[next]);
	writel(reg, ddp->mutex_regs + DISP_REG_MUTEX_MOD(pipe));

	if (next == DDP_COMPONENT_DPI0)
		reg = MUTEX_SOF_DPI0;
	else
		reg = MUTEX_SOF_DSI0;

	writel(reg, ddp->mutex_regs + DISP_REG_MUTEX_SOF(pipe));
	writel(1, ddp->mutex_regs + DISP_REG_MUTEX_EN(pipe));
}

void mtk_ddp_clock_on(struct device *dev)
{
	struct mtk_ddp *ddp = dev_get_drvdata(dev);
	int ret;

	ret = clk_prepare_enable(ddp->mutex_disp_clk);
	if (ret != 0)
		DRM_ERROR("clk_prepare_enable(mutex_disp_clk) error!\n");
}

void mtk_ddp_clock_off(struct device *dev)
{
	struct mtk_ddp *ddp = dev_get_drvdata(dev);

	clk_disable_unprepare(ddp->mutex_disp_clk);
}

static int mtk_ddp_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct mtk_ddp *ddp;
	struct resource *regs;

	ddp = devm_kzalloc(dev, sizeof(*ddp), GFP_KERNEL);
	if (!ddp)
		return -ENOMEM;

	ddp->mutex_disp_clk = devm_clk_get(dev, NULL);
	if (IS_ERR(ddp->mutex_disp_clk)) {
		dev_err(dev, "Failed to get clock\n");
		return PTR_ERR(ddp->mutex_disp_clk);
	}

	regs = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	ddp->mutex_regs = devm_ioremap_resource(dev, regs);
	if (IS_ERR(ddp->mutex_regs)) {
		dev_err(dev, "Failed to map mutex registers\n");
		return PTR_ERR(ddp->mutex_regs);
	}

	platform_set_drvdata(pdev, ddp);

	return 0;
}

static int mtk_ddp_remove(struct platform_device *pdev)
{
	return 0;
}

static const struct of_device_id ddp_driver_dt_match[] = {
	{ .compatible = "mediatek,mt8173-disp-mutex" },
	{},
};
MODULE_DEVICE_TABLE(of, ddp_driver_dt_match);

struct platform_driver mtk_ddp_driver = {
	.probe		= mtk_ddp_probe,
	.remove		= mtk_ddp_remove,
	.driver		= {
		.name	= "mediatek-ddp",
		.owner	= THIS_MODULE,
		.of_match_table = ddp_driver_dt_match,
	},
};

module_platform_driver(mtk_ddp_driver);
