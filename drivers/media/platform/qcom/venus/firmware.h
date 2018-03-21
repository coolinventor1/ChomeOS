/*
 * Copyright (C) 2017 Linaro Ltd.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 and
 * only version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 */
#ifndef __VENUS_FIRMWARE_H__
#define __VENUS_FIRMWARE_H__

#define VENUS_PAS_ID			9
#define VENUS_FW_MEM_SIZE		(6 * SZ_1M)
#define VENUS_MAX_MEM_REGION 0xE0000000

struct device;

int venus_boot(struct device *dev, const char *fwname);
int venus_boot_noTZ(struct venus_core *core, const char *fwname);
int venus_shutdown(struct device *dev);
int venus_shutdown_noTZ(struct venus_core *core);
void venus_reset_hw(struct venus_core *core);
#endif
