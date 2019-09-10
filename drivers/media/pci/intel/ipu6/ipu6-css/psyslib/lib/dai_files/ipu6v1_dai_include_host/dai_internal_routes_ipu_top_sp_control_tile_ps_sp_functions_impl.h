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
#ifndef _dai_internal_routes_ipu_top_sp_control_tile_ps_sp_functions_impl_h_
#define _dai_internal_routes_ipu_top_sp_control_tile_ps_sp_functions_impl_h_

/* Generated with DAI generator 1.3.0 */

#include <dai/dai_assert.h>
#include "device_types_master_ports.h"
#include "external_access.h"
#include "external_access_sp_control_ps_impl.h"
static inline uint8_t
dai_event_queue_load_8(const dai_device_route_t *route, dai_address_t addr)
{
	uint8_t data = 0;
	(void)route;
	(void)addr;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_event_queue_load_8 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
	return data;
}

static inline uint16_t
dai_event_queue_load_16(const dai_device_route_t *route, dai_address_t addr)
{
	uint16_t data = 0;
	(void)route;
	(void)addr;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_event_queue_load_16 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
	return data;
}

static inline uint32_t
dai_event_queue_load_32(const dai_device_route_t *route, dai_address_t addr)
{
	dai_address_t address = _dai_get_address(route, addr);
	uint32_t data = 0;
	OP___schedule();
	data = cell_external_load_32(DAI_CELL_QMT_OP, address);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_event_queue_load_32\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_QMT_OP);
	#endif
	return data;
}

static inline void
dai_event_queue_load(const dai_device_route_t *route, dai_address_t addr, void *data, unsigned int size)
{
	(void)route;
	(void)addr;
	(void)data;
	(void)size;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_event_queue_load on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

static inline void
dai_event_queue_store_8(const dai_device_route_t *route, dai_address_t addr, uint8_t data)
{
	(void)route;
	(void)addr;
	(void)data;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_event_queue_store_8 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

static inline void
dai_event_queue_store_16(const dai_device_route_t *route, dai_address_t addr, uint16_t data)
{
	(void)route;
	(void)addr;
	(void)data;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_event_queue_store_16 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

static inline void
dai_event_queue_store_32(const dai_device_route_t *route, dai_address_t addr, uint32_t data)
{
	dai_address_t address = _dai_get_address(route, addr);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_event_queue_store_32\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_QMT_OP);
	#endif
	cell_external_store_32(DAI_CELL_QMT_OP, address, data);
	OP___schedule();
}

static inline void
dai_event_queue_store(const dai_device_route_t *route, dai_address_t addr, const void *data, unsigned int size)
{
	(void)route;
	(void)addr;
	(void)data;
	(void)size;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_event_queue_store on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

static inline uint32_t
dai_event_queue_reg_load_32(const dai_device_route_t *route, dai_device_reg_id_t reg)
{
	dai_address_t address = _dai_get_register_address(route, reg);
	uint32_t data = 0;
	OP___schedule();
	data = cell_external_load_32_volatile(DAI_CELL_QMT_OP, address);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_event_queue_reg_load_32\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_QMT_OP);
	#endif
	return data;
}

static inline void
dai_event_queue_reg_store_32(const dai_device_route_t *route, dai_device_reg_id_t reg, uint32_t data)
{
	dai_address_t address = _dai_get_register_address(route, reg);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_event_queue_reg_store_32\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_QMT_OP);
	#endif
	cell_external_store_32_volatile(DAI_CELL_QMT_OP, address, data);
	OP___schedule();
}

static inline uint32_t
dai_event_queue_reg_bank_load_32(const dai_device_route_t *route, dai_device_regbank_id_t bank, int bank_index, dai_device_reg_id_t reg)
{
	dai_address_t address = _dai_get_address_in_bank(route, bank, bank_index, reg);
	uint32_t data = 0;
	OP___schedule();
	data = cell_external_load_32_volatile(DAI_CELL_QMT_OP, address);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_event_queue_reg_bank_load_32\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_QMT_OP);
	#endif
	return data;
}

static inline void
dai_event_queue_reg_bank_store_32(const dai_device_route_t *route, dai_device_regbank_id_t bank, int bank_index, dai_device_reg_id_t reg, uint32_t data)
{
	dai_address_t address = _dai_get_address_in_bank(route, bank, bank_index, reg);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_event_queue_reg_bank_store_32\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_QMT_OP);
	#endif
	cell_external_store_32_volatile(DAI_CELL_QMT_OP, address, data);
	OP___schedule();
}

