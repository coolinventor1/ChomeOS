/*
 * Copyright (c) 2017 Intel Corporation.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License version
 * 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#ifndef __IPU3_CSS_H
#define __IPU3_CSS_H

#include <linux/videodev2.h>
#include <linux/types.h>
#include <media/v4l2-ctrls.h>
#include <media/videobuf2-core.h>

#include "ipu3-uapi.h"
#include "ipu3-abi.h"

/* 2 stages for split isp pipeline, 1 for scaling */
#define IMGU_NUM_SP			2
#define IMGU_MAX_PIPELINE_NUM		20

/* For DVS etc., format FRAME_FMT_YUV420_16 */
#define IPU3_CSS_AUX_FRAME_REF		0
/* For temporal noise reduction DVS etc., format FRAME_FMT_YUV_LINE */
#define IPU3_CSS_AUX_FRAME_TNR		1
#define IPU3_CSS_AUX_FRAME_TYPES	2	/* REF and TNR */
#define IPU3_CSS_AUX_FRAMES		2	/* 2 for REF and 2 for TNR */

#define IPU3_CSS_QUEUE_IN		0
#define IPU3_CSS_QUEUE_PARAMS		1
#define IPU3_CSS_QUEUE_OUT		2
#define IPU3_CSS_QUEUE_VF		3
#define IPU3_CSS_QUEUE_STAT_3A		4
#define IPU3_CSS_QUEUE_STAT_DVS		5
#define IPU3_CSS_QUEUE_STAT_LACE	6
#define IPU3_CSS_QUEUES			7

#define IPU3_CSS_RECT_EFFECTIVE		0       /* Effective resolution */
#define IPU3_CSS_RECT_BDS		1       /* Resolution after BDS */
#define IPU3_CSS_RECT_ENVELOPE		2       /* DVS envelope size */
#define IPU3_CSS_RECTS			3

#define IPU3_CSS_POOL_SIZE		4

#define IA_CSS_BINARY_MODE_PRIMARY	2
#define IA_CSS_BINARY_MODE_VIDEO	3

/*
 * The pipe id type, distinguishes the kind of pipes that
 * can be run in parallel.
 */
enum ipu3_css_pipe_id {
	IPU3_CSS_PIPE_ID_PREVIEW,
	IPU3_CSS_PIPE_ID_COPY,
	IPU3_CSS_PIPE_ID_VIDEO,
	IPU3_CSS_PIPE_ID_CAPTURE,
	IPU3_CSS_PIPE_ID_YUVPP,
	IPU3_CSS_PIPE_ID_ACC,
	IPU3_CSS_PIPE_ID_NUM
};

enum ipu3_css_ctrl {
	IPU3_CSS_CTRL_AE_GRID,
	IPU3_CSS_CTRLS,
};

struct ipu3_css_map {
	size_t size;
	void *vaddr;
	dma_addr_t daddr;
};

struct ipu3_css_resolution {
	u32 w;
	u32 h;
};

enum ipu3_css_buffer_state {
	IPU3_CSS_BUFFER_NEW,	/* Not yet queued */
	IPU3_CSS_BUFFER_QUEUED,	/* Queued, waiting to be filled */
	IPU3_CSS_BUFFER_DONE,	/* Finished processing, removed from queue */
	IPU3_CSS_BUFFER_FAILED,	/* Was not processed, removed from queue */
};

struct ipu3_css_buffer {
	/* Private fields: user doesn't touch */
	dma_addr_t daddr;
	unsigned int queue;
	enum ipu3_css_buffer_state state;
	struct list_head list;
	u8 queue_pos;
};

