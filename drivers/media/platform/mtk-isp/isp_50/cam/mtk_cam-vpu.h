/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (C) 2015 MediaTek Inc.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */

#ifndef _MTK_ISP_VPU_H
#define _MTK_ISP_VPU_H

#include <linux/types.h>

#define MAX_IMG_DMA_PORT    2
#define MAX_META_DMA_PORT   8

/* describes the maximum size of a payload */
#define MTK_IPI_FRAMEPARAM_SIZE 272

struct img_size {		/* refer to IspSize */
	__u32 w;
	__u32 h;
	__u32 stride;
	__u32 xsize;		/* unit:byte */
} __packed;

struct img_buffer {		/* refer to IspMemBuffer */
	__u32 iova;		/* used by DMA access */
	__u32 pa;		/* map to base_pAddr */
} __packed;

struct p1_img_crop {		/* refer to IspRect */
	__u32 left;
	__u32 top;
	__u32 width;
	__u32 height;
} __packed;

struct p1_img_output {
	struct img_buffer buffer;

	/* size of IspDMACfg */
	struct img_size size;

	/* crop of IspDMACfg */
	struct p1_img_crop crop;

	/* Refer to enum NSImageio.NSIspio.EPortIndex */
	__u8 dma_port;

	/* pixel_byte of IspDMACfg */
	__u8 pixel_byte;

	/* img_fmt of IspDMACfg => EImageFormat or img_fmt of BufInfo */
	__u32 img_fmt;
} __packed;

struct cfg_in_param {
	__u8 continuous;	/* m_TgCtrl.m_continuous */

	/* m_TgCtrl.m_SubSample or m_subSample in CamPathPass1Parameter */
	__u8 subsample;

	/* m_TgCtrl.m_PixMode or m_PixMode in CamPathPass1Parameter */
	__u8 pixel_mode;

	/* m_TgCtrl.m_Datapat or m_data_pat in CamPathPass1Parameter */
	__u8 data_pattern;

	/* vInPorts[TG_A]->eRawPxlID & ERawPxlID_t */
	__u8 raw_pixel_id;

	/* fps x 10 vInPorts[idx_in_src]->tgFps */
	__u16 tgFps;

	/* vInPorts[i]->eImgFmt & EImgFmt_t */
	__u32 img_fmt;

	/* m_src_size in CamPathPass1Parameter */
	struct p1_img_crop crop;
} __packed;

struct cfg_main_out_param {
	__u8 bypass;		/* Mapped to bypass_imgo of CamPathPass1Parameter */
	__u8 pure_raw;		/* u4PureRaw of PortInfo */
	__u8 pure_raw_pack;	/* u4PureRawPak of PortInfo */
	struct p1_img_output output;
} __packed;

struct cfg_resize_out_param {
	__u8 bypass;		/* Mapped to bypass_rrzo of CamPathPass1Parameter */
	struct p1_img_output output;
} __packed;

struct cfg_meta_out_param {
	/* Support LMVO + RSSO + LCSO + AAO + AFO + PDO + FLKO + PSO */
	/* Refer to enum NSImageio.NSIspio.EPortIndex */
	/* e.g EPortIndex_AAO for AAO */
	/* Default value is EPortIndex_UNKNOWN */
	__u8 meta_dmas[MAX_META_DMA_PORT];

	/* refer to struct CAMIO_Func @config cam's extra function */
	__u32 meta_func;
} __packed;

struct p1_config_param {
	struct cfg_in_param cfg_in_param;	/* TG info */
	struct cfg_main_out_param cfg_main_param;	/* IMGO DMA */
	struct cfg_resize_out_param cfg_resize_param;	/* RRZO DMA */
	struct cfg_meta_out_param cfg_meta_param;	/* 3A DMAs */
} __packed;

struct p1_frame_param {
	/* Magic number of frame */
	__u32 magic_num;

	/* SOF index */
	__u32 sof_idx;

	/* The memory address of tuning buffer from user space */
	struct img_buffer tuning_addr;
	struct p1_img_output img_dma_buffers[MAX_IMG_DMA_PORT];
	struct img_buffer meta1_addr;
	struct img_buffer meta2_addr;
} __packed;

// isp_ipi_frameparam
struct isp_init_info {
	__u8 hwModule;
	struct img_buffer cq_addr;
} __packed;

// isp ipi ack
struct isp_ack_info {
	__u8 cmd_id;
	__u32 magic_num;
} __packed;

enum mtk_isp_scp_CMD {
	ISP_CMD_INIT,
	ISP_CMD_CONFIG,
	ISP_CMD_STREAM,
	ISP_CMD_DEINIT,
	ISP_CMD_ACK,
	ISP_CMD_VPU_STATE,
	ISP_CMD_FRAME_ACK,
	ISP_CMD_RESERVED,
};

struct mtk_isp_vpu_cmd {
	__u8 cmd_id;
	__u64 drv_data;
	union {
		struct isp_init_info frameparam;	/* isp_ipi_frameparam */
		struct p1_config_param config_param;
		__u8 cmd_data[MTK_IPI_FRAMEPARAM_SIZE - sizeof(__u8) - sizeof(__u64)];
		__u8 isStreamOn;
		struct isp_ack_info ack_info;
	};
} __packed;

enum mtk_isp_vpu_state {
	VPU_ISP_STATE_INVALID = 0,
	VPU_ISP_STATE_BOOTING,
	VPU_ISP_STATE_RBREADY,
};

struct isp_vpu_param {
	struct list_head list_entry;
	struct mtk_isp_vpu_cmd cmd;
};

#endif /* _MTK_ISP_VPU_H */
