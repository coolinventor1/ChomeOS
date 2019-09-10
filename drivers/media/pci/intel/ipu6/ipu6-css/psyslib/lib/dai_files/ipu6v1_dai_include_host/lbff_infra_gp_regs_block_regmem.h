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
#ifndef _lbff_infra_gp_regs_block_regmem_h_
#define _lbff_infra_gp_regs_block_regmem_h_

/* Generated with DAI generator 1.3.0 */

/* enumerate for all memories for devices of type lbff_infra_gp_regs_block */
typedef enum {
	NUM_DAI_LBFF_INFRA_GP_REGS_BLOCK_MEMORY_ID = 0
} dai_lbff_infra_gp_regs_block_memory_id_t;

/* enumerate for all register bank types for devices of type lbff_infra_gp_regs_block */
typedef enum {
	NUM_DAI_LBFF_INFRA_GP_REGS_BLOCK_RB_TYPES = 0
} dai_lbff_infra_gp_regs_block_rb_types_t;

/* enumerate for all registers for slave port slv_in for devices of type lbff_infra_gp_regs_block */
typedef enum {
	DAI_LBFF_INFRA_GP_REGS_BLOCK_REG_LBFF_INFRA_GP_REGS_FTA_SRST_OUT                 = NUM_DAI_LBFF_INFRA_GP_REGS_BLOCK_MEMORY_ID,
	DAI_LBFF_INFRA_GP_REGS_BLOCK_REG_LBFF_INFRA_GP_REGS_S2V_C_SRST_OUT,
	DAI_LBFF_INFRA_GP_REGS_BLOCK_REG_LBFF_INFRA_GP_REGS_S2V_D_SRST_OUT,
	DAI_LBFF_INFRA_GP_REGS_BLOCK_REG_LBFF_INFRA_GP_REGS_S2V_E_SRST_OUT,
	DAI_LBFF_INFRA_GP_REGS_BLOCK_REG_LBFF_INFRA_GP_REGS_S2V_F_SRST_OUT,
	DAI_LBFF_INFRA_GP_REGS_BLOCK_REG_LBFF_INFRA_GP_REGS_S2V_G_SRST_OUT,
	DAI_LBFF_INFRA_GP_REGS_BLOCK_REG_LBFF_INFRA_GP_REGS_S2V_H_SRST_OUT,
	DAI_LBFF_INFRA_GP_REGS_BLOCK_REG_LBFF_INFRA_GP_REGS_V2S_1_SRST_OUT,
	DAI_LBFF_INFRA_GP_REGS_BLOCK_REG_LBFF_INFRA_GP_REGS_V2S_4_SRST_OUT,
	DAI_LBFF_INFRA_GP_REGS_BLOCK_REG_LBFF_INFRA_GP_REGS_V2S_5_SRST_OUT,
	DAI_LBFF_INFRA_GP_REGS_BLOCK_REG_LBFF_INFRA_GP_REGS_DFM_SRST_OUT,
	DAI_LBFF_INFRA_GP_REGS_BLOCK_REG_LBFF_INFRA_GP_REGS_W2N_ISA_STRM_ORIG_SRST_OUT,
	DAI_LBFF_INFRA_GP_REGS_BLOCK_REG_LBFF_INFRA_GP_REGS_W2N_ISA_STRM_SCALED_SRST_OUT,
	DAI_LBFF_INFRA_GP_REGS_BLOCK_REG_LBFF_INFRA_GP_REGS_DVS_CTRL_SRST_OUT,
	DAI_LBFF_INFRA_GP_REGS_BLOCK_REG_LBFF_INFRA_GP_REGS_V2S_1_OUTPUT_MUX_SEL,
	DAI_LBFF_INFRA_GP_REGS_BLOCK_REG_LBFF_INFRA_GP_REGS_STR2VEC_C_FRAME_SIZE,
	DAI_LBFF_INFRA_GP_REGS_BLOCK_REG_LBFF_INFRA_GP_REGS_STR2VEC_D_FRAME_SIZE,
	DAI_LBFF_INFRA_GP_REGS_BLOCK_REG_LBFF_INFRA_GP_REGS_STR2VEC_E_FRAME_SIZE,
	DAI_LBFF_INFRA_GP_REGS_BLOCK_REG_LBFF_INFRA_GP_REGS_STR2VEC_F_FRAME_SIZE,
	DAI_LBFF_INFRA_GP_REGS_BLOCK_REG_LBFF_INFRA_GP_REGS_STR2VEC_G_FRAME_SIZE,
	DAI_LBFF_INFRA_GP_REGS_BLOCK_REG_LBFF_INFRA_GP_REGS_STR2VEC_H_FRAME_SIZE,
	NUM_DAI_LBFF_INFRA_GP_REGS_BLOCK_SLV_IN_REGISTERS                                = 21
} dai_lbff_infra_gp_regs_block_slv_in_registers_t;

#endif /* _lbff_infra_gp_regs_block_regmem_h_ */
