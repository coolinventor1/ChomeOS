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
#ifndef _cell_properties_types_h_
#define _cell_properties_types_h_

/* Generated with DAI generator 1.3.0 */

#include <dai/dai_device_info_types.h>
/* type definition for a struct that holds lists of all properties for devices of type 'CustomDeviceType cell (0 instances, 3 derived types)' */
struct dai_dev_cell_property_s {
	const dai_property_value32_t * const control_register;
	const dai_property_value32_t * const * const first_base_address_register;
	const dai_property_value32_t * const icache_master_port;
	const dai_property_value32_t * const icache_segment_size;
	const dai_property_value32_t * const * const memory_slave_port;
	const dai_property_value8_t * const * const num_base_address_registers;
	const dai_property_value32_t * const * const preferred_master_ports;
	const dai_property_value8_t * const program_memory_width;
	const dai_property_value32_t * const start_register;
	const dai_property_value32_t * const status_control_slave_port;
};
typedef struct dai_dev_cell_property_s dai_dev_cell_property_t;

#endif /* _cell_properties_types_h_ */
