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

#ifndef __IA_CSS_PSYS_DEVICE_TYPES_H
#define __IA_CSS_PSYS_DEVICE_TYPES_H

#include "ia_css_psys_process_types.h"


typedef enum ia_css_psys_general_cmd {
	IA_CSS_PSYS_GENERAL_CMD_POWER_DOWN = IA_CSS_N_PROCESS_GROUP_CMDS,
	IA_CSS_PSYS_N_PSYS_GENERAL_CMDS
} ia_css_psys_general_cmd_t;

#endif /* __IA_CSS_PSYS_DEVICE_TYPES_H */
