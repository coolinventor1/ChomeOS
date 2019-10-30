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

/*
 * TODO: IPU5_SDK Verify that this file is correct when IPU5 SDK has been released.
 */

#ifndef __IPU_DEVICE_SUBSYSTEM_IDS_H
#define __IPU_DEVICE_SUBSYSTEM_IDS_H

enum ipu_device_subsystem_id {
#ifdef ISYS_ID_ZERO
	IPU_DEVICE_ISYS, /* = 0 */
	IPU_DEVICE_PSYS, /* = 1 */
#else
	IPU_DEVICE_PSYS, /* = 0 */
	IPU_DEVICE_ISYS, /* = 1 */
#endif
	IPU_DEVICE_BUTTRESS,
	IPU_DEVICE_SUBSYSTEM_IMR,
	IPU_DEVICE_NUM_SUBSYSTEMS
};

#endif /* __IPU_DEVICE_SUBSYSTEM_IDS_H */
