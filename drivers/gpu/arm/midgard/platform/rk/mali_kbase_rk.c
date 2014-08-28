/*
 * Rockchip SoC Mali-T764 platform-dependent codes
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software FoundatIon.
 */

#include <mali_kbase_rk.h>

#define MALI_T7XX_DEFAULT_CLOCK (KBASE_RK_GPU_FREQ_KHZ_MIN * 1000)

static int kbase_rk_clk_get(struct kbase_device *kbdev)
{
	struct kbase_rk *kbase_rk = kbdev->platform_context;
	int ret;

	kbase_rk->sclk = devm_clk_get(kbdev->dev, "sclk_gpu");
	if (IS_ERR(kbase_rk->sclk)) {
		ret = PTR_ERR(kbase_rk->sclk);
		dev_err(kbdev->dev, "get sclk failed, %d\n", ret);
		return ret;
	}

	kbase_rk->aclk = devm_clk_get(kbdev->dev, "aclk_gpu");
	if (IS_ERR(kbase_rk->aclk)) {
		ret = PTR_ERR(kbase_rk->aclk);
		kbase_rk->sclk = NULL;
		dev_err(kbdev->dev, "get aclk failed, %d\n", ret);
		return ret;
	}

	return 0;
}

static int kbase_rk_clk_prepare(struct kbase_device *kbdev)
{
	struct kbase_rk *kbase_rk = kbdev->platform_context;
	int ret;

	ret = clk_prepare(kbase_rk->sclk);
	if (ret) {
		dev_err(kbdev->dev, "prepare sclk failed, %d\n", ret);
		return ret;
	}

	ret = clk_prepare(kbase_rk->aclk);
	if (ret) {
		clk_unprepare(kbase_rk->sclk);
		dev_err(kbdev->dev, "prepare aclk failed, %d\n", ret);
		return ret;
	}
	return 0;
}

static void kbase_rk_clk_unprepare(struct kbase_device *kbdev)
{
	struct kbase_rk *kbase_rk = kbdev->platform_context;
	clk_unprepare(kbase_rk->sclk);
	clk_unprepare(kbase_rk->aclk);
}

static int kbase_rk_clk_enable(struct kbase_device *kbdev)
{
	struct kbase_rk *kbase_rk = kbdev->platform_context;
	int ret;

	ret = clk_enable(kbase_rk->sclk);
	if (ret) {
		dev_err(kbdev->dev, "enable sclk failed, %d\n", ret);
		return ret;
	}

	ret = clk_enable(kbase_rk->aclk);
	if (ret) {
		clk_disable(kbase_rk->sclk);
		dev_err(kbdev->dev, "enable aclk failed, %d\n", ret);
		return ret;
	}

	return 0;
}

static void kbase_rk_clk_disable(struct kbase_device *kbdev)
{
	struct kbase_rk *kbase_rk = kbdev->platform_context;

	clk_disable(kbase_rk->aclk);
	clk_disable(kbase_rk->sclk);
}

static int kbase_rk_clock_init(struct kbase_device *kbdev)
{
	struct kbase_rk *kbase_rk = kbdev->platform_context;
	int ret;
	unsigned long rate;

	ret = kbase_rk_clk_get(kbdev);
	if (ret)
		return ret;

	ret = kbase_rk_clk_prepare(kbdev);
	if (ret)
		return ret;

	rate = MALI_T7XX_DEFAULT_CLOCK;
	ret = clk_set_rate(kbase_rk->sclk, rate);
	if (ret) {
		dev_err(kbdev->dev, "set sclk to %lu failed, %d\n",
				rate, ret);
		kbase_rk_clk_unprepare(kbdev);
		return ret;
	}
	return 0;
}

static void kbase_rk_clock_term(struct kbase_device *kbdev)
{
	kbase_rk_clk_unprepare(kbdev);
	kbdev->platform_context = NULL;
}

static int kbase_rk_power_on_callback(struct kbase_device *kbdev)
{
	int ret;
	struct kbase_rk *kbase_rk = kbdev->platform_context;

	if (kbase_rk->is_powered)
		return 0;

	ret = kbase_rk_clk_enable(kbdev);
	if (ret)
		return ret;

	KBASE_TIMELINE_GPU_POWER(kbdev, 1);
	kbase_rk->is_powered = true;

	return 0;
}

static void kbase_rk_power_off_callback(struct kbase_device *kbdev)
{
	struct kbase_rk *kbase_rk = kbdev->platform_context;

	if (!kbase_rk->is_powered)
		return;

	kbase_rk_clk_disable(kbdev);
	KBASE_TIMELINE_GPU_POWER(kbdev, 0);
	kbase_rk->is_powered = false;
}

static kbase_pm_callback_conf kbase_rk_pm_callbacks = {
	.power_on_callback = kbase_rk_power_on_callback,
	.power_off_callback = kbase_rk_power_off_callback,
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

	kbase_rk = devm_kzalloc(kbdev->dev, sizeof(*kbase_rk), GFP_KERNEL);

	if (!kbase_rk)
		return MALI_FALSE;

	kbdev->platform_context = kbase_rk;

	if (kbase_rk_clock_init(kbdev))
		goto fail;

	return MALI_TRUE;

fail:
	kbdev->platform_context = NULL;
	return MALI_FALSE;
}

static void kbase_rk_platform_term(struct kbase_device *kbdev)
{
	kbase_rk_clock_term(kbdev);
}

kbase_platform_funcs_conf kbase_rk_platform_funcs = {
	.platform_init_func = kbase_rk_platform_init,
	.platform_term_func = kbase_rk_platform_term,
};
