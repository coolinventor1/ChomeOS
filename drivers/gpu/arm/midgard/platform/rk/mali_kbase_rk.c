/*
 * Rockchip SoC Mali-T764 platform-dependent codes
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software FoundatIon.
 */

#include <linux/suspend.h>
#include <linux/pm_runtime.h>

#include "mali_kbase_rk.h"
#include "mali_kbase_dvfs.h"

#if 1//def CONFIG_MALI_MIDGARD_RT_PM
#define RUNTIME_PM_DELAY_TIME 50
#endif

kbase_platform_funcs_conf platform_funcs;

static int mali_pm_notifier(struct notifier_block *nb,
	unsigned long event, void *cmd)
{
	int err = NOTIFY_OK;

	switch (event) {
	case PM_SUSPEND_PREPARE:
		err = kbase_platform_dvfs_suspend_prepare();
		if (err)
			err = NOTIFY_BAD;
		break;
	case PM_POST_SUSPEND:
		err = kbase_platform_dvfs_post_suspend();
		if (err)
			err = NOTIFY_BAD;
		break;
	default:
		break;
	}
	return err;
}

static struct notifier_block mali_pm_nb = {
	.notifier_call = mali_pm_notifier
};

static int kbase_rk_power_on_callback(struct kbase_device *kbdev)
{
	int result;
	int ret_val;

	struct kbase_rk *kbase_rk = kbdev->platform_context;

	if (kbase_rk->is_powered)
		return 0;

	if (pm_runtime_status_suspended(kbdev->dev))
		ret_val = 1;
	else
		ret_val = 0;

	result = pm_runtime_resume(kbdev->dev);
	if (result < 0) {
		dev_err(kbdev->dev,
			"pm_runtime_get_sync failed (%d)\n", result);
		return result;
	}

	kbase_rk->is_powered = true;
	KBASE_TIMELINE_GPU_POWER(kbdev, 1);

	return ret_val;
}

static void kbase_rk_power_off_callback(struct kbase_device *kbdev)
{
	int ret;

	struct kbase_rk *kbase_rk = kbdev->platform_context;

	if (!kbase_rk->is_powered)
		return;

    ret = pm_schedule_suspend(kbdev->dev, RUNTIME_PM_DELAY_TIME);
    if (ret) {
        dev_err(kbdev->dev, "mali power off error (%d)\n", ret);
        return;
    }
	kbase_rk->is_powered = false;
	KBASE_TIMELINE_GPU_POWER(kbdev, 0);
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
    int ret;

	struct kbase_rk *kbase_rk = kbdev->platform_context;

	ret = clk_enable(kbase_rk->clk);
	if (ret) {
		dev_err(kbdev->dev, "enable clk failed, %d\n", ret);
		return ret;
	}

	ret = clk_enable(kbase_rk->sclk);
	if (ret) {
		dev_err(kbdev->dev, "enable sclk failed, %d\n", ret);
		return ret;
	}

    ret = clk_set_rate(kbase_rk->sclk, MALI_T7XX_DEFAULT_CLOCK * MALI_KHZ);
    if (ret) {
        dev_err(kbdev->dev, "mali set clock rate error\n");
        return ret;
    }

	ret = kbase_platform_dvfs_runtime(true);
	if (!ret) {
		dev_err(kbdev->dev, "dvfs runtime on error\n");
		return ret;
	}
    return 0;
}

static void pm_callback_runtime_off(struct kbase_device *kbdev)
{
    int ret;

	struct kbase_rk *kbase_rk = kbdev->platform_context;

	clk_disable(kbase_rk->clk);
	clk_disable(kbase_rk->sclk);

	ret = kbase_platform_dvfs_runtime(false);
	if (!ret)
		dev_err(kbdev->dev, "dvfs runtime off error\n");
}

static kbase_pm_callback_conf kbase_rk_pm_callbacks = {
	.power_on_callback = kbase_rk_power_on_callback,
	.power_off_callback = kbase_rk_power_off_callback,
#ifdef CONFIG_PM_RUNTIME
    .power_runtime_init_callback = kbase_device_runtime_init,
    .power_runtime_term_callback = kbase_device_runtime_disable,
    .power_runtime_on_callback = pm_callback_runtime_on,
    .power_runtime_off_callback = pm_callback_runtime_off,
#else               /* CONFIG_PM_RUNTIME */
    .power_runtime_init_callback = NULL,
    .power_runtime_term_callback = NULL,
    .power_runtime_on_callback = NULL,
    .power_runtime_off_callback = NULL,
#endif              /* CONFIG_PM_RUNTIME */
};

