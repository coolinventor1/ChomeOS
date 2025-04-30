/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2021 MediaTek Inc.
 */

#ifndef __MTK_IMG_IPI_H__
#define __MTK_IMG_IPI_H__

#include <linux/types.h>
#include "mtk_header_desc.h"

#define HEADER_VER 19481
#define IMG_MAX_HW_DMAS		72
#define IMG_MAX_HW	12
#define WPE_ENG_NUM	3
#define TMAX 16

/**
 * enum img_module_id - Enumeration of image processing module IDs
 * @IMG_MODULE_WPE: ID for the WPE (Warp Engine) module
 * @IMG_MODULE_TRAW: ID for the TRAW (Tile Raw) module
 * @IMG_MODULE_DIP: ID for the DIP (Digital Image Processing) module
 * @IMG_MODULE_PQDIP: ID for the PQDIP (Picture Quality Digital Image Processing) module
 * @IMG_MODULE_MAX: Maximum ID value, used for boundary checking
 */
enum img_module_id {
  IMG_MODULE_WPE = 0,
  IMG_MODULE_TRAW = 1,
  IMG_MODULE_DIP = 2,
  IMG_MODULE_PQDIP = 3,
  IMG_MODULE_MAX = 4,
};

/**
 * struct module_init_info - Information about module initialization
 * @c_wbuf: Command queue (CQ) working buffer address
 * @c_wbuf_dma: DMA address of the CQ working buffer
 * @c_wbuf_sz: Size of the CQ working buffer
 * @t_wbuf: Tile dirvier (TDR) working buffer address
 * @t_wbuf_dma: DMA address of the TDR working buffer
 * @t_wbuf_sz: Size of the TDR working buffer
 */
struct module_init_info {
	u64 c_wbuf;         /* CQ working buffer address */
	u64 c_wbuf_dma;     /* DMA address of the CQ working buffer */
	u32 c_wbuf_sz;      /* Size of the CQ working buffer */
	u64 t_wbuf;         /* TDR working buffer address */
	u64 t_wbuf_dma;     /* DMA address of the TDR working buffer */
	u32 t_wbuf_sz;      /* Size of the TDR working buffer */
} __packed;

/**
 * struct img_init_info - Information about image initialization
 * @header_version: Version of the header
 * @isp_version: ISP version
 * @frameparam_size: Size of the frame parameters
 * @module_info: Array of module working buffer information
 * @g_wbuf: Global Command Engine (GCE) working buffer address
 * @g_wbuf_sz: Size of the GCE working buffer
 *
 * This structure is used as the parameter for IPI_IMGSYS_INIT_ID and
 * IPI_IMGSYS_DEINIT_ID. It contains information necessary for initializing and
 * deinitializing the image system.
 */
struct img_init_info {
	u32	header_version;
	u32	isp_version;
	u32	frameparam_size;
	struct module_init_info module_info[IMG_MODULE_MAX];
	u64	g_wbuf;
	u32	g_wbuf_sz;
} __packed;

/**
 * struct img_swfrm_info - Software frame information structure for image system
 * @hw_comb: Hardware combination, which used to store the combination of
 * enum mtk_imgsys_engine_bitmask
 * @sw_ridx: Software read index, provided to SCP upon notification to access
 * GCE buffer location
 * @is_time_shared: Indicates if the frame is time-shared
 * @is_earlycb: Indicates if early callback is enabled
 * @sw_goft: offset of GCE buffer
 * @g_swbuf: virtual address of GCE buffer
 * @ndd_cq_ofst: NDD CQ offset
 * @ndd_wpe_psp_ofst: NDD WPE PSP offset
 * @ndd_wpe_fp: NDD WPE file path
 * @ndd_fp: NDD file path
 *
 * These fields are primarily set by SCP (System Control Processor) and used by
 * the kernel for processing and verifing data.
 */
struct img_swfrm_info {
	u32 hw_comb;
	int sw_ridx;
	u8 is_time_shared;
	u8 is_earlycb;
	u64 sw_goft;
	void *g_swbuf;
	u64 ndd_cq_ofst[IMG_MAX_HW];
	u64 ndd_wpe_psp_ofst[WPE_ENG_NUM];
	char ndd_wpe_fp[64];
	char ndd_fp[256];
} __packed;

/**
 * struct img_ipi_frameparam - Frame parameters for IMGSYS IPI
 * @dmas_enable: Array indicating enabled DMAs for each hardware unit
 * @dmas: Array of DMA descriptors for each hardware unit
 * @tuning_meta: Descriptor for tuning metadata
 * @ctrl_meta: Descriptor for control metadata
 *
 * This structure defines the frame parameters used in the IMGSYS IPI
 * (Inter-Processor Interface). It includes arrays to indicate enabled DMAs and
 * their descriptors, as well as descriptors for tuning and control metadata.
 */
struct img_ipi_frameparam {
	u8		dmas_enable[IMG_MAX_HW_DMAS];
	struct header_desc_norm	dmas[IMG_MAX_HW_DMAS];
	struct header_desc_norm	tuning_meta;
	struct header_desc_norm	ctrl_meta;
};

/**
 * struct img_sw_buffer - Software buffer address information
 * @scp_addr: Physical address accessed by SCP
 * @offset: Address offset
 *
 * This structure defines the address information of a software buffer used in
 * the SCP.
 */
struct img_sw_buffer {
	u32	scp_addr;
	u32	offset;
} __packed;

/**
 * struct img_ipi_param - Parameters for IMGSYS IPI
 * @frm_param: Software buffer adreess for frame parameters
 * @req_addr_va: Virtual address for the request
 *
 * This structure defines the parameters used in the IMGSYS IPI, including a
 * software buffer physical address for frame parameters and a virtual address
 * for the request.
 */
struct img_ipi_param {
	struct img_sw_buffer frm_param;
	u64	req_addr_va;
} __packed;

#endif  /* __MTK_IMG_IPI_H__ */