static inline uint8_t
dai_event_queue_mem_load_8(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr)
{
	uint8_t data = 0;
	(void)route;
	(void)mem;
	(void)addr;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_event_queue_mem_load_8 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
	return data;
}

static inline uint16_t
dai_event_queue_mem_load_16(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr)
{
	uint16_t data = 0;
	(void)route;
	(void)mem;
	(void)addr;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_event_queue_mem_load_16 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
	return data;
}

static inline uint32_t
dai_event_queue_mem_load_32(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr)
{
	dai_address_t address = _dai_get_memory_address(route, mem, addr);
	uint32_t data = 0;
	OP___schedule();
	data = cell_external_load_32(DAI_CELL_QMT_OP, address);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_event_queue_mem_load_32\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_QMT_OP);
	#endif
	return data;
}

static inline void
dai_event_queue_mem_load(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr, void *data, unsigned int size)
{
	(void)route;
	(void)mem;
	(void)addr;
	(void)data;
	(void)size;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_event_queue_mem_load on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

static inline void
dai_event_queue_mem_store_8(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr, uint8_t data)
{
	(void)route;
	(void)mem;
	(void)addr;
	(void)data;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_event_queue_mem_store_8 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

static inline void
dai_event_queue_mem_store_16(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr, uint16_t data)
{
	(void)route;
	(void)mem;
	(void)addr;
	(void)data;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_event_queue_mem_store_16 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

static inline void
dai_event_queue_mem_store_32(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr, uint32_t data)
{
	dai_address_t address = _dai_get_memory_address(route, mem, addr);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_event_queue_mem_store_32\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_QMT_OP);
	#endif
	cell_external_store_32(DAI_CELL_QMT_OP, address, data);
	OP___schedule();
}

static inline void
dai_event_queue_mem_store(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr, const void *data, unsigned int size)
{
	(void)route;
	(void)mem;
	(void)addr;
	(void)data;
	(void)size;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_event_queue_mem_store on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

static inline uint8_t
dai_external_config_load_8(const dai_device_route_t *route, dai_address_t addr)
{
	uint8_t data = 0;
	(void)route;
	(void)addr;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_external_config_load_8 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
	return data;
}

static inline uint16_t
dai_external_config_load_16(const dai_device_route_t *route, dai_address_t addr)
{
	uint16_t data = 0;
	(void)route;
	(void)addr;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_external_config_load_16 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
	return data;
}

static inline uint32_t
dai_external_config_load_32(const dai_device_route_t *route, dai_address_t addr)
{
	dai_address_t address = _dai_get_address(route, addr);
	uint32_t data = 0;
	OP___schedule();
	data = cell_external_load_32(DAI_CELL_CMT_OP, address);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_external_config_load_32\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_CMT_OP);
	#endif
	return data;
}

static inline void
dai_external_config_load(const dai_device_route_t *route, dai_address_t addr, void *data, unsigned int size)
{
	(void)route;
	(void)addr;
	(void)data;
	(void)size;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_external_config_load on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

static inline void
dai_external_config_store_8(const dai_device_route_t *route, dai_address_t addr, uint8_t data)
{
	(void)route;
	(void)addr;
	(void)data;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_external_config_store_8 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

static inline void
dai_external_config_store_16(const dai_device_route_t *route, dai_address_t addr, uint16_t data)
{
	(void)route;
	(void)addr;
	(void)data;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_external_config_store_16 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

static inline void
dai_external_config_store_32(const dai_device_route_t *route, dai_address_t addr, uint32_t data)
{
	dai_address_t address = _dai_get_address(route, addr);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_external_config_store_32\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_CMT_OP);
	#endif
	cell_external_store_32(DAI_CELL_CMT_OP, address, data);
	OP___schedule();
}

static inline void
dai_external_config_store(const dai_device_route_t *route, dai_address_t addr, const void *data, unsigned int size)
{
	(void)route;
	(void)addr;
	(void)data;
	(void)size;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_external_config_store on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

static inline uint32_t
dai_external_config_reg_load_32(const dai_device_route_t *route, dai_device_reg_id_t reg)
{
	dai_address_t address = _dai_get_register_address(route, reg);
	uint32_t data = 0;
	OP___schedule();
	data = cell_external_load_32_volatile(DAI_CELL_CMT_OP, address);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_external_config_reg_load_32\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_CMT_OP);
	#endif
	return data;
}

static inline void
dai_external_config_reg_store_32(const dai_device_route_t *route, dai_device_reg_id_t reg, uint32_t data)
{
	dai_address_t address = _dai_get_register_address(route, reg);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_external_config_reg_store_32\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_CMT_OP);
	#endif
	cell_external_store_32_volatile(DAI_CELL_CMT_OP, address, data);
	OP___schedule();
}

static inline uint32_t
dai_external_config_reg_bank_load_32(const dai_device_route_t *route, dai_device_regbank_id_t bank, int bank_index, dai_device_reg_id_t reg)
{
	dai_address_t address = _dai_get_address_in_bank(route, bank, bank_index, reg);
	uint32_t data = 0;
	OP___schedule();
	data = cell_external_load_32_volatile(DAI_CELL_CMT_OP, address);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_external_config_reg_bank_load_32\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_CMT_OP);
	#endif
	return data;
}

static inline void
dai_external_config_reg_bank_store_32(const dai_device_route_t *route, dai_device_regbank_id_t bank, int bank_index, dai_device_reg_id_t reg, uint32_t data)
{
	dai_address_t address = _dai_get_address_in_bank(route, bank, bank_index, reg);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_external_config_reg_bank_store_32\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_CMT_OP);
	#endif
	cell_external_store_32_volatile(DAI_CELL_CMT_OP, address, data);
	OP___schedule();
}

static inline uint8_t
dai_external_config_mem_load_8(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr)
{
	uint8_t data = 0;
	(void)route;
	(void)mem;
	(void)addr;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_external_config_mem_load_8 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
	return data;
}

static inline uint16_t
dai_external_config_mem_load_16(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr)
{
	uint16_t data = 0;
	(void)route;
	(void)mem;
	(void)addr;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_external_config_mem_load_16 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
	return data;
}

static inline uint32_t
dai_external_config_mem_load_32(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr)
{
	dai_address_t address = _dai_get_memory_address(route, mem, addr);
	uint32_t data = 0;
	OP___schedule();
	data = cell_external_load_32(DAI_CELL_CMT_OP, address);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_external_config_mem_load_32\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_CMT_OP);
	#endif
	return data;
}

