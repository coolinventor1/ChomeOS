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

#ifndef __IA_CSS_SYSCOM_BUTTRESS_ACCESS_IMPL_H
#define __IA_CSS_SYSCOM_BUTTRESS_ACCESS_IMPL_H


#include <type_support.h>
#include "ipu_device_subsystem_ids.h"	/* for IPU_DEVICE_SUBSYSTEM_IDS */
#include "ia_css_buttress_access.h"	/* for reg_IPU_DEVICE_BUTTRESS_FW_BOOT_PARAMS_ENTRY */

#ifndef FW_ERROR_INVALID_PARAMETER
#define FW_ERROR_INVALID_PARAMETER (-1)
#endif

/* buttress_fw_boot_params register storage allocation
 * The buttress_fw_boot_params registers are used to store the
 * following SYSCOM IDs: CONFIG, STATE, COMMAND and VTL0_ADDR_MASK_ID
 * Each syscom_id to be stored uses 4 registers
 *  IPU_DEVICE_ISYS (non-secure)
 *  IPU_DEVICE_ISYS (secure)
 *  IPU_DEVICE_PSYS (non-secure)
 *  IPU_DEVICE_PSYS (secure)
 *
 *  buttress_fw_boot_params allocation:
 *  BUTTRESS_FW_BOOT_PARAMS_[0]	SYSCOM_CONFIG_ID		ISYS (non-secure)
 *  BUTTRESS_FW_BOOT_PARAMS_[1]	SYSCOM_STATE_ID			ISYS (non-secure)
 *  BUTTRESS_FW_BOOT_PARAMS_[2]	SYSCOM_COMMAND_ID		ISYS (non-secure)
 *  BUTTRESS_FW_BOOT_PARAMS_[3]	SYSCOM_CONFIG_ID		ISYS (secure)
 *  BUTTRESS_FW_BOOT_PARAMS_[4]	SYSCOM_STATE_ID			ISYS (secure)
 *  BUTTRESS_FW_BOOT_PARAMS_[5]	SYSCOM_COMMAND_ID		ISYS (secure)
 *  BUTTRESS_FW_BOOT_PARAMS_[6]	SYSCOM_VTL0_ADDR_MASK_ID	ISYS (secure - only for TEE)
 *  BUTTRESS_FW_BOOT_PARAMS_[7]	SYSCOM_CONFIG_ID		PSYS (non-secure)
 *  BUTTRESS_FW_BOOT_PARAMS_[8]	SYSCOM_STATE_ID			PSYS (non-secure)
 *  BUTTRESS_FW_BOOT_PARAMS_[9]	SYSCOM_COMMAND_ID		PSYS (non-secure)
 *  BUTTRESS_FW_BOOT_PARAMS_[10] SYSCOM_CONFIG_ID		PSYS (secure)
 *  BUTTRESS_FW_BOOT_PARAMS_[11] SYSCOM_STATE_ID		PSYS (secure)
 *  BUTTRESS_FW_BOOT_PARAMS_[12] SYSCOM_COMMAND_ID		PSYS (secure)
 *  BUTTRESS_FW_BOOT_PARAMS_[13] SYSCOM_VTL0_ADDR_MASK_ID	PSYS (secure - only for TEE)
 *  BUTTRESS_FW_BOOT_PARAMS_[14] UNUSED
 *  BUTTRESS_FW_BOOT_PARAMS_[15] UNUSED
 */

#define SYSCOM_BUTTRESS_FW_PARAMS_IPU_DEVICE_OFFSET	(7)	/* Offset to PSYS */
#define SYSCOM_BUTTRESS_FW_PARAMS_SECURE_OFFSET		(3)	/* Offset to SECURE from non-secure */
#define SYSCOM_BUTTRESS_FW_BOOT_PARAMS_MAX_REG_IDX	(16)	/* Maximum # of FW Boot Param Registers */

enum buttress_syscom_id {
	/* pass syscom configuration to SPC */
	SYSCOM_CONFIG_ID		= 0,
	/* syscom state - modified by SP */
	SYSCOM_STATE_ID			= 1,
	/* syscom commands - modified by the host */
	SYSCOM_COMMAND_ID		= 2,
	/* syscom vtl0 addr mask */
	SYSCOM_VTL0_ADDR_MASK_ID	= 3,
	SYSCOM_ID_MAX
};


/**
 * ia_css_syscom_buttress_get_ipu_device_idx()
 * Convert ipu_device index (0 or 1)
 * @ssid - ipu_device (ISYS or PSYS only)
 *
 * @returns: 0 - ISYS idx or 1 - PSYS idx
 *
 * Purpose:
 * Converts the ipu_device to an index (0 or 1)
 * To be used for determining which buttress fw boot
 * params register to be used.
 */
STORAGE_CLASS_INLINE unsigned int
ia_css_syscom_buttress_get_ipu_device_idx(unsigned int ssid)
{
	assert((ssid == IPU_DEVICE_ISYS) || (ssid == IPU_DEVICE_PSYS));
	return ((ssid == IPU_DEVICE_ISYS) ? 0 : 1); /* 0 - ISYS, 1 = PSYS */
}

/**
 * ia_css_syscom_buttress_get_fw_boot_params_reg()
 * Calculates the buttress_fw_boot_params register address
 * for load/store syscom requests.
 * @ssid - ipu_device (ISYS or PSYS only)
 * @secure - secure mode: 0 - disabled, 1 - enabled
 * @syscom_id - syscom_id (CONFIG, STATE, COMMAND, VTL0_ADDR_MASK )
 *
 * @returns: buttress_fw_boot_params register address
 *
 * See the 'buttress_fw_boot_params register storage allocation'
 * at the top of the file for how the registers are allocated.
 */
STORAGE_CLASS_INLINE unsigned int
ia_css_syscom_buttress_get_fw_boot_params_reg(unsigned int ssid, bool secure, unsigned int syscom_id)
{
	unsigned int fw_param_idx = 0;
	unsigned int ipu_device_idx = ia_css_syscom_buttress_get_ipu_device_idx(ssid);
	unsigned int reg_addr;

	assert(syscom_id < SYSCOM_ID_MAX);

	fw_param_idx = syscom_id;
	fw_param_idx += ((ipu_device_idx == 1) ? SYSCOM_BUTTRESS_FW_PARAMS_IPU_DEVICE_OFFSET : 0);
#if HAS_DUAL_CMD_CTX_SUPPORT
	fw_param_idx += ((secure == 1) ? SYSCOM_BUTTRESS_FW_PARAMS_SECURE_OFFSET : 0);
#else
	(void)secure;
#endif

	assert(fw_param_idx < SYSCOM_BUTTRESS_FW_BOOT_PARAMS_MAX_REG_IDX);

	reg_addr = reg_IPU_DEVICE_BUTTRESS_FW_BOOT_PARAMS_ENTRY(fw_param_idx);

	return reg_addr;
}

#endif /* __IA_CSS_SYSCOM_BUTTRESS_ACCESS_IMPL_H */

