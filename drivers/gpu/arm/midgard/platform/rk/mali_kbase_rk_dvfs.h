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

struct kbase_rk_dvfs_status {
	struct work_struct dvfs_work;
	const struct kbase_rk_dvfs_threshold *threshold_tbl;
	unsigned int utilisation;
	spinlock_t dvfs_spinlock;
};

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
struct kbase_rk_dvfs_status {
};

#endif
#endif		/*_KBASE_DVFS_H_*/
