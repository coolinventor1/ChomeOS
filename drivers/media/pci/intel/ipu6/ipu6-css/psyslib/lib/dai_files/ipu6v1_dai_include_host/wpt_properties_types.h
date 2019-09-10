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
#ifndef _wpt_properties_types_h_
#define _wpt_properties_types_h_

/* Generated with DAI generator 1.3.0 */

#include <dai/dai_device_info_types.h>
/* type definition for a struct that holds lists of all properties for devices of type 'CustomDeviceType wpt (0 instances, 5 derived types)' */
struct dai_dev_wpt_property_s {
	const dai_property_value8_t * const implementation;
	const dai_property_value8_t * const native_cio2_dblock;
	const dai_property_value8_t * const native_cioraccept;
	const dai_property_value8_t * const native_ciosrmd;
	const dai_property_value8_t * const num_watch_points;
	const dai_property_value8_t * const trace_ddren_bit;
	const dai_property_value8_t * const trace_depth;
	const dai_property_value8_t * const trace_entry_depth;
	const dai_property_value8_t * const trace_npken_bit;
};
typedef struct dai_dev_wpt_property_s dai_dev_wpt_property_t;

#endif /* _wpt_properties_types_h_ */