static inline void
dai_external_config_mem_load(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr, void *data, unsigned int size)
{
	(void)route;
	(void)mem;
	(void)addr;
	(void)data;
	(void)size;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_external_config_mem_load on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

static inline void
dai_external_config_mem_store_8(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr, uint8_t data)
{
	(void)route;
	(void)mem;
	(void)addr;
	(void)data;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_external_config_mem_store_8 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

static inline void
dai_external_config_mem_store_16(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr, uint16_t data)
{
	(void)route;
	(void)mem;
	(void)addr;
	(void)data;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_external_config_mem_store_16 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

static inline void
dai_external_config_mem_store_32(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr, uint32_t data)
{
	dai_address_t address = _dai_get_memory_address(route, mem, addr);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_external_config_mem_store_32\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_CMT_OP);
	#endif
	cell_external_store_32(DAI_CELL_CMT_OP, address, data);
	OP___schedule();
}

static inline void
dai_external_config_mem_store(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr, const void *data, unsigned int size)
{
	(void)route;
	(void)mem;
	(void)addr;
	(void)data;
	(void)size;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_external_config_mem_store on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

static inline uint8_t
dai_external_data_load_8(const dai_device_route_t *route, dai_address_t addr)
{
	dai_address_t address = _dai_get_address(route, addr);
	uint8_t data = 0;
	OP___schedule();
	data = cell_external_load_8(DAI_CELL_XMT_OP, address);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_external_data_load_8\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_XMT_OP);
	#endif
	return data;
}

static inline uint16_t
dai_external_data_load_16(const dai_device_route_t *route, dai_address_t addr)
{
	dai_address_t address = _dai_get_address(route, addr);
	uint16_t data = 0;
	OP___schedule();
	data = cell_external_load_16(DAI_CELL_XMT_OP, address);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_external_data_load_16\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_XMT_OP);
	#endif
	return data;
}

static inline uint32_t
dai_external_data_load_32(const dai_device_route_t *route, dai_address_t addr)
{
	dai_address_t address = _dai_get_address(route, addr);
	uint32_t data = 0;
	OP___schedule();
	data = cell_external_load_32(DAI_CELL_XMT_OP, address);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_external_data_load_32\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_XMT_OP);
	#endif
	return data;
}

