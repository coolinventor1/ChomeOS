/*
 * Support for Intel Camera Imaging ISP subsystem.
 * Copyright (c) 2010 - 2018, Intel Corporation.
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 *
 * This program is distributed in the hope it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 */

#ifndef __IPU_DEVICE_BUTTRESS_PROPERTIES_H
#define __IPU_DEVICE_BUTTRESS_PROPERTIES_H

#include "ipu_device_buttress_properties_struct.h"

enum ipu_device_buttress_security_ctl_bits {
	IPU_DEVICE_BUTTRESS_SECURITY_MODE_BIT = 16
};

enum ipu_device_buttress_secure_touch_bits {
	IPU_DEVICE_BUTTRESS_SECURE_TOUCH_BIT = 31
};

enum ipu_device_buttress_pwr_status_bits {
	IPU_DEVICE_BUTTRESS_PWR_STATUS_IS_PWR_STATUS_0 = 3,
	IPU_DEVICE_BUTTRESS_PWR_STATUS_IS_PWR_STATUS_1 = 4,
	IPU_DEVICE_BUTTRESS_PWR_STATUS_PS_PWR_STATUS_0 = 6,
	IPU_DEVICE_BUTTRESS_PWR_STATUS_PS_PWR_STATUS_1 = 7
};

#define IPU_DEVICE_BUTTRESS_FW_BASE_SHIFT 10


#endif /* __IPU_DEVICE_BUTTRESS_PROPERTIES_H */
