/**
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

#ifndef __IA_CSS_CELL_SHARED_FW_HOST_IMPL_H
#define __IA_CSS_CELL_SHARED_FW_HOST_IMPL_H

#include "storage_class.h"
#include "type_support.h"
#include "ia_css_cmem.h"
#include "ipu_device_cell_properties.h"

STORAGE_CLASS_INLINE unsigned int
ia_css_cell_regs_addr(unsigned int cell_id)
{
	/* mem_id 0 is for registers */
	return ipu_device_cell_memory_address(cell_id, 0);
}

STORAGE_CLASS_INLINE unsigned int
ia_css_cell_get_stat_ctrl(unsigned int ssid, unsigned int cell_id)
{
	return ia_css_cmem_load_32(
			ssid, ia_css_cell_regs_addr(cell_id) +
			      IPU_DEVICE_CELL_STAT_CTRL_REG_ADDRESS);
}

STORAGE_CLASS_INLINE void
ia_css_cell_set_stat_ctrl(unsigned int ssid, unsigned int cell_id,
			unsigned int value)
{
	ia_css_cmem_store_32(
			ssid, ia_css_cell_regs_addr(cell_id) +
			      IPU_DEVICE_CELL_STAT_CTRL_REG_ADDRESS, value);
}

STORAGE_CLASS_INLINE void
ia_css_cell_enter_stall(unsigned int ssid, unsigned int cell_id)
{
	NOT_USED(ssid);
	NOT_USED(cell_id);

	/* this function does nothing on non XTENSA based IPU versions */
}

#endif /* __IA_CSS_CELL_SHARED_FW_HOST_IMPL_H */
