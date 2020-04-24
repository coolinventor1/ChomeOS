/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * Virtio Video Device
 *
 * This header is BSD licensed so anyone can use the definitions
 * to implement compatible drivers/servers:
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. Neither the name of IBM nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * ``AS IS'' AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL IBM OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF
 * USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT
 * OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 *
 * Copyright (C) 2019 OpenSynergy GmbH.
 */

#ifndef _UAPI_LINUX_VIRTIO_VIDEO_H
#define _UAPI_LINUX_VIRTIO_VIDEO_H

#include <linux/types.h>
#include <linux/virtio_config.h>
#include <linux/virtio_video_format.h>

/*
 * Feature bits
 */

/* Guest pages can be used for video buffers. */
#define VIRTIO_VIDEO_F_RESOURCE_GUEST_PAGES 0
/*
 * The host can process buffers even if they are non-contiguous memory such as
 * scatter-gather lists.
 */
#define VIRTIO_VIDEO_F_RESOURCE_NON_CONTIG 1
/* Objects exported by another virtio device can be used for video buffers */
#define VIRTIO_VIDEO_F_RESOURCE_VIRTIO_OBJECT 2

#define VIRTIO_VIDEO_MAX_PLANES 8

/*
 * Config
 */

struct virtio_video_config {
	__le32 version;
	__le32 caps_length;
	__le32 max_resp_length;
};

/*
 * Commands
 */

enum virtio_video_cmd_type {
	/* Global */
	VIRTIO_VIDEO_CMD_DEVICE_QUERY_CAPS = 0x0100,

	/* Stream */
	VIRTIO_VIDEO_CMD_STREAM_CREATE = 0x0200,
	VIRTIO_VIDEO_CMD_STREAM_DESTROY,
	VIRTIO_VIDEO_CMD_STREAM_GET_PARAMS,
	VIRTIO_VIDEO_CMD_STREAM_SET_PARAMS,
	VIRTIO_VIDEO_CMD_STREAM_DRAIN,

	/* Queue */
	VIRTIO_VIDEO_CMD_QUEUE_CLEAR = 0x300,
	VIRTIO_VIDEO_CMD_QUEUE_DESTROY_RESOURCES,

	/* Resource*/
	VIRTIO_VIDEO_CMD_RESOURCE_CREATE = 0x400,
	VIRTIO_VIDEO_CMD_RESOURCE_REASSIGN_OBJECT,
	VIRTIO_VIDEO_CMD_RESOURCE_QUEUE,
};

enum virtio_video_result {
	/* Success */
	VIRTIO_VIDEO_RESULT_OK = 0x000,

	/* Error */
	VIRTIO_VIDEO_RESULT_ERR_INVALID_OPERATION = 0x0100,
	VIRTIO_VIDEO_RESULT_ERR_INVALID_STREAM_ID,
	VIRTIO_VIDEO_RESULT_ERR_INVALID_RESOURCE_ID,
	VIRTIO_VIDEO_RESULT_ERR_INVALID_PARAMETER,
	VIRTIO_VIDEO_RESULT_ERR_CANCELED,
	VIRTIO_VIDEO_RESULT_ERR_OUT_OF_MEMORY,
};

enum virtio_video_queue_type {
	VIRTIO_VIDEO_QUEUE_TYPE_INPUT = 0x100,
	VIRTIO_VIDEO_QUEUE_TYPE_OUTPUT,
};

/* VIRTIO_VIDEO_CMD_DEVICE_QUERY_CAPS */
struct virtio_video_device_query_caps {
	__le32 cmd_type; /* VIRITIO_VIDEO_CMD_* */
	__u8 padding[4];
};

enum virtio_video_planes_layout {
	VIRTIO_VIDEO_PLANES_LAYOUT_SINGLE_BUFFER = 1,
	VIRTIO_VIDEO_PLANES_LAYOUT_PER_PLANE,
};

struct virtio_video_image_format_range {
	__le32 min;
	__le32 max;
	__le32 step;
	__u8 padding[4];
};

struct virtio_video_image_format_frame {
	struct virtio_video_image_format_range width;
	struct virtio_video_image_format_range height;
	__le32 num_rates;
	__u8 padding[4];
	struct virtio_video_image_format_range frame_rates[];
};

struct virtio_video_image_format_desc {
	__le32 format; /* VIRTIO_VIDOE_CMD_IMAGE_FORMAT_* */
	__le32 planes_layout; /* Bitmask with VIRTIO_VIDEO_PLANES_LAYOUT_* */
	__le32 plane_align;
	__le32 num_frames;
	struct virtio_video_image_format_frame frames[];
};

union virtio_video_codec_info {
	struct virtio_video_codec_h264 h264;
	struct virtio_video_codec_hevc hevc;
	struct virtio_video_codec_vp8  vp8;
	struct virtio_video_codec_vp9  vp9;
	__u8 align[8];
};

