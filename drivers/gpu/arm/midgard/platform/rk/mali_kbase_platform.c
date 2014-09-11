/*
 * Rockchip SoC Mali-T764 platform-dependent codes
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software FoundatIon.
 */


#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/errno.h>
#include <linux/fb.h>
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/ioport.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/pci.h>
#include <linux/platform_device.h>
#include <linux/pm_runtime.h>
#include <linux/poll.h>
#include <linux/semaphore.h>
#include <linux/suspend.h>
#include <linux/uaccess.h>

#include <mali_kbase.h>
#include <mali_kbase_config.h>
#include <mali_kbase_defs.h>
#include <mali_kbase_gator.h>
#include <mali_kbase_mem.h>
#include <mali_kbase_mem_linux.h>
#include <mali_kbase_pm.h>
#include <mali_kbase_uku.h>

#include <mali_midg_regmap.h>
#include <platform/rk/mali_kbase_dvfs.h>
#include <platform/rk/mali_kbase_platform.h>

#define MALI_T7XX_DEFAULT_CLOCK 100000
#define MALI_KHZ				1000
#define HZ_IN_MHZ				1000000

#ifdef CONFIG_MALI_MIDGARD_RT_PM
#define RUNTIME_PM_DELAY_TIME 50
#endif

kbase_platform_funcs_conf platform_funcs;

static int mali_pm_notifier(struct notifier_block *nb,
	unsigned long event, void *cmd)
{
	int err = NOTIFY_OK;

	switch (event) {
	case PM_SUSPEND_PREPARE:
#ifdef CONFIG_MALI_MIDGARD_DVFS
		if (kbase_platform_dvfs_enable(false,
			p_mali_dvfs_infotbl[0].clock) != MALI_TRUE)
			err = NOTIFY_BAD;
#endif
		break;
	case PM_POST_SUSPEND:
#ifdef CONFIG_MALI_MIDGARD_DVFS
		if (kbase_platform_dvfs_enable(true,
			p_mali_dvfs_infotbl[0].clock) != MALI_TRUE)
			err = NOTIFY_BAD;
#endif
		break;
	default:
		break;
	}
	return err;
}

static struct notifier_block mali_pm_nb = {
	.notifier_call = mali_pm_notifier
};

#ifdef CONFIG_MALI_MIDGARD_RT_PM
static int pm_callback_power_on(struct kbase_device *kbdev)
{
	int result;
	int ret_val;

	struct device *dev = kbdev->dev;
	struct rk_mali_context *platform;
	platform = kbdev->platform_context;
	if (pm_runtime_status_suspended(dev))
		ret_val = 1;
	else
		ret_val = 0;
	result = pm_runtime_resume(dev);
	if (result < 0)
		dev_err(kbdev->dev,
			"pm_runtime_get_sync failed (%d)\n", result);
	return ret_val;
}

static void pm_callback_power_off(struct kbase_device *kbdev)
{
	int result;
	int ret_val;
	struct device *dev = kbdev->dev;
	pm_schedule_suspend(dev, RUNTIME_PM_DELAY_TIME);
}

mali_error kbase_device_runtime_init(struct kbase_device *kbdev)
{
	pm_suspend_ignore_children(kbdev->dev, true);
	pm_runtime_enable(kbdev->dev);
	return MALI_ERROR_NONE;
}

void kbase_device_runtime_disable(struct kbase_device *kbdev)
{
	pm_runtime_disable(kbdev->dev);
}

static int pm_callback_runtime_on(struct kbase_device *kbdev)
{
#ifdef CONFIG_MALI_MIDGARD_DVFS
	struct rk_mali_context *platform = kbdev->platform_context;
#endif
	kbase_platform_power_on(kbdev);
#ifdef CONFIG_MALI_MIDGARD_DVFS
	if (platform->dvfs_enabled) {
		if (kbase_platform_dvfs_enable(true,
		p_mali_dvfs_infotbl[MALI_DVFS_STEP-1].clock) != MALI_TRUE)
			return -EPERM;
	} else {
		if (kbase_platform_dvfs_enable(false,
				MALI_DVFS_CURRENT_FREQ) != MALI_TRUE)
			return -EPERM;
	}
#endif
	return 0;
}

