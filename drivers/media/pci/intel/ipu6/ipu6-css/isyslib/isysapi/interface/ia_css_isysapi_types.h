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

#ifndef __IA_CSS_ISYSAPI_TYPES_H
#define __IA_CSS_ISYSAPI_TYPES_H

#include "ia_css_isysapi_fw_types.h"
#include "type_support.h"

#include "ia_css_return_token.h"
#include "ia_css_output_buffer.h"
#include "ia_css_input_buffer.h"
#include "ia_css_terminal_defs.h"

/** @addtogroup group_isysapi
 *  @{
 */

/**
 * buffer partition information
 */
struct ia_css_isys_buffer_partition {
	/** Number of virtual gda pages available for each virtual stream */
	unsigned int num_gda_pages[STREAM_ID_MAX];
};

/**
 * This should contain the driver specified info for sys
 */
struct ia_css_driver_sys_config {
	unsigned int ssid;
	unsigned int mmid;
	unsigned int num_send_queues; /**< Number of MSG send queues */
	unsigned int num_recv_queues; /**< Number of MSG recv queues */
	unsigned int send_queue_size; /**< Max number tokens per queue */
	unsigned int recv_queue_size; /**< Max number tokens per queue */

	unsigned int icache_prefetch; /**< enable prefetching for SPC */
};

/**
 * This should contain the driver specified info for proxy write queues
 */
struct ia_css_driver_proxy_config {
	/** max number of tokens per PROXY send/recv queue.
	 * Proxy queues are used for write access purpose
	 */
	unsigned int proxy_write_queue_size;
};

 /**
 * ISYS device configuration data
 */
struct ia_css_isys_device_cfg_data {
	struct ia_css_driver_sys_config driver_sys;
	/** Information required for the virtual SRAM
	 *  space partition of the streams.
	 */
	struct ia_css_isys_buffer_partition buffer_partition;
	struct ia_css_driver_proxy_config driver_proxy;
	/** Driver needs to set 'secure' to indicate the intention
	 *  when invoking ia_css_isys_context_create() in
	 *  HAS_DUAL_CMD_CTX_SUPPORT case. If 'true', it's for
	 *  secure case.
	 */
	bool secure;
	unsigned vtl0_addr_mask; /* only applicable in 'secure' case */
};

/**
 * Generic resolution structure.
 */
struct ia_css_isys_resolution {
	unsigned int width;
	unsigned int height;
};

/** Describes a single output pin payload buffer */
struct ia_css_isys_output_pin_payload {
	/** Points to output pin buffer - buffer identifier */
	ia_css_return_token out_buf_id;
	/** Points to output pin buffer - CSS Virtual Address */
	ia_css_output_buffer_css_address addr;
	/** Request frame compression (1), or  not (0)
	* If ia_css_isys_output_pin_info::reserve_compression is 0, this must be 0 too.  */
	unsigned int compress;
};

/** Stream-level configuration of a single output pin affecting all frames
 *  in the stream
 */
struct ia_css_isys_output_pin_info {
	/** input pin id/index which is source of
	 *  the data for this output pin */
	unsigned int input_pin_id;
	/** output pin resolution */
	struct ia_css_isys_resolution output_res;
	/** output stride in Bytes (not valid for statistics) */
	unsigned int stride;
	/** pin type */
	enum ia_css_isys_pin_type pt;
	/** frame format type */
	enum ia_css_isys_frame_format_type ft;
	/** pin watermark level in lines */
	unsigned int watermark_in_lines;
	/** assert if pin event should trigger irq */
	unsigned int send_irq;
	/** identifies PPG to connect to, link_id = 0 implies offline
	 *  while link_id > 0 implies buffer_chasing or online mode
	 *  can be entered.
	 *  on this pin (i.e. addressed by ia_css_isys_output_pin_payload::addr) */
	enum ia_css_isys_link_id link_id;
	/** Reserve compression resources for pin. */
	unsigned int reserve_compression;
	/** Minimum size in Bytes of all buffers that will be supplied for capture */
	unsigned int payload_buf_size;
	/** Offsets of compression tile status buffers, per plane, on this pin
	 *  (relative to ia_css_isys_output_pin_payload::addr).
	 *  Set to zero if not in use. */
	unsigned int ts_offsets[PIN_PLANES_MAX];
	/** Value for the register controling remap feature. */
	unsigned int s2m_pixel_soc_pixel_remapping;
	/** Value for the register controlling remap feature of the csi_be device. */
	unsigned int csi_be_soc_pixel_remapping;
	/** stream snoopable(true/VC0) or not snoopable(false/VC1) */
	bool snoopable;
	/** Error handling should be done for
	 *  this output pin or not. Only pins that will go to psys
	 *  should enable it. Set to 0 if not going to psys.
	 *  This cannot be changed per frame.*/
	bool error_handling_enable;
	/** sensor stream name */
	enum ia_css_isys_sensor_info sensor_type;
};