struct virtio_video_coded_format_desc {
	__le32 format; /* VIRTIO_VIDEO_CODED_FORMAT_* */
	__le32 num_info;
	union virtio_video_codec_info codec_info[];
};

struct virtio_video_device_query_caps_resp {
	__le32 result; /* VIRTIO_VIDEO_RESULT_* */
	__le32 num_image_formats;
	__le32 num_coded_formats;
	/* Followed by struct virtio_video_image_format_desc image_formats[] */
	/* Followed by struct virtio_video_coded_format_desc coded_formats[] */
};

/* VIRTIO_VIDEO_CMD_STREAM_CREATE */
enum virtio_video_mem_type {
	VIRTIO_VIDEO_MEM_TYPE_GUEST_PAGES,
	VIRTIO_VIDEO_MEM_TYPE_VIRTIO_OBJECT,
};

struct virtio_video_stream_create {
	__le32 cmd_type; /* VIRITIO_VIDEO_CMD_* */
	__le32 in_mem_type; /* One of VIRTIO_VIDEO_MEM_TYPE_* types */
	__le32 out_mem_type; /* One of VIRTIO_VIDEO_MEM_TYPE_* types */
	__le32 coded_format; /* One of VIRTIO_VIDEO_FORMAT_* types */
	__u8 padding[4];
};

struct virtio_video_stream_create_resp {
	__le32 result; /* VIRTIO_VIDEO_RESULT_* */
	__le32 stream_id;
};

/* VIRTIO_VIDEO_CMD_STREAM_DESTROY */
struct virtio_video_stream_destroy {
	__le32 cmd_type; /* VIRTIO_VIDEO_CMD_TYPE_* */
	__le32 stream_id;
};

struct virtio_video_stream_destroy_resp {
	__le32 result; /* VIRTIO_VIDEO_RESULT_* */
};

/* VIRTIO_VIDEO_CMD_STREAM_{GET,SET}_PARAMS */
struct virtio_video_plane_format {
	__le32 plane_size;
	__le32 stride;
};

struct virtio_video_crop {
	__le32 left;
	__le32 top;
	__le32 width;
	__le32 height;
};

enum virtio_video_rate_control {
	VIRTIO_VIDEO_RATE_CONTROL_FRAME = 1,
	VIRTIO_VIDEO_RATE_CONTROL_MACRO_BLOCK,
};

struct virtio_video_rc_range {
	__le32 min_qp;
	__le32 max_qp;
};

struct virtio_video_frame_qp {
	__le32 iframe_qp;
	__le32 pframe_qp;
	__le32 bframe_qp;
	__u8 paddings[4];
};

union virtio_video_quantization_param {
	struct virtio_video_rc_range rc;
	struct virtio_video_frame_qp no_rc;
};

struct virtio_video_params {
	/* Coded format */
	__le32 coded_format; /* VIRTIO_VIDEO_CODED_FORMAT_* */
	__le32 min_coded_buffers;
	__le32 max_coded_buffers;
	__le32 cur_coded_buffers;
	__le32 bitrate;
	union virtio_video_codec_info codec_info;

	/* Image format */
	__le32 image_format; /* VIRTIO_VIDEO_IMAGE_FORMAT_* */
	__le32 min_image_buffers;
	__le32 max_image_buffers;
	__le32 cur_image_buffers;
	__le32 width;
	__le32 height;
	struct virtio_video_crop crop;
	__le32 frame_rate;
	__le32 num_planes;
	struct virtio_video_plane_format plane_formats[VIRTIO_VIDEO_MAX_PLANES];

	/* Bit rate  (for encoder) */
	__le32 min_bit_rate;
	__le32 max_bit_rate;
	__le32 cur_bit_rate;

	/* Quantization parameter (for encoder) */
	__le32 rc_mode; /* VIRTIO_VIDEO_RATE_CONTROL_* */
	union virtio_video_quantization_param qp;
};

struct virtio_video_stream_get_params {
	__le32 cmd_type; /* VIRTIO_VIDEO_CMD_TYPE_* */
	__le32 stream_id;
};

struct virtio_video_stream_get_params_resp {
	__le32 result; /* VIRTIO_VIDEO_RESULT_* */
	struct virtio_video_params params;
};

struct virtio_video_stream_set_params {
	__le32 cmd_type; /* VIRTIO_VIDEO_CMD_TYPE_* */
	__le32 stream_id;
	struct virtio_video_params params;
};

struct virtio_video_stream_set_params_resp {
	__le32 result; /* VIRTIO_VIDEO_RESULT_* */
	struct virtio_video_params params;
};

/* VIRTIO_VIDEO_CMD_STREAM_DRAIN */
struct virtio_video_stream_drain {
	__le32 cmd_type; /* VIRTIO_VIDEO_CMD_TYPE_* */
	__le32 stream_id;
};

struct virtio_video_stream_drain_resp {
	__le32 result; /* VIRTIO_VIDEO_RESULT_* */
};

