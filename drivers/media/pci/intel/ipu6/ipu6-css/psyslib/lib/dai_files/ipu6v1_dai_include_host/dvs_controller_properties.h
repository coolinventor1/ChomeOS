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
#ifndef _dvs_controller_properties_h_
#define _dvs_controller_properties_h_

/* Generated with DAI generator 1.3.0 */

#include <dai/dai_assert.h>
#include <dai/dai_device_access_types.h>
#include <dai/dai_device_info_types.h>
#include <dai/dai_subsystem_property.h>
#include "dai_ipu_top_devices.h"
#include "device_property_types.h"
#include "dvs_controller_properties_types.h"
/* returns a reference to a list of property structs using device ID and the global get_properties function */
static inline const dai_dev_dvs_controller_property_t *
_dai_dvs_controller_get_properties(void)
{
	return dai_subsystem_get_properties()->device_user_properties->all_dvs_controller_properties;
}

/* get property _hwp_level_num for a device of type dvs_controller */
static inline dai_property_value_t
dai_dvs_controller_get__hwp_level_num(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_DVS_CONTROLLER_INSTANCES);
	return _dai_dvs_controller_get_properties()->_hwp_level_num[dev];
}

/* get property implementation for a device of type dvs_controller */
static inline dai_property_value_t
dai_dvs_controller_get_implementation(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_DVS_CONTROLLER_INSTANCES);
	return _dai_dvs_controller_get_properties()->implementation[dev];
}

#endif /* _dvs_controller_properties_h_ */
