// SPDX-License-Identifier: GPL-2.0
/**
 * dwc3-of-simple.c - OF glue layer for simple integrations
 *
 * Copyright (c) 2015 Texas Instruments Incorporated - http://www.ti.com
 *
 * Author: Felipe Balbi <balbi@ti.com>
 *
 * This is a combination of the old dwc3-qcom.c by Ivan T. Ivanov
 * <iivanov@mm-sol.com> and the original patch adding support for Xilinx' SoC
 * by Subbaraya Sundeep Bhatta <subbaraya.sundeep.bhatta@xilinx.com>
 */

#include <linux/extcon.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/platform_device.h>
#include <linux/dma-mapping.h>
#include <linux/clk.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include <linux/pm_runtime.h>
#include <linux/reset.h>

struct dwc3_of_simple {
	struct device		*dev;
	struct clk_bulk_data	*clks;
	int			num_clocks;
	struct reset_control	*resets;
	bool			pulse_resets;
	bool			need_reset;
	struct extcon_dev	*edev;
	struct notifier_block	nb;
	struct work_struct	work;
	/* Denotes whether child devices have been populated. */
	bool			populated;
	bool			suspended;
};

static int dwc3_of_populate(struct dwc3_of_simple *simple)
{
	struct device *dev = simple->dev;
	struct device_node *np = dev->of_node;
	int ret;

	ret = of_platform_populate(np, NULL, NULL, dev);
	if (ret) {
		dev_err(dev, "failed to populate dwc3 core\n");
		return ret;
	}
	simple->populated = true;
	return 0;
}

static void dwc3_of_depopulate(struct dwc3_of_simple *simple)
{
	if (simple->populated) {
		of_platform_depopulate(simple->dev);
		simple->populated = false;
	}
}


static void dwc3_work(struct work_struct *work)
{
	struct dwc3_of_simple *simple = container_of(work,
					struct dwc3_of_simple, work);
	struct extcon_dev *edev = simple->edev;
	int err;

	if (extcon_get_state(edev, EXTCON_USB_HOST) > 0) {
		if (simple->populated)
			return;

		err = dwc3_of_populate(simple);
		if (err)
			dev_err(simple->dev,
				"Failed to connect USB devices: %d\n", err);
	} else {
		if (!simple->populated)
			return;

		dwc3_of_depopulate(simple);
	}
}

static int dwc3_host_notifier(struct notifier_block *nb,
			      unsigned long event, void *ptr)
{
	struct dwc3_of_simple *simple = container_of(nb, struct dwc3_of_simple,
						nb);

	if (!simple->suspended)
		schedule_work(&simple->work);

	return NOTIFY_OK;
}


static int dwc3_extcon_register(struct dwc3_of_simple *simple)
{
	struct device		*dev = simple->dev;
	struct extcon_dev	*edev;
	int			ret;

	edev = extcon_get_edev_by_phandle(dev, 0);
	if (IS_ERR(edev)) {
		/* The extcon property is optional. */
		if (PTR_ERR(edev) == -ENODEV)
			return 0;
		if (PTR_ERR(edev) != -EPROBE_DEFER)
			dev_err(dev, "Couldn't get extcon device.\n");
		return PTR_ERR(edev);
	}

	INIT_WORK(&simple->work, dwc3_work);

	simple->nb.notifier_call = dwc3_host_notifier;
	ret = devm_extcon_register_notifier(dev, edev, EXTCON_USB_HOST,
					&simple->nb);
	if (ret < 0) {
		dev_err(dev, "Failed to register notifier.\n");
		return ret;
	}

	simple->edev = edev;

	return 0;
}

static void dwc3_extcon_unregister(struct dwc3_of_simple *simple)
{
	if (!simple->edev)
		return;

	/*
	 * We explicitly unregister the notifier to prevent races with
	 * the of_depopulate() call in remove().
	 */
	devm_extcon_unregister_notifier(simple->dev, simple->edev,
					EXTCON_USB_HOST, &simple->nb);
	cancel_work_sync(&simple->work);
}

