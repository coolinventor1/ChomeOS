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
#ifndef _mbr_properties_h_
#define _mbr_properties_h_

/* Generated with DAI generator 1.3.0 */

#include <dai/dai_assert.h>
#include <dai/dai_device_access_types.h>
#include <dai/dai_device_info_types.h>
#include <dai/dai_subsystem_property.h>
#include "dai_ipu_top_devices.h"
#include "device_property_types.h"
#include "mbr_properties_types.h"
/* returns a reference to a list of property structs using device ID and the global get_properties function */
static inline const dai_dev_mbr_property_t *
_dai_mbr_get_properties(void)
{
	return dai_subsystem_get_properties()->device_user_properties->all_mbr_properties;
}

/* get property do_not_flatten for a device of type mbr */
static inline dai_property_value_t
dai_mbr_get_do_not_flatten(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_MBR_INSTANCES);
	return _dai_mbr_get_properties()->do_not_flatten[dev];
}

/* get property has_ch_alg_type for a device of type mbr */
static inline dai_property_value_t
dai_mbr_get_has_ch_alg_type(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_MBR_INSTANCES);
	return _dai_mbr_get_properties()->has_ch_alg_type[dev];
}

/* get property has_ch_bpp_bmem for a device of type mbr */
static inline dai_property_value_t
dai_mbr_get_has_ch_bpp_bmem(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_MBR_INSTANCES);
	return _dai_mbr_get_properties()->has_ch_bpp_bmem[dev];
}

/* get property has_ch_bpp_ddr for a device of type mbr */
static inline dai_property_value_t
dai_mbr_get_has_ch_bpp_ddr(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_MBR_INSTANCES);
	return _dai_mbr_get_properties()->has_ch_bpp_ddr[dev];
}

/* get property has_ch_en for a device of type mbr */
static inline dai_property_value_t
dai_mbr_get_has_ch_en(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_MBR_INSTANCES);
	return _dai_mbr_get_properties()->has_ch_en[dev];
}

/* get property has_ch_filter_pad for a device of type mbr */
static inline dai_property_value_t
dai_mbr_get_has_ch_filter_pad(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_MBR_INSTANCES);
	return _dai_mbr_get_properties()->has_ch_filter_pad[dev];
}

/* get property has_ch_frame_ba for a device of type mbr */
static inline dai_property_value_t
dai_mbr_get_has_ch_frame_ba(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_MBR_INSTANCES);
	return _dai_mbr_get_properties()->has_ch_frame_ba[dev];
}

/* get property has_ch_stride for a device of type mbr */
static inline dai_property_value_t
dai_mbr_get_has_ch_stride(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_MBR_INSTANCES);
	return _dai_mbr_get_properties()->has_ch_stride[dev];
}

/* get property has_cord_val_w for a device of type mbr */
static inline dai_property_value_t
dai_mbr_get_has_cord_val_w(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_MBR_INSTANCES);
	return _dai_mbr_get_properties()->has_cord_val_w[dev];
}

/* get property has_dma_ext_unit_height_width for a device of type mbr */
static inline dai_property_value_t
dai_mbr_get_has_dma_ext_unit_height_width(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_MBR_INSTANCES);
	return _dai_mbr_get_properties()->has_dma_ext_unit_height_width[dev];
}

/* get property has_dma_ext_unit_width_width for a device of type mbr */
static inline dai_property_value_t
dai_mbr_get_has_dma_ext_unit_width_width(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_MBR_INSTANCES);
	return _dai_mbr_get_properties()->has_dma_ext_unit_width_width[dev];
}

/* get property has_dma_ext_x_width for a device of type mbr */
static inline dai_property_value_t
dai_mbr_get_has_dma_ext_x_width(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_MBR_INSTANCES);
	return _dai_mbr_get_properties()->has_dma_ext_x_width[dev];
}

/* get property has_dma_ext_y_width for a device of type mbr */
static inline dai_property_value_t
dai_mbr_get_has_dma_ext_y_width(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_MBR_INSTANCES);
	return _dai_mbr_get_properties()->has_dma_ext_y_width[dev];
}

/* get property has_dma_int_x_width for a device of type mbr */
static inline dai_property_value_t
dai_mbr_get_has_dma_int_x_width(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_MBR_INSTANCES);
	return _dai_mbr_get_properties()->has_dma_int_x_width[dev];
}

