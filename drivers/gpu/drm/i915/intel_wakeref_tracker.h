/* SPDX-License-Identifier: MIT */
/*
 * Copyright © 2019 Intel Corporation
 */

#ifndef INTEL_WAKEREF_TRACKER_H
#define INTEL_WAKEREF_TRACKER_H

#include <linux/spinlock.h>
#include <linux/stackdepot.h>

typedef depot_stack_handle_t intel_wakeref_t;

struct intel_wakeref_tracker {
	spinlock_t lock;

	depot_stack_handle_t last_acquire;
	depot_stack_handle_t last_release;

	depot_stack_handle_t *owners;
	unsigned long count;
};

#endif /* INTEL_WAKEREF_TRACKER_H */
