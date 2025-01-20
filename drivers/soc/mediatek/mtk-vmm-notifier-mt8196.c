// SPDX-License-Identifier: (GPL-2.0 OR MIT)
/*
 * Copyright (c) 2025 MediaTek Inc.
 * Author: Yunfei Dong <yunfei.dong@mediatek.com>
 */

#include "mtk-vmm-subsys.h"

static int mtk_vmm_main_probe(struct platform_device *pdev)
{
	struct mtk_vmm_main_dev *main_dev;
	int ret;

	main_dev = devm_kzalloc(&pdev->dev, sizeof(*main_dev), GFP_KERNEL);
	if (!main_dev)
		return -ENOMEM;

	main_dev->plat_dev = pdev;

	mutex_init(&main_dev->ctrl_mutex);
	platform_set_drvdata(pdev, main_dev);

	main_dev->hwccf_regmap =
		syscon_regmap_lookup_by_phandle(pdev->dev.of_node, "mm-hw-ccf-regmap");
	if (PTR_ERR(main_dev->hwccf_regmap) == -ENODEV) {
		dev_err(&pdev->dev, "hwccf regmap is null\n");
		return -ENODEV;
	} else if (IS_ERR(main_dev->hwccf_regmap)) {
		dev_err(&pdev->dev, "cannot find hwccf controller.\n");
		return PTR_ERR(main_dev->hwccf_regmap);
	}

	main_dev->regulator =
		platform_device_register_data(&pdev->dev, "mtk-vmm-subsys-regulator", -1, NULL, 0);
	if (IS_ERR(main_dev->regulator)) {
		dev_err(&pdev->dev, "Failed create regulator device\n");
		return PTR_ERR(main_dev->regulator);
	}

	ret = of_platform_populate(pdev->dev.of_node, NULL, NULL, &pdev->dev);
	if (ret) {
		dev_err(&pdev->dev, "main device of_platform_populate failed.");
		return ret;
	}

	return 0;
}

static const struct of_device_id of_vmm_main_match_tbl[] = {
	{
		.compatible = "mediatek,mt8196-vmm",
	},
	{}
};
MODULE_DEVICE_TABLE(of, of_vmm_main_match_tbl);

static struct platform_driver mtk_vmm_main_drv = {
	.probe = mtk_vmm_main_probe,
	.driver = {
		.name = "mtk-vmm-main",
		.of_match_table = of_vmm_main_match_tbl,
	},
};
module_platform_driver(mtk_vmm_main_drv);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Mediatek vmm main driver");
