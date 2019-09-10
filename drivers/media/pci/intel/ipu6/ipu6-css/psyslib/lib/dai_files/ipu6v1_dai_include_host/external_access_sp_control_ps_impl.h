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
#ifndef _external_access_sp_control_ps_impl_h_
#define _external_access_sp_control_ps_impl_h_

/* Generated with DAI generator 1.3.0 */

#ifdef ICG_OS_EXTERNAL_ACCESS_DEFINED
#error external access interface already defined!
#endif
#include <hive/attributes.h>
#include <hive/support.h>
#include "device_types_master_ports.h"
#include "external_access.h"
#define ICG_OS_EXTERNAL_ACCESS_DEFINED 1

static inline uint8_t
cell_external_load_8(dai_cell_masters_t port, uintptr_t address)
{
	uint8_t data = 0;
	switch (port) {
		case DAI_CELL_IMT_OP:
			OP___csim_assert(0);
			break;
		case DAI_CELL_QMT_OP:
			OP___csim_assert(0);
			break;
		case DAI_CELL_CMT_OP:
			OP___csim_assert(0);
			break;
		case DAI_CELL_XMT_OP:
			data = OP_std_xld8o(address, 0);
			break;
		default:
			OP___csim_assert(0);
			break;
	}
	return data;
}

static inline uint8_t
cell_external_load_8_volatile(dai_cell_masters_t port, uintptr_t address)
{
	uint8_t data = 0;
	switch (port) {
		case DAI_CELL_IMT_OP:
			OP___csim_assert(0);
			break;
		case DAI_CELL_QMT_OP:
			OP___csim_assert(0);
			break;
		case DAI_CELL_CMT_OP:
			OP___csim_assert(0);
			break;
		case DAI_CELL_XMT_OP:
			data = OP_std_xld8o(address, 0) VOLATILE;
			break;
		default:
			OP___csim_assert(0);
			break;
	}
	return data;
}

static inline uint16_t
cell_external_load_16(dai_cell_masters_t port, uintptr_t address)
{
	uint16_t data = 0;
	switch (port) {
		case DAI_CELL_IMT_OP:
			OP___csim_assert(0);
			break;
		case DAI_CELL_QMT_OP:
			OP___csim_assert(0);
			break;
		case DAI_CELL_CMT_OP:
			OP___csim_assert(0);
			break;
		case DAI_CELL_XMT_OP:
			data = OP_std_xld16o(address, 0);
			break;
		default:
			OP___csim_assert(0);
			break;
	}
	return data;
}

static inline uint16_t
cell_external_load_16_volatile(dai_cell_masters_t port, uintptr_t address)
{
	uint16_t data = 0;
	switch (port) {
		case DAI_CELL_IMT_OP:
			OP___csim_assert(0);
			break;
		case DAI_CELL_QMT_OP:
			OP___csim_assert(0);
			break;
		case DAI_CELL_CMT_OP:
			OP___csim_assert(0);
			break;
		case DAI_CELL_XMT_OP:
			data = OP_std_xld16o(address, 0) VOLATILE;
			break;
		default:
			OP___csim_assert(0);
			break;
	}
	return data;
}

static inline uint32_t
cell_external_load_32(dai_cell_masters_t port, uintptr_t address)
{
	uint32_t data = 0;
	switch (port) {
		case DAI_CELL_IMT_OP:
			OP___csim_assert(0);
			break;
		case DAI_CELL_QMT_OP:
			data = OP_std_qld32o_i(address, 0);
			break;
		case DAI_CELL_CMT_OP:
			data = OP_std_cld32o(address, 0);
			break;
		case DAI_CELL_XMT_OP:
			data = OP_std_xld32o(address, 0);
			break;
		default:
			OP___csim_assert(0);
			break;
	}
	return data;
}

static inline uint32_t
cell_external_load_32_volatile(dai_cell_masters_t port, uintptr_t address)
{
	uint32_t data = 0;
	switch (port) {
		case DAI_CELL_IMT_OP:
			OP___csim_assert(0);
			break;
		case DAI_CELL_QMT_OP:
			data = OP_std_qld32o_i(address, 0) VOLATILE;
			break;
		case DAI_CELL_CMT_OP:
			data = OP_std_cld32o(address, 0) VOLATILE;
			break;
		case DAI_CELL_XMT_OP:
			data = OP_std_xld32o(address, 0) VOLATILE;
			break;
		default:
			OP___csim_assert(0);
			break;
	}
	return data;
}

static inline void
cell_external_load(dai_cell_masters_t port, uintptr_t address, const void *data, unsigned int size)
{
	int offset = 0;
	for (offset = 0; offset < size; offset++) {
		switch (port) {
			case DAI_CELL_IMT_OP:
				OP___csim_assert(0);
				break;
			case DAI_CELL_QMT_OP:
				OP___csim_assert(0);
				break;
			case DAI_CELL_CMT_OP:
				OP___csim_assert(0);
				break;
			case DAI_CELL_XMT_OP:
				((char*)data)[offset] = OP_std_xld8o(address, offset);
				break;
			default:
				OP___csim_assert(0);
				break;
		}
	}
}

