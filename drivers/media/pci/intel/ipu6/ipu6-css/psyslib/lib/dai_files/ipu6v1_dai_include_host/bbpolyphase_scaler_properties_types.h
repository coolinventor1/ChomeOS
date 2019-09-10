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
#ifndef _bbpolyphase_scaler_properties_types_h_
#define _bbpolyphase_scaler_properties_types_h_

/* Generated with DAI generator 1.3.0 */

#include <dai/dai_device_info_types.h>
/* type definition for a struct that holds lists of all properties for devices of type 'CustomDeviceType bbpolyphase_scaler (0 instances, 1 derived types)' */
struct dai_dev_bbpolyphase_scaler_property_s {
	const dai_property_value8_t * const cmd_bits;
	const dai_property_value8_t * const cmd_buffer_bits;
	const dai_property_value8_t * const cmd_buffer_idx;
	const dai_property_value8_t * const cmd_cmd_bits;
	const dai_property_value8_t * const cmd_cmd_idx;
	const dai_property_value8_t * const cmd_fifo_lat;
	const dai_property_value8_t * const cmd_fifo_size;
	const dai_property_value8_t * const cmd_height_bits;
	const dai_property_value8_t * const cmd_height_idx;
	const dai_property_value8_t * const cmd_pid_bits;
	const dai_property_value8_t * const cmd_pid_idx;
	const dai_property_value8_t * const cmd_pin_bits;
	const dai_property_value8_t * const cmd_pin_idx;
	const dai_property_value8_t * const cmd_sid_bits;
	const dai_property_value8_t * const cmd_sid_idx;
	const dai_property_value8_t * const cmd_width_bits;
	const dai_property_value8_t * const cmd_width_idx;
	const dai_property_value8_t * const context_port_id;
	const dai_property_value8_t * const control_port_id;
	const dai_property_value8_t * const elements_per_vector;
	const dai_property_value8_t * const implementation;
	const dai_property_value8_t * const input_data_bpp;
	const dai_property_value8_t * const input_port_id;
	const dai_property_value8_t * const inter_data_bpp;
	const dai_property_value8_t * const inter_port_id;
	const dai_property_value8_t * const max_bits_per_coef;
	const dai_property_value8_t * const num_phases;
	const dai_property_value8_t * const num_pins;
	const dai_property_value8_t * const num_polyphase_taps;
	const dai_property_value8_t * const out_fifo_lat;
	const dai_property_value8_t * const output_data_bpp;
	const dai_property_value8_t * const output_port_id;
	const dai_property_value8_t * const * const pin_params;
	const dai_property_value8_t * const pixels_per_cycle;
	const dai_property_value8_t * const protocol_data_width;
};
typedef struct dai_dev_bbpolyphase_scaler_property_s dai_dev_bbpolyphase_scaler_property_t;

#endif /* _bbpolyphase_scaler_properties_types_h_ */
