/*
 * (C) COPYRIGHT 2016 ARM Limited. All rights reserved.
 *
 * This program is free software and is provided to you under the terms of the
 * GNU General Public License version 2 as published by the Free Software
 * Foundation, and any use by you of this program is subject to the terms
 * of such GNU licence.
 */

#include <mali_kbase.h>
#include <mali_kbase_defs.h>
#include <mali_kbase_config.h>

#include <linux/pm_runtime.h>
#include <linux/suspend.h>

#include "mali_kbase_rk.h"

static int rk_pm_enable_regulator(struct kbase_device *kbdev);
static void rk_pm_disable_regulator(struct kbase_device *kbdev);
static int rk_pm_enable_clk(struct kbase_device *kbdev);
static void rk_pm_disable_clk(struct kbase_device *kbdev);

static int kbase_platform_rk_init(struct kbase_device *kbdev)
{
	struct rk_context *platform;

	platform = kzalloc(sizeof(*platform), GFP_KERNEL);
	if (!platform)
		return -ENOMEM;

	platform->is_powered = false;

	kbdev->platform_context = (void *)platform;

	return 0;
}

static void kbase_platform_rk_term(struct kbase_device *kbdev)
{
}

struct kbase_platform_funcs_conf platform_funcs = {
	.platform_init_func = &kbase_platform_rk_init,
	.platform_term_func = &kbase_platform_rk_term,
};

static int rk_pm_callback_runtime_on(struct kbase_device *kbdev)
{
	return 0;
}

static void rk_pm_callback_runtime_off(struct kbase_device *kbdev)
{
}

static int rk_pm_callback_power_on(struct kbase_device *kbdev)
{
	int ret = 1; /* Assume GPU has been powered off */
	int err = 0;
	struct rk_context *platform;

	platform = (struct rk_context *)kbdev->platform_context;
	if (platform->is_powered) {
		dev_warn(kbdev->dev, "mali_device is already powered\n");
		return 0;
	}

	dev_dbg(kbdev->dev,"powering on.");

	/* we must enable vdd_gpu before pd_gpu_in_chip. */
	err = rk_pm_enable_regulator(kbdev);
	if (err) {
		dev_err(kbdev->dev, "fail to enable regulator, err=%d\n", err);
		return err;
	}

	if (pm_runtime_enabled(kbdev->dev)) {
		err = pm_runtime_get_sync(kbdev->dev);
		if (err < 0) {
			dev_err(kbdev->dev,
				"failed to runtime resume device: %d\n", err);
			return err;
		} else if (err == 1) { /* runtime_pm_status is still active */
			dev_dbg(kbdev->dev,
				"re-init, chip hasn't been powered off\n");
			ret = 0;
		}
	}

	err = rk_pm_enable_clk(kbdev); /* clk is not relative to pd */
	if (err) {
		dev_err(kbdev->dev, "failed to enable clk: %d\n", err);
		return err;
	}

	platform->is_powered = true;
	KBASE_TIMELINE_GPU_POWER(kbdev, 1);

	return ret;
}

static void rk_pm_callback_power_off(struct kbase_device *kbdev)
{
	struct rk_context *platform =
		(struct rk_context *)kbdev->platform_context;

	if (!platform->is_powered) {
		dev_warn(kbdev->dev, "mali_dev is already powered off\n");
		return;
	}

	dev_dbg(kbdev->dev, "powering off\n");

	platform->is_powered = false;
	KBASE_TIMELINE_GPU_POWER(kbdev, 0);

	rk_pm_disable_clk(kbdev);

	if (pm_runtime_enabled(kbdev->dev)) {
		pm_runtime_mark_last_busy(kbdev->dev);
		dev_dbg(kbdev->dev, "to put_sync_suspend mali_dev\n");
		pm_runtime_put_sync_suspend(kbdev->dev);
	}

	rk_pm_disable_regulator(kbdev);
}

int rk_kbase_device_runtime_init(struct kbase_device *kbdev)
{
	pm_runtime_set_autosuspend_delay(kbdev->dev, 200);
	pm_runtime_use_autosuspend(kbdev->dev);

	/* no need to call pm_runtime_set_active here. */
	pm_runtime_enable(kbdev->dev);

	return 0;
}

void rk_kbase_device_runtime_disable(struct kbase_device *kbdev)
{
	pm_runtime_disable(kbdev->dev);
}

struct kbase_pm_callback_conf pm_callbacks = {
	.power_on_callback = rk_pm_callback_power_on,
	.power_off_callback = rk_pm_callback_power_off,
#ifdef CONFIG_PM
	.power_runtime_init_callback = rk_kbase_device_runtime_init,
	.power_runtime_term_callback = rk_kbase_device_runtime_disable,
	.power_runtime_on_callback = rk_pm_callback_runtime_on,
	.power_runtime_off_callback = rk_pm_callback_runtime_off,
#else				/* CONFIG_PM */
	.power_runtime_init_callback = NULL,
	.power_runtime_term_callback = NULL,
	.power_runtime_on_callback = NULL,
	.power_runtime_off_callback = NULL,
#endif				/* CONFIG_PM */
};

int kbase_platform_early_init(void)
{
	/* Nothing needed at this stage */
	return 0;
}

static int rk_pm_enable_regulator(struct kbase_device *kbdev)
{
	int ret = 0;

	if (!kbdev->regulator) {
		dev_warn(kbdev->dev, "no mali regulator control\n");
		goto EXIT;
	}

	dev_warn(kbdev->dev, "to enable regulator.");
	ret = regulator_enable(kbdev->regulator);
	if (ret) {
		dev_err(kbdev->dev, "fail to enable regulator, ret=%d\n", ret);
		goto EXIT;
	}

EXIT:
	return ret;
}

static void rk_pm_disable_regulator(struct kbase_device *kbdev)
{
	if (!(kbdev->regulator)) {
		dev_warn(kbdev->dev, "no mali regulator control\n");
		return;
	}

	regulator_disable(kbdev->regulator);
}

static int rk_pm_enable_clk(struct kbase_device *kbdev)
{
	int err = 0;

	if (!(kbdev->clock)) {
		dev_warn(kbdev->dev, "no mali clock control\n");
	} else {
		err = clk_enable(kbdev->clock);
		if (err)
			dev_err(kbdev->dev, "failed to enable clk: %d\n", err);
	}

	return err;
}

static void rk_pm_disable_clk(struct kbase_device *kbdev)
{
	if (!(kbdev->clock)) {
		dev_warn(kbdev->dev, "no need to disable\n");
	} else {
		clk_disable(kbdev->clock);
	}
}

