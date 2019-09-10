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

#ifndef __DEV_API_WPT_CREATE_H
#define __DEV_API_WPT_CREATE_H

#include "dev_api_wpt_types.h"

int dev_api_wpt_create_watchpoint_bin(
		uint32_t n_watchpoints,
		const struct dev_api_wpt_wp_config *watchpoint_configs,
		void *bin_buffer);

uint32_t dev_api_wpt_calc_watchpoint_bin_size(
		uint32_t n_watchpoints);

#endif /* __DEV_API_WPT_CREATE_H */
