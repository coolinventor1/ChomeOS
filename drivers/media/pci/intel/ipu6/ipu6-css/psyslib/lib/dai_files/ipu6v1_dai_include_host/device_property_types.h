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
#ifndef _device_property_types_h_
#define _device_property_types_h_

/* Generated with DAI generator 1.3.0 */

/* system to device type property mapping */
struct dai_device_user_properties_s {
	const struct dai_dev_bb_output_formatter_property_s * const all_bb_output_formatter_properties;
	const struct dai_dev_bbgdc4_property_s * const all_bbgdc4_properties;
	const struct dai_dev_bbpolyphase_scaler_property_s * const all_bbpolyphase_scaler_properties;
	const struct dai_dev_bbtnr_property_s * const all_bbtnr_properties;
	const struct dai_dev_cell_property_s * const all_cell_properties;
	const struct dai_dev_dfm_property_s * const all_dfm_properties;
	const struct dai_dev_dvs_controller_property_s * const all_dvs_controller_properties;
	const struct dai_dev_mbr_property_s * const all_mbr_properties;
	const struct dai_dev_vec_to_str_v3_property_s * const all_vec_to_str_v3_properties;
	const struct dai_dev_wpt_property_s * const all_wpt_properties;
};
typedef struct dai_device_user_properties_s dai_device_user_properties_t;

#endif /* _device_property_types_h_ */
