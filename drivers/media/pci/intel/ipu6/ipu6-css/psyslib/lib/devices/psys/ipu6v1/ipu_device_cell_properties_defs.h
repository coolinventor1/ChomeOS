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
/* Generated file - please do not edit. */

#ifndef _IPU_DEVICE_CELL_PROPERTIES_DEFS_H_
#define _IPU_DEVICE_CELL_PROPERTIES_DEFS_H_
#ifdef XTENSA
#define SPC0_REGS_CBUS_ADDRESS 0x118000
#define SPC0_DMEM_CBUS_ADDRESS _hrt_master_to_slave_address_host_op0_to_ipu_uc_tile_ps_cioat_dm_sp
#else
#define SPC0_REGS_CBUS_ADDRESS 0x118000
#define SPC0_DMEM_CBUS_ADDRESS 0x100000
#endif
#define SPC0_DMEM_DBUS_ADDRESS SPC0_DMEM_CBUS_ADDRESS
#define SPP0_REGS_CBUS_ADDRESS 0x130000
#define SPP0_DMEM_CBUS_ADDRESS 0x120000
#define SPP0_DMEM_DBUS_ADDRESS SPP0_DMEM_CBUS_ADDRESS
#ifdef HAS_ISP0
#define ISP0_REGS_CBUS_ADDRESS _hrt_master_to_slave_address_host_op0_to_ipu_par_idsp_idsp_tile_top_idsp_sl_stat_ip
#define ISP0_PMEM_CBUS_ADDRESS _hrt_master_to_slave_address_host_op0_to_ipu_par_idsp_idsp_tile_top_idsp_sl_pmem_ip
#define ISP0_DMEM_CBUS_ADDRESS _hrt_master_to_slave_address_host_op0_to_ipu_par_idsp_idsp_tile_top_idsp_sl_dmem_ip
#define ISP0_BMEM_CBUS_ADDRESS _hrt_master_to_slave_address_host_op0_to_ipu_par_idsp_idsp_tile_top_idsp_sl_bmem_ip
#define ISP0_VMEM_CBUS_ADDRESS _hrt_master_to_slave_address_host_op0_to_ipu_par_idsp_idsp_tile_top_idsp_sl_vmem_ip
#define ISP0_PMEM_DBUS_ADDRESS ISP0_PMEM_CBUS_ADDRESS
#define ISP0_DMEM_DBUS_ADDRESS ISP0_PMEM_CBUS_ADDRESS
#define ISP0_BMEM_DBUS_ADDRESS ISP0_BMEM_CBUS_ADDRESS
#define ISP0_VMEM_DBUS_ADDRESS ISP0_VMEM_CBUS_ADDRESS
#endif
#define SPCX_REGS_CBUS_ADDRESS 0x210000
#define SPCX_DMEM_CBUS_ADDRESS 0x200000
#endif /* _IPU_DEVICE_CELL_PROPERTIES_DEFS_H_ */

