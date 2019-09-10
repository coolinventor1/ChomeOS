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

#ifndef __NCI_WPT_H
#define __NCI_WPT_H

#include "nci_wpt_types.h"
#include "storage_class.h"
#include "dai_device_access_types.h"

#ifndef __INLINE_NCI_WPT__
#define NCI_WPT_STORAGE_CLASS_H	STORAGE_CLASS_EXTERN
#define NCI_WPT_STORAGE_CLASS_C
#else
#define NCI_WPT_STORAGE_CLASS_H	STORAGE_CLASS_INLINE
#define NCI_WPT_STORAGE_CLASS_C	STORAGE_CLASS_INLINE
#endif /* __INLINE_NCI_WPT__ */

/* Set register shared by all watch points in a watch point instance
 *
 * @param dev_instance_id   Watch point instance device id
 * @param reg_id            Register identifier (defined in wpt_regmem.h)
 * @param data              Data to write to register
 *
 */
NCI_WPT_STORAGE_CLASS_H
void nci_wpt_set_fix_config(
		dai_device_id_t dev_instance_id,
		uint32_t reg_id,
		uint32_t data);

/* Read from register shared by all watch points in a watch point instance
 * @param dev_instance_id   Watch point instance device id
 * @param reg_id            Register identifier (defined in wpt_regmem.h)
 *
 * @return data
 */
NCI_WPT_STORAGE_CLASS_H
uint32_t nci_wpt_get_fix_config(
		dai_device_id_t dev_instance_id,
		uint32_t reg_id);


/* Used to set registers of a single watch point
 * @param dev_instance_id   Watch point instance device id
 * @param reg_id            Register identifier (defined in wpt_regmem.h)
 * @param wpt_index         Watch point number
 * @param data              Data to write to register
 */
NCI_WPT_STORAGE_CLASS_H
void nci_wpt_set_idx_config(
		dai_device_id_t dev_instance_id,
		uint32_t reg_id,
		uint32_t wpt_index,
		uint32_t data);

/* Read from register a watch point config
 * @param dev_instance_id   Watch point instance device id
 * @param reg_id            Register identifier (defined in wpt_regmem.h)
 * @param wpt_index         Watch point number
 *
 * @return data
 */
NCI_WPT_STORAGE_CLASS_H
uint32_t nci_wpt_get_idx_config(
		dai_device_id_t dev_instance_id,
		uint32_t reg_id,
		uint32_t wpt_index);


/* Configures a watch point and enable tracing
 * @param dev_id      Watch point device instance id
 * @param wpt_index   Watch point index
 * @param config      Watch point configuration
 */
NCI_WPT_STORAGE_CLASS_H
void nci_wpt_configure(
		uint32_t dev_id,
		uint32_t wpt_index,
		const nci_wpt_config_options_t *config);

/* Reset all watch point registers to their reset value.
 */
NCI_WPT_STORAGE_CLASS_H
void nci_wpt_reset(void);

/* Dump all watch point registers */
NCI_WPT_STORAGE_CLASS_H
void nci_wpt_dump_regs(
		uint32_t dev_id,
		uint32_t wpt_idx);

/* Get trace header of packets sent to tunit */
NCI_WPT_STORAGE_CLASS_H
uint32_t nci_wpt_get_trace_header(void);

/* Get trace address of packets sent to tunit */
NCI_WPT_STORAGE_CLASS_H
uint32_t nci_wpt_get_trace_addr(uint32_t dev_id);

#ifdef __INLINE_NCI_WPT__
#include "nci_wpt_impl.h"
#endif

#endif /*__NCI_WPT_H*/
