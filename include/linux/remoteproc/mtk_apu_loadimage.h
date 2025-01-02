/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2024 MediaTek Inc.
 */

#ifndef __MEDIATEK_APU_LOADIMAGE_H__
#define __MEDIATEK_APU_LOADIMAGE_H__

#define APUSYS_FW_ALIGN			(16)
#define MTK_APUSYS_SEC_MEM_ALIGN	(0x200000)
#define PT_MAGIC			(0x58901690)

struct ptimg_hdr_t {
	u32 magic;		/* magic number*/
	u32 hdr_size;	/* header size */
	u32 img_size;	/* img size */
	u32 align;		/* alignment */
	u32 id;			/* image id */
	u32 addr;		/* memory addr */
};

enum PT_ID_APUSYS {
	PT_ID_APUSYS_FW,
	PT_ID_APUSYS_XFILE,
	PT_ID_MDLA_FW_BOOT,
	PT_ID_MDLA_FW_MAIN,
	PT_ID_MDLA_XFILE,
	PT_ID_MVPU_FW,
	PT_ID_MVPU_XFILE,
	PT_ID_MVPU_SEC_FW,
	PT_ID_MVPU_SEC_XFILE,
	PT_ID_CE_BIN,
	PT_ID_CE_BIN_DUMMY
};

#endif /* __MEDIATEK_APU_LOADIMAGE_H__ */