static inline void
dai_external_data_load(const dai_device_route_t *route, dai_address_t addr, void *data, unsigned int size)
{
	dai_address_t address = _dai_get_address(route, addr);
	OP___schedule();
	cell_external_load(DAI_CELL_XMT_OP, address, data, size);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_external_data_load\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_XMT_OP);
	#endif
}

static inline void
dai_external_data_store_8(const dai_device_route_t *route, dai_address_t addr, uint8_t data)
{
	dai_address_t address = _dai_get_address(route, addr);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_external_data_store_8\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_XMT_OP);
	#endif
	cell_external_store_8(DAI_CELL_XMT_OP, address, data);
	OP___schedule();
}

static inline void
dai_external_data_store_16(const dai_device_route_t *route, dai_address_t addr, uint16_t data)
{
	dai_address_t address = _dai_get_address(route, addr);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_external_data_store_16\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_XMT_OP);
	#endif
	cell_external_store_16(DAI_CELL_XMT_OP, address, data);
	OP___schedule();
}

static inline void
dai_external_data_store_32(const dai_device_route_t *route, dai_address_t addr, uint32_t data)
{
	dai_address_t address = _dai_get_address(route, addr);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_external_data_store_32\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_XMT_OP);
	#endif
	cell_external_store_32(DAI_CELL_XMT_OP, address, data);
	OP___schedule();
}

static inline void
dai_external_data_store(const dai_device_route_t *route, dai_address_t addr, const void *data, unsigned int size)
{
	dai_address_t address = _dai_get_address(route, addr);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_external_data_store\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_XMT_OP);
	#endif
	cell_external_store(DAI_CELL_XMT_OP, address, data, size);
	OP___schedule();
}

static inline uint32_t
dai_external_data_reg_load_32(const dai_device_route_t *route, dai_device_reg_id_t reg)
{
	dai_address_t address = _dai_get_register_address(route, reg);
	uint32_t data = 0;
	OP___schedule();
	data = cell_external_load_32_volatile(DAI_CELL_XMT_OP, address);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_external_data_reg_load_32\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_XMT_OP);
	#endif
	return data;
}

static inline void
dai_external_data_reg_store_32(const dai_device_route_t *route, dai_device_reg_id_t reg, uint32_t data)
{
	dai_address_t address = _dai_get_register_address(route, reg);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_external_data_reg_store_32\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_XMT_OP);
	#endif
	cell_external_store_32_volatile(DAI_CELL_XMT_OP, address, data);
	OP___schedule();
}

static inline uint32_t
dai_external_data_reg_bank_load_32(const dai_device_route_t *route, dai_device_regbank_id_t bank, int bank_index, dai_device_reg_id_t reg)
{
	dai_address_t address = _dai_get_address_in_bank(route, bank, bank_index, reg);
	uint32_t data = 0;
	OP___schedule();
	data = cell_external_load_32_volatile(DAI_CELL_XMT_OP, address);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_external_data_reg_bank_load_32\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_XMT_OP);
	#endif
	return data;
}

static inline void
dai_external_data_reg_bank_store_32(const dai_device_route_t *route, dai_device_regbank_id_t bank, int bank_index, dai_device_reg_id_t reg, uint32_t data)
{
	dai_address_t address = _dai_get_address_in_bank(route, bank, bank_index, reg);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_external_data_reg_bank_store_32\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_XMT_OP);
	#endif
	cell_external_store_32_volatile(DAI_CELL_XMT_OP, address, data);
	OP___schedule();
}

static inline uint8_t
dai_external_data_mem_load_8(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr)
{
	dai_address_t address = _dai_get_memory_address(route, mem, addr);
	uint8_t data = 0;
	OP___schedule();
	data = cell_external_load_8(DAI_CELL_XMT_OP, address);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_external_data_mem_load_8\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_XMT_OP);
	#endif
	return data;
}

static inline uint16_t
dai_external_data_mem_load_16(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr)
{
	dai_address_t address = _dai_get_memory_address(route, mem, addr);
	uint16_t data = 0;
	OP___schedule();
	data = cell_external_load_16(DAI_CELL_XMT_OP, address);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_external_data_mem_load_16\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_XMT_OP);
	#endif
	return data;
}

