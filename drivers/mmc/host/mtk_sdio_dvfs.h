/*
 * Copyright (c) 2014-2015 MediaTek Inc.
 * Author: Yong.Mao <yong.mao@mediatek.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#ifndef __MTK_SDIO_DVFS_H__
#define __MTK_SDIO_DVFS_H__

#define MTK_SDIO_SUPPORT_DVFS

#ifdef MTK_SDIO_SUPPORT_DVFS
#define HIGH_VOLTAGE 1125000
#define LOWER_VOLTAGE 1000000

#define MAX_SUPPORT_VOLTAGE_NUM 2
#define MAX_MMC_NUM 4

struct sdio_tuned_parameters {
	u32	rise_cmdrdly;
	u32	fall_cmdrdly;
	u32	rise_datrrdly;
	u32	fall_datrrdly;
};

struct mmc_info {
	struct mmc_host			*mmc;
	bool				tuned[MAX_SUPPORT_VOLTAGE_NUM];
	struct sdio_tuned_parameters	paras[MAX_SUPPORT_VOLTAGE_NUM];
};

void sdio_prepare_for_vcore_change(void);
void sdio_notified_for_vcore_changed(int voltage);
#endif

#endif
