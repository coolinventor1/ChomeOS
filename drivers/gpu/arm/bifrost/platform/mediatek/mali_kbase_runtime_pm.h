/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright 2022 Google LLC. */

#ifndef _MALI_KBASE_RUNTIME_PM_H_
#define _MALI_KBASE_RUNTIME_PM_H_

#include <linux/pm_domain.h>
#include <mali_kbase.h>
#include <mali_kbase_defs.h>

struct mfg_base {
	struct clk_bulk_data *clks;
	int num_clks;
	void __iomem *g_mfg_base;
	bool is_powered;
};

/**
 * mt_platform_context:		Struct that stores the MediaTek platform specific
 *				private data.
 *
 * @num_pm_domains:		The number of GPU power domains.
 * @mfg:			The MFG structure.
 */
struct mt_platform_context {
	/* Power domain */
	unsigned long num_pm_domains;

	/* MFG */
	struct mfg_base mfg;
};

void kbase_pm_domain_term(struct kbase_device *kbdev);
int kbase_pm_callback_runtime_init(struct kbase_device *kbdev);
void kbase_pm_callback_runtime_term(struct kbase_device *kbdev);
int kbase_pm_callback_runtime_on(struct kbase_device *kbdev);
void kbase_pm_callback_runtime_off(struct kbase_device *kbdev);

void platform_term(struct kbase_device *kbdev);
#endif /* _MALI_KBASE_RUNTIME_PM_H_ */
