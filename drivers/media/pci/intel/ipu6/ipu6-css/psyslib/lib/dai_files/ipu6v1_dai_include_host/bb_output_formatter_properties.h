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
#ifndef _bb_output_formatter_properties_h_
#define _bb_output_formatter_properties_h_

/* Generated with DAI generator 1.3.0 */

#include <dai/dai_assert.h>
#include <dai/dai_device_access_types.h>
#include <dai/dai_device_info_types.h>
#include <dai/dai_subsystem_property.h>
#include "bb_output_formatter_properties_types.h"
#include "dai_ipu_top_devices.h"
#include "device_property_types.h"
/* returns a reference to a list of property structs using device ID and the global get_properties function */
static inline const dai_dev_bb_output_formatter_property_t *
_dai_bb_output_formatter_get_properties(void)
{
	return dai_subsystem_get_properties()->device_user_properties->all_bb_output_formatter_properties;
}

/* get property ack_fifo_depth for a device of type bb_output_formatter */
static inline dai_property_value_t
dai_bb_output_formatter_get_ack_fifo_depth(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BB_OUTPUT_FORMATTER_INSTANCES);
	return _dai_bb_output_formatter_get_properties()->ack_fifo_depth[dev];
}

/* get property cmd_fifo_depth for a device of type bb_output_formatter */
static inline dai_property_value_t
dai_bb_output_formatter_get_cmd_fifo_depth(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BB_OUTPUT_FORMATTER_INSTANCES);
	return _dai_bb_output_formatter_get_properties()->cmd_fifo_depth[dev];
}

/* get property implementation for a device of type bb_output_formatter */
static inline dai_property_value_t
dai_bb_output_formatter_get_implementation(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BB_OUTPUT_FORMATTER_INSTANCES);
	return _dai_bb_output_formatter_get_properties()->implementation[dev];
}

/* get property max_nr_hist_y_lines for a device of type bb_output_formatter */
static inline dai_property_value_t
dai_bb_output_formatter_get_max_nr_hist_y_lines(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BB_OUTPUT_FORMATTER_INSTANCES);
	return _dai_bb_output_formatter_get_properties()->max_nr_hist_y_lines[dev];
}

/* get property max_nr_inp_buffers for a device of type bb_output_formatter */
static inline dai_property_value_t
dai_bb_output_formatter_get_max_nr_inp_buffers(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BB_OUTPUT_FORMATTER_INSTANCES);
	return _dai_bb_output_formatter_get_properties()->max_nr_inp_buffers[dev];
}

/* get property max_nr_out_buf_y_lines for a device of type bb_output_formatter */
static inline dai_property_value_t
dai_bb_output_formatter_get_max_nr_out_buf_y_lines(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BB_OUTPUT_FORMATTER_INSTANCES);
	return _dai_bb_output_formatter_get_properties()->max_nr_out_buf_y_lines[dev];
}

/* get property max_nr_outp_buffers for a device of type bb_output_formatter */
static inline dai_property_value_t
dai_bb_output_formatter_get_max_nr_outp_buffers(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BB_OUTPUT_FORMATTER_INSTANCES);
	return _dai_bb_output_formatter_get_properties()->max_nr_outp_buffers[dev];
}

/* get property max_out_buf_level for a device of type bb_output_formatter */
static inline dai_property_value_t
dai_bb_output_formatter_get_max_out_buf_level(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BB_OUTPUT_FORMATTER_INSTANCES);
	return _dai_bb_output_formatter_get_properties()->max_out_buf_level[dev];
}

/* get property native_cio2_dblock for a device of type bb_output_formatter */
static inline dai_property_value_t
dai_bb_output_formatter_get_native_cio2_dblock(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BB_OUTPUT_FORMATTER_INSTANCES);
	return _dai_bb_output_formatter_get_properties()->native_cio2_dblock[dev];
}

/* get property native_cioraccept for a device of type bb_output_formatter */
static inline dai_property_value_t
dai_bb_output_formatter_get_native_cioraccept(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BB_OUTPUT_FORMATTER_INSTANCES);
	return _dai_bb_output_formatter_get_properties()->native_cioraccept[dev];
}

/* get property native_ciosrmd for a device of type bb_output_formatter */
static inline dai_property_value_t
dai_bb_output_formatter_get_native_ciosrmd(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BB_OUTPUT_FORMATTER_INSTANCES);
	return _dai_bb_output_formatter_get_properties()->native_ciosrmd[dev];
}

/* get property nr_pins for a device of type bb_output_formatter */
static inline dai_property_value_t
dai_bb_output_formatter_get_nr_pins(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BB_OUTPUT_FORMATTER_INSTANCES);
	return _dai_bb_output_formatter_get_properties()->nr_pins[dev];
}

/* get property output_formats for a device of type bb_output_formatter */
static inline dai_property_value_t
dai_bb_output_formatter_get_output_formats(dai_device_id_t dev, int index)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BB_OUTPUT_FORMATTER_INSTANCES);
	return _dai_bb_output_formatter_get_properties()->output_formats[dev][index];
}

/* get property pin_parameters for a device of type bb_output_formatter */
static inline dai_property_value_t
dai_bb_output_formatter_get_pin_parameters(dai_device_id_t dev, int index)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BB_OUTPUT_FORMATTER_INSTANCES);
	return _dai_bb_output_formatter_get_properties()->pin_parameters[dev][index];
}

/* get property pixel_bits for a device of type bb_output_formatter */
static inline dai_property_value_t
dai_bb_output_formatter_get_pixel_bits(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BB_OUTPUT_FORMATTER_INSTANCES);
	return _dai_bb_output_formatter_get_properties()->pixel_bits[dev];
}

/* get property range_pcpc for a device of type bb_output_formatter */
static inline dai_property_value_t
dai_bb_output_formatter_get_range_pcpc(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BB_OUTPUT_FORMATTER_INSTANCES);
	return _dai_bb_output_formatter_get_properties()->range_pcpc[dev];
}

/* get property tiling_support for a device of type bb_output_formatter */
static inline dai_property_value_t
dai_bb_output_formatter_get_tiling_support(dai_device_id_t dev, int index)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BB_OUTPUT_FORMATTER_INSTANCES);
	return _dai_bb_output_formatter_get_properties()->tiling_support[dev][index];
}

/* get property upsample_pcpc for a device of type bb_output_formatter */
static inline dai_property_value_t
dai_bb_output_formatter_get_upsample_pcpc(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BB_OUTPUT_FORMATTER_INSTANCES);
	return _dai_bb_output_formatter_get_properties()->upsample_pcpc[dev];
}

/* get property use_sidpid for a device of type bb_output_formatter */
static inline dai_property_value_t
dai_bb_output_formatter_get_use_sidpid(dai_device_id_t dev)
{
	dai_assert(dev < NUM_DAI_IPU_TOP_BB_OUTPUT_FORMATTER_INSTANCES);
	return _dai_bb_output_formatter_get_properties()->use_sidpid[dev];
}

#endif /* _bb_output_formatter_properties_h_ */
