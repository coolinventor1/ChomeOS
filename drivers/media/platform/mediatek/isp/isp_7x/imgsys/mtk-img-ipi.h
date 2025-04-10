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

struct module_init_info {
	u64	c_wbuf;
	u64	c_wbuf_dma;
	u32	c_wbuf_sz;
	u64	t_wbuf;
	u64	t_wbuf_dma;
	u32	t_wbuf_sz;
} __packed;

struct img_init_info {
	u32	header_version;	// [OOO] set by kernel, use by scp, checking
	u32	isp_version; //[OOO] set by scp, no use, isp 7
	u32	frameparam_size; // [OOO] set by kernel, use by scp, checking
	struct module_init_info module_info[IMG_MODULE_MAX];
	u64	g_wbuf;	// [OOO] set by kernel, use by scp
	u32	g_wbuf_sz;	// [OOO] set by kernel, use by scp
} __packed;

struct img_swfrm_info {
	u32 hw_comb; // [OOO] set by scp, by ctrlmeta->common.dl_table , used by kernel
	int sw_ridx; // [OOO] set by scp, use by scp
	u8 is_time_shared; // [OOO] is vss , used by kernel
	u8 is_earlycb;	// [OOO] can it be removed? , used by kernel
	u64 sw_goft;	// [OOO] set by scp, gce cmd buffer offset
	void *g_swbuf;	// [OOO] no use by scp, used by kernel
	u64 ndd_cq_ofst[IMG_MAX_HW]; // [OOO] set by scp, used by kernel
	u64 ndd_wpe_psp_ofst[WPE_ENG_NUM]; // [OOO] set by scp, used by kernel
	char ndd_wpe_fp[64]; // [OOO] set by scp, used by kernel
	char ndd_fp[256];	// [OOO] set by scp, form ctrlmeta, ctrlmeta->common.needDump should be true, used by kernel
} __packed;

struct img_sw_addr {
	u64	va;	/* Used by APMCU access */
	u32	pa;	/* Used by CM4 access */
	u32	offset; /* Used by User Daemon access */
} __packed;

#define TMAX (16)
struct img_ipi_frameparam {
	u8		dmas_enable[IMG_MAX_HW_DMAS];
	struct header_desc_norm	dmas[IMG_MAX_HW_DMAS];
	struct header_desc_norm	tuning_meta;
	struct header_desc_norm	ctrl_meta;
};

struct img_sw_buffer {
	u64	handle;		/* Used by APMCU access */
	u32	scp_addr;	/* Used by CM4 access */
	u32	offset;		/* Used by User Daemon access */
} __packed;

struct img_ipi_param {
	struct img_sw_buffer frm_param;
	u64	req_addr_va;
} __packed;

#endif  /* __MTK_IMG_IPI_H__ */

