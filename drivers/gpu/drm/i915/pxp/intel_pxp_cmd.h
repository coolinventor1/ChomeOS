/* SPDX-License-Identifier: MIT */
/*
 * Copyright(c) 2020, Intel Corporation. All rights reserved.
 */

#ifndef __INTEL_PXP_CMD_H__
#define __INTEL_PXP_CMD_H__

<<<<<<< HEAD   (ac9f0f UPSTREAM: ath11k: add support for WCN6855 hw2.1)
#include <linux/bits.h>
#include <linux/types.h>

struct intel_pxp;

int intel_pxp_terminate_sessions(struct intel_pxp *pxp, long mask);

static inline int intel_pxp_terminate_session(struct intel_pxp *pxp, u32 id)
{
	return intel_pxp_terminate_sessions(pxp, BIT(id));
}
=======
#include <linux/types.h>

struct intel_pxp;

int intel_pxp_terminate_session(struct intel_pxp *pxp, u32 idx);
>>>>>>> BRANCH (feb7a4 Merge tag 'irq-msi-2022-01-13' of git://git.kernel.org/pub/s)

#endif /* __INTEL_PXP_CMD_H__ */
