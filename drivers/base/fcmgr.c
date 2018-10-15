// SPDX-License-Identifier: GPL-2.0
/*
 * Frequency constraint manager.
 *
 * Copyright (C) 2018 Google, Inc.
 */

#include <linux/fcmgr.h>
#include <linux/idr.h>
#include <linux/mutex.h>
#include <linux/slab.h>

struct freq_constraint {
	unsigned long min;
	unsigned long max;
	enum FreqConstraintType type;
};

struct freq_constraint_set {
	struct idr idr;
	struct mutex lock;
};

struct freq_pair {
	unsigned long min;
	unsigned long max;
};

struct freq_constraint_set *fcmgr_create_constraint_set(void)
{
	struct freq_constraint_set *fcs;

	fcs = kmalloc(sizeof(*fcs), GFP_KERNEL);
	if (!fcs)
		return NULL;

	idr_init(&fcs->idr);
	mutex_init(&fcs->lock);

	return fcs;
}
EXPORT_SYMBOL_GPL(fcmgr_create_constraint_set);

void fcmgr_free_constraint_set(struct freq_constraint_set *fcs)
{
	idr_destroy(&fcs->idr);
	mutex_destroy(&fcs->lock);
	kfree(fcs);
}
EXPORT_SYMBOL_GPL(fcmgr_free_constraint_set);

int fcmgr_add_constraint(struct freq_constraint_set *fcs,
			 enum FreqConstraintType type,
			 unsigned long min_freq, unsigned long max_freq)
{
	struct freq_constraint *fc;
	int id;

	if (type > FREQ_CONSTRAINT_MAX_TYPE)
		return -EINVAL;

	if (min_freq > max_freq)
		return -EINVAL;

	fc = kmalloc(sizeof(*fc), GFP_KERNEL);
	if (!fc)
		return -ENOMEM;

	fc->min = min_freq;
	fc->max = max_freq;
	fc->type = type;

	mutex_lock(&fcs->lock);
	id = idr_alloc(&fcs->idr, fc, 0, 500, GFP_KERNEL);
	mutex_unlock(&fcs->lock);

	return id;
}
EXPORT_SYMBOL_GPL(fcmgr_add_constraint);

int fcmgr_update_constraint(struct freq_constraint_set *fcs, int constraint_id,
			    unsigned long min_freq, unsigned long max_freq)
{
	struct freq_constraint *fc;

	if (min_freq > max_freq)
		return -EINVAL;

	mutex_lock(&fcs->lock);

	fc = idr_find(&fcs->idr, constraint_id);
	if (!fc) {
		mutex_unlock(&fcs->lock);
		return -EINVAL;
	}

	fc->min = min_freq;
	fc->max = max_freq;

	mutex_unlock(&fcs->lock);

	return 0;
}
EXPORT_SYMBOL_GPL(fcmgr_update_constraint);

static int __fcmgr_remove_constraint(struct freq_constraint_set *fcs,
				     int constraint_id)
{
	idr_remove(&fcs->idr, constraint_id);
	return 0;
}

int fcmgr_remove_constraint(struct freq_constraint_set *fcs, int constraint_id)
{
	int rc;

	mutex_lock(&fcs->lock);
	rc = __fcmgr_remove_constraint(fcs, constraint_id);
	mutex_unlock(&fcs->lock);

	return rc;
}
EXPORT_SYMBOL_GPL(fcmgr_remove_constraint);

void fcmgr_get_compound_constraint(struct freq_constraint_set *fcs,
				   struct compound_freq_constraint *constraint)
{
	struct freq_pair limits[FREQ_CONSTRAINT_NUM_TYPES];
	struct freq_constraint *fc;
	int t, id;
	unsigned long min, max;

	for (t = 0; t < FREQ_CONSTRAINT_NUM_TYPES; t++) {
		limits[t].min = FREQ_CONSTRAINT_NO_MIN;
		limits[t].max = FREQ_CONSTRAINT_NO_MAX;
	}

	mutex_lock(&fcs->lock);

	idr_for_each_entry(&fcs->idr, fc, id) {
		if (fc->min > limits[fc->type].min)
			limits[fc->type].min = fc->min;

		if (fc->max < limits[fc->type].max)
			limits[fc->type].max = fc->max;
	}

	/**
	 * resolve possible 'internal' conflicts for each constraint type,
	 * the max limit wins over the min.
	 */
	for (t = 0; t < FREQ_CONSTRAINT_NUM_TYPES; t++)
		if (limits[t].min > limits[t].max)
			limits[t].min = limits[t].max;

	/**
	 * thermal constraints are always honored, adjust conflicting other
	 * constraints.
	 */
	for (t = FREQ_CONSTRAINT_POWER; t < FREQ_CONSTRAINT_NUM_TYPES; t++) {
		if (limits[t].min > limits[FREQ_CONSTRAINT_THERMAL].max)
			limits[t].min = FREQ_CONSTRAINT_NO_MIN;

		if (limits[t].max < limits[FREQ_CONSTRAINT_THERMAL].min)
			limits[t].max = FREQ_CONSTRAINT_NO_MAX;
	}

	/* allow userspace to overwrite power constraints */
	if (limits[FREQ_CONSTRAINT_POWER].min > limits[FREQ_CONSTRAINT_USER].max)
		limits[FREQ_CONSTRAINT_POWER].min = FREQ_CONSTRAINT_NO_MIN;

	if (limits[FREQ_CONSTRAINT_POWER].max < limits[FREQ_CONSTRAINT_USER].min)
		limits[FREQ_CONSTRAINT_POWER].max = FREQ_CONSTRAINT_NO_MAX;

	min = FREQ_CONSTRAINT_NO_MIN;
	max = FREQ_CONSTRAINT_NO_MAX;

	for (t = 0; t < FREQ_CONSTRAINT_NUM_TYPES; t++) {
		min = max(min, limits[t].min);
		max = min(max, limits[t].max);
	}

	constraint->min = min;
	constraint->max = max;

	mutex_unlock(&fcs->lock);
}
EXPORT_SYMBOL_GPL(fcmgr_get_compound_constraint);
