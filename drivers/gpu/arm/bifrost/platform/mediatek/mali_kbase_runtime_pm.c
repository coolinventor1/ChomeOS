// SPDX-License-Identifier: GPL-2.0
/* Copyright 2022 Google LLC. */

#include "mali_kbase_runtime_pm.h"

void voltage_range_check(struct kbase_device *kbdev, unsigned long *volts)
{
	struct mt_platform_context *ctx = kbdev->platform_context;
	const struct mt_hw_config *cfg = ctx->config;

	if (volts[1] < volts[0] + cfg->min_volt_bias ||
	    volts[1] > volts[0] + cfg->max_volt_bias)
		volts[1] = volts[0] + cfg->min_volt_bias;
	volts[1] = clamp_t(unsigned long, volts[1],
			   cfg->vsram_gpu_min_volt,
			   cfg->vsram_gpu_max_volt);
}

int map_mfg_base(struct mt_platform_context *ctx)
{
	struct device_node *node;
	const struct mt_hw_config *cfg = ctx->config;


	WARN_ON(cfg->mfg_compatible_name == NULL);
	node = of_find_compatible_node(NULL, NULL, cfg->mfg_compatible_name);
	if (!node)
		return -ENODEV;

	ctx->mfg_base_addr = of_iomap(node, 0);
	of_node_put(node);
	if (!ctx->mfg_base_addr)
		return -ENOMEM;

	return 0;
}

void unmap_mfg_base(struct mt_platform_context *ctx)
{
	iounmap(ctx->mfg_base_addr);
}

void enable_timestamp_register(struct kbase_device *kbdev)
{
	struct mt_platform_context *ctx = kbdev->platform_context;
	const struct mt_hw_config *cfg = ctx->config;

	/* Set register MFG_TIMESTAMP to TOP_TSVALEUB_EN */
	writel(cfg->top_tsvalueb_en, ctx->mfg_base_addr + cfg->reg_mfg_timestamp);
}

void check_bus_idle(struct kbase_device *kbdev)
{
	struct mt_platform_context *ctx = kbdev->platform_context;
	const struct mt_hw_config *cfg = ctx->config;
	u32 val;

	/* Set register MFG_QCHANNEL_CON bit [1:0] = 0x1 */
	writel(0x1, ctx->mfg_base_addr + cfg->reg_mfg_qchannel_con);

	/* Set register MFG_DEBUG_SEL bit [7:0] = 0x3 */
	writel(0x3, ctx->mfg_base_addr + cfg->reg_mfg_debug_sel);

	/* Poll register MFG_DEBUG_TOP bit 2 = 0x1 */
	/* => 1 for bus idle, 0 for bus non-idle */
	do {
		val = readl(ctx->mfg_base_addr + cfg->reg_mfg_debug_top);
	} while ((val & cfg->bus_idle_bit) != cfg->bus_idle_bit);
}

void kbase_pm_domain_term(struct kbase_device *kbdev)
{
	int i;

	for (i = 0; i < ARRAY_SIZE(kbdev->pm_domain_devs); i++)
		if (kbdev->pm_domain_devs[i])
			dev_pm_domain_detach(kbdev->pm_domain_devs[i], true);
}

int kbase_pm_runtime_callback_init(struct kbase_device *kbdev)
{
	return 0;
}

void kbase_pm_runtime_callback_term(struct kbase_device *kbdev)
{
}

int kbase_pm_runtime_callback_on(struct kbase_device *kbdev)
{
	return 0;
}

void kbase_pm_runtime_callback_off(struct kbase_device *kbdev)
{
}

void platform_term(struct kbase_device *kbdev)
{
	struct mt_platform_context *ctx = kbdev->platform_context;

	unmap_mfg_base(ctx);
	kbdev->platform_context = NULL;
	kbase_pm_domain_term(kbdev);
}
