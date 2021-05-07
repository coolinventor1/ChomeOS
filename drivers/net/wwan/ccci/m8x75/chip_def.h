/* SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __CHIP_DEF__
#define __CHIP_DEF__

#define MTK_DEV_T7XX			0x4D75
#define DEV_CLASS_CELLULAR_MODEM	0x0D4000

/* Reg base */
#define INFRACFG_AO_DEV_CHIP		0x10001000

/* ATR setting */
#define PCIE_REG_TRSL_ADDR_CHIP		0x10000000
#define PCIE_REG_SIZE_CHIP		0x00400000 //4MB

/* RGU */
#define TOPRGU_CH_PCIE_IRQ_STA		0x1000790C

/* AT ATR setting */
#define AT_REG_TRSL_ADDR_CHIP		0x10020000 //only cover MHCCIF range

/* IP base */
#define MHCCIF_RC_DEV_BASE_CHIP		0x10024000
#define MHCCIF_EP_DEV_BASE_CHIP		0x10025000

#define EXP_PCIE_IF_CONF		0x11460181
#define EXP_PCIE_BASIC_CONF		0x03110703

#define EXP_BAR0			0xC
#define EXP_BAR2			0x4
#define EXP_BAR4			0xC
#define EXP_BAR0_SIZE			0x8000
#define EXP_BAR2_SIZE			0x800000
#define EXP_BAR4_SIZE			0x800000

#define ATR_PORT_OFFSET			0x100
#define ATR_TABLE_OFFSET		0x20
#define ATR_TABLE_NUM_PER_ATR		8

/* Interrupts */
#define A_ATR_INT_INI			16
#define P_ATR_INT_INI			20
#define EXT_INT_INI			24

#define	TOTAL_EXT_INT			8
#define	END_EXT_INT			7

enum pcie_int {
	DPMAIF_INT = 0,
	CLDMA0_INT,
	CLDMA1_INT,
	CLDMA2_INT,
	MHCCIF_INT,
	DPMAIF2_INT,
	SAP_RGU_INT,
	CLDMA3_INT,
	A_ATR_INT,
	P_ATR_INT,
};

#endif /*__CHIP_DEF__*/
