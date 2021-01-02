/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2021 MediaTek Inc.
 */

#ifndef _APUSYS_POWER_H_
#define _APUSYS_POWER_H_

#include <linux/platform_device.h>
#include "apusys_power_internal.h"
#include "apusys_power_user.h"

/******************************************************
 * for apusys power platform device API
 ******************************************************/

// keep power data for vpu, mdla engine driver (per core usage)
struct apu_dev_power_data {
	int dev_type;
	int dev_core;
	void *pdata;
};

/* APUSYS Common Usage */
extern bool apusys_power_check(void);
extern int apu_power_device_register(enum DVFS_USER, struct platform_device *pdev);
extern void apu_power_device_unregister(enum DVFS_USER);
extern int apu_power_callback_device_register(enum POWER_CALLBACK_USER user,
		void (*power_on_callback)(void *para),
		void (*power_off_callback)(void *para));
extern void apu_power_callback_device_unregister(enum POWER_CALLBACK_USER user);
extern bool apu_get_power_on_status(enum DVFS_USER user);

extern int aputop_power_on(struct apusys_power_device *apusys_power);
extern int aputop_power_off(struct apusys_power_device *apusys_power);
extern int apu_device_power_on(struct apusys_power_device *apusys_power, enum DVFS_USER);
extern int apu_device_power_off(struct apusys_power_device *apusys_power, enum DVFS_USER);
extern void apu_device_set_opp(struct apusys_power_device *apusys_power,
		enum DVFS_USER user, uint8_t opp);

#endif
