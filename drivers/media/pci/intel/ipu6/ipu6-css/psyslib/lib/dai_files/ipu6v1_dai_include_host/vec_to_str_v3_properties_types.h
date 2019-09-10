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
#ifndef _vec_to_str_v3_properties_types_h_
#define _vec_to_str_v3_properties_types_h_

/* Generated with DAI generator 1.3.0 */

#include <dai/dai_device_info_types.h>
/* type definition for a struct that holds lists of all properties for devices of type 'CustomDeviceType vec_to_str_v3 (0 instances, 1 derived types)' */
struct dai_dev_vec_to_str_v3_property_s {
	const dai_property_value8_t * const hwp_ack_cmd_range;
	const dai_property_value8_t * const hwp_ack_fifo_depth;
	const dai_property_value8_t * const hwp_cmd_fifo_depth;
	const dai_property_value8_t * const hwp_nof_bufs;
	const dai_property_value8_t * const hwp_nof_strm_comps;
	const dai_property_value8_t * const hwp_pif_output_support;
	const dai_property_value8_t * const hwp_strm_comp_w;
	const dai_property_value8_t * const hwp_strm_fifo_depth;
	const dai_property_value8_t * const hwp_vec_comp_w;
	const dai_property_value8_t * const implementation;
};
typedef struct dai_dev_vec_to_str_v3_property_s dai_dev_vec_to_str_v3_property_t;

#endif /* _vec_to_str_v3_properties_types_h_ */
