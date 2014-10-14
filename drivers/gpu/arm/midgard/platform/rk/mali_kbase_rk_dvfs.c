/*
 * Rockchip SoC Mali-T764 DVFS driver
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software FoundatIon.
 */

#include <linux/cpufreq.h>
#include <linux/pm_opp.h>

#include "mali_kbase_rk.h"
#include "mali_kbase_rk_dvfs.h"
#include <mali_kbase_pm.h>

struct kbase_rk_dvfs_threshold {
	u32 min;
	u32 max;
};

static const struct kbase_rk_dvfs_threshold kbase_rk_dvfs_threshold_table[] = {
	{ 0, 50 },
	{ 20, 40 },
	{ 20, 40 },
	{ 20, 40 },
	{ 20, 100 }
};

static void kbase_rk_dvfs_event_proc(struct work_struct *w)
{
	struct kbase_rk_dvfs_status *status =
		container_of(w, struct kbase_rk_dvfs_status, dvfs_work);
	struct kbase_rk *kbase_rk =
		container_of(status, struct kbase_rk, dvfs_status);
	struct kbase_device *kbdev = kbase_rk->kbdev;
	const struct kbase_rk_dvfs_threshold *thi = status->threshold_tbl;
	unsigned int utilisation = status->utilisation;
	unsigned int cl = kbase_rk->current_level;

	if ((utilisation > thi[cl].max) && cl < kbase_rk->fv_table_length - 1)
		cl++;
	else if (cl > 0 && utilisation < thi[cl].min)
		cl--;

	kbase_rk_set_level(kbdev, cl);
}

int kbase_platform_dvfs_event(struct kbase_device *kbdev, u32 utilisation)
{
	struct kbase_rk *kbase_rk = kbdev->platform_context;
	unsigned long flags;
	bool ret;

	spin_lock_irqsave(&kbase_rk->dvfs_status.dvfs_spinlock, flags);
	kbase_rk->dvfs_status.utilisation = utilisation;
	spin_unlock_irqrestore(&kbase_rk->dvfs_status.dvfs_spinlock, flags);

	ret = schedule_work(&kbase_rk->dvfs_status.dvfs_work);

	return MALI_TRUE;
}

int kbase_rk_dvfs_init(struct kbase_device *kbdev)
{
	struct kbase_rk *kbase_rk = kbdev->platform_context;

	if (ARRAY_SIZE(kbase_rk_dvfs_threshold_table) !=
	    kbase_rk->fv_table_length) {
		dev_err(kbdev->dev, "threshold_table_length error\n");
		return -EINVAL;
	}

	kbase_rk->dvfs_status.threshold_tbl = kbase_rk_dvfs_threshold_table;
	INIT_WORK(&kbase_rk->dvfs_status.dvfs_work, kbase_rk_dvfs_event_proc);
	spin_lock_init(&kbase_rk->dvfs_status.dvfs_spinlock);

	return 0;
}

void kbase_rk_dvfs_term(struct kbase_device *kbdev)
{
	struct kbase_rk *kbase_rk = kbdev->platform_context;

	kbase_rk->dvfs_status.threshold_tbl = NULL;
	kbase_rk->dvfs_status.utilisation = 0;
}
