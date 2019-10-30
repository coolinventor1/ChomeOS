/*
 * Support for Intel Camera Imaging ISP subsystem.
 * Copyright (c) 2010 - 2016, Intel Corporation.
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

#ifndef __IA_CSS_BUTTRESS_ACCESS_IMPL_H
#define __IA_CSS_BUTTRESS_ACCESS_IMPL_H

#include "ipu_device_buttress_properties_impl.h"
#include "misc_support.h"

#if defined(IA_CSS_BUTTRESS_FULL) || defined(HRT_TARGET)
/* Use real buttress on css_broxton_system, or on target */
#include "ia_css_buttress_impl.h"
#elif defined(IA_CSS_BUTTRESS_SEC_REGS)
/* Use sec_regs device for CSIM simulation on {input,processing}_system_system */
#include "ia_css_sec_regs_impl.h"
#else
#error "Buttress version not defined"
#endif

#endif /* __IA_CSS_BUTTRESS_ACCESS_IMPL_H */

