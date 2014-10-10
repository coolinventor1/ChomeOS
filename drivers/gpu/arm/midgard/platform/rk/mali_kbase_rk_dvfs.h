/* 
 * Rockchip SoC Mali-T764 DVFS driver
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software FoundatIon.
 */

#ifndef _KBASE_DVFS_H_
#define _KBASE_DVFS_H_

#ifdef CONFIG_MALI_MIDGARD_DVFS
#define MALI_DVFS_TIME_INTERVAL		1

struct kbase_rk_dvfs_threshold_info {
	u32 min_threshold;
	u32 max_threshold;
};
struct kbase_rk_dvfs_status {
	struct workqueue_struct *dvfs_wq;
	struct work_struct dvfs_work;
	struct kbase_rk_dvfs_threshold_info *threshold_tbl;
	struct kbase_rk *parent;
	unsigned int threshold_table_length;
	unsigned int utilisation;
	spinlock_t dvfs_spinlock;
};

#define ROCKCHIP_PM_POLICY_PERFORMANCE 0
#define ROCKCHIP_PM_POLICY_NORMAL 1
int kbase_rk_dvfs_init(struct kbase_device *kbdev);
void kbase_rk_dvfs_term(struct kbase_device *kbdev);
#else
static inline int kbase_rk_dvfs_init(struct kbase_device *kbdev)
{
	return 0;
}
static inline void kbase_rk_dvfs_term(struct kbase_device *kbdev)
{
}
#endif
#endif		/*_KBASE_DVFS_H_*/
