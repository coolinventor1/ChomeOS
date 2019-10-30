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
#ifndef _external_access_h_
#define _external_access_h_

/* Generated with DAI generator 1.3.0 */

#include "device_types_master_ports.h"
#if defined(__KERNEL__)
#include <linux/types.h>
#endif
#ifndef __KERNEL__
#include <stdint.h>
#endif

#define ICG_OS_EXTERNAL_ACCESS_VERSION 1

static inline uint8_t
cell_external_load_8(dai_cell_masters_t port, uintptr_t address);

static inline uint8_t
cell_external_load_8_volatile(dai_cell_masters_t port, uintptr_t address);

static inline uint16_t
cell_external_load_16(dai_cell_masters_t port, uintptr_t address);

static inline uint16_t
cell_external_load_16_volatile(dai_cell_masters_t port, uintptr_t address);

static inline uint32_t
cell_external_load_32(dai_cell_masters_t port, uintptr_t address);

static inline uint32_t
cell_external_load_32_volatile(dai_cell_masters_t port, uintptr_t address);

static inline void
cell_external_load(dai_cell_masters_t port, uintptr_t address, const void *data, unsigned int size);

static inline void
cell_external_load_volatile(dai_cell_masters_t port, uintptr_t address, const void *data, unsigned int size);

static inline void
cell_external_store_8(dai_cell_masters_t port, uintptr_t address, uint8_t data);

static inline void
cell_external_store_8_volatile(dai_cell_masters_t port, uintptr_t address, uint8_t data);

static inline void
cell_external_store_16(dai_cell_masters_t port, uintptr_t address, uint16_t data);

static inline void
cell_external_store_16_volatile(dai_cell_masters_t port, uintptr_t address, uint16_t data);

static inline void
cell_external_store_32(dai_cell_masters_t port, uintptr_t address, uint32_t data);

static inline void
cell_external_store_32_volatile(dai_cell_masters_t port, uintptr_t address, uint32_t data);

static inline void
cell_external_store(dai_cell_masters_t port, uintptr_t address, const void *data, unsigned int size);

static inline void
cell_external_store_volatile(dai_cell_masters_t port, uintptr_t address, const void *data, unsigned int size);

#endif /* _external_access_h_ */
