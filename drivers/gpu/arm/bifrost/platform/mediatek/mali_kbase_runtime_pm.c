// SPDX-License-Identifier: GPL-2.0
/* Copyright 2022 Google LLC. */

#include "mali_kbase_runtime_pm.h"

void voltage_range_check(struct kbase_device *kbdev, unsigned long *volts)
{
	struct mt_platform_context *ctx = kbdev->platform_context;

	if (volts[1] < volts[0] + ctx->min_volt_bias ||
	    volts[1] > volts[0] + ctx->max_volt_bias)
		volts[1] = volts[0] + ctx->min_volt_bias;
	volts[1] = clamp_t(unsigned long, volts[1],
			   ctx->vsram_gpu_min_volt,
			   ctx->vsram_gpu_max_volt);
}

void kbase_pm_domain_term(struct kbase_device *kbdev)
{
	int i;

	for (i = 0; i < ARRAY_SIZE(kbdev->pm_domain_devs); i++)
		if (kbdev->pm_domain_devs[i])
			dev_pm_domain_detach(kbdev->pm_domain_devs[i], true);
}

int kbase_pm_callback_runtime_init(struct kbase_device *kbdev)
{
	return 0;
}

void kbase_pm_callback_runtime_term(struct kbase_device *kbdev)
{
}

int kbase_pm_callback_runtime_on(struct kbase_device *kbdev)
{
	return 0;
}

void kbase_pm_callback_runtime_off(struct kbase_device *kbdev)
{
}

void platform_term(struct kbase_device *kbdev)
{
	kbdev->platform_context = NULL;
	kbase_pm_domain_term(kbdev);
}
