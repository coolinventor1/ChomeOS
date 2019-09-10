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
/* Generated file - please do not edit. */

#ifndef _IPU_DEVICE_DDR_PROPERTIES_DEFS_H_
#define _IPU_DEVICE_DDR_PROPERTIES_DEFS_H_
#define IPU_DEVICE_DDR_CAPACITY 0x3800000
#define IPU_DEVICE_DDR_WIDTH 0x200
#define IPU_DEVICE_DDR_HOST_ADDRESS 0x100000000ULL
#define IPU_DEVICE_DDR_SUBSYSTEM_ADDRESS IPU_DEVICE_DDR_HOST_ADDRESS
#define IPU_DEVICE_DDR_SIZE ((unsigned int)IPU_DEVICE_DDR_CAPACITY * (IPU_DEVICE_DDR_WIDTH / 8))
#define IPU_DEVICE_IMR_CAPACITY 0x400000
#define IPU_DEVICE_IMR_WIDTH 0x200
#define IPU_DEVICE_IMR_HOST_ADDRESS 0x200000000ULL
#define IPU_DEVICE_IMR_SUBSYSTEM_ADDRESS IPU_DEVICE_IMR_HOST_ADDRESS
#define IPU_DEVICE_IMR_SIZE (IPU_DEVICE_IMR_CAPACITY * (IPU_DEVICE_IMR_WIDTH / 8))
#endif /* _IPU_DEVICE_DDR_PROPERTIES_DEFS_H_ */

