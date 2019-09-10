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
#ifndef _psa_3_gp_regs_block_regmem_h_
#define _psa_3_gp_regs_block_regmem_h_

/* Generated with DAI generator 1.3.0 */

/* enumerate for all memories for devices of type psa_3_gp_regs_block */
typedef enum {
	NUM_DAI_PSA_3_GP_REGS_BLOCK_MEMORY_ID = 0
} dai_psa_3_gp_regs_block_memory_id_t;

/* enumerate for all register bank types for devices of type psa_3_gp_regs_block */
typedef enum {
	NUM_DAI_PSA_3_GP_REGS_BLOCK_RB_TYPES = 0
} dai_psa_3_gp_regs_block_rb_types_t;

/* enumerate for all registers for slave port slv_in for devices of type psa_3_gp_regs_block */
typedef enum {
	DAI_PSA_3_GP_REGS_BLOCK_REG_PSA_GP_REGS_ACKBUS_SRST_OUT       = NUM_DAI_PSA_3_GP_REGS_BLOCK_MEMORY_ID,
	DAI_PSA_3_GP_REGS_BLOCK_REG_PSA_GP_REGS_VCSC_SRST_OUT,
	DAI_PSA_3_GP_REGS_BLOCK_REG_PSA_GP_REGS_GLTM_SRST_OUT,
	DAI_PSA_3_GP_REGS_BLOCK_REG_PSA_GP_REGS_XNR_SRST_OUT,
	DAI_PSA_3_GP_REGS_BLOCK_REG_PSA_GP_REGS_VCSC_BP_MUX_SEL,
	DAI_PSA_3_GP_REGS_BLOCK_REG_PSA_GP_REGS_VCSC_TO_GLTM_BLOCK_EN,
	DAI_PSA_3_GP_REGS_BLOCK_REG_PSA_GP_REGS_BNLM_TO_GLTM_BLOCK_EN,
	NUM_DAI_PSA_3_GP_REGS_BLOCK_SLV_IN_REGISTERS                  = 7
} dai_psa_3_gp_regs_block_slv_in_registers_t;

#endif /* _psa_3_gp_regs_block_regmem_h_ */
