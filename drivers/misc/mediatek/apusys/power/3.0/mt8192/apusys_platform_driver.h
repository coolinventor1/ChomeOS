/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2021 MediaTek Inc.
 */

#ifndef _APUSYS_PLATFORM_DRIVER_H_
#define _APUSYS_PLATFORM_DRIVER_H_

#include <linux/platform_device.h>

#include "apusys_power_user.h"
#include "apusys_power_debug.h"
#include "apu_power_table.h"

int _init_platform_resource(struct platform_device *pdev);
void _uninit_platform_resource(struct platform_device *pdev);
void _apu_device_set_opp(struct apusys_power_device *apusys_power, enum DVFS_USER user, uint8_t opp);
int _apu_device_power_off(struct apusys_power_device *apusys_power, enum DVFS_USER user);
int _apu_device_power_on(struct apusys_power_device *apusys_power, enum DVFS_USER user);
bool _check_power_status(enum DVFS_USER user);
void _trigger_apusys_power_task(struct task_struct *power_task_handle);
#endif
