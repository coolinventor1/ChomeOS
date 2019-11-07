// SPDX-License-Identifier: GPL-2.0
//
// Copyright (c) 2019 MediaTek Inc.

#include <linux/err.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/of_device.h>
#include <linux/platform_device.h>
#include <linux/regulator/consumer.h>
#include <linux/slab.h>

static struct regulator *buck;

static const struct of_device_id efuse_of_match[] = {
	{ .compatible = "mtk-efuse" },
	{ }
};

MODULE_DEVICE_TABLE(of, efuse_of_match);

static int efuse_probe(struct platform_device *pdev)
{
	int ret = -EINVAL;

	pr_notice("[%s]\n", __func__);

	buck = regulator_get(&pdev->dev, "vefuse");
	if (IS_ERR(buck)) {
		pr_notice("%s: cannot get regulator \"vefuse-supply\"\n", __func__);
		return IS_ERR(buck);
	}

	ret = regulator_enable(buck);
	if (ret)
		pr_notice("%s: fail to enable %s power: %d\n", __func__, ret);

	return 0;
}

static int efuse_remove(struct platform_device *pdev)
{
	int ret = -EINVAL;

	ret = regulator_disable(buck);
	if (ret)
		pr_notice("%s: fail to disable vefuse power: %d\n", __func__, ret);

	return 0;
}

static void efuse_shutdown(struct platform_device *pdev)
{
	int ret = -EINVAL;

	ret = regulator_disable(buck);
	if (ret)
		pr_notice("%s: fail to disable vefuse power: %d\n", __func__, ret);
}

static struct platform_driver efuse_driver = {
	.driver		= {
		.name		= "mtk-efuse",
		.of_match_table	= of_match_ptr(efuse_of_match),
	},
	.probe		= efuse_probe,
	.remove		= efuse_remove,
	.shutdown	= efuse_shutdown,
};

static int __init efuse_init(void)
{
	int ret;

	ret = platform_driver_register(&efuse_driver);
	if (ret) {
		pr_err("[%s] platform driver register failed: %d\n", __func__, ret);
		return ret;
	}

	return 0;
}

late_initcall_sync(efuse_init);
