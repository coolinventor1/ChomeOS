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
#ifndef _cell_properties_h_
#define _cell_properties_h_

/* Generated with DAI generator 1.3.0 */

#include <dai/dai_assert.h>
#include <dai/dai_device_access_types.h>
#include <dai/dai_device_info_types.h>
#include <dai/dai_subsystem_property.h>
#include "cell_properties_types.h"
#include "cell_regmem.h"
#include "dai_ipu_top_devices.h"
#include "device_property_types.h"
#include "device_types_master_ports.h"
/* returns a reference to a list of property structs using device ID and the global get_properties function */
static inline const dai_dev_cell_property_t *
_dai_cell_get_properties(void)
{
	return dai_subsystem_get_properties()->device_user_properties->all_cell_properties;
}

/* get property control_register for a device of type cell */
static inline dai_property_value_t
dai_cell_get_control_register(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_CELL_INSTANCES);
	return _dai_cell_get_properties()->control_register[dev];
}

/* get property first_base_address_register for a device of type cell */
static inline dai_property_value_t
dai_cell_get_first_base_address_register(dai_device_id_t dev, dai_device_port_id_t index)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_CELL_INSTANCES);
	dai_assert(index < NUM_DAI_CELL_MASTERS);
	return _dai_cell_get_properties()->first_base_address_register[dev][index];
}

/* get property icache_master_port for a device of type cell */
static inline dai_property_value_t
dai_cell_get_icache_master_port(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_CELL_INSTANCES);
	return _dai_cell_get_properties()->icache_master_port[dev];
}

/* get property icache_segment_size for a device of type cell */
static inline dai_property_value_t
dai_cell_get_icache_segment_size(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_CELL_INSTANCES);
	return _dai_cell_get_properties()->icache_segment_size[dev];
}

/* get property memory_slave_port for a device of type cell */
static inline dai_property_value_t
dai_cell_get_memory_slave_port(dai_device_id_t dev, dai_device_memory_id_t index)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_CELL_INSTANCES);
	dai_assert(index < NUM_DAI_CELL_MEMORY_ID);
	return _dai_cell_get_properties()->memory_slave_port[dev][index];
}

/* get property num_base_address_registers for a device of type cell */
static inline dai_property_value_t
dai_cell_get_num_base_address_registers(dai_device_id_t dev, dai_device_port_id_t index)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_CELL_INSTANCES);
	dai_assert(index < NUM_DAI_CELL_MASTERS);
	return _dai_cell_get_properties()->num_base_address_registers[dev][index];
}

/* get property preferred_master_ports for a device of type cell */
static inline dai_property_value_t
dai_cell_get_preferred_master_ports(dai_device_id_t dev, int index)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_CELL_INSTANCES);
	return _dai_cell_get_properties()->preferred_master_ports[dev][index];
}

/* get property program_memory_width for a device of type cell */
static inline dai_property_value_t
dai_cell_get_program_memory_width(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_CELL_INSTANCES);
	return _dai_cell_get_properties()->program_memory_width[dev];
}

/* get property start_register for a device of type cell */
static inline dai_property_value_t
dai_cell_get_start_register(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_CELL_INSTANCES);
	return _dai_cell_get_properties()->start_register[dev];
}

/* get property status_control_slave_port for a device of type cell */
static inline dai_property_value_t
dai_cell_get_status_control_slave_port(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_CELL_INSTANCES);
	return _dai_cell_get_properties()->status_control_slave_port[dev];
}

#endif /* _cell_properties_h_ */
