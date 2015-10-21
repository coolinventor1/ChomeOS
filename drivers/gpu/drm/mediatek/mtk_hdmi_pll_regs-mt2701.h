/*
 * Copyright (c) 2014 MediaTek Inc.
 * Author: Jie Qiu <jie.qiu@mediatek.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */
#ifndef __MTK_HDMI_PLL_REGS_MT2701_H
#define __MTK_HDMI_PLL_REGS_MT2701_H

#define HDMI_CON0	0x00
	#define RG_HDMITX_DRV_IBIAS				(0)
	#define RG_HDMITX_DRV_IBIAS_MASK		(0x3F << 0)
	#define RG_HDMITX_SER_PASS_SEL			(6)
	#define RG_HDMITX_SER_PASS_SEL_MASK		(0x03 << 6)
	#define RG_HDMITX_EN_SER_ABEDG			(0x01 << 8)
	#define RG_HDMITX_EN_SER_ABIST			(0x01 << 9)
	#define RG_HDMITX_EN_SER_PEM			(0x01 << 10)
	#define RG_HDMITX_EN_DIN_BIST			(0x01 << 11)
	#define RG_HDMITX_EN_SER				(12)
	#define RG_HDMITX_EN_SER_MASK			(0x0F << 12)
	#define RG_HDMITX_EN_SLDO				(16)
	#define RG_HDMITX_EN_SLDO_MASK			(0x0F << 16)
	#define RG_HDMITX_EN_PRED				(20)
	#define RG_HDMITX_EN_PRED_MASK			(0x0F << 20)
	#define RG_HDMITX_EN_IMP				(24)
	#define RG_HDMITX_EN_IMP_MASK			(0x0F << 24)
	#define RG_HDMITX_EN_DRV				(28)
	#define RG_HDMITX_EN_DRV_MASK			(0x0F << 28)
  
#define HDMI_CON1	0x04
	#define RG_HDMITX_SER_DIN				(4)
	#define RG_HDMITX_SER_DIN_MASK			(0x3FF << 4)
	#define RG_HDMITX_SLDO_LVROD			(14)
	#define RG_HDMITX_SLDO_LVROD_MASK		(0x03 << 14)
	#define RG_HDMITX_CKLDO_LVROD			(16)
	#define RG_HDMITX_CKLDO_LVROD_MASK		(0x03 << 16)
	#define RG_HDMITX_PRED_IBIAS			(18)
	#define RG_HDMITX_PRED_IBIAS_MASK		(0x0F << 18)
	#define RG_HDMITX_PRED_IMP				(0x01 << 22)
	#define RG_HDMITX_SER_DIN_SEL			(0x01 << 23)
	#define RG_HDMITX_SER_CLKDIG_INV		(0x01 << 24)
	#define RG_HDMITX_SER_BIST_TOG			(0x01 << 25)
	#define RG_HDMITX_DRV_IMP				(26)
	#define RG_HDMITX_DRV_IMP_MASK			(0x3F << 26)
  
#define HDMI_CON2	0x08
	#define RG_HDMITX_EN_TX_CKLDO			(0x01 << 0)
	#define RG_HDMITX_EN_TX_POSDIV			(0x01 << 1)
	#define RG_HDMITX_REFEXT_SEL			(0x01 << 2)
	#define RG_HDMITX_TX_POSDIV				(3)
	#define RG_HDMITX_TX_POSDIV_MASK		(0x03 << 3)
	#define RG_HDMITX_TX_POSDIV_SEL			(0x01 << 5)
	#define RG_HDMITX_EN_MBIAS				(0x01 << 6)
	#define RG_HDMITX_MBIAS_LPF_EN			(0x01 << 7)
	#define RG_HDMITX_EN_MBIAS_LOX			(0x01 << 8)
	#define RG_HDMITX_EN_MBIAS_LOI			(0x01 << 9)
	#define RG_HDMITX_MBIAS_LOXBI			(10)
	#define RG_HDMITX_MBIAS_LOXBI_MASK		(0x03 << 10)
	#define RG_HDMITX_MBIAS_LOIBI			(12)
	#define RG_HDMITX_MBIAS_LOIBI_MASK		(0x03 << 12)
	#define RG_HDMITX_DATA_CLKCH			(14)
	#define RG_HDMITX_DATA_CLKCH_MASK		(0x3FF << 14)
	#define RG_HDMITX_SER_TEST_SEL			(24)
	#define RG_HDMITX_SER_TEST_SEL_MASK		(0xFF << 24)
  
