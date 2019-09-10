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

#ifndef DAI_DEVICE_ACCESS_IMPL_H_
#define DAI_DEVICE_ACCESS_IMPL_H_

#include <dai/dai_assert.h>

/* Address calculation functions */
static inline
dai_address_t _dai_get_address_in_bank(const dai_device_route_t *route,
				       dai_device_regbank_id_t bank, int bank_index,
				       dai_device_reg_id_t reg)
{
	dai_address_t slave_addr        = route->slave_address;
	dai_address_t bank_addr         = route->bank_address_map[bank].bank_address;
	dai_address_t bank_stride       = bank_index*route->bank_address_map[bank].bank_stride;
	dai_address_t res = slave_addr + bank_addr + bank_stride + reg;
#ifdef ICG_OS_ASSERT
	dai_assert(INVALID_ADDRESS != slave_addr);
	dai_assert(INVALID_ADDRESS != bank_addr);
#endif
	return res;
}

static inline
dai_address_t _dai_get_address(const dai_device_route_t *route,
			       dai_address_t offset)
{
	dai_address_t res = route->slave_address + offset;
#ifdef ICG_OS_ASSERT
	dai_assert(INVALID_ADDRESS != route->slave_address);
#endif
	return res;
}

static inline
dai_address_t _dai_get_register_address(const dai_device_route_t *route,
					dai_device_reg_id_t reg)
{
	dai_address_t offset = route->address_map[reg];
	dai_address_t res = route->slave_address + offset;
#ifdef ICG_OS_ASSERT
	dai_assert(INVALID_ADDRESS != route->slave_address);
	dai_assert(INVALID_ADDRESS != offset);
#endif
	return res;
}

static inline
dai_address_t _dai_get_memory_address(const dai_device_route_t *route,
				      dai_device_memory_id_t mem,
				      dai_address_t mem_offset)
{
	dai_address_t mem_from_slave = route->address_map[mem];
	dai_address_t res = route->slave_address + mem_from_slave + mem_offset;
#ifdef ICG_OS_ASSERT
	dai_assert(INVALID_ADDRESS != route->slave_address);
	dai_assert(INVALID_ADDRESS != mem_from_slave);
#endif
	return res;
}

#ifdef __VIED_CELL
#include "cell/dai_device_access_impl.h"
#else
#include "host/dai_device_access_impl.h"
#include "host/dai_device_access_event_queue_impl.h"
#include "host/dai_device_access_external_config_impl.h"
#include "host/dai_device_access_external_data_impl.h"
#include "host/dai_device_access_internal_config_impl.h"
#include "host/dai_device_access_internal_data_impl.h"
#endif

#endif  /* DAI_DEVICE_ACCESS_IMPL_H_ */
