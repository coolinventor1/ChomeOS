// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2024 MediaTek Inc.
 */

#include <linux/of_device.h>
#include <linux/platform_device.h>
#include "mtk_apu_top.h"

static const struct apupwr_plat_data *pwr_data;

static int mtk_apu_top_probe(struct platform_device *pdev)
{
	pwr_data = of_device_get_match_data(&pdev->dev);

	if (!pwr_data) {
		pr_err("%s: no match data found!\n", __func__);
		return -ENODEV;
	}

	return pwr_data->plat_aputop_pb(pdev);
}

static int mtk_apu_top_remove(struct platform_device *pdev)
{
	if (pwr_data)
		pwr_data->plat_aputop_rm(pdev);
	return 0;
}

static const struct of_device_id of_match_mtk_apu_top[] = {
	{ .compatible = "mt8196,apu_top_3", .data = &mt8196_plat_data},
	{},
};

static struct platform_driver mtk_apu_top_drv = {
	.probe = mtk_apu_top_probe,
	.remove = mtk_apu_top_remove,
	.driver = {
		.name = "apu_top_3",
		.of_match_table = of_match_mtk_apu_top,
	},
};

MODULE_IMPORT_NS(MTK_APU_MAILBOX);
MODULE_IMPORT_NS(MTK_APU_PWR_IPI_TX);

module_platform_driver(mtk_apu_top_drv);
MODULE_DESCRIPTION("MediaTek APU Power Driver");
MODULE_LICENSE("GPL");