/** Describes a single input pin payload buffer */
struct ia_css_isys_param_pin {
	/** Points to param buffer - buffer identifier */
	ia_css_return_token param_buf_id;
	/** Points to param buffer - CSS Virtual Address */
	ia_css_input_buffer_css_address addr;
};

/** Stream-level configuration of a single output pin affecting all frames
 *  in the stream
 */
struct ia_css_isys_input_pin_info {
	/** input resolution */
	struct ia_css_isys_resolution input_res;
	/** mipi data type */
	enum ia_css_isys_mipi_data_type dt;
	/** defines if legacy long packet header will be stored or
	 *  discarded if discarded, output pin pin type for this
	 * input pin can only be MIPI */
	enum ia_css_isys_mipi_store_mode mipi_store_mode;
	/** defines if MIPI data is encapsulated in some other
	 *  data type */
	enum ia_css_isys_mipi_dt_rename_mode dt_rename_mode;
	/** Encapsulating in mipi data type(what sensor sends) */
	enum ia_css_isys_mipi_data_type mapped_dt;
	/** defines which compression will be in mipi backend  */
	enum ia_css_isys_mipi_compression_type mipi_decompression;
	/** Control whether to crop the first and last line of the
	 *  input image. Crop done by HW device. */
	bool crop_first_and_last_lines;
};

/**
 * Describes the ISA cfg
 */
struct ia_css_isys_isa_cfg {
	/** Sets resolution information neeed by the IS GP registers,
	 * For index IA_CSS_ISYS_RESOLUTION_INFO_POST_ISA_NONSCALED,
	 * it is needed when there is RAW_NS pin
	 * For index IA_CSS_ISYS_RESOLUTION_INFO_POST_ISA_SCALED,
	 * it is needed when there is RAW_S pin
	 */
	struct ia_css_isys_resolution isa_res[N_IA_CSS_ISYS_RESOLUTION_INFO];
	/** acc id 0, set if process required */
	unsigned int blc_enabled;
	/** acc id 1, set if process required */
	unsigned int lsc_enabled;
	/** acc id 2, set if process required */
	unsigned int dpc_enabled;
	/** acc id 3, set if process required */
	unsigned int downscaler_enabled;
	/** acc id 4, set if process required */
	unsigned int awb_enabled;
	/** acc id 5, set if process required */
	unsigned int af_enabled;
	/** acc id 6, set if process required */
	unsigned int ae_enabled;
	/** acc id 7, disabled, or type of paf enabled*/
	enum ia_css_isys_type_paf paf_type;
	/** Send irq for any statistics buffers which got completed */
	unsigned int send_irq_stats_ready;
	/** Send response for any statistics buffers which got completed */
	unsigned int send_resp_stats_ready;
};

/**
 * Cropping coordinates
 *
 * - Left/Top offsets are INCLUDED
 * - Right/Bottom offsets are EXCLUDED
 * - Horizontal: [left_offset,right_offset)
 * - Vertical: [top_offset,bottom_offset)
 * - Padding is supported
 */
struct ia_css_isys_cropping {
	int top_offset;
	int left_offset;
	int bottom_offset;
	int right_offset;
};

 /**
 * ISYS stream configuration top level data structure
 */
