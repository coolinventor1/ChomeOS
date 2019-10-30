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

#ifndef __IPU_DEVICE_DDR_PROPERTIES_STRUCT_H
#define __IPU_DEVICE_DDR_PROPERTIES_STRUCT_H

/* data type definitions for DDR */

struct ipu_device_ddr_properties_s {
	/* this data structure lists all properties of the DDR */
	const unsigned long long host_address;
	const unsigned long long subsystem_address;
	const unsigned int size;
};

#endif /* __IPU_DEVICE_DDR_PROPERTIES_STRUCT_H */
