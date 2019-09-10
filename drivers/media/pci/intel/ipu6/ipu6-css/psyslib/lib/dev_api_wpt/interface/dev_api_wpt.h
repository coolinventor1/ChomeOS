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

#ifndef __DEV_API_WPT_H
#define __DEV_API_WPT_H

#include "dev_api_wpt_types.h"

void dev_api_wpt_reset(void);

int dev_api_wpt_set_watchpoints(
		uint32_t n_watchpoints,
		const struct dev_api_wpt_wp_config *watchpoint_configs);

int dev_api_wpt_set_watchpoints_from_bin(
		uint32_t bin_size,
		const void *bin_buffer);

#endif /* __DEV_API_WPT_H */
