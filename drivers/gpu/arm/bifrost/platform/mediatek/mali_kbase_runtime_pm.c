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

int map_mfg_base(struct mfg_base *mfg)
{
	struct device_node *node;

	WARN_ON(mfg->dts_node_name == NULL);
	node = of_find_compatible_node(NULL, NULL, mfg->dts_node_name);
	if (!node)
		return -ENODEV;

	mfg->g_mfg_base = of_iomap(node, 0);
	of_node_put(node);
	if (!mfg->g_mfg_base)
		return -ENOMEM;

	return 0;
}

void unmap_mfg_base(struct mfg_base *mfg)
{
	iounmap(mfg->g_mfg_base);
}

void enable_timestamp_register(struct kbase_device *kbdev)
{
	struct mt_platform_context *ctx = kbdev->platform_context;
	struct mfg_base *mfg = &ctx->mfg;

	/* Set register MFG_TIMESTAMP to TOP_TSVALEUB_EN */
	writel(mfg->top_tsvalueb_en, mfg->g_mfg_base + mfg->reg_timestamp);
}

void check_bus_idle(struct kbase_device *kbdev)
{
	struct mt_platform_context *ctx = kbdev->platform_context;
	struct mfg_base *mfg = &ctx->mfg;
	u32 val;

	/* Set register MFG_QCHANNEL_CON bit [1:0] = 0x1 */
	writel(0x1, mfg->g_mfg_base + mfg->reg_qchannel_con);

	/* Set register MFG_DEBUG_SEL bit [7:0] = 0x3 */
	writel(0x3, mfg->g_mfg_base + mfg->reg_debug_sel);

	/* Poll register MFG_DEBUG_TOP bit 2 = 0x1 */
	/* => 1 for bus idle, 0 for bus non-idle */
	do {
		val = readl(mfg->g_mfg_base + mfg->reg_debug_top);
	} while ((val & mfg->bus_idle_bit) != mfg->bus_idle_bit);
}

int mfgsys_init(struct kbase_device *kbdev)
{
	int err, i;
	unsigned long volt;
	struct mt_platform_context *ctx = kbdev->platform_context;
	struct mfg_base *mfg = &ctx->mfg;

	if (WARN_ON(ctx->num_pm_domains <= 0))
		return -EINVAL;
	kbdev->num_pm_domains = ctx->num_pm_domains;

	err = kbase_pm_domain_init(kbdev);
	if (err < 0)
		return err;

	for (i = 0; i < kbdev->nr_regulators; i++)
		if (kbdev->regulators[i] == NULL)
			return -EINVAL;

	if (WARN_ON(mfg->num_clks <= 0))
		return -EINVAL;
	mfg->clks = devm_kcalloc(kbdev->dev, mfg->num_clks,
				     sizeof(*mfg->clks), GFP_KERNEL);

	if (!mfg->clks)
		return -ENOMEM;

	for (i = 0; i < mfg->num_clks; ++i)
		mfg->clks[i].id = mfg->clk_names[i];

	err = devm_clk_bulk_get(kbdev->dev, mfg->num_clks, mfg->clks);
	if (err < 0) {
		dev_err(kbdev->dev,
			"clk_bulk_get error: %d\n",
			err);
		return err;
	}

	for (i = 0; i < kbdev->nr_regulators; i++) {
		volt = (i == 0) ? ctx->vgpu_max_volt : ctx->vsram_gpu_max_volt;
		err = regulator_set_voltage(kbdev->regulators[i],
			volt, volt + ctx->volt_tol);
		if (err < 0) {
			dev_err(kbdev->dev,
				"Regulator %d set voltage failed: %d\n",
				i, err);
			return err;
		}
#if defined(CONFIG_MALI_BIFROST_DEVFREQ) || defined(CONFIG_MALI_VALHALL_DEVFREQ)
		kbdev->current_voltages[i] = volt;
#endif
	}

	err = map_mfg_base(mfg);
	if (err) {
		dev_err(kbdev->dev, "Cannot find mfgcfg node\n");
		return err;
	}

	mfg->is_powered = false;

	return 0;
}

