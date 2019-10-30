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
#ifndef _dai_internal_routes_ipu_top_sp_control_tile_ps_sp_ext_definitions_h_
#define _dai_internal_routes_ipu_top_sp_control_tile_ps_sp_ext_definitions_h_

/* Generated with DAI generator 1.3.0 */

#include <dai/dai_device_access_types.h>
#include "dai_internal_routes_ipu_top_sp_control_tile_ps_sp_impl.h"
#include "device_types.h"
/* Handles to the internal routes per device types */
 const dai_internal_route_t * const * const dai_ipu_top_sp_control_tile_ps_sp_device_types[NUM_DAI_DEVICE_TYPES] = {
	dai_ipu_top_type_bb_output_formatter_internal_route,
	dai_ipu_top_type_bbgdc4_internal_route,
	dai_ipu_top_type_bbpolyphase_scaler_internal_route,
	dai_ipu_top_type_bbtnr_internal_route,
	dai_ipu_top_type_cell_internal_route,
	dai_ipu_top_type_dfm_internal_route,
	dai_ipu_top_type_dvs_controller_internal_route,
	dai_ipu_top_type_entry_internal_route,
	dai_ipu_top_type_isa_ps_gp_regs_block_internal_route,
	dai_ipu_top_type_isf_cio_switch_info_internal_route,
	dai_ipu_top_type_isf_cio_switch_vc2_info_internal_route,
	dai_ipu_top_type_lbff_infra_gp_regs_block_internal_route,
	dai_ipu_top_type_mbr_internal_route,
	dai_ipu_top_type_psa_1_gp_regs_block_internal_route,
	dai_ipu_top_type_psa_2_gp_regs_block_internal_route,
	dai_ipu_top_type_psa_3_gp_regs_block_internal_route,
	dai_ipu_top_type_tr_cio_switch_info_internal_route,
	dai_ipu_top_type_vec_to_str_v3_internal_route,
	dai_ipu_top_type_wpt_internal_route
};

#endif /* _dai_internal_routes_ipu_top_sp_control_tile_ps_sp_ext_definitions_h_ */
