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
#ifndef _psa_2_gp_regs_block_regmem_h_
#define _psa_2_gp_regs_block_regmem_h_

/* Generated with DAI generator 1.3.0 */

/* enumerate for all memories for devices of type psa_2_gp_regs_block */
typedef enum {
	NUM_DAI_PSA_2_GP_REGS_BLOCK_MEMORY_ID = 0
} dai_psa_2_gp_regs_block_memory_id_t;

/* enumerate for all register bank types for devices of type psa_2_gp_regs_block */
typedef enum {
	NUM_DAI_PSA_2_GP_REGS_BLOCK_RB_TYPES = 0
} dai_psa_2_gp_regs_block_rb_types_t;

/* enumerate for all registers for slave port slv_in for devices of type psa_2_gp_regs_block */
typedef enum {
	DAI_PSA_2_GP_REGS_BLOCK_REG_PSA_GP_REGS_ACKBUS_SRST_OUT            = NUM_DAI_PSA_2_GP_REGS_BLOCK_MEMORY_ID,
	DAI_PSA_2_GP_REGS_BLOCK_REG_PSA_GP_REGS_ADVANCED_DEMOSAIC_SRST_OUT,
	DAI_PSA_2_GP_REGS_BLOCK_REG_PSA_GP_REGS_VCA_SRST_OUT,
	DAI_PSA_2_GP_REGS_BLOCK_REG_PSA_GP_REGS_YUV1_PROCESSING_SRST_OUT,
	DAI_PSA_2_GP_REGS_BLOCK_REG_PSA_GP_REGS_DVS_SRST_OUT,
	DAI_PSA_2_GP_REGS_BLOCK_REG_PSA_GP_REGS_GTC_SRST_OUT,
	DAI_PSA_2_GP_REGS_BLOCK_REG_PSA_GP_REGS_GAMMA_STAR_SRST_OUT,
	DAI_PSA_2_GP_REGS_BLOCK_REG_PSA_GP_REGS_STILLS_MODE_MUX_SEL,
	DAI_PSA_2_GP_REGS_BLOCK_REG_PSA_GP_REGS_VEC2STR_RGB_4_DEMUX_SEL,
	DAI_PSA_2_GP_REGS_BLOCK_REG_PSA_GP_REGS_STR2VEC_F_INPUT_MUX_SEL,
	DAI_PSA_2_GP_REGS_BLOCK_REG_PSA_GP_REGS_VEC2STR_5_DEMUX_SEL,
	NUM_DAI_PSA_2_GP_REGS_BLOCK_SLV_IN_REGISTERS                       = 11
} dai_psa_2_gp_regs_block_slv_in_registers_t;

#endif /* _psa_2_gp_regs_block_regmem_h_ */