#define HDMI_CON3	0x0c
	#define RG_HDMITX_TEST_SEL				(16)
	#define RG_HDMITX_TEST_SEL_MASK			(0x3F << 16)
	#define RG_HDMITX_SER_EIN_SEL_CKCH		(0x01 << 22)
	#define RG_HDMITX_SER_BIST_TOG_CKCH		(0x01 << 23)
	#define RG_HDMITX_TEST_EN				(24)
	#define RG_HDMITX_TEST_EN_MASK			(0x0F << 24)
	#define RG_HDMITX_TEST_SEL_TOP			(28)
	#define RG_HDMITX_TEST_SEL_TOP_MASK		(0x03 << 28)
	#define RG_HDMITX_TEST_DIV_SEL			(30)
	#define RG_HDMITX_TEST_DIV_SEL_MASK		(0x02 << 30)
  
#define HDMI_CON4	0x10
	#define RG_HDMITX_RESERVE				(0)
	#define RG_HDMITX_RESERVE_MASK			(0xFFFFFFFF << 0)
  
#define HDMI_CON5	0x14
	#define RGS_HDMITX_CAL_STATUS			(4)
	#define RGS_HDMITX_CAL_STATUS_MASK		(0xFF << 4)
	#define RGS_HDMITX_ABIST_21LEV			(12)
	#define RGS_HDMITX_ABIST_21LEV_MASK		(0x0F << 12)
	#define RGS_HDMITX_ABIST_21EDG			(16)
	#define RGS_HDMITX_ABIST_21EDG_MASK		(0x0F << 16)
	#define RGS_HDMITX_ABIST_51LEV			(20)
	#define RGS_HDMITX_ABIST_51LEV_MASK		(0x0F << 20)
	#define RGS_HDMITX_ABIST_51EDG			(24)
	#define RGS_HDMITX_ABIST_51EDG_MASK		(0x0F << 24)
	#define RGS_HDMITX_PLUG_TST				(0x01 << 31)
  
#define HDMI_CON6	0x18
	#define RG_HTPLL_BR						(0)
	#define RG_HTPLL_BR_MASK				(0x03 << 0)
	#define RG_HTPLL_BC						(2)
	#define RG_HTPLL_BC_MASK				(0x03 << 2)
	#define RG_HTPLL_BP						(4)
	#define RG_HTPLL_BP_MASK				(0x0F << 4)
	#define RG_HTPLL_IR						(8)
	#define RG_HTPLL_IR_MASK				(0x0F << 8)
	#define RG_HTPLL_IC						(12)
	#define RG_HTPLL_IC_MASK				(0x0F << 12)
	#define RG_HTPLL_POSDIV					(16)
	#define RG_HTPLL_POSDIV_MASK			(0x03 << 16)
	#define RG_HTPLL_PREDIV					(18)
	#define RG_HTPLL_PREDIV_MASK			(0x03 << 18)
	#define RG_HTPLL_FBKSEL					(20)
	#define RG_HTPLL_FBKSEL_MASK			(0x03 << 20)
	#define RG_HTPLL_RLH_EN					(0x01 << 22)
	#define RG_HTPLL_DDSFBK_EN				(0x01 << 23)
	#define RG_HTPLL_FBKDIV					(24)
	#define RG_HTPLL_FBKDIV_MASK			(0x7F << 24)
	#define RG_HTPLL_EN						(0x01 << 31)
  
#define HDMI_CON7	0x1c
	#define RG_HTPLL_RESERVE				(0)
	#define RG_HTPLL_RESERVE_MASK			(0xFF << 0)
	#define RG_HTPLL_BIAS_EN				(0x01 << 8)
	#define RG_HTPLL_BIAS_LPF_EN			(0x01 << 9)
	#define RG_HTPLL_OSC_RST				(0x01 << 10)
	#define RG_HTPLL_DET_EN					(0x01 << 11)
	#define RG_HTPLL_VOD_EN					(0x01 << 12)
	#define RG_HTPLL_MONREF_EN				(0x01 << 13)
	#define RG_HTPLL_MONVC_EN				(0x01 << 14)
	#define RG_HTPLL_MONCK_EN				(0x01 << 15)
	#define RG_HTPLL_BAND					(16)
	#define RG_HTPLL_BAND_MASK				(0x7F << 16)
	#define RG_HTPLL_AUTOK_EN				(0x01 << 23)
	#define RG_HTPLL_AUTOK_KF				(24)
	#define RG_HTPLL_AUTOK_KF_MASK			(0x03 << 24)
	#define RG_HTPLL_AUTOK_KS				(26)
	#define RG_HTPLL_AUTOK_KS_MASK			(0x03 << 26)
	#define RG_HTPLL_DIVEN					(28)
	#define RG_HTPLL_DIVEN_MASK				(0x07 << 28)
	#define RG_HTPLL_AUTOK_LOAD				(0x01 << 31)
  
#define HDMI_CON8	0x20
	#define RGS_HTPLL_AUTOK_PASS			(0x01 << 15)
	#define RGS_HTPLL_AUTOK_BAND			(0x01 << 23)
	#define RGS_HTPLL_AUTOK_FAIL			(25)
	#define RGS_HTPLL_AUTOK_FAIL_MASK		(0x7F << 25)
#endif