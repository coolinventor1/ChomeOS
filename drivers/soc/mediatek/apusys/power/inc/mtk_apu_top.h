/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2024 MediaTek Inc.
 */
#ifndef __MTK_APU_TOP_H__
#define __MTK_APU_TOP_H__

#include <linux/platform_device.h>

struct apupwr_plat_data {
	int (*plat_aputop_pb)(struct platform_device *pdev);
	int (*plat_aputop_rm)(struct platform_device *pdev);
};

extern const struct apupwr_plat_data mt8196_plat_data;

#endif
