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
 * @brief General header files for type definitions
 */

#ifndef DAI_TYPES_H_
#define DAI_TYPES_H_

/** Types shared by DAI interfaces */

#if defined(__KERNEL__)
#include <linux/types.h>
#else
#include <stdint.h>
#endif

/** \brief An address within a DAI subsystem
 *
 * This will eventually replace the dai_memory_address_t and  dai_subsystem_address_t
 */
typedef uint32_t dai_address_t;

/** \brief Master port id */
typedef int dai_master_port_id_t;

/**
 * \brief Require the existence of a certain type
 *
 * This macro can be used in interface header files to ensure that
 * an implementation define type with a specified name exists.
 */
#define _DAI_REQUIRE_TYPE(T) enum { _DAI_SIZEOF_##T = sizeof(T) }

#endif  /* DAI_TYPES_H_ */
