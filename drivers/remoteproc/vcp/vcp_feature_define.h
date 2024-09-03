/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2020 MediaTek Inc.
 */

#ifndef __VCP_FEATURE_DEFINE_H__
#define __VCP_FEATURE_DEFINE_H__

#include "vcp.h"

/* vcp platform configs*/
#define VCP_BOOT_TIME_OUT_MONITOR        (0)
#define VCP_RESERVED_MEM                 (1)
#define VCP_LOGGER_ENABLE                (0)

/* vcp rescovery feature option*/
#define VCP_RECOVERY_SUPPORT             (0)

/* vcp EMI_MPU setting info */
#define VCP_EMI_MPU_REGION_ID       (30)
#define VCP_DOMAIN_ID               (13)
#define AP_DOMAIN_ID                (0)

/* vcp aed definition*/
#define VCP_AED_STR_LEN                  (512)
#define VCP_CHECK_AED_STR_LEN(func, offset) ({\
	int ret; ret = func; ((ret > 0) && ((ret + offset) < (VCP_AED_STR_LEN - 1))) ? ret : 0; })

#define VCPSYS_CORE0                     0
#define VCPSYS_CORE1                     1

/* vcp Core ID definition */
enum vcp_core_id {
	VCP_ID          = 0,
	VCP_A_ID        = 0,
	MMUP_ID         = 1,
	VCP_CORE_TOTAL  = 2,
};

struct vcp_feature_tb {
	uint32_t feature;
	enum vcp_core_id core_id;
	uint32_t enable;
	uint32_t sys_id; /* run at which subsys? */
};

extern struct vcp_feature_tb feature_table[NUM_FEATURE_ID];

#endif


