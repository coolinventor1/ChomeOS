/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2022 Google LLC. */

#ifndef _MALI_KBASE_RUNTIME_PM_H_
#define _MALI_KBASE_RUNTIME_PM_H_

#include <linux/of_address.h>
#include <linux/pm_domain.h>
#include <linux/pm_runtime.h>

#include <mali_kbase.h>
#include <mali_kbase_defs.h>

/*
 * Note that reordering the clock indices without extra care may cause
 * fatal errors.
 *
 * Different MediaTek platforms expose different number of clocks to its GPU,
 * and some of them are used for calibrating the GPU frequency.
 *
 * At the moment of this writing, the following pattern applies:
 * - MT8183 and MT8186 have 4 clocks: mux, main, sub and cg.
 *   The main clock is used for calibrating the GPU frequency.
 * - MT8192 and MT8195 have 5 clocks: mux, main, sub, cg and pll.
 *   The pll clock is used for calibrating the GPU frequency.
 * Given the above we make some hard-coded assumption for the ease of migration.
 *
 * Please carefully change the order and the corresponding freqency-switching
 * logic if a new HW design breaks the above rules.
 */
enum gpu_clk_idx {mux, main, sub, cg, pll};

struct mfg_base {
	const char *dts_node_name;
	struct clk_bulk_data *clks;
	const char * const *clk_names;
	int num_clks;
	void __iomem *g_mfg_base;
	bool is_powered;

	unsigned int reg_timestamp;
	unsigned int reg_qchannel_con;
	unsigned int reg_debug_sel;
	unsigned int reg_debug_top;

	unsigned int top_tsvalueb_en;
	unsigned int bus_idle_bit;
};

/**
 * mt_platform_context:		Struct that stores the MediaTek platform specific
 *				private data.
 *
 * @num_pm_domains:		The number of GPU power domains.
 * @vgpu_min_volt:		Minimal required voltage for vgpu. (in uV)
 * @vgpu_max_volt:		Maximal acceptable voltage for vgpu. (in uV)
 * @vsram_gpu_min_volt:		Minimal required voltage for vsram-gpu. (in uV)
 * @vsram_gpu_max_volt:		Maximal acceptable voltage for vsram-gpu. (in uV)
 * @min_volt_bias:		Minimal required voltage bias between vgpu and
 *				vsram-gpu. (in uV)
 * @max_volt_bias:		Maximal acceptable voltage bias between vgpu and
 *				vsram-gpu. (in uV)
 *				@min_volt_bias <= vsram - vgpu <= @max_volt_bias
 * @gpu_freq_khz_min:		Minimum frequency GPU will be clocked at. (in kHz)
 * @gpu_freq_khz_max:		Maximum frequency GPU will be clocked at. (in kHz)
 * @auto_suspend_delay:		The delay time to be used for auto-suspend. (in ms)
 * @mfg:			The MFG structure.
 */
struct mt_platform_context {
	/* Power domain */
	unsigned long num_pm_domains;

	/* Voltage configuration for PMIC regulators */
	unsigned long vgpu_min_volt;
	unsigned long vgpu_max_volt;
	unsigned long vsram_gpu_min_volt;
	unsigned long vsram_gpu_max_volt;
	unsigned long min_volt_bias;
	unsigned long max_volt_bias;
	unsigned long volt_tol;

	/* GPU frequency */
	unsigned long gpu_freq_khz_min;
	unsigned long gpu_freq_khz_max;

	/* Auto-suspend */
	unsigned long auto_suspend_delay;

	/* MFG */
	struct mfg_base mfg;
};

void voltage_range_check(struct kbase_device *kbdev, unsigned long *volts);

int map_mfg_base(struct mfg_base *mfg);
void unmap_mfg_base(struct mfg_base *mfg);

void enable_timestamp_register(struct kbase_device *kbdev);
void check_bus_idle(struct kbase_device *kbdev);

int mfgsys_init(struct kbase_device *kbdev);

int kbase_pm_domain_init(struct kbase_device *kbdev);
void kbase_pm_domain_term(struct kbase_device *kbdev);
int kbase_pm_callback_runtime_init(struct kbase_device *kbdev);
void kbase_pm_callback_runtime_term(struct kbase_device *kbdev);
int kbase_pm_callback_runtime_on(struct kbase_device *kbdev);
void kbase_pm_callback_runtime_off(struct kbase_device *kbdev);
int kbase_pm_callback_power_on(struct kbase_device *kbdev);
void kbase_pm_callback_power_off(struct kbase_device *kbdev);
void kbase_pm_callback_suspend(struct kbase_device *kbdev);
void kbase_pm_callback_resume(struct kbase_device *kbdev);

void platform_term(struct kbase_device *kbdev);
#endif /* _MALI_KBASE_RUNTIME_PM_H_ */
