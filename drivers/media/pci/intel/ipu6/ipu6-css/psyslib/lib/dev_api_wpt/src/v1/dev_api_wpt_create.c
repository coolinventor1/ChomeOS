/*
 * Support for Intel Camera Imaging ISP subsystem.
 * Copyright (c) 2010 - 2016, Intel Corporation.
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

#include "dev_api_wpt_create.h"
#include "dev_api_wpt_types.h"
#include "dev_api_wpt_trace.h"
#include "cpu_mem_support.h"

uint32_t dev_api_wpt_calc_watchpoint_bin_size(
		uint32_t n_watchpoints)
{
	return sizeof(n_watchpoints) + n_watchpoints * sizeof(struct dev_api_wpt_wp_config);
}

int dev_api_wpt_create_watchpoint_bin(
		uint32_t n_watchpoints,
		const struct dev_api_wpt_wp_config *watchpoint_configs,
		void *bin_buffer)
{
	if (watchpoint_configs == NULL) {
		IA_CSS_TRACE_0(DEV_API_WPT, ERROR, "Null pointer *watchpoint_configs\n");
		return WPT_ERROR;
	}
	if (bin_buffer == NULL) {
		IA_CSS_TRACE_0(DEV_API_WPT, ERROR, "Null pointer *bin_buffer\n");
		return WPT_ERROR;
	}
	ia_css_cpu_mem_copy(bin_buffer, &n_watchpoints, sizeof(n_watchpoints));
	bin_buffer = (char *)bin_buffer + sizeof(n_watchpoints);
	ia_css_cpu_mem_copy(bin_buffer, watchpoint_configs, n_watchpoints * sizeof(struct dev_api_wpt_wp_config));

	return WPT_SUCCESS;
}
