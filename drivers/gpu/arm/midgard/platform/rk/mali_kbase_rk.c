/*
 * Rockchip SoC Mali-T764 platform-dependent codes
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software FoundatIon.
 */

#include <linux/of.h>
#include <linux/pm_runtime.h>
#include <linux/clk.h>
#include <linux/regulator/driver.h>
#include "mali_kbase_rk.h"

static int kbase_rk_rt_power_on_callback(struct kbase_device *kbdev)
{
	int error;

	dev_dbg(kbdev->dev, "%s: enabling regulator\n", __func__);

	error = regulator_enable(kbdev->regulator);
	if (error) {
		dev_err(kbdev->dev, "failed to enable regulator: %d\n",
			error);
		return error;
	}

	return 0;
}

static void kbase_rk_rt_power_off_callback(struct kbase_device *kbdev)
{
	dev_dbg(kbdev->dev, "%s: shutting down regulator\n", __func__);

	regulator_disable(kbdev->regulator);
}

static int kbase_rk_rt_idle_callback(struct kbase_device *kbdev)
{
	/*
	 * We are ready to power off as soon as the last PM use is
	 * dropped via pm_runtime_put[_sync].
	 */
	return 0;
}

static int kbase_rk_power_on_callback(struct kbase_device *kbdev)
{
	struct kbase_rk *kbase_rk = kbdev->platform_context;
	int ret = 1; /* Assume GPU has been powered off */
	int error;

	if (kbase_rk->is_powered) {
		dev_warn(kbdev->dev,
			 "called %s for already powered device\n", __func__);
		return 0;
	}

	dev_dbg(kbdev->dev, "%s: powering on\n", __func__);

	if (pm_runtime_enabled(kbdev->dev)) {
		error = pm_runtime_get_sync(kbdev->dev);
		if (error < 0) {
			dev_err(kbdev->dev,
				"failed to runtime resume device: %d\n",
				error);
			return error;
		} else if (error == 1) {
			/*
			 * Let core know that the chip has not been
			 * powered off, so we can save on re-initialization.
			 */
			ret = 0;
		}
	} else {
		error = kbase_rk_rt_power_on_callback(kbdev);
		if (error)
			return error;
	}

	error = clk_enable(kbdev->clock);
	if (error) {
		dev_err(kbdev->dev, "failed to enable clock: %d\n", error);

		if (pm_runtime_enabled(kbdev->dev))
			pm_runtime_put_sync(kbdev->dev);
		else
			kbase_rk_rt_power_off_callback(kbdev);

		return error;
	}

	kbase_rk->is_powered = true;
	KBASE_TIMELINE_GPU_POWER(kbdev, 1);

	return ret;
}

static void kbase_rk_power_off_callback(struct kbase_device *kbdev)
{
	struct kbase_rk *kbase_rk = kbdev->platform_context;

	if (!kbase_rk->is_powered) {
		dev_warn(kbdev->dev,
			 "called %s for powered off device\n", __func__);
		return;
	}

	dev_dbg(kbdev->dev, "%s: powering off\n", __func__);

	kbase_rk->is_powered = false;
	KBASE_TIMELINE_GPU_POWER(kbdev, 0);

	clk_disable(kbdev->clock);

	if (pm_runtime_enabled(kbdev->dev)) {
		pm_runtime_mark_last_busy(kbdev->dev);
		pm_runtime_put_autosuspend(kbdev->dev);
	} else {
		kbase_rk_rt_power_off_callback(kbdev);
	}
}

static int kbase_rk_power_runtime_init_callback(
		struct kbase_device *kbdev)
{
	if (!kbdev->regulator)
		return -ENODEV;

	pm_runtime_set_autosuspend_delay(kbdev->dev, 200);
	pm_runtime_use_autosuspend(kbdev->dev);

	pm_runtime_set_active(kbdev->dev);
	pm_runtime_enable(kbdev->dev);

	return 0;
}

