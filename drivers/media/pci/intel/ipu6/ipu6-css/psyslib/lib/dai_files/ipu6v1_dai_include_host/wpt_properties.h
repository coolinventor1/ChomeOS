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
#ifndef _wpt_properties_h_
#define _wpt_properties_h_

/* Generated with DAI generator 1.3.0 */

#include <dai/dai_assert.h>
#include <dai/dai_device_access_types.h>
#include <dai/dai_device_info_types.h>
#include <dai/dai_subsystem_property.h>
#include "dai_ipu_top_devices.h"
#include "device_property_types.h"
#include "wpt_properties_types.h"
/* returns a reference to a list of property structs using device ID and the global get_properties function */
static inline const dai_dev_wpt_property_t *
_dai_wpt_get_properties(void)
{
	return dai_subsystem_get_properties()->device_user_properties->all_wpt_properties;
}

/* get property implementation for a device of type wpt */
static inline dai_property_value_t
dai_wpt_get_implementation(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_WPT_INSTANCES);
	return _dai_wpt_get_properties()->implementation[dev];
}

/* get property native_cio2_dblock for a device of type wpt */
static inline dai_property_value_t
dai_wpt_get_native_cio2_dblock(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_WPT_INSTANCES);
	return _dai_wpt_get_properties()->native_cio2_dblock[dev];
}

/* get property native_cioraccept for a device of type wpt */
static inline dai_property_value_t
dai_wpt_get_native_cioraccept(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_WPT_INSTANCES);
	return _dai_wpt_get_properties()->native_cioraccept[dev];
}

/* get property native_ciosrmd for a device of type wpt */
static inline dai_property_value_t
dai_wpt_get_native_ciosrmd(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_WPT_INSTANCES);
	return _dai_wpt_get_properties()->native_ciosrmd[dev];
}

/* get property num_watch_points for a device of type wpt */
static inline dai_property_value_t
dai_wpt_get_num_watch_points(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_WPT_INSTANCES);
	return _dai_wpt_get_properties()->num_watch_points[dev];
}

/* get property trace_ddren_bit for a device of type wpt */
static inline dai_property_value_t
dai_wpt_get_trace_ddren_bit(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_WPT_INSTANCES);
	return _dai_wpt_get_properties()->trace_ddren_bit[dev];
}

/* get property trace_depth for a device of type wpt */
static inline dai_property_value_t
dai_wpt_get_trace_depth(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_WPT_INSTANCES);
	return _dai_wpt_get_properties()->trace_depth[dev];
}

/* get property trace_entry_depth for a device of type wpt */
static inline dai_property_value_t
dai_wpt_get_trace_entry_depth(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_WPT_INSTANCES);
	return _dai_wpt_get_properties()->trace_entry_depth[dev];
}

/* get property trace_npken_bit for a device of type wpt */
static inline dai_property_value_t
dai_wpt_get_trace_npken_bit(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_WPT_INSTANCES);
	return _dai_wpt_get_properties()->trace_npken_bit[dev];
}

#endif /* _wpt_properties_h_ */
