// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2020, Google Inc.
 */

#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_device.h>
#include <linux/platform_device.h>
#include <linux/string.h>
#include <linux/sys_soc.h>

struct mtk_socinfo {
	struct soc_device *soc_dev;
	struct soc_device_attribute attr;
};

static int mtk_socinfo_probe(struct platform_device *pdev)
{
	struct mtk_socinfo *info;

	info = devm_kzalloc(&pdev->dev, sizeof(*info), GFP_KERNEL);
	if (!info)
		return -ENOMEM;
	info->attr.soc_id = of_device_get_match_data(&pdev->dev);
	info->soc_dev = soc_device_register(&info->attr);
	if (IS_ERR(info->soc_dev))
		return PTR_ERR(info->soc_dev);
	platform_set_drvdata(pdev, info->soc_dev);
	return 0;
}

static int mtk_socinfo_remove(struct platform_device *pdev)
{
	struct mtk_socinfo *info = platform_get_drvdata(pdev);

	soc_device_unregister(info->soc_dev);
	return 0;
}

static const struct of_device_id mtk_socinfo_dt_match[] = {
	{ .compatible = "mediatek,mt8173",
	  .data = "mt8173"},
	{ .compatible = "mediatek,mt8183",
	  .data = "mt8183"},
	{ }
};

static struct platform_driver mtk_socinfo_driver = {
	.probe = mtk_socinfo_probe,
	.remove = mtk_socinfo_remove,
	.driver  = {
		.name = "mtk-socinfo",
		.of_match_table = mtk_socinfo_dt_match,
	},
};

module_platform_driver(mtk_socinfo_driver);
