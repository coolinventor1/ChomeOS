// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2021 MediaTek Inc.
 */

#include <linux/err.h>
#include <linux/init.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/pm_runtime.h>
#include <linux/regulator/consumer.h>

struct apu_power_device {
	struct device *dev;
	struct regulator *vvpu_reg_id;
	struct regulator *vmdla_reg_id;
	struct regulator *vcore_reg_id;
	struct regulator *vsram_reg_id;
};

static struct platform_device *g_pdev;
struct apu_power_device *g_apu_pwr;
static int drv_param;

static void _dump_voltage(struct apu_power_device *apusys_power);

static int set_drv_param(const char *buf, const struct kernel_param *kp)
{
	int err = 0;
	int param = 0;

	err = kstrtoint(buf, 10, &param);
	if (err)
		return -EINVAL;

	switch (param){
	case 0:
		pr_info("%s call rpm put sync ++\n", __func__);
		pm_runtime_put_sync(g_apu_pwr->dev);
		dev_err(g_apu_pwr->dev, "%s call rpm put sync --\n", __func__);
		break;
	case 1:
		pr_info("%s call rpm get sync ++\n", __func__);
		pm_runtime_get_sync(g_apu_pwr->dev);
		dev_err(g_apu_pwr->dev, "%s call rpm get sync --\n", __func__);
		break;
	case 2:
		/* _dump_voltage */
		_dump_voltage(g_apu_pwr);
		break;
	default:
		dev_err(g_apu_pwr->dev, "not supported cmd");
		break;
	}

	return 0;
}

static int get_drv_param(char *buf, const struct kernel_param *kp)
{
	return snprintf(buf, 64, "drv_param:%d\n", drv_param);
}

static struct kernel_param_ops drv_param_ops = {
	.set = set_drv_param,
	.get = get_drv_param,
};

__MODULE_PARM_TYPE(drv_param, "int");
module_param_cb(drv_param, &drv_param_ops, &drv_param, 0644);
MODULE_PARM_DESC(drv_param, "apusys power param");

static int _prepare_regulator(struct device *dev)
{
	struct apu_power_device *apu_pwr = dev_get_drvdata(dev);
	int ret = 0;
	apu_pwr->vvpu_reg_id = devm_regulator_get(dev, "vvpu");
	if (IS_ERR(apu_pwr->vvpu_reg_id)) {
		ret = PTR_ERR(apu_pwr->vvpu_reg_id );
		if (ret != -EPROBE_DEFER)
			dev_err(dev, "Failed to get vvpu regulator");

		return ret;
	}

	apu_pwr->vmdla_reg_id = devm_regulator_get(dev, "vmdla");
	if (IS_ERR(apu_pwr->vmdla_reg_id)) {
		ret = PTR_ERR(apu_pwr->vmdla_reg_id );
		if (ret != -EPROBE_DEFER)
			dev_err(dev, "Failed to get vmdla regulator");

		return ret;
	}

	apu_pwr->vcore_reg_id = devm_regulator_get(dev, "vcore");
	if (IS_ERR(apu_pwr->vcore_reg_id)) {
		ret = PTR_ERR(apu_pwr->vcore_reg_id );
		if (ret != -EPROBE_DEFER)
			dev_err(dev, "Failed to get vcore regulator");

		return ret;
	}

	apu_pwr->vsram_reg_id = devm_regulator_get(dev, "vsram");
	if (IS_ERR(apu_pwr->vsram_reg_id)) {
		ret = PTR_ERR(apu_pwr->vsram_reg_id );
		if (ret != -EPROBE_DEFER)
			dev_err(dev, "Failed to get vsram_apu regulator");

		return ret;
	}

	return ret;
}

