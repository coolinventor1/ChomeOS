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
#ifndef _bbgdc4_properties_h_
#define _bbgdc4_properties_h_

/* Generated with DAI generator 1.3.0 */

#include <dai/dai_assert.h>
#include <dai/dai_device_access_types.h>
#include <dai/dai_device_info_types.h>
#include <dai/dai_subsystem_property.h>
#include "bbgdc4_properties_types.h"
#include "dai_ipu_top_devices.h"
#include "device_property_types.h"
/* returns a reference to a list of property structs using device ID and the global get_properties function */
static inline const dai_dev_bbgdc4_property_t *
_dai_bbgdc4_get_properties(void)
{
	return dai_subsystem_get_properties()->device_user_properties->all_bbgdc4_properties;
}

/* get property ack_address_bits for a device of type bbgdc4 */
static inline dai_property_value_t
dai_bbgdc4_get_ack_address_bits(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BBGDC4_INSTANCES);
	return _dai_bbgdc4_get_properties()->ack_address_bits[dev];
}

/* get property ack_fifo_lat for a device of type bbgdc4 */
static inline dai_property_value_t
dai_bbgdc4_get_ack_fifo_lat(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BBGDC4_INSTANCES);
	return _dai_bbgdc4_get_properties()->ack_fifo_lat[dev];
}

/* get property ack_fifo_size for a device of type bbgdc4 */
static inline dai_property_value_t
dai_bbgdc4_get_ack_fifo_size(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BBGDC4_INSTANCES);
	return _dai_bbgdc4_get_properties()->ack_fifo_size[dev];
}

/* get property ack_pid_bits for a device of type bbgdc4 */
static inline dai_property_value_t
dai_bbgdc4_get_ack_pid_bits(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BBGDC4_INSTANCES);
	return _dai_bbgdc4_get_properties()->ack_pid_bits[dev];
}

/* get property ack_pid_idx for a device of type bbgdc4 */
static inline dai_property_value_t
dai_bbgdc4_get_ack_pid_idx(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BBGDC4_INSTANCES);
	return _dai_bbgdc4_get_properties()->ack_pid_idx[dev];
}

/* get property ack_sid_bits for a device of type bbgdc4 */
static inline dai_property_value_t
dai_bbgdc4_get_ack_sid_bits(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BBGDC4_INSTANCES);
	return _dai_bbgdc4_get_properties()->ack_sid_bits[dev];
}

/* get property ack_sid_idx for a device of type bbgdc4 */
static inline dai_property_value_t
dai_bbgdc4_get_ack_sid_idx(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BBGDC4_INSTANCES);
	return _dai_bbgdc4_get_properties()->ack_sid_idx[dev];
}

/* get property acknowledge_port_id for a device of type bbgdc4 */
static inline dai_property_value_t
dai_bbgdc4_get_acknowledge_port_id(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BBGDC4_INSTANCES);
	return _dai_bbgdc4_get_properties()->acknowledge_port_id[dev];
}

/* get property bamem_address_bits for a device of type bbgdc4 */
static inline dai_property_value_t
dai_bbgdc4_get_bamem_address_bits(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BBGDC4_INSTANCES);
	return _dai_bbgdc4_get_properties()->bamem_address_bits[dev];
}

/* get property bamem_stride_bits for a device of type bbgdc4 */
static inline dai_property_value_t
dai_bbgdc4_get_bamem_stride_bits(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BBGDC4_INSTANCES);
	return _dai_bbgdc4_get_properties()->bamem_stride_bits[dev];
}

/* get property cmd_fifo_lat for a device of type bbgdc4 */
static inline dai_property_value_t
dai_bbgdc4_get_cmd_fifo_lat(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BBGDC4_INSTANCES);
	return _dai_bbgdc4_get_properties()->cmd_fifo_lat[dev];
}

/* get property cmd_fifo_size for a device of type bbgdc4 */
static inline dai_property_value_t
dai_bbgdc4_get_cmd_fifo_size(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BBGDC4_INSTANCES);
	return _dai_bbgdc4_get_properties()->cmd_fifo_size[dev];
}

/* get property data_port_id for a device of type bbgdc4 */
static inline dai_property_value_t
dai_bbgdc4_get_data_port_id(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BBGDC4_INSTANCES);
	return _dai_bbgdc4_get_properties()->data_port_id[dev];
}

/* get property data_slave_id for a device of type bbgdc4 */
static inline dai_property_value_t
dai_bbgdc4_get_data_slave_id(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BBGDC4_INSTANCES);
	return _dai_bbgdc4_get_properties()->data_slave_id[dev];
}

/* get property elements_per_vector for a device of type bbgdc4 */
static inline dai_property_value_t
dai_bbgdc4_get_elements_per_vector(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BBGDC4_INSTANCES);
	return _dai_bbgdc4_get_properties()->elements_per_vector[dev];
}

/* get property gmem_addr_offset for a device of type bbgdc4 */
static inline dai_property_value_t
dai_bbgdc4_get_gmem_addr_offset(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BBGDC4_INSTANCES);
	return _dai_bbgdc4_get_properties()->gmem_addr_offset[dev];
}

/* get property gmem_capacity for a device of type bbgdc4 */
static inline dai_property_value_t
dai_bbgdc4_get_gmem_capacity(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BBGDC4_INSTANCES);
	return _dai_bbgdc4_get_properties()->gmem_capacity[dev];
}

/* get property implementation for a device of type bbgdc4 */
static inline dai_property_value_t
dai_bbgdc4_get_implementation(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BBGDC4_INSTANCES);
	return _dai_bbgdc4_get_properties()->implementation[dev];
}

/* get property max_bits_per_element for a device of type bbgdc4 */
static inline dai_property_value_t
dai_bbgdc4_get_max_bits_per_element(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BBGDC4_INSTANCES);
	return _dai_bbgdc4_get_properties()->max_bits_per_element[dev];
}

/* get property memory_capacity for a device of type bbgdc4 */
static inline dai_property_value_t
dai_bbgdc4_get_memory_capacity(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BBGDC4_INSTANCES);
	return _dai_bbgdc4_get_properties()->memory_capacity[dev];
}

/* get property native_cioraccept for a device of type bbgdc4 */
static inline dai_property_value_t
dai_bbgdc4_get_native_cioraccept(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BBGDC4_INSTANCES);
	return _dai_bbgdc4_get_properties()->native_cioraccept[dev];
}

/* get property num_reg_channels for a device of type bbgdc4 */
static inline dai_property_value_t
dai_bbgdc4_get_num_reg_channels(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BBGDC4_INSTANCES);
	return _dai_bbgdc4_get_properties()->num_reg_channels[dev];
}

#endif /* _bbgdc4_properties_h_ */
