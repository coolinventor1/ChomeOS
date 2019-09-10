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

#ifndef __NCI_WPT_IMPL_H
#define __NCI_WPT_IMPL_H

#include "nci_wpt.h"
#include "nci_wpt_types.h"

#include "ipu_device_subsystem_ids.h"
#include "dai_ipu_top_devices.h"
#include "dai_device_access_external_config.h"
#include "dai_device_access_external_config_impl.h"
#include "dai_internal_routes_ipu_top_entry.h"
#include "ipu_device_ddr_properties.h"
#include "wpt_properties.h"

#include "nci_wpt_properties.h"
#include "nci_wpt_trace.h"

STORAGE_CLASS_INLINE
void nci_wpt_set_address_range(
		uint32_t dev_id,
		uint32_t wpt_index,
		uint32_t lower_addr,
		uint32_t upper_addr)
{
	assert(dev_id < NUM_DAI_IPU_TOP_WPT_INSTANCES);
	assert(wpt_index < dai_wpt_get_num_watch_points(dev_id));

	nci_wpt_set_idx_config(dev_id,
			DAI_WPT_REG_ADDRESSES_IDX_WPT_LOWER_ADDR,
			wpt_index,
			lower_addr);

	nci_wpt_set_idx_config(dev_id,
			DAI_WPT_REG_ADDRESSES_IDX_WPT_UPPER_ADDR,
			wpt_index,
			upper_addr);
}

/* Enable tracing to DDR.
 * This function reads, modify and write back as
 * the register is shared by all watch points.
 */
STORAGE_CLASS_INLINE
void nci_wpt_enable_wpt_to_ddr(uint32_t dev_id, uint32_t wpt_index)
{
	uint32_t config;

	assert(dev_id < NUM_DAI_IPU_TOP_WPT_INSTANCES);
	assert(wpt_index < dai_wpt_get_num_watch_points(dev_id));

	config = nci_wpt_get_fix_config(dev_id, DAI_WPT_REG_ADDRESSES_FIX_WPT_TRACE_DDR_EN);
	config |= (0x1 << wpt_index);

	nci_wpt_set_fix_config(dev_id, DAI_WPT_REG_ADDRESSES_FIX_WPT_TRACE_DDR_EN, config);
}

STORAGE_CLASS_INLINE
void nci_wpt_set_config_register(
		uint32_t dev_id,
		uint32_t wpt_index,
		const nci_wpt_config_options_t *config)
{
	uint32_t config_data;

	assert(dev_id < NUM_DAI_IPU_TOP_WPT_INSTANCES);
	assert(wpt_index < dai_wpt_get_num_watch_points(dev_id));

	config_data = (config->rd_enable << WPT_CONFIG_IDX_RD_EN_BIT)
			| (config->wr_enable     << WPT_CONFIG_IDX_WR_EN_BIT)
			| (config->wdata_enable  << WPT_CONFIG_IDX_WDATA_EN_BIT)
			| (config->trace_wdata_or_addr_n << WPT_CONFIG_IDX_TRACE_WDATA_OR_ADDR_N_BIT)
			| ((config->min_hit_count - 1)   << WPT_CONFIG_IDX_TRACE_MIN_HITS_BIT);

	nci_wpt_set_idx_config(dev_id,
			DAI_WPT_REG_ADDRESSES_IDX_WPT_CONFIG,
			wpt_index,
			config_data);
}

STORAGE_CLASS_INLINE
void nci_wpt_dump_fix_regs(uint32_t dev_id)
{
	uint32_t data;

	data = nci_wpt_get_fix_config(dev_id,
			DAI_WPT_REG_ADDRESSES_FIX_WPT_TRACE_HEADER);
	IA_CSS_TRACE_1(NCI_WPT, INFO, "DAI_WPT_REG_ADDRESSES_FIX_WPT_TRACE_HEADER  : %x\n", data);

	data = nci_wpt_get_fix_config(dev_id,
			DAI_WPT_REG_ADDRESSES_FIX_WPT_TRACE_ADDRESS);
	IA_CSS_TRACE_1(NCI_WPT, INFO, "DAI_WPT_REG_ADDRESSES_FIX_WPT_TRACE_ADDRESS : %x\n", data);

	data = nci_wpt_get_fix_config(dev_id,
			DAI_WPT_REG_ADDRESSES_FIX_WPT_TRACE_NPK_EN);
	IA_CSS_TRACE_1(NCI_WPT, INFO, "DAI_WPT_REG_ADDRESSES_FIX_WPT_TRACE_NPK_EN  : %x\n", data);

	data = nci_wpt_get_fix_config(dev_id,
			DAI_WPT_REG_ADDRESSES_FIX_WPT_TRACE_DDR_EN);
	IA_CSS_TRACE_1(NCI_WPT, INFO, "DAI_WPT_REG_ADDRESSES_FIX_WPT_TRACE_DDR_EN  : %x\n", data);

	data = nci_wpt_get_fix_config(dev_id,
			DAI_WPT_REG_ADDRESSES_FIX_WPT_TRACE_LPKT);
	IA_CSS_TRACE_1(NCI_WPT, INFO, "DAI_WPT_REG_ADDRESSES_FIX_WPT_TRACE_LPKT    : %x\n", data);

	data = nci_wpt_get_fix_config(dev_id,
			DAI_WPT_REG_ADDRESSES_FIX_WPT_TRACE_LPKT_EN);
	IA_CSS_TRACE_1(NCI_WPT, INFO, "DAI_WPT_REG_ADDRESSES_FIX_WPT_TRACE_LPKT_EN : %x\n", data);
}

