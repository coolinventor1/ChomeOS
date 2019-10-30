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
#ifndef _bb_output_formatter_properties_types_h_
#define _bb_output_formatter_properties_types_h_

/* Generated with DAI generator 1.3.0 */

#include <dai/dai_device_info_types.h>
/* type definition for a struct that holds lists of all properties for devices of type 'CustomDeviceType bb_output_formatter (0 instances, 1 derived types)' */
struct dai_dev_bb_output_formatter_property_s {
	const dai_property_value8_t * const ack_fifo_depth;
	const dai_property_value8_t * const cmd_fifo_depth;
	const dai_property_value8_t * const implementation;
	const dai_property_value8_t * const max_nr_hist_y_lines;
	const dai_property_value8_t * const max_nr_inp_buffers;
	const dai_property_value8_t * const max_nr_out_buf_y_lines;
	const dai_property_value8_t * const max_nr_outp_buffers;
	const dai_property_value8_t * const max_out_buf_level;
	const dai_property_value8_t * const native_cio2_dblock;
	const dai_property_value8_t * const native_cioraccept;
	const dai_property_value8_t * const native_ciosrmd;
	const dai_property_value8_t * const nr_pins;
	const dai_property_value8_t * const * const output_formats;
	const dai_property_value8_t * const * const pin_parameters;
	const dai_property_value8_t * const pixel_bits;
	const dai_property_value8_t * const range_pcpc;
	const dai_property_value8_t * const * const tiling_support;
	const dai_property_value8_t * const upsample_pcpc;
	const dai_property_value8_t * const use_sidpid;
};
typedef struct dai_dev_bb_output_formatter_property_s dai_dev_bb_output_formatter_property_t;

#endif /* _bb_output_formatter_properties_types_h_ */
