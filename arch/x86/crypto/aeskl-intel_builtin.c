// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2023, Google LLC
 */

#include <linux/atomic.h>

static atomic_t aeskl_active;

bool aeskl_is_active(void)
{
	return !!atomic_read(&aeskl_active);
}

void aeskl_mark_active(void)
{
	atomic_set(&aeskl_active, 1);
}
