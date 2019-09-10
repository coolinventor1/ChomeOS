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

#ifndef __IA_CSS_SYSCOM_H
#define __IA_CSS_SYSCOM_H


/*
 * The CSS Subsystem Communication Interface - Host side
 *
 * It provides subsystem initialzation, send ports and receive ports
 * The PSYS and ISYS interfaces are implemented on top of this interface.
 */

#include "ia_css_syscom_config.h"

#define FW_ERROR_INVALID_PARAMETER	(-1)
#define FW_ERROR_BAD_ADDRESS		(-2)
#define FW_ERROR_BUSY			(-3)
#define FW_ERROR_NO_MEMORY		(-4)

struct ia_css_syscom_context;

/**
 * @brief provide syscom external buffer requirements
 *
 * Purpose:
 * - Provide external buffer requirements
 * - To be used for external buffer allocation
 *
 * @param[in] *cfg config: pointer to the configuration data (read)
 * @param[out] *size pointer to the buffer size (write)
 *
 * @ingroup group_syscom_host
 */
extern void
ia_css_syscom_size(
	const struct ia_css_syscom_config *cfg,
	struct ia_css_syscom_size *size
);

/**
 * @brief initialize a subsystem context
 *
 * Purpose:
 * - initialize host side data structures
 * - boot the subsystem?
 *
 * @param[in] *config pointer to the configuration data (read)
 * @param[in] *buf pointer to externally allocated buffers (read)
 * @returns struct ia_css_syscom_context* on success
 * @returns 0 otherwise
 *
 * @ingroup group_syscom_host
 */
extern struct ia_css_syscom_context*
ia_css_syscom_open(
	struct ia_css_syscom_config  *config,
	struct ia_css_syscom_buf   *buf
);

/**
 * @brief signal close to cell
 *
 * Purpose:
 * Request from the Cell to terminate
 *
 * @param *context pointer to the subsystem context
 * @returns 0 on success,
 * @returns -2 (FW_ERROR_BUSY) if SPC is not ready yet.
 *
 * @ingroup group_syscom_host
 */
extern int
ia_css_syscom_close(
	struct ia_css_syscom_context *context
);

/**
 * @brief free context
 *
 * Purpose:
 * 2 modes, with first (force==true) immediately
 * free context, and second (force==false) verifying
 * that the cell state is ok and freeing context if so,
 * returning error otherwise.
 *
 * @param *context pointer to the subsystem context
 * @param force flag which specifies whether cell
 * state will be checked before freeing the
 * context.
 *
 * @return 0 on success,
 * @return-2 (FW_ERROR_BUSY) if cell is busy and call was not forced.
 *
 * @ingroup group_syscom_host
 */
extern int
ia_css_syscom_release(
	struct ia_css_syscom_context *context,
	unsigned int force
);

/**
 * @brief Open a port for sending tokens to the subsystem
 *
 * @param *context pointer to the subsystem context
 * @param port send port index
 * @return 0 on success,
 * @return -1 (FW_ERROR_INVALID_PARAMETER) otherwise.
 * @ingroup group_syscom_host
 */
extern int
ia_css_syscom_send_port_open(
	struct ia_css_syscom_context *context,
	unsigned int port
);

/**
 * @brief Closes a port for sending tokens to the subsystem
 *
 * @param *context pointer to the subsystem context
 * @param port send port index
 * @return 0 on success,
 * @return -1 (FW_ERROR_INVALID_PARAMETER) otherwise.
 * @ingroup group_syscom_host
 */
extern int
ia_css_syscom_send_port_close(
	struct ia_css_syscom_context *context,
	unsigned int port
);

/**
 * @brief Get the number of tokens that can be sent to a port without error.
 *
 * @param *context pointer to the subsystem context
 * @param port send port index
 * @return number of available tokens on success,
 * @return -1 (FW_ERROR_INVALID_PARAMETER) otherwise.
 * @ingroup group_syscom_host
 */
extern int
ia_css_syscom_send_port_available(
	struct ia_css_syscom_context *context,
	unsigned int port
);

/**
 * @brief Send a token to the subsystem port
 *
 * The token size is determined during initialization
 *
 * @param *context pointer to the subsystem context
 * @param port send port index
 * @param *token pointer to the token value that is transferred to the subsystem
 * @return number of tokens sent on success,
 * @return -1 (FW_ERROR_INVALID_PARAMETER) otherwise.
 * @ingroup group_syscom_host
*/
extern int
ia_css_syscom_send_port_transfer(
	struct ia_css_syscom_context *context,
	unsigned int port,
	const void *token
);

