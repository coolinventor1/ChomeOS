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
#ifndef _bbgdc4_properties_types_h_
#define _bbgdc4_properties_types_h_

/* Generated with DAI generator 1.3.0 */

#include <dai/dai_device_info_types.h>
/* type definition for a struct that holds lists of all properties for devices of type 'CustomDeviceType bbgdc4 (0 instances, 1 derived types)' */
struct dai_dev_bbgdc4_property_s {
	const dai_property_value8_t * const ack_address_bits;
	const dai_property_value8_t * const ack_fifo_lat;
	const dai_property_value8_t * const ack_fifo_size;
	const dai_property_value8_t * const ack_pid_bits;
	const dai_property_value8_t * const ack_pid_idx;
	const dai_property_value8_t * const ack_sid_bits;
	const dai_property_value8_t * const ack_sid_idx;
	const dai_property_value8_t * const acknowledge_port_id;
	const dai_property_value8_t * const bamem_address_bits;
	const dai_property_value8_t * const bamem_stride_bits;
	const dai_property_value8_t * const cmd_fifo_lat;
	const dai_property_value8_t * const cmd_fifo_size;
	const dai_property_value8_t * const data_port_id;
	const dai_property_value8_t * const data_slave_id;
	const dai_property_value8_t * const elements_per_vector;
	const dai_property_value16_t * const gmem_addr_offset;
	const dai_property_value16_t * const gmem_capacity;
	const dai_property_value8_t * const implementation;
	const dai_property_value8_t * const max_bits_per_element;
	const dai_property_value16_t * const memory_capacity;
	const dai_property_value8_t * const native_cioraccept;
	const dai_property_value8_t * const num_reg_channels;
};
typedef struct dai_dev_bbgdc4_property_s dai_dev_bbgdc4_property_t;

#endif /* _bbgdc4_properties_types_h_ */
