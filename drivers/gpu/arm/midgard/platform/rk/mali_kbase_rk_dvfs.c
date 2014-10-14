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

struct kbase_rk_dvfs_threshold_info g_threshold_info_tbl[] = {
	{ 0, 50 },
	{ 20, 40 },
	{ 20, 40 },
	{ 20, 40 },
	{ 20, 100 }
};

static void mali_dvfs_event_proc(struct work_struct *w)
{
	struct kbase_rk_dvfs_status *status =
		container_of(w, struct kbase_rk_dvfs_status, dvfs_work);
	struct kbase_rk *kbase_rk = status->parent;
	struct kbase_device *kbdev = kbase_rk->kbdev;
	struct kbase_rk_dvfs_threshold_info *thi = status->threshold_tbl;
	unsigned int cl = kbase_rk->current_level;
	unsigned int utilisation = status->utilisation;
	unsigned int policy;
	static int level_down_time;
	static int level_up_time;
	unsigned long flags;

	if (!kbase_pm_metrics_is_active(kbdev))
		return;

	spin_lock_irqsave(&status->dvfs_spinlock, flags);

	policy = ROCKCHIP_PM_POLICY_NORMAL;
	if (ROCKCHIP_PM_POLICY_PERFORMANCE == policy) {
		cl = kbase_rk->fv_table_length - 1;
	} else {
		if ((utilisation > thi[cl].max_threshold) &&
		    cl < kbase_rk->fv_table_length - 1) {
			level_up_time++;
			if (level_up_time == MALI_DVFS_TIME_INTERVAL) {
				cl++;
				level_up_time = 0;
			}
			level_down_time = 0;
		} else if (cl > 0 && utilisation <
			   thi[cl].min_threshold) {
			level_down_time++;
			if (level_down_time == MALI_DVFS_TIME_INTERVAL) {
				cl--;
				level_down_time = 0;
			}
			level_up_time = 0;
		} else {
			level_down_time = 0;
			level_up_time = 0;
		}
	}

	spin_unlock_irqrestore(&status->dvfs_spinlock, flags);
	kbase_rk_set_level(kbdev, cl);
}

int kbase_platform_dvfs_event(struct kbase_device *kbdev, u32 utilisation)
{
	struct kbase_rk *kbase_rk = kbdev->platform_context;
	struct kbase_rk_dvfs_status *status = kbase_rk->dvfs_status;
	unsigned long flags;
	bool ret;

	spin_lock_irqsave(&status->dvfs_spinlock, flags);
	status->utilisation = utilisation;
	spin_unlock_irqrestore(&status->dvfs_spinlock, flags);

	ret = queue_work_on(0, status->dvfs_wq, &status->dvfs_work);
	if (ret)
		return MALI_TRUE;
	else
		return MALI_FALSE;
}

int kbase_rk_dvfs_init(struct kbase_device *kbdev)
{
	struct kbase_rk *kbase_rk = kbdev->platform_context;
	struct kbase_rk_dvfs_status *status;

	status = devm_kzalloc(kbdev->dev, sizeof(*status), GFP_KERNEL);
	if (!status)
		return -ENOMEM;

	kbase_rk->dvfs_status = status;

	status->dvfs_wq = create_singlethread_workqueue("mali_dvfs");
	if (!status->dvfs_wq)
		return -ENOMEM;

	status->threshold_table_length = ARRAY_SIZE(g_threshold_info_tbl);
	if (status->threshold_table_length != kbase_rk->fv_table_length) {
		destroy_workqueue(kbase_rk->dvfs_status->dvfs_wq);
		dev_err(kbdev->dev, "threshold_table_length error\n");
		return -EINVAL;
	}
	status->parent = kbase_rk;
	status->threshold_tbl = g_threshold_info_tbl;
	status->utilisation = 0;
	INIT_WORK(&status->dvfs_work, mali_dvfs_event_proc);
	spin_lock_init(&status->dvfs_spinlock);

	return 0;
}

void kbase_rk_dvfs_term(struct kbase_device *kbdev)
{
	struct kbase_rk *kbase_rk = kbdev->platform_context;

	kbase_rk->dvfs_status->threshold_tbl = NULL;
	kbase_rk->dvfs_status->threshold_table_length = 0;
	kbase_rk->dvfs_status->utilisation = 0;
	kbase_rk->dvfs_status->parent = NULL;
	if (kbase_rk->dvfs_status->dvfs_wq)
		destroy_workqueue(kbase_rk->dvfs_status->dvfs_wq);
	kbase_rk->dvfs_status->dvfs_wq = NULL;
}