static inline void
cell_external_load_volatile(dai_cell_masters_t port, uintptr_t address, const void *data, unsigned int size)
{
	int offset = 0;
	for (offset = 0; offset < size; offset++) {
		switch (port) {
			case DAI_CELL_IMT_OP:
				OP___csim_assert(0);
				break;
			case DAI_CELL_QMT_OP:
				OP___csim_assert(0);
				break;
			case DAI_CELL_CMT_OP:
				OP___csim_assert(0);
				break;
			case DAI_CELL_XMT_OP:
				((char*)data)[offset] = OP_std_xld8o(address, offset) VOLATILE;
				break;
			default:
				OP___csim_assert(0);
				break;
		}
	}
}

static inline void
cell_external_store_8(dai_cell_masters_t port, uintptr_t address, uint8_t data)
{
	switch (port) {
		case DAI_CELL_IMT_OP:
			OP___csim_assert(0);
			break;
		case DAI_CELL_QMT_OP:
			OP___csim_assert(0);
			break;
		case DAI_CELL_CMT_OP:
			OP___csim_assert(0);
			break;
		case DAI_CELL_XMT_OP:
			OP_std_xst8o(address, 0, data);
			break;
		default:
			OP___csim_assert(0);
			break;
	}
}

static inline void
cell_external_store_8_volatile(dai_cell_masters_t port, uintptr_t address, uint8_t data)
{
	switch (port) {
		case DAI_CELL_IMT_OP:
			OP___csim_assert(0);
			break;
		case DAI_CELL_QMT_OP:
			OP___csim_assert(0);
			break;
		case DAI_CELL_CMT_OP:
			OP___csim_assert(0);
			break;
		case DAI_CELL_XMT_OP:
			OP_std_xst8o(address, 0, data) VOLATILE;
			break;
		default:
			OP___csim_assert(0);
			break;
	}
}

static inline void
cell_external_store_16(dai_cell_masters_t port, uintptr_t address, uint16_t data)
{
	switch (port) {
		case DAI_CELL_IMT_OP:
			OP___csim_assert(0);
			break;
		case DAI_CELL_QMT_OP:
			OP___csim_assert(0);
			break;
		case DAI_CELL_CMT_OP:
			OP___csim_assert(0);
			break;
		case DAI_CELL_XMT_OP:
			OP_std_xst16o(address, 0, data);
			break;
		default:
			OP___csim_assert(0);
			break;
	}
}

static inline void
cell_external_store_16_volatile(dai_cell_masters_t port, uintptr_t address, uint16_t data)
{
	switch (port) {
		case DAI_CELL_IMT_OP:
			OP___csim_assert(0);
			break;
		case DAI_CELL_QMT_OP:
			OP___csim_assert(0);
			break;
		case DAI_CELL_CMT_OP:
			OP___csim_assert(0);
			break;
		case DAI_CELL_XMT_OP:
			OP_std_xst16o(address, 0, data) VOLATILE;
			break;
		default:
			OP___csim_assert(0);
			break;
	}
}

static inline void
cell_external_store_32(dai_cell_masters_t port, uintptr_t address, uint32_t data)
{
	switch (port) {
		case DAI_CELL_IMT_OP:
			OP___csim_assert(0);
			break;
		case DAI_CELL_QMT_OP:
			OP_std_qst32o_i(address, 0, data);
			break;
		case DAI_CELL_CMT_OP:
			OP_std_cst32o(address, 0, data);
			break;
		case DAI_CELL_XMT_OP:
			OP_std_xst32o_i(address, 0, data);
			break;
		default:
			OP___csim_assert(0);
			break;
	}
}

static inline void
cell_external_store_32_volatile(dai_cell_masters_t port, uintptr_t address, uint32_t data)
{
	switch (port) {
		case DAI_CELL_IMT_OP:
			OP___csim_assert(0);
			break;
		case DAI_CELL_QMT_OP:
			OP_std_qst32o_i(address, 0, data) VOLATILE;
			break;
		case DAI_CELL_CMT_OP:
			OP_std_cst32o(address, 0, data) VOLATILE;
			break;
		case DAI_CELL_XMT_OP:
			OP_std_xst32o_i(address, 0, data) VOLATILE;
			break;
		default:
			OP___csim_assert(0);
			break;
	}
}

static inline void
cell_external_store(dai_cell_masters_t port, uintptr_t address, const void *data, unsigned int size)
{
	int offset = 0;
	for (offset = 0; offset < size; offset++) {
		switch (port) {
			case DAI_CELL_IMT_OP:
				OP___csim_assert(0);
				break;
			case DAI_CELL_QMT_OP:
				OP___csim_assert(0);
				break;
			case DAI_CELL_CMT_OP:
				OP___csim_assert(0);
				break;
			case DAI_CELL_XMT_OP:
				OP_std_xst8o(address, offset, ((char*)data)[offset]);
				break;
			default:
				OP___csim_assert(0);
				break;
		}
	}
}

static inline void
cell_external_store_volatile(dai_cell_masters_t port, uintptr_t address, const void *data, unsigned int size)
{
	int offset = 0;
	for (offset = 0; offset < size; offset++) {
		switch (port) {
			case DAI_CELL_IMT_OP:
				OP___csim_assert(0);
				break;
			case DAI_CELL_QMT_OP:
				OP___csim_assert(0);
				break;
			case DAI_CELL_CMT_OP:
				OP___csim_assert(0);
				break;
			case DAI_CELL_XMT_OP:
				OP_std_xst8o(address, offset, ((char*)data)[offset]) VOLATILE;
				break;
			default:
				OP___csim_assert(0);
				break;
		}
	}
}

#endif /* _external_access_sp_control_ps_impl_h_ */