struct ipu3_css_format {
	u32 pixelformat;
	enum v4l2_colorspace colorspace;
	enum ipu3_uapi_frame_format frame_format;
	enum ipu3_uapi_bayer_order bayer_order;
	enum ipu3_uapi_osys_format osys_format;
	enum ipu3_uapi_osys_tiling osys_tiling;
	u32 bytesperpixel_num;	/* Bytes per pixel in first plane * 50 */
	u8 bit_depth;		/* Effective bits per pixel */
	u8 chroma_decim;	/* Chroma plane decimation, 0=no chroma plane */
	u8 width_align;		/* Alignment requirement for width_pad */
	u8 flags;
#define IPU3_CSS_QUEUE_TO_FLAGS(q)	(1 << (q))
#define IPU3_CSS_FORMAT_FL_IN		\
			IPU3_CSS_QUEUE_TO_FLAGS(IPU3_CSS_QUEUE_IN)
#define IPU3_CSS_FORMAT_FL_PARAMS		\
			IPU3_CSS_QUEUE_TO_FLAGS(IPU3_CSS_QUEUE_PARAMS)
#define IPU3_CSS_FORMAT_FL_OUT		\
			IPU3_CSS_QUEUE_TO_FLAGS(IPU3_CSS_QUEUE_OUT)
#define IPU3_CSS_FORMAT_FL_VF		\
			IPU3_CSS_QUEUE_TO_FLAGS(IPU3_CSS_QUEUE_VF)
#define IPU3_CSS_FORMAT_FL_STAT_3A	\
			IPU3_CSS_QUEUE_TO_FLAGS(IPU3_CSS_QUEUE_STAT_3A)
#define IPU3_CSS_FORMAT_FL_STAT_DVS	\
			IPU3_CSS_QUEUE_TO_FLAGS(IPU3_CSS_QUEUE_STAT_DVS)
#define IPU3_CSS_FORMAT_FL_STAT_LACE	\
			IPU3_CSS_QUEUE_TO_FLAGS(IPU3_CSS_QUEUE_STAT_LACE)
#define IPU3_CSS_FORMAT_FL_PSEUDO	(IPU3_CSS_FORMAT_FL_PARAMS | \
					 IPU3_CSS_FORMAT_FL_STAT_3A | \
					 IPU3_CSS_FORMAT_FL_STAT_DVS | \
					 IPU3_CSS_FORMAT_FL_STAT_LACE)
};

struct ipu3_css_queue {
	struct v4l2_pix_format pix_fmt;
	const struct ipu3_css_format *css_fmt;
	unsigned int width_pad;	/* bytesperline / byp */
	struct list_head bufs;
};

struct ipu3_css_pool {
	struct {
		struct ipu3_css_map param;
		long framenum;
	} entry[IPU3_CSS_POOL_SIZE];
	unsigned int last;	/* Latest entry */
};

/* IPU3 Camera Sub System structure */
struct ipu3_css {
	struct device *dev;
	void __iomem *base;
	dma_addr_t mmu_l1_addr;
	const struct firmware *fw;
	struct imgu_fw_header *fwp;
	int igmu_iomem_length;
	int fw_bl, fw_sp[IMGU_NUM_SP];	/* Indices of bl and SP binaries */
	struct ipu3_css_map *binary;	/* fw binaries mapped to device */
	int current_binary;	/* Currently selected binary or -1 */
	bool streaming;		/* true when streaming is enabled */
	unsigned long frame;	/* Latest frame not yet processed */
	enum ipu3_css_pipe_id pipe_id;  /* CSS pipe ID. */

	/* Data structures shared with IMGU and driver, always allocated */
	struct ipu3_css_map xmem_sp_stage_ptrs[IPU3_CSS_PIPE_ID_NUM]
					    [IMGU_ABI_MAX_STAGES];
	struct ipu3_css_map xmem_isp_stage_ptrs[IPU3_CSS_PIPE_ID_NUM]
					    [IMGU_ABI_MAX_STAGES];
	struct ipu3_css_map sp_ddr_ptrs;
	struct ipu3_css_map xmem_sp_group_ptrs;
	struct ipu3_css_map dvs_meta_data[IMGU_MAX_PIPELINE_NUM]
					[IPU3_UAPI_MAX_STRIPES];

	/* Data structures shared with IMGU and driver, binary specific */
	/* PARAM_CLASS_CONFIG and PARAM_CLASS_STATE parameters */
	struct ipu3_css_map binary_params_cs[IMGU_ABI_PARAM_CLASS_NUM - 1]
					    [IMGU_ABI_NUM_MEMORIES];

