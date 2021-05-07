/* SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __CCCI_MODEM_H__
#define __CCCI_MODEM_H__

#include "ccci_common.h"

enum CCCI_RUNTIME_FEATURE_SUPPORT_TYPE {
	CCCI_FEATURE_NOT_EXIST = 0,
	CCCI_FEATURE_NOT_SUPPORT = 1,
	CCCI_FEATURE_MUST_SUPPORT = 2,
	CCCI_FEATURE_OPTIONAL_SUPPORT = 3,
	CCCI_FEATURE_SUPPORT_BACKWARD_COMPAT = 4,
};

enum MD_CCCI_RUNTIME_FEATURE_ID {
	RT_ID_MD_PORT_ENUM = 0,
	RT_ID_SAP_PORT_ENUM,
	RT_ID_MAX,
};

struct ccci_feature_support {
	u8 support_mask:4;
	u8 version:4;
};

#define FEATURE_COUNT 64
#define MD_FEATURE_QUERY_PATTERN 0x49434343
#define AP_FEATURE_QUERY_PATTERN 0x43434349
#define CCCI_AP_RUNTIME_RESERVED_SIZE 120
#define CCCI_MD_RUNTIME_RESERVED_SIZE 152

enum hif_ex_stage {
	HIF_EX_INIT = 0,	/* interrupt */
	HIF_EX_ACK,		/* AP->MD */
	HIF_EX_INIT_DONE,	/* polling */
	HIF_EX_CLEARQ_DONE,	/* interrupt */
	HIF_EX_CLEARQ_ACK,	/* AP->MD */
	HIF_EX_ALLQ_RESET,	/* polling */
};

struct ccci_runtime_feature {
	u8 feature_id;	/* for debug only */
	struct ccci_feature_support support_info;
	u8 reserved[2];
	u32 data_len;
	u8 data[];
};

#endif
