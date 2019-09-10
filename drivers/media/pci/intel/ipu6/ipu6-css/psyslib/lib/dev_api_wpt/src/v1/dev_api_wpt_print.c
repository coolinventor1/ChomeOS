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

#include "dev_api_wpt_print.h"
#include "dev_api_wpt_types.h"
#include "dev_api_wpt_trace.h"
#include "assert_support.h"

void dev_api_wpt_print_wp_config(
		const struct dev_api_wpt_wp_config *watchpoint_config)
{
	assert(watchpoint_config != NULL);

	IA_CSS_TRACE_0(DEV_API_WPT, VERBOSE, "Dumping watchpoint config {\n");
	IA_CSS_TRACE_1(DEV_API_WPT, VERBOSE,
			"\tdev_id                      : %d\n", watchpoint_config->dev_id);
	IA_CSS_TRACE_1(DEV_API_WPT, VERBOSE,
			"\twp_id                       : %d\n", watchpoint_config->wp_id);
	IA_CSS_TRACE_1(DEV_API_WPT, VERBOSE,
			"\tconfig.rd_enable            : %d\n", watchpoint_config->config.rd_enable);
	IA_CSS_TRACE_1(DEV_API_WPT, VERBOSE,
			"\tconfig.wr_enable            : %d\n", watchpoint_config->config.wr_enable);
	IA_CSS_TRACE_1(DEV_API_WPT, VERBOSE,
			"\tconfig.wdata_enable         : %d\n", watchpoint_config->config.wdata_enable);
	IA_CSS_TRACE_1(DEV_API_WPT, VERBOSE,
			"\tconfig.trace_wdata_or_addr_n: %d\n", watchpoint_config->config.trace_wdata_or_addr_n);
	IA_CSS_TRACE_1(DEV_API_WPT, VERBOSE,
			"\tconfig.min_hit_count        : %d\n", watchpoint_config->config.min_hit_count);
	IA_CSS_TRACE_1(DEV_API_WPT, VERBOSE,
			"\tconfig.lower_addr           : %d\n", watchpoint_config->config.lower_addr);
	IA_CSS_TRACE_1(DEV_API_WPT, VERBOSE,
			"\tconfig.upper_addr           : %d\n", watchpoint_config->config.upper_addr);
	IA_CSS_TRACE_1(DEV_API_WPT, VERBOSE,
			"\tconfig.wdata_val            : %d\n", watchpoint_config->config.wdata_val);
	IA_CSS_TRACE_1(DEV_API_WPT, VERBOSE,
			"\tconfig.wdata_mask           : %d\n", watchpoint_config->config.wdata_mask);
	IA_CSS_TRACE_0(DEV_API_WPT, VERBOSE, "}\n");
}