static void _dump_voltage(struct apu_power_device *apu_pwr)
{
	unsigned int vvpu = 0;
	unsigned int vmdla = 0;
	unsigned int vcore = 0;
	unsigned int vsram = 0;

	if (apu_pwr->vmdla_reg_id)
		vmdla = regulator_get_voltage(apu_pwr->vmdla_reg_id);

	if (apu_pwr->vvpu_reg_id)
		vvpu = regulator_get_voltage(apu_pwr->vvpu_reg_id);

	if (apu_pwr->vcore_reg_id)
		vcore = regulator_get_voltage(apu_pwr->vcore_reg_id);

	if (apu_pwr->vsram_reg_id)
		vsram = regulator_get_voltage(apu_pwr->vsram_reg_id);

	dev_info(apu_pwr->dev, "vvpu=%d, vmdla=%d, vcore=%d, vsram=%d\n",
					vvpu, vmdla, vcore, vsram);
}

static int apu_pwr_ut_runtime_suspend(struct device *dev)
{
	struct apu_power_device *apu_pwr = dev_get_drvdata(dev);
	int ret = -ENOENT;

	/* disable all subsys regulator */
	if (apu_pwr->vvpu_reg_id) {
		ret = regulator_disable(apu_pwr->vvpu_reg_id);
		if (ret)
			dev_err(apu_pwr->dev, "disable vvpu failed\n");
	}

	if (apu_pwr->vmdla_reg_id) {
		ret = regulator_disable(apu_pwr->vmdla_reg_id);
		if (ret)
			dev_err(apu_pwr->dev, "disable vmdla_reg_id failed\n");
	}

	return 0;
}

static int apu_pwr_ut_runtime_resume(struct device *dev)
{
	struct apu_power_device *apu_pwr = dev_get_drvdata(dev);
	int ret = -ENOENT;

	/* enable all subsys regulator */
	if (apu_pwr->vvpu_reg_id) {
		ret = regulator_enable(apu_pwr->vvpu_reg_id);
		if (ret) {
			dev_err(apu_pwr->dev, "enable vvpu_reg_id failed\n");
			return ret;
		}
	}

	if (apu_pwr->vmdla_reg_id) {
		ret = regulator_enable(apu_pwr->vmdla_reg_id);
		if (ret) {
			dev_err(apu_pwr->dev, "enable vmdla_reg_id failed\n");
			goto err_put_vvpu;
		}
	}

	return 0;

err_put_vvpu:
	regulator_disable(apu_pwr->vvpu_reg_id);
	return ret;
}

static const struct dev_pm_ops apu_pwr_ut_pm_ops = {
	SET_RUNTIME_PM_OPS(apu_pwr_ut_runtime_suspend,
					apu_pwr_ut_runtime_resume, NULL)
};

static int apu_pwr_ut_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct apu_power_device *apu_pwr;
	int ret = 0;

	dev_info(dev, "%s ++\n", __func__);

	apu_pwr = devm_kzalloc(dev, sizeof(struct apu_power_device), GFP_KERNEL);
	if (!apu_pwr)
		return -ENOMEM;

	apu_pwr->dev = &pdev->dev;
	platform_set_drvdata(pdev, apu_pwr);

	_prepare_regulator(dev);
	g_apu_pwr = apu_pwr;

	pm_runtime_enable(dev);

	dev_info(dev, "%s --\n", __func__);

	return 0;
}

static int apu_pwr_ut_remove(struct platform_device *pdev)
{
	pm_runtime_disable(&pdev->dev);

	return 0;
}

static const struct of_device_id apu_pwr_ut_of_match[] = {
	{ .compatible = "mediatek,apupwr-ut" },
	{ /* end of list */},
};
MODULE_DEVICE_TABLE(of, apu_pwr_ut_of_match);

static struct platform_driver apu_power_driver = {
	.probe	= apu_pwr_ut_probe,
	.remove	= apu_pwr_ut_remove,
	.driver = {
		.name = "apupwr-ut",
		.of_match_table = of_match_ptr(apu_pwr_ut_of_match),
		.pm = &apu_pwr_ut_pm_ops,

	},
};

module_platform_driver(apu_power_driver);
MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("apu power driver");
