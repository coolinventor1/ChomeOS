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
 * @brief Defines types for the DAI property interface
 */

#ifndef DAI_DEVICE_INFO_TYPES_H_
#define DAI_DEVICE_INFO_TYPES_H_

#if defined(__KERNEL__)
#include <linux/types.h>
#else
#include <stdlib.h>
#include <stdint.h>
#endif


typedef uint32_t dai_property_value_t;		//!< type definition for property value
typedef uint8_t  dai_property_value8_t;		//!< type definition for an 8 bit property value
typedef uint16_t dai_property_value16_t;	//!< type definition for a 16 bit property value
typedef uint32_t dai_property_value32_t;	//!< type definition for a 32 bit property value

#endif  /* DAI_DEVICE_INFO_TYPES_H_ */