static void kbase_rk_power_runtime_term_callback(
		struct kbase_device *kbdev)
{
	pm_runtime_disable(kbdev->dev);
}

struct kbase_pm_callback_conf kbase_rk_pm_callbacks = {
	.power_on_callback = kbase_rk_power_on_callback,
	.power_off_callback = kbase_rk_power_off_callback,

	.power_runtime_init_callback = kbase_rk_power_runtime_init_callback,
	.power_runtime_term_callback = kbase_rk_power_runtime_term_callback,
	.power_runtime_on_callback = kbase_rk_rt_power_on_callback,
	.power_runtime_off_callback = kbase_rk_rt_power_off_callback,
	.power_runtime_idle_callback = kbase_rk_rt_idle_callback,
};

int kbase_platform_early_init(void)
{
	/* Nothing needed at this stage */
	return 0;
}

#ifdef CONFIG_MALI_MIDGARD_DEBUG_SYS

static ssize_t show_clock(struct device *dev,
			  struct device_attribute *attr, char *buf)
{
	struct kbase_device *kbdev = dev_get_drvdata(dev);

	return scnprintf(buf, PAGE_SIZE, "%lu\n", clk_get_rate(kbdev->clock));
}

static ssize_t show_memory(struct device *dev,
			   struct device_attribute *attr, char *buf)
{
	struct kbase_device *kbdev = dev_get_drvdata(dev);

	return scnprintf(buf, PAGE_SIZE, "%lu bytes\n",
			 atomic_read(&kbdev->memdev.used_pages) * PAGE_SIZE);
}

DEVICE_ATTR(clock, S_IRUGO, show_clock, NULL);
DEVICE_ATTR(memory, S_IRUGO, show_memory, NULL);

static struct attribute *mali_kbase_rk_sysfs_entries[] = {
	&dev_attr_clock.attr,
	&dev_attr_memory.attr,
	NULL,
};

static const struct attribute_group mali_kbase_rk_attr_group = {
	.attrs	= mali_kbase_rk_sysfs_entries,
};

static int kbase_rk_create_sysfs(struct kbase_device *kbdev)
{
	int ret;

	ret = sysfs_create_group(&kbdev->dev->kobj, &mali_kbase_rk_attr_group);
	if (ret)
		dev_err(kbdev->dev, "create sysfs group error, %d\n", ret);

	return ret;
}

void kbase_rk_remove_sysfs(struct kbase_device *kbdev)
{
	sysfs_remove_group(&kbdev->dev->kobj, &mali_kbase_rk_attr_group);
}

#else

static inline int kbase_rk_create_sysfs(struct kbase_device *kbdev)
{
	return 0;
}

static inline void kbase_rk_remove_sysfs(struct kbase_device *kbdev)
{
}

#endif

static int kbase_rk_platform_init(struct kbase_device *kbdev)
{
	struct kbase_rk *kbase_rk;
	int ret;

	kbase_rk = devm_kzalloc(kbdev->dev, sizeof(*kbase_rk), GFP_KERNEL);
	if (!kbase_rk)
		return -ENOMEM;

	kbdev->platform_context = kbase_rk;
	kbase_rk->kbdev = kbdev;

	ret = kbase_rk_create_sysfs(kbdev);
	if (ret)
		goto err_init;

	return 0;
err_init:
	kbdev->platform_context = NULL;

	return ret;
}

static void kbase_rk_platform_term(struct kbase_device *kbdev)
{
	kbase_rk_remove_sysfs(kbdev);
	kbdev->platform_context = NULL;
}

struct kbase_platform_funcs_conf kbase_rk_platform_funcs = {
	.platform_init_func = kbase_rk_platform_init,
	.platform_term_func = kbase_rk_platform_term,
};

static struct kbase_platform_config kbase_rk_platform_config;

struct kbase_platform_config *kbase_get_platform_config(void)
{
	return &kbase_rk_platform_config;
}
