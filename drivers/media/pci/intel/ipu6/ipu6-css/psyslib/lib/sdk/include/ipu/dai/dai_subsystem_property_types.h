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

/**
 * @file
 * @brief Internally used in the DAI property interface
 */

#ifndef DAI_SUBSYSTEM_PROPERTY_TYPES_H_
#define DAI_SUBSYSTEM_PROPERTY_TYPES_H_

#include <dai/dai_device_info_types.h>

/**
 * \brief a struct containing the subsystem properties
 *
 *	This struct contains references to the common and user properties of a
 *	subsystem.
 */
typedef struct dai_subsystem_properties_s {
	const unsigned int device_num_types;				//!< number of device types
	const unsigned int * const device_num_instances;		//!< reference to a list with number of instances per type
	const unsigned int * const * const device_num_slave_ports;	//!< reference to a list with number of slave ports per type and device instance
	const unsigned int * const * const device_num_master_ports;	//!< reference to a list with number of master ports per type and device instance
	const unsigned int * const * const device_num_memories;		//!< reference to a list with number of memories per type and device instance
	const unsigned int * const device_num_registerbanks;		//!< reference to a list with number of registerbank types per device type
	const unsigned int * const * const device_num_registers;	//!< reference to a list with number of registers per type and registerbank types
	const struct dai_device_user_properties_s * const device_user_properties;	//!< reference to user properties
} dai_subsystem_properties_t;

#endif  /* DAI_SUBSYSTEM_PROPERTY_TYPES_H_ */
