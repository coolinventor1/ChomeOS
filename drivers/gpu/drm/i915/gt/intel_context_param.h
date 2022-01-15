/* SPDX-License-Identifier: MIT */
/*
 * Copyright © 2019 Intel Corporation
 */

#ifndef INTEL_CONTEXT_PARAM_H
#define INTEL_CONTEXT_PARAM_H

#include <linux/types.h>
<<<<<<< HEAD   (ac9f0f UPSTREAM: ath11k: add support for WCN6855 hw2.1)

#include "intel_context.h"
=======
>>>>>>> BRANCH (feb7a4 Merge tag 'irq-msi-2022-01-13' of git://git.kernel.org/pub/s)

#include "intel_context.h"

static inline void
intel_context_set_watchdog_us(struct intel_context *ce, u64 timeout_us)
{
	ce->watchdog.timeout_us = timeout_us;
}

static inline int
intel_context_set_watchdog_us(struct intel_context *ce, u64 timeout_us)
{
	ce->watchdog.timeout_us = timeout_us;
	return 0;
}

#endif /* INTEL_CONTEXT_PARAM_H */
