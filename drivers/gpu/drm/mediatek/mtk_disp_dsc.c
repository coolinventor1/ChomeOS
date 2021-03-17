// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2021 MediaTek Inc.
 */

#include <linux/clk.h>
#include <linux/component.h>
#include <linux/of_device.h>
#include <linux/of_irq.h>
#include <linux/platform_device.h>
#include <linux/pm_runtime.h>
#include <linux/soc/mediatek/mtk-cmdq.h>

#include "mtk_drm_crtc.h"
#include "mtk_drm_ddp_comp.h"
#include "mtk_drm_gem.h"
#include "mtk_disp_drv.h"

#define DISP_REG_DSC_CON			0x0000
#define DSC_EN						BIT(0)
#define DSC_DUAL_INOUT				BIT(2)
#define DSC_IN_SRC_SEL				BIT(3)
#define DSC_BYPASS					BIT(4)
#define DSC_RELAY					BIT(5)
#define DSC_EMPTY_FLAG_SEL			0xc000
#define DSC_UFOE_SEL				BIT(16)
#define DISP_REG_DSC_OBUF			0x0070

/**
 * struct mtk_disp_dsc - DISP_DSC driver structure
 * @clk - clk of dsc hardware
 * @regs - hardware register address of dsc
 * @comp_id - enum type of component id
 * @cmdq_reg - structure containing cmdq hardware resource
 */
struct mtk_disp_dsc {
	struct clk *clk;
	void __iomem *regs;
	enum mtk_ddp_comp_id comp_id;
	struct cmdq_client_reg		cmdq_reg;
};

void mtk_dsc_start(struct device *dev)
{
	struct mtk_disp_dsc *dsc = dev_get_drvdata(dev);
	void __iomem *baddr = dsc->regs;
	int ret = 0;

	ret = pm_runtime_get_sync(dev);
	if (ret < 0)
		DRM_ERROR("Failed to enable power domain: %d\n", ret);

	mtk_ddp_write_mask(NULL, DSC_EN,
		&dsc->cmdq_reg, baddr,
		DISP_REG_DSC_CON, DSC_EN);

	pr_debug("dsc_start:0x%x\n", readl(baddr + DISP_REG_DSC_CON));
}

void mtk_dsc_stop(struct device *dev)
{
	struct mtk_disp_dsc *dsc = dev_get_drvdata(dev);
	void __iomem *baddr = dsc->regs;
	int ret = 0;

	mtk_ddp_write_mask(NULL, 0x0, &dsc->cmdq_reg, baddr,
		DISP_REG_DSC_CON, DSC_EN);

	pr_debug("dsc_stop:0x%x\n", readl(baddr + DISP_REG_DSC_CON));

	ret = pm_runtime_put(dev);
	if (ret < 0)
		DRM_ERROR("Failed to disable power domain: %d\n", ret);
}

int mtk_dsc_clk_enable(struct device *dev)
{
	struct mtk_disp_dsc *dsc = dev_get_drvdata(dev);

	return clk_prepare_enable(dsc->clk);
}

void mtk_dsc_clk_disable(struct device *dev)
{
	struct mtk_disp_dsc *dsc = dev_get_drvdata(dev);

	clk_disable_unprepare(dsc->clk);
}

void mtk_dsc_config(struct device *dev, unsigned int w,
				unsigned int h, unsigned int vrefresh,
				unsigned int bpc, struct cmdq_pkt *handle)
{
	struct mtk_disp_dsc *dsc = dev_get_drvdata(dev);

	/* dsc bypass mode */
	mtk_ddp_write_mask(handle, DSC_BYPASS,
		&dsc->cmdq_reg, dsc->regs,
		DISP_REG_DSC_CON, DSC_BYPASS);
	mtk_ddp_write_mask(handle, DSC_UFOE_SEL,
		&dsc->cmdq_reg, dsc->regs,
		DISP_REG_DSC_CON, DSC_UFOE_SEL);
	mtk_ddp_write_mask(handle, DSC_DUAL_INOUT,
		&dsc->cmdq_reg, dsc->regs,
		DISP_REG_DSC_CON, DSC_DUAL_INOUT);
}

static int mtk_disp_dsc_bind(struct device *dev, struct device *master,
				  void *data)
{
	return 0;
}

static void mtk_disp_dsc_unbind(struct device *dev, struct device *master,
				 void *data)
{
}

static const struct component_ops mtk_disp_dsc_component_ops = {
	.bind = mtk_disp_dsc_bind,
	.unbind = mtk_disp_dsc_unbind,
};

static int mtk_disp_dsc_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct resource *res;
	struct mtk_disp_dsc *priv;
	enum mtk_ddp_comp_id comp_id;
	int irq;
	int ret;

	priv = devm_kzalloc(dev, sizeof(*priv), GFP_KERNEL);
	if (!priv)
		return -ENOMEM;

	comp_id = mtk_ddp_comp_get_id(dev->of_node, MTK_DISP_DSC);
	if ((int)comp_id < 0) {
		dev_err(dev, "Failed to identify by alias: %d\n", comp_id);
		return comp_id;
	}

	priv->comp_id = comp_id;

	irq = platform_get_irq(pdev, 0);
	if (irq < 0)
		return irq;

	priv->clk = devm_clk_get(dev, NULL);
	if (IS_ERR(priv->clk)) {
		dev_err(dev, "failed to get dsc clk\n");
		return PTR_ERR(priv->clk);
	}

	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	priv->regs = devm_ioremap_resource(dev, res);
	if (IS_ERR(priv->regs)) {
		dev_err(dev, "failed to ioremap dsc\n");
		return PTR_ERR(priv->regs);
	}

#if IS_REACHABLE(CONFIG_MTK_CMDQ)
	ret = cmdq_dev_get_client_reg(dev, &priv->cmdq_reg, 0);
	if (ret)
		dev_dbg(dev, "get mediatek,gce-client-reg fail!\n");
#endif

	platform_set_drvdata(pdev, priv);

	pm_runtime_enable(dev);

	ret = component_add(dev, &mtk_disp_dsc_component_ops);
	if (ret != 0) {
		dev_err(dev, "Failed to add component: %d\n", ret);
		pm_runtime_disable(dev);
	}

	return ret;
}

static int mtk_disp_dsc_remove(struct platform_device *pdev)
{
	component_del(&pdev->dev, &mtk_disp_dsc_component_ops);

	pm_runtime_disable(&pdev->dev);

	return 0;
}

static const struct of_device_id mtk_disp_dsc_driver_dt_match[] = {
	{ .compatible = "mediatek,mt8195-disp-dsc", },
	{},
};

MODULE_DEVICE_TABLE(of, mtk_disp_dsc_driver_dt_match);

struct platform_driver mtk_disp_dsc_driver = {
	.probe = mtk_disp_dsc_probe,
	.remove = mtk_disp_dsc_remove,
	.driver = {
		.name = "mediatek-disp-dsc",
		.owner = THIS_MODULE,
		.of_match_table = mtk_disp_dsc_driver_dt_match,
	},
};