static void pm_callback_runtime_off(struct kbase_device *kbdev)
{
#ifdef CONFIG_MALI_MIDGARD_DVFS
	struct rk_mali_context *platform = kbdev->platform_context;
#endif
	kbase_platform_power_off(kbdev);
#ifdef CONFIG_MALI_MIDGARD_DVFS
	if (platform->dvfs_enabled) {
		if (kbase_platform_dvfs_enable(false,
				p_mali_dvfs_infotbl[0].clock) != MALI_TRUE)
			dev_dbg(kbdev->dev, "[err] disabling dvfs is faled\n");
	}
#endif
}

static kbase_pm_callback_conf pm_callbacks = {
	.power_on_callback = pm_callback_power_on,
	.power_off_callback = pm_callback_power_off,
#ifdef CONFIG_PM_RUNTIME
	.power_runtime_init_callback = kbase_device_runtime_init,
	.power_runtime_term_callback = kbase_device_runtime_disable,
	.power_runtime_on_callback = pm_callback_runtime_on,
	.power_runtime_off_callback = pm_callback_runtime_off,
#else				/* CONFIG_PM_RUNTIME */
	.power_runtime_init_callback = NULL,
	.power_runtime_term_callback = NULL,
	.power_runtime_on_callback = NULL,
	.power_runtime_off_callback = NULL,
#endif				/* CONFIG_PM_RUNTIME */
};
#endif

static kbase_attribute config_attributes[] = {
#ifdef CONFIG_MALI_MIDGARD_RT_PM
	{
	KBASE_CONFIG_ATTR_POWER_MANAGEMENT_CALLBACKS,
	(uintptr_t)&pm_callbacks},
#endif
	{
	KBASE_CONFIG_ATTR_PLATFORM_FUNCS,
	(uintptr_t) &platform_funcs},
	{
	KBASE_CONFIG_ATTR_GPU_FREQ_KHZ_MAX,
	KBASE_VE_GPU_FREQ_KHZ_MAX},
	{
	KBASE_CONFIG_ATTR_GPU_FREQ_KHZ_MIN,
	KBASE_VE_GPU_FREQ_KHZ_MIN},
#ifdef CONFIG_MALI_DEBUG
/* Use more aggressive scheduling timeouts in
 * debug builds for testing purposes
 */ {
	KBASE_CONFIG_ATTR_JS_SCHEDULING_TICK_NS,
	KBASE_VE_JS_SCHEDULING_TICK_NS_DEBUG},
	{
	KBASE_CONFIG_ATTR_JS_SOFT_STOP_TICKS,
	KBASE_VE_JS_SOFT_STOP_TICKS_DEBUG},
	{
	KBASE_CONFIG_ATTR_JS_HARD_STOP_TICKS_SS,
	KBASE_VE_JS_HARD_STOP_TICKS_SS_DEBUG},
	{
	KBASE_CONFIG_ATTR_JS_HARD_STOP_TICKS_NSS,
	KBASE_VE_JS_HARD_STOP_TICKS_NSS_DEBUG},
	{
	KBASE_CONFIG_ATTR_JS_RESET_TICKS_SS,
	KBASE_VE_JS_RESET_TICKS_SS_DEBUG},
	{
	KBASE_CONFIG_ATTR_JS_RESET_TICKS_NSS,
	KBASE_VE_JS_RESET_TICKS_NSS_DEBUG},
#endif				/* CONFIG_MALI_DEBUG */
	{
	KBASE_CONFIG_ATTR_JS_RESET_TIMEOUT_MS,
	KBASE_VE_JS_RESET_TIMEOUT_MS},
	{
	KBASE_CONFIG_ATTR_END,
	0}
};

static kbase_platform_config rk_platform_config = {
	.attributes = config_attributes,
};

kbase_platform_config *kbase_get_platform_config(void)
{
	return &rk_platform_config;
}

int kbase_platform_early_init(void)
{
	/* Nothing needed at this stage */
	return 0;
}