static inline uint32_t
dai_external_data_mem_load_32(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr)
{
	dai_address_t address = _dai_get_memory_address(route, mem, addr);
	uint32_t data = 0;
	OP___schedule();
	data = cell_external_load_32(DAI_CELL_XMT_OP, address);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_external_data_mem_load_32\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_XMT_OP);
	#endif
	return data;
}

static inline void
dai_external_data_mem_load(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr, void *data, unsigned int size)
{
	dai_address_t address = _dai_get_memory_address(route, mem, addr);
	OP___schedule();
	cell_external_load(DAI_CELL_XMT_OP, address, data, size);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_external_data_mem_load\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_XMT_OP);
	#endif
}

static inline void
dai_external_data_mem_store_8(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr, uint8_t data)
{
	dai_address_t address = _dai_get_memory_address(route, mem, addr);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_external_data_mem_store_8\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_XMT_OP);
	#endif
	cell_external_store_8(DAI_CELL_XMT_OP, address, data);
	OP___schedule();
}

static inline void
dai_external_data_mem_store_16(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr, uint16_t data)
{
	dai_address_t address = _dai_get_memory_address(route, mem, addr);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_external_data_mem_store_16\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_XMT_OP);
	#endif
	cell_external_store_16(DAI_CELL_XMT_OP, address, data);
	OP___schedule();
}

static inline void
dai_external_data_mem_store_32(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr, uint32_t data)
{
	dai_address_t address = _dai_get_memory_address(route, mem, addr);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_external_data_mem_store_32\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_XMT_OP);
	#endif
	cell_external_store_32(DAI_CELL_XMT_OP, address, data);
	OP___schedule();
}

static inline void
dai_external_data_mem_store(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr, const void *data, unsigned int size)
{
	dai_address_t address = _dai_get_memory_address(route, mem, addr);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_external_data_mem_store\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_XMT_OP);
	#endif
	cell_external_store(DAI_CELL_XMT_OP, address, data, size);
	OP___schedule();
}

static inline uint8_t
dai_internal_config_load_8(const dai_device_route_t *route, dai_address_t addr)
{
	uint8_t data = 0;
	(void)route;
	(void)addr;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_internal_config_load_8 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
	return data;
}

static inline uint16_t
dai_internal_config_load_16(const dai_device_route_t *route, dai_address_t addr)
{
	uint16_t data = 0;
	(void)route;
	(void)addr;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_internal_config_load_16 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
	return data;
}

static inline uint32_t
dai_internal_config_load_32(const dai_device_route_t *route, dai_address_t addr)
{
	dai_address_t address = _dai_get_address(route, addr);
	uint32_t data = 0;
	OP___schedule();
	data = cell_external_load_32(DAI_CELL_CMT_OP, address);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_internal_config_load_32\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_CMT_OP);
	#endif
	return data;
}

static inline void
dai_internal_config_load(const dai_device_route_t *route, dai_address_t addr, void *data, unsigned int size)
{
	(void)route;
	(void)addr;
	(void)data;
	(void)size;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_internal_config_load on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

static inline void
dai_internal_config_store_8(const dai_device_route_t *route, dai_address_t addr, uint8_t data)
{
	(void)route;
	(void)addr;
	(void)data;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_internal_config_store_8 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

static inline void
dai_internal_config_store_16(const dai_device_route_t *route, dai_address_t addr, uint16_t data)
{
	(void)route;
	(void)addr;
	(void)data;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_internal_config_store_16 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

static inline void
dai_internal_config_store_32(const dai_device_route_t *route, dai_address_t addr, uint32_t data)
{
	dai_address_t address = _dai_get_address(route, addr);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_internal_config_store_32\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_CMT_OP);
	#endif
	cell_external_store_32(DAI_CELL_CMT_OP, address, data);
	OP___schedule();
}

static inline void
dai_internal_config_store(const dai_device_route_t *route, dai_address_t addr, const void *data, unsigned int size)
{
	(void)route;
	(void)addr;
	(void)data;
	(void)size;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_internal_config_store on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

static inline uint32_t
dai_internal_config_reg_load_32(const dai_device_route_t *route, dai_device_reg_id_t reg)
{
	dai_address_t address = _dai_get_register_address(route, reg);
	uint32_t data = 0;
	OP___schedule();
	data = cell_external_load_32_volatile(DAI_CELL_CMT_OP, address);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_internal_config_reg_load_32\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_CMT_OP);
	#endif
	return data;
}

static inline void
dai_internal_config_reg_store_32(const dai_device_route_t *route, dai_device_reg_id_t reg, uint32_t data)
{
	dai_address_t address = _dai_get_register_address(route, reg);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_internal_config_reg_store_32\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_CMT_OP);
	#endif
	cell_external_store_32_volatile(DAI_CELL_CMT_OP, address, data);
	OP___schedule();
}

static inline uint32_t
dai_internal_config_reg_bank_load_32(const dai_device_route_t *route, dai_device_regbank_id_t bank, int bank_index, dai_device_reg_id_t reg)
{
	dai_address_t address = _dai_get_address_in_bank(route, bank, bank_index, reg);
	uint32_t data = 0;
	OP___schedule();
	data = cell_external_load_32_volatile(DAI_CELL_CMT_OP, address);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_internal_config_reg_bank_load_32\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_CMT_OP);
	#endif
	return data;
}

