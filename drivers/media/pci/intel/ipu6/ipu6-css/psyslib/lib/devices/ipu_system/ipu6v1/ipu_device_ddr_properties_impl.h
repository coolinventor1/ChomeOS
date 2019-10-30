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

#ifndef __IPU_DEVICE_DDR_PROPERTIES_IMPL_H
#define __IPU_DEVICE_DDR_PROPERTIES_IMPL_H

/* define properties for DDR memories in isys_tb */

#include "ipu_device_ddr_properties_struct.h"
#include "ipu_device_ddr_properties_defs.h"
#include "ipu_device_ddr_devices.h"


static const struct ipu_device_ddr_properties_s ipu_device_ddr_properties[IPU_DEVICE_NUM_DDRS] = {
	{
		IPU_DEVICE_DDR_HOST_ADDRESS,	/* address from host */
		IPU_DEVICE_DDR_SUBSYSTEM_ADDRESS,	/* address from subsystems */
		IPU_DEVICE_DDR_SIZE		/* memory size in bytes */
	},
	{
		IPU_DEVICE_IMR_HOST_ADDRESS,	/* address from host */
		IPU_DEVICE_IMR_SUBSYSTEM_ADDRESS,	/* address from subsystems */
		IPU_DEVICE_IMR_SIZE		/* memory size in bytes */
	}
};

#endif /* __IPU_DEVICE_DDR_PROPERTIES_IMPL_H */
