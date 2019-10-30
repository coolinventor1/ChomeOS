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
#ifndef _device_types_h_
#define _device_types_h_

/* Generated with DAI generator 1.3.0 */

/* enumerate for all device types */
typedef enum {
	DAI_TYPE_BB_OUTPUT_FORMATTER,
	DAI_TYPE_BBGDC4,
	DAI_TYPE_BBPOLYPHASE_SCALER,
	DAI_TYPE_BBTNR,
	DAI_TYPE_CELL,
	DAI_TYPE_DFM,
	DAI_TYPE_DVS_CONTROLLER,
	DAI_TYPE_ENTRY,
	DAI_TYPE_ISA_PS_GP_REGS_BLOCK,
	DAI_TYPE_ISF_CIO_SWITCH_INFO,
	DAI_TYPE_ISF_CIO_SWITCH_VC2_INFO,
	DAI_TYPE_LBFF_INFRA_GP_REGS_BLOCK,
	DAI_TYPE_MBR,
	DAI_TYPE_PSA_1_GP_REGS_BLOCK,
	DAI_TYPE_PSA_2_GP_REGS_BLOCK,
	DAI_TYPE_PSA_3_GP_REGS_BLOCK,
	DAI_TYPE_TR_CIO_SWITCH_INFO,
	DAI_TYPE_VEC_TO_STR_V3,
	DAI_TYPE_WPT,
	NUM_DAI_DEVICE_TYPES              = 19
} dai_device_types_t;

#endif /* _device_types_h_ */
