// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2023 MediaTek Inc.
 */

#include <linux/device.h>
#include <linux/io.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_device.h>
#include <linux/platform_device.h>
#include <linux/pm_runtime.h>
#include <linux/regulator/consumer.h>

#include "apu-pwr.h"

#define VAPU_DEF_VOLT		(750000)
#define VSRAM_CON_SAFE_VOLT	(750000)
#define VSRAM_CON_SAFE_VOLT_H	(800000)
#define VSRAM_DEF_VOLT	((VAPU_DEF_VOLT > VSRAM_CON_SAFE_VOLT) ? \
			 VSRAM_CON_SAFE_VOLT_H : VSRAM_CON_SAFE_VOLT)

static int check_pwr_data(struct apu_power *apupwr)
{
	if (!apupwr->plat_data) {
		dev_err(apupwr->dev, "%s: no platform data\n", __func__);
		return -ENODEV;
	}
	return 0;
}

static int apu_power_regul_init(struct device *dev)
{
	struct regulator *vapu_reg_id, *vsram_reg_id;
	int ret = 0;

	vapu_reg_id = devm_regulator_get_optional(dev, "vapu");
	if (IS_ERR(vapu_reg_id)) {
		ret = PTR_ERR(vapu_reg_id);
		if (ret != -EPROBE_DEFER)
			dev_err(dev, "%s: failed to get vapu regulator\n",
				__func__);
		return ret;
	}

	vsram_reg_id = devm_regulator_get_optional(dev, "vsram");
	if (IS_ERR(vsram_reg_id)) {
		ret = PTR_ERR(vsram_reg_id);
		if (ret != -EPROBE_DEFER)
			dev_err(dev, "%s: failed to get vsram regulator\n",
				__func__);
		return ret;
	}

	pr_info("[Karl] skip default voltage setting\n");
	// /* set vsram/vapu to default voltage */
	// ret = regulator_set_voltage(vsram_reg_id,
	// 		      VSRAM_DEF_VOLT, VSRAM_DEF_VOLT);
	// if (ret != 0)
	// 	dev_err(dev, "%s: failed to set vsram default voltage to %d\n", __func__, VSRAM_DEF_VOLT);

	// ret = regulator_set_voltage(vapu_reg_id,
	// 		      VAPU_DEF_VOLT, VAPU_DEF_VOLT);
	// if (ret != 0)
	// 	dev_err(dev, "%s: failed to set vapu default voltage %d\n", __func__, VAPU_DEF_VOLT);

	pr_info("[Karl] vapu: %d (en: %d), vsram: %d (en: %d)",
		regulator_get_voltage(vapu_reg_id),
		regulator_is_enabled(vapu_reg_id),
		regulator_get_voltage(vsram_reg_id),
		regulator_is_enabled(vsram_reg_id));

	return ret;
}

static int apu_power_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct apu_power *apupwr;
	int ret = 0;

	apupwr = devm_kzalloc(dev, sizeof(struct apu_power), GFP_KERNEL);
	if (!apupwr)
		return -ENOMEM;

	platform_set_drvdata(pdev, apupwr);

	apupwr->dev = dev;
	apupwr->plat_data = device_get_match_data(dev);
	if (check_pwr_data(apupwr))
		return -ENODEV;

	dev_info(dev, "%s: %s probe\n",
		 __func__, apupwr->plat_data->plat_name);

	/* prepare regulators */
	ret = apu_power_regul_init(dev);
	if (ret)
		goto err_exit;

	/* init remote ipi channel */
	ret = apu_power_ipi_init(dev);
	if (ret) {
		dev_err(dev, "failed to rpmsg channel\n");
		goto err_ipi_init;
	}

	pm_runtime_enable(dev);
	return 0;

err_ipi_init:
	apu_power_ipi_exit(dev);
err_exit:
	return ret;
}

static int apu_power_remove(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct apu_power *apupwr = dev_get_drvdata(dev);

	if (check_pwr_data(apupwr))
		return -ENODEV;

	apu_power_ipi_exit(dev);

	return 0;
}

static const struct apupwr_plat_data mt8188_plat_data = {
	.plat_name             = "mt8188_apupwr",
};

static const struct of_device_id apu_power_of_match[] = {
	{ .compatible = "mediatek,mt8188-apu-power", .data = &mt8188_plat_data},
	{ /* end of list */ },
};
MODULE_DEVICE_TABLE(of, apu_power_of_match);

static struct platform_driver apu_power_driver = {
	.probe = apu_power_probe,
	.remove = apu_power_remove,
	.driver = {
		.name = "apusys_power",
		.of_match_table = of_match_ptr(apu_power_of_match),
	},
};

static int __init apu_power_drv_init(void)
{
	platform_driver_register(&apu_power_driver);
	return 0;
}

static void __exit apu_power_drv_exit(void)
{
	platform_driver_unregister(&apu_power_driver);
}

module_init(apu_power_drv_init);
module_exit(apu_power_drv_exit);
MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("apu power driver");
