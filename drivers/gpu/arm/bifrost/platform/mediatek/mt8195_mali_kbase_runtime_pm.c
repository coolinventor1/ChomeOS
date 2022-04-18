/*
 * Copyright (C) 2021 MediaTek Inc.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See http://www.gnu.org/licenses/gpl-2.0.html for more details.
 */

#include <linux/of_device.h>
#include <linux/regulator/consumer.h>

#include "mali_kbase_config_platform.h"
#include "mali_kbase_runtime_pm.h"

/* list of clocks required by GPU */
static const char * const mt8195_gpu_clks[] = {
	"clk_mux",
	"clk_main_parent",
	"clk_sub_parent",
	"subsys_bg3d",
	"clk_pll_src",
};

struct mt_platform_context mt8195_platform_context = {
	.num_pm_domains = 5,
	.vgpu_min_volt = 625000,
	.vgpu_max_volt = 750000,
	.vsram_gpu_min_volt = 750000,
	.vsram_gpu_max_volt = 750000,
	.min_volt_bias = 0,
	.max_volt_bias = 250000,
	.volt_tol = 125,
	.gpu_freq_khz_min = 390000,
	.gpu_freq_khz_max = 880000,
	.auto_suspend_delay = 50,
	.mfg = {
		.dts_node_name = "mediatek,mt8195-mfgcfg",
		.clk_names = mt8195_gpu_clks,
		.num_clks = ARRAY_SIZE(mt8195_gpu_clks),
		.reg_timestamp = 0x130,
		.reg_qchannel_con = 0xb4,
		.reg_debug_sel = 0x170,
		.reg_debug_top = 0x178,
		.top_tsvalueb_en = 0x1,
		.bus_idle_bit = 0x4,
	},
};

struct kbase_pm_callback_conf mt8195_pm_callbacks = {
	.power_on_callback = kbase_pm_callback_power_on,
	.power_off_callback = kbase_pm_callback_power_off,
	.power_suspend_callback = kbase_pm_callback_suspend,
	.power_resume_callback = kbase_pm_callback_resume,
#ifdef KBASE_PM_RUNTIME
	.power_runtime_init_callback = kbase_pm_callback_runtime_init,
	.power_runtime_term_callback = kbase_pm_callback_runtime_term,
	.power_runtime_on_callback = kbase_pm_callback_runtime_on,
	.power_runtime_off_callback = kbase_pm_callback_runtime_off,
#else				/* KBASE_PM_RUNTIME */
	.power_runtime_init_callback = NULL,
	.power_runtime_term_callback = NULL,
	.power_runtime_on_callback = NULL,
	.power_runtime_off_callback = NULL,
#endif				/* KBASE_PM_RUNTIME */
};

#ifdef CONFIG_MALI_VALHALL_DEVFREQ
static int set_frequency(struct kbase_device *kbdev, unsigned long freq)
{
	int err;
	struct mt_platform_context *ctx = kbdev->platform_context;
	struct mfg_base *mfg = &ctx->mfg;

	if (kbdev->current_freqs[0] != freq) {
		err = clk_set_parent(mfg->clks[mux].clk, mfg->clks[sub].clk);
		if (err) {
			dev_err(kbdev->dev, "Failed to select sub clock src\n");
			return err;
		}

		err = clk_set_rate(mfg->clks[pll].clk, freq);
		if (err) {
			dev_err(kbdev->dev,
				"Failed to set clock rate: %lu (err: %d)\n",
				freq, err);
			return err;
		}
		kbdev->current_freqs[0] = freq;

		err = clk_set_parent(mfg->clks[mux].clk, mfg->clks[main].clk);
		if (err) {
			dev_err(kbdev->dev, "Failed to select main clock src\n");
			return err;
		}
	}

	return 0;
}
#endif

static int platform_init(struct kbase_device *kbdev)
{
	int err, i;
	struct mt_platform_context *ctx = &mt8195_platform_context;
	struct mfg_base *mfg = &ctx->mfg;

	kbdev->platform_context = ctx;

	err = mfgsys_init(kbdev);
	if (err)
		return err;

	for (i = 0; i < kbdev->num_pm_domains; i++) {
		pm_runtime_set_autosuspend_delay(kbdev->pm_domain_devs[i],
						 ctx->auto_suspend_delay);
		pm_runtime_use_autosuspend(kbdev->pm_domain_devs[i]);
	}

	err = clk_set_parent(mfg->clks[mux].clk, mfg->clks[sub].clk);
	if (err) {
		dev_err(kbdev->dev, "Failed to select sub clock src\n");
		return err;
	}

	err = clk_set_rate(mfg->clks[pll].clk, ctx->gpu_freq_khz_max * 1000);
	if (err) {
		dev_err(kbdev->dev, "Failed to set clock %d kHz\n",
			ctx->gpu_freq_khz_max);
		return err;
	}

	err = clk_set_parent(mfg->clks[mux].clk, mfg->clks[main].clk);
	if (err) {
		dev_err(kbdev->dev, "Failed to select main clock src\n");
		return err;
	}

#ifdef CONFIG_MALI_VALHALL_DEVFREQ
	kbdev->devfreq_ops.set_frequency = set_frequency;
	kbdev->devfreq_ops.voltage_range_check = voltage_range_check;
#endif

	return 0;
}

struct kbase_platform_funcs_conf mt8195_platform_funcs = {
	.platform_init_func = platform_init,
	.platform_term_func = platform_term
};