static kbase_attribute kbase_rk_config_attributes[] = {
	{
	 KBASE_CONFIG_ATTR_POWER_MANAGEMENT_CALLBACKS,
	 (uintptr_t)&kbase_rk_pm_callbacks
	}, {
	 KBASE_CONFIG_ATTR_PLATFORM_FUNCS,
	 (uintptr_t) &kbase_rk_platform_funcs
	}, {
	 KBASE_CONFIG_ATTR_GPU_FREQ_KHZ_MAX,
	 KBASE_RK_GPU_FREQ_KHZ_MAX
	}, {
	 KBASE_CONFIG_ATTR_GPU_FREQ_KHZ_MIN,
	 KBASE_RK_GPU_FREQ_KHZ_MIN
	},
#ifdef CONFIG_MALI_DEBUG
	/* Use more aggressive scheduling timeouts in debug builds. */
	{
	 KBASE_CONFIG_ATTR_JS_SCHEDULING_TICK_NS,
	 KBASE_RK_JS_SCHEDULING_TICK_NS_DEBUG
	}, {
	 KBASE_CONFIG_ATTR_JS_SOFT_STOP_TICKS,
	 KBASE_RK_JS_SOFT_STOP_TICKS_DEBUG
	}, {
	 KBASE_CONFIG_ATTR_JS_HARD_STOP_TICKS_SS,
	 KBASE_RK_JS_HARD_STOP_TICKS_SS_DEBUG
	}, {
	 KBASE_CONFIG_ATTR_JS_HARD_STOP_TICKS_NSS,
	 KBASE_RK_JS_HARD_STOP_TICKS_NSS_DEBUG
	}, {
	 KBASE_CONFIG_ATTR_JS_RESET_TICKS_SS,
	 KBASE_RK_JS_RESET_TICKS_SS_DEBUG
	}, {
	 KBASE_CONFIG_ATTR_JS_RESET_TICKS_NSS,
	 KBASE_RK_JS_RESET_TICKS_NSS_DEBUG
	},
#endif /* CONFIG_MALI_DEBUG */
	{
	 KBASE_CONFIG_ATTR_JS_RESET_TIMEOUT_MS,
	 KBASE_RK_JS_RESET_TIMEOUT_MS
	}, {
	 KBASE_CONFIG_ATTR_END,
	 0
	}
};

static kbase_platform_config kbase_rk_platform_config = {
	.attributes = kbase_rk_config_attributes,
};

kbase_platform_config *kbase_get_platform_config(void)
{
	return &kbase_rk_platform_config;
}

int kbase_platform_early_init(void)
{
	/* Nothing needed at this stage */
	return 0;
}

static mali_bool kbase_rk_platform_init(struct kbase_device *kbdev)
{
	struct kbase_rk *kbase_rk;
	int ret;

	kbase_rk = devm_kzalloc(kbdev->dev, sizeof(*kbase_rk), GFP_KERNEL);

	if (!kbase_rk)
		return MALI_FALSE;

	kbase_rk->clk = devm_clk_get(kbdev->dev, "aclk_gpu");
	if (IS_ERR(kbase_rk->clk)) {
		ret = PTR_ERR(kbase_rk->clk);
		dev_err(kbdev->dev, "get clk failed, %d\n", ret);
		return MALI_FALSE;
	}
	dev_err(kbdev->dev, "initial clk = %lu\n", clk_get_rate(kbase_rk->clk));
	kbase_rk->sclk = devm_clk_get(kbdev->dev, "sclk_gpu");
	if (IS_ERR(kbase_rk->sclk)) {
		ret = PTR_ERR(kbase_rk->sclk);
		dev_err(kbdev->dev, "get sclk failed, %d\n", ret);
		return MALI_FALSE;
	}
	dev_err(kbdev->dev, "initial sclk = %lu\n", clk_get_rate(kbase_rk->sclk));

	ret = clk_prepare(kbase_rk->clk);
	if (ret) {
		dev_err(kbdev->dev, "prepare clk failed, %d\n", ret);
		return MALI_FALSE;
	}

	ret = clk_prepare(kbase_rk->sclk);
	if (ret) {
		dev_err(kbdev->dev, "prepare sclk failed, %d\n", ret);
		return MALI_FALSE;
	}

    ret = clk_set_rate(kbase_rk->sclk, MALI_T7XX_DEFAULT_CLOCK * MALI_KHZ);
    if (ret) {
        dev_err(kbdev->dev, "mali set clock rate error\n");
        return MALI_FALSE;
    }

	kbdev->platform_context = kbase_rk;

	ret = kbase_platform_dvfs_clk_set(kbdev, MALI_T7XX_DEFAULT_CLOCK);
	if (ret) {
		dev_err(kbdev->dev, "mali set clock rate error\n");
		return MALI_FALSE;
	}

	if (register_pm_notifier(&mali_pm_nb))
		goto power_clock_term;

	if (!kbase_platform_dvfs_init(kbdev))
		goto unregister_pm;

	return MALI_TRUE;

power_clock_term:
    clk_unprepare(kbase_rk->clk);
    clk_unprepare(kbase_rk->sclk);

    kbase_rk_power_off_callback(kbdev);
    pm_runtime_disable(kbdev->dev);
unregister_pm:
	unregister_pm_notifier(&mali_pm_nb);
	kbdev->platform_context = NULL;
	return MALI_FALSE;
}

static void kbase_rk_platform_term(struct kbase_device *kbdev)
{
	struct kbase_rk *kbase_rk = kbdev->platform_context;

	clk_unprepare(kbase_rk->clk);
	clk_unprepare(kbase_rk->sclk);

    kbase_rk_power_off_callback(kbdev);
    pm_runtime_disable(kbdev->dev);
	kbase_platform_dvfs_term(kbdev);
	unregister_pm_notifier(&mali_pm_nb);

	kbdev->platform_context = NULL;
}

kbase_platform_funcs_conf kbase_rk_platform_funcs = {
	.platform_init_func = kbase_rk_platform_init,
	.platform_term_func = kbase_rk_platform_term,
};
