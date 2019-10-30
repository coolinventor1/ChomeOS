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

#ifndef __IA_CSS_BUTTRESS_ACCESS_H
#define __IA_CSS_BUTTRESS_ACCESS_H

#include "type_support.h"
#include "storage_class.h"

/* Load buttress registers (push back related) */

STORAGE_CLASS_INLINE uint32_t
ia_css_buttress_load_ps_sp_icache_base_addr(unsigned int ssid);

STORAGE_CLASS_INLINE uint32_t
ia_css_buttress_load_ps_sp_sc_start_addr(unsigned int ssid);

/* Load buttress registers */

STORAGE_CLASS_INLINE bool
ia_css_buttress_load_security_mode(unsigned int ssid);

STORAGE_CLASS_INLINE uint32_t
ia_css_buttress_load_fw_source_base(unsigned int ssid);

STORAGE_CLASS_INLINE uint32_t
ia_css_buttress_get_ref_clk_val(unsigned int ssid);

STORAGE_CLASS_INLINE uint32_t
ia_css_buttress_load_fabric_control(unsigned int ssid);

#ifndef __VIED_CELL
STORAGE_CLASS_INLINE uint64_t
ia_css_buttress_load_fw_base(unsigned int ssid);

#if defined(IA_CSS_BUTTRESS_FULL) || defined(HRT_TARGET)
STORAGE_CLASS_INLINE uint64_t
ia_css_buttress_load_fw_scratch_base(unsigned int ssid);

STORAGE_CLASS_INLINE void
ia_css_buttress_store_fw_scratch_base(unsigned int ssid, uint64_t addr);

#endif
#endif

/* Store buttress registers */

#ifndef __VIED_CELL

STORAGE_CLASS_INLINE void
ia_css_buttress_store_security_mode(unsigned int ssid, bool security_mode);

STORAGE_CLASS_INLINE void
ia_css_buttress_store_secure_touch(unsigned int ssid, bool secure_touch);

STORAGE_CLASS_INLINE void
ia_css_buttress_store_fw_source_base(unsigned int ssid, uint32_t addr);

STORAGE_CLASS_INLINE void
ia_css_buttress_store_fw_base(unsigned int ssid, uint64_t addr);

STORAGE_CLASS_INLINE void
ia_css_buttress_store_fabric_control(unsigned int ssid, uint32_t value);

#endif

/* Store buttress registers (push back related) */

STORAGE_CLASS_INLINE void
ia_css_buttress_store_ps_sp_icache_base_addr(unsigned int ssid, uint32_t value);

STORAGE_CLASS_INLINE void
ia_css_buttress_store_ps_sp_sc_start_addr(unsigned int ssid, uint32_t value);

/* include inline implementation */
#include "ia_css_buttress_access_impl.h"

#endif /* __IA_CSS_BUTTRESS_ACCESS_H */
