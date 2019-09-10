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

#ifndef __IA_CSS_SYSCOM_CONFIG_H
#define __IA_CSS_SYSCOM_CONFIG_H

#include <vied/shared_memory_access.h>
#include <type_support.h>

/**
 * @brief  The syscom size struct which is output of ia_css_syscom_size,
 * input for (external) allocation
 *
 * @ingroup group_syscom
 */
struct ia_css_syscom_size {
	/** @brief Size of host buffer */
	unsigned int cpu;
	/** @brief Size of shared config buffer        (host to cell) */
	unsigned int shm;
	/** @brief Size of shared input queue buffers  (host to cell) */
	unsigned int ibuf;
	/** @brief Size of shared output queue buffers (cell to host) */
	unsigned int obuf;
};

/**
 * @brief syscom buffer struct, output of (external) allocation,
 * input for ia_css_syscom_open
 *
 * @ingroup group_syscom
 */
struct ia_css_syscom_buf {
	char *cpu; /*!< @brief host buffer */

	/** @brief shared memory buffer host address */
	host_virtual_address_t shm_host;

	/** @brief shared memory buffer cell address */
	vied_virtual_address_t shm_cell;

	/** @brief input queue shared buffer host address */
	host_virtual_address_t ibuf_host;

	/** @brief input queue shared buffer cell address */
	vied_virtual_address_t ibuf_cell;

	/** @brief output queue shared buffer host address */
	host_virtual_address_t obuf_host;

	/** @brief output queue shared buffer cell address */
	vied_virtual_address_t obuf_cell;
};

/**
 * @brief queue config
 *
 * @ingroup group_syscom
 */
struct ia_css_syscom_queue_config {
	unsigned int queue_size; /*!< @brief tokens per queue */
	unsigned int token_size; /*!< @brief bytes per token */
};

/**
 * @brief Parameter struct for ia_css_syscom_open
 *
 * @ingroup group_syscom
 */
struct ia_css_syscom_config {
	/**
	 * This member in no longer used in syscom.
	 * It is kept to not break any driver builds, and will be removed when
	 * all assignments have been removed from driver code
	 * address of firmware in DDR/IMR
	*/
	unsigned long long host_firmware_address;

	/** @brief address of firmware in DDR, seen from SPC */
	unsigned int vied_firmware_address;

	unsigned int ssid;
	unsigned int mmid;

	unsigned int num_input_queues;
	unsigned int num_output_queues;
	struct ia_css_syscom_queue_config *input;
	struct ia_css_syscom_queue_config *output;

	unsigned int regs_addr;
	unsigned int dmem_addr;

	/** @brief firmware-specific configuration data */
	void *specific_addr;
	unsigned int specific_size;

	/**
	 * @brief Secure mode
	 * if true; secure syscom in VTIO Case
	 * if false, non-secure syscom
	 */
	bool secure;
	unsigned int vtl0_addr_mask; /* only applicable in 'secure' case */
};

#endif /* __IA_CSS_SYSCOM_CONFIG_H */

