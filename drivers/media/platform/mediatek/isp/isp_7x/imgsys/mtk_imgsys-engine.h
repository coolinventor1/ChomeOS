/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2018 MediaTek Inc.
 *
 * Author: Christopher Chen <christopher.chen@mediatek.com>
 *
 */

#ifndef _MTK_IMGSYS_ENGINE_H_
#define _MTK_IMGSYS_ENGINE_H_

/**
 * enum mtk_imgsys_engine_id - Identifiers for supported hardware engines
 *
 * This enumeration defines the identifiers for the supported hardware engines
 * in the image system.
 */
enum mtk_imgsys_engine_id {
	IMGSYS_ENG_WPE_EIS_ID = 0, /* Identifier for WPE EIS engine */
	IMGSYS_ENG_WPE_TNR_ID,     /* Identifier for WPE TNR engine */
	IMGSYS_ENG_WPE_LITE_ID,    /* Identifier for WPE Lite engine */
	IMGSYS_ENG_TRAW_ID,        /* Identifier for TRAW engine */
	IMGSYS_ENG_LTR_ID,         /* Identifier for LTR engine */
	IMGSYS_ENG_XTR_ID,         /* Identifier for XTR engine */
	IMGSYS_ENG_DIP_ID,         /* Identifier for DIP engine */
	IMGSYS_ENG_PQDIP_A_ID,     /* Identifier for PQDIP A engine */
	IMGSYS_ENG_PQDIP_B_ID,     /* Identifier for PQDIP B engine */
	IMGSYS_ENG_ME_ID,          /* Identifier for ME engine */
	IMGSYS_ENG_MAX_ID          /* Maximum identifier value */
};

/**
 * enum mtk_imgsys_engine_bitmask - Bitmasks for supported hardware engines
 *
 * This enumeration defines the bitmasks for the supported hardware engines in
 * the image system.
 */
enum mtk_imgsys_engine_bitmask {
	IMGSYS_ENG_WPE_EIS	=	0x00000001, /* Bitmask for WPE EIS engine */
	IMGSYS_ENG_WPE_TNR	=	0x00000002, /* Bitmask for WPE TNR engine */
	IMGSYS_ENG_WPE_LITE	=	0x00000004, /* Bitmask for WPE Lite engine */
	IMGSYS_ENG_TRAW		=	0x00000020, /* Bitmask for TRAW engine */
	IMGSYS_ENG_LTR		=	0x00000040, /* Bitmask for LTR engine */
	IMGSYS_ENG_XTR		=	0x00000080, /* Bitmask for XTR engine */
	IMGSYS_ENG_DIP		=	0x00000100, /* Bitmask for DIP engine */
	IMGSYS_ENG_PQDIP_A	=	0x00000200, /* Bitmask for PQDIP A engine */
	IMGSYS_ENG_PQDIP_B	=	0x00000400, /* Bitmask for PQDIP B engine */
	IMGSYS_ENG_ME		=	0x00000800, /* Bitmask for ME engine */
	IMGSYS_ENG_MAX_NUM	=	0x00001000 /* Maximum bitmask value */
};

/**
 * enum IMGSYS_REG_MAP_E
 *
 * Definition about hw register map id
 * The engine order should be the same as register order in dts
 */
enum IMGSYS_REG_MAP_E {
	REG_MAP_E_TOP = 0,
	REG_MAP_E_TRAW,
	REG_MAP_E_LTRAW,
	REG_MAP_E_XTRAW,
	REG_MAP_E_DIP,
	REG_MAP_E_DIP_NR,
	REG_MAP_E_PQDIP_A,
	REG_MAP_E_PQDIP_B,
	REG_MAP_E_WPE_EIS,
	REG_MAP_E_WPE_TNR,
	REG_MAP_E_WPE_LITE,
	REG_MAP_E_WPE1_DIP1,
	REG_MAP_E_ME,
	REG_MAP_E_WPE2_DIP1,
	REG_MAP_E_WPE3_DIP1,
	REG_MAP_E_DIP_TOP,
	REG_MAP_E_DIP_TOP_NR
};

/**
 * struct mtk_imgsys_init_array - Array structure for initializing registers
 * @ofset: Offset of the register
 * @val: Value to be written to the register
 *
 * This structure represents an array element used for initializing registers
 * in the MediaTek Image System. Each element contains the offset of the register
 * and the value to be written to that register.
 */
struct mtk_imgsys_init_array {
	unsigned int    ofset;
	unsigned int    val;
};
#endif /* _MTK_IMGSYS_ENGINE_H_ */