static inline void
dai_internal_config_reg_bank_store_32(const dai_device_route_t *route, dai_device_regbank_id_t bank, int bank_index, dai_device_reg_id_t reg, uint32_t data)
{
	dai_address_t address = _dai_get_address_in_bank(route, bank, bank_index, reg);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_internal_config_reg_bank_store_32\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_CMT_OP);
	#endif
	cell_external_store_32_volatile(DAI_CELL_CMT_OP, address, data);
	OP___schedule();
}

static inline uint8_t
dai_internal_config_mem_load_8(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr)
{
	uint8_t data = 0;
	(void)route;
	(void)mem;
	(void)addr;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_internal_config_mem_load_8 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
	return data;
}

static inline uint16_t
dai_internal_config_mem_load_16(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr)
{
	uint16_t data = 0;
	(void)route;
	(void)mem;
	(void)addr;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_internal_config_mem_load_16 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
	return data;
}

static inline uint32_t
dai_internal_config_mem_load_32(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr)
{
	dai_address_t address = _dai_get_memory_address(route, mem, addr);
	uint32_t data = 0;
	OP___schedule();
	data = cell_external_load_32(DAI_CELL_CMT_OP, address);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_internal_config_mem_load_32\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_CMT_OP);
	#endif
	return data;
}

static inline void
dai_internal_config_mem_load(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr, void *data, unsigned int size)
{
	(void)route;
	(void)mem;
	(void)addr;
	(void)data;
	(void)size;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_internal_config_mem_load on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

static inline void
dai_internal_config_mem_store_8(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr, uint8_t data)
{
	(void)route;
	(void)mem;
	(void)addr;
	(void)data;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_internal_config_mem_store_8 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

static inline void
dai_internal_config_mem_store_16(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr, uint16_t data)
{
	(void)route;
	(void)mem;
	(void)addr;
	(void)data;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_internal_config_mem_store_16 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

static inline void
dai_internal_config_mem_store_32(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr, uint32_t data)
{
	dai_address_t address = _dai_get_memory_address(route, mem, addr);
	#ifdef ICG_OS_DEBUG
	OP___printstring("dai_internal_config_mem_store_32\n") VOLATILE;
	OP___dump(__LINE__, address) VOLATILE;
	OP___dump(__LINE__, data) VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(route->master_port == DAI_CELL_CMT_OP);
	#endif
	cell_external_store_32(DAI_CELL_CMT_OP, address, data);
	OP___schedule();
}

static inline void
dai_internal_config_mem_store(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr, const void *data, unsigned int size)
{
	(void)route;
	(void)mem;
	(void)addr;
	(void)data;
	(void)size;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_internal_config_mem_store on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

static inline uint8_t
dai_internal_data_load_8(const dai_device_route_t *route, dai_address_t addr)
{
	uint8_t data = 0;
	(void)route;
	(void)addr;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_internal_data_load_8 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
	return data;
}

static inline uint16_t
dai_internal_data_load_16(const dai_device_route_t *route, dai_address_t addr)
{
	uint16_t data = 0;
	(void)route;
	(void)addr;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_internal_data_load_16 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
	return data;
}

static inline uint32_t
dai_internal_data_load_32(const dai_device_route_t *route, dai_address_t addr)
{
	uint32_t data = 0;
	(void)route;
	(void)addr;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_internal_data_load_32 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
	return data;
}

static inline void
dai_internal_data_load(const dai_device_route_t *route, dai_address_t addr, void *data, unsigned int size)
{
	(void)route;
	(void)addr;
	(void)data;
	(void)size;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_internal_data_load on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

static inline void
dai_internal_data_store_8(const dai_device_route_t *route, dai_address_t addr, uint8_t data)
{
	(void)route;
	(void)addr;
	(void)data;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_internal_data_store_8 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

static inline void
dai_internal_data_store_16(const dai_device_route_t *route, dai_address_t addr, uint16_t data)
{
	(void)route;
	(void)addr;
	(void)data;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_internal_data_store_16 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

static inline void
dai_internal_data_store_32(const dai_device_route_t *route, dai_address_t addr, uint32_t data)
{
	(void)route;
	(void)addr;
	(void)data;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_internal_data_store_32 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

static inline void
dai_internal_data_store(const dai_device_route_t *route, dai_address_t addr, const void *data, unsigned int size)
{
	(void)route;
	(void)addr;
	(void)data;
	(void)size;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_internal_data_store on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

static inline uint32_t
dai_internal_data_reg_load_32(const dai_device_route_t *route, dai_device_reg_id_t reg)
{
	uint32_t data = 0;
	(void)route;
	(void)reg;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_internal_data_reg_load_32 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
	return data;
}

static inline void
dai_internal_data_reg_store_32(const dai_device_route_t *route, dai_device_reg_id_t reg, uint32_t data)
{
	(void)route;
	(void)reg;
	(void)data;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_internal_data_reg_store_32 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

static inline uint32_t
dai_internal_data_reg_bank_load_32(const dai_device_route_t *route, dai_device_regbank_id_t bank, int bank_index, dai_device_reg_id_t reg)
{
	uint32_t data = 0;
	(void)route;
	(void)bank;
	(void)bank_index;
	(void)reg;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_internal_data_reg_bank_load_32 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
	return data;
}

static inline void
dai_internal_data_reg_bank_store_32(const dai_device_route_t *route, dai_device_regbank_id_t bank, int bank_index, dai_device_reg_id_t reg, uint32_t data)
{
	(void)route;
	(void)bank;
	(void)bank_index;
	(void)reg;
	(void)data;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_internal_data_reg_bank_store_32 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

static inline uint8_t
dai_internal_data_mem_load_8(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr)
{
	uint8_t data = 0;
	(void)route;
	(void)mem;
	(void)addr;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_internal_data_mem_load_8 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
	return data;
}

static inline uint16_t
dai_internal_data_mem_load_16(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr)
{
	uint16_t data = 0;
	(void)route;
	(void)mem;
	(void)addr;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_internal_data_mem_load_16 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
	return data;
}

static inline uint32_t
dai_internal_data_mem_load_32(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr)
{
	uint32_t data = 0;
	(void)route;
	(void)mem;
	(void)addr;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_internal_data_mem_load_32 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
	return data;
}

static inline void
dai_internal_data_mem_load(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr, void *data, unsigned int size)
{
	(void)route;
	(void)mem;
	(void)addr;
	(void)data;
	(void)size;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_internal_data_mem_load on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

static inline void
dai_internal_data_mem_store_8(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr, uint8_t data)
{
	(void)route;
	(void)mem;
	(void)addr;
	(void)data;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_internal_data_mem_store_8 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

static inline void
dai_internal_data_mem_store_16(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr, uint16_t data)
{
	(void)route;
	(void)mem;
	(void)addr;
	(void)data;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_internal_data_mem_store_16 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

static inline void
dai_internal_data_mem_store_32(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr, uint32_t data)
{
	(void)route;
	(void)mem;
	(void)addr;
	(void)data;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_internal_data_mem_store_32 on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

static inline void
dai_internal_data_mem_store(const dai_device_route_t *route, dai_device_memory_id_t mem, dai_address_t addr, const void *data, unsigned int size)
{
	(void)route;
	(void)mem;
	(void)addr;
	(void)data;
	(void)size;
	#ifdef ICG_OS_DEBUG
	OP___printstring("Cannot use dai_internal_data_mem_store on this core\n") VOLATILE;
	#endif
	#ifdef ICG_OS_ASSERT
	dai_assert(0);
	#endif
}

#endif /* _dai_internal_routes_ipu_top_sp_control_tile_ps_sp_functions_impl_h_ */