NCI_WPT_STORAGE_CLASS_C
void nci_wpt_dump_regs(uint32_t dev_id, uint32_t wpt_idx)
{
	uint32_t data;

	IA_CSS_TRACE_2(NCI_WPT, INFO, "nci_wpt_dump_regs(dev_id %d, wpt_id %d)\n", dev_id, wpt_idx);
	nci_wpt_dump_fix_regs(dev_id);

	data = nci_wpt_get_idx_config(dev_id,
			DAI_WPT_REG_ADDRESSES_IDX_WPT_CONFIG,
			wpt_idx);
	IA_CSS_TRACE_1(NCI_WPT, INFO, "DAI_WPT_REG_ADDRESSES_IDX_WPT_CONFIG        : %x\n", data);

	data = nci_wpt_get_idx_config(dev_id,
			DAI_WPT_REG_ADDRESSES_IDX_WPT_LOWER_ADDR,
			wpt_idx);
	IA_CSS_TRACE_1(NCI_WPT, INFO, "DAI_WPT_REG_ADDRESSES_IDX_WPT_LOWER_ADDR    : %x\n", data);

	data = nci_wpt_get_idx_config(dev_id,
			DAI_WPT_REG_ADDRESSES_IDX_WPT_UPPER_ADDR,
			wpt_idx);
	IA_CSS_TRACE_1(NCI_WPT, INFO, "DAI_WPT_REG_ADDRESSES_IDX_WPT_UPPER_ADDR    : %x\n", data);

	data = nci_wpt_get_idx_config(dev_id,
			DAI_WPT_REG_ADDRESSES_IDX_WPT_WDATA_VAL,
			wpt_idx);
	IA_CSS_TRACE_1(NCI_WPT, INFO, "DAI_WPT_REG_ADDRESSES_IDX_WPT_WDATA_VAL     : %x\n", data);

	data = nci_wpt_get_idx_config(dev_id,
			DAI_WPT_REG_ADDRESSES_IDX_WPT_WDATA_MASK,
			wpt_idx);
	IA_CSS_TRACE_1(NCI_WPT, INFO, "DAI_WPT_REG_ADDRESSES_IDX_WPT_WDATA_MASK    : %x\n", data);

	data = nci_wpt_get_idx_config(dev_id,
			DAI_WPT_REG_ADDRESSES_IDX_WPT_HIT_CNTR,
			wpt_idx);
	IA_CSS_TRACE_1(NCI_WPT, INFO, "DAI_WPT_REG_ADDRESSES_IDX_WPT_HIT_CNTR      : %x\n", data);

	data = nci_wpt_get_idx_config(dev_id,
			DAI_WPT_REG_ADDRESSES_IDX_WPT_ENABLE,
			wpt_idx);
	IA_CSS_TRACE_1(NCI_WPT, INFO, "DAI_WPT_REG_ADDRESSES_IDX_WPT_ENABLE        : %x\n", data);
}

NCI_WPT_STORAGE_CLASS_C
void nci_wpt_reset(void)
{
	unsigned dev_id, wpt;

	IA_CSS_TRACE_0(NCI_WPT, INFO, "nci_wpt_reset\n");

	for (dev_id = 0; dev_id < NUM_DAI_IPU_TOP_WPT_INSTANCES; dev_id++) {
		nci_wpt_set_fix_config(dev_id, DAI_WPT_REG_ADDRESSES_FIX_WPT_TRACE_HEADER, 0);
		nci_wpt_set_fix_config(dev_id, DAI_WPT_REG_ADDRESSES_FIX_WPT_TRACE_ADDRESS, 0);
		nci_wpt_set_fix_config(dev_id, DAI_WPT_REG_ADDRESSES_FIX_WPT_TRACE_NPK_EN, 0);
		nci_wpt_set_fix_config(dev_id, DAI_WPT_REG_ADDRESSES_FIX_WPT_TRACE_DDR_EN, 0);
		nci_wpt_set_fix_config(dev_id, DAI_WPT_REG_ADDRESSES_FIX_WPT_TRACE_LPKT_CLEAR, 0);
		nci_wpt_set_fix_config(dev_id, DAI_WPT_REG_ADDRESSES_FIX_WPT_TRACE_LPKT_EN, 0);

		for (wpt = 0; wpt < dai_wpt_get_num_watch_points(dev_id); ++wpt) {
			nci_wpt_set_idx_config(dev_id, DAI_WPT_REG_ADDRESSES_IDX_WPT_CONFIG, wpt, 0);
			nci_wpt_set_idx_config(dev_id, DAI_WPT_REG_ADDRESSES_IDX_WPT_LOWER_ADDR, wpt, 0);
			nci_wpt_set_idx_config(dev_id, DAI_WPT_REG_ADDRESSES_IDX_WPT_UPPER_ADDR, wpt, 0);
			nci_wpt_set_idx_config(dev_id, DAI_WPT_REG_ADDRESSES_IDX_WPT_WDATA_VAL, wpt, 0);
			nci_wpt_set_idx_config(dev_id, DAI_WPT_REG_ADDRESSES_IDX_WPT_WDATA_MASK, wpt, 0);
			nci_wpt_set_idx_config(dev_id, DAI_WPT_REG_ADDRESSES_IDX_WPT_ENABLE, wpt, 0);
		}
	}
}

