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
 * @brief Internally used, defines subsystem functions to use on the host
 */

#ifndef DAI_SYSTEM_H_
#define DAI_SYSTEM_H_

#ifdef __VIED_CELL
#error host-only interface
#endif

#include <stddef.h>
#include "dai_system_types.h"
#include "dai_device_access_types.h"

/** @cond DOXYGEN_SKIP_MACROS */
#if defined(CFG_DAI_SYSTEM_LIB_IMPL)
#define _DAI_SYSTEM_INLINE
#else
#define _DAI_SYSTEM_INLINE static inline
#include "dai_system_impl.h"
#endif
/** @endcond */

/**
 * @brief Initialization
 *
 *	This function is used by host code to initialize the
 *	subsystem. It sets the base address for subsystem
 *	access.
 *
 * @param[in] ssid	subsystem id
 * @return		nothing
 */
_DAI_SYSTEM_INLINE
void dai_subsystem_access_initialize(dai_subsystem_t ssid);

/**
 * @brief Initialization of default system
 *
 *	This function is used by host code to initialize the
 *	subsystem. It sets the base address for subsystem
 *	access.
 *
 * @return		nothing
 */
_DAI_SYSTEM_INLINE
void dai_subsystem_access_initialize_default(void);

/**
 * @brief Memory allocation
 *
 *	This function is used by host code to allocate memory.
 *
 * @param[in] size	size of buffer to allocate
 * @return		pointer to allocated buffer
 */
_DAI_SYSTEM_INLINE
void *dai_system_malloc(size_t size);

/**
 * @brief Memory de-allocation
 *
 * 	This function is used by host code to free allocated memory.
 *
 * @param[in] ptr	pointer to allocated buffer
 * @return		nothing
 */
_DAI_SYSTEM_INLINE
void dai_system_free(void *ptr);

/**
 * @brief retrieve address map for a subsystem
 *
 * 	This function is used by generated DAI code to access the correct
 * 	address map for the currently selected subsystem.
 *
 * @return	reference to address map
 */
_DAI_SYSTEM_INLINE
const dai_internal_route_t * const * const * dai_system_get_address_table(void);

/**
 * @brief get active subsystem
 *
 * 	This function is used to get the current active subsystem.
 *
 * @return	subsystem ID
 */
_DAI_SYSTEM_INLINE
vied_subsystem_t dai_get_active_subsystem(void);

/**
 * @brief set active subsystem
 *
 * 	This function is used to set the current active subsystem.
 *
 * @param[in] subsystem_id	subsystem ID
 * @return			nothing
 */
_DAI_SYSTEM_INLINE
void dai_set_active_subsystem(vied_subsystem_t subsystem_id);

#endif  /* DAI_SYSTEM_H_ */