/**
 * @brief Open a port for receiving tokens to the subsystem
 *
 * @param *context pointer to the subsystem context
 * @param port receive port index
 * @return 0 on success,
 * @return -1 (FW_ERROR_INVALID_PARAMETER) otherwise.
 * @ingroup group_syscom_host
 */
extern int
ia_css_syscom_recv_port_open(
	struct ia_css_syscom_context *context,
	unsigned int port
);

/**
 * @brief Closes a port for receiving tokens to the subsystem
 *
 * Returns 0 on success, otherwise negative value of error code
 *
 * @param *context pointer to the subsystem context
 * @param port receive port index
 * @return 0 on success,
 * @return -1 (FW_ERROR_INVALID_PARAMETER) otherwise.
 * @ingroup group_syscom_host
 */
extern int
ia_css_syscom_recv_port_close(
	struct ia_css_syscom_context *context,
	unsigned int port
);

/**
 * @brief Get the number of tokens that can be received from a port without errors.
 *
 * @param *context pointer to the subsystem context
 * @param port receive port index
 * @return number of available tokens on success,
 * @return -1 (FW_ERROR_INVALID_PARAMETER) otherwise.
 * @ingroup group_syscom_host
 */
extern int
ia_css_syscom_recv_port_available(
	struct ia_css_syscom_context *context,
	unsigned int port
);

/**
 * @brief Receive a token from the subsystem port
 *
 * The token size is determined during initialization
 *
 * @param *context pointer to the subsystem context
 * @param port receive port index
 * @param *token (output): pointer to (space for) the token to be received
 * @return number of tokens received on success,
 * @return -1 (FW_ERROR_INVALID_PARAMETER) otherwise.
 * @ingroup group_syscom_host
 */
extern int
ia_css_syscom_recv_port_transfer(
	struct ia_css_syscom_context *context,
	unsigned int port,
	void *token
);

#if HAS_BUTTRESS_FW_BOOT_PARAM_SUPPORT
/**
 * @brief Store subsystem context information in buttress FW boot parameter registers.
 * @context: pointer to the subsystem context
 * @ssid: subsystem id
 * @secure: secure context indicator: 0 - non-secure, 1 - secure
 * @vtl0_addr_mask: VTL0 address mask.  Applicable only when context is 'secure'.
 * @return: 0 on success, -1 (FW_ERROR_INVALID_PARAMETER) otherwise.
 */
extern int
ia_css_syscom_store_fw_boot_params(
	struct ia_css_syscom_context *ctx,
	unsigned int ssid,
	bool secure,
	unsigned int vtl0_addr_mask);

/**
 * @brief Store value to specified buttress FW boot parameter register
 * @reg: buttress FW boot parametre register address
 * @value: value to be stored
 * @return: none
 *
 * DUAL_CMD_CTX_SUPPORT
 * When DRV + TEE is enabled use-case, only TEE can access
 * the buttress fw boot param registers and not DRV.  As a
 * result, SW has added support for DRV to modify the
 * vied_subsystem_store_32/load_32 to differentiate register
 * access for TEE/non-TEE cases.  In the DRV (w/ Tee enabled)
 * case, the internal flow for buttress store/load will go
 * through TEE, which in turn will call the syscom buttress
 * fw boot param store/load API.
 *
 * As this is a SW (and not FW change), it is important for
 * FW teams to coordinate with the SW teams to ensure this
 * SW change is implemented for their platform.
 */
void
ia_css_syscom_buttress_store_fw_boot_param(
	unsigned int reg, unsigned int value);

/**
 * @brief Load value from specified buttress FW boot parameter register
 * @reg: buttress FW boot parmeter register address
 * @return: value of register
 *
 * DUAL_CMD_CTX_SUPPORT
 * When DRV + TEE is enabled use-case, only TEE can access
 * the buttress fw boot param registers and not DRV.  As a
 * result, SW has added support for DRV to modify the
 * vied_subsystem_store_32/load_32 to differentiate register
 * access for TEE/non-TEE cases.  In the DRV (w/ Tee enabled)
 * case, the internal flow for buttress store/load will go
 * through TEE, which in turn will call the syscom buttress
 * fw boot param store/load API.
 *
 * As this is a SW (and not FW change), it is important for
 * FW teams to coordinate with the SW teams to ensure this
 * SW change is implemented for their platform.
 */
unsigned int
ia_css_syscom_buttress_load_fw_boot_param(unsigned int reg);

#endif /* HAS_BUTTRESS_FW_BOOT_PARAM_SUPPORT */

#endif /* __IA_CSS_SYSCOM_H */