int mali_dvfs_clk_set(struct kbase_device *kbdev, unsigned long rate)
{
	int ret;
	struct rk_mali_context *platform;

	platform = kbdev->platform_context;
	ret = clk_set_rate(platform->sclk, rate * MALI_KHZ);
	if (ret)
		dev_err(kbdev->dev, "dvfs_clk_set_rate error\r\n");

	return ret;
}
static int kbase_platform_power_clock_init(kbase_device *kbdev)
{
	struct device *dev = kbdev->dev;
	struct rk_mali_context *platform;

	platform = kbdev->platform_context;

	platform->sclk = devm_clk_get(dev, "sclk_gpu");
	if (IS_ERR(platform->sclk)) {
		platform->sclk = NULL;
		dev_info(dev, "failed to get [platform->sclk]\n");
		goto out;
	}
	platform->aclk = devm_clk_get(dev, "aclk_gpu");
	if (IS_ERR(platform->aclk)) {
		platform->aclk = NULL;
		dev_info(dev, "failed to get [platform->aclk]\n");
		goto out;
	}
	clk_prepare_enable(platform->sclk);
	dev_info(dev, "mali sclk enabled\n");
	clk_prepare_enable(platform->aclk);
	dev_info(dev, "mali aclk enabled\n");
	mali_dvfs_clk_set(kbdev, MALI_T7XX_DEFAULT_CLOCK);
	pm_runtime_enable(kbdev->dev);
	platform->mali_power_status = true;

	return 0;
out:
	return -EPERM;
}

int kbase_platform_power_on(struct kbase_device *kbdev)
{
	struct rk_mali_context *platform;

	platform = kbdev->platform_context;

	if (platform->mali_power_status)
		return 0;
	clk_prepare_enable(platform->sclk);
	clk_prepare_enable(platform->aclk);
	KBASE_TIMELINE_GPU_POWER(kbdev, 1);
	platform->mali_power_status = true;

	return 0;
}

int kbase_platform_power_off(struct kbase_device *kbdev)
{
	struct rk_mali_context *platform;

	platform = kbdev->platform_context;

	if (!platform->mali_power_status)
		return 0;

	clk_disable_unprepare(platform->sclk);
	clk_disable_unprepare(platform->aclk);
	KBASE_TIMELINE_GPU_POWER(kbdev, 0);
	platform->mali_power_status = false;

	return 0;
}

static mali_bool kbase_platform_init(struct kbase_device *kbdev)
{
	struct rk_mali_context *platform;

	platform = devm_kzalloc(kbdev->dev, sizeof(*platform), GFP_KERNEL);

	if (NULL == platform)
		return FALSE;

	kbdev->platform_context = platform;

#ifdef CONFIG_MALI_MIDGARD_DVFS
	platform->utilisation = 0;
	platform->time_busy = 0;
	platform->time_idle = 0;
	platform->time_tick = 0;
	platform->dvfs_enabled = true;
#endif
	if (kbase_platform_power_clock_init(kbdev))
		goto platform_init_fail;

	if (kbase_platform_regulator_init())
		goto regulator_init_fail;
	if (register_pm_notifier(&mali_pm_nb))
		goto regulator_init_fail;

#ifdef CONFIG_MALI_MIDGARD_DVFS
	kbase_platform_dvfs_init(kbdev);
#endif				/* CONFIG_MALI_MIDGARD_DVFS */
	return TRUE;

regulator_init_fail:
	kbase_platform_regulator_disable();
platform_init_fail:
	kbdev->platform_context = NULL;
	return FALSE;
}

static void kbase_platform_term(struct kbase_device *kbdev)
{
	struct rk_mali_context *platform;

	platform = kbdev->platform_context;

#ifdef CONFIG_MALI_MIDGARD_DVFS
	kbase_platform_dvfs_term();
#endif				/* CONFIG_MALI_MIDGARD_DVFS */

	kbase_platform_regulator_disable();
	unregister_pm_notifier(&mali_pm_nb);
	kbdev->platform_context = NULL;
}

kbase_platform_funcs_conf platform_funcs = {
	.platform_init_func = &kbase_platform_init,
	.platform_term_func = &kbase_platform_term,
};