/* VIRTIO_VIDEO_CMD_QUEUE_CLEAR */
struct virtio_video_queue_clear {
	__le32 cmd_type; /* VIRTIO_VIDEO_CMD_TYPE_* */
	__le32 stream_id;
	__le32 queue_type; /* One of VIRTIO_VIDEO_QUEUE_TYPE_* types */
	__u8 padding[4];
};

struct virtio_video_queue_clear_resp {
	__le32 result; /* VIRTIO_VIDEO_RESULT_* */
};

/* VIRTIO_VIDEO_CMD_QUEUE_DESTROY_RESOURCES */
struct virtio_video_queue_destroy_resources {
	__le32 cmd_type; /* VIRTIO_VIDEO_CMD_TYPE_* */
	__le32 stream_id;
	__le32 queue_type; /* One of VIRTIO_VIDEO_QUEUE_TYPE_* types */
	__u8 padding[4];
};

struct virtio_video_queue_destroy_resources_resp {
	__le32 result; /* VIRTIO_VIDEO_RESULT_* */
};


/* VIRTIO_VIDEO_CMD_RESOURCE_CREATE */
struct virtio_video_mem_entry {
	__le64 addr;
	__le32 length;
	__u8 padding[4];
};

struct virtio_video_object_entry {
	__u8 uuid[16];
};

struct virtio_video_resource_create {
	__le32 cmd_type; /* VIRTIO_VIDEO_CMD_TYPE_* */
	__le32 stream_id;
	__le32 queue_type; /* One of VIRTIO_VIDEO_QUEUE_TYPE_* types */
	__le32 planes_layout;
	__le32 plane_offsets[VIRTIO_VIDEO_MAX_PLANES];
	__le32 num_entries[VIRTIO_VIDEO_MAX_PLANES];
	/**
	 * Followed by either
	 * - struct virtio_video_mem_entry entries[]
	 *   for VIRTIO_VIDEO_MEM_TYPE_GUEST_PAGES
	 * - struct virtio_video_object_entry entries[]
	 *   for VIRTIO_VIDEO_MEM_TYPE_VIRTIO_OBJECT
	 */
};

struct virtio_video_resource_create_resp {
	__le32 result; /* VIRTIO_VIDEO_RESULT_* */
	__le32 resource_id;
};

/* VIRTIO_VIDEO_CMD_RESOURCE_REASSIGN_OBJECT */
struct virtio_video_resource_reassign_object {
	__le32 cmd_type; /* VIRTIO_VIDEO_CMD_TYPE_* */
	__le32 stream_id;
	__le32 resource_id;
	struct virtio_video_object_entry entries[];
};

struct virtio_video_resource_reassign_object_resp {
	__le32 result; /* VIRTIO_VIDEO_RESULT_* */
};

/* VIRTIO_VIDEO_CMD_RESOURCE_QUEUE */
enum virtio_video_frame_flag {
	VIRTIO_VIDEO_FRAME_FLAG_FORCE_KEY_FRAME = 0x0001,
};


struct virtio_video_resource_queue {
	__le32 cmd_type; /* VIRTIO_VIDEO_CMD_TYPE_* */
	__le32 stream_id;
	__le32 queue_type; /* One of VIRTIO_VIDEO_QUEUE_TYPE_* types */
	__le32 resource_id;
	__le32 frame_flag; /* Bitmask with VIRTIO_VIDEO_FRAME_FLAG_* */
	__u8 padding[4];
	__le64 timestamp;
	__le32 data_sizes[VIRTIO_VIDEO_MAX_PLANES];
};

enum virtio_video_buffer_flag {
	VIRTIO_VIDEO_BUFFER_FLAG_ERR = 0x0001,
	VIRTIO_VIDEO_BUFFER_FLAG_EOS = 0x0002,

	/* Encoder only */
	VIRTIO_VIDEO_BUFFER_FLAG_IFRAME = 0x0004,
	VIRTIO_VIDEO_BUFFER_FLAG_PFRAME = 0x0008,
	VIRTIO_VIDEO_BUFFER_FLAG_BFRAME = 0x0010,
};

struct virtio_video_resource_queue_resp {
	__le32 result; /* VIRTIO_VIDEO_RESULT_* */
	__le32 flags; /* One of VIRTIO_VIDEO_BUFFER_FLAG_* flags */
	__le64 timestamp;
	__le32 data_sizes[VIRTIO_VIDEO_MAX_PLANES];
};

/*
 * Events
 */

enum virtio_video_event_type {
	/* For all devices */
	VIRTIO_VIDEO_EVENT_ERROR = 0x0100,

	/* For decoder only */
	VIRTIO_VIDEO_EVENT_DECODER_RESOLUTION_CHANGED = 0x0200,
};

struct virtio_video_event {
	__le32 event_type; /* One of VIRTIO_VIDEO_EVENT_* types */
	__le32 stream_id;
};

#endif /* _UAPI_LINUX_VIRTIO_VIDEO_H */
