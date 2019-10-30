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

#ifndef __IPU_DEVICE_DDR_PROPERTIES_H
#define __IPU_DEVICE_DDR_PROPERTIES_H

#include "storage_class.h"

/* DDR constants interface file */

STORAGE_CLASS_INLINE unsigned long long
ipu_device_ddr_host_address(const unsigned int ddr_id);

STORAGE_CLASS_INLINE unsigned long long
ipu_device_ddr_subsystem_address(const unsigned int ddr_id);

STORAGE_CLASS_INLINE unsigned int
ipu_device_ddr_size(const unsigned int ddr_id);

#include "ipu_device_ddr_properties_func.h"

#endif /* __IPU_DEVICE_DDR_PROPERTIES_H */

