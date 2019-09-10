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
#ifndef _dai_internal_routes_ipu_top_sp_control_tile_ps_sp_h_
#define _dai_internal_routes_ipu_top_sp_control_tile_ps_sp_h_

/* Generated with DAI generator 1.3.0 */

#ifdef DAI_INTERNAL_ROUTE_IPU_TOP_DEFINED
#error internal route already defined! Read the documentation at goto.intel.com/icg-os-docs
#endif
#define DAI_INTERNAL_ROUTE_IPU_TOP_DEFINED

#include <dai/dai_assert.h>
#include <dai/dai_device_access.h>
#include <dai/dai_device_access_types.h>
#include <dai/dai_subsystem_property.h>
#include <dai/dai_subsystem_property_types.h>
#include "dai_internal_routes_ipu_top_sp_control_tile_ps_sp_functions_impl.h"
#include "dai_internal_routes_ipu_top_sp_control_tile_ps_sp_impl.h"
#include "dai_ipu_top_device_info.h"
#include "dai_ipu_top_devices.h"
#include "device_types.h"
/* Handles to the internal routes per device types */
extern const dai_internal_route_t * const * const dai_ipu_top_sp_control_tile_ps_sp_device_types[NUM_DAI_DEVICE_TYPES];

static inline const dai_device_t *
_dai_device_get_handle(dai_type_id_t type_id, dai_device_id_t device_id)
{
	dai_assert(device_id < NUM_DAI_IPU_TOP_CELL_INSTANCES);
	return (dai_device_t*) dai_ipu_top_sp_control_tile_ps_sp_device_types[type_id][device_id];
}

static inline const dai_subsystem_properties_t *
dai_subsystem_get_properties(void)
{
	return &dai_ipu_top_properties;
}

#endif /* _dai_internal_routes_ipu_top_sp_control_tile_ps_sp_h_ */