	struct {
		struct ipu3_css_map mem[IPU3_CSS_AUX_FRAMES];
		unsigned int width;
		unsigned int height;
		unsigned int bytesperline;
		unsigned int bytesperpixel;
	} aux_frames[IPU3_CSS_AUX_FRAME_TYPES];

	struct ipu3_css_queue queue[IPU3_CSS_QUEUES];
	struct v4l2_rect rect[IPU3_CSS_RECTS];
	struct ipu3_css_map abi_buffers[IPU3_CSS_QUEUES]
				    [IMGU_ABI_HOST2SP_BUFQ_SIZE];

	struct ipu3_css_ctrls {
		struct v4l2_ctrl_handler handler;
		struct v4l2_ctrl *ctrl[IPU3_CSS_CTRLS];
	} ctrls;

	struct {
		struct ipu3_css_pool parameter_set_info;
		struct ipu3_css_pool acc;
		struct ipu3_css_pool gdc;
		struct ipu3_css_pool obgrid;
		/* PARAM_CLASS_PARAM parameters for binding while streaming */
		struct ipu3_css_pool binary_params_p[IMGU_ABI_NUM_MEMORIES];
	} pool;
	bool vf_output_en;
};

/******************* Firmware file definitions *******************/

typedef u32 imgu_fw_ptr;

enum imgu_fw_type {
	IMGU_FW_SP_FIRMWARE,	/* Firmware for the SP */
	IMGU_FW_SP1_FIRMWARE,	/* Firmware for the SP1 */
	IMGU_FW_ISP_FIRMWARE,	/* Firmware for the ISP */
	IMGU_FW_BOOTLOADER_FIRMWARE,	/* Firmware for the BootLoader */
	IMGU_FW_ACC_FIRMWARE	/* Firmware for accelerations */
};

enum imgu_fw_acc_type {
	IMGU_FW_ACC_NONE,	/* Normal binary */
	IMGU_FW_ACC_OUTPUT,	/* Accelerator stage on output frame */
	IMGU_FW_ACC_VIEWFINDER,	/* Accelerator stage on viewfinder frame */
	IMGU_FW_ACC_STANDALONE,	/* Stand-alone acceleration */
};

struct imgu_fw_isp_parameter {
	u32 offset;		/* Offset in isp_<mem>)parameters, etc. */
	u32 size;		/* Disabled if 0 */
};

struct imgu_fw_param_memory_offsets {
	struct {
		struct imgu_fw_isp_parameter lin;	/* lin_vmem_params */
		struct imgu_fw_isp_parameter tnr3;	/* tnr3_vmem_params */
		struct imgu_fw_isp_parameter tnr3_1;	/* tnr3_1_vmem_params */
		struct imgu_fw_isp_parameter xnr3;	/* xnr3_vmem_params */
	} vmem;
	struct {
		struct imgu_fw_isp_parameter tnr;
		struct imgu_fw_isp_parameter tnr3;	/* tnr3_params */
		struct imgu_fw_isp_parameter tnr3_1;	/* tnr3_1_params */
		struct imgu_fw_isp_parameter xnr3;	/* xnr3_params */
		struct imgu_fw_isp_parameter plane_io_config;	/* 192 bytes */
		struct imgu_fw_isp_parameter rgbir;	/* rgbir_params */
	} dmem;
};

struct imgu_fw_config_memory_offsets {
	struct {
		struct imgu_fw_isp_parameter iterator;
		struct imgu_fw_isp_parameter dvs;
		struct imgu_fw_isp_parameter output;
		struct imgu_fw_isp_parameter raw;
		struct imgu_fw_isp_parameter input_yuv;
		struct imgu_fw_isp_parameter tnr;
		struct imgu_fw_isp_parameter tnr3;
		struct imgu_fw_isp_parameter tnr3_1;
		struct imgu_fw_isp_parameter ref;
	} dmem;
};

struct imgu_fw_state_memory_offsets {
	struct {
		struct imgu_fw_isp_parameter tnr;
		struct imgu_fw_isp_parameter tnr3;
		struct imgu_fw_isp_parameter tnr3_1;
		struct imgu_fw_isp_parameter ref;
	} dmem;
};

