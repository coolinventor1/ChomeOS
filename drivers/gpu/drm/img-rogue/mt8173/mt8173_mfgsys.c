/*
* Copyright (c) 2014 MediaTek Inc.
* Author: Chiawen Lee <chiawen.lee@mediatek.com>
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

#include <linux/clk.h>
#include <linux/component.h>
#include <linux/io.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/of_irq.h>
#include <linux/platform_device.h>
#include <linux/pm_opp.h>
#include <linux/pm_runtime.h>
#include <linux/regulator/consumer.h>

#include "mt8173_mfgsys.h"

static const char * const top_mfg_clk_name[] = {
	"mfg_mem_in_sel",
	"mfg_axi_in_sel",
	"top_axi",
	"top_mem",
	"top_mfg",
};

#define MAX_TOP_MFG_CLK ARRAY_SIZE(top_mfg_clk_name)

#define REG_MFG_AXI BIT(0)
#define REG_MFG_MEM BIT(1)
#define REG_MFG_G3D BIT(2)
#define REG_MFG_26M BIT(3)
#define REG_MFG_ALL (REG_MFG_AXI | REG_MFG_MEM | REG_MFG_G3D | REG_MFG_26M)

#define REG_MFG_CG_STA 0x00
#define REG_MFG_CG_SET 0x04
#define REG_MFG_CG_CLR 0x08

static void mtk_mfg_set_clock_gating(void __iomem *reg)
{
	writel(REG_MFG_ALL, reg + REG_MFG_CG_SET);
}

static void mtk_mfg_clr_clock_gating(void __iomem *reg)
{
	writel(REG_MFG_ALL, reg + REG_MFG_CG_CLR);
}

static int mtk_mfg_prepare_clock(struct mtk_mfg *mfg)
{
	int i;
	int ret;

	for (i = 0; i < MAX_TOP_MFG_CLK; i++) {
		ret = clk_prepare(mfg->top_clk[i]);
		if (ret)
			goto unwind;
	}

	return 0;
unwind:
	while (i--)
		clk_unprepare(mfg->top_clk[i]);

	return ret;
}

static void mtk_mfg_unprepare_clock(struct mtk_mfg *mfg)
{
	int i;

	for (i = MAX_TOP_MFG_CLK - 1; i >= 0; i--)
		clk_unprepare(mfg->top_clk[i]);
}

static int mtk_mfg_enable_clock(struct mtk_mfg *mfg)
{
	int i;
	int ret;

	pm_runtime_get_sync(mfg->dev);
	for (i = 0; i < MAX_TOP_MFG_CLK; i++) {
		ret = clk_enable(mfg->top_clk[i]);
		if (ret)
			goto unwind;
	}
	mtk_mfg_clr_clock_gating(mfg->reg_base);

	return 0;
unwind:
	while (i--)
		clk_disable(mfg->top_clk[i]);

	return ret;
}

static void mtk_mfg_disable_clock(struct mtk_mfg *mfg)
{
	int i;

	mtk_mfg_set_clock_gating(mfg->reg_base);
	for (i = MAX_TOP_MFG_CLK - 1; i >= 0; i--)
		clk_disable(mfg->top_clk[i]);
	pm_runtime_put_sync(mfg->dev);
}

static void mtk_mfg_enable_hw_apm(struct mtk_mfg *mfg)
{
	writel(0x003c3d4d, mfg->reg_base + 0x24);
	writel(0x4d45440b, mfg->reg_base + 0x28);
	writel(0x7a710184, mfg->reg_base + 0xe0);
	writel(0x835f6856, mfg->reg_base + 0xe4);
	writel(0x002b0234, mfg->reg_base + 0xe8);
	writel(0x80000000, mfg->reg_base + 0xec);
	writel(0x08000000, mfg->reg_base + 0xa0);
}

static void mtk_mfg_disable_hw_apm(struct mtk_mfg *mfg)
{
	writel(0x00, mfg->reg_base + 0x24);
	writel(0x00, mfg->reg_base + 0x28);
	writel(0x00, mfg->reg_base + 0xe0);
	writel(0x00, mfg->reg_base + 0xe4);
	writel(0x00, mfg->reg_base + 0xe8);
	writel(0x00, mfg->reg_base + 0xec);
	writel(0x00, mfg->reg_base + 0xa0);
}

int mtk_mfg_enable(struct mtk_mfg *mfg)
{
	int ret;

	ret = mtk_mfg_enable_clock(mfg);
	if (ret)
		return ret;

	mtk_mfg_enable_hw_apm(mfg);

	return 0;
}

void mtk_mfg_disable(struct mtk_mfg *mfg)
{
	mtk_mfg_disable_hw_apm(mfg);
	mtk_mfg_disable_clock(mfg);
}

int mtk_mfg_freq_set(struct mtk_mfg *mfg, unsigned long freq)
{
	int ret;

	ret = clk_set_rate(mfg->mmpll, freq);
	if (ret) {
		dev_err(mfg->dev, "Set freq to %lu Hz failed, %d\n",
			freq, ret);
		return ret;
	}

	dev_dbg(mfg->dev, "Freq set to %lu Hz\n", freq);

	return 0;
}

int mtk_mfg_volt_set(struct mtk_mfg *mfg, int volt)
{
	int ret;

	ret = regulator_set_voltage(mfg->vgpu, volt, volt);
	if (ret != 0) {
		dev_err(mfg->dev, "Set voltage to %u uV failed, %d\n",
			volt, ret);
		return ret;
	}

	dev_dbg(mfg->dev, "Voltage set to %d uV\n", volt);

	return 0;
}

static int mtk_mfg_bind(struct device *dev, struct device *master,
			void *data)
{
	struct mtk_mfg *mfg = dev_get_drvdata(dev);
	int ret;


	ret = of_init_opp_table(dev);
	if (ret) {
		dev_err(dev, "%s:%d => %d\n", __func__, __LINE__, ret);
		return ret;
	}

	ret = mtk_mfg_prepare_clock(mfg);
	if (ret) {
		dev_err(dev, "%s:%d => %d\n", __func__, __LINE__, ret);
		goto err_free_opp_table;
	}

	mtk_mfg_enable(mfg);

	ret = regulator_enable(mfg->vgpu);
	if (ret) {
		dev_err(dev, "%s:%d => %d\n", __func__, __LINE__, ret);
		goto err_unprepare_clk;
	}

	pm_runtime_enable(dev);

	return 0;
err_unprepare_clk:
	mtk_mfg_unprepare_clock(mfg);
err_free_opp_table:
	of_free_opp_table(dev);

	return ret;
}

static void mtk_mfg_unbind(struct device *dev, struct device *master,
			   void *data)
{
	struct mtk_mfg *mfg = dev_get_drvdata(dev);

	pm_runtime_disable(dev);
	regulator_disable(mfg->vgpu);

	mtk_mfg_disable(mfg);

	mtk_mfg_unprepare_clock(mfg);
	of_free_opp_table(dev);
}

static const struct component_ops mtk_mfg_component_ops = {
	.bind = mtk_mfg_bind,
	.unbind = mtk_mfg_unbind,
};

int mtk_mfg_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct mtk_mfg *mfg;
	struct resource *res;
	int i, err;

	mfg = devm_kzalloc(dev, sizeof(*mfg), GFP_KERNEL);
	if (!mfg)
		return -ENOMEM;
	mfg->dev = dev;

	mfg->top_clk = devm_kcalloc(dev, MAX_TOP_MFG_CLK, sizeof(struct clk *),
				    GFP_KERNEL);
	if (!mfg->top_clk)
		return -ENOMEM;

	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	mfg->reg_base = devm_ioremap_resource(dev, res);
	if (IS_ERR(mfg->reg_base))
		return PTR_ERR(mfg->reg_base);

	mfg->mmpll = devm_clk_get(dev, "mmpll_clk");
	if (IS_ERR(mfg->mmpll))
		return PTR_ERR(mfg->mmpll);

	for (i = 0; i < MAX_TOP_MFG_CLK; i++) {
		mfg->top_clk[i] = devm_clk_get(dev, top_mfg_clk_name[i]);
		if (IS_ERR(mfg->top_clk[i]))
			return PTR_ERR(mfg->top_clk[i]);
	}

	mfg->vgpu = devm_regulator_get(dev, "mfgsys-power");
	if (IS_ERR(mfg->vgpu)) {
		dev_info(dev, "%s devm_regulator_get: %ld\n", __func__,
			 PTR_ERR(mfg->vgpu));
		return PTR_ERR(mfg->vgpu);
	}

	mutex_init(&mfg->set_power_state);

	platform_set_drvdata(pdev, mfg);

	err = component_add(dev, &mtk_mfg_component_ops);
	if (err)
		dev_err(dev, "Failed to add component: %d\n", err);

	return err;
}

static int mtk_mfg_remove(struct platform_device *pdev)
{
	component_del(&pdev->dev, &mtk_mfg_component_ops);

	return 0;
}

static const struct of_device_id mtk_mfg_dt_match[] = {
	{ .compatible = "mediatek,mt8173-mfgsys", },
	{},
};
MODULE_DEVICE_TABLE(of, mtk_mfg_dt_match);

struct platform_driver mtk_mfg_driver = {
	.probe          = mtk_mfg_probe,
	.remove         = mtk_mfg_remove,
	.driver         = {
		.name   = "mediatek-mfg",
		.owner  = THIS_MODULE,
		.of_match_table = mtk_mfg_dt_match,
	},
};

module_platform_driver(mtk_mfg_driver);