static int dwc3_of_simple_probe(struct platform_device *pdev)
{
	struct dwc3_of_simple	*simple;
	struct device		*dev = &pdev->dev;
	struct device_node	*np = dev->of_node;

	int			ret;
	bool			shared_resets = false;

	simple = devm_kzalloc(dev, sizeof(*simple), GFP_KERNEL);
	if (!simple)
		return -ENOMEM;

	platform_set_drvdata(pdev, simple);
	simple->dev = dev;

	/*
	 * Some controllers need to toggle the usb3-otg reset before trying to
	 * initialize the PHY, otherwise the PHY times out.
	 */
	if (of_device_is_compatible(np, "rockchip,rk3399-dwc3"))
		simple->need_reset = true;

	if (of_device_is_compatible(np, "amlogic,meson-axg-dwc3") ||
	    of_device_is_compatible(np, "amlogic,meson-gxl-dwc3")) {
		shared_resets = true;
		simple->pulse_resets = true;
	}

	simple->resets = of_reset_control_array_get(np, shared_resets, true,
						    true);
	if (IS_ERR(simple->resets)) {
		ret = PTR_ERR(simple->resets);
		dev_err(dev, "failed to get device resets, err=%d\n", ret);
		return ret;
	}

	if (simple->pulse_resets) {
		ret = reset_control_reset(simple->resets);
		if (ret)
			goto err_resetc_put;
	} else {
		ret = reset_control_deassert(simple->resets);
		if (ret)
			goto err_resetc_put;
	}

	ret = clk_bulk_get_all(simple->dev, &simple->clks);
	if (ret < 0)
		goto err_resetc_assert;

	simple->num_clocks = ret;
	ret = clk_bulk_prepare_enable(simple->num_clocks, simple->clks);
	if (ret)
		goto err_resetc_assert;

	ret = dwc3_extcon_register(simple);
	if (ret < 0) {
		dev_warn(dev, "No extcon device found: %d.\n", ret);
		goto err_clk_put;
	}

	if (!simple->edev) {
		ret = dwc3_of_populate(simple);
		if (ret)
			goto err_clk_put;
	} else {
		/*
		 * Populate through worker to avoid race conditions against
		 * action scheduled through notifier.
		 */
		if (extcon_get_state(simple->edev, EXTCON_USB_HOST) > 0)
			schedule_work(&simple->work);
	}

	pm_runtime_set_active(dev);
	pm_runtime_enable(dev);
	pm_runtime_get_sync(dev);

	return 0;

err_clk_put:
	clk_bulk_disable_unprepare(simple->num_clocks, simple->clks);
	clk_bulk_put_all(simple->num_clocks, simple->clks);

err_resetc_assert:
	if (!simple->pulse_resets)
		reset_control_assert(simple->resets);

err_resetc_put:
	reset_control_put(simple->resets);
	return ret;
}

static int dwc3_of_simple_remove(struct platform_device *pdev)
{
	struct dwc3_of_simple	*simple = platform_get_drvdata(pdev);
	struct device		*dev = &pdev->dev;

	dwc3_extcon_unregister(simple);
	dwc3_of_depopulate(simple);

	clk_bulk_disable_unprepare(simple->num_clocks, simple->clks);
	clk_bulk_put_all(simple->num_clocks, simple->clks);
	simple->num_clocks = 0;

	if (!simple->pulse_resets)
		reset_control_assert(simple->resets);

	reset_control_put(simple->resets);

	pm_runtime_disable(dev);
	pm_runtime_put_noidle(dev);
	pm_runtime_set_suspended(dev);

	return 0;
}

static int __maybe_unused dwc3_of_simple_runtime_suspend(struct device *dev)
{
	struct dwc3_of_simple	*simple = dev_get_drvdata(dev);

	clk_bulk_disable(simple->num_clocks, simple->clks);

	return 0;
}

static int __maybe_unused dwc3_of_simple_runtime_resume(struct device *dev)
{
	struct dwc3_of_simple	*simple = dev_get_drvdata(dev);

	return clk_bulk_enable(simple->num_clocks, simple->clks);
}

static int __maybe_unused dwc3_of_simple_suspend(struct device *dev)
{
	struct dwc3_of_simple *simple = dev_get_drvdata(dev);

	simple->suspended = true;
	cancel_work_sync(&simple->work);

	if (simple->need_reset)
		reset_control_assert(simple->resets);

	return 0;
}

static int __maybe_unused dwc3_of_simple_resume(struct device *dev)
{
	struct dwc3_of_simple *simple = dev_get_drvdata(dev);

	if (simple->need_reset)
		reset_control_deassert(simple->resets);

	simple->suspended = false;

	if (simple->edev)
		schedule_work(&simple->work);

	return 0;
}

static const struct dev_pm_ops dwc3_of_simple_dev_pm_ops = {
	SET_SYSTEM_SLEEP_PM_OPS(dwc3_of_simple_suspend, dwc3_of_simple_resume)
	SET_RUNTIME_PM_OPS(dwc3_of_simple_runtime_suspend,
			dwc3_of_simple_runtime_resume, NULL)
};

static const struct of_device_id of_dwc3_simple_match[] = {
	{ .compatible = "rockchip,rk3399-dwc3" },
	{ .compatible = "xlnx,zynqmp-dwc3" },
	{ .compatible = "cavium,octeon-7130-usb-uctl" },
	{ .compatible = "sprd,sc9860-dwc3" },
	{ .compatible = "amlogic,meson-axg-dwc3" },
	{ .compatible = "amlogic,meson-gxl-dwc3" },
	{ .compatible = "allwinner,sun50i-h6-dwc3" },
	{ /* Sentinel */ }
};
MODULE_DEVICE_TABLE(of, of_dwc3_simple_match);

static struct platform_driver dwc3_of_simple_driver = {
	.probe		= dwc3_of_simple_probe,
	.remove		= dwc3_of_simple_remove,
	.driver		= {
		.name	= "dwc3-of-simple",
		.of_match_table = of_dwc3_simple_match,
		.pm	= &dwc3_of_simple_dev_pm_ops,
	},
};

module_platform_driver(dwc3_of_simple_driver);
MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("DesignWare USB3 OF Simple Glue Layer");
MODULE_AUTHOR("Felipe Balbi <balbi@ti.com>");