union imgu_fw_all_memory_offsets {
	struct {
		struct imgu_fw_param_memory_offsets *param __aligned(8);
		struct imgu_fw_config_memory_offsets *config __aligned(8);
		struct imgu_fw_state_memory_offsets *state __aligned(8);
	} offsets;
	struct {
		void *ptr __aligned(8);
	} array[IMGU_ABI_PARAM_CLASS_NUM];
};

struct imgu_fw_binary_xinfo {
	/* Part that is of interest to the SP. */
	struct imgu_abi_binary_info sp;

	/* Rest of the binary info, only interesting to the host. */
	enum imgu_fw_acc_type type;

	u32 num_output_formats __aligned(8);
	enum ipu3_uapi_frame_format output_formats[IPU3_UAPI_FRAME_FORMAT_NUM];

	/* number of supported vf formats */
	u32 num_vf_formats __aligned(8);
	/* types of supported vf formats */
	enum ipu3_uapi_frame_format vf_formats[IPU3_UAPI_FRAME_FORMAT_NUM];
	u8 num_output_pins;
	imgu_fw_ptr xmem_addr;

	const struct imgu_fw_blob_descr *blob __aligned(8);
	u32 blob_index __aligned(8);
	union imgu_fw_all_memory_offsets mem_offsets __aligned(8);
	struct imgu_fw_binary_xinfo *next __aligned(8);
};

struct imgu_fw_sp_info {
	u32 init_dmem_data;	/* data sect config, stored to dmem */
	u32 per_frame_data;	/* Per frame data, stored to dmem */
	u32 group;		/* Per pipeline data, loaded by dma */
	u32 output;		/* SP output data, loaded by dmem */
	u32 host_sp_queue;	/* Host <-> SP queues */
	u32 host_sp_com;	/* Host <-> SP commands */
	u32 isp_started;	/* P'ed from sensor thread, csim only */
	u32 sw_state;		/* Polled from css */
#define IMGU_ABI_SP_SWSTATE_TERMINATED	0
#define IMGU_ABI_SP_SWSTATE_INITIALIZED	1
#define IMGU_ABI_SP_SWSTATE_CONNECTED	2
#define IMGU_ABI_SP_SWSTATE_RUNNING	3
	u32 host_sp_queues_initialized;	/* Polled from the SP */
	u32 sleep_mode;		/* different mode to halt SP */
	u32 invalidate_tlb;	/* inform SP to invalidate mmu TLB */
	u32 debug_buffer_ddr_address;	/* inform SP the addr of DDR debug
					 * queue
					 */
	/* input system perf count array */
	u32 perf_counter_input_system_error;
	u32 threads_stack;	/* sp thread's stack pointers */
	u32 threads_stack_size;	/* sp thread's stack sizes */
	u32 curr_binary_id;	/* current binary id */
	u32 raw_copy_line_count;	/* raw copy line counter */
	u32 ddr_parameter_address;	/* acc param ddrptr, sp dmem */
	u32 ddr_parameter_size;	/* acc param size, sp dmem */
	/* Entry functions */
	u32 sp_entry;		/* The SP entry function */
	u32 tagger_frames_addr;	/* Base address of tagger state */
};

struct imgu_fw_bl_info {
	u32 num_dma_cmds;	/* Number of cmds sent by CSS */
	u32 dma_cmd_list;	/* Dma command list sent by CSS */
	u32 sw_state;		/* Polled from css */
#define IMGU_ABI_BL_SWSTATE_OK		0x100
#define IMGU_ABI_BL_SWSTATE_BUSY	(IMGU_ABI_BL_SWSTATE_OK + 1)
#define IMGU_ABI_BL_SWSTATE_ERR		(IMGU_ABI_BL_SWSTATE_OK + 2)
	/* Entry functions */
	u32 bl_entry;		/* The SP entry function */
};

struct imgu_fw_acc_info {
	u32 per_frame_data;	/* Dummy for now */
};

