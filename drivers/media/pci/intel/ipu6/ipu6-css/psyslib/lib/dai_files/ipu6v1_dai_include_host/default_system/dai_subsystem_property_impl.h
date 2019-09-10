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
#ifndef _default_system_dai_subsystem_property_impl_h_
#define _default_system_dai_subsystem_property_impl_h_

/* Generated with DAI generator 1.3.0 */

#include <dai/dai_subsystem_property.h>
#include <dai/dai_subsystem_property_types.h>
#include <dai/dai_system_types.h>
#include "dai_ipu_top_device_info.h"
/**
 * WARNING
 *
 * This is a default implementation of the subsystem interface.
 *
 * It can only be used when there is a single subsystem.
 *
 * For multi-subsystem access, the developer of the system has to provide this
 * file and define the mapping between subsystem ID and address/property
 * tables.
 *
 * MP 2015-April-15
 */


#if defined(__KERNEL__)
#include <linux/types.h>
#else
#include <stdlib.h>
#include <stdio.h>
#endif

#ifndef SSID
#define SSID 0x0
#endif

_DAI_SUBSYSTEM_PROPERTY_INLINE
const dai_subsystem_properties_t * dai_subsystem_get_properties(void)
{
	return &dai_ipu_top_properties;
}

_DAI_SUBSYSTEM_PROPERTY_INLINE
void dai_set_active_subsystem_properties(dai_subsystem_t ssid)
{
	(void) ssid;
	return;
}


#endif /* _default_system_dai_subsystem_property_impl_h_ */
