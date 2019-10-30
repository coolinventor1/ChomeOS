/**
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

/*! \file */

#ifndef __VIED_NCI_TUNIT_GLOBAL_H
#define __VIED_NCI_TUNIT_GLOBAL_H

#include <type_support.h>
#include "ipu_device_tunit_devices.h"

/** Macro to create flags from enums.
 */
#define VIED_NCI_TUNIT_FLAG(_enum) (0x1u << (_enum))
#define TUNIT_MAGIC_PATTERN 0x5A5A5A5A

/** Trace Unit Configuration - DRAM Operation Mode
 *  DRAM mode of operation directly forwards traces to DRAM, bypassing NPK altogether.
 */
typedef struct {
	uint32_t dram_enabled;  /**< To be set if dram is enabled */
	uint32_t base_address;  /**< The base address of the trace buffer in DRAM. */
	uint32_t size_in_bytes; /**< The size, in bytes, of the trace buffer in DRAM. */
} vied_nci_tunit_config_dram_t;

/** Trace Unit Configuration - NPK Operation Mode
 *  NPK mode of operation forwards traces to NPK hardware, from where they can
 *  be routed to DRAM or debug ports.
 */
typedef struct {
	uint32_t npk_enabled;  /**< To be set if npk is enabled */
	uint32_t base_address; /**< NPK base address. */
} vied_nci_tunit_config_npk_t;

/** Trace Unit Configuration
 *  Notes:
 *  1) Trace Unit mode of operation can be DRAM, NPK, or both.
 *  2) Each set bit of \p modes requests the corresponding enabled monitor to
 *     operate in the lossless tracing mode. Each unset bit requests the
 *     corresponding monitor to operate in lossy tracing mode.
 */
typedef struct {
	vied_nci_tunit_config_dram_t dram;             /**< DRAM operation mode configurations, should this mode is selected by providing a non-NULL pointer. */
	vied_nci_tunit_config_npk_t npk;               /**< NPK operation mode configurations, should this mode is selected by providing a non-NULL pointer. */
	vied_nci_tunit_config_hw_options_t hw_options; /**< Sepcific parameters for HW events. */
	uint16_t fw_monitors;                                 /**< FW Monitors requested to be enabled, bitwise-OR'ed VIED_NCI_TUNIT_FLAGs of vied_nci_tunit_monitor_t. */
	uint16_t fw_caps[IPU_DEVICE_TUNIT_FW_NUM_MONITORS];   /**< FW Capabilities requested per enabled monitor, bitwise-OR'ed VIED_NCI_TUNIT_FLAGs of vied_nci_tunit_monitor_cap_t. */
	uint16_t fw_modes;                                    /**< FW Trace modes requested per enabled monitor. To be interpreted as described above. */
	uint16_t hw_monitors;                                 /**< HW Monitors requested to be enabled, bitwise-OR'ed VIED_NCI_TUNIT_FLAGs of vied_nci_tunit_monitor_t. */
} vied_nci_tunit_config_t;

/** Trace Unit Message Severity
 */
typedef enum {
	VIED_NCI_TUNIT_MSG_SEVERITY_NONE = 0,
	VIED_NCI_TUNIT_MSG_SEVERITY_FATAL,
	VIED_NCI_TUNIT_MSG_SEVERITY_ERROR,
	VIED_NCI_TUNIT_MSG_SEVERITY_WARNING,
	VIED_NCI_TUNIT_MSG_SEVERITY_NORMAL,
	VIED_NCI_TUNIT_MSG_SEVERITY_USER1,
	VIED_NCI_TUNIT_MSG_SEVERITY_USER2,
	VIED_NCI_TUNIT_MSG_SEVERITY_USER3,
} vied_nci_tunit_msg_severity_t;

#endif /* __VIED_NCI_TUNIT_GLOBAL_H */