union imgu_fw_union {
	struct imgu_fw_binary_xinfo isp;	/* ISP info */
	struct imgu_fw_sp_info sp;	/* SP info */
	struct imgu_fw_sp_info sp1;	/* SP1 info */
	struct imgu_fw_bl_info bl;	/* Bootloader info */
	struct imgu_fw_acc_info acc;	/* Accelerator info */
};

struct imgu_fw_info {
	size_t header_size;	/* size of fw header */
	enum imgu_fw_type type __aligned(8);
	union imgu_fw_union info;	/* Binary info */
	struct imgu_abi_blob_info blob;	/* Blob info */
	/* Dynamic part */
	struct imgu_fw_info *next;

	u32 loaded __aligned(8);	/* Firmware has been loaded */
	const u8 *isp_code __aligned(8);	/* ISP pointer to code */
	/* Firmware handle between user space and kernel */
	u32 handle __aligned(8);
	/* Sections to copy from/to ISP */
	struct imgu_abi_isp_param_segments mem_initializers;
	/* Initializer for local ISP memories */
};

struct imgu_fw_blob_descr {
	const unsigned char *blob;
	struct imgu_fw_info header;
	const char *name;
	union imgu_fw_all_memory_offsets mem_offsets;
};

struct imgu_fw_bi_file_h {
	char version[64];	/* branch tag + week day + time */
	int binary_nr;		/* Number of binaries */
	unsigned int h_size;	/* sizeof(struct imgu_fw_bi_file_h) */
};

struct imgu_fw_header {
	struct imgu_fw_bi_file_h file_header;
	struct imgu_fw_info binary_header[1];	/* binary_nr items */
};

struct ipu3_css_scaler_info {
	unsigned int phase_step;	/* Same for luma/chroma */
	int exp_shift;

	unsigned int phase_init;	/* luma/chroma dependent */
	int pad_left;
	int pad_right;
	int crop_left;
	int crop_top;
};

int ipu3_css_init(struct device *dev, struct ipu3_css *css,
		  void __iomem *base, dma_addr_t mmu_l1_addr);
void ipu3_css_cleanup(struct ipu3_css *css);
int ipu3_css_fmt_try(struct ipu3_css *css,
		     struct v4l2_pix_format *fmts[IPU3_CSS_QUEUES],
		     struct v4l2_rect *rects[IPU3_CSS_RECTS]);
int ipu3_css_fmt_set(struct ipu3_css *css,
		     struct v4l2_pix_format *fmts[IPU3_CSS_QUEUES],
		     struct v4l2_rect *rects[IPU3_CSS_RECTS]);
int ipu3_css_buf_queue(struct ipu3_css *css, struct ipu3_css_buffer *b);
struct ipu3_css_buffer *ipu3_css_buf_dequeue(struct ipu3_css *css);
int ipu3_css_set_parameters(struct ipu3_css *css,
			    struct ipu3_uapi_params *set_params,
			    struct ipu3_uapi_gdc_warp_param *set_gdc,
			    unsigned int gdc_bytes,
			    struct ipu3_uapi_obgrid_param *set_obgrid,
			    unsigned int obgrid_bytes);
int ipu3_css_start_streaming(struct ipu3_css *css);
void ipu3_css_stop_streaming(struct ipu3_css *css);
int ipu3_css_set_powerup(struct ipu3_css *css);
int ipu3_css_set_powerdown(struct ipu3_css *css);
int ipu3_css_irq_ack(struct ipu3_css *css);

static inline enum ipu3_css_buffer_state
ipu3_css_buf_state(struct ipu3_css_buffer *b)
{
	return b->state;
}

/* Initialize given buffer. May be called several times. */
static inline void ipu3_css_buf_init(struct ipu3_css_buffer *b,
				     unsigned int queue, dma_addr_t daddr)
{
	b->state = IPU3_CSS_BUFFER_NEW;
	b->queue = queue;
	b->daddr = daddr;
}

/* Initialize given buffer. May be called several times. */
static inline
struct v4l2_ctrl_handler *ipu3_css_ctrl_handler(struct ipu3_css *css)
{
	return &css->ctrls.handler;
}

#endif
