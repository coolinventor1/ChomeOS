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

#ifndef __IA_CSS_BUTTRESS_IMPL_H
#define __IA_CSS_BUTTRESS_IMPL_H

#include "ia_css_buttress_access.h"

#include "ipu_device_buttress_properties.h"
#include "ia_css_cmem.h"
#include "misc_support.h"
#include "type_support.h"
#include "ipu_device_buttress_properties_struct.h"

#ifdef __VIED_CELL
#include "ipu_device_ciom_properties.h"
STORAGE_CLASS_INLINE ia_css_cmem_address_t
ia_css_buttress_address(void)
{
	return ipu_device_ciom0_buttress_address();
}
#else
STORAGE_CLASS_INLINE ia_css_cmem_address_t
ia_css_buttress_address(void)
{
	return 0;
}
#endif

STORAGE_CLASS_INLINE uint32_t
ia_css_buttress_load(unsigned int ssid, uint32_t reg)
{
	/* on a cell the ssid will be ignored, and we use iUnit buttress address */
	/* on the host the ssid will be used in subsystem access */
	return ia_css_cmem_load_32(ssid, ia_css_buttress_address() + reg);
}

STORAGE_CLASS_INLINE void
ia_css_buttress_store(unsigned int ssid, uint32_t reg, uint32_t value)
{
	/* on a cell the ssid will be ignored, and we use iUnit buttress address */
	/* on the host the ssid will be used in subsystem access */
	ia_css_cmem_store_32(ssid, ia_css_buttress_address() + reg, value);
}


/* Load buttress registers (push back related) */

STORAGE_CLASS_INLINE uint32_t
ia_css_buttress_load_ps_sp_icache_base_addr(unsigned int ssid)
{
	return ia_css_buttress_load(ssid, IPU_DEVICE_BUTTRESS_PS_SP_SC_ICACHE_BASE_ADDR);
}

STORAGE_CLASS_INLINE uint32_t
ia_css_buttress_load_ps_sp_sc_start_addr(unsigned int ssid)
{
	return ia_css_buttress_load(ssid, IPU_DEVICE_BUTTRESS_PS_SP_SC_START_ADDR);
}

/* Load buttress registers */

STORAGE_CLASS_INLINE bool
ia_css_buttress_load_security_mode(unsigned int ssid)
{
	uint32_t value;

	value = ia_css_buttress_load(ssid, IPU_DEVICE_BUTTRESS_SECURITY_CTL);
	return (value >> IPU_DEVICE_BUTTRESS_SECURITY_MODE_BIT) & 1; /* get secure mode bit */
}

STORAGE_CLASS_INLINE uint32_t
ia_css_buttress_load_fw_source_base(unsigned int ssid)
{
	return ia_css_buttress_load(ssid, IPU_DEVICE_BUTTRESS_FW_SOURCE_BASE);
}

STORAGE_CLASS_INLINE uint32_t
ia_css_buttress_get_ref_clk_val(unsigned int ssid)
{
	uint32_t regval;

	regval = ia_css_buttress_load(ssid, IPU_DEVICE_BUTTRESS_BTRS_CTL);
	regval = (regval & IA_CSS_REF_CLK_MASK) >> IA_CSS_REF_CLK_OFFSET;

	switch (regval) {
	case REF_CLK_24_MHZ:
		return REF_CLK_VAL_24_MHZ;
	case REF_CLK_19_2_MHZ:
		return REF_CLK_VAL_19_2_MHZ;
	case REF_CLK_38_4_MHZ:
		return REF_CLK_VAL_38_4_MHZ;
	default:
		return REF_CLK_VAL_RSVD;
	}
}

STORAGE_CLASS_INLINE uint32_t
ia_css_buttress_load_fabric_control(unsigned int ssid)
{
	return ia_css_buttress_load(ssid, IPU_DEVICE_BUTTRESS_FABRIC_CTL);
}

