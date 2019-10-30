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

#ifndef __NCI_WPT_IMPL_DEP_H
#define __NCI_WPT_IMPL_DEP_H

#include "nci_wpt.h"
#include "nci_wpt_types.h"

#include "dai_ipu_top_devices.h"
#include "dai_device_access_external_config.h"
#include "dai_device_access_external_config_impl.h"
#include "dai_internal_routes_ipu_top_entry.h"
#include "ipu_device_ddr_properties.h"
#include "wpt_properties.h"

#include "nci_wpt_trace.h"

/************************************************************************/
/*************           WPT register access                    *********/
/************************************************************************/
NCI_WPT_STORAGE_CLASS_C
void nci_wpt_set_fix_config(
		dai_device_id_t dev_instance_id,
		uint32_t reg_id,
		uint32_t data)
{
	const dai_device_route_t *route =
			dai_device_get_route(DAI_TYPE_WPT, dev_instance_id, DAI_WPT_SLV_CFG);
	uint32_t bank_id = DAI_WPT_RB_ADDRESSES_FIX;

	dai_external_config_reg_bank_store_32(route, bank_id, 0, reg_id, data);
}

NCI_WPT_STORAGE_CLASS_C
uint32_t nci_wpt_get_fix_config(
		dai_device_id_t dev_instance_id,
		uint32_t reg_id)
{
	const dai_device_route_t *route =
			dai_device_get_route(DAI_TYPE_WPT, dev_instance_id, DAI_WPT_SLV_CFG);
	uint32_t bank_id = DAI_WPT_RB_ADDRESSES_FIX;
	uint32_t data = dai_external_config_reg_bank_load_32(route, bank_id, 0, reg_id);

	return data;
}

NCI_WPT_STORAGE_CLASS_C
void nci_wpt_set_idx_config(
		dai_device_id_t dev_instance_id,
		uint32_t reg_id,
		uint32_t wpt_index,
		uint32_t data)
{
	uint32_t bank_index = DAI_WPT_RB_ADDRESSES_IDX;
	const dai_device_route_t *route =
			dai_device_get_route(DAI_TYPE_WPT, dev_instance_id, DAI_WPT_SLV_CFG);

	assert(wpt_index < dai_wpt_get_num_watch_points(dev_instance_id));
	dai_external_config_reg_bank_store_32(route, bank_index, wpt_index, reg_id, data);
}

NCI_WPT_STORAGE_CLASS_C
uint32_t nci_wpt_get_idx_config(
		dai_device_id_t dev_instance_id,
		uint32_t reg_id,
		uint32_t wpt_index)
{
	uint32_t bank_id = DAI_WPT_RB_ADDRESSES_IDX;
	const dai_device_route_t *route =
			dai_device_get_route(DAI_TYPE_WPT, dev_instance_id, DAI_WPT_SLV_CFG);

	assert(wpt_index < dai_wpt_get_num_watch_points(dev_instance_id));
	return dai_external_config_reg_bank_load_32(route, bank_id, wpt_index, reg_id);
}

#endif /*__NCI_WPT_IMPL_DEP_H */

