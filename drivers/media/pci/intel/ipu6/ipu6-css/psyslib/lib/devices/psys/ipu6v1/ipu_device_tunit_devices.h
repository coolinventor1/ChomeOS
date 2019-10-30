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

#ifndef __IPU_DEVICE_TUNIT_DEVICES_H
#define __IPU_DEVICE_TUNIT_DEVICES_H

/*  TUnit monitors are categorized as FW and HW depending on the functionality
 *  they offer and the registers they configure to do so.
 *
 *  FW monitors are meant to offer user tracing ability and the
 *  configuration required to do so via EQM registers. These registers
 *  allow user to print user defined FW messages, and generate some HW
 *  messages like program counters, watch-points, branch counters.
 *
 *  HW monitors are meant to generate HW messages for telemetry purposes
 *  using performance countiers. They are configured via GPC and CSI2 registers.
 */

/* TUNITs devices in PSYS */
enum ipu_device_tunit_fw_monitor_id {
#ifdef HAS_ISP0
	IPU_DEVICE_TUNIT_FW_MONITOR_ISP0 = 0,
	IPU_DEVICE_TUNIT_FW_MONITOR_SPC,
#else
	IPU_DEVICE_TUNIT_FW_MONITOR_SPC = 0,
#endif
	IPU_DEVICE_TUNIT_FW_MONITOR_SPP0,
#ifdef HAS_SPP1
	IPU_DEVICE_TUNIT_FW_MONITOR_SPP1,
#endif
	IPU_DEVICE_TUNIT_FW_NUM_MONITORS
};

enum ipu_device_tunit_hw_monitor_id {
#ifdef HAS_ISP0
	IPU_DEVICE_TUNIT_HW_MONITOR_GPC_PS_ISP0 = IPU_DEVICE_TUNIT_FW_MONITOR_ISP0,
#endif
	IPU_DEVICE_TUNIT_HW_MONITOR_GPC_PS_SPC  = IPU_DEVICE_TUNIT_FW_MONITOR_SPC,
	IPU_DEVICE_TUNIT_HW_MONITOR_GPC_PS_SPP0 = IPU_DEVICE_TUNIT_FW_MONITOR_SPP0,
#ifdef HAS_SPP1
	IPU_DEVICE_TUNIT_HW_MONITOR_GPC_PS_SPP1 = IPU_DEVICE_TUNIT_FW_MONITOR_SPP1,
#endif
	IPU_DEVICE_TUNIT_HW_MONITOR_GPC_PS_ISL,
	IPU_DEVICE_TUNIT_HW_MONITOR_GPC_PS_MMU,
	IPU_DEVICE_TUNIT_HW_NUM_MONITORS
};

#endif /* __IPU_DEVICE_TUNIT_DEVICES_H */