struct ia_css_isys_stream_cfg_data {
	/** Stream source index e.g. MIPI_generator_0, CSI2-rx_1 */
	enum ia_css_isys_stream_source src;
	/** MIPI Virtual Channel (up to 4 virtual per physical channel) */
	enum ia_css_isys_mipi_vc vc;
	/** indicates whether stream requires ISL and how */
	enum ia_css_isys_isl_use isl_use;
	/** de-compression setting for User Defined Data */
	unsigned int compfmt;
	/** details about what ACCs are active if ISA is used.  @note No ISA in IPU5 and up. */
	struct ia_css_isys_isa_cfg isa_cfg;
	/** defines cropping resolution for the
	 *  maximum number of input pins which can be cropped,
	 *  it is directly mapped to the HW devices */
	struct ia_css_isys_cropping crop[N_IA_CSS_ISYS_CROPPING_LOCATION];
	/** send irq on discarded frame sof response
	 *  - if '1' it will override the send_resp_sof_discarded and send
	 *    the response
	 *  - if '0' the send_resp_sof_discarded will determine whether to
	 *    send the response */
	unsigned int send_irq_sof_discarded;
	/** send irq on discarded frame eof response
	 *  - if '1' it will override the send_resp_eof_discarded and send
	 *	  the response
	 *	- if '0' the send_resp_eof_discarded will determine whether to
	 *    send the response */
	unsigned int send_irq_eof_discarded;
	/** send response for discarded frame sof detected,
	 *  used only when send_irq_sof_discarded is '0' */
	unsigned int send_resp_sof_discarded;
	/** send response for discarded frame eof detected,
	 *  used only when send_irq_eof_discarded is '0' */
	unsigned int send_resp_eof_discarded;
	/** Number of enabled input pins. @see input_pins */
	unsigned int nof_input_pins;
	/** Number of enabled output pins. @see output_pins */
	unsigned int nof_output_pins;
	/** Array of input pin configuration structures */
	struct ia_css_isys_input_pin_info input_pins[MAX_IPINS];
	/** Array of output pin configuration structures */
	struct ia_css_isys_output_pin_info output_pins[MAX_OPINS];
};

/** Frame buffer set.  Supplies all buffers required for a single
 *  frame capture request, as well as other per-frame configuration.
 */
struct ia_css_isys_frame_buff_set {
	/** output pin addresses and more */
	struct ia_css_isys_output_pin_payload output_pins[MAX_OPINS];
	/** process_group_light buffer address */
	struct ia_css_isys_param_pin process_group_light;
	/** send irq on frame sof response
	 * - if '1' it will override the send_resp_sof and send
	 *   the response
	 * - if '0' the send_resp_sof will determine whether to send
	 *   the response */
	unsigned int send_irq_sof;
	/** send irq on frame eof response
	 * - if '1' it will override the send_resp_eof and send
	 *   the response
	 * - if '0' the send_resp_eof will determine whether to send
	 *   the response */
	unsigned int send_irq_eof;
	/** send irq on capture ack */
	unsigned int send_irq_capture_ack;
	/** send irq on capture done */
	unsigned int send_irq_capture_done;
	/** send response for frame sof detected,
	 *  used only when send_irq_sof is '0' */
	unsigned int send_resp_sof;
	/** send response for frame eof detected,
	 *  used only when send_irq_eof is '0' */
	unsigned int send_resp_eof;
	/**  frame number associated with this buffer set. */
	uint8_t      frame_counter;
};

/** Response message to a command message
 */
struct ia_css_isys_resp_info {
	/** response type */
	enum ia_css_isys_resp_type type;
	/** stream id the response corresponds to */
	unsigned int stream_handle;
	/** Time information for event if available */
	unsigned int timestamp[2];
	/** error code if something went wrong */
	enum ia_css_isys_error error;
	/** depending on error code, it may contain additional
	 *  error info */
	unsigned int error_details;
	/** this var is valid for pin event related responses,
	 *  contains pin addresses */
	struct ia_css_isys_output_pin_payload pin;
	/** this var is valid for pin event related responses,
	 *  contains pin id that the pin payload corresponds to */
	unsigned int pin_id;
	/** this var is valid for stats ready related responses,
	 *  contains process group addresses */
	struct ia_css_isys_param_pin process_group_light;
	/** this var is valid for stats ready related responses,
	 *  contains accelerator id that finished producing
	 *  all related statistics */
	unsigned int acc_id;
	/** valid for STREAM_START_AND_CAPTURE_DONE,
	 *  STREAM_CAPTURE_DONE and STREAM_CAPTURE_DISCARDED */
	uint8_t      frame_counter;
	/** indicates if frame was written direct (online mode) or to DDR. */
	uint8_t      written_direct;
};

/**
 */
struct ia_css_proxy_write_req_val {
	/** Unique identifier for the write request
	 *  (in case multiple write requests are issued for same register) */
	uint32_t request_id;
	/** region id for the write request */
	uint32_t region_index;
	/** Offset to the specific register within the region */
	uint32_t offset;
	/** Value to be written to register */
	uint32_t value;
};

/**
 */
struct ia_css_proxy_write_req_resp {
	/** Unique identifier for the write request
	 *  (in case multiple write requests are issued for same register) */
	uint32_t request_id;
	/** error code if something went wrong */
	enum ia_css_proxy_error error;
	/** error detail includes either offset or region index
	 *  information which caused proxy request to be rejected
	 *	(invalid access request) */
	uint32_t error_details;
};

/** @} */

#endif /* __IA_CSS_ISYSAPI_TYPES_H */