NCI_WPT_STORAGE_CLASS_C
uint32_t nci_wpt_get_trace_header()
{
	return NCI_WPT_TRACE_HEADER;
}

NCI_WPT_STORAGE_CLASS_C
uint32_t nci_wpt_get_trace_addr(uint32_t dev_id)
{
	return NCI_WPT_TRACE_ADDR | (dev_id << NCI_WPT_TRACE_ADDR_SHIFT);
}

NCI_WPT_STORAGE_CLASS_C
void nci_wpt_configure(
		uint32_t dev_id,
		uint32_t wpt_index,
		const nci_wpt_config_options_t *config)
{
	/* Set trace header*/
	nci_wpt_set_fix_config(dev_id,
			DAI_WPT_REG_ADDRESSES_FIX_WPT_TRACE_HEADER,
			nci_wpt_get_trace_header());

	/* todo, device id is encode to identify the instance that generated the trace*/
	nci_wpt_set_fix_config(dev_id,
			DAI_WPT_REG_ADDRESSES_FIX_WPT_TRACE_ADDRESS,
			nci_wpt_get_trace_addr(dev_id));

	/* todo this can be optional */
	nci_wpt_set_fix_config(dev_id,
			DAI_WPT_REG_ADDRESSES_FIX_WPT_TRACE_LPKT_EN,
			0);

	/* enable sending traces to ddr*/
	nci_wpt_enable_wpt_to_ddr(dev_id, wpt_index);

	/* packs and set the config register for the wpt*/
	nci_wpt_set_config_register(dev_id, wpt_index, config);

	nci_wpt_set_address_range(dev_id, wpt_index,
			config->lower_addr,
			config->upper_addr);

	nci_wpt_set_idx_config(dev_id,
			DAI_WPT_REG_ADDRESSES_IDX_WPT_WDATA_VAL,
			wpt_index,
			config->wdata_val);

	nci_wpt_set_idx_config(dev_id,
			DAI_WPT_REG_ADDRESSES_IDX_WPT_WDATA_MASK,
			wpt_index,
			config->wdata_mask);

	/*Finally, enable the wpt*/
	nci_wpt_set_idx_config(dev_id,
			DAI_WPT_REG_ADDRESSES_IDX_WPT_ENABLE,
			wpt_index,
			1);
}

/* Example configuration to snoop on read/write
 * requests on transfer dmem
 */
NCI_WPT_STORAGE_CLASS_H
void nci_wpt_configure_example(void);

NCI_WPT_STORAGE_CLASS_C
void nci_wpt_configure_example(void)
{
	/* snoop on transfer dmem*/
	uint32_t dev_id = DAI_IPU_TOP_DMA_TOP_WPT_DMEM;

	nci_wpt_config_options_t wp_dma_config = {
			.rd_enable    = 1,
			.wr_enable    = 1,
			.wdata_enable = 1,
			.trace_wdata_or_addr_n = WPT_WITH_ADDRESS_IN_PAYLOAD,
			.min_hit_count = 1,
			.lower_addr = 0x0,
			.upper_addr = 0x8000,
			.wdata_val  = 0,
			.wdata_mask = 0
	};

	/* reset all wpts*/
	nci_wpt_reset();

	/* use wpt 2 for address that are requested (read/write)*/
	wp_dma_config.trace_wdata_or_addr_n = WPT_WITH_ADDRESS_IN_PAYLOAD;
	nci_wpt_configure(dev_id, 2, &wp_dma_config);

	/* use wpt 4 for the data that was written during write requests*/
	wp_dma_config.trace_wdata_or_addr_n = WPT_WITH_DATA_IN_PAYLOAD;
	nci_wpt_configure(dev_id, 4, &wp_dma_config);
}

#include "nci_wpt_impl_dep.h"

#endif /*__NCI_WPT_IMPL_H */