int kbase_pm_domain_init(struct kbase_device *kbdev)
{
	int err, i, num_domains;

	num_domains = of_count_phandle_with_args(kbdev->dev->of_node,
						 "power-domains",
						 "#power-domain-cells");

	if (WARN_ON(num_domains != kbdev->num_pm_domains)) {
		dev_err(kbdev->dev,
			"Incompatible power domain counts: %d provided, %d needed\n",
			num_domains, kbdev->num_pm_domains);
		return -EINVAL;
	}

	if (WARN_ON(num_domains > ARRAY_SIZE(kbdev->pm_domain_devs))) {
		dev_err(kbdev->dev,
			"Too many power domains: %d provided\n",
			num_domains);
		return -EINVAL;
	}

	/* Single power domain will be handled by the core. */
	if (num_domains < 2)
		return 0;

	for (i = 0; i < num_domains; i++) {
		kbdev->pm_domain_devs[i] =
			dev_pm_domain_attach_by_id(kbdev->dev, i);
		if (IS_ERR_OR_NULL(kbdev->pm_domain_devs[i])) {
			err = PTR_ERR(kbdev->pm_domain_devs[i]) ? : -ENODATA;
			kbdev->pm_domain_devs[i] = NULL;
			if (err == -EPROBE_DEFER) {
				dev_dbg(kbdev->dev,
					"Probe deferral for pm-domain %d\n",
					i);
			} else {
				dev_err(kbdev->dev,
					"failed to get pm-domain %d: %d\n",
					i, err);
			}
			goto err;
		}
	}

	return 0;
err:
	kbase_pm_domain_term(kbdev);
	return err;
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

int kbase_pm_callback_power_on(struct kbase_device *kbdev)
{
	int ret, err, reg_idx, pm_idx;
	struct mt_platform_context *ctx = kbdev->platform_context;
	struct mfg_base *mfg = &ctx->mfg;

	if (mfg->is_powered) {
		dev_dbg(kbdev->dev, "MFG is already powered\n");
		return 0;
	}

	for (reg_idx = 0; reg_idx < kbdev->nr_regulators; reg_idx++) {
		ret = regulator_enable(kbdev->regulators[reg_idx]);
		if (ret < 0) {
			dev_err(kbdev->dev,
				"Failed to power on reg %d: %d\n",
				reg_idx, ret);
			goto reg_err;
		}
	}

	for (pm_idx = 0; pm_idx < kbdev->num_pm_domains; pm_idx++) {
		ret = pm_runtime_get_sync(kbdev->pm_domain_devs[pm_idx]);
		if (ret < 0) {
			dev_err(kbdev->dev,
				"Failed to power on power domain %d: %d\n",
				pm_idx, ret);
			goto pm_err;
		}
	}

	ret = clk_bulk_prepare_enable(mfg->num_clks, mfg->clks);
	if (ret < 0) {
		dev_err(kbdev->dev,
			"Failed to bulk-enable gpu clocks: %d\n",
			ret);
		goto clk_err;
	}

	enable_timestamp_register(kbdev);

	mfg->is_powered = true;

	return 1;

clk_err:
	clk_bulk_disable_unprepare(mfg->num_clks, mfg->clks);

pm_err:
	if (pm_idx >= kbdev->num_pm_domains)
		pm_idx = kbdev->num_pm_domains - 1;
	for (; pm_idx >= 0; pm_idx--) {
		pm_runtime_mark_last_busy(kbdev->pm_domain_devs[pm_idx]);
		err = pm_runtime_put_autosuspend(kbdev->pm_domain_devs[pm_idx]);
		if (err < 0)
			dev_err(kbdev->dev,
				"Failed to power off core %d: %d\n",
				pm_idx, err);
	}

reg_err:
	if (reg_idx >= kbdev->nr_regulators)
		reg_idx = kbdev->nr_regulators - 1;
	for (; reg_idx >= 0; reg_idx--) {
		err = regulator_disable(kbdev->regulators[reg_idx]);
		if (err < 0)
			dev_err(kbdev->dev,
				"Failed to power off reg %d: %d\n",
				reg_idx, err);
	}

	return ret;
}

void kbase_pm_callback_power_off(struct kbase_device *kbdev)
{
	int err, i;
	struct mt_platform_context *ctx = kbdev->platform_context;
	struct mfg_base *mfg = &ctx->mfg;

	if (!mfg->is_powered) {
		dev_dbg(kbdev->dev, "mali_device is already powered off\n");
		return;
	}

	mfg->is_powered = false;

	check_bus_idle(kbdev);

	clk_bulk_disable_unprepare(mfg->num_clks, mfg->clks);

	for (i = kbdev->num_pm_domains - 1; i >= 0; i--) {
		pm_runtime_mark_last_busy(kbdev->pm_domain_devs[i]);
		err = pm_runtime_put_autosuspend(kbdev->pm_domain_devs[i]);
		if (err < 0)
			dev_err(kbdev->dev,
				"Failed to power off core %d: %d\n",
				i, err);
	}

	for (i = kbdev->nr_regulators - 1; i >= 0; i--) {
		err = regulator_disable(kbdev->regulators[i]);
		if (err < 0)
			dev_err(kbdev->dev,
				"Failed to power off reg %d: %d\n",
				i, err);
	}
}

void kbase_pm_callback_suspend(struct kbase_device *kbdev)
{
	kbase_pm_callback_power_off(kbdev);
}

void kbase_pm_callback_resume(struct kbase_device *kbdev)
{
	kbase_pm_callback_power_on(kbdev);
}

void platform_term(struct kbase_device *kbdev)
{
	struct mt_platform_context *ctx = kbdev->platform_context;
	struct mfg_base *mfg = &ctx->mfg;

	unmap_mfg_base(mfg);
	kbdev->platform_context = NULL;
	kbase_pm_domain_term(kbdev);
}
