// SPDX-License-Identifier: GPL-2.0
//
// Copyright (c) 2018 MediaTek Inc.

#include <linux/clk.h>
#include <linux/err.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/remoteproc.h>
#include "remoteproc_internal.h"

#define MT8183_SW_RSTN			0x0
#define MT8183_SW_RSTN_BIT		BIT(0)

struct mtk_rproc {
	struct device			*dev;
	struct rproc			*rproc;
	struct clk			*clk;
	void __iomem			*reg_base;
	void __iomem			*sram_base;
};

static struct resource_table *mtk_rproc_find_rsc_table(
						struct rproc *rproc,
						const struct firmware *fw,
						int *tablesz)
{
	static struct resource_table table = { .ver = 1, };

	*tablesz = sizeof(table);
	return &table;
}

static int mtk_rproc_load(struct rproc *rproc, const struct firmware *fw)
{
	return 0;
}

static const struct rproc_fw_ops mtk_rproc_fw_ops = {
	.find_rsc_table = mtk_rproc_find_rsc_table,
	.load = mtk_rproc_load,
};

static int mtk_rproc_start(struct rproc *rproc)
{
	struct mtk_rproc *mtkrproc = (struct mtk_rproc *)rproc->priv;
	struct device *dev = mtkrproc->dev;
	u32 val;
	int ret = 0;

	dev_info(dev, "mtk rproc start now");
	ret = clk_prepare_enable(mtkrproc->clk);
	if (ret) {
		dev_err(dev, "failed to enable clocks\n");
		return ret;
	}

	val = readl(mtkrproc->reg_base + MT8183_SW_RSTN);
	val |= MT8183_SW_RSTN_BIT;
	writel(val, mtkrproc->reg_base + MT8183_SW_RSTN);

	return ret;
}

static int mtk_rproc_stop(struct rproc *rproc)
{
	struct mtk_rproc *mtkrproc = (struct mtk_rproc *)rproc->priv;
	u32 val;
	int ret = 0;

	val = readl(mtkrproc->reg_base + MT8183_SW_RSTN);
	val &= ~MT8183_SW_RSTN_BIT;
	writel(val, mtkrproc->reg_base + MT8183_SW_RSTN);

	clk_disable_unprepare(mtkrproc->clk);

	return ret;
}

static const struct rproc_ops mtk_rproc_ops = {
	.start		= mtk_rproc_start,
	.stop		= mtk_rproc_stop,
};

static int mtk_rproc_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct device_node *np = dev->of_node;
	struct mtk_rproc *mtkrproc;
	struct rproc *rproc;
	struct resource *res;
	char *fw_name = "scp.img";
	int ret;

	rproc = rproc_alloc(dev,
			    np->name,
			    &mtk_rproc_ops,
			    fw_name,
			    sizeof(*mtkrproc));
	if (!rproc) {
		dev_err(dev, "unable to allocate remoteproc\n");
		return -ENOMEM;
	}

	rproc->fw_ops = &mtk_rproc_fw_ops;
	mtkrproc = (struct mtk_rproc *)rproc->priv;
	mtkrproc->rproc = rproc;
	mtkrproc->dev = dev;
	platform_set_drvdata(pdev, mtkrproc);

	res = platform_get_resource_byname(pdev, IORESOURCE_MEM, "sram");
	mtkrproc->sram_base = devm_ioremap_resource(dev, res);
	if (IS_ERR((__force void *)mtkrproc->sram_base)) {
		dev_err(dev, "Failed to parse and map sram memory\n");
		ret = PTR_ERR((__force void *)mtkrproc->sram_base);
		goto free_rproc;
	}

	res = platform_get_resource_byname(pdev, IORESOURCE_MEM, "cfg");
	mtkrproc->reg_base = devm_ioremap_resource(dev, res);
	if (IS_ERR((__force void *)mtkrproc->reg_base)) {
		dev_err(dev, "Failed to parse and map cfg memory\n");
		ret = PTR_ERR((__force void *)mtkrproc->reg_base);
		goto free_rproc;
	}

	mtkrproc->clk = devm_clk_get(dev, "main");
	if (IS_ERR(mtkrproc->clk)) {
		dev_err(dev, "Failed to get clock\n");
		ret = PTR_ERR(mtkrproc->clk);
		goto free_rproc;
	}

	ret = rproc_add(rproc);
	if (ret)
		goto free_rproc;

	return ret;

free_rproc:
	rproc_free(rproc);

	return ret;
}

static int mtk_rproc_remove(struct platform_device *pdev)
{
	struct mtk_rproc *mtkrproc = platform_get_drvdata(pdev);

	rproc_del(mtkrproc->rproc);
	rproc_free(mtkrproc->rproc);

	return 0;
}

static const struct of_device_id mtk_rproc_of_match[] = {
	{ .compatible = "mediatek,mt8183-rproc"},
	{},
};
MODULE_DEVICE_TABLE(of, mtk_rproc_of_match);

static struct platform_driver mtk_rproc_driver = {
	.probe = mtk_rproc_probe,
	.remove = mtk_rproc_remove,
	.driver = {
		.name = "mtk-rproc",
		.of_match_table = of_match_ptr(mtk_rproc_of_match),
	},
};

module_platform_driver(mtk_rproc_driver);

MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("MediaTek remote processor control driver");
