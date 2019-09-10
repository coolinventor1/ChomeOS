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

#ifndef __IA_CSS_CELL_SHARED_FW_HOST_H
#define __IA_CSS_CELL_SHARED_FW_HOST_H

#include "storage_class.h"
#include "type_support.h"

STORAGE_CLASS_INLINE unsigned int
ia_css_cell_get_stat_ctrl(unsigned int ssid, unsigned int cell_id);

STORAGE_CLASS_INLINE void
ia_css_cell_set_stat_ctrl(unsigned int ssid, unsigned int cell_id,
			  unsigned int value);

STORAGE_CLASS_INLINE void
ia_css_cell_enter_stall(unsigned int ssid, unsigned int cell_id);

/* include inline implementation */
#include "ia_css_cell_shared_fw_host_impl.h"

#endif /* __IA_CSS_CELL_SHARED_FW_HOST_H */
