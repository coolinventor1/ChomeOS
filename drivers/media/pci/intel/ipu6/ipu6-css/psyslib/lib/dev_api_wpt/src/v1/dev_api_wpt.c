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

#include "dev_api_wpt.h"
#include "dev_api_wpt_trace.h"
#include "dev_api_wpt_print.h"
#include "dev_api_wpt_create.h"
#include "wpt_properties.h"
#include "nci_wpt.h"
#include "cpu_mem_support.h"

void dev_api_wpt_reset(void)
{
	nci_wpt_reset();
}

int dev_api_wpt_set_watchpoints(
		uint32_t n_watchpoints,
		const struct dev_api_wpt_wp_config *watchpoint_configs)
{
	unsigned i;
	unsigned ddr_en_config[NUM_DAI_IPU_TOP_WPT_INSTANCES] = {0};

	if (watchpoint_configs == NULL) {
		IA_CSS_TRACE_0(DEV_API_WPT, ERROR, "Null pointer *watchpoint_configs\n");
		return WPT_ERROR;
	}

	for (i = 0; i < n_watchpoints; ++i) {
		IA_CSS_TRACE_1(DEV_API_WPT, INFO, "Setting watchpoint %d\n", i);
		dev_api_wpt_print_wp_config(&watchpoint_configs[i]);
		if (watchpoint_configs[i].dev_id >= NUM_DAI_IPU_TOP_WPT_INSTANCES) {
			IA_CSS_TRACE_1(DEV_API_WPT, ERROR, "Invalid WPT instance %d\n",
					watchpoint_configs[i].dev_id);
			return WPT_ERROR;
		}
		if (watchpoint_configs[i].wp_id > dai_wpt_get_num_watch_points(watchpoint_configs[i].dev_id)) {
			IA_CSS_TRACE_2(DEV_API_WPT, ERROR,
				"Watch point %d doesn't exist in WPT instance %d\n",
				watchpoint_configs[i].wp_id, watchpoint_configs[i].dev_id);
			return WPT_ERROR;
		}

		ddr_en_config[watchpoint_configs[i].dev_id] |= (0x1 <<  watchpoint_configs[i].wp_id);
		nci_wpt_configure((dai_device_id_t)watchpoint_configs[i].dev_id, watchpoint_configs[i].wp_id, &watchpoint_configs[i].config);
	}

	for (i = 0; i < NUM_DAI_IPU_TOP_WPT_INSTANCES; ++i) {
		/* todo reading from register does not work in IPU6. As a result the ddr_en register
		 * which is shared by all watchpoints in a wpt device will be overwritten
		 * by the last configuration. As a workaround we set the ddr_en register of all
		 * instances with accumulated value.
		 */
		IA_CSS_TRACE_2(DEV_API_WPT, INFO, "WPT instance %d ddr_en_config %x\n", i, ddr_en_config[i]);
		nci_wpt_set_fix_config(i, DAI_WPT_REG_ADDRESSES_FIX_WPT_TRACE_DDR_EN, ddr_en_config[i]);
	}

	return WPT_SUCCESS;
}

int dev_api_wpt_set_watchpoints_from_bin(
		uint32_t bin_size,
		const void *bin_buffer)
{
	uint32_t n_watchpoints;
	uint32_t expected_bin_size;
	const struct dev_api_wpt_wp_config *watchpoint_configs;
	int ret = WPT_SUCCESS;

	if (bin_buffer == NULL) {
		IA_CSS_TRACE_0(DEV_API_WPT, ERROR, "Null pointer *bin_buffer\n");
		return WPT_ERROR;
	}

	if (bin_size < sizeof(n_watchpoints)) {
		IA_CSS_TRACE_1(DEV_API_WPT, ERROR, "bin_size: %d too small\n", bin_size);
		return WPT_ERROR;
	}
	ia_css_cpu_mem_copy(&n_watchpoints, bin_buffer, sizeof(n_watchpoints));
	IA_CSS_TRACE_1(DEV_API_WPT, INFO, "n_watchpoints: %d\n", n_watchpoints);

	expected_bin_size = dev_api_wpt_calc_watchpoint_bin_size(n_watchpoints);
	if (bin_size < expected_bin_size) {
		IA_CSS_TRACE_2(DEV_API_WPT, ERROR, "bin_size: %d smaller than expected %d\n",
				bin_size, expected_bin_size);
		return WPT_ERROR;
	}

	watchpoint_configs = (struct dev_api_wpt_wp_config *) ((char *)bin_buffer + sizeof(n_watchpoints));
	ret = dev_api_wpt_set_watchpoints(n_watchpoints, watchpoint_configs);

	return ret;
}


