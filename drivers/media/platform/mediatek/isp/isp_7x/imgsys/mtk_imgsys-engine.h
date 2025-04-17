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
 * enum mtk_imgsys_engine
 *
 * Definition about supported hw engines
 */
enum mtk_imgsys_engine {
	IMGSYS_ENG_WPE_EIS	= 0x00000001,
	IMGSYS_ENG_WPE_TNR	= 0x00000002,
	IMGSYS_ENG_WPE_LITE	= 0x00000004,
	IMGSYS_ENG_TRAW		= 0x00000020,
	IMGSYS_ENG_LTR		= 0x00000040,
	IMGSYS_ENG_XTR		= 0x00000080,
	IMGSYS_ENG_DIP		= 0x00000100,
	IMGSYS_ENG_PQDIP_A	= 0x00000200,
	IMGSYS_ENG_PQDIP_B	= 0x00000400,
	IMGSYS_ENG_ME		= 0x00000800,
	IMGSYS_ENG_MAX_NUM	= 0x00001000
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