/* get property has_dma_int_y_width for a device of type mbr */
static inline dai_property_value_t
dai_mbr_get_has_dma_int_y_width(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_MBR_INSTANCES);
	return _dai_mbr_get_properties()->has_dma_int_y_width[dev];
}

/* get property has_enable_for_tnr_or_gdc for a device of type mbr */
static inline dai_property_value_t
dai_mbr_get_has_enable_for_tnr_or_gdc(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_MBR_INSTANCES);
	return _dai_mbr_get_properties()->has_enable_for_tnr_or_gdc[dev];
}

/* get property has_lower_id_w for a device of type mbr */
static inline dai_property_value_t
dai_mbr_get_has_lower_id_w(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_MBR_INSTANCES);
	return _dai_mbr_get_properties()->has_lower_id_w[dev];
}

/* get property has_m_addr_w for a device of type mbr */
static inline dai_property_value_t
dai_mbr_get_has_m_addr_w(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_MBR_INSTANCES);
	return _dai_mbr_get_properties()->has_m_addr_w[dev];
}

/* get property has_max_block_number for a device of type mbr */
static inline dai_property_value_t
dai_mbr_get_has_max_block_number(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_MBR_INSTANCES);
	return _dai_mbr_get_properties()->has_max_block_number[dev];
}

/* get property has_max_number_dma_requests for a device of type mbr */
static inline dai_property_value_t
dai_mbr_get_has_max_number_dma_requests(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_MBR_INSTANCES);
	return _dai_mbr_get_properties()->has_max_number_dma_requests[dev];
}

/* get property has_number_channels for a device of type mbr */
static inline dai_property_value_t
dai_mbr_get_has_number_channels(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_MBR_INSTANCES);
	return _dai_mbr_get_properties()->has_number_channels[dev];
}

/* get property has_span_bank_size for a device of type mbr */
static inline dai_property_value_t
dai_mbr_get_has_span_bank_size(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_MBR_INSTANCES);
	return _dai_mbr_get_properties()->has_span_bank_size[dev];
}

/* get property has_span_ids for a device of type mbr */
static inline dai_property_value_t
dai_mbr_get_has_span_ids(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_MBR_INSTANCES);
	return _dai_mbr_get_properties()->has_span_ids[dev];
}

/* get property has_unit_bank_size for a device of type mbr */
static inline dai_property_value_t
dai_mbr_get_has_unit_bank_size(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_MBR_INSTANCES);
	return _dai_mbr_get_properties()->has_unit_bank_size[dev];
}

/* get property has_unit_ids for a device of type mbr */
static inline dai_property_value_t
dai_mbr_get_has_unit_ids(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_MBR_INSTANCES);
	return _dai_mbr_get_properties()->has_unit_ids[dev];
}

/* get property has_x_cl_width for a device of type mbr */
static inline dai_property_value_t
dai_mbr_get_has_x_cl_width(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_MBR_INSTANCES);
	return _dai_mbr_get_properties()->has_x_cl_width[dev];
}

/* get property has_y_cl_width for a device of type mbr */
static inline dai_property_value_t
dai_mbr_get_has_y_cl_width(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_MBR_INSTANCES);
	return _dai_mbr_get_properties()->has_y_cl_width[dev];
}

/* get property implementation for a device of type mbr */
static inline dai_property_value_t
dai_mbr_get_implementation(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_MBR_INSTANCES);
	return _dai_mbr_get_properties()->implementation[dev];
}

/* get property native_cio2_dblock for a device of type mbr */
static inline dai_property_value_t
dai_mbr_get_native_cio2_dblock(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_MBR_INSTANCES);
	return _dai_mbr_get_properties()->native_cio2_dblock[dev];
}

/* get property native_cioraccept for a device of type mbr */
static inline dai_property_value_t
dai_mbr_get_native_cioraccept(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_MBR_INSTANCES);
	return _dai_mbr_get_properties()->native_cioraccept[dev];
}

/* get property native_ciosrmd for a device of type mbr */
static inline dai_property_value_t
dai_mbr_get_native_ciosrmd(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_MBR_INSTANCES);
	return _dai_mbr_get_properties()->native_ciosrmd[dev];
}

#endif /* _mbr_properties_h_ */
