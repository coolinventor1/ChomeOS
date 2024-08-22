// SPDX-License-Identifier: GPL-2.0
/*
 * Reset driver for MediaTek SMI module
 *
 * Copyright (C) 2024 MediaTek Inc.
 */

#include <linux/io.h>
#include <linux/mfd/syscon.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/platform_device.h>
#include <linux/reset-controller.h>

#include <dt-bindings/reset/mt8188-resets.h>

#define to_mtk_smi_reset_data(_rcdev)	\
	container_of(_rcdev, struct mtk_smi_reset_data, rcdev)

static const unsigned int rst_signal_mt8188[] = {
	[MT8188_SMI_RST_LARB10]		= BIT(0),
	[MT8188_SMI_RST_LARB11A]	= BIT(0),
	[MT8188_SMI_RST_LARB11C]	= BIT(0),
	[MT8188_SMI_RST_LARB12]		= BIT(8),
	[MT8188_SMI_RST_LARB11B]	= BIT(0),
	[MT8188_SMI_RST_LARB15]		= BIT(0),
	[MT8188_SMI_RST_LARB16B]	= BIT(4),
	[MT8188_SMI_RST_LARB17B]	= BIT(4),
	[MT8188_SMI_RST_LARB16A]	= BIT(4),
	[MT8188_SMI_RST_LARB17A]	= BIT(4),
};

struct mtk_smi_larb_plat {
	const unsigned int	*reset_signal;
	const unsigned int	larb_reset_nr;
};

struct mtk_smi_reset_data {
	const struct mtk_smi_larb_plat	*larb_plat;
	struct reset_controller_dev	rcdev;
	void __iomem			*base;
};

static const struct mtk_smi_larb_plat mtk_smi_larb_mt8188 = {
	.reset_signal = rst_signal_mt8188,
	.larb_reset_nr = ARRAY_SIZE(rst_signal_mt8188),
};

static int mtk_smi_larb_reset_assert(struct reset_controller_dev *rcdev, unsigned long id)
{
	struct mtk_smi_reset_data *data = to_mtk_smi_reset_data(rcdev);
	const struct mtk_smi_larb_plat *larb_plat = data->larb_plat;
	void __iomem *base = data->base;
	unsigned int val;

	val = readl(base);
	pr_info("%s %d val:0x%x reset_signal:0x%x base:0x%p id:%lu\n",
		 __func__, __LINE__, val, larb_plat->reset_signal[id], base, id);
	val |= larb_plat->reset_signal[id];
	writel(val, base);
	pr_info("%s %d val:%x id:%lu\n", __func__, __LINE__, val, id);

	return 0;
}

static int mtk_smi_larb_reset_deassert(struct reset_controller_dev *rcdev, unsigned long id)
{
	struct mtk_smi_reset_data *data = to_mtk_smi_reset_data(rcdev);
	const struct mtk_smi_larb_plat *larb_plat = data->larb_plat;
	void __iomem *base = data->base;
	unsigned int val;

	val = readl(base);
	pr_info("%s %d val:0x%x reset_signal:0x%x base:0x%p id:%lu\n",
		 __func__, __LINE__, val, larb_plat->reset_signal[id], base, id);
	val &= ~(larb_plat->reset_signal[id]);
	writel(val, base);
	pr_info("%s %d val:%x id:%lu\n", __func__, __LINE__, val, id);

	return 0;
}

static int mtk_smi_larb_reset(struct reset_controller_dev *rcdev, unsigned long id)
{
	mtk_smi_larb_reset_assert(rcdev, id);

	return mtk_smi_larb_reset_deassert(rcdev, id);
}

static const struct reset_control_ops mtk_smi_reset_ops = {
	.reset		= mtk_smi_larb_reset,
	.assert		= mtk_smi_larb_reset_assert,
	.deassert	= mtk_smi_larb_reset_deassert,
};

static int mtk_smi_reset_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	const struct mtk_smi_larb_plat *larb_plat = of_device_get_match_data(dev);
	struct device_node *np = dev->of_node;
	struct mtk_smi_reset_data *data;
	struct resource *res;
	void __iomem *base;

	dev_info(dev, "%s %d\n", __func__, __LINE__);
	data = devm_kzalloc(dev, sizeof(*data), GFP_KERNEL);
	if (!data)
		return -ENOMEM;

	base = devm_platform_get_and_ioremap_resource(pdev, 0, &res);
	if (IS_ERR(base))
		return -ENOMEM;

	data->larb_plat = larb_plat;
	data->base = base;
	data->rcdev.owner = THIS_MODULE;
	data->rcdev.ops = &mtk_smi_reset_ops;
	data->rcdev.of_node = np;
	data->rcdev.nr_resets = larb_plat->larb_reset_nr;
	data->rcdev.dev = dev;
	platform_set_drvdata(pdev, data);
	dev_info(dev, "%s %d res-start:0x%llx\n", __func__, __LINE__, (unsigned long long)res->start);

	return devm_reset_controller_register(dev, &data->rcdev);
}

static const struct of_device_id mtk_smi_larb_reset_of_match[] = {
	{ .compatible = "mediatek,mt8188-smi-reset", .data = &mtk_smi_larb_mt8188 },
	{ },
};
MODULE_DEVICE_TABLE(of, mtk_smi_larb_reset_of_match);

static struct platform_driver mtk_smi_reset_driver = {
	.probe = mtk_smi_reset_probe,
	.driver = {
		.name = "mediatek-smi-reset",
		.of_match_table = mtk_smi_larb_reset_of_match,
	},
};
module_platform_driver(mtk_smi_reset_driver);

MODULE_AUTHOR("Friday.Yang@mediatek.com");
MODULE_DESCRIPTION("MediaTek SMI Reset Driver");
MODULE_LICENSE("GPL");
