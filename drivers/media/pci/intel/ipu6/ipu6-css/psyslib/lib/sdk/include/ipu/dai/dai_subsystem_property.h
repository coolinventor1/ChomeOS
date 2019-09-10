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

#ifndef DAI_SUBSYSTEM_PROPERTY_H_
#define DAI_SUBSYSTEM_PROPERTY_H_

#include "dai_types.h"
#include "dai_subsystem_property_types.h"

#include <vied/vied_subsystem_access_types.h>

/** @cond DOXYGEN_SKIP_MACROS */
#ifdef __VIED_CELL
#define _DAI_SUBSYSTEM_PROPERTY_INLINE static inline
#else
#if defined(CFG_DAI_SUBSYSTEM_PROPERTY_LIB_IMPL)
#define _DAI_SUBSYSTEM_PROPERTY_INLINE
#else
#define _DAI_SUBSYSTEM_PROPERTY_INLINE static inline
#include "dai_subsystem_property_impl.h"
#endif
#endif
/** @endcond */

/**
 * @brief retrieve properties for a subsystem
 *
 * 	This function is used by generated DAI code to access the correct
 * 	properties for the specified subsystem ID.
 *
 * @return		reference to property table
 */
_DAI_SUBSYSTEM_PROPERTY_INLINE
const dai_subsystem_properties_t *
dai_subsystem_get_properties(void);

#ifndef __VIED_CELL
_DAI_SUBSYSTEM_PROPERTY_INLINE
void dai_set_active_subsystem_properties(vied_subsystem_t ssid);
#endif

#endif  /* DAI_SUBSYSTEM_PROPERTY_H_ */