#ifndef __VIED_CELL
STORAGE_CLASS_INLINE uint64_t
ia_css_buttress_load_fw_base(unsigned int ssid)
{
	uint64_t v;
	v = ia_css_buttress_load(ssid, IPU_DEVICE_BUTTRESS_FW_BASE);
	return v << IPU_DEVICE_BUTTRESS_FW_BASE_SHIFT;
}

STORAGE_CLASS_INLINE uint64_t
ia_css_buttress_load_fw_scratch_base(unsigned int ssid)
{
	uint64_t v;

	v = ia_css_buttress_load(ssid, IPU_DEVICE_BUTTRESS_FW_SCRATCH_BASE);
	return v << IPU_DEVICE_BUTTRESS_FW_BASE_SHIFT;
}
#endif

/* Store buttress registers */
#ifndef __VIED_CELL
STORAGE_CLASS_INLINE void
ia_css_buttress_store_security_mode(unsigned int ssid, bool security_mode)
{
	uint32_t value;

	value = ia_css_buttress_load(ssid, IPU_DEVICE_BUTTRESS_SECURITY_CTL);

	if (security_mode) {
		value |= (security_mode << IPU_DEVICE_BUTTRESS_SECURITY_MODE_BIT);
	} else {
		value &= ~(1 << IPU_DEVICE_BUTTRESS_SECURITY_MODE_BIT);
	}

	ia_css_buttress_store(ssid, IPU_DEVICE_BUTTRESS_SECURITY_CTL, value);
}

STORAGE_CLASS_INLINE void
ia_css_buttress_store_secure_touch(unsigned int ssid, bool secure_touch)
{
	uint32_t value;

	value = ia_css_buttress_load(ssid, IPU_DEVICE_BUTTRESS_SECURE_TOUCH);

	if (secure_touch) {
		value |= (secure_touch << IPU_DEVICE_BUTTRESS_SECURE_TOUCH_BIT);
	} else {
		value &= ~(1 << IPU_DEVICE_BUTTRESS_SECURE_TOUCH_BIT);
	}

	ia_css_buttress_store(ssid, IPU_DEVICE_BUTTRESS_SECURE_TOUCH, value);
}

STORAGE_CLASS_INLINE void
ia_css_buttress_store_fw_base(unsigned int ssid, uint64_t value)
{
	uint32_t v;

	v = (uint32_t) (value >> IPU_DEVICE_BUTTRESS_FW_BASE_SHIFT);
	ia_css_buttress_store(ssid, IPU_DEVICE_BUTTRESS_FW_BASE, v);
}

STORAGE_CLASS_INLINE void
ia_css_buttress_store_fw_scratch_base(unsigned int ssid, uint64_t value)
{
	uint32_t v;

	v = (uint32_t) (value >> IPU_DEVICE_BUTTRESS_FW_BASE_SHIFT);
	ia_css_buttress_store(ssid, IPU_DEVICE_BUTTRESS_FW_SCRATCH_BASE, v);
}

STORAGE_CLASS_INLINE void
ia_css_buttress_store_fw_source_base(unsigned int ssid, uint32_t value)
{
	ia_css_buttress_store(ssid, IPU_DEVICE_BUTTRESS_FW_SOURCE_BASE, value);
}

STORAGE_CLASS_INLINE void
ia_css_buttress_store_fabric_control(unsigned int ssid, uint32_t value)
{
	ia_css_buttress_store(ssid, IPU_DEVICE_BUTTRESS_FABRIC_CTL, value);
}
#endif /* __VIED_CELL */

/* Store buttress registers (push back related) */

STORAGE_CLASS_INLINE void
ia_css_buttress_store_ps_sp_icache_base_addr(unsigned int ssid, uint32_t value)
{
	ia_css_buttress_store(ssid, IPU_DEVICE_BUTTRESS_PS_SP_SC_ICACHE_BASE_ADDR, value);
}

STORAGE_CLASS_INLINE void
ia_css_buttress_store_ps_sp_sc_start_addr(unsigned int ssid, uint32_t value)
{
	ia_css_buttress_store(ssid, IPU_DEVICE_BUTTRESS_PS_SP_SC_START_ADDR, value);
}

#endif /* __IA_CSS_BUTTRESS_IMPL_H */

