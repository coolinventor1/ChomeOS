/*
 * Copyright (C) 2016 MediaTek Inc.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See http://www.gnu.org/licenses/gpl-2.0.html for more details.
 */

#ifndef _SENINF_REG_H_
#define _SENINF_REG_H_

#ifndef MFALSE
#define MFALSE 0
#endif
#ifndef MTRUE
#define MTRUE 1
#endif

#define SENINF_READ_REG(RegBase, RegName) (unsigned int)ioread32(&(RegBase->RegName.Raw))
#define SENINF_BITS(RegBase, RegName, FieldName, value)			\
	do {														\
		/*mb();*/	\
		(RegBase->RegName.Bits.FieldName) = (value);			\
		/*__raw_writel((value), (void __force __iomem *)(&(RegBase->RegName.Bits.FieldName)));*/	\
		/*printk("SENINF_BITS(0x%x)=(0x%x)\n", RegBase->RegName.Bits.FieldName, value);*/ \
	} while (0)

#define SENINF_WRITE_REG(RegBase, RegName, Value)				\
	do {													\
		__raw_writel((Value), (void __force __iomem *)(&(RegBase->RegName.Raw)));	\
		/*printk("SENINF_WRITE_REG(0x%lx)=(0x%x)\n",(unsigned long)&(RegBase->RegName.Raw), Value);*/ \
		/*mb();*/	\
	} while (0)

/* auto insert ralf auto gen below */
union MIPI_REG_RX_ANA00_CSI0A {
	struct {	/* 0x11E40000 */
		unsigned int  RG_CSI0A_CPHY_EN                      :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0A_EQ_PROTECT_EN                :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0A_BG_LPF_EN                    :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RG_CSI0A_BG_CORE_EN                   :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  rsv_4                                 :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  RG_CSI0A_DPHY_L0_CKMODE_EN            :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  RG_CSI0A_DPHY_L0_CKSEL                :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  rsv_7                                 :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  RG_CSI0A_DPHY_L1_CKMODE_EN            :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  RG_CSI0A_DPHY_L1_CKSEL                :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  rsv_10                                :  1;		/* 10..10, 0x00000400 */
		unsigned int  RG_CSI0A_DPHY_L2_CKMODE_EN            :  1;		/* 11..11, 0x00000800 */
		unsigned int  RG_CSI0A_DPHY_L2_CKSEL                :  1;		/* 12..12, 0x00001000 */
		unsigned int  rsv_13                                : 19;		/* 13..31, 0xFFFFE000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA00_CSI0A */

union MIPI_REG_RX_ANA04_CSI0A {
	struct {	/* 0x11E40004 */
		unsigned int  RG_CSI0A_BG_LPRX_VTH_SEL              :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  rsv_3                                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RG_CSI0A_BG_LPRX_VTL_SEL              :  3;		/*  4.. 6, 0x00000070 */
		unsigned int  rsv_7                                 :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  RG_CSI0A_BG_HSDET_VTH_SEL             :  3;		/*  8..10, 0x00000700 */
		unsigned int  rsv_11                                :  1;		/* 11..11, 0x00000800 */
		unsigned int  RG_CSI0A_BG_HSDET_VTL_SEL             :  3;		/* 12..14, 0x00007000 */
		unsigned int  rsv_15                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  RG_CSI0A_BG_VREF_SEL                  :  4;		/* 16..19, 0x000F0000 */
		unsigned int  rsv_20                                :  4;		/* 20..23, 0x00F00000 */
		unsigned int  RG_CSI0A_BG_MON_VREF_SEL              :  4;		/* 24..27, 0x0F000000 */
		unsigned int  RG_CSI0A_FORCE_HSRT_EN                :  1;		/* 28..28, 0x10000000 */
		unsigned int  rsv_29                                :  3;		/* 29..31, 0xE0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA04_CSI0A */

union MIPI_REG_RX_ANA08_CSI0A {
	struct {	/* 0x11E40008 */
		unsigned int  RG_CSI0A_L0P_T0A_HSRT_CODE            :  5;		/*  0.. 4, 0x0000001F */
		unsigned int  rsv_5                                 :  3;		/*  5.. 7, 0x000000E0 */
		unsigned int  RG_CSI0A_L0N_T0B_HSRT_CODE            :  5;		/*  8..12, 0x00001F00 */
		unsigned int  rsv_13                                :  3;		/* 13..15, 0x0000E000 */
		unsigned int  RG_CSI0A_L1P_T0C_HSRT_CODE            :  5;		/* 16..20, 0x001F0000 */
		unsigned int  rsv_21                                :  3;		/* 21..23, 0x00E00000 */
		unsigned int  RG_CSI0A_L1N_T1A_HSRT_CODE            :  5;		/* 24..28, 0x1F000000 */
		unsigned int  rsv_29                                :  3;		/* 29..31, 0xE0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA08_CSI0A */

union MIPI_REG_RX_ANA0C_CSI0A {
	struct {	/* 0x11E4000C */
		unsigned int  RG_CSI0A_L2P_T1B_HSRT_CODE            :  5;		/*  0.. 4, 0x0000001F */
		unsigned int  rsv_5                                 :  3;		/*  5.. 7, 0x000000E0 */
		unsigned int  RG_CSI0A_L2N_T1C_HSRT_CODE            :  5;		/*  8..12, 0x00001F00 */
		unsigned int  rsv_13                                : 19;		/* 13..31, 0xFFFFE000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA0C_CSI0A */

union MIPI_REG_RX_ANA10_CSI0A {
	struct {	/* 0x11E40010 */
		unsigned int  RG_CSI0A_DPHY_L0_DELAYCAL_EN          :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0A_DPHY_L0_DELAYCAL_RSTB        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0A_DPHY_L0_VREF_SEL             :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  RG_CSI0A_DPHY_L1_DELAYCAL_EN          :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  RG_CSI0A_DPHY_L1_DELAYCAL_RSTB        :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  RG_CSI0A_DPHY_L1_VREF_SEL             :  6;		/* 10..15, 0x0000FC00 */
		unsigned int  RG_CSI0A_DPHY_L2_DELAYCAL_EN          :  1;		/* 16..16, 0x00010000 */
		unsigned int  RG_CSI0A_DPHY_L2_DELAYCAL_RSTB        :  1;		/* 17..17, 0x00020000 */
		unsigned int  RG_CSI0A_DPHY_L2_VREF_SEL             :  6;		/* 18..23, 0x00FC0000 */
		unsigned int  RG_CSI0A_CPHY_T0_CDR_DELAYCAL_EN      :  1;		/* 24..24, 0x01000000 */
		unsigned int  RG_CSI0A_CPHY_T0_CDR_DELAYCAL_RSTB    :  1;		/* 25..25, 0x02000000 */
		unsigned int  RG_CSI0A_CPHY_T0_VREF_SEL             :  6;		/* 26..31, 0xFC000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA10_CSI0A */

union MIPI_REG_RX_ANA14_CSI0A {
	struct {	/* 0x11E40014 */
		unsigned int  RG_CSI0A_CPHY_T1_CDR_DELAYCAL_EN      :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0A_CPHY_T1_CDR_DELAYCAL_RSTB    :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0A_CPHY_T1_VREF_SEL             :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA14_CSI0A */

union MIPI_REG_RX_ANA18_CSI0A {
	struct {	/* 0x11E40018 */
		unsigned int  RG_CSI0A_L0_T0AB_EQ_OS_CAL_EN         :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0A_L0_T0AB_EQ_MON_EN            :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0A_L0_T0AB_EQ_SCA               :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RG_CSI0A_L0_T0AB_EQ_SCB               :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RG_CSI0A_L0_T0AB_EQ_IS                :  2;		/*  4.. 5, 0x00000030 */
		unsigned int  RG_CSI0A_L0_T0AB_EQ_BW                :  2;		/*  6.. 7, 0x000000C0 */
		unsigned int  RG_CSI0A_L0_T0AB_EQ_SRA               :  4;		/*  8..11, 0x00000F00 */
		unsigned int  RG_CSI0A_L0_T0AB_EQ_SRB               :  4;		/* 12..15, 0x0000F000 */
		unsigned int  RG_CSI0A_XX_T0CA_EQ_OS_CAL_EN         :  1;		/* 16..16, 0x00010000 */
		unsigned int  RG_CSI0A_XX_T0CA_EQ_MON_EN            :  1;		/* 17..17, 0x00020000 */
		unsigned int  RG_CSI0A_XX_T0CA_EQ_SCA               :  1;		/* 18..18, 0x00040000 */
		unsigned int  RG_CSI0A_XX_T0CA_EQ_SCB               :  1;		/* 19..19, 0x00080000 */
		unsigned int  RG_CSI0A_XX_T0CA_EQ_IS                :  2;		/* 20..21, 0x00300000 */
		unsigned int  RG_CSI0A_XX_T0CA_EQ_BW                :  2;		/* 22..23, 0x00C00000 */
		unsigned int  RG_CSI0A_XX_T0CA_EQ_SRA               :  4;		/* 24..27, 0x0F000000 */
		unsigned int  RG_CSI0A_XX_T0CA_EQ_SRB               :  4;		/* 28..31, 0xF0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA18_CSI0A */

union MIPI_REG_RX_ANA1C_CSI0A {
	struct {	/* 0x11E4001C */
		unsigned int  RG_CSI0A_XX_T0BC_EQ_OS_CAL_EN         :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0A_XX_T0BC_EQ_MON_EN            :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0A_XX_T0BC_EQ_SCA               :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RG_CSI0A_XX_T0BC_EQ_SCB               :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RG_CSI0A_XX_T0BC_EQ_IS                :  2;		/*  4.. 5, 0x00000030 */
		unsigned int  RG_CSI0A_XX_T0BC_EQ_BW                :  2;		/*  6.. 7, 0x000000C0 */
		unsigned int  RG_CSI0A_XX_T0BC_EQ_SRA               :  4;		/*  8..11, 0x00000F00 */
		unsigned int  RG_CSI0A_XX_T0BC_EQ_SRB               :  4;		/* 12..15, 0x0000F000 */
		unsigned int  RG_CSI0A_L1_T1AB_EQ_OS_CAL_EN         :  1;		/* 16..16, 0x00010000 */
		unsigned int  RG_CSI0A_L1_T1AB_EQ_MON_EN            :  1;		/* 17..17, 0x00020000 */
		unsigned int  RG_CSI0A_L1_T1AB_EQ_SCA               :  1;		/* 18..18, 0x00040000 */
		unsigned int  RG_CSI0A_L1_T1AB_EQ_SCB               :  1;		/* 19..19, 0x00080000 */
		unsigned int  RG_CSI0A_L1_T1AB_EQ_IS                :  2;		/* 20..21, 0x00300000 */
		unsigned int  RG_CSI0A_L1_T1AB_EQ_BW                :  2;		/* 22..23, 0x00C00000 */
		unsigned int  RG_CSI0A_L1_T1AB_EQ_SRA               :  4;		/* 24..27, 0x0F000000 */
		unsigned int  RG_CSI0A_L1_T1AB_EQ_SRB               :  4;		/* 28..31, 0xF0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA1C_CSI0A */

union MIPI_REG_RX_ANA20_CSI0A {
	struct {	/* 0x11E40020 */
		unsigned int  RG_CSI0A_XX_T1CA_EQ_OS_CAL_EN         :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0A_XX_T1CA_EQ_MON_EN            :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0A_XX_T1CA_EQ_SCA               :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RG_CSI0A_XX_T1CA_EQ_SCB               :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RG_CSI0A_XX_T1CA_EQ_IS                :  2;		/*  4.. 5, 0x00000030 */
		unsigned int  RG_CSI0A_XX_T1CA_EQ_BW                :  2;		/*  6.. 7, 0x000000C0 */
		unsigned int  RG_CSI0A_XX_T1CA_EQ_SRA               :  4;		/*  8..11, 0x00000F00 */
		unsigned int  RG_CSI0A_XX_T1CA_EQ_SRB               :  4;		/* 12..15, 0x0000F000 */
		unsigned int  RG_CSI0A_L2_T1BC_EQ_OS_CAL_EN         :  1;		/* 16..16, 0x00010000 */
		unsigned int  RG_CSI0A_L2_T1BC_EQ_MON_EN            :  1;		/* 17..17, 0x00020000 */
		unsigned int  RG_CSI0A_L2_T1BC_EQ_SCA               :  1;		/* 18..18, 0x00040000 */
		unsigned int  RG_CSI0A_L2_T1BC_EQ_SCB               :  1;		/* 19..19, 0x00080000 */
		unsigned int  RG_CSI0A_L2_T1BC_EQ_IS                :  2;		/* 20..21, 0x00300000 */
		unsigned int  RG_CSI0A_L2_T1BC_EQ_BW                :  2;		/* 22..23, 0x00C00000 */
		unsigned int  RG_CSI0A_L2_T1BC_EQ_SRA               :  4;		/* 24..27, 0x0F000000 */
		unsigned int  RG_CSI0A_L2_T1BC_EQ_SRB               :  4;		/* 28..31, 0xF0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA20_CSI0A */

union MIPI_REG_RX_ANA24_CSI0A {
	struct {	/* 0x11E40024 */
		unsigned int  rsv_0                                 : 24;		/*  0..23, 0x00FFFFFF */
		unsigned int  RG_CSI0A_RESERVE                      :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA24_CSI0A */

union MIPI_REG_RX_ANA28_CSI0A {
	struct {	/* 0x11E40028 */
		unsigned int  RG_CSI0A_CPHY_T0_CDR_DIRECT_EN        :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0A_CPHY_T0_CDR_AUTOLOAD_EN      :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0A_CPHY_T0_CDR_LPF_CTRL         :  2;		/*  2.. 3, 0x0000000C */
		unsigned int  RG_CSI0A_CPHY_T0_CDR_AB_WIDTH         :  4;		/*  4.. 7, 0x000000F0 */
		unsigned int  RG_CSI0A_CPHY_T0_CDR_BC_WIDTH         :  4;		/*  8..11, 0x00000F00 */
		unsigned int  RG_CSI0A_CPHY_T0_CDR_CA_WIDTH         :  4;		/* 12..15, 0x0000F000 */
		unsigned int  RG_CSI0A_CPHY_T0_CDR_CK_DELAY         :  4;		/* 16..19, 0x000F0000 */
		unsigned int  RG_CSI0A_CPHY_T0_HSDET_SEL            :  2;		/* 20..21, 0x00300000 */
		unsigned int  rsv_22                                :  2;		/* 22..23, 0x00C00000 */
		unsigned int  RG_CSI0A_CPHY_T0_CDR_MANUAL_EN        :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  7;		/* 25..31, 0xFE000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA28_CSI0A */

union MIPI_REG_RX_ANA2C_CSI0A {
	struct {	/* 0x11E4002C */
		unsigned int  RG_CSI0A_CPHY_T0_CDR_INIT_CODE        :  5;		/*  0.. 4, 0x0000001F */
		unsigned int  rsv_5                                 :  3;		/*  5.. 7, 0x000000E0 */
		unsigned int  RG_CSI0A_CPHY_T0_CDR_EARLY_CODE       :  5;		/*  8..12, 0x00001F00 */
		unsigned int  rsv_13                                :  3;		/* 13..15, 0x0000E000 */
		unsigned int  RG_CSI0A_CPHY_T0_CDR_LATE_CODE        :  5;		/* 16..20, 0x001F0000 */
		unsigned int  rsv_21                                : 11;		/* 21..31, 0xFFE00000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA2C_CSI0A */

union MIPI_REG_RX_ANA34_CSI0A {
	struct {	/* 0x11E40034 */
		unsigned int  RG_CSI0A_CPHY_T1_CDR_DIRECT_EN        :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0A_CPHY_T1_CDR_AUTOLOAD_EN      :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0A_CPHY_T1_CDR_LPF_CTRL         :  2;		/*  2.. 3, 0x0000000C */
		unsigned int  RG_CSI0A_CPHY_T1_CDR_AB_WIDTH         :  4;		/*  4.. 7, 0x000000F0 */
		unsigned int  RG_CSI0A_CPHY_T1_CDR_BC_WIDTH         :  4;		/*  8..11, 0x00000F00 */
		unsigned int  RG_CSI0A_CPHY_T1_CDR_CA_WIDTH         :  4;		/* 12..15, 0x0000F000 */
		unsigned int  RG_CSI0A_CPHY_T1_CDR_CK_DELAY         :  4;		/* 16..19, 0x000F0000 */
		unsigned int  RG_CSI0A_CPHY_T1_HSDET_SEL            :  2;		/* 20..21, 0x00300000 */
		unsigned int  rsv_22                                :  2;		/* 22..23, 0x00C00000 */
		unsigned int  RG_CSI0A_CPHY_T1_CDR_MANUAL_EN        :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  7;		/* 25..31, 0xFE000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA34_CSI0A */

union MIPI_REG_RX_ANA38_CSI0A {
	struct {	/* 0x11E40038 */
		unsigned int  RG_CSI0A_CPHY_T1_CDR_INIT_CODE        :  5;		/*  0.. 4, 0x0000001F */
		unsigned int  rsv_5                                 :  3;		/*  5.. 7, 0x000000E0 */
		unsigned int  RG_CSI0A_CPHY_T1_CDR_EARLY_CODE       :  5;		/*  8..12, 0x00001F00 */
		unsigned int  rsv_13                                :  3;		/* 13..15, 0x0000E000 */
		unsigned int  RG_CSI0A_CPHY_T1_CDR_LATE_CODE        :  5;		/* 16..20, 0x001F0000 */
		unsigned int  rsv_21                                : 11;		/* 21..31, 0xFFE00000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA38_CSI0A */

union MIPI_REG_RX_ANA40_CSI0A {
	struct {	/* 0x11E40040 */
		unsigned int  RG_CSI0A_CPHY_FMCK_SEL                :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  rsv_2                                 :  2;		/*  2.. 3, 0x0000000C */
		unsigned int  RG_CSI0A_ASYNC_OPTION                 :  4;		/*  4.. 7, 0x000000F0 */
		unsigned int  rsv_8                                 :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  RG_CSI0A_CPHY_SPARE_REG               : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA40_CSI0A */

union MIPI_REG_RX_ANA48_CSI0A {
	struct {	/* 0x11E40048 */
		unsigned int  RGS_CSI0A_CDPHY_L0_T0AB_OS_CAL_CPLT   :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RGS_CSI0A_CPHY_T0CA_OS_CAL_CPLT       :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RGS_CSI0A_CPHY_T0BC_OS_CAL_CPLT       :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RGS_CSI0A_CDPHY_L1_T1AB_OS_CAL_CPLT   :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RGS_CSI0A_CPHY_T1CA_OS_CAL_CPLT       :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  RGS_CSI0A_CDPHY_L2_T1BC_OS_CAL_CPLT   :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  rsv_6                                 :  2;		/*  6.. 7, 0x000000C0 */
		unsigned int  RGS_CSI0A_OS_CAL_CODE                 :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA48_CSI0A */

union MIPI_REG_RX_WRAPPER80_CSI0A {
	struct {	/* 0x11E40080 */
		unsigned int  CSR_CSI_CLK_MON                       :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  CSR_CSI_CLK_EN                        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  rsv_2                                 :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  CSR_CSI_MON_MUX                       :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  CSR_CSI_RST_MODE                      :  2;		/* 16..17, 0x00030000 */
		unsigned int  rsv_18                                :  6;		/* 18..23, 0x00FC0000 */
		unsigned int  CSR_SW_RST                            :  4;		/* 24..27, 0x0F000000 */
		unsigned int  rsv_28                                :  4;		/* 28..31, 0xF0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER80_CSI0A */

union MIPI_REG_RX_WRAPPER84_CSI0A {
	struct {	/* 0x11E40084 */
		unsigned int  CSI_DEBUG_OUT                         : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER84_CSI0A */

union MIPI_REG_RX_WRAPPER88_CSI0A {
	struct {	/* 0x11E40088 */
		unsigned int  CSR_SW_MODE_0                         : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER88_CSI0A */

union MIPI_REG_RX_WRAPPER8C_CSI0A {
	struct {	/* 0x11E4008C */
		unsigned int  CSR_SW_MODE_1                         : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER8C_CSI0A */

union MIPI_REG_RX_WRAPPER90_CSI0A {
	struct {	/* 0x11E40090 */
		unsigned int  CSR_SW_MODE_2                         : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER90_CSI0A */

union MIPI_REG_RX_WRAPPER94_CSI0A {
	struct {	/* 0x11E40094 */
		unsigned int  CSR_SW_VALUE_0                        : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER94_CSI0A */

union MIPI_REG_RX_WRAPPER98_CSI0A {
	struct {	/* 0x11E40098 */
		unsigned int  CSR_SW_VALUE_1                        : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER98_CSI0A */

union MIPI_REG_RX_WRAPPER9C_CSI0A {
	struct {	/* 0x11E4009C */
		unsigned int  CSR_SW_VALUE_2                        : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER9C_CSI0A */

union MIPI_REG_RX_ANAA4_CSI0A {
	struct {	/* 0x11E400A4 */
		unsigned int  RG_CSI0A_CDPHY_L0_T0_SYNC_INIT_SEL    :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0A_CDPHY_L0_T0_FORCE_INIT       :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0A_DPHY_L1_SYNC_INIT_SEL        :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RG_CSI0A_DPHY_L1_FORCE_INIT           :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RG_CSI0A_CDPHY_L2_T1_SYNC_INIT_SEL    :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  RG_CSI0A_CDPHY_L2_T1_FORCE_INIT       :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  rsv_6                                 : 26;		/*  6..31, 0xFFFFFFC0 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANAA4_CSI0A */

union MIPI_REG_RX_ANAA8_CSI0A {
	struct {	/* 0x11E400A8 */
		unsigned int  RG_CSI0A_CDPHY_L0_T0_BYTECK_INVERT    :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0A_DPHY_L1_BYTECK_INVERT        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0A_CDPHY_L2_T1_BYTECK_INVERT    :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RG_CSI0A_DPHY_HSDET_LEVEL_MODE_EN     :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RG_CSI0A_OS_CAL_SEL                   :  3;		/*  4.. 6, 0x00000070 */
		unsigned int  RG_CSI0A_DPHY_HSDET_DIG_BACK_EN       :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  RG_CSI0A_CDPHY_DELAYCAL_CK_SEL        :  3;		/*  8..10, 0x00000700 */
		unsigned int  RG_CSI0A_OS_CAL_DIV                   :  2;		/* 11..12, 0x00001800 */
		unsigned int  rsv_13                                : 19;		/* 13..31, 0xFFFFE000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANAA8_CSI0A */

union MIPI_REG_RX_ANA00_CSI0B {
	struct {	/* 0x11E41000 */
		unsigned int  RG_CSI0B_CPHY_EN                      :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0B_EQ_PROTECT_EN                :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0B_BG_LPF_EN                    :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RG_CSI0B_BG_CORE_EN                   :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  rsv_4                                 :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  RG_CSI0B_DPHY_L0_CKMODE_EN            :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  RG_CSI0B_DPHY_L0_CKSEL                :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  rsv_7                                 :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  RG_CSI0B_DPHY_L1_CKMODE_EN            :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  RG_CSI0B_DPHY_L1_CKSEL                :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  rsv_10                                :  1;		/* 10..10, 0x00000400 */
		unsigned int  RG_CSI0B_DPHY_L2_CKMODE_EN            :  1;		/* 11..11, 0x00000800 */
		unsigned int  RG_CSI0B_DPHY_L2_CKSEL                :  1;		/* 12..12, 0x00001000 */
		unsigned int  rsv_13                                : 19;		/* 13..31, 0xFFFFE000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA00_CSI0B */

union MIPI_REG_RX_ANA04_CSI0B {
	struct {	/* 0x11E41004 */
		unsigned int  RG_CSI0B_BG_LPRX_VTH_SEL              :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  rsv_3                                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RG_CSI0B_BG_LPRX_VTL_SEL              :  3;		/*  4.. 6, 0x00000070 */
		unsigned int  rsv_7                                 :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  RG_CSI0B_BG_HSDET_VTH_SEL             :  3;		/*  8..10, 0x00000700 */
		unsigned int  rsv_11                                :  1;		/* 11..11, 0x00000800 */
		unsigned int  RG_CSI0B_BG_HSDET_VTL_SEL             :  3;		/* 12..14, 0x00007000 */
		unsigned int  rsv_15                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  RG_CSI0B_BG_VREF_SEL                  :  4;		/* 16..19, 0x000F0000 */
		unsigned int  rsv_20                                :  4;		/* 20..23, 0x00F00000 */
		unsigned int  RG_CSI0B_BG_MON_VREF_SEL              :  4;		/* 24..27, 0x0F000000 */
		unsigned int  RG_CSI0B_FORCE_HSRT_EN                :  1;		/* 28..28, 0x10000000 */
		unsigned int  rsv_29                                :  3;		/* 29..31, 0xE0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA04_CSI0B */

union MIPI_REG_RX_ANA08_CSI0B {
	struct {	/* 0x11E41008 */
		unsigned int  RG_CSI0B_L0P_T0A_HSRT_CODE            :  5;		/*  0.. 4, 0x0000001F */
		unsigned int  rsv_5                                 :  3;		/*  5.. 7, 0x000000E0 */
		unsigned int  RG_CSI0B_L0N_T0B_HSRT_CODE            :  5;		/*  8..12, 0x00001F00 */
		unsigned int  rsv_13                                :  3;		/* 13..15, 0x0000E000 */
		unsigned int  RG_CSI0B_L1P_T0C_HSRT_CODE            :  5;		/* 16..20, 0x001F0000 */
		unsigned int  rsv_21                                :  3;		/* 21..23, 0x00E00000 */
		unsigned int  RG_CSI0B_L1N_T1A_HSRT_CODE            :  5;		/* 24..28, 0x1F000000 */
		unsigned int  rsv_29                                :  3;		/* 29..31, 0xE0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA08_CSI0B */

union MIPI_REG_RX_ANA0C_CSI0B {
	struct {	/* 0x11E4100C */
		unsigned int  RG_CSI0B_L2P_T1B_HSRT_CODE            :  5;		/*  0.. 4, 0x0000001F */
		unsigned int  rsv_5                                 :  3;		/*  5.. 7, 0x000000E0 */
		unsigned int  RG_CSI0B_L2N_T1C_HSRT_CODE            :  5;		/*  8..12, 0x00001F00 */
		unsigned int  rsv_13                                : 19;		/* 13..31, 0xFFFFE000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA0C_CSI0B */

union MIPI_REG_RX_ANA10_CSI0B {
	struct {	/* 0x11E41010 */
		unsigned int  RG_CSI0B_DPHY_L0_DELAYCAL_EN          :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0B_DPHY_L0_DELAYCAL_RSTB        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0B_DPHY_L0_VREF_SEL             :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  RG_CSI0B_DPHY_L1_DELAYCAL_EN          :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  RG_CSI0B_DPHY_L1_DELAYCAL_RSTB        :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  RG_CSI0B_DPHY_L1_VREF_SEL             :  6;		/* 10..15, 0x0000FC00 */
		unsigned int  RG_CSI0B_DPHY_L2_DELAYCAL_EN          :  1;		/* 16..16, 0x00010000 */
		unsigned int  RG_CSI0B_DPHY_L2_DELAYCAL_RSTB        :  1;		/* 17..17, 0x00020000 */
		unsigned int  RG_CSI0B_DPHY_L2_VREF_SEL             :  6;		/* 18..23, 0x00FC0000 */
		unsigned int  RG_CSI0B_CPHY_T0_CDR_DELAYCAL_EN      :  1;		/* 24..24, 0x01000000 */
		unsigned int  RG_CSI0B_CPHY_T0_CDR_DELAYCAL_RSTB    :  1;		/* 25..25, 0x02000000 */
		unsigned int  RG_CSI0B_CPHY_T0_VREF_SEL             :  6;		/* 26..31, 0xFC000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA10_CSI0B */

union MIPI_REG_RX_ANA14_CSI0B {
	struct {	/* 0x11E41014 */
		unsigned int  RG_CSI0B_CPHY_T1_CDR_DELAYCAL_EN      :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0B_CPHY_T1_CDR_DELAYCAL_RSTB    :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0B_CPHY_T1_VREF_SEL             :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA14_CSI0B */

union MIPI_REG_RX_ANA18_CSI0B {
	struct {	/* 0x11E41018 */
		unsigned int  RG_CSI0B_L0_T0AB_EQ_OS_CAL_EN         :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0B_L0_T0AB_EQ_MON_EN            :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0B_L0_T0AB_EQ_SCA               :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RG_CSI0B_L0_T0AB_EQ_SCB               :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RG_CSI0B_L0_T0AB_EQ_IS                :  2;		/*  4.. 5, 0x00000030 */
		unsigned int  RG_CSI0B_L0_T0AB_EQ_BW                :  2;		/*  6.. 7, 0x000000C0 */
		unsigned int  RG_CSI0B_L0_T0AB_EQ_SRA               :  4;		/*  8..11, 0x00000F00 */
		unsigned int  RG_CSI0B_L0_T0AB_EQ_SRB               :  4;		/* 12..15, 0x0000F000 */
		unsigned int  RG_CSI0B_XX_T0CA_EQ_OS_CAL_EN         :  1;		/* 16..16, 0x00010000 */
		unsigned int  RG_CSI0B_XX_T0CA_EQ_MON_EN            :  1;		/* 17..17, 0x00020000 */
		unsigned int  RG_CSI0B_XX_T0CA_EQ_SCA               :  1;		/* 18..18, 0x00040000 */
		unsigned int  RG_CSI0B_XX_T0CA_EQ_SCB               :  1;		/* 19..19, 0x00080000 */
		unsigned int  RG_CSI0B_XX_T0CA_EQ_IS                :  2;		/* 20..21, 0x00300000 */
		unsigned int  RG_CSI0B_XX_T0CA_EQ_BW                :  2;		/* 22..23, 0x00C00000 */
		unsigned int  RG_CSI0B_XX_T0CA_EQ_SRA               :  4;		/* 24..27, 0x0F000000 */
		unsigned int  RG_CSI0B_XX_T0CA_EQ_SRB               :  4;		/* 28..31, 0xF0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA18_CSI0B */

union MIPI_REG_RX_ANA1C_CSI0B {
	struct {	/* 0x11E4101C */
		unsigned int  RG_CSI0B_XX_T0BC_EQ_OS_CAL_EN         :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0B_XX_T0BC_EQ_MON_EN            :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0B_XX_T0BC_EQ_SCA               :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RG_CSI0B_XX_T0BC_EQ_SCB               :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RG_CSI0B_XX_T0BC_EQ_IS                :  2;		/*  4.. 5, 0x00000030 */
		unsigned int  RG_CSI0B_XX_T0BC_EQ_BW                :  2;		/*  6.. 7, 0x000000C0 */
		unsigned int  RG_CSI0B_XX_T0BC_EQ_SRA               :  4;		/*  8..11, 0x00000F00 */
		unsigned int  RG_CSI0B_XX_T0BC_EQ_SRB               :  4;		/* 12..15, 0x0000F000 */
		unsigned int  RG_CSI0B_L1_T1AB_EQ_OS_CAL_EN         :  1;		/* 16..16, 0x00010000 */
		unsigned int  RG_CSI0B_L1_T1AB_EQ_MON_EN            :  1;		/* 17..17, 0x00020000 */
		unsigned int  RG_CSI0B_L1_T1AB_EQ_SCA               :  1;		/* 18..18, 0x00040000 */
		unsigned int  RG_CSI0B_L1_T1AB_EQ_SCB               :  1;		/* 19..19, 0x00080000 */
		unsigned int  RG_CSI0B_L1_T1AB_EQ_IS                :  2;		/* 20..21, 0x00300000 */
		unsigned int  RG_CSI0B_L1_T1AB_EQ_BW                :  2;		/* 22..23, 0x00C00000 */
		unsigned int  RG_CSI0B_L1_T1AB_EQ_SRA               :  4;		/* 24..27, 0x0F000000 */
		unsigned int  RG_CSI0B_L1_T1AB_EQ_SRB               :  4;		/* 28..31, 0xF0000000 */
	} Bits;
	unsigned int Raw;
} ;	/* MIPI_RX_ANA1C_CSI0B */

union MIPI_REG_RX_ANA20_CSI0B {
	struct {	/* 0x11E41020 */
		unsigned int  RG_CSI0B_XX_T1CA_EQ_OS_CAL_EN         :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0B_XX_T1CA_EQ_MON_EN            :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0B_XX_T1CA_EQ_SCA               :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RG_CSI0B_XX_T1CA_EQ_SCB               :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RG_CSI0B_XX_T1CA_EQ_IS                :  2;		/*  4.. 5, 0x00000030 */
		unsigned int  RG_CSI0B_XX_T1CA_EQ_BW                :  2;		/*  6.. 7, 0x000000C0 */
		unsigned int  RG_CSI0B_XX_T1CA_EQ_SRA               :  4;		/*  8..11, 0x00000F00 */
		unsigned int  RG_CSI0B_XX_T1CA_EQ_SRB               :  4;		/* 12..15, 0x0000F000 */
		unsigned int  RG_CSI0B_L2_T1BC_EQ_OS_CAL_EN         :  1;		/* 16..16, 0x00010000 */
		unsigned int  RG_CSI0B_L2_T1BC_EQ_MON_EN            :  1;		/* 17..17, 0x00020000 */
		unsigned int  RG_CSI0B_L2_T1BC_EQ_SCA               :  1;		/* 18..18, 0x00040000 */
		unsigned int  RG_CSI0B_L2_T1BC_EQ_SCB               :  1;		/* 19..19, 0x00080000 */
		unsigned int  RG_CSI0B_L2_T1BC_EQ_IS                :  2;		/* 20..21, 0x00300000 */
		unsigned int  RG_CSI0B_L2_T1BC_EQ_BW                :  2;		/* 22..23, 0x00C00000 */
		unsigned int  RG_CSI0B_L2_T1BC_EQ_SRA               :  4;		/* 24..27, 0x0F000000 */
		unsigned int  RG_CSI0B_L2_T1BC_EQ_SRB               :  4;		/* 28..31, 0xF0000000 */
	} Bits;
	unsigned int Raw;
} ;	/* MIPI_RX_ANA20_CSI0B */

union MIPI_REG_RX_ANA24_CSI0B {
	struct {	/* 0x11E41024 */
		unsigned int  rsv_0                                 : 24;		/*  0..23, 0x00FFFFFF */
		unsigned int  RG_CSI0B_RESERVE                      :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA24_CSI0B */

union MIPI_REG_RX_ANA28_CSI0B {
	struct {	/* 0x11E41028 */
		unsigned int  RG_CSI0B_CPHY_T0_CDR_DIRECT_EN        :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0B_CPHY_T0_CDR_AUTOLOAD_EN      :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0B_CPHY_T0_CDR_LPF_CTRL         :  2;		/*  2.. 3, 0x0000000C */
		unsigned int  RG_CSI0B_CPHY_T0_CDR_AB_WIDTH         :  4;		/*  4.. 7, 0x000000F0 */
		unsigned int  RG_CSI0B_CPHY_T0_CDR_BC_WIDTH         :  4;		/*  8..11, 0x00000F00 */
		unsigned int  RG_CSI0B_CPHY_T0_CDR_CA_WIDTH         :  4;		/* 12..15, 0x0000F000 */
		unsigned int  RG_CSI0B_CPHY_T0_CDR_CK_DELAY         :  4;		/* 16..19, 0x000F0000 */
		unsigned int  RG_CSI0B_CPHY_T0_HSDET_SEL            :  2;		/* 20..21, 0x00300000 */
		unsigned int  rsv_22                                :  2;		/* 22..23, 0x00C00000 */
		unsigned int  RG_CSI0B_CPHY_T0_CDR_MANUAL_EN        :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  7;		/* 25..31, 0xFE000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA28_CSI0B */

union MIPI_REG_RX_ANA2C_CSI0B {
	struct {	/* 0x11E4102C */
		unsigned int  RG_CSI0B_CPHY_T0_CDR_INIT_CODE        :  5;		/*  0.. 4, 0x0000001F */
		unsigned int  rsv_5                                 :  3;		/*  5.. 7, 0x000000E0 */
		unsigned int  RG_CSI0B_CPHY_T0_CDR_EARLY_CODE       :  5;		/*  8..12, 0x00001F00 */
		unsigned int  rsv_13                                :  3;		/* 13..15, 0x0000E000 */
		unsigned int  RG_CSI0B_CPHY_T0_CDR_LATE_CODE        :  5;		/* 16..20, 0x001F0000 */
		unsigned int  rsv_21                                : 11;		/* 21..31, 0xFFE00000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA2C_CSI0B */

union MIPI_REG_RX_ANA34_CSI0B {
	struct {	/* 0x11E41034 */
		unsigned int  RG_CSI0B_CPHY_T1_CDR_DIRECT_EN        :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0B_CPHY_T1_CDR_AUTOLOAD_EN      :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0B_CPHY_T1_CDR_LPF_CTRL         :  2;		/*  2.. 3, 0x0000000C */
		unsigned int  RG_CSI0B_CPHY_T1_CDR_AB_WIDTH         :  4;		/*  4.. 7, 0x000000F0 */
		unsigned int  RG_CSI0B_CPHY_T1_CDR_BC_WIDTH         :  4;		/*  8..11, 0x00000F00 */
		unsigned int  RG_CSI0B_CPHY_T1_CDR_CA_WIDTH         :  4;		/* 12..15, 0x0000F000 */
		unsigned int  RG_CSI0B_CPHY_T1_CDR_CK_DELAY         :  4;		/* 16..19, 0x000F0000 */
		unsigned int  RG_CSI0B_CPHY_T1_HSDET_SEL            :  2;		/* 20..21, 0x00300000 */
		unsigned int  rsv_22                                :  2;		/* 22..23, 0x00C00000 */
		unsigned int  RG_CSI0B_CPHY_T1_CDR_MANUAL_EN        :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  7;		/* 25..31, 0xFE000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA34_CSI0B */

union MIPI_REG_RX_ANA38_CSI0B {
	struct {	/* 0x11E41038 */
		unsigned int  RG_CSI0B_CPHY_T1_CDR_INIT_CODE        :  5;		/*  0.. 4, 0x0000001F */
		unsigned int  rsv_5                                 :  3;		/*  5.. 7, 0x000000E0 */
		unsigned int  RG_CSI0B_CPHY_T1_CDR_EARLY_CODE       :  5;		/*  8..12, 0x00001F00 */
		unsigned int  rsv_13                                :  3;		/* 13..15, 0x0000E000 */
		unsigned int  RG_CSI0B_CPHY_T1_CDR_LATE_CODE        :  5;		/* 16..20, 0x001F0000 */
		unsigned int  rsv_21                                : 11;		/* 21..31, 0xFFE00000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA38_CSI0B */

union MIPI_REG_RX_ANA48_CSI0B {
	struct {	/* 0x11E41048 */
		unsigned int  RGS_CSI0B_CDPHY_L0_T0AB_OS_CAL_CPLT   :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RGS_CSI0B_CPHY_T0CA_OS_CAL_CPLT       :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RGS_CSI0B_CPHY_T0BC_OS_CAL_CPLT       :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RGS_CSI0B_CDPHY_L1_T1AB_OS_CAL_CPLT   :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RGS_CSI0B_CPHY_T1CA_OS_CAL_CPLT       :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  RGS_CSI0B_CDPHY_L2_T1BC_OS_CAL_CPLT   :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  rsv_6                                 :  2;		/*  6.. 7, 0x000000C0 */
		unsigned int  RGS_CSI0B_OS_CAL_CODE                 :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA48_CSI0B */

union MIPI_REG_RX_WRAPPER80_CSI0B {
	struct {	/* 0x11E41080 */
		unsigned int  CSR_CSI_CLK_MON                       :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  CSR_CSI_CLK_EN                        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  rsv_2                                 :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  CSR_CSI_MON_MUX                       :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  CSR_CSI_RST_MODE                      :  2;		/* 16..17, 0x00030000 */
		unsigned int  rsv_18                                :  6;		/* 18..23, 0x00FC0000 */
		unsigned int  CSR_SW_RST                            :  4;		/* 24..27, 0x0F000000 */
		unsigned int  rsv_28                                :  4;		/* 28..31, 0xF0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER80_CSI0B */

union MIPI_REG_RX_WRAPPER84_CSI0B {
	struct {	/* 0x11E41084 */
		unsigned int  CSI_DEBUG_OUT                         : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER84_CSI0B */

union MIPI_REG_RX_WRAPPER88_CSI0B {
	struct {	/* 0x11E41088 */
		unsigned int  CSR_SW_MODE_0                         : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER88_CSI0B */

union MIPI_REG_RX_WRAPPER8C_CSI0B {
	struct {	/* 0x11E4108C */
		unsigned int  CSR_SW_MODE_1                         : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER8C_CSI0B */

union MIPI_REG_RX_WRAPPER90_CSI0B {
	struct {	/* 0x11E41090 */
		unsigned int  CSR_SW_MODE_2                         : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER90_CSI0B */

union MIPI_REG_RX_WRAPPER94_CSI0B {
	struct {	/* 0x11E41094 */
		unsigned int  CSR_SW_VALUE_0                        : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER94_CSI0B */

union MIPI_REG_RX_WRAPPER98_CSI0B {
	struct {	/* 0x11E41098 */
		unsigned int  CSR_SW_VALUE_1                        : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER98_CSI0B */

union MIPI_REG_RX_WRAPPER9C_CSI0B {
	struct {	/* 0x11E4109C */
		unsigned int  CSR_SW_VALUE_2                        : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER9C_CSI0B */

union MIPI_REG_RX_ANAA4_CSI0B {
	struct {	/* 0x11E410A4 */
		unsigned int  RG_CSI0B_CDPHY_L0_T0_SYNC_INIT_SEL    :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0B_CDPHY_L0_T0_FORCE_INIT       :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0B_DPHY_L1_SYNC_INIT_SEL        :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RG_CSI0B_DPHY_L1_FORCE_INIT           :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RG_CSI0B_CDPHY_L2_T1_SYNC_INIT_SEL    :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  RG_CSI0B_CDPHY_L2_T1_FORCE_INIT       :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  rsv_6                                 : 26;		/*  6..31, 0xFFFFFFC0 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANAA4_CSI0B */

union MIPI_REG_RX_ANAA8_CSI0B {
	struct {	/* 0x11E410A8 */
		unsigned int  RG_CSI0B_CDPHY_L0_T0_BYTECK_INVERT    :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0B_DPHY_L1_BYTECK_INVERT        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0B_CDPHY_L2_T1_BYTECK_INVERT    :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RG_CSI0B_DPHY_HSDET_LEVEL_MODE_EN     :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RG_CSI0B_OS_CAL_SEL                   :  3;		/*  4.. 6, 0x00000070 */
		unsigned int  RG_CSI0B_DPHY_HSDET_DIG_BACK_EN       :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  RG_CSI0B_CDPHY_DELAYCAL_CK_SEL        :  3;		/*  8..10, 0x00000700 */
		unsigned int  RG_CSI0B_OS_CAL_DIV                   :  2;		/* 11..12, 0x00001800 */
		unsigned int  rsv_13                                : 19;		/* 13..31, 0xFFFFE000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANAA8_CSI0B */

union MIPI_REG_RX_ANA00_CSI1A {
	struct {	/* 0x11E42000 */
		unsigned int  rsv_0                                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI1A_EQ_PROTECT_EN                :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI1A_BG_LPF_EN                    :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RG_CSI1A_BG_CORE_EN                   :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  rsv_4                                 :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  RG_CSI1A_DPHY_L0_CKMODE_EN            :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  RG_CSI1A_DPHY_L0_CKSEL                :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  rsv_7                                 :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  RG_CSI1A_DPHY_L1_CKMODE_EN            :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  RG_CSI1A_DPHY_L1_CKSEL                :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  rsv_10                                :  1;		/* 10..10, 0x00000400 */
		unsigned int  RG_CSI1A_DPHY_L2_CKMODE_EN            :  1;		/* 11..11, 0x00000800 */
		unsigned int  RG_CSI1A_DPHY_L2_CKSEL                :  1;		/* 12..12, 0x00001000 */
		unsigned int  rsv_13                                : 19;		/* 13..31, 0xFFFFE000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA00_CSI1A */

union MIPI_REG_RX_ANA04_CSI1A {
	struct {	/* 0x11E42004 */
		unsigned int  RG_CSI1A_BG_LPRX_VTH_SEL              :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  rsv_3                                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RG_CSI1A_BG_LPRX_VTL_SEL              :  3;		/*  4.. 6, 0x00000070 */
		unsigned int  rsv_7                                 :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  RG_CSI1A_BG_HSDET_VTH_SEL             :  3;		/*  8..10, 0x00000700 */
		unsigned int  rsv_11                                :  1;		/* 11..11, 0x00000800 */
		unsigned int  RG_CSI1A_BG_HSDET_VTL_SEL             :  3;		/* 12..14, 0x00007000 */
		unsigned int  rsv_15                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  RG_CSI1A_BG_VREF_SEL                  :  4;		/* 16..19, 0x000F0000 */
		unsigned int  rsv_20                                :  4;		/* 20..23, 0x00F00000 */
		unsigned int  RG_CSI1A_BG_MON_VREF_SEL              :  4;		/* 24..27, 0x0F000000 */
		unsigned int  RG_CSI1A_FORCE_HSRT_EN                :  1;		/* 28..28, 0x10000000 */
		unsigned int  rsv_29                                :  3;		/* 29..31, 0xE0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA04_CSI1A */

union MIPI_REG_RX_ANA08_CSI1A {
	struct {	/* 0x11E42008 */
		unsigned int  RG_CSI1A_L0P_HSRT_CODE                :  5;		/*  0.. 4, 0x0000001F */
		unsigned int  rsv_5                                 :  3;		/*  5.. 7, 0x000000E0 */
		unsigned int  RG_CSI1A_L0N_HSRT_CODE                :  5;		/*  8..12, 0x00001F00 */
		unsigned int  rsv_13                                :  3;		/* 13..15, 0x0000E000 */
		unsigned int  RG_CSI1A_L1P_HSRT_CODE                :  5;		/* 16..20, 0x001F0000 */
		unsigned int  rsv_21                                :  3;		/* 21..23, 0x00E00000 */
		unsigned int  RG_CSI1A_L1N_HSRT_CODE                :  5;		/* 24..28, 0x1F000000 */
		unsigned int  rsv_29                                :  3;		/* 29..31, 0xE0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA08_CSI1A */

union MIPI_REG_RX_ANA0C_CSI1A {
	struct {	/* 0x11E4200C */
		unsigned int  RG_CSI1A_L2P_HSRT_CODE                :  5;		/*  0.. 4, 0x0000001F */
		unsigned int  rsv_5                                 :  3;		/*  5.. 7, 0x000000E0 */
		unsigned int  RG_CSI1A_L2N_HSRT_CODE                :  5;		/*  8..12, 0x00001F00 */
		unsigned int  rsv_13                                : 19;		/* 13..31, 0xFFFFE000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA0C_CSI1A */

union MIPI_REG_RX_ANA10_CSI1A {
	struct {	/* 0x11E42010 */
		unsigned int  RG_CSI1A_DPHY_L0_DELAYCAL_EN          :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI1A_DPHY_L0_DELAYCAL_RSTB        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI1A_DPHY_L0_VREF_SEL             :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  RG_CSI1A_DPHY_L1_DELAYCAL_EN          :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  RG_CSI1A_DPHY_L1_DELAYCAL_RSTB        :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  RG_CSI1A_DPHY_L1_VREF_SEL             :  6;		/* 10..15, 0x0000FC00 */
		unsigned int  RG_CSI1A_DPHY_L2_DELAYCAL_EN          :  1;		/* 16..16, 0x00010000 */
		unsigned int  RG_CSI1A_DPHY_L2_DELAYCAL_RSTB        :  1;		/* 17..17, 0x00020000 */
		unsigned int  RG_CSI1A_DPHY_L2_VREF_SEL             :  6;		/* 18..23, 0x00FC0000 */
		unsigned int  rsv_24                                :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA10_CSI1A */

union MIPI_REG_RX_ANA18_CSI1A {
	struct {	/* 0x11E42018 */
		unsigned int  RG_CSI1A_L0_EQ_OS_CAL_EN              :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI1A_L0_EQ_MON_EN                 :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI1A_L0_EQ_SCA                    :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RG_CSI1A_L0_EQ_SCB                    :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RG_CSI1A_L0_EQ_IS                     :  2;		/*  4.. 5, 0x00000030 */
		unsigned int  RG_CSI1A_L0_EQ_BW                     :  2;		/*  6.. 7, 0x000000C0 */
		unsigned int  RG_CSI1A_L0_EQ_SRA                    :  4;		/*  8..11, 0x00000F00 */
		unsigned int  RG_CSI1A_L0_EQ_SRB                    :  4;		/* 12..15, 0x0000F000 */
		unsigned int  RG_CSI1A_L1_EQ_OS_CAL_EN              :  1;		/* 16..16, 0x00010000 */
		unsigned int  RG_CSI1A_L1_EQ_MON_EN                 :  1;		/* 17..17, 0x00020000 */
		unsigned int  RG_CSI1A_L1_EQ_SCA                    :  1;		/* 18..18, 0x00040000 */
		unsigned int  RG_CSI1A_L1_EQ_SCB                    :  1;		/* 19..19, 0x00080000 */
		unsigned int  RG_CSI1A_L1_EQ_IS                     :  2;		/* 20..21, 0x00300000 */
		unsigned int  RG_CSI1A_L1_EQ_BW                     :  2;		/* 22..23, 0x00C00000 */
		unsigned int  RG_CSI1A_L1_EQ_SRA                    :  4;		/* 24..27, 0x0F000000 */
		unsigned int  RG_CSI1A_L1_EQ_SRB                    :  4;		/* 28..31, 0xF0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA18_CSI1A */

union MIPI_REG_RX_ANA1C_CSI1A {
	struct {	/* 0x11E4201C */
		unsigned int  RG_CSI1A_L2_EQ_OS_CAL_EN              :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI1A_L2_EQ_MON_EN                 :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI1A_L2_EQ_SCA                    :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RG_CSI1A_L2_EQ_SCB                    :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RG_CSI1A_L2_EQ_IS                     :  2;		/*  4.. 5, 0x00000030 */
		unsigned int  RG_CSI1A_L2_EQ_BW                     :  2;		/*  6.. 7, 0x000000C0 */
		unsigned int  RG_CSI1A_L2_EQ_SRA                    :  4;		/*  8..11, 0x00000F00 */
		unsigned int  RG_CSI1A_L2_EQ_SRB                    :  4;		/* 12..15, 0x0000F000 */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA1C_CSI1A */

union MIPI_REG_RX_ANA24_CSI1A {
	struct {	/* 0x11E42024 */
		unsigned int  rsv_0                                 : 24;		/*  0..23, 0x00FFFFFF */
		unsigned int  RG_CSI1A_RESERVE                      :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA24_CSI1A */

union MIPI_REG_RX_ANA48_CSI1A {
	struct {	/* 0x11E42048 */
		unsigned int  rsv_0                                 :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  RGS_CSI1A_DPHY_L0_OS_CAL_CPLT         :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RGS_CSI1A_DPHY_L1_OS_CAL_CPLT         :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  RGS_CSI1A_DPHY_L2_OS_CAL_CPLT         :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  rsv_6                                 :  2;		/*  6.. 7, 0x000000C0 */
		unsigned int  RGS_CSI1A_OS_CAL_CODE                 :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA48_CSI1A */

union MIPI_REG_RX_WRAPPER80_CSI1A {
	struct {	/* 0x11E42080 */
		unsigned int  CSR_CSI_CLK_MON                       :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  rsv_1                                 :  7;		/*  1.. 7, 0x000000FE */
		unsigned int  CSR_CSI_MON_MUX                       :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  CSR_CSI_RST_MODE                      :  2;		/* 16..17, 0x00030000 */
		unsigned int  rsv_18                                :  6;		/* 18..23, 0x00FC0000 */
		unsigned int  CSR_SW_RST                            :  4;		/* 24..27, 0x0F000000 */
		unsigned int  rsv_28                                :  4;		/* 28..31, 0xF0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER80_CSI1A */

union MIPI_REG_RX_WRAPPER84_CSI1A {
	struct {	/* 0x11E42084 */
		unsigned int  CSI_DEBUG_OUT                         : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER84_CSI1A */

union MIPI_REG_RX_WRAPPER88_CSI1A {
	struct {	/* 0x11E42088 */
		unsigned int  CSR_SW_MODE_0                         : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER88_CSI1A */

union MIPI_REG_RX_WRAPPER8C_CSI1A {
	struct {	/* 0x11E4208C */
		unsigned int  CSR_SW_MODE_1                         : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER8C_CSI1A */

union MIPI_REG_RX_WRAPPER90_CSI1A {
	struct {	/* 0x11E42090 */
		unsigned int  CSR_SW_MODE_2                         : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER90_CSI1A */

union MIPI_REG_RX_WRAPPER94_CSI1A {
	struct {	/* 0x11E42094 */
		unsigned int  CSR_SW_VALUE_0                        : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER94_CSI1A */

union MIPI_REG_RX_WRAPPER98_CSI1A {
	struct {	/* 0x11E42098 */
		unsigned int  CSR_SW_VALUE_1                        : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER98_CSI1A */

union MIPI_REG_RX_WRAPPER9C_CSI1A {
	struct {	/* 0x11E4209C */
		unsigned int  CSR_SW_VALUE_2                        : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER9C_CSI1A */

union MIPI_REG_RX_ANAA4_CSI1A {
	struct {	/* 0x11E420A4 */
		unsigned int  RG_CSI1A_DPHY_L0_SYNC_INIT_SEL        :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI1A_DPHY_L0_FORCE_INIT           :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI1A_DPHY_L1_SYNC_INIT_SEL        :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RG_CSI1A_DPHY_L1_FORCE_INIT           :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RG_CSI1A_DPHY_L2_SYNC_INIT_SEL        :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  RG_CSI1A_DPHY_L2_FORCE_INIT           :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  rsv_6                                 : 26;		/*  6..31, 0xFFFFFFC0 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANAA4_CSI1A */

union MIPI_REG_RX_ANAA8_CSI1A {
	struct {	/* 0x11E420A8 */
		unsigned int  RG_CSI1A_DPHY_L0_BYTECK_INVERT        :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI1A_DPHY_L1_BYTECK_INVERT        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI1A_DPHY_L2_BYTECK_INVERT        :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RG_CSI1A_DPHY_HSDET_LEVEL_MODE_EN     :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RG_CSI1A_OS_CAL_SEL                   :  3;		/*  4.. 6, 0x00000070 */
		unsigned int  RG_CSI1A_DPHY_HSDET_DIG_BACK_EN       :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  RG_CSI1A_DPHY_DELAYCAL_CK_SEL         :  3;		/*  8..10, 0x00000700 */
		unsigned int  RG_CSI1A_OS_CAL_DIV                   :  2;		/* 11..12, 0x00001800 */
		unsigned int  rsv_13                                : 19;		/* 13..31, 0xFFFFE000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANAA8_CSI1A */

union MIPI_REG_RX_ANA00_CSI1B {
	struct {	/* 0x11E43000 */
		unsigned int  rsv_0                                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI1B_EQ_PROTECT_EN                :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI1B_BG_LPF_EN                    :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RG_CSI1B_BG_CORE_EN                   :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  rsv_4                                 :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  RG_CSI1B_DPHY_L0_CKMODE_EN            :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  RG_CSI1B_DPHY_L0_CKSEL                :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  rsv_7                                 :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  RG_CSI1B_DPHY_L1_CKMODE_EN            :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  RG_CSI1B_DPHY_L1_CKSEL                :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  rsv_10                                :  1;		/* 10..10, 0x00000400 */
		unsigned int  RG_CSI1B_DPHY_L2_CKMODE_EN            :  1;		/* 11..11, 0x00000800 */
		unsigned int  RG_CSI1B_DPHY_L2_CKSEL                :  1;		/* 12..12, 0x00001000 */
		unsigned int  rsv_13                                : 19;		/* 13..31, 0xFFFFE000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA00_CSI1B */

union MIPI_REG_RX_ANA04_CSI1B {
	struct {	/* 0x11E43004 */
		unsigned int  RG_CSI1B_BG_LPRX_VTH_SEL              :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  rsv_3                                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RG_CSI1B_BG_LPRX_VTL_SEL              :  3;		/*  4.. 6, 0x00000070 */
		unsigned int  rsv_7                                 :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  RG_CSI1B_BG_HSDET_VTH_SEL             :  3;		/*  8..10, 0x00000700 */
		unsigned int  rsv_11                                :  1;		/* 11..11, 0x00000800 */
		unsigned int  RG_CSI1B_BG_HSDET_VTL_SEL             :  3;		/* 12..14, 0x00007000 */
		unsigned int  rsv_15                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  RG_CSI1B_BG_VREF_SEL                  :  4;		/* 16..19, 0x000F0000 */
		unsigned int  rsv_20                                :  4;		/* 20..23, 0x00F00000 */
		unsigned int  RG_CSI1B_BG_MON_VREF_SEL              :  4;		/* 24..27, 0x0F000000 */
		unsigned int  RG_CSI1B_FORCE_HSRT_EN                :  1;		/* 28..28, 0x10000000 */
		unsigned int  rsv_29                                :  3;		/* 29..31, 0xE0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA04_CSI1B */

union MIPI_REG_RX_ANA08_CSI1B {
	struct {	/* 0x11E43008 */
		unsigned int  RG_CSI1B_L0P_HSRT_CODE                :  5;		/*  0.. 4, 0x0000001F */
		unsigned int  rsv_5                                 :  3;		/*  5.. 7, 0x000000E0 */
		unsigned int  RG_CSI1B_L0N_HSRT_CODE                :  5;		/*  8..12, 0x00001F00 */
		unsigned int  rsv_13                                :  3;		/* 13..15, 0x0000E000 */
		unsigned int  RG_CSI1B_L1P_HSRT_CODE                :  5;		/* 16..20, 0x001F0000 */
		unsigned int  rsv_21                                :  3;		/* 21..23, 0x00E00000 */
		unsigned int  RG_CSI1B_L1N_HSRT_CODE                :  5;		/* 24..28, 0x1F000000 */
		unsigned int  rsv_29                                :  3;		/* 29..31, 0xE0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA08_CSI1B */

union MIPI_REG_RX_ANA0C_CSI1B {
	struct {	/* 0x11E4300C */
		unsigned int  RG_CSI1B_L2P_HSRT_CODE                :  5;		/*  0.. 4, 0x0000001F */
		unsigned int  rsv_5                                 :  3;		/*  5.. 7, 0x000000E0 */
		unsigned int  RG_CSI1B_L2N_HSRT_CODE                :  5;		/*  8..12, 0x00001F00 */
		unsigned int  rsv_13                                : 19;		/* 13..31, 0xFFFFE000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA0C_CSI1B */

union MIPI_REG_RX_ANA10_CSI1B {
	struct {	/* 0x11E43010 */
		unsigned int  RG_CSI1B_DPHY_L0_DELAYCAL_EN          :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI1B_DPHY_L0_DELAYCAL_RSTB        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI1B_DPHY_L0_VREF_SEL             :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  RG_CSI1B_DPHY_L1_DELAYCAL_EN          :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  RG_CSI1B_DPHY_L1_DELAYCAL_RSTB        :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  RG_CSI1B_DPHY_L1_VREF_SEL             :  6;		/* 10..15, 0x0000FC00 */
		unsigned int  RG_CSI1B_DPHY_L2_DELAYCAL_EN          :  1;		/* 16..16, 0x00010000 */
		unsigned int  RG_CSI1B_DPHY_L2_DELAYCAL_RSTB        :  1;		/* 17..17, 0x00020000 */
		unsigned int  RG_CSI1B_DPHY_L2_VREF_SEL             :  6;		/* 18..23, 0x00FC0000 */
		unsigned int  rsv_24                                :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA10_CSI1B */

union MIPI_REG_RX_ANA18_CSI1B {
	struct {	/* 0x11E43018 */
		unsigned int  RG_CSI1B_L0_EQ_OS_CAL_EN              :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI1B_L0_EQ_MON_EN                 :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI1B_L0_EQ_SCA                    :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RG_CSI1B_L0_EQ_SCB                    :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RG_CSI1B_L0_EQ_IS                     :  2;		/*  4.. 5, 0x00000030 */
		unsigned int  RG_CSI1B_L0_EQ_BW                     :  2;		/*  6.. 7, 0x000000C0 */
		unsigned int  RG_CSI1B_L0_EQ_SRA                    :  4;		/*  8..11, 0x00000F00 */
		unsigned int  RG_CSI1B_L0_EQ_SRB                    :  4;		/* 12..15, 0x0000F000 */
		unsigned int  RG_CSI1B_L1_EQ_OS_CAL_EN              :  1;		/* 16..16, 0x00010000 */
		unsigned int  RG_CSI1B_L1_EQ_MON_EN                 :  1;		/* 17..17, 0x00020000 */
		unsigned int  RG_CSI1B_L1_EQ_SCA                    :  1;		/* 18..18, 0x00040000 */
		unsigned int  RG_CSI1B_L1_EQ_SCB                    :  1;		/* 19..19, 0x00080000 */
		unsigned int  RG_CSI1B_L1_EQ_IS                     :  2;		/* 20..21, 0x00300000 */
		unsigned int  RG_CSI1B_L1_EQ_BW                     :  2;		/* 22..23, 0x00C00000 */
		unsigned int  RG_CSI1B_L1_EQ_SRA                    :  4;		/* 24..27, 0x0F000000 */
		unsigned int  RG_CSI1B_L1_EQ_SRB                    :  4;		/* 28..31, 0xF0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA18_CSI1B */

union MIPI_REG_RX_ANA1C_CSI1B {
	struct {	/* 0x11E4301C */
		unsigned int  RG_CSI1B_L2_EQ_OS_CAL_EN              :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI1B_L2_EQ_MON_EN                 :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI1B_L2_EQ_SCA                    :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RG_CSI1B_L2_EQ_SCB                    :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RG_CSI1B_L2_EQ_IS                     :  2;		/*  4.. 5, 0x00000030 */
		unsigned int  RG_CSI1B_L2_EQ_BW                     :  2;		/*  6.. 7, 0x000000C0 */
		unsigned int  RG_CSI1B_L2_EQ_SRA                    :  4;		/*  8..11, 0x00000F00 */
		unsigned int  RG_CSI1B_L2_EQ_SRB                    :  4;		/* 12..15, 0x0000F000 */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA1C_CSI1B */

union MIPI_REG_RX_ANA24_CSI1B {
	struct {	/* 0x11E43024 */
		unsigned int  rsv_0                                 : 24;		/*  0..23, 0x00FFFFFF */
		unsigned int  RG_CSI1B_RESERVE                      :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA24_CSI1B */

union MIPI_REG_RX_ANA48_CSI1B {
	struct {	/* 0x11E43048 */
		unsigned int  rsv_0                                 :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  RGS_CSI1B_DPHY_L0_OS_CAL_CPLT         :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RGS_CSI1B_DPHY_L1_OS_CAL_CPLT         :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  RGS_CSI1B_DPHY_L2_OS_CAL_CPLT         :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  rsv_6                                 :  2;		/*  6.. 7, 0x000000C0 */
		unsigned int  RGS_CSI1B_OS_CAL_CODE                 :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA48_CSI1B */

union MIPI_REG_RX_WRAPPER80_CSI1B {
	struct {	/* 0x11E43080 */
		unsigned int  CSR_CSI_CLK_MON                       :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  rsv_1                                 :  7;		/*  1.. 7, 0x000000FE */
		unsigned int  CSR_CSI_MON_MUX                       :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  CSR_CSI_RST_MODE                      :  2;		/* 16..17, 0x00030000 */
		unsigned int  rsv_18                                :  6;		/* 18..23, 0x00FC0000 */
		unsigned int  CSR_SW_RST                            :  4;		/* 24..27, 0x0F000000 */
		unsigned int  rsv_28                                :  4;		/* 28..31, 0xF0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER80_CSI1B */

union MIPI_REG_RX_WRAPPER84_CSI1B {
	struct {	/* 0x11E43084 */
		unsigned int  CSI_DEBUG_OUT                         : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER84_CSI1B */

union MIPI_REG_RX_WRAPPER88_CSI1B {
	struct {	/* 0x11E43088 */
		unsigned int  CSR_SW_MODE_0                         : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER88_CSI1B */

union MIPI_REG_RX_WRAPPER8C_CSI1B {
	struct {	/* 0x11E4308C */
		unsigned int  CSR_SW_MODE_1                         : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER8C_CSI1B */

union MIPI_REG_RX_WRAPPER90_CSI1B {
	struct {	/* 0x11E43090 */
		unsigned int  CSR_SW_MODE_2                         : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER90_CSI1B */

union MIPI_REG_RX_WRAPPER94_CSI1B {
	struct {	/* 0x11E43094 */
		unsigned int  CSR_SW_VALUE_0                        : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER94_CSI1B */

union MIPI_REG_RX_WRAPPER98_CSI1B {
	struct {	/* 0x11E43098 */
		unsigned int  CSR_SW_VALUE_1                        : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER98_CSI1B */

union MIPI_REG_RX_WRAPPER9C_CSI1B {
	struct {	/* 0x11E4309C */
		unsigned int  CSR_SW_VALUE_2                        : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER9C_CSI1B */

union MIPI_REG_RX_ANAA4_CSI1B {
	struct {	/* 0x11E430A4 */
		unsigned int  RG_CSI1B_DPHY_L0_SYNC_INIT_SEL        :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI1B_DPHY_L0_FORCE_INIT           :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI1B_DPHY_L1_SYNC_INIT_SEL        :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RG_CSI1B_DPHY_L1_FORCE_INIT           :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RG_CSI1B_DPHY_L2_SYNC_INIT_SEL        :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  RG_CSI1B_DPHY_L2_FORCE_INIT           :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  rsv_6                                 : 26;		/*  6..31, 0xFFFFFFC0 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANAA4_CSI1B */

union MIPI_REG_RX_ANAA8_CSI1B {
	struct {	/* 0x11E430A8 */
		unsigned int  RG_CSI1B_DPHY_L0_BYTECK_INVERT        :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI1B_DPHY_L1_BYTECK_INVERT        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI1B_DPHY_L2_BYTECK_INVERT        :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RG_CSI1B_DPHY_HSDET_LEVEL_MODE_EN     :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RG_CSI1B_OS_CAL_SEL                   :  3;		/*  4.. 6, 0x00000070 */
		unsigned int  RG_CSI1B_DPHY_HSDET_DIG_BACK_EN       :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  RG_CSI1B_DPHY_DELAYCAL_CK_SEL         :  3;		/*  8..10, 0x00000700 */
		unsigned int  RG_CSI1B_OS_CAL_DIV                   :  2;		/* 11..12, 0x00001800 */
		unsigned int  rsv_13                                : 19;		/* 13..31, 0xFFFFE000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANAA8_CSI1B */

union MIPI_REG_RX_ANA00_CSI2A {
	struct {	/* 0x11E44000 */
		unsigned int  rsv_0                                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI2A_EQ_PROTECT_EN                :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI2A_BG_LPF_EN                    :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RG_CSI2A_BG_CORE_EN                   :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  rsv_4                                 :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  RG_CSI2A_DPHY_L0_CKMODE_EN            :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  RG_CSI2A_DPHY_L0_CKSEL                :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  rsv_7                                 :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  RG_CSI2A_DPHY_L1_CKMODE_EN            :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  RG_CSI2A_DPHY_L1_CKSEL                :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  rsv_10                                :  1;		/* 10..10, 0x00000400 */
		unsigned int  RG_CSI2A_DPHY_L2_CKMODE_EN            :  1;		/* 11..11, 0x00000800 */
		unsigned int  RG_CSI2A_DPHY_L2_CKSEL                :  1;		/* 12..12, 0x00001000 */
		unsigned int  rsv_13                                : 19;		/* 13..31, 0xFFFFE000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA00_CSI2A */

union MIPI_REG_RX_ANA04_CSI2A {
	struct {	/* 0x11E44004 */
		unsigned int  RG_CSI2A_BG_LPRX_VTH_SEL              :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  rsv_3                                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RG_CSI2A_BG_LPRX_VTL_SEL              :  3;		/*  4.. 6, 0x00000070 */
		unsigned int  rsv_7                                 :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  RG_CSI2A_BG_HSDET_VTH_SEL             :  3;		/*  8..10, 0x00000700 */
		unsigned int  rsv_11                                :  1;		/* 11..11, 0x00000800 */
		unsigned int  RG_CSI2A_BG_HSDET_VTL_SEL             :  3;		/* 12..14, 0x00007000 */
		unsigned int  rsv_15                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  RG_CSI2A_BG_VREF_SEL                  :  4;		/* 16..19, 0x000F0000 */
		unsigned int  rsv_20                                :  4;		/* 20..23, 0x00F00000 */
		unsigned int  RG_CSI2A_BG_MON_VREF_SEL              :  4;		/* 24..27, 0x0F000000 */
		unsigned int  RG_CSI2A_FORCE_HSRT_EN                :  1;		/* 28..28, 0x10000000 */
		unsigned int  rsv_29                                :  3;		/* 29..31, 0xE0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA04_CSI2A */

union MIPI_REG_RX_ANA08_CSI2A {
	struct {	/* 0x11E44008 */
		unsigned int  RG_CSI2A_L0P_HSRT_CODE                :  5;		/*  0.. 4, 0x0000001F */
		unsigned int  rsv_5                                 :  3;		/*  5.. 7, 0x000000E0 */
		unsigned int  RG_CSI2A_L0N_HSRT_CODE                :  5;		/*  8..12, 0x00001F00 */
		unsigned int  rsv_13                                :  3;		/* 13..15, 0x0000E000 */
		unsigned int  RG_CSI2A_L1P_HSRT_CODE                :  5;		/* 16..20, 0x001F0000 */
		unsigned int  rsv_21                                :  3;		/* 21..23, 0x00E00000 */
		unsigned int  RG_CSI2A_L1N_HSRT_CODE                :  5;		/* 24..28, 0x1F000000 */
		unsigned int  rsv_29                                :  3;		/* 29..31, 0xE0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA08_CSI2A */

union MIPI_REG_RX_ANA0C_CSI2A {
	struct {	/* 0x11E4400C */
		unsigned int  RG_CSI2A_L2P_HSRT_CODE                :  5;		/*  0.. 4, 0x0000001F */
		unsigned int  rsv_5                                 :  3;		/*  5.. 7, 0x000000E0 */
		unsigned int  RG_CSI2A_L2N_HSRT_CODE                :  5;		/*  8..12, 0x00001F00 */
		unsigned int  rsv_13                                : 19;		/* 13..31, 0xFFFFE000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA0C_CSI2A */

union MIPI_REG_RX_ANA10_CSI2A {
	struct {	/* 0x11E44010 */
		unsigned int  RG_CSI2A_DPHY_L0_DELAYCAL_EN          :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI2A_DPHY_L0_DELAYCAL_RSTB        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI2A_DPHY_L0_VREF_SEL             :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  RG_CSI2A_DPHY_L1_DELAYCAL_EN          :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  RG_CSI2A_DPHY_L1_DELAYCAL_RSTB        :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  RG_CSI2A_DPHY_L1_VREF_SEL             :  6;		/* 10..15, 0x0000FC00 */
		unsigned int  RG_CSI2A_DPHY_L2_DELAYCAL_EN          :  1;		/* 16..16, 0x00010000 */
		unsigned int  RG_CSI2A_DPHY_L2_DELAYCAL_RSTB        :  1;		/* 17..17, 0x00020000 */
		unsigned int  RG_CSI2A_DPHY_L2_VREF_SEL             :  6;		/* 18..23, 0x00FC0000 */
		unsigned int  rsv_24                                :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA10_CSI2A */

union MIPI_REG_RX_ANA18_CSI2A {
	struct {	/* 0x11E44018 */
		unsigned int  RG_CSI2A_L0_EQ_OS_CAL_EN              :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI2A_L0_EQ_MON_EN                 :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI2A_L0_EQ_SCA                    :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RG_CSI2A_L0_EQ_SCB                    :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RG_CSI2A_L0_EQ_IS                     :  2;		/*  4.. 5, 0x00000030 */
		unsigned int  RG_CSI2A_L0_EQ_BW                     :  2;		/*  6.. 7, 0x000000C0 */
		unsigned int  RG_CSI2A_L0_EQ_SRA                    :  4;		/*  8..11, 0x00000F00 */
		unsigned int  RG_CSI2A_L0_EQ_SRB                    :  4;		/* 12..15, 0x0000F000 */
		unsigned int  RG_CSI2A_L1_EQ_OS_CAL_EN              :  1;		/* 16..16, 0x00010000 */
		unsigned int  RG_CSI2A_L1_EQ_MON_EN                 :  1;		/* 17..17, 0x00020000 */
		unsigned int  RG_CSI2A_L1_EQ_SCA                    :  1;		/* 18..18, 0x00040000 */
		unsigned int  RG_CSI2A_L1_EQ_SCB                    :  1;		/* 19..19, 0x00080000 */
		unsigned int  RG_CSI2A_L1_EQ_IS                     :  2;		/* 20..21, 0x00300000 */
		unsigned int  RG_CSI2A_L1_EQ_BW                     :  2;		/* 22..23, 0x00C00000 */
		unsigned int  RG_CSI2A_L1_EQ_SRA                    :  4;		/* 24..27, 0x0F000000 */
		unsigned int  RG_CSI2A_L1_EQ_SRB                    :  4;		/* 28..31, 0xF0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA18_CSI2A */

union MIPI_REG_RX_ANA1C_CSI2A {
	struct {	/* 0x11E4401C */
		unsigned int  RG_CSI2A_L2_EQ_OS_CAL_EN              :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI2A_L2_EQ_MON_EN                 :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI2A_L2_EQ_SCA                    :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RG_CSI2A_L2_EQ_SCB                    :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RG_CSI2A_L2_EQ_IS                     :  2;		/*  4.. 5, 0x00000030 */
		unsigned int  RG_CSI2A_L2_EQ_BW                     :  2;		/*  6.. 7, 0x000000C0 */
		unsigned int  RG_CSI2A_L2_EQ_SRA                    :  4;		/*  8..11, 0x00000F00 */
		unsigned int  RG_CSI2A_L2_EQ_SRB                    :  4;		/* 12..15, 0x0000F000 */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA1C_CSI2A */

union MIPI_REG_RX_ANA24_CSI2A {
	struct {	/* 0x11E44024 */
		unsigned int  rsv_0                                 : 24;		/*  0..23, 0x00FFFFFF */
		unsigned int  RG_CSI2A_RESERVE                      :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA24_CSI2A */

union MIPI_REG_RX_ANA48_CSI2A {
	struct {	/* 0x11E44048 */
		unsigned int  rsv_0                                 :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  RGS_CSI2A_DPHY_L0_OS_CAL_CPLT         :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RGS_CSI2A_DPHY_L1_OS_CAL_CPLT         :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  RGS_CSI2A_DPHY_L2_OS_CAL_CPLT         :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  rsv_6                                 :  2;		/*  6.. 7, 0x000000C0 */
		unsigned int  RGS_CSI2A_OS_CAL_CODE                 :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA48_CSI2A */

union MIPI_REG_RX_WRAPPER80_CSI2A {
	struct {	/* 0x11E44080 */
		unsigned int  CSR_CSI_CLK_MON                       :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  rsv_1                                 :  7;		/*  1.. 7, 0x000000FE */
		unsigned int  CSR_CSI_MON_MUX                       :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  CSR_CSI_RST_MODE                      :  2;		/* 16..17, 0x00030000 */
		unsigned int  rsv_18                                :  6;		/* 18..23, 0x00FC0000 */
		unsigned int  CSR_SW_RST                            :  4;		/* 24..27, 0x0F000000 */
		unsigned int  rsv_28                                :  4;		/* 28..31, 0xF0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER80_CSI2A */

union MIPI_REG_RX_WRAPPER84_CSI2A {
	struct {	/* 0x11E44084 */
		unsigned int  CSI_DEBUG_OUT                         : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER84_CSI2A */

union MIPI_REG_RX_WRAPPER88_CSI2A {
	struct {	/* 0x11E44088 */
		unsigned int  CSR_SW_MODE_0                         : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER88_CSI2A */

union MIPI_REG_RX_WRAPPER8C_CSI2A {
	struct {	/* 0x11E4408C */
		unsigned int  CSR_SW_MODE_1                         : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER8C_CSI2A */

union MIPI_REG_RX_WRAPPER90_CSI2A {
	struct {	/* 0x11E44090 */
		unsigned int  CSR_SW_MODE_2                         : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER90_CSI2A */

union MIPI_REG_RX_WRAPPER94_CSI2A {
	struct {	/* 0x11E44094 */
		unsigned int  CSR_SW_VALUE_0                        : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER94_CSI2A */

union MIPI_REG_RX_WRAPPER98_CSI2A {
	struct {	/* 0x11E44098 */
		unsigned int  CSR_SW_VALUE_1                        : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER98_CSI2A */

union MIPI_REG_RX_WRAPPER9C_CSI2A {
	struct {	/* 0x11E4409C */
		unsigned int  CSR_SW_VALUE_2                        : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER9C_CSI2A */

union MIPI_REG_RX_ANAA4_CSI2A {
	struct {	/* 0x11E440A4 */
		unsigned int  RG_CSI2A_DPHY_L0_SYNC_INIT_SEL        :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI2A_DPHY_L0_FORCE_INIT           :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI2A_DPHY_L1_SYNC_INIT_SEL        :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RG_CSI2A_DPHY_L1_FORCE_INIT           :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RG_CSI2A_DPHY_L2_SYNC_INIT_SEL        :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  RG_CSI2A_DPHY_L2_FORCE_INIT           :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  rsv_6                                 : 26;		/*  6..31, 0xFFFFFFC0 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANAA4_CSI2A */

union MIPI_REG_RX_ANAA8_CSI2A {
	struct {	/* 0x11E440A8 */
		unsigned int  RG_CSI2A_DPHY_L0_BYTECK_INVERT        :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI2A_DPHY_L1_BYTECK_INVERT        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI2A_DPHY_L2_BYTECK_INVERT        :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RG_CSI2A_DPHY_HSDET_LEVEL_MODE_EN     :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RG_CSI2A_OS_CAL_SEL                   :  3;		/*  4.. 6, 0x00000070 */
		unsigned int  RG_CSI2A_DPHY_HSDET_DIG_BACK_EN       :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  RG_CSI2A_DPHY_DELAYCAL_CK_SEL         :  3;		/*  8..10, 0x00000700 */
		unsigned int  RG_CSI2A_OS_CAL_DIV                   :  2;		/* 11..12, 0x00001800 */
		unsigned int  rsv_13                                : 19;		/* 13..31, 0xFFFFE000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANAA8_CSI2A */

union MIPI_REG_RX_ANA00_CSI2B {
	struct {	/* 0x11E45000 */
		unsigned int  rsv_0                                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI2B_EQ_PROTECT_EN                :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI2B_BG_LPF_EN                    :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RG_CSI2B_BG_CORE_EN                   :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  rsv_4                                 :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  RG_CSI2B_DPHY_L0_CKMODE_EN            :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  RG_CSI2B_DPHY_L0_CKSEL                :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  rsv_7                                 :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  RG_CSI2B_DPHY_L1_CKMODE_EN            :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  RG_CSI2B_DPHY_L1_CKSEL                :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  rsv_10                                :  1;		/* 10..10, 0x00000400 */
		unsigned int  RG_CSI2B_DPHY_L2_CKMODE_EN            :  1;		/* 11..11, 0x00000800 */
		unsigned int  RG_CSI2B_DPHY_L2_CKSEL                :  1;		/* 12..12, 0x00001000 */
		unsigned int  rsv_13                                : 19;		/* 13..31, 0xFFFFE000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA00_CSI2B */

union MIPI_REG_RX_ANA04_CSI2B {
	struct {	/* 0x11E45004 */
		unsigned int  RG_CSI2B_BG_LPRX_VTH_SEL              :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  rsv_3                                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RG_CSI2B_BG_LPRX_VTL_SEL              :  3;		/*  4.. 6, 0x00000070 */
		unsigned int  rsv_7                                 :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  RG_CSI2B_BG_HSDET_VTH_SEL             :  3;		/*  8..10, 0x00000700 */
		unsigned int  rsv_11                                :  1;		/* 11..11, 0x00000800 */
		unsigned int  RG_CSI2B_BG_HSDET_VTL_SEL             :  3;		/* 12..14, 0x00007000 */
		unsigned int  rsv_15                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  RG_CSI2B_BG_VREF_SEL                  :  4;		/* 16..19, 0x000F0000 */
		unsigned int  rsv_20                                :  4;		/* 20..23, 0x00F00000 */
		unsigned int  RG_CSI2B_BG_MON_VREF_SEL              :  4;		/* 24..27, 0x0F000000 */
		unsigned int  RG_CSI2B_FORCE_HSRT_EN                :  1;		/* 28..28, 0x10000000 */
		unsigned int  rsv_29                                :  3;		/* 29..31, 0xE0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA04_CSI2B */

union MIPI_REG_RX_ANA08_CSI2B {
	struct {	/* 0x11E45008 */
		unsigned int  RG_CSI2B_L0P_HSRT_CODE                :  5;		/*  0.. 4, 0x0000001F */
		unsigned int  rsv_5                                 :  3;		/*  5.. 7, 0x000000E0 */
		unsigned int  RG_CSI2B_L0N_HSRT_CODE                :  5;		/*  8..12, 0x00001F00 */
		unsigned int  rsv_13                                :  3;		/* 13..15, 0x0000E000 */
		unsigned int  RG_CSI2B_L1P_HSRT_CODE                :  5;		/* 16..20, 0x001F0000 */
		unsigned int  rsv_21                                :  3;		/* 21..23, 0x00E00000 */
		unsigned int  RG_CSI2B_L1N_HSRT_CODE                :  5;		/* 24..28, 0x1F000000 */
		unsigned int  rsv_29                                :  3;		/* 29..31, 0xE0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA08_CSI2B */

union MIPI_REG_RX_ANA0C_CSI2B {
	struct {	/* 0x11E4500C */
		unsigned int  RG_CSI2B_L2P_HSRT_CODE                :  5;		/*  0.. 4, 0x0000001F */
		unsigned int  rsv_5                                 :  3;		/*  5.. 7, 0x000000E0 */
		unsigned int  RG_CSI2B_L2N_HSRT_CODE                :  5;		/*  8..12, 0x00001F00 */
		unsigned int  rsv_13                                : 19;		/* 13..31, 0xFFFFE000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA0C_CSI2B */

union MIPI_REG_RX_ANA10_CSI2B {
	struct {	/* 0x11E45010 */
		unsigned int  RG_CSI2B_DPHY_L0_DELAYCAL_EN          :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI2B_DPHY_L0_DELAYCAL_RSTB        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI2B_DPHY_L0_VREF_SEL             :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  RG_CSI2B_DPHY_L1_DELAYCAL_EN          :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  RG_CSI2B_DPHY_L1_DELAYCAL_RSTB        :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  RG_CSI2B_DPHY_L1_VREF_SEL             :  6;		/* 10..15, 0x0000FC00 */
		unsigned int  RG_CSI2B_DPHY_L2_DELAYCAL_EN          :  1;		/* 16..16, 0x00010000 */
		unsigned int  RG_CSI2B_DPHY_L2_DELAYCAL_RSTB        :  1;		/* 17..17, 0x00020000 */
		unsigned int  RG_CSI2B_DPHY_L2_VREF_SEL             :  6;		/* 18..23, 0x00FC0000 */
		unsigned int  rsv_24                                :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA10_CSI2B */

union MIPI_REG_RX_ANA18_CSI2B {
	struct {	/* 0x11E45018 */
		unsigned int  RG_CSI2B_L0_EQ_OS_CAL_EN              :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI2B_L0_EQ_MON_EN                 :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI2B_L0_EQ_SCA                    :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RG_CSI2B_L0_EQ_SCB                    :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RG_CSI2B_L0_EQ_IS                     :  2;		/*  4.. 5, 0x00000030 */
		unsigned int  RG_CSI2B_L0_EQ_BW                     :  2;		/*  6.. 7, 0x000000C0 */
		unsigned int  RG_CSI2B_L0_EQ_SRA                    :  4;		/*  8..11, 0x00000F00 */
		unsigned int  RG_CSI2B_L0_EQ_SRB                    :  4;		/* 12..15, 0x0000F000 */
		unsigned int  RG_CSI2B_L1_EQ_OS_CAL_EN              :  1;		/* 16..16, 0x00010000 */
		unsigned int  RG_CSI2B_L1_EQ_MON_EN                 :  1;		/* 17..17, 0x00020000 */
		unsigned int  RG_CSI2B_L1_EQ_SCA                    :  1;		/* 18..18, 0x00040000 */
		unsigned int  RG_CSI2B_L1_EQ_SCB                    :  1;		/* 19..19, 0x00080000 */
		unsigned int  RG_CSI2B_L1_EQ_IS                     :  2;		/* 20..21, 0x00300000 */
		unsigned int  RG_CSI2B_L1_EQ_BW                     :  2;		/* 22..23, 0x00C00000 */
		unsigned int  RG_CSI2B_L1_EQ_SRA                    :  4;		/* 24..27, 0x0F000000 */
		unsigned int  RG_CSI2B_L1_EQ_SRB                    :  4;		/* 28..31, 0xF0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA18_CSI2B */

union MIPI_REG_RX_ANA1C_CSI2B {
	struct {	/* 0x11E4501C */
		unsigned int  RG_CSI2B_L2_EQ_OS_CAL_EN              :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI2B_L2_EQ_MON_EN                 :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI2B_L2_EQ_SCA                    :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RG_CSI2B_L2_EQ_SCB                    :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RG_CSI2B_L2_EQ_IS                     :  2;		/*  4.. 5, 0x00000030 */
		unsigned int  RG_CSI2B_L2_EQ_BW                     :  2;		/*  6.. 7, 0x000000C0 */
		unsigned int  RG_CSI2B_L2_EQ_SRA                    :  4;		/*  8..11, 0x00000F00 */
		unsigned int  RG_CSI2B_L2_EQ_SRB                    :  4;		/* 12..15, 0x0000F000 */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA1C_CSI2B */

union MIPI_REG_RX_ANA24_CSI2B {
	struct {	/* 0x11E45024 */
		unsigned int  rsv_0                                 : 24;		/*  0..23, 0x00FFFFFF */
		unsigned int  RG_CSI2B_RESERVE                      :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA24_CSI2B */

union MIPI_REG_RX_ANA48_CSI2B {
	struct {	/* 0x11E45048 */
		unsigned int  rsv_0                                 :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  RGS_CSI2B_DPHY_L0_OS_CAL_CPLT         :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RGS_CSI2B_DPHY_L1_OS_CAL_CPLT         :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  RGS_CSI2B_DPHY_L2_OS_CAL_CPLT         :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  rsv_6                                 :  2;		/*  6.. 7, 0x000000C0 */
		unsigned int  RGS_CSI2B_OS_CAL_CODE                 :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANA48_CSI2B */

union MIPI_REG_RX_WRAPPER80_CSI2B {
	struct {	/* 0x11E45080 */
		unsigned int  CSR_CSI_CLK_MON                       :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  rsv_1                                 :  7;		/*  1.. 7, 0x000000FE */
		unsigned int  CSR_CSI_MON_MUX                       :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  CSR_CSI_RST_MODE                      :  2;		/* 16..17, 0x00030000 */
		unsigned int  rsv_18                                :  6;		/* 18..23, 0x00FC0000 */
		unsigned int  CSR_SW_RST                            :  4;		/* 24..27, 0x0F000000 */
		unsigned int  rsv_28                                :  4;		/* 28..31, 0xF0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER80_CSI2B */

union MIPI_REG_RX_WRAPPER84_CSI2B {
	struct {	/* 0x11E45084 */
		unsigned int  CSI_DEBUG_OUT                         : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER84_CSI2B */

union MIPI_REG_RX_WRAPPER88_CSI2B {
	struct {	/* 0x11E45088 */
		unsigned int  CSR_SW_MODE_0                         : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER88_CSI2B */

union MIPI_REG_RX_WRAPPER8C_CSI2B {
	struct {	/* 0x11E4508C */
		unsigned int  CSR_SW_MODE_1                         : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER8C_CSI2B */

union MIPI_REG_RX_WRAPPER90_CSI2B {
	struct {	/* 0x11E45090 */
		unsigned int  CSR_SW_MODE_2                         : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER90_CSI2B */

union MIPI_REG_RX_WRAPPER94_CSI2B {
	struct {	/* 0x11E45094 */
		unsigned int  CSR_SW_VALUE_0                        : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER94_CSI2B */

union MIPI_REG_RX_WRAPPER98_CSI2B {
	struct {	/* 0x11E45098 */
		unsigned int  CSR_SW_VALUE_1                        : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER98_CSI2B */

union MIPI_REG_RX_WRAPPER9C_CSI2B {
	struct {	/* 0x11E4509C */
		unsigned int  CSR_SW_VALUE_2                        : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_WRAPPER9C_CSI2B */

union MIPI_REG_RX_ANAA4_CSI2B {
	struct {	/* 0x11E450A4 */
		unsigned int  RG_CSI2B_DPHY_L0_SYNC_INIT_SEL        :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI2B_DPHY_L0_FORCE_INIT           :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI2B_DPHY_L1_SYNC_INIT_SEL        :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RG_CSI2B_DPHY_L1_FORCE_INIT           :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RG_CSI2B_DPHY_L2_SYNC_INIT_SEL        :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  RG_CSI2B_DPHY_L2_FORCE_INIT           :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  rsv_6                                 : 26;		/*  6..31, 0xFFFFFFC0 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANAA4_CSI2B */

union MIPI_REG_RX_ANAA8_CSI2B {
	struct {	/* 0x11E450A8 */
		unsigned int  RG_CSI2B_DPHY_L0_BYTECK_INVERT        :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI2B_DPHY_L1_BYTECK_INVERT        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI2B_DPHY_L2_BYTECK_INVERT        :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RG_CSI2B_DPHY_HSDET_LEVEL_MODE_EN     :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  RG_CSI2B_OS_CAL_SEL                   :  3;		/*  4.. 6, 0x00000070 */
		unsigned int  RG_CSI2B_DPHY_HSDET_DIG_BACK_EN       :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  RG_CSI2B_DPHY_DELAYCAL_CK_SEL         :  3;		/*  8..10, 0x00000700 */
		unsigned int  RG_CSI2B_OS_CAL_DIV                   :  2;		/* 11..12, 0x00001800 */
		unsigned int  rsv_13                                : 19;		/* 13..31, 0xFFFFE000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_ANAA8_CSI2B */

struct mipi_ana_reg_t {	/* 0x11E40000..0x11E450FB */
	union MIPI_REG_RX_ANA00_CSI0A                         MIPI_RX_ANA00_CSI0A;
	union MIPI_REG_RX_ANA04_CSI0A                         MIPI_RX_ANA04_CSI0A;
	union MIPI_REG_RX_ANA08_CSI0A                         MIPI_RX_ANA08_CSI0A;
	union MIPI_REG_RX_ANA0C_CSI0A                         MIPI_RX_ANA0C_CSI0A;
	union MIPI_REG_RX_ANA10_CSI0A                         MIPI_RX_ANA10_CSI0A;
	union MIPI_REG_RX_ANA14_CSI0A                         MIPI_RX_ANA14_CSI0A;
	union MIPI_REG_RX_ANA18_CSI0A                         MIPI_RX_ANA18_CSI0A;
	union MIPI_REG_RX_ANA1C_CSI0A                         MIPI_RX_ANA1C_CSI0A;
	union MIPI_REG_RX_ANA20_CSI0A                         MIPI_RX_ANA20_CSI0A;
	union MIPI_REG_RX_ANA24_CSI0A                         MIPI_RX_ANA24_CSI0A;
	union MIPI_REG_RX_ANA28_CSI0A                         MIPI_RX_ANA28_CSI0A;
	union MIPI_REG_RX_ANA2C_CSI0A                         MIPI_RX_ANA2C_CSI0A;
	unsigned int                                          rsv_0030;
	union MIPI_REG_RX_ANA34_CSI0A                         MIPI_RX_ANA34_CSI0A;
	union MIPI_REG_RX_ANA38_CSI0A                         MIPI_RX_ANA38_CSI0A;
	unsigned int                                          rsv_003C;
	union MIPI_REG_RX_ANA40_CSI0A                         MIPI_RX_ANA40_CSI0A;
	unsigned int                                          rsv_0044;
	union MIPI_REG_RX_ANA48_CSI0A                         MIPI_RX_ANA48_CSI0A;
	unsigned int                                          rsv_004C[13];
	union MIPI_REG_RX_WRAPPER80_CSI0A                     MIPI_RX_WRAPPER80_CSI0A;
	union MIPI_REG_RX_WRAPPER84_CSI0A                     MIPI_RX_WRAPPER84_CSI0A;
	union MIPI_REG_RX_WRAPPER88_CSI0A                     MIPI_RX_WRAPPER88_CSI0A;
	union MIPI_REG_RX_WRAPPER8C_CSI0A                     MIPI_RX_WRAPPER8C_CSI0A;
	union MIPI_REG_RX_WRAPPER90_CSI0A                     MIPI_RX_WRAPPER90_CSI0A;
	union MIPI_REG_RX_WRAPPER94_CSI0A                     MIPI_RX_WRAPPER94_CSI0A;
	union MIPI_REG_RX_WRAPPER98_CSI0A                     MIPI_RX_WRAPPER98_CSI0A;
	union MIPI_REG_RX_WRAPPER9C_CSI0A                     MIPI_RX_WRAPPER9C_CSI0A;
	unsigned int                                          rsv_00A0;
	union MIPI_REG_RX_ANAA4_CSI0A                         MIPI_RX_ANAA4_CSI0A;
	union MIPI_REG_RX_ANAA8_CSI0A                         MIPI_RX_ANAA8_CSI0A;
	unsigned int                                          rsv_00AC[981];
	union MIPI_REG_RX_ANA00_CSI0B                         MIPI_RX_ANA00_CSI0B;
	union MIPI_REG_RX_ANA04_CSI0B                         MIPI_RX_ANA04_CSI0B;
	union MIPI_REG_RX_ANA08_CSI0B                         MIPI_RX_ANA08_CSI0B;
	union MIPI_REG_RX_ANA0C_CSI0B                         MIPI_RX_ANA0C_CSI0B;
	union MIPI_REG_RX_ANA10_CSI0B                         MIPI_RX_ANA10_CSI0B;
	union MIPI_REG_RX_ANA14_CSI0B                         MIPI_RX_ANA14_CSI0B;
	union MIPI_REG_RX_ANA18_CSI0B                         MIPI_RX_ANA18_CSI0B;
	union MIPI_REG_RX_ANA1C_CSI0B                         MIPI_RX_ANA1C_CSI0B;
	union MIPI_REG_RX_ANA20_CSI0B                         MIPI_RX_ANA20_CSI0B;
	union MIPI_REG_RX_ANA24_CSI0B                         MIPI_RX_ANA24_CSI0B;
	union MIPI_REG_RX_ANA28_CSI0B                         MIPI_RX_ANA28_CSI0B;
	union MIPI_REG_RX_ANA2C_CSI0B                         MIPI_RX_ANA2C_CSI0B;
	unsigned int                                          rsv_1030;
	union MIPI_REG_RX_ANA34_CSI0B                         MIPI_RX_ANA34_CSI0B;
	union MIPI_REG_RX_ANA38_CSI0B                         MIPI_RX_ANA38_CSI0B;
	unsigned int                                          rsv_103C[3];
	union MIPI_REG_RX_ANA48_CSI0B                         MIPI_RX_ANA48_CSI0B;
	unsigned int                                          rsv_104C[13];
	union MIPI_REG_RX_WRAPPER80_CSI0B                     MIPI_RX_WRAPPER80_CSI0B;
	union MIPI_REG_RX_WRAPPER84_CSI0B                     MIPI_RX_WRAPPER84_CSI0B;
	union MIPI_REG_RX_WRAPPER88_CSI0B                     MIPI_RX_WRAPPER88_CSI0B;
	union MIPI_REG_RX_WRAPPER8C_CSI0B                     MIPI_RX_WRAPPER8C_CSI0B;
	union MIPI_REG_RX_WRAPPER90_CSI0B                     MIPI_RX_WRAPPER90_CSI0B;
	union MIPI_REG_RX_WRAPPER94_CSI0B                     MIPI_RX_WRAPPER94_CSI0B;
	union MIPI_REG_RX_WRAPPER98_CSI0B                     MIPI_RX_WRAPPER98_CSI0B;
	union MIPI_REG_RX_WRAPPER9C_CSI0B                     MIPI_RX_WRAPPER9C_CSI0B;
	unsigned int                                          rsv_10A0;
	union MIPI_REG_RX_ANAA4_CSI0B                         MIPI_RX_ANAA4_CSI0B;
	union MIPI_REG_RX_ANAA8_CSI0B                         MIPI_RX_ANAA8_CSI0B;
	unsigned int                                          rsv_10AC[981];
	union MIPI_REG_RX_ANA00_CSI1A                         MIPI_RX_ANA00_CSI1A;
	union MIPI_REG_RX_ANA04_CSI1A                         MIPI_RX_ANA04_CSI1A;
	union MIPI_REG_RX_ANA08_CSI1A                         MIPI_RX_ANA08_CSI1A;
	union MIPI_REG_RX_ANA0C_CSI1A                         MIPI_RX_ANA0C_CSI1A;
	union MIPI_REG_RX_ANA10_CSI1A                         MIPI_RX_ANA10_CSI1A;
	unsigned int                                          rsv_2014;
	union MIPI_REG_RX_ANA18_CSI1A                         MIPI_RX_ANA18_CSI1A;
	union MIPI_REG_RX_ANA1C_CSI1A                         MIPI_RX_ANA1C_CSI1A;
	unsigned int                                          rsv_2020;
	union MIPI_REG_RX_ANA24_CSI1A                         MIPI_RX_ANA24_CSI1A;
	unsigned int                                          rsv_2028[8];
	union MIPI_REG_RX_ANA48_CSI1A                         MIPI_RX_ANA48_CSI1A;
	unsigned int                                          rsv_204C[13];
	union MIPI_REG_RX_WRAPPER80_CSI1A                     MIPI_RX_WRAPPER80_CSI1A;
	union MIPI_REG_RX_WRAPPER84_CSI1A                     MIPI_RX_WRAPPER84_CSI1A;
	union MIPI_REG_RX_WRAPPER88_CSI1A                     MIPI_RX_WRAPPER88_CSI1A;
	union MIPI_REG_RX_WRAPPER8C_CSI1A                     MIPI_RX_WRAPPER8C_CSI1A;
	union MIPI_REG_RX_WRAPPER90_CSI1A                     MIPI_RX_WRAPPER90_CSI1A;
	union MIPI_REG_RX_WRAPPER94_CSI1A                     MIPI_RX_WRAPPER94_CSI1A;
	union MIPI_REG_RX_WRAPPER98_CSI1A                     MIPI_RX_WRAPPER98_CSI1A;
	union MIPI_REG_RX_WRAPPER9C_CSI1A                     MIPI_RX_WRAPPER9C_CSI1A;
	unsigned int                                          rsv_20A0;
	union MIPI_REG_RX_ANAA4_CSI1A                         MIPI_RX_ANAA4_CSI1A;
	union MIPI_REG_RX_ANAA8_CSI1A                         MIPI_RX_ANAA8_CSI1A;
	unsigned int                                          rsv_20AC[981];
	union MIPI_REG_RX_ANA00_CSI1B                         MIPI_RX_ANA00_CSI1B;
	union MIPI_REG_RX_ANA04_CSI1B                         MIPI_RX_ANA04_CSI1B;
	union MIPI_REG_RX_ANA08_CSI1B                         MIPI_RX_ANA08_CSI1B;
	union MIPI_REG_RX_ANA0C_CSI1B                         MIPI_RX_ANA0C_CSI1B;
	union MIPI_REG_RX_ANA10_CSI1B                         MIPI_RX_ANA10_CSI1B;
	unsigned int                                          rsv_3014;
	union MIPI_REG_RX_ANA18_CSI1B                         MIPI_RX_ANA18_CSI1B;
	union MIPI_REG_RX_ANA1C_CSI1B                         MIPI_RX_ANA1C_CSI1B;
	unsigned int                                          rsv_3020;
	union MIPI_REG_RX_ANA24_CSI1B                         MIPI_RX_ANA24_CSI1B;
	unsigned int                                          rsv_3028[8];
	union MIPI_REG_RX_ANA48_CSI1B                         MIPI_RX_ANA48_CSI1B;
	unsigned int                                          rsv_304C[13];
	union MIPI_REG_RX_WRAPPER80_CSI1B                     MIPI_RX_WRAPPER80_CSI1B;
	union MIPI_REG_RX_WRAPPER84_CSI1B                     MIPI_RX_WRAPPER84_CSI1B;
	union MIPI_REG_RX_WRAPPER88_CSI1B                     MIPI_RX_WRAPPER88_CSI1B;
	union MIPI_REG_RX_WRAPPER8C_CSI1B                     MIPI_RX_WRAPPER8C_CSI1B;
	union MIPI_REG_RX_WRAPPER90_CSI1B                     MIPI_RX_WRAPPER90_CSI1B;
	union MIPI_REG_RX_WRAPPER94_CSI1B                     MIPI_RX_WRAPPER94_CSI1B;
	union MIPI_REG_RX_WRAPPER98_CSI1B                     MIPI_RX_WRAPPER98_CSI1B;
	union MIPI_REG_RX_WRAPPER9C_CSI1B                     MIPI_RX_WRAPPER9C_CSI1B;
	unsigned int                                          rsv_30A0;
	union MIPI_REG_RX_ANAA4_CSI1B                         MIPI_RX_ANAA4_CSI1B;
	union MIPI_REG_RX_ANAA8_CSI1B                         MIPI_RX_ANAA8_CSI1B;
	unsigned int                                          rsv_30AC[981];
	union MIPI_REG_RX_ANA00_CSI2A                         MIPI_RX_ANA00_CSI2A;
	union MIPI_REG_RX_ANA04_CSI2A                         MIPI_RX_ANA04_CSI2A;
	union MIPI_REG_RX_ANA08_CSI2A                         MIPI_RX_ANA08_CSI2A;
	union MIPI_REG_RX_ANA0C_CSI2A                         MIPI_RX_ANA0C_CSI2A;
	union MIPI_REG_RX_ANA10_CSI2A                         MIPI_RX_ANA10_CSI2A;
	unsigned int                                          rsv_4014;
	union MIPI_REG_RX_ANA18_CSI2A                         MIPI_RX_ANA18_CSI2A;
	union MIPI_REG_RX_ANA1C_CSI2A                         MIPI_RX_ANA1C_CSI2A;
	unsigned int                                          rsv_4020;
	union MIPI_REG_RX_ANA24_CSI2A                         MIPI_RX_ANA24_CSI2A;
	unsigned int                                          rsv_4028[8];
	union MIPI_REG_RX_ANA48_CSI2A                         MIPI_RX_ANA48_CSI2A;
	unsigned int                                          rsv_404C[13];
	union MIPI_REG_RX_WRAPPER80_CSI2A                     MIPI_RX_WRAPPER80_CSI2A;
	union MIPI_REG_RX_WRAPPER84_CSI2A                     MIPI_RX_WRAPPER84_CSI2A;
	union MIPI_REG_RX_WRAPPER88_CSI2A                     MIPI_RX_WRAPPER88_CSI2A;
	union MIPI_REG_RX_WRAPPER8C_CSI2A                     MIPI_RX_WRAPPER8C_CSI2A;
	union MIPI_REG_RX_WRAPPER90_CSI2A                     MIPI_RX_WRAPPER90_CSI2A;
	union MIPI_REG_RX_WRAPPER94_CSI2A                     MIPI_RX_WRAPPER94_CSI2A;
	union MIPI_REG_RX_WRAPPER98_CSI2A                     MIPI_RX_WRAPPER98_CSI2A;
	union MIPI_REG_RX_WRAPPER9C_CSI2A                     MIPI_RX_WRAPPER9C_CSI2A;
	unsigned int                                          rsv_40A0;
	union MIPI_REG_RX_ANAA4_CSI2A                         MIPI_RX_ANAA4_CSI2A;
	union MIPI_REG_RX_ANAA8_CSI2A                         MIPI_RX_ANAA8_CSI2A;
	unsigned int                                          rsv_40AC[981];
	union MIPI_REG_RX_ANA00_CSI2B                         MIPI_RX_ANA00_CSI2B;
	union MIPI_REG_RX_ANA04_CSI2B                         MIPI_RX_ANA04_CSI2B;
	union MIPI_REG_RX_ANA08_CSI2B                         MIPI_RX_ANA08_CSI2B;
	union MIPI_REG_RX_ANA0C_CSI2B                         MIPI_RX_ANA0C_CSI2B;
	union MIPI_REG_RX_ANA10_CSI2B                         MIPI_RX_ANA10_CSI2B;
	unsigned int                                          rsv_5014;
	union MIPI_REG_RX_ANA18_CSI2B                         MIPI_RX_ANA18_CSI2B;
	union MIPI_REG_RX_ANA1C_CSI2B                         MIPI_RX_ANA1C_CSI2B;
	unsigned int                                          rsv_5020;
	union MIPI_REG_RX_ANA24_CSI2B                         MIPI_RX_ANA24_CSI2B;
	unsigned int                                          rsv_5028[8];
	union MIPI_REG_RX_ANA48_CSI2B                         MIPI_RX_ANA48_CSI2B;
	unsigned int                                          rsv_504C[13];
	union MIPI_REG_RX_WRAPPER80_CSI2B                     MIPI_RX_WRAPPER80_CSI2B;
	union MIPI_REG_RX_WRAPPER84_CSI2B                     MIPI_RX_WRAPPER84_CSI2B;
	union MIPI_REG_RX_WRAPPER88_CSI2B                     MIPI_RX_WRAPPER88_CSI2B;
	union MIPI_REG_RX_WRAPPER8C_CSI2B                     MIPI_RX_WRAPPER8C_CSI2B;
	union MIPI_REG_RX_WRAPPER90_CSI2B                     MIPI_RX_WRAPPER90_CSI2B;
	union MIPI_REG_RX_WRAPPER94_CSI2B                     MIPI_RX_WRAPPER94_CSI2B;
	union MIPI_REG_RX_WRAPPER98_CSI2B                     MIPI_RX_WRAPPER98_CSI2B;
	union MIPI_REG_RX_WRAPPER9C_CSI2B                     MIPI_RX_WRAPPER9C_CSI2B;
	unsigned int                                          rsv_50A0;
	union MIPI_REG_RX_ANAA4_CSI2B                         MIPI_RX_ANAA4_CSI2B;
	union MIPI_REG_RX_ANAA8_CSI2B                         MIPI_RX_ANAA8_CSI2B;
	unsigned int                                          rsv_50AC[20];
};

struct mipi_ana_dphy_reg_t {
	union MIPI_REG_RX_ANA00_CSI1A                         MIPI_RX_ANA00_CSI1A;
	union MIPI_REG_RX_ANA04_CSI1A                         MIPI_RX_ANA04_CSI1A;
	union MIPI_REG_RX_ANA08_CSI1A                         MIPI_RX_ANA08_CSI1A;
	union MIPI_REG_RX_ANA0C_CSI1A                         MIPI_RX_ANA0C_CSI1A;
	union MIPI_REG_RX_ANA10_CSI1A                         MIPI_RX_ANA10_CSI1A;
	unsigned int                                          rsv_2014;
	union MIPI_REG_RX_ANA18_CSI1A                         MIPI_RX_ANA18_CSI1A;
	union MIPI_REG_RX_ANA1C_CSI1A                         MIPI_RX_ANA1C_CSI1A;
	unsigned int                                          rsv_2020;
	union MIPI_REG_RX_ANA24_CSI1A                         MIPI_RX_ANA24_CSI1A;
	unsigned int                                          rsv_2028[8];
	union MIPI_REG_RX_ANA48_CSI1A                         MIPI_RX_ANA48_CSI1A;
	unsigned int                                          rsv_204C[13];
	union MIPI_REG_RX_WRAPPER80_CSI1A                     MIPI_RX_WRAPPER80_CSI1A;
	union MIPI_REG_RX_WRAPPER84_CSI1A                     MIPI_RX_WRAPPER84_CSI1A;
	union MIPI_REG_RX_WRAPPER88_CSI1A                     MIPI_RX_WRAPPER88_CSI1A;
	union MIPI_REG_RX_WRAPPER8C_CSI1A                     MIPI_RX_WRAPPER8C_CSI1A;
	union MIPI_REG_RX_WRAPPER90_CSI1A                     MIPI_RX_WRAPPER90_CSI1A;
	union MIPI_REG_RX_WRAPPER94_CSI1A                     MIPI_RX_WRAPPER94_CSI1A;
	union MIPI_REG_RX_WRAPPER98_CSI1A                     MIPI_RX_WRAPPER98_CSI1A;
	union MIPI_REG_RX_WRAPPER9C_CSI1A                     MIPI_RX_WRAPPER9C_CSI1A;
	unsigned int                                          rsv_20A0;
	union MIPI_REG_RX_ANAA4_CSI1A                         MIPI_RX_ANAA4_CSI1A;
	union MIPI_REG_RX_ANAA8_CSI1A                         MIPI_RX_ANAA8_CSI1A;
	unsigned int                                          rsv_20AC[981];
	union MIPI_REG_RX_ANA00_CSI1B                         MIPI_RX_ANA00_CSI1B;
	union MIPI_REG_RX_ANA04_CSI1B                         MIPI_RX_ANA04_CSI1B;
	union MIPI_REG_RX_ANA08_CSI1B                         MIPI_RX_ANA08_CSI1B;
	union MIPI_REG_RX_ANA0C_CSI1B                         MIPI_RX_ANA0C_CSI1B;
	union MIPI_REG_RX_ANA10_CSI1B                         MIPI_RX_ANA10_CSI1B;
	unsigned int                                          rsv_3014;
	union MIPI_REG_RX_ANA18_CSI1B                         MIPI_RX_ANA18_CSI1B;
	union MIPI_REG_RX_ANA1C_CSI1B                         MIPI_RX_ANA1C_CSI1B;
	unsigned int                                          rsv_3020;
	union MIPI_REG_RX_ANA24_CSI1B                         MIPI_RX_ANA24_CSI1B;
	unsigned int                                          rsv_3028[8];
	union MIPI_REG_RX_ANA48_CSI1B                         MIPI_RX_ANA48_CSI1B;
	unsigned int                                          rsv_304C[13];
	union MIPI_REG_RX_WRAPPER80_CSI1B                     MIPI_RX_WRAPPER80_CSI1B;
	union MIPI_REG_RX_WRAPPER84_CSI1B                     MIPI_RX_WRAPPER84_CSI1B;
	union MIPI_REG_RX_WRAPPER88_CSI1B                     MIPI_RX_WRAPPER88_CSI1B;
	union MIPI_REG_RX_WRAPPER8C_CSI1B                     MIPI_RX_WRAPPER8C_CSI1B;
	union MIPI_REG_RX_WRAPPER90_CSI1B                     MIPI_RX_WRAPPER90_CSI1B;
	union MIPI_REG_RX_WRAPPER94_CSI1B                     MIPI_RX_WRAPPER94_CSI1B;
	union MIPI_REG_RX_WRAPPER98_CSI1B                     MIPI_RX_WRAPPER98_CSI1B;
	union MIPI_REG_RX_WRAPPER9C_CSI1B                     MIPI_RX_WRAPPER9C_CSI1B;
	unsigned int                                          rsv_30A0;
	union MIPI_REG_RX_ANAA4_CSI1B                         MIPI_RX_ANAA4_CSI1B;
	union MIPI_REG_RX_ANAA8_CSI1B                         MIPI_RX_ANAA8_CSI1B;
};


union SENINF_REG_TOP_CTRL {
	struct {	/* 0x1A040000 */
		unsigned int  rsv_0                                 :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  SENINF1_PCLK_SEL                      :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  SENINF2_PCLK_SEL                      :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  SENINF1_PCLK_EN                       :  1;		/* 10..10, 0x00000400 */
		unsigned int  SENINF2_PCLK_EN                       :  1;		/* 11..11, 0x00000800 */
		unsigned int  rsv_12                                :  4;		/* 12..15, 0x0000F000 */
		unsigned int  SENINF_TOP_N3D_SW_RST                 :  1;		/* 16..16, 0x00010000 */
		unsigned int  rsv_17                                : 11;		/* 17..27, 0x0FFE0000 */
		unsigned int  SENINF_TOP_DBG_SEL                    :  3;		/* 28..30, 0x70000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TOP_CTRL */

union SENINF_REG_TOP_CMODEL_PAR {
	struct {	/* 0x1A040004 */
		unsigned int  SENINF1_EN                            :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  SENINF2_EN                            :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  SENINF3_EN                            :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  SENINF4_EN                            :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  SENINF1_FORMAT                        :  4;		/*  4.. 7, 0x000000F0 */
		unsigned int  SENINF2_FORMAT                        :  4;		/*  8..11, 0x00000F00 */
		unsigned int  SENINF3_FORMAT                        :  4;		/* 12..15, 0x0000F000 */
		unsigned int  SENINF4_FORMAT                        :  4;		/* 16..19, 0x000F0000 */
		unsigned int  rsv_20                                : 12;		/* 20..31, 0xFFF00000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TOP_CMODEL_PAR */

union SENINF_REG_TOP_MUX_CTRL {
	struct {	/* 0x1A040008 */
		unsigned int  SENINF1_MUX_SRC_SEL                   :  4;		/*  0.. 3, 0x0000000F */
		unsigned int  SENINF2_MUX_SRC_SEL                   :  4;		/*  4.. 7, 0x000000F0 */
		unsigned int  SENINF3_MUX_SRC_SEL                   :  4;		/*  8..11, 0x00000F00 */
		unsigned int  SENINF4_MUX_SRC_SEL                   :  4;		/* 12..15, 0x0000F000 */
		unsigned int  SENINF5_MUX_SRC_SEL                   :  4;		/* 16..19, 0x000F0000 */
		unsigned int  SENINF6_MUX_SRC_SEL                   :  4;		/* 20..23, 0x00F00000 */
		unsigned int  SENINF7_MUX_SRC_SEL                   :  4;		/* 24..27, 0x0F000000 */
		unsigned int  SENINF8_MUX_SRC_SEL                   :  4;		/* 28..31, 0xF0000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TOP_MUX_CTRL */

union SENINF_REG_TOP_CAM_MUX_CTRL {
	struct {	/* 0x1A040010 */
		unsigned int  SENINF_CAM0_MUX_SRC_SEL               :  4;		/*  0.. 3, 0x0000000F */
		unsigned int  SENINF_CAM1_MUX_SRC_SEL               :  4;		/*  4.. 7, 0x000000F0 */
		unsigned int  SENINF_CAM2_MUX_SRC_SEL               :  4;		/*  8..11, 0x00000F00 */
		unsigned int  SENINF_CAM3_MUX_SRC_SEL               :  4;		/* 12..15, 0x0000F000 */
		unsigned int  SENINF_CAM4_MUX_SRC_SEL               :  4;		/* 16..19, 0x000F0000 */
		unsigned int  SENINF_CAM5_MUX_SRC_SEL               :  4;		/* 20..23, 0x00F00000 */
		unsigned int  SENINF_CAM6_MUX_SRC_SEL               :  4;		/* 24..27, 0x0F000000 */
		unsigned int  SENINF_CAM7_MUX_SRC_SEL               :  4;		/* 28..31, 0xF0000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TOP_CAM_MUX_CTRL */

union SENINF_REG_TOP_N3D_A_CTL {
	struct {	/* 0x1A040014 */
		unsigned int  SENINF_N3D_S1_SEN_PCLK_SRC_SEL_A      :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  rsv_3                                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  SENINF_N3D_S1_SEN_VSYNC_SRC_SEL_A     :  3;		/*  4.. 6, 0x00000070 */
		unsigned int  rsv_7                                 :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  SENINF_N3D_S2_SEN_PCLK_SRC_SEL_A      :  3;		/*  8..10, 0x00000700 */
		unsigned int  rsv_11                                :  1;		/* 11..11, 0x00000800 */
		unsigned int  SENINF_N3D_S2_SEN_VSYNC_SRC_SEL_A     :  3;		/* 12..14, 0x00007000 */
		unsigned int  rsv_15                                : 17;		/* 15..31, 0xFFFF8000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TOP_N3D_A_CTL */

union SENINF_REG_TOP_N3D_B_CTL {
	struct {	/* 0x1A040018 */
		unsigned int  SENINF_N3D_S1_SEN_PCLK_SRC_SEL_B      :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  rsv_3                                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  SENINF_N3D_S1_SEN_VSYNC_SRC_SEL_B     :  3;		/*  4.. 6, 0x00000070 */
		unsigned int  rsv_7                                 :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  SENINF_N3D_S2_SEN_PCLK_SRC_SEL_B      :  3;		/*  8..10, 0x00000700 */
		unsigned int  rsv_11                                :  1;		/* 11..11, 0x00000800 */
		unsigned int  SENINF_N3D_S2_SEN_VSYNC_SRC_SEL_B     :  3;		/* 12..14, 0x00007000 */
		unsigned int  rsv_15                                : 17;		/* 15..31, 0xFFFF8000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TOP_N3D_B_CTL */

union SENINF_REG_TOP_PHY_SENINF_CTL_CSI0 {
	struct {	/* 0x1A04001C */
		unsigned int  DPHY_MODE                             :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  rsv_1                                 :  3;		/*  1.. 3, 0x0000000E */
		unsigned int  CPHY_MODE                             :  2;		/*  4.. 5, 0x00000030 */
		unsigned int  rsv_6                                 :  2;		/*  6.. 7, 0x000000C0 */
		unsigned int  CK_SEL_1                              :  3;		/*  8..10, 0x00000700 */
		unsigned int  rsv_11                                :  1;		/* 11..11, 0x00000800 */
		unsigned int  CK_SEL_2                              :  2;		/* 12..13, 0x00003000 */
		unsigned int  rsv_14                                : 17;		/* 14..30, 0x7FFFC000 */
		unsigned int  phy_seninf_lane_mux_csi0_en           :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TOP_PHY_SENINF_CTL_CSI0 */

union SENINF_REG_TOP_PHY_SENINF_CTL_CSI1 {
	struct {	/* 0x1A040020 */
		unsigned int  DPHY_MODE                             :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  rsv_1                                 :  3;		/*  1.. 3, 0x0000000E */
		unsigned int  CPHY_MODE                             :  2;		/*  4.. 5, 0x00000030 */
		unsigned int  rsv_6                                 :  2;		/*  6.. 7, 0x000000C0 */
		unsigned int  CK_SEL_1                              :  3;		/*  8..10, 0x00000700 */
		unsigned int  rsv_11                                :  1;		/* 11..11, 0x00000800 */
		unsigned int  CK_SEL_2                              :  2;		/* 12..13, 0x00003000 */
		unsigned int  rsv_14                                : 17;		/* 14..30, 0x7FFFC000 */
		unsigned int  phy_seninf_lane_mux_csi1_en           :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TOP_PHY_SENINF_CTL_CSI1 */

union SENINF_REG_TOP_PHY_SENINF_CTL_CSI2 {
	struct {	/* 0x1A040024 */
		unsigned int  DPHY_MODE                             :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  rsv_1                                 :  3;		/*  1.. 3, 0x0000000E */
		unsigned int  CPHY_MODE                             :  2;		/*  4.. 5, 0x00000030 */
		unsigned int  rsv_6                                 :  2;		/*  6.. 7, 0x000000C0 */
		unsigned int  CK_SEL_1                              :  3;		/*  8..10, 0x00000700 */
		unsigned int  rsv_11                                :  1;		/* 11..11, 0x00000800 */
		unsigned int  CK_SEL_2                              :  2;		/* 12..13, 0x00003000 */
		unsigned int  rsv_14                                : 17;		/* 14..30, 0x7FFFC000 */
		unsigned int  phy_seninf_lane_mux_csi2_en           :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TOP_PHY_SENINF_CTL_CSI2 */

union SENINF_REG_N3D_A_CTL {
	struct {	/* 0x1A040100 */
		unsigned int  MODE                                  :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  I2C1_EN                               :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  I2C2_EN                               :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  I2C1_INT_EN                           :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  I2C2_INT_EN                           :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  N3D_EN                                :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  W1CLR                                 :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  DIFF_EN                               :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  DDBG_SEL                              :  3;		/*  9..11, 0x00000E00 */
		unsigned int  MODE1_DBG                             :  1;		/* 12..12, 0x00001000 */
		unsigned int  rsv_13                                :  3;		/* 13..15, 0x0000E000 */
		unsigned int  SEN1_TIM_EN                           :  1;		/* 16..16, 0x00010000 */
		unsigned int  SEN2_TIM_EN                           :  1;		/* 17..17, 0x00020000 */
		unsigned int  SEN1_OV_VS_INT_EN                     :  1;		/* 18..18, 0x00040000 */
		unsigned int  SEN2_OV_VS_INT_EN                     :  1;		/* 19..19, 0x00080000 */
		unsigned int  HW_SYNC_MODE                          :  1;		/* 20..20, 0x00100000 */
		unsigned int  VALID_TG_EN                           :  1;		/* 21..21, 0x00200000 */
		unsigned int  SYNC_PIN_A_EN                         :  1;		/* 22..22, 0x00400000 */
		unsigned int  SYNC_PIN_A_POLARITY                   :  1;		/* 23..23, 0x00800000 */
		unsigned int  SYNC_PIN_B_EN                         :  1;		/* 24..24, 0x01000000 */
		unsigned int  SYNC_PIN_B_POLARITY                   :  1;		/* 25..25, 0x02000000 */
		unsigned int  rsv_26                                :  6;		/* 26..31, 0xFC000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_N3D_A_CTL */

union SENINF_REG_N3D_A_POS {
	struct {	/* 0x1A040104 */
		unsigned int  N3D_POS                               : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF_N3D_A_POS */

union SENINF_REG_N3D_A_TRIG {
	struct {	/* 0x1A040108 */
		unsigned int  I2CA_TRIG                             :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  I2CB_TRIG                             :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  rsv_2                                 : 30;		/*  2..31, 0xFFFFFFFC */
	} Bits;
	unsigned int Raw;
};	/* SENINF_N3D_A_TRIG */

union SENINF_REG_N3D_A_INT {
	struct {	/* 0x1A04010C */
		unsigned int  I2C1_INT                              :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  I2C2_INT                              :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DIFF_INT                              :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  rsv_3                                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  SEN1_OV_VS_INT                        :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  SEN2_OV_VS_INT                        :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  rsv_6                                 : 26;		/*  6..31, 0xFFFFFFC0 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_N3D_A_INT */

union SENINF_REG_N3D_A_CNT0 {
	struct {	/* 0x1A040110 */
		unsigned int  N3D_CNT0                              : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF_N3D_A_CNT0 */

union SENINF_REG_N3D_A_CNT1 {
	struct {	/* 0x1A040114 */
		unsigned int  N3D_CNT1                              : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF_N3D_A_CNT1 */

union SENINF_REG_N3D_A_DBG {
	struct {	/* 0x1A040118 */
		unsigned int  N3D_DBG                               : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF_N3D_A_DBG */

union SENINF_REG_N3D_A_DIFF_THR {
	struct {	/* 0x1A04011C */
		unsigned int  N3D_DIFF_THR                          : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF_N3D_A_DIFF_THR */

union SENINF_REG_N3D_A_DIFF_CNT {
	struct {	/* 0x1A040120 */
		unsigned int  N3D_DIFF_CNT                          : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF_N3D_A_DIFF_CNT */

union SENINF_REG_N3D_A_DBG_1 {
	struct {	/* 0x1A040124 */
		unsigned int  N3D_DBG_1                             : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF_N3D_A_DBG_1 */

union SENINF_REG_N3D_A_VALID_TG_CNT {
	struct {	/* 0x1A040128 */
		unsigned int  N3D_VALID_TG_CNT                      : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF_N3D_A_VALID_TG_CNT */

union SENINF_REG_N3D_A_SYNC_A_PERIOD {
	struct {	/* 0x1A04012C */
		unsigned int  N3D_SYNC_A_PERIOD                     : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF_N3D_A_SYNC_A_PERIOD */

union SENINF_REG_N3D_A_SYNC_B_PERIOD {
	struct {	/* 0x1A040130 */
		unsigned int  N3D_SYNC_B_PERIOD                     : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF_N3D_A_SYNC_B_PERIOD */

union SENINF_REG_N3D_A_SYNC_A_PULSE_LEN {
	struct {	/* 0x1A040134 */
		unsigned int  N3D_SYNC_A_PULSE_LEN                  : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF_N3D_A_SYNC_A_PULSE_LEN */

union SENINF_REG_N3D_A_SYNC_B_PULSE_LEN {
	struct {	/* 0x1A040138 */
		unsigned int  N3D_SYNC_B_PULSE_LEN                  : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF_N3D_A_SYNC_B_PULSE_LEN */

union SENINF_REG_N3D_A_SUB_CNT {
	struct {	/* 0x1A04013C */
		unsigned int  VS1_SUB_CNT                           :  6;		/*  0.. 5, 0x0000003F */
		unsigned int  VS1_SUB_CNT_EN                        :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  SYNC_PIN_A_RESET_SEL                  :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  SYNC_PIN_B_RESET_SEL                  :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  SYNC_PIN_A_RESET_SEL_EN               :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  SYNC_PIN_B_RESET_SEL_EN               :  1;		/* 10..10, 0x00000400 */
		unsigned int  rsv_11                                :  5;		/* 11..15, 0x0000F800 */
		unsigned int  VS2_SUB_CNT                           :  6;		/* 16..21, 0x003F0000 */
		unsigned int  VS2_SUB_CNT_EN                        :  1;		/* 22..22, 0x00400000 */
		unsigned int  rsv_23                                :  9;		/* 23..31, 0xFF800000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_N3D_A_SUB_CNT */

union SENINF_REG_N3D_A_VSYNC_CNT {
	struct {	/* 0x1A040140 */
		unsigned int  N3D_VSYNC_1_CNT                       : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  N3D_VSYNC_2_CNT                       : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_N3D_A_VSYNC_CNT */

union SENINF1_REG_CTRL {
	struct {	/* 0x1A040200 */
		unsigned int  SENINF_EN                             :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  NCSI2_SW_RST                          :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  OCSI2_SW_RST                          :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  CCIR_SW_RST                           :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  CKGEN_SW_RST                          :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  TEST_MODEL_SW_RST                     :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  SCAM_SW_RST                           :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  CSI2_SW_RST                           :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  CSI3_SW_RST                           :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  rsv_9                                 :  3;		/*  9..11, 0x00000E00 */
		unsigned int  SENINF_SRC_SEL                        :  4;		/* 12..15, 0x0000F000 */
		unsigned int  rsv_16                                :  4;		/* 16..19, 0x000F0000 */
		unsigned int  SENINF_DEBUG_SEL                      :  4;		/* 20..23, 0x00F00000 */
		unsigned int  rsv_24                                :  4;		/* 24..27, 0x0F000000 */
		unsigned int  PAD2CAM_DATA_SEL                      :  3;		/* 28..30, 0x70000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CTRL */

union SENINF1_REG_CTRL_EXT {
	struct {	/* 0x1A040204 */
		unsigned int  SENINF_OCSI2_IP_EN                    :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  SENINF_TESTMDL_IP_EN                  :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  rsv_2                                 :  2;		/*  2.. 3, 0x0000000C */
		unsigned int  SENINF_SCAM_IP_EN                     :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  SENINF_NCSI2_IP_EN                    :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  SENINF_CSI2_IP_EN                     :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  SENINF_CSI3_IP_EN                     :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  rsv_8                                 :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  SENINF_SRC_SEL_EXT                    :  2;		/* 16..17, 0x00030000 */
		unsigned int  rsv_18                                : 14;		/* 18..31, 0xFFFC0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CTRL_EXT */

union SENINF1_REG_ASYNC_CTRL {
	struct {	/* 0x1A040208 */
		unsigned int  SENINF_ASYNC_FIFO_RST                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  SENINF_HSYNC_MASK                     :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  SENINF_VSYNC_POL                      :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  SENINF_HSYNC_POL                      :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  rsv_4                                 : 12;		/*  4..15, 0x0000FFF0 */
		unsigned int  FIFO_PUSH_EN                          :  6;		/* 16..21, 0x003F0000 */
		unsigned int  rsv_22                                :  2;		/* 22..23, 0x00C00000 */
		unsigned int  FIFO_FLUSH_EN                         :  6;		/* 24..29, 0x3F000000 */
		unsigned int  rsv_30                                :  2;		/* 30..31, 0xC0000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_ASYNC_CTRL */

union SENINF_REG_TG1_PH_CNT {
	struct {	/* 0x1A040600 */
		unsigned int  TGCLK_SEL                             :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  CLKFL_POL                             :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  rsv_3                                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  EXT_RST                               :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  EXT_PWRDN                             :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  PAD_PCLK_INV                          :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  CAM_PCLK_INV                          :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  rsv_8                                 : 20;		/*  8..27, 0x0FFFFF00 */
		unsigned int  CLKPOL                                :  1;		/* 28..28, 0x10000000 */
		unsigned int  ADCLK_EN                              :  1;		/* 29..29, 0x20000000 */
		unsigned int  rsv_30                                :  1;		/* 30..30, 0x40000000 */
		unsigned int  PCEN                                  :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TG1_PH_CNT */

union SENINF_REG_TG1_SEN_CK {
	struct {	/* 0x1A040604 */
		unsigned int  CLKFL                                 :  6;		/*  0.. 5, 0x0000003F */
		unsigned int  rsv_6                                 :  2;		/*  6.. 7, 0x000000C0 */
		unsigned int  CLKRS                                 :  6;		/*  8..13, 0x00003F00 */
		unsigned int  rsv_14                                :  2;		/* 14..15, 0x0000C000 */
		unsigned int  CLKCNT                                :  6;		/* 16..21, 0x003F0000 */
		unsigned int  rsv_22                                : 10;		/* 22..31, 0xFFC00000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TG1_SEN_CK */

union SENINF_REG_TG1_TM_CTL {
	struct {	/* 0x1A040608 */
		unsigned int  TM_EN                                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  TM_RST                                :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  TM_FMT                                :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  rsv_3                                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  TM_PAT                                :  4;		/*  4.. 7, 0x000000F0 */
		unsigned int  TM_VSYNC                              :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  TM_DUMMYPXL                           :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  rsv_24                                :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TG1_TM_CTL */

union SENINF_REG_TG1_TM_SIZE {
	struct {	/* 0x1A04060C */
		unsigned int  TM_PXL                                : 13;		/*  0..12, 0x00001FFF */
		unsigned int  rsv_13                                :  3;		/* 13..15, 0x0000E000 */
		unsigned int  TM_LINE                               : 14;		/* 16..29, 0x3FFF0000 */
		unsigned int  rsv_30                                :  2;		/* 30..31, 0xC0000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TG1_TM_SIZE */

union SENINF_REG_TG1_TM_CLK {
	struct {	/* 0x1A040610 */
		unsigned int  TM_CLK_CNT                            :  4;		/*  0.. 3, 0x0000000F */
		unsigned int  rsv_4                                 : 12;		/*  4..15, 0x0000FFF0 */
		unsigned int  TM_CLRBAR_OFT                         : 10;		/* 16..25, 0x03FF0000 */
		unsigned int  rsv_26                                :  2;		/* 26..27, 0x0C000000 */
		unsigned int  TM_CLRBAR_IDX                         :  3;		/* 28..30, 0x70000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TG1_TM_CLK */

union SENINF_REG_TG1_TM_STP {
	struct {	/* 0x1A040614 */
		unsigned int  TG1_TM_STP                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TG1_TM_STP */

union MIPI_REG_RX_CON24_CSI0 {
	struct {	/* 0x1A040824 */
		unsigned int  CSI0_BIST_NUM                         :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  CSI0_BIST_EN                          :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  rsv_3                                 :  2;		/*  3.. 4, 0x00000018 */
		unsigned int  CSI0_BIST_FIX_PAT                     :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  CSI0_BIST_CLK_SEL                     :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  CSI0_BIST_CLK4X_SEL                   :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  CSI0_BIST_TERM_DELAY                  :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  CSI0_BIST_SETTLE_DELAY                :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  CSI0_BIST_LN0_MUX                     :  2;		/* 24..25, 0x03000000 */
		unsigned int  CSI0_BIST_LN1_MUX                     :  2;		/* 26..27, 0x0C000000 */
		unsigned int  CSI0_BIST_LN2_MUX                     :  2;		/* 28..29, 0x30000000 */
		unsigned int  CSI0_BIST_LN3_MUX                     :  2;		/* 30..31, 0xC0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON24_CSI0 */

union MIPI_REG_RX_CON28_CSI0 {
	struct {	/* 0x1A040828 */
		unsigned int  CSI0_BIST_START                       :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  CSI0_BIST_DATA_OK                     :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  CSI0_BIST_HS_FSM_OK                   :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  CSI0_BIST_LANE_FSM_OK                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  CSI0_BIST_CSI2_DATA_OK                :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  rsv_5                                 : 27;		/*  5..31, 0xFFFFFFE0 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON28_CSI0 */

union MIPI_REG_RX_CON34_CSI0 {
	struct {	/* 0x1A040834 */
		unsigned int  BIST_MODE                             :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  rsv_1                                 : 21;		/*  1..21, 0x003FFFFE */
		unsigned int  CSI0_BIST_HSDET_MUX                   :  2;		/* 22..23, 0x00C00000 */
		unsigned int  CSI0_BIST_LN4_MUX                     :  2;		/* 24..25, 0x03000000 */
		unsigned int  CSI0_BIST_LN5_MUX                     :  2;		/* 26..27, 0x0C000000 */
		unsigned int  CSI0_BIST_LN6_MUX                     :  2;		/* 28..29, 0x30000000 */
		unsigned int  CSI0_BIST_LN7_MUX                     :  2;		/* 30..31, 0xC0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON34_CSI0 */

union MIPI_REG_RX_CON38_CSI0 {
	struct {	/* 0x1A040838 */
		unsigned int  MIPI_RX_SW_CTRL_MODE                  :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  MIPI_RX_SW_CAL_MODE                   :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  MIPI_RX_HW_CAL_START                  :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  MIPI_RX_HW_CAL_OPTION                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  MIPI_RX_SW_RST                        :  5;		/*  4.. 8, 0x000001F0 */
		unsigned int  MIPI_RX_SW_CPHY_TX_MODE               :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  MIPI_RX_SW_CPHY_RX_MODE               :  1;		/* 10..10, 0x00000400 */
		unsigned int  rsv_11                                :  5;		/* 11..15, 0x0000F800 */
		unsigned int  rg_ckphase_trio0                      :  5;		/* 16..20, 0x001F0000 */
		unsigned int  rsv_21                                :  1;		/* 21..21, 0x00200000 */
		unsigned int  rg_ckphase_trio1                      :  5;		/* 22..26, 0x07C00000 */
		unsigned int  rg_ckphase_trio2                      :  5;		/* 27..31, 0xF8000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON38_CSI0 */

union MIPI_REG_RX_CON3C_CSI0 {
	struct {	/* 0x1A04083C */
		unsigned int  MIPI_RX_SW_CTRL_                      : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON3C_CSI0 */

union MIPI_REG_RX_CON7C_CSI0 {
	struct {	/* 0x1A04087C */
		unsigned int  DA_CSI0_LNRD0_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DA_CSI0_LNRD0_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DA_CSI0_LNRD0_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON7C_CSI0 */

union MIPI_REG_RX_CON80_CSI0 {
	struct {	/* 0x1A040880 */
		unsigned int  DA_CSI0_LNRD1_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DA_CSI0_LNRD1_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DA_CSI0_LNRD1_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON80_CSI0 */

union MIPI_REG_RX_CON84_CSI0 {
	struct {	/* 0x1A040884 */
		unsigned int  DA_CSI0_LNRD2_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DA_CSI0_LNRD2_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DA_CSI0_LNRD2_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON84_CSI0 */

union MIPI_REG_RX_CON88_CSI0 {
	struct {	/* 0x1A040888 */
		unsigned int  DA_CSI0_LNRD3_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DA_CSI0_LNRD3_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DA_CSI0_LNRD3_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON88_CSI0 */

union MIPI_REG_RX_CON8C_CSI0 {
	struct {	/* 0x1A04088C */
		unsigned int  RG_CSI0_LNRD0_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0_LNRD0_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0_LNRD0_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON8C_CSI0 */

union MIPI_REG_RX_CON90_CSI0 {
	struct {	/* 0x1A040890 */
		unsigned int  RG_CSI0_LNRD1_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0_LNRD1_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0_LNRD1_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON90_CSI0 */

union MIPI_REG_RX_CON94_CSI0 {
	struct {	/* 0x1A040894 */
		unsigned int  RG_CSI0_LNRD2_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0_LNRD2_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0_LNRD2_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON94_CSI0 */

union MIPI_REG_RX_CON98_CSI0 {
	struct {	/* 0x1A040898 */
		unsigned int  RG_CSI0_LNRD3_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0_LNRD3_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0_LNRD3_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON98_CSI0 */

union MIPI_REG_RX_CONA0_CSI0 {
	struct {	/* 0x1A0408A0 */
		unsigned int  RG_CSI0_LNRC_HSRX_DELAY_EN            :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0_LNRC_HSRX_DELAY_APPLY         :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0_LNRC_HSRX_DELAY_CODE          :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONA0_CSI0 */

union MIPI_REG_RX_CONB0_CSI0 {
	struct {	/* 0x1A0408B0 */
		unsigned int  Delay_APPLY_MODE                      :  4;		/*  0.. 3, 0x0000000F */
		unsigned int  rsv_4                                 :  3;		/*  4.. 6, 0x00000070 */
		unsigned int  DESKEW_SW_RST                         :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  DESKEW_TRIGGER_MODE                   :  3;		/*  8..10, 0x00000700 */
		unsigned int  rsv_11                                :  1;		/* 11..11, 0x00000800 */
		unsigned int  DESKEW_ACC_MODE                       :  4;		/* 12..15, 0x0000F000 */
		unsigned int  DESKEW_CSI2_RST_ENABLE                :  1;		/* 16..16, 0x00010000 */
		unsigned int  rsv_17                                : 13;		/* 17..29, 0x3FFE0000 */
		unsigned int  DESKEW_IP_SEL                         :  1;		/* 30..30, 0x40000000 */
		unsigned int  DESKEW_ENABLE                         :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONB0_CSI0 */

union MIPI_REG_RX_CONB4_CSI0 {
	struct {	/* 0x1A0408B4 */
		unsigned int  SYNC_CODE_MASK                        : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  EXPECTED_SYNC_CODE                    : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONB4_CSI0 */

union MIPI_REG_RX_CONB8_CSI0 {
	struct {	/* 0x1A0408B8 */
		unsigned int  DESKEW_SETUP_TIME                     :  4;		/*  0.. 3, 0x0000000F */
		unsigned int  rsv_4                                 :  4;		/*  4.. 7, 0x000000F0 */
		unsigned int  DESKEW_HOLD_TIME                      :  4;		/*  8..11, 0x00000F00 */
		unsigned int  rsv_12                                :  4;		/* 12..15, 0x0000F000 */
		unsigned int  DESKEW_TIME_OUT                       :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  DESKEW_TIME_OUT_EN                    :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  7;		/* 25..31, 0xFE000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONB8_CSI0 */

union MIPI_REG_RX_CONBC_CSI0 {
	struct {	/* 0x1A0408BC */
		unsigned int  DESKEW_DETECTION_MODE                 :  4;		/*  0.. 3, 0x0000000F */
		unsigned int  rsv_4                                 :  4;		/*  4.. 7, 0x000000F0 */
		unsigned int  DESKEW_DETECTION_CNT                  :  7;		/*  8..14, 0x00007F00 */
		unsigned int  rsv_15                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  DESKEW_DELAY_APPLY_MODE               :  4;		/* 16..19, 0x000F0000 */
		unsigned int  rsv_20                                :  4;		/* 20..23, 0x00F00000 */
		unsigned int  DESKEW_LANE_NUMBER                    :  2;		/* 24..25, 0x03000000 */
		unsigned int  rsv_26                                :  6;		/* 26..31, 0xFC000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONBC_CSI0 */

union MIPI_REG_RX_CONC0_CSI0 {
	struct {	/* 0x1A0408C0 */
		unsigned int  DESKEW_INTERRUPT_ENABLE               : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  rsv_16                                : 15;		/* 16..30, 0x7FFF0000 */
		unsigned int  DESKEW_INTERRUPT_W1C_EN               :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONC0_CSI0 */

union MIPI_REG_RX_CONC4_CSI0 {
	struct {	/* 0x1A0408C4 */
		unsigned int  DESKEW_INTERRUPT_STATUS               : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONC4_CSI0 */

union MIPI_REG_RX_CONC8_CSI0 {
	struct {	/* 0x1A0408C8 */
		unsigned int  DESKEW_DEBUG_MUX_SELECT               :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONC8_CSI0 */

union MIPI_REG_RX_CONCC_CSI0 {
	struct {	/* 0x1A0408CC */
		unsigned int  DESKEW_DEBUG_OUTPUTS                  : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONCC_CSI0 */

union MIPI_REG_RX_COND0_CSI0 {
	struct {	/* 0x1A0408D0 */
		unsigned int  DESKEW_DELAY_LENGTH                   :  6;		/*  0.. 5, 0x0000003F */
		unsigned int  rsv_6                                 : 26;		/*  6..31, 0xFFFFFFC0 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_COND0_CSI0 */

union SENINF1_REG_CSI2_CTL {
	struct {	/* 0x1A040A00 */
		unsigned int  DATA_LANE0_EN                         :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DATA_LANE1_EN                         :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DATA_LANE2_EN                         :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  DATA_LANE3_EN                         :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  CLOCK_LANE_EN                         :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  ECC_EN                                :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  CRC_EN                                :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  HSRX_DET_EN                           :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  HS_PRPR_EN                            :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  HS_END_EN                             :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  rsv_10                                :  2;		/* 10..11, 0x00000C00 */
		unsigned int  GENERIC_LONG_PACKET_EN                :  1;		/* 12..12, 0x00001000 */
		unsigned int  IMAGE_PACKET_EN                       :  1;		/* 13..13, 0x00002000 */
		unsigned int  BYTE2PIXEL_EN                         :  1;		/* 14..14, 0x00004000 */
		unsigned int  VS_TYPE                               :  1;		/* 15..15, 0x00008000 */
		unsigned int  ED_SEL                                :  1;		/* 16..16, 0x00010000 */
		unsigned int  rsv_17                                :  1;		/* 17..17, 0x00020000 */
		unsigned int  FLUSH_MODE                            :  2;		/* 18..19, 0x000C0000 */
		unsigned int  rsv_20                                :  5;		/* 20..24, 0x01F00000 */
		unsigned int  HS_TRAIL_EN                           :  1;		/* 25..25, 0x02000000 */
		unsigned int  rsv_26                                :  1;		/* 26..26, 0x04000000 */
		unsigned int  CLOCK_HS_OPTION                       :  1;		/* 27..27, 0x08000000 */
		unsigned int  VS_OUT_CYCLE_NUMBER                   :  2;		/* 28..29, 0x30000000 */
		unsigned int  rsv_30                                :  2;		/* 30..31, 0xC0000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_CTL */

union SENINF1_REG_CSI2_LNRC_TIMING {
	struct {	/* 0x1A040A04 */
		unsigned int  CLOCK_TERM_PARAMETER                  :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  CLOCK_SETTLE_PARAMETER                :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_LNRC_TIMING */

union SENINF1_REG_CSI2_LNRD_TIMING {
	struct {	/* 0x1A040A08 */
		unsigned int  DATA_TERM_PARAMETER                   :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  DATA_SETTLE_PARAMETER                 :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_LNRD_TIMING */

union SENINF1_REG_CSI2_DPCM {
	struct {	/* 0x1A040A0C */
		unsigned int  DPCM_MODE                             :  4;		/*  0.. 3, 0x0000000F */
		unsigned int  rsv_4                                 :  3;		/*  4.. 6, 0x00000070 */
		unsigned int  DI_30_DPCM_EN                         :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  DI_31_DPCM_EN                         :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  DI_32_DPCM_EN                         :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  DI_33_DPCM_EN                         :  1;		/* 10..10, 0x00000400 */
		unsigned int  DI_34_DPCM_EN                         :  1;		/* 11..11, 0x00000800 */
		unsigned int  DI_35_DPCM_EN                         :  1;		/* 12..12, 0x00001000 */
		unsigned int  DI_36_DPCM_EN                         :  1;		/* 13..13, 0x00002000 */
		unsigned int  DI_37_DPCM_EN                         :  1;		/* 14..14, 0x00004000 */
		unsigned int  DI_2A_DPCM_EN                         :  1;		/* 15..15, 0x00008000 */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_DPCM */

union SENINF1_REG_CSI2_INT_EN {
	struct {	/* 0x1A040A10 */
		unsigned int  ERR_FRAME_SYNC                        :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  ERR_ID                                :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  ERR_ECC_NO_ERROR                      :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  ERR_ECC_CORRECTED                     :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  ERR_ECC_DOUBLE                        :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  ERR_CRC                               :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  ERR_CRC_NO_ERROR                      :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  ERR_MULTI_LANE_SYNC                   :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD0                 :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD1                 :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD2                 :  1;		/* 10..10, 0x00000400 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD3                 :  1;		/* 11..11, 0x00000800 */
		unsigned int  FS                                    :  1;		/* 12..12, 0x00001000 */
		unsigned int  LS                                    :  1;		/* 13..13, 0x00002000 */
		unsigned int  GS                                    :  1;		/* 14..14, 0x00004000 */
		unsigned int  FE                                    :  1;		/* 15..15, 0x00008000 */
		unsigned int  ERR_FRAME_SYNC_S0                     :  1;		/* 16..16, 0x00010000 */
		unsigned int  ERR_FRAME_SYNC_S1                     :  1;		/* 17..17, 0x00020000 */
		unsigned int  ERR_FRAME_SYNC_S2                     :  1;		/* 18..18, 0x00040000 */
		unsigned int  ERR_FRAME_SYNC_S3                     :  1;		/* 19..19, 0x00080000 */
		unsigned int  ERR_FRAME_SYNC_S4                     :  1;		/* 20..20, 0x00100000 */
		unsigned int  ERR_FRAME_SYNC_S5                     :  1;		/* 21..21, 0x00200000 */
		unsigned int  ERR_LANE_RESYNC                       :  1;		/* 22..22, 0x00400000 */
		unsigned int  ERR_FRAME_SYNC_S6                     :  1;		/* 23..23, 0x00800000 */
		unsigned int  ERR_FRAME_SYNC_S7                     :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  1;		/* 25..25, 0x02000000 */
		unsigned int  TRIO0_ESCAPE_CODE_DETECT              :  1;		/* 26..26, 0x04000000 */
		unsigned int  TRIO1_ESCAPE_CODE_DETECT              :  1;		/* 27..27, 0x08000000 */
		unsigned int  TRIO2_ESCAPE_CODE_DETECT              :  1;		/* 28..28, 0x10000000 */
		unsigned int  TRIO3_ESCAPE_CODE_DETECT              :  1;		/* 29..29, 0x20000000 */
		unsigned int  MERGE_FIFO_AF                         :  1;		/* 30..30, 0x40000000 */
		unsigned int  INT_WCLR_EN                           :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_INT_EN */

union SENINF1_REG_CSI2_INT_STATUS {
	struct {	/* 0x1A040A14 */
		unsigned int  ERR_FRAME_SYNC_STA                    :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  ERR_ID_STA                            :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  ERR_ECC_NO_ERROR_STA                  :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  ERR_ECC_CORRECTED_STA                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  ERR_ECC_DOUBLE_STA                    :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  ERR_CRC_STA                           :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  rsv_6                                 :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  ERR_MULTI_LANE_SYNC_STA               :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD0_STA             :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD1_STA             :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD2_STA             :  1;		/* 10..10, 0x00000400 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD3_STA             :  1;		/* 11..11, 0x00000800 */
		unsigned int  FS_STA                                :  1;		/* 12..12, 0x00001000 */
		unsigned int  LS_STA                                :  1;		/* 13..13, 0x00002000 */
		unsigned int  GS_STA                                :  1;		/* 14..14, 0x00004000 */
		unsigned int  FE_STA                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  ERR_FRAME_SYNC_S0_STA                 :  1;		/* 16..16, 0x00010000 */
		unsigned int  ERR_FRAME_SYNC_S1_STA                 :  1;		/* 17..17, 0x00020000 */
		unsigned int  ERR_FRAME_SYNC_S2_STA                 :  1;		/* 18..18, 0x00040000 */
		unsigned int  ERR_FRAME_SYNC_S3_STA                 :  1;		/* 19..19, 0x00080000 */
		unsigned int  ERR_FRAME_SYNC_S4_STA                 :  1;		/* 20..20, 0x00100000 */
		unsigned int  ERR_FRAME_SYNC_S5_STA                 :  1;		/* 21..21, 0x00200000 */
		unsigned int  ERR_LANE_RESYNC_STA                   :  1;		/* 22..22, 0x00400000 */
		unsigned int  ERR_FRAME_SYNC_S6_STA                 :  1;		/* 23..23, 0x00800000 */
		unsigned int  ERR_FRAME_SYNC_S7_STA                 :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  1;		/* 25..25, 0x02000000 */
		unsigned int  TRIO0_ESCAPE_CODE_DETECT_STA          :  1;		/* 26..26, 0x04000000 */
		unsigned int  TRIO1_ESCAPE_CODE_DETECT_STA          :  1;		/* 27..27, 0x08000000 */
		unsigned int  TRIO2_ESCAPE_CODE_DETECT_STA          :  1;		/* 28..28, 0x10000000 */
		unsigned int  TRIO3_ESCAPE_CODE_DETECT_STA          :  1;		/* 29..29, 0x20000000 */
		unsigned int  MERGE_FIFO_AF                         :  1;		/* 30..30, 0x40000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_INT_STATUS */

union SENINF1_REG_CSI2_DGB_SEL {
	struct {	/* 0x1A040A18 */
		unsigned int  DEBUG_SEL                             :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  rsv_8                                 : 23;		/*  8..30, 0x7FFFFF00 */
		unsigned int  DEBUG_EN                              :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_DGB_SEL */

union SENINF1_REG_CSI2_DBG_PORT {
	struct {	/* 0x1A040A1C */
		unsigned int  CTL_DBG_PORT                          : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_DBG_PORT */

union SENINF1_REG_CSI2_SPARE0 {
	struct {	/* 0x1A040A20 */
		unsigned int  SPARE0                                : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_SPARE0 */

union SENINF1_REG_CSI2_SPARE1 {
	struct {	/* 0x1A040A24 */
		unsigned int  SPARE1                                : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_SPARE1 */

union SENINF1_REG_CSI2_LNRC_FSM {
	struct {	/* 0x1A040A28 */
		unsigned int  LNRC_RX_FSM                           :  6;		/*  0.. 5, 0x0000003F */
		unsigned int  rsv_6                                 : 26;		/*  6..31, 0xFFFFFFC0 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_LNRC_FSM */

union SENINF1_REG_CSI2_LNRD_FSM {
	struct {	/* 0x1A040A2C */
		unsigned int  LNRD0_RX_FSM                          :  7;		/*  0.. 6, 0x0000007F */
		unsigned int  rsv_7                                 :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  LNRD1_RX_FSM                          :  7;		/*  8..14, 0x00007F00 */
		unsigned int  rsv_15                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  LNRD2_RX_FSM                          :  7;		/* 16..22, 0x007F0000 */
		unsigned int  rsv_23                                :  1;		/* 23..23, 0x00800000 */
		unsigned int  LNRD3_RX_FSM                          :  7;		/* 24..30, 0x7F000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_LNRD_FSM */

union SENINF1_REG_CSI2_FRAME_LINE_NUM {
	struct {	/* 0x1A040A30 */
		unsigned int  FRAME_NUM                             : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  LINE_NUM                              : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_FRAME_LINE_NUM */

union SENINF1_REG_CSI2_GENERIC_SHORT {
	struct {	/* 0x1A040A34 */
		unsigned int  GENERIC_SHORT_PACKET_DT               :  6;		/*  0.. 5, 0x0000003F */
		unsigned int  rsv_6                                 : 10;		/*  6..15, 0x0000FFC0 */
		unsigned int  GENERIC_SHORT_PACKET_DATA             : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_GENERIC_SHORT */

union SENINF1_REG_CSI2_HSRX_DBG {
	struct {	/* 0x1A040A38 */
		unsigned int  DATA_LANE0_HSRX_EN                    :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DATA_LANE1_HSRX_EN                    :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DATA_LANE2_HSRX_EN                    :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  DATA_LANE3_HSRX_EN                    :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  CLOCK_LANE_HSRX_EN                    :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  rsv_5                                 : 27;		/*  5..31, 0xFFFFFFE0 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_HSRX_DBG */

union SENINF1_REG_CSI2_DI {
	struct {	/* 0x1A040A3C */
		unsigned int  VC0                                   :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  DT0                                   :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  VC1                                   :  2;		/*  8.. 9, 0x00000300 */
		unsigned int  DT1                                   :  6;		/* 10..15, 0x0000FC00 */
		unsigned int  VC2                                   :  2;		/* 16..17, 0x00030000 */
		unsigned int  DT2                                   :  6;		/* 18..23, 0x00FC0000 */
		unsigned int  VC3                                   :  2;		/* 24..25, 0x03000000 */
		unsigned int  DT3                                   :  6;		/* 26..31, 0xFC000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_DI */

union SENINF1_REG_CSI2_HS_TRAIL {
	struct {	/* 0x1A040A40 */
		unsigned int  HS_TRAIL_PARAMETER                    :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_HS_TRAIL */

union SENINF1_REG_CSI2_DI_CTRL {
	struct {	/* 0x1A040A44 */
		unsigned int  VC0_INTERLEAVING                      :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DT0_INTERLEAVING                      :  2;		/*  1.. 2, 0x00000006 */
		unsigned int  rsv_3                                 :  5;		/*  3.. 7, 0x000000F8 */
		unsigned int  VC1_INTERLEAVING                      :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  DT1_INTERLEAVING                      :  2;		/*  9..10, 0x00000600 */
		unsigned int  rsv_11                                :  5;		/* 11..15, 0x0000F800 */
		unsigned int  VC2_INTERLEAVING                      :  1;		/* 16..16, 0x00010000 */
		unsigned int  DT2_INTERLEAVING                      :  2;		/* 17..18, 0x00060000 */
		unsigned int  rsv_19                                :  5;		/* 19..23, 0x00F80000 */
		unsigned int  VC3_INTERLEAVING                      :  1;		/* 24..24, 0x01000000 */
		unsigned int  DT3_INTERLEAVING                      :  2;		/* 25..26, 0x06000000 */
		unsigned int  rsv_27                                :  5;		/* 27..31, 0xF8000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_DI_CTRL */

union SENINF1_REG_CSI2_DETECT_CON1 {
	struct {	/* 0x1A040A4C */
		unsigned int  DETECT_SYNC_DISABLE                   :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DETECT_SYNC_MASK                      :  7;		/*  1.. 7, 0x000000FE */
		unsigned int  SYNC_WORD                             : 21;		/*  8..28, 0x1FFFFF00 */
		unsigned int  rsv_29                                :  3;		/* 29..31, 0xE0000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_DETECT_CON1 */

union SENINF1_REG_CSI2_DETECT_CON2 {
	struct {	/* 0x1A040A50 */
		unsigned int  DETECT_ESCAPE_DISABLE                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DETECT_ESCAPE_MASK                    :  7;		/*  1.. 7, 0x000000FE */
		unsigned int  ESCAPE_WORD                           : 21;		/*  8..28, 0x1FFFFF00 */
		unsigned int  rsv_29                                :  3;		/* 29..31, 0xE0000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_DETECT_CON2 */

union SENINF1_REG_CSI2_DETECT_CON3 {
	struct {	/* 0x1A040A54 */
		unsigned int  DETECT_POST_DISABLE                   :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DETECT_POST_MASK                      :  7;		/*  1.. 7, 0x000000FE */
		unsigned int  POST_WORD                             : 21;		/*  8..28, 0x1FFFFF00 */
		unsigned int  rsv_29                                :  3;		/* 29..31, 0xE0000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_DETECT_CON3 */

union SENINF1_REG_CSI2_RLR0_CON0 {
	struct {	/* 0x1A040A58 */
		unsigned int  RLR0_PRBS_PATTERN_SEL                 :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  RLR0_PRBS_SEED_0                      :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  RLR0_PRBS_SEED_1                      :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  RLR0_PRBS_SEED_2                      :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_RLR0_CON0 */

union SENINF1_REG_CSI2_RLR1_CON0 {
	struct {	/* 0x1A040A5C */
		unsigned int  RLR1_PRBS_PATTERN_SEL                 :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  RLR1_PRBS_SEED_0                      :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  RLR1_PRBS_SEED_1                      :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  RLR1_PRBS_SEED_2                      :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_RLR1_CON0 */

union SENINF1_REG_CSI2_RLR2_CON0 {
	struct {	/* 0x1A040A60 */
		unsigned int  RLR2_PRBS_PATTERN_SEL                 :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  RLR2_PRBS_SEED_0                      :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  RLR2_PRBS_SEED_1                      :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  RLR2_PRBS_SEED_2                      :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_RLR2_CON0 */

union SENINF1_REG_CSI2_RLR_CON0 {
	struct {	/* 0x1A040A64 */
		unsigned int  RLRN_PRBS_PATTERN_SEL                 :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  RLRN_PRBS_SEED_0                      :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  RLRN_PRBS_SEED_1                      :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  RLRN_PRBS_SEED_2                      :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_RLR_CON0 */

union SENINF1_REG_CSI2_MUX_CON {
	struct {	/* 0x1A040A68 */
		unsigned int  DPHY_RX_EXTERNAL_EN                   :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  CPHY_TX_EXTERNAL_EN                   :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  CPHY_RX_EXTERNAL_EN                   :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RLR_PATTERN_DELAY_EN                  :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  POST_PACKET_IGNORE_EN                 :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  rsv_5                                 : 27;		/*  5..31, 0xFFFFFFE0 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_MUX_CON */

union SENINF1_REG_CSI2_DETECT_DBG0 {
	struct {	/* 0x1A040A6C */
		unsigned int  DETECT_SYNC_LANE0_ST                  :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DETECT_ESCAPE_LANE0_ST                :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DETECT_POST_LANE0_ST                  :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  POSITION_SYNC_LANE0_ST                :  4;		/*  3.. 6, 0x00000078 */
		unsigned int  POSITION_ESCAPE_LANE0_ST              :  4;		/*  7..10, 0x00000780 */
		unsigned int  rsv_11                                :  1;		/* 11..11, 0x00000800 */
		unsigned int  DETECT_SYNC_LANE1_ST                  :  1;		/* 12..12, 0x00001000 */
		unsigned int  DETECT_ESCAPE_LANE1_ST                :  1;		/* 13..13, 0x00002000 */
		unsigned int  DETECT_POST_LANE1_ST                  :  1;		/* 14..14, 0x00004000 */
		unsigned int  POSITION_SYNC_LANE1_ST                :  4;		/* 15..18, 0x00078000 */
		unsigned int  POSITION_ESCAPE_LANE1_ST              :  4;		/* 19..22, 0x00780000 */
		unsigned int  rsv_23                                :  1;		/* 23..23, 0x00800000 */
		unsigned int  DETECT_SYNC_LANE2_ST                  :  1;		/* 24..24, 0x01000000 */
		unsigned int  DETECT_ESCAPE_LANE2_ST                :  1;		/* 25..25, 0x02000000 */
		unsigned int  DETECT_POST_LANE2_ST                  :  1;		/* 26..26, 0x04000000 */
		unsigned int  POSITION_SYNC_LANE2_ST                :  4;		/* 27..30, 0x78000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_DETECT_DBG0 */

union SENINF1_REG_CSI2_DETECT_DBG1 {
	struct {	/* 0x1A040A70 */
		unsigned int  POSITION_ESCAPE_LANE2_ST              :  4;		/*  0.. 3, 0x0000000F */
		unsigned int  rsv_4                                 : 28;		/*  4..31, 0xFFFFFFF0 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_DETECT_DBG1 */

union SENINF1_REG_CSI2_RESYNC_MERGE_CTL {
	struct {	/* 0x1A040A74 */
		unsigned int  CPHY_LANE_RESYNC_CNT                  :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  rsv_3                                 :  5;		/*  3.. 7, 0x000000F8 */
		unsigned int  LANE_RESYNC_FLUSH_EN                  :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  LANE_RESYNC_DATAOUT_OPTION            :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  BYPASS_LANE_RESYNC                    :  1;		/* 10..10, 0x00000400 */
		unsigned int  CDPHY_SEL                             :  1;		/* 11..11, 0x00000800 */
		unsigned int  rsv_12                                : 20;		/* 12..31, 0xFFFFF000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_RESYNC_MERGE_CTL */

union SENINF1_REG_CSI2_CTRL_TRIO_MUX {
	struct {	/* 0x1A040A78 */
		unsigned int  TRIO0_MUX                             :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  TRIO1_MUX                             :  3;		/*  3.. 5, 0x00000038 */
		unsigned int  TRIO2_MUX                             :  3;		/*  6.. 8, 0x000001C0 */
		unsigned int  TRIO3_MUX                             :  3;		/*  9..11, 0x00000E00 */
		unsigned int  rsv_12                                : 20;		/* 12..31, 0xFFFFF000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_CTRL_TRIO_MUX */

union SENINF1_REG_CSI2_CTRL_TRIO_CON {
	struct {	/* 0x1A040A7C */
		unsigned int  TRIO0_LPRX_EN                         :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  TRIO0_HSRX_EN                         :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  TRIO1_LPRX_EN                         :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  TRIO1_HSRX_EN                         :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  TRIO2_LPRX_EN                         :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  TRIO2_HSRX_EN                         :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  TRIO3_LPRX_EN                         :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  TRIO3_HSRX_EN                         :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_CTRL_TRIO_CON */

union SENINF1_REG_FIX_ADDR_CPHY0_DBG {
	struct {	/* 0x1A040A80 */
		unsigned int  rsv_0                                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_COUNT_CPHY0                     :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  WORD_COUNT_OVER_FLOAT_CPHY0           :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  7;		/* 25..31, 0xFE000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_FIX_ADDR_CPHY0_DBG */

union SENINF1_REG_FIX_ADDR_CPHY1_DBG {
	struct {	/* 0x1A040A84 */
		unsigned int  rsv_0                                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_COUNT_CPHY1                     :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  WORD_COUNT_OVER_FLOAT_CPHY1           :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  7;		/* 25..31, 0xFE000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_FIX_ADDR_CPHY1_DBG */

union SENINF1_REG_FIX_ADDR_CPHY2_DBG {
	struct {	/* 0x1A040A88 */
		unsigned int  rsv_0                                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_COUNT_CPHY2                     :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  WORD_COUNT_OVER_FLOAT_CPHY2           :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  7;		/* 25..31, 0xFE000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_FIX_ADDR_CPHY2_DBG */

union SENINF1_REG_FIX_ADDR_DBG {
	struct {	/* 0x1A040A8C */
		unsigned int  rsv_0                                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_COUNT                           :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  WORD_COUNT_OVER_FLOAT                 :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  7;		/* 25..31, 0xFE000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_FIX_ADDR_DBG */

union SENINF1_REG_WIRE_STATE_DECODE_CPHY0_DBG0 {
	struct {	/* 0x1A040A90 */
		unsigned int  SYMBOL_STREAM0_CPHY0                  : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_WIRE_STATE_DECODE_CPHY0_DBG0 */

union SENINF1_REG_WIRE_STATE_DECODE_CPHY0_DBG1 {
	struct {	/* 0x1A040A94 */
		unsigned int  SYMBOL_STREAM1_CPHY0                  : 10;		/*  0.. 9, 0x000003FF */
		unsigned int  SYMBOL_STREAM_VALID_CPHY0             :  1;		/* 10..10, 0x00000400 */
		unsigned int  rsv_11                                : 21;		/* 11..31, 0xFFFFF800 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_WIRE_STATE_DECODE_CPHY0_DBG1 */

union SENINF1_REG_WIRE_STATE_DECODE_CPHY1_DBG0 {
	struct {	/* 0x1A040A98 */
		unsigned int  SYMBOL_STREAM0_CPHY1                  : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_WIRE_STATE_DECODE_CPHY1_DBG0 */

union SENINF1_REG_WIRE_STATE_DECODE_CPHY1_DBG1 {
	struct {	/* 0x1A040A9C */
		unsigned int  SYMBOL_STREAM1_CPHY1                  : 10;		/*  0.. 9, 0x000003FF */
		unsigned int  SYMBOL_STREAM_VALID_CPHY1             :  1;		/* 10..10, 0x00000400 */
		unsigned int  rsv_11                                : 21;		/* 11..31, 0xFFFFF800 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_WIRE_STATE_DECODE_CPHY1_DBG1 */

union SENINF1_REG_WIRE_STATE_DECODE_CPHY2_DBG0 {
	struct {	/* 0x1A040AA0 */
		unsigned int  SYMBOL_STREAM0_CPHY2                  : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_WIRE_STATE_DECODE_CPHY2_DBG0 */

union SENINF1_REG_WIRE_STATE_DECODE_CPHY2_DBG1 {
	struct {	/* 0x1A040AA4 */
		unsigned int  SYMBOL_STREAM1_CPHY2                  : 10;		/*  0.. 9, 0x000003FF */
		unsigned int  SYMBOL_STREAM_VALID_CPHY2             :  1;		/* 10..10, 0x00000400 */
		unsigned int  rsv_11                                : 21;		/* 11..31, 0xFFFFF800 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_WIRE_STATE_DECODE_CPHY2_DBG1 */

union SENINF1_REG_SYNC_RESYNC_CTL {
	struct {	/* 0x1A040AA8 */
		unsigned int  SYNC_DETECTION_SEL                    :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  FLUSH_VALID                           :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  rsv_4                                 : 28;		/*  4..31, 0xFFFFFFF0 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_SYNC_RESYNC_CTL */

union SENINF1_REG_POST_DETECT_CTL {
	struct {	/* 0x1A040AAC */
		unsigned int  POST_DETECT_DISABLE                   :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  POST_EN                               :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  rsv_2                                 : 30;		/*  2..31, 0xFFFFFFFC */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_POST_DETECT_CTL */

union SENINF1_REG_WIRE_STATE_DECODE_CONFIG {
	struct {	/* 0x1A040AB0 */
		unsigned int  INIT_STATE_DECODE                     :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  rsv_3                                 : 29;		/*  3..31, 0xFFFFFFF8 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_WIRE_STATE_DECODE_CONFIG */

union SENINF1_REG_CSI2_CPHY_LNRD_FSM {
	struct {	/* 0x1A040AB4 */
		unsigned int  rsv_0                                 :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  TRIO0_RX_FSM                          :  7;		/*  8..14, 0x00007F00 */
		unsigned int  rsv_15                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  TRIO1_RX_FSM                          :  7;		/* 16..22, 0x007F0000 */
		unsigned int  rsv_23                                :  1;		/* 23..23, 0x00800000 */
		unsigned int  TRIO2_RX_FSM                          :  7;		/* 24..30, 0x7F000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_CPHY_LNRD_FSM */

union SENINF1_REG_FIX_ADDR_CPHY0_DBG0 {
	struct {	/* 0x1A040AB8 */
		unsigned int  WORD_COUNT_CPHY0_DBG0                 : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_FIX_ADDR_CPHY0_DBG0 */

union SENINF1_REG_FIX_ADDR_CPHY0_DBG1 {
	struct {	/* 0x1A040ABC */
		unsigned int  WORD_COUNT_CPHY0_DBG1                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_RECORD_CPHY0_DBG0               : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_FIX_ADDR_CPHY0_DBG1 */

union SENINF1_REG_FIX_ADDR_CPHY0_DBG2 {
	struct {	/* 0x1A040AC0 */
		unsigned int  ERROR_RECORD_CPHY0_DBG1               : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_FIX_ADDR_CPHY0_DBG2 */

union SENINF1_REG_FIX_ADDR_CPHY1_DBG0 {
	struct {	/* 0x1A040AC4 */
		unsigned int  WORD_COUNT_CPHY1_DBG0                 : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_FIX_ADDR_CPHY1_DBG0 */

union SENINF1_REG_FIX_ADDR_CPHY1_DBG1 {
	struct {	/* 0x1A040AC8 */
		unsigned int  WORD_COUNT_CPHY1_DBG1                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_RECORD_CPHY1_DBG0               : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_FIX_ADDR_CPHY1_DBG1 */

union SENINF1_REG_FIX_ADDR_CPHY1_DBG2 {
	struct {	/* 0x1A040ACC */
		unsigned int  ERROR_RECORD_CPHY1_DBG1               : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_FIX_ADDR_CPHY1_DBG2 */

union SENINF1_REG_FIX_ADDR_CPHY2_DBG0 {
	struct {	/* 0x1A040AD0 */
		unsigned int  WORD_COUNT_CPHY2_DBG0                 : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_FIX_ADDR_CPHY2_DBG0 */

union SENINF1_REG_FIX_ADDR_CPHY2_DBG1 {
	struct {	/* 0x1A040AD4 */
		unsigned int  WORD_COUNT_CPHY2_DBG1                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_RECORD_CPHY2_DBG0               : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_FIX_ADDR_CPHY2_DBG1 */

union SENINF1_REG_FIX_ADDR_CPHY2_DBG2 {
	struct {	/* 0x1A040AD8 */
		unsigned int  ERROR_RECORD_CPHY2_DBG1               : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_FIX_ADDR_CPHY2_DBG2 */

union SENINF1_REG_FIX_ADDR_DBG0 {
	struct {	/* 0x1A040ADC */
		unsigned int  WORD_COUNT_DBG0                       : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_FIX_ADDR_DBG0 */

union SENINF1_REG_FIX_ADDR_DBG1 {
	struct {	/* 0x1A040AE0 */
		unsigned int  WORD_COUNT_DBG1                       : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_RECORD_DBG0                     : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_FIX_ADDR_DBG1 */

union SENINF1_REG_FIX_ADDR_DBG2 {
	struct {	/* 0x1A040AE4 */
		unsigned int  ERROR_RECORD_DBG1                     : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_FIX_ADDR_DBG2 */

union SENINF1_REG_CSI2_MODE {
	struct {	/* 0x1A040AE8 */
		unsigned int  csr_csi2_mode                         :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  csr_csi2_header_len                   :  3;		/*  8..10, 0x00000700 */
		unsigned int  rsv_11                                :  5;		/* 11..15, 0x0000F800 */
		unsigned int  csr_cphy_di_pos                       :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  csr_cphy_wc_pos                       :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_MODE */


union SENINF1_REG_CSI2_DI_EXT {
	struct {	/* 0x1A040AF0 */
		unsigned int  VC4                                   :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  DT4                                   :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  VC5                                   :  2;		/*  8.. 9, 0x00000300 */
		unsigned int  DT5                                   :  6;		/* 10..15, 0x0000FC00 */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_DI_EXT */

union SENINF1_REG_CSI2_DI_CTRL_EXT {
	struct {	/* 0x1A040AF4 */
		unsigned int  VC4_INTERLEAVING                      :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DT4_INTERLEAVING                      :  2;		/*  1.. 2, 0x00000006 */
		unsigned int  rsv_3                                 :  5;		/*  3.. 7, 0x000000F8 */
		unsigned int  VC5_INTERLEAVING                      :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  DT5_INTERLEAVING                      :  2;		/*  9..10, 0x00000600 */
		unsigned int  rsv_11                                : 21;		/* 11..31, 0xFFFFF800 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_DI_CTRL_EXT */

union SENINF1_REG_CSI2_CPHY_LOOPBACK {
	struct {	/* 0x1A040AF8 */
		unsigned int  TRIGGER_SYNC_INIT                     :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RELEASE_SYNC_INIT                     :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  rsv_2                                 : 30;		/*  2..31, 0xFFFFFFFC */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_CPHY_LOOPBACK */

union SENINF1_REG_CSI2_PROGSEQ_0 {
	struct {	/* 0x1A040B00 */
		unsigned int  PROGSEQ_S0                            :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  rsv_3                                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  PROGSEQ_S1                            :  3;		/*  4.. 6, 0x00000070 */
		unsigned int  rsv_7                                 :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  PROGSEQ_S2                            :  3;		/*  8..10, 0x00000700 */
		unsigned int  rsv_11                                :  1;		/* 11..11, 0x00000800 */
		unsigned int  PROGSEQ_S3                            :  3;		/* 12..14, 0x00007000 */
		unsigned int  rsv_15                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  PROGSEQ_S4                            :  3;		/* 16..18, 0x00070000 */
		unsigned int  rsv_19                                :  1;		/* 19..19, 0x00080000 */
		unsigned int  PROGSEQ_S5                            :  3;		/* 20..22, 0x00700000 */
		unsigned int  rsv_23                                :  1;		/* 23..23, 0x00800000 */
		unsigned int  PROGSEQ_S6                            :  3;		/* 24..26, 0x07000000 */
		unsigned int  rsv_27                                :  1;		/* 27..27, 0x08000000 */
		unsigned int  PROGSEQ_S7                            :  3;		/* 28..30, 0x70000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_PROGSEQ_0 */

union SENINF1_REG_CSI2_PROGSEQ_1 {
	struct {	/* 0x1A040B04 */
		unsigned int  PROGSEQ_S8                            :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  rsv_3                                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  PROGSEQ_S9                            :  3;		/*  4.. 6, 0x00000070 */
		unsigned int  rsv_7                                 :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  PROGSEQ_S10                           :  3;		/*  8..10, 0x00000700 */
		unsigned int  rsv_11                                :  1;		/* 11..11, 0x00000800 */
		unsigned int  PROGSEQ_S11                           :  3;		/* 12..14, 0x00007000 */
		unsigned int  rsv_15                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  PROGSEQ_S12                           :  3;		/* 16..18, 0x00070000 */
		unsigned int  rsv_19                                :  1;		/* 19..19, 0x00080000 */
		unsigned int  PROGSEQ_S13                           :  3;		/* 20..22, 0x00700000 */
		unsigned int  rsv_23                                :  9;		/* 23..31, 0xFF800000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_PROGSEQ_1 */

union SENINF1_REG_CSI2_INT_EN_EXT {
	struct {	/* 0x1A040B10 */
		unsigned int  rsv_0                                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DPHY0_RESYNC_FIFO_OVERFLOW            :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DPHY1_RESYNC_FIFO_OVERFLOW            :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  DPHY2_RESYNC_FIFO_OVERFLOW            :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  DPHY3_RESYNC_FIFO_OVERFLOW            :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  rsv_5                                 :  3;		/*  5.. 7, 0x000000E0 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO0                 :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO1                 :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO2                 :  1;		/* 10..10, 0x00000400 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO3                 :  1;		/* 11..11, 0x00000800 */
		unsigned int  rsv_12                                : 19;		/* 12..30, 0x7FFFF000 */
		unsigned int  INT_WCLR_EN                           :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_INT_EN_EXT */

union SENINF1_REG_CSI2_INT_STATUS_EXT {
	struct {	/* 0x1A040B14 */
		unsigned int  rsv_0                                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DPHY0_RESYNC_FIFO_OVERFLOW_STA        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DPHY1_RESYNC_FIFO_OVERFLOW_STA        :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  DPHY2_RESYNC_FIFO_OVERFLOW_STA        :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  DPHY3_RESYNC_FIFO_OVERFLOW_STA        :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  rsv_5                                 :  3;		/*  5.. 7, 0x000000E0 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO0                 :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO1                 :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO2                 :  1;		/* 10..10, 0x00000400 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO3                 :  1;		/* 11..11, 0x00000800 */
		unsigned int  rsv_12                                : 20;		/* 12..31, 0xFFFFF000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_INT_STATUS_EXT */

union SENINF1_REG_CSI2_CPHY_FIX_POINT_RST {
	struct {	/* 0x1A040B18 */
		unsigned int  CPHY_FIX_POINT_RST                    :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  CPHY_FIX_POINT_RST_MODE               :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  rsv_2                                 : 30;		/*  2..31, 0xFFFFFFFC */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_CPHY_FIX_POINT_RST */

union SENINF1_REG_CSI2_RLR3_CON0 {
	struct {	/* 0x1A040B1C */
		unsigned int  RLR3_PRBS_PATTERN_SEL                 :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  RLR3_PRBS_SEED_0                      :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  RLR3_PRBS_SEED_1                      :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  RLR3_PRBS_SEED_2                      :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_RLR3_CON0 */

union SENINF1_REG_CSI2_DPHY_SYNC {
	struct {	/* 0x1A040B20 */
		unsigned int  SYNC_SEQ_MASK_0                       : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  SYNC_SEQ_PAT_0                        : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_DPHY_SYNC */

union SENINF1_REG_CSI2_DESKEW_SYNC {
	struct {	/* 0x1A040B24 */
		unsigned int  SYNC_SEQ_MASK_1                       : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  SYNC_SEQ_PAT_1                        : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_DESKEW_SYNC */

union SENINF1_REG_CSI2_DETECT_DBG2 {
	struct {	/* 0x1A040B28 */
		unsigned int  DETECT_SYNC_LANE3_ST                  :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DETECT_ESCAPE_LANE3_ST                :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DETECT_POST_LANE3_ST                  :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  POSITION_SYNC_LANE3_ST                :  4;		/*  3.. 6, 0x00000078 */
		unsigned int  POSITION_ESCAPE_LANE3_ST              :  4;		/*  7..10, 0x00000780 */
		unsigned int  rsv_11                                : 21;		/* 11..31, 0xFFFFF800 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_DETECT_DBG2 */

union SENINF1_REG_FIX_ADDR_CPHY3_DBG0 {
	struct {	/* 0x1A040B30 */
		unsigned int  WORD_COUNT_CPHY3_DBG0                 : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_FIX_ADDR_CPHY3_DBG0 */

union SENINF1_REG_FIX_ADDR_CPHY3_DBG1 {
	struct {	/* 0x1A040B34 */
		unsigned int  WORD_COUNT_CPHY3_DBG1                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_RECORD_CPHY3_DBG0               : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_FIX_ADDR_CPHY3_DBG1 */

union SENINF1_REG_FIX_ADDR_CPHY3_DBG2 {
	struct {	/* 0x1A040B38 */
		unsigned int  ERROR_RECORD_CPHY3_DBG1               : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_FIX_ADDR_CPHY3_DBG2 */

union SENINF1_REG_CSI2_DI_EXT_2 {
	struct {	/* 0x1A040B3C */
		unsigned int  VC6                                   :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  DT6                                   :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  VC7                                   :  2;		/*  8.. 9, 0x00000300 */
		unsigned int  DT7                                   :  6;		/* 10..15, 0x0000FC00 */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_DI_EXT_2 */

union SENINF1_REG_CSI2_DI_CTRL_EXT_2 {
	struct {	/* 0x1A040B40 */
		unsigned int  VC6_INTERLEAVING                      :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DT6_INTERLEAVING                      :  2;		/*  1.. 2, 0x00000006 */
		unsigned int  rsv_3                                 :  5;		/*  3.. 7, 0x000000F8 */
		unsigned int  VC7_INTERLEAVING                      :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  DT7_INTERLEAVING                      :  2;		/*  9..10, 0x00000600 */
		unsigned int  rsv_11                                : 21;		/* 11..31, 0xFFFFF800 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_CSI2_DI_CTRL_EXT_2 */

union SENINF1_REG_WIRE_STATE_DECODE_CPHY3_DBG0 {
	struct {	/* 0x1A040B44 */
		unsigned int  SYMBOL_STREAM0_CPHY3                  : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_WIRE_STATE_DECODE_CPHY3_DBG0 */

union SENINF1_REG_WIRE_STATE_DECODE_CPHY3_DBG1 {
	struct {	/* 0x1A040B48 */
		unsigned int  SYMBOL_STREAM1_CPHY3                  : 10;		/*  0.. 9, 0x000003FF */
		unsigned int  SYMBOL_STREAM_VALID_CPHY3             :  1;		/* 10..10, 0x00000400 */
		unsigned int  rsv_11                                : 21;		/* 11..31, 0xFFFFF800 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_WIRE_STATE_DECODE_CPHY3_DBG1 */

union SENINF1_REG_MUX_CTRL {
	struct {	/* 0x1A040D00 */
		unsigned int  SENINF_MUX_SW_RST                     :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  SENINF_IRQ_SW_RST                     :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  rsv_2                                 :  2;		/*  2.. 3, 0x0000000C */
		unsigned int  SENINF_MUX_RDY_MODE                   :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  SENINF_MUX_RDY_VALUE                  :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  rsv_6                                 :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  SENINF_HSYNC_MASK                     :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  SENINF_PIX_SEL                        :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  SENINF_VSYNC_POL                      :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  SENINF_HSYNC_POL                      :  1;		/* 10..10, 0x00000400 */
		unsigned int  OVERRUN_RST_EN                        :  1;		/* 11..11, 0x00000800 */
		unsigned int  SENINF_SRC_SEL                        :  4;		/* 12..15, 0x0000F000 */
		unsigned int  FIFO_PUSH_EN                          :  6;		/* 16..21, 0x003F0000 */
		unsigned int  FIFO_FLUSH_EN                         :  6;		/* 22..27, 0x0FC00000 */
		unsigned int  FIFO_FULL_WR_EN                       :  2;		/* 28..29, 0x30000000 */
		unsigned int  CROP_EN                               :  1;		/* 30..30, 0x40000000 */
		unsigned int  SENINF_MUX_EN                         :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_MUX_CTRL */

union SENINF1_REG_MUX_INTEN {
	struct {	/* 0x1A040D04 */
		unsigned int  SENINF_OVERRUN_IRQ_EN                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  SENINF_CRCERR_IRQ_EN                  :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  SENINF_FSMERR_IRQ_EN                  :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  SENINF_VSIZEERR_IRQ_EN                :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  SENINF_HSIZEERR_IRQ_EN                :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  SENINF_SENSOR_VSIZEERR_IRQ_EN         :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  SENINF_SENSOR_HSIZEERR_IRQ_EN         :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  rsv_7                                 : 24;		/*  7..30, 0x7FFFFF80 */
		unsigned int  SENINF_IRQ_CLR_SEL                    :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_MUX_INTEN */

union SENINF1_REG_MUX_INTSTA {
	struct {	/* 0x1A040D08 */
		unsigned int  SENINF_OVERRUN_IRQ_STA                :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  SENINF_CRCERR_IRQ_STA                 :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  SENINF_FSMERR_IRQ_STA                 :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  SENINF_VSIZEERR_IRQ_STA               :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  SENINF_HSIZEERR_IRQ_STA               :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  SENINF_SENSOR_VSIZEERR_IRQ_STA        :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  SENINF_SENSOR_HSIZEERR_IRQ_STA        :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  rsv_7                                 : 25;		/*  7..31, 0xFFFFFF80 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_MUX_INTSTA */

union SENINF1_REG_MUX_SIZE {
	struct {	/* 0x1A040D0C */
		unsigned int  SENINF_VSIZE                          : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  SENINF_HSIZE                          : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_MUX_SIZE */

union SENINF1_REG_MUX_DEBUG_1 {
	struct {	/* 0x1A040D10 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_MUX_DEBUG_1 */

union SENINF1_REG_MUX_DEBUG_2 {
	struct {	/* 0x1A040D14 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_MUX_DEBUG_2 */

union SENINF1_REG_MUX_DEBUG_3 {
	struct {	/* 0x1A040D18 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_MUX_DEBUG_3 */

union SENINF1_REG_MUX_DEBUG_4 {
	struct {	/* 0x1A040D1C */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_MUX_DEBUG_4 */

union SENINF1_REG_MUX_DEBUG_5 {
	struct {	/* 0x1A040D20 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_MUX_DEBUG_5 */

union SENINF1_REG_MUX_DEBUG_6 {
	struct {	/* 0x1A040D24 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_MUX_DEBUG_6 */

union SENINF1_REG_MUX_DEBUG_7 {
	struct {	/* 0x1A040D28 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_MUX_DEBUG_7 */

union SENINF1_REG_MUX_SPARE {
	struct {	/* 0x1A040D2C */
		unsigned int  rsv_0                                 :  9;		/*  0.. 8, 0x000001FF */
		unsigned int  SENINF_CRC_SEL                        :  2;		/*  9..10, 0x00000600 */
		unsigned int  SENINF_VCNT_SEL                       :  2;		/* 11..12, 0x00001800 */
		unsigned int  SENINF_FIFO_FULL_SEL                  :  1;		/* 13..13, 0x00002000 */
		unsigned int  SENINF_SPARE                          :  6;		/* 14..19, 0x000FC000 */
		unsigned int  rsv_20                                : 12;		/* 20..31, 0xFFF00000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_MUX_SPARE */

union SENINF1_REG_MUX_DATA {
	struct {	/* 0x1A040D30 */
		unsigned int  SENINF_DATA0                          : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  SENINF_DATA1                          : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_MUX_DATA */

union SENINF1_REG_MUX_DATA_CNT {
	struct {	/* 0x1A040D34 */
		unsigned int  SENINF_DATA_CNT                       : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_MUX_DATA_CNT */

union SENINF1_REG_MUX_CROP {
	struct {	/* 0x1A040D38 */
		unsigned int  SENINF_CROP_X1                        : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  SENINF_CROP_X2                        : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_MUX_CROP */

union SENINF1_REG_MUX_CTRL_EXT {
	struct {	/* 0x1A040D3C */
		unsigned int  SENINF_SRC_SEL_EXT                    :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  rsv_2                                 :  2;		/*  2.. 3, 0x0000000C */
		unsigned int  SENINF_PIX_SEL_EXT                    :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  rsv_5                                 : 27;		/*  5..31, 0xFFFFFFE0 */
	} Bits;
	unsigned int Raw;
};	/* SENINF1_MUX_CTRL_EXT */

union SENINF_REG_N3D_B_CTL {
	struct {	/* 0x1A041100 */
		unsigned int  MODE                                  :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  I2C1_EN                               :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  I2C2_EN                               :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  I2C1_INT_EN                           :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  I2C2_INT_EN                           :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  N3D_EN                                :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  W1CLR                                 :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  DIFF_EN                               :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  DDBG_SEL                              :  3;		/*  9..11, 0x00000E00 */
		unsigned int  MODE1_DBG                             :  1;		/* 12..12, 0x00001000 */
		unsigned int  rsv_13                                :  3;		/* 13..15, 0x0000E000 */
		unsigned int  SEN1_TIM_EN                           :  1;		/* 16..16, 0x00010000 */
		unsigned int  SEN2_TIM_EN                           :  1;		/* 17..17, 0x00020000 */
		unsigned int  SEN1_OV_VS_INT_EN                     :  1;		/* 18..18, 0x00040000 */
		unsigned int  SEN2_OV_VS_INT_EN                     :  1;		/* 19..19, 0x00080000 */
		unsigned int  HW_SYNC_MODE                          :  1;		/* 20..20, 0x00100000 */
		unsigned int  VALID_TG_EN                           :  1;		/* 21..21, 0x00200000 */
		unsigned int  SYNC_PIN_A_EN                         :  1;		/* 22..22, 0x00400000 */
		unsigned int  SYNC_PIN_A_POLARITY                   :  1;		/* 23..23, 0x00800000 */
		unsigned int  SYNC_PIN_B_EN                         :  1;		/* 24..24, 0x01000000 */
		unsigned int  SYNC_PIN_B_POLARITY                   :  1;		/* 25..25, 0x02000000 */
		unsigned int  rsv_26                                :  6;		/* 26..31, 0xFC000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_N3D_B_CTL */

union SENINF_REG_N3D_B_POS {
	struct {	/* 0x1A041104 */
		unsigned int  N3D_POS                               : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF_N3D_B_POS */

union SENINF_REG_N3D_B_TRIG {
	struct {	/* 0x1A041108 */
		unsigned int  I2CA_TRIG                             :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  I2CB_TRIG                             :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  rsv_2                                 : 30;		/*  2..31, 0xFFFFFFFC */
	} Bits;
	unsigned int Raw;
};	/* SENINF_N3D_B_TRIG */

union SENINF_REG_N3D_B_INT {
	struct {	/* 0x1A04110C */
		unsigned int  I2C1_INT                              :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  I2C2_INT                              :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DIFF_INT                              :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  rsv_3                                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  SEN1_OV_VS_INT                        :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  SEN2_OV_VS_INT                        :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  rsv_6                                 : 26;		/*  6..31, 0xFFFFFFC0 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_N3D_B_INT */

union SENINF_REG_N3D_B_CNT0 {
	struct {	/* 0x1A041110 */
		unsigned int  N3D_CNT0                              : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF_N3D_B_CNT0 */

union SENINF_REG_N3D_B_CNT1 {
	struct {	/* 0x1A041114 */
		unsigned int  N3D_CNT1                              : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF_N3D_B_CNT1 */

union SENINF_REG_N3D_B_DBG {
	struct {	/* 0x1A041118 */
		unsigned int  N3D_DBG                               : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF_N3D_B_DBG */

union SENINF_REG_N3D_B_DIFF_THR {
	struct {	/* 0x1A04111C */
		unsigned int  N3D_DIFF_THR                          : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF_N3D_B_DIFF_THR */

union SENINF_REG_N3D_B_DIFF_CNT {
	struct {	/* 0x1A041120 */
		unsigned int  N3D_DIFF_CNT                          : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF_N3D_B_DIFF_CNT */

union SENINF_REG_N3D_B_DBG_1 {
	struct {	/* 0x1A041124 */
		unsigned int  N3D_DBG_1                             : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF_N3D_B_DBG_1 */

union SENINF_REG_N3D_B_VALID_TG_CNT {
	struct {	/* 0x1A041128 */
		unsigned int  N3D_VALID_TG_CNT                      : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF_N3D_B_VALID_TG_CNT */

union SENINF_REG_N3D_B_SYNC_A_PERIOD {
	struct {	/* 0x1A04112C */
		unsigned int  N3D_SYNC_A_PERIOD                     : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF_N3D_B_SYNC_A_PERIOD */

union SENINF_REG_N3D_B_SYNC_B_PERIOD {
	struct {	/* 0x1A041130 */
		unsigned int  N3D_SYNC_B_PERIOD                     : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF_N3D_B_SYNC_B_PERIOD */

union SENINF_REG_N3D_B_SYNC_A_PULSE_LEN {
	struct {	/* 0x1A041134 */
		unsigned int  N3D_SYNC_A_PULSE_LEN                  : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF_N3D_B_SYNC_A_PULSE_LEN */

union SENINF_REG_N3D_B_SYNC_B_PULSE_LEN {
	struct {	/* 0x1A041138 */
		unsigned int  N3D_SYNC_B_PULSE_LEN                  : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF_N3D_B_SYNC_B_PULSE_LEN */

union SENINF_REG_N3D_B_SUB_CNT {
	struct {	/* 0x1A04113C */
		unsigned int  VS1_SUB_CNT                           :  6;		/*  0.. 5, 0x0000003F */
		unsigned int  VS1_SUB_CNT_EN                        :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  SYNC_PIN_A_RESET_SEL                  :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  SYNC_PIN_B_RESET_SEL                  :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  SYNC_PIN_A_RESET_SEL_EN               :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  SYNC_PIN_B_RESET_SEL_EN               :  1;		/* 10..10, 0x00000400 */
		unsigned int  rsv_11                                :  5;		/* 11..15, 0x0000F800 */
		unsigned int  VS2_SUB_CNT                           :  6;		/* 16..21, 0x003F0000 */
		unsigned int  VS2_SUB_CNT_EN                        :  1;		/* 22..22, 0x00400000 */
		unsigned int  rsv_23                                :  9;		/* 23..31, 0xFF800000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_N3D_B_SUB_CNT */

union SENINF_REG_N3D_B_VSYNC_CNT {
	struct {	/* 0x1A041140 */
		unsigned int  N3D_VSYNC_1_CNT                       : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_N3D_B_VSYNC_CNT */

union SENINF2_REG_CTRL {
	struct {	/* 0x1A041200 */
		unsigned int  SENINF_EN                             :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  NCSI2_SW_RST                          :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  OCSI2_SW_RST                          :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  CCIR_SW_RST                           :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  CKGEN_SW_RST                          :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  TEST_MODEL_SW_RST                     :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  SCAM_SW_RST                           :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  CSI2_SW_RST                           :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  CSI3_SW_RST                           :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  rsv_9                                 :  3;		/*  9..11, 0x00000E00 */
		unsigned int  SENINF_SRC_SEL                        :  4;		/* 12..15, 0x0000F000 */
		unsigned int  rsv_16                                :  4;		/* 16..19, 0x000F0000 */
		unsigned int  SENINF_DEBUG_SEL                      :  4;		/* 20..23, 0x00F00000 */
		unsigned int  rsv_24                                :  4;		/* 24..27, 0x0F000000 */
		unsigned int  PAD2CAM_DATA_SEL                      :  3;		/* 28..30, 0x70000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CTRL */

union SENINF2_REG_CTRL_EXT {
	struct {	/* 0x1A041204 */
		unsigned int  SENINF_OCSI2_IP_EN                    :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  SENINF_TESTMDL_IP_EN                  :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  rsv_2                                 :  2;		/*  2.. 3, 0x0000000C */
		unsigned int  SENINF_SCAM_IP_EN                     :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  SENINF_NCSI2_IP_EN                    :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  SENINF_CSI2_IP_EN                     :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  SENINF_CSI3_IP_EN                     :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  rsv_8                                 :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  SENINF_SRC_SEL_EXT                    :  2;		/* 16..17, 0x00030000 */
		unsigned int  rsv_18                                : 14;		/* 18..31, 0xFFFC0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CTRL_EXT */

union SENINF2_REG_ASYNC_CTRL {
	struct {	/* 0x1A041208 */
		unsigned int  SENINF_ASYNC_FIFO_RST                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  SENINF_HSYNC_MASK                     :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  SENINF_VSYNC_POL                      :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  SENINF_HSYNC_POL                      :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  rsv_4                                 : 12;		/*  4..15, 0x0000FFF0 */
		unsigned int  FIFO_PUSH_EN                          :  6;		/* 16..21, 0x003F0000 */
		unsigned int  rsv_22                                :  2;		/* 22..23, 0x00C00000 */
		unsigned int  FIFO_FLUSH_EN                         :  6;		/* 24..29, 0x3F000000 */
		unsigned int  rsv_30                                :  2;		/* 30..31, 0xC0000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_ASYNC_CTRL */

union SENINF_REG_TG2_PH_CNT {
	struct {	/* 0x1A041600 */
		unsigned int  TGCLK_SEL                             :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  CLKFL_POL                             :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  rsv_3                                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  EXT_RST                               :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  EXT_PWRDN                             :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  PAD_PCLK_INV                          :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  CAM_PCLK_INV                          :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  rsv_8                                 : 20;		/*  8..27, 0x0FFFFF00 */
		unsigned int  CLKPOL                                :  1;		/* 28..28, 0x10000000 */
		unsigned int  ADCLK_EN                              :  1;		/* 29..29, 0x20000000 */
		unsigned int  rsv_30                                :  1;		/* 30..30, 0x40000000 */
		unsigned int  PCEN                                  :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TG2_PH_CNT */

union SENINF_REG_TG2_SEN_CK {
	struct {	/* 0x1A041604 */
		unsigned int  CLKFL                                 :  6;		/*  0.. 5, 0x0000003F */
		unsigned int  rsv_6                                 :  2;		/*  6.. 7, 0x000000C0 */
		unsigned int  CLKRS                                 :  6;		/*  8..13, 0x00003F00 */
		unsigned int  rsv_14                                :  2;		/* 14..15, 0x0000C000 */
		unsigned int  CLKCNT                                :  6;		/* 16..21, 0x003F0000 */
		unsigned int  rsv_22                                : 10;		/* 22..31, 0xFFC00000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TG2_SEN_CK */

union SENINF_REG_TG2_TM_CTL {
	struct {	/* 0x1A041608 */
		unsigned int  TM_EN                                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  TM_RST                                :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  TM_FMT                                :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  rsv_3                                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  TM_PAT                                :  4;		/*  4.. 7, 0x000000F0 */
		unsigned int  TM_VSYNC                              :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  TM_DUMMYPXL                           :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  rsv_24                                :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TG2_TM_CTL */

union SENINF_REG_TG2_TM_SIZE {
	struct {	/* 0x1A04160C */
		unsigned int  TM_PXL                                : 13;		/*  0..12, 0x00001FFF */
		unsigned int  rsv_13                                :  3;		/* 13..15, 0x0000E000 */
		unsigned int  TM_LINE                               : 14;		/* 16..29, 0x3FFF0000 */
		unsigned int  rsv_30                                :  2;		/* 30..31, 0xC0000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TG2_TM_SIZE */

union SENINF_REG_TG2_TM_CLK {
	struct {	/* 0x1A041610 */
		unsigned int  TM_CLK_CNT                            :  4;		/*  0.. 3, 0x0000000F */
		unsigned int  rsv_4                                 : 12;		/*  4..15, 0x0000FFF0 */
		unsigned int  TM_CLRBAR_OFT                         : 10;		/* 16..25, 0x03FF0000 */
		unsigned int  rsv_26                                :  2;		/* 26..27, 0x0C000000 */
		unsigned int  TM_CLRBAR_IDX                         :  3;		/* 28..30, 0x70000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TG2_TM_CLK */

union SENINF_REG_TG2_TM_STP {
	struct {	/* 0x1A041614 */
		unsigned int  TG1_TM_STP                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TG2_TM_STP */

union MIPI_REG_RX_CON24_CSI1 {
	struct {	/* 0x1A041824 */
		unsigned int  CSI0_BIST_NUM                         :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  CSI0_BIST_EN                          :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  rsv_3                                 :  2;		/*  3.. 4, 0x00000018 */
		unsigned int  CSI0_BIST_FIX_PAT                     :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  CSI0_BIST_CLK_SEL                     :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  CSI0_BIST_CLK4X_SEL                   :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  CSI0_BIST_TERM_DELAY                  :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  CSI0_BIST_SETTLE_DELAY                :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  CSI0_BIST_LN0_MUX                     :  2;		/* 24..25, 0x03000000 */
		unsigned int  CSI0_BIST_LN1_MUX                     :  2;		/* 26..27, 0x0C000000 */
		unsigned int  CSI0_BIST_LN2_MUX                     :  2;		/* 28..29, 0x30000000 */
		unsigned int  CSI0_BIST_LN3_MUX                     :  2;		/* 30..31, 0xC0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON24_CSI1 */

union MIPI_REG_RX_CON28_CSI1 {
	struct {	/* 0x1A041828 */
		unsigned int  CSI0_BIST_START                       :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  CSI0_BIST_DATA_OK                     :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  CSI0_BIST_HS_FSM_OK                   :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  CSI0_BIST_LANE_FSM_OK                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  CSI0_BIST_CSI2_DATA_OK                :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  rsv_5                                 : 27;		/*  5..31, 0xFFFFFFE0 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON28_CSI1 */

union MIPI_REG_RX_CON34_CSI1 {
	struct {	/* 0x1A041834 */
		unsigned int  BIST_MODE                             :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  rsv_1                                 : 21;		/*  1..21, 0x003FFFFE */
		unsigned int  CSI0_BIST_HSDET_MUX                   :  2;		/* 22..23, 0x00C00000 */
		unsigned int  CSI0_BIST_LN4_MUX                     :  2;		/* 24..25, 0x03000000 */
		unsigned int  CSI0_BIST_LN5_MUX                     :  2;		/* 26..27, 0x0C000000 */
		unsigned int  CSI0_BIST_LN6_MUX                     :  2;		/* 28..29, 0x30000000 */
		unsigned int  CSI0_BIST_LN7_MUX                     :  2;		/* 30..31, 0xC0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON34_CSI1 */

union MIPI_REG_RX_CON38_CSI1 {
	struct {	/* 0x1A041838 */
		unsigned int  MIPI_RX_SW_CTRL_MODE                  :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  MIPI_RX_SW_CAL_MODE                   :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  MIPI_RX_HW_CAL_START                  :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  MIPI_RX_HW_CAL_OPTION                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  MIPI_RX_SW_RST                        :  5;		/*  4.. 8, 0x000001F0 */
		unsigned int  MIPI_RX_SW_CPHY_TX_MODE               :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  MIPI_RX_SW_CPHY_RX_MODE               :  1;		/* 10..10, 0x00000400 */
		unsigned int  rsv_11                                :  5;		/* 11..15, 0x0000F800 */
		unsigned int  rg_ckphase_trio0                      :  5;		/* 16..20, 0x001F0000 */
		unsigned int  rsv_21                                :  1;		/* 21..21, 0x00200000 */
		unsigned int  rg_ckphase_trio1                      :  5;		/* 22..26, 0x07C00000 */
		unsigned int  rg_ckphase_trio2                      :  5;		/* 27..31, 0xF8000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON38_CSI1 */

union MIPI_REG_RX_CON3C_CSI1 {
	struct {	/* 0x1A04183C */
		unsigned int  MIPI_RX_SW_CTRL_                      : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON3C_CSI1 */

union MIPI_REG_RX_CON7C_CSI1 {
	struct {	/* 0x1A04187C */
		unsigned int  DA_CSI0_LNRD0_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DA_CSI0_LNRD0_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DA_CSI0_LNRD0_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON7C_CSI1 */

union MIPI_REG_RX_CON80_CSI1 {
	struct {	/* 0x1A041880 */
		unsigned int  DA_CSI0_LNRD1_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DA_CSI0_LNRD1_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DA_CSI0_LNRD1_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON80_CSI1 */

union MIPI_REG_RX_CON84_CSI1 {
	struct {	/* 0x1A041884 */
		unsigned int  DA_CSI0_LNRD2_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DA_CSI0_LNRD2_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DA_CSI0_LNRD2_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON84_CSI1 */

union MIPI_REG_RX_CON88_CSI1 {
	struct {	/* 0x1A041888 */
		unsigned int  DA_CSI0_LNRD3_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DA_CSI0_LNRD3_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DA_CSI0_LNRD3_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON88_CSI1 */

union MIPI_REG_RX_CON8C_CSI1 {
	struct {	/* 0x1A04188C */
		unsigned int  RG_CSI0_LNRD0_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0_LNRD0_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0_LNRD0_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON8C_CSI1 */

union MIPI_REG_RX_CON90_CSI1 {
	struct {	/* 0x1A041890 */
		unsigned int  RG_CSI0_LNRD1_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0_LNRD1_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0_LNRD1_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON90_CSI1 */

union MIPI_REG_RX_CON94_CSI1 {
	struct {	/* 0x1A041894 */
		unsigned int  RG_CSI0_LNRD2_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0_LNRD2_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0_LNRD2_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON94_CSI1 */

union MIPI_REG_RX_CON98_CSI1 {
	struct {	/* 0x1A041898 */
		unsigned int  RG_CSI0_LNRD3_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0_LNRD3_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0_LNRD3_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON98_CSI1 */

union MIPI_REG_RX_CONA0_CSI1 {
	struct {	/* 0x1A0418A0 */
		unsigned int  RG_CSI0_LNRC_HSRX_DELAY_EN            :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0_LNRC_HSRX_DELAY_APPLY         :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0_LNRC_HSRX_DELAY_CODE          :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONA0_CSI1 */

union MIPI_REG_RX_CONB0_CSI1 {
	struct {	/* 0x1A0418B0 */
		unsigned int  Delay_APPLY_MODE                      :  4;		/*  0.. 3, 0x0000000F */
		unsigned int  rsv_4                                 :  3;		/*  4.. 6, 0x00000070 */
		unsigned int  DESKEW_SW_RST                         :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  DESKEW_TRIGGER_MODE                   :  3;		/*  8..10, 0x00000700 */
		unsigned int  rsv_11                                :  1;		/* 11..11, 0x00000800 */
		unsigned int  DESKEW_ACC_MODE                       :  4;		/* 12..15, 0x0000F000 */
		unsigned int  DESKEW_CSI2_RST_ENABLE                :  1;		/* 16..16, 0x00010000 */
		unsigned int  rsv_17                                : 13;		/* 17..29, 0x3FFE0000 */
		unsigned int  DESKEW_IP_SEL                         :  1;		/* 30..30, 0x40000000 */
		unsigned int  DESKEW_ENABLE                         :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONB0_CSI1 */

union MIPI_REG_RX_CONB4_CSI1 {
	struct {	/* 0x1A0418B4 */
		unsigned int  SYNC_CODE_MASK                        : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  EXPECTED_SYNC_CODE                    : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONB4_CSI1 */

union MIPI_REG_RX_CONB8_CSI1 {
	struct {	/* 0x1A0418B8 */
		unsigned int  DESKEW_SETUP_TIME                     :  4;		/*  0.. 3, 0x0000000F */
		unsigned int  rsv_4                                 :  4;		/*  4.. 7, 0x000000F0 */
		unsigned int  DESKEW_HOLD_TIME                      :  4;		/*  8..11, 0x00000F00 */
		unsigned int  rsv_12                                :  4;		/* 12..15, 0x0000F000 */
		unsigned int  DESKEW_TIME_OUT                       :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  DESKEW_TIME_OUT_EN                    :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  7;		/* 25..31, 0xFE000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONB8_CSI1 */

union MIPI_REG_RX_CONBC_CSI1 {
	struct {	/* 0x1A0418BC */
		unsigned int  DESKEW_DETECTION_MODE                 :  4;		/*  0.. 3, 0x0000000F */
		unsigned int  rsv_4                                 :  4;		/*  4.. 7, 0x000000F0 */
		unsigned int  DESKEW_DETECTION_CNT                  :  7;		/*  8..14, 0x00007F00 */
		unsigned int  rsv_15                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  DESKEW_DELAY_APPLY_MODE               :  4;		/* 16..19, 0x000F0000 */
		unsigned int  rsv_20                                :  4;		/* 20..23, 0x00F00000 */
		unsigned int  DESKEW_LANE_NUMBER                    :  2;		/* 24..25, 0x03000000 */
		unsigned int  rsv_26                                :  6;		/* 26..31, 0xFC000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONBC_CSI1 */

union MIPI_REG_RX_CONC0_CSI1 {
	struct {	/* 0x1A0418C0 */
		unsigned int  DESKEW_INTERRUPT_ENABLE               : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  rsv_16                                : 15;		/* 16..30, 0x7FFF0000 */
		unsigned int  DESKEW_INTERRUPT_W1C_EN               :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONC0_CSI1 */

union MIPI_REG_RX_CONC4_CSI1 {
	struct {	/* 0x1A0418C4 */
		unsigned int  DESKEW_INTERRUPT_STATUS               : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONC4_CSI1 */

union MIPI_REG_RX_CONC8_CSI1 {
	struct {	/* 0x1A0418C8 */
		unsigned int  DESKEW_DEBUG_MUX_SELECT               :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONC8_CSI1 */

union MIPI_REG_RX_CONCC_CSI1 {
	struct {	/* 0x1A0418CC */
		unsigned int  DESKEW_DEBUG_OUTPUTS                  : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONCC_CSI1 */

union MIPI_REG_RX_COND0_CSI1 {
	struct {	/* 0x1A0418D0 */
		unsigned int  DESKEW_DELAY_LENGTH                   :  6;		/*  0.. 5, 0x0000003F */
		unsigned int  rsv_6                                 : 26;		/*  6..31, 0xFFFFFFC0 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_COND0_CSI1 */

union SENINF2_REG_CSI2_CTL {
	struct {	/* 0x1A041A00 */
		unsigned int  DATA_LANE0_EN                         :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DATA_LANE1_EN                         :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DATA_LANE2_EN                         :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  DATA_LANE3_EN                         :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  CLOCK_LANE_EN                         :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  ECC_EN                                :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  CRC_EN                                :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  HSRX_DET_EN                           :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  HS_PRPR_EN                            :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  HS_END_EN                             :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  rsv_10                                :  2;		/* 10..11, 0x00000C00 */
		unsigned int  GENERIC_LONG_PACKET_EN                :  1;		/* 12..12, 0x00001000 */
		unsigned int  IMAGE_PACKET_EN                       :  1;		/* 13..13, 0x00002000 */
		unsigned int  BYTE2PIXEL_EN                         :  1;		/* 14..14, 0x00004000 */
		unsigned int  VS_TYPE                               :  1;		/* 15..15, 0x00008000 */
		unsigned int  ED_SEL                                :  1;		/* 16..16, 0x00010000 */
		unsigned int  rsv_17                                :  1;		/* 17..17, 0x00020000 */
		unsigned int  FLUSH_MODE                            :  2;		/* 18..19, 0x000C0000 */
		unsigned int  rsv_20                                :  5;		/* 20..24, 0x01F00000 */
		unsigned int  HS_TRAIL_EN                           :  1;		/* 25..25, 0x02000000 */
		unsigned int  rsv_26                                :  1;		/* 26..26, 0x04000000 */
		unsigned int  CLOCK_HS_OPTION                       :  1;		/* 27..27, 0x08000000 */
		unsigned int  VS_OUT_CYCLE_NUMBER                   :  2;		/* 28..29, 0x30000000 */
		unsigned int  rsv_30                                :  2;		/* 30..31, 0xC0000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_CTL */

union SENINF2_REG_CSI2_LNRC_TIMING {
	struct {	/* 0x1A041A04 */
		unsigned int  CLOCK_TERM_PARAMETER                  :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  CLOCK_SETTLE_PARAMETER                :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_LNRC_TIMING */

union SENINF2_REG_CSI2_LNRD_TIMING {
	struct {	/* 0x1A041A08 */
		unsigned int  DATA_TERM_PARAMETER                   :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  DATA_SETTLE_PARAMETER                 :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_LNRD_TIMING */

union SENINF2_REG_CSI2_DPCM {
	struct {	/* 0x1A041A0C */
		unsigned int  DPCM_MODE                             :  4;		/*  0.. 3, 0x0000000F */
		unsigned int  rsv_4                                 :  3;		/*  4.. 6, 0x00000070 */
		unsigned int  DI_30_DPCM_EN                         :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  DI_31_DPCM_EN                         :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  DI_32_DPCM_EN                         :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  DI_33_DPCM_EN                         :  1;		/* 10..10, 0x00000400 */
		unsigned int  DI_34_DPCM_EN                         :  1;		/* 11..11, 0x00000800 */
		unsigned int  DI_35_DPCM_EN                         :  1;		/* 12..12, 0x00001000 */
		unsigned int  DI_36_DPCM_EN                         :  1;		/* 13..13, 0x00002000 */
		unsigned int  DI_37_DPCM_EN                         :  1;		/* 14..14, 0x00004000 */
		unsigned int  DI_2A_DPCM_EN                         :  1;		/* 15..15, 0x00008000 */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_DPCM */

union SENINF2_REG_CSI2_INT_EN {
	struct {	/* 0x1A041A10 */
		unsigned int  ERR_FRAME_SYNC                        :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  ERR_ID                                :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  ERR_ECC_NO_ERROR                      :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  ERR_ECC_CORRECTED                     :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  ERR_ECC_DOUBLE                        :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  ERR_CRC                               :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  ERR_CRC_NO_ERROR                      :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  ERR_MULTI_LANE_SYNC                   :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD0                 :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD1                 :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD2                 :  1;		/* 10..10, 0x00000400 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD3                 :  1;		/* 11..11, 0x00000800 */
		unsigned int  FS                                    :  1;		/* 12..12, 0x00001000 */
		unsigned int  LS                                    :  1;		/* 13..13, 0x00002000 */
		unsigned int  GS                                    :  1;		/* 14..14, 0x00004000 */
		unsigned int  FE                                    :  1;		/* 15..15, 0x00008000 */
		unsigned int  ERR_FRAME_SYNC_S0                     :  1;		/* 16..16, 0x00010000 */
		unsigned int  ERR_FRAME_SYNC_S1                     :  1;		/* 17..17, 0x00020000 */
		unsigned int  ERR_FRAME_SYNC_S2                     :  1;		/* 18..18, 0x00040000 */
		unsigned int  ERR_FRAME_SYNC_S3                     :  1;		/* 19..19, 0x00080000 */
		unsigned int  ERR_FRAME_SYNC_S4                     :  1;		/* 20..20, 0x00100000 */
		unsigned int  ERR_FRAME_SYNC_S5                     :  1;		/* 21..21, 0x00200000 */
		unsigned int  ERR_LANE_RESYNC                       :  1;		/* 22..22, 0x00400000 */
		unsigned int  ERR_FRAME_SYNC_S6                     :  1;		/* 23..23, 0x00800000 */
		unsigned int  ERR_FRAME_SYNC_S7                     :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  1;		/* 25..25, 0x02000000 */
		unsigned int  TRIO0_ESCAPE_CODE_DETECT              :  1;		/* 26..26, 0x04000000 */
		unsigned int  TRIO1_ESCAPE_CODE_DETECT              :  1;		/* 27..27, 0x08000000 */
		unsigned int  TRIO2_ESCAPE_CODE_DETECT              :  1;		/* 28..28, 0x10000000 */
		unsigned int  TRIO3_ESCAPE_CODE_DETECT              :  1;		/* 29..29, 0x20000000 */
		unsigned int  MERGE_FIFO_AF                         :  1;		/* 30..30, 0x40000000 */
		unsigned int  INT_WCLR_EN                           :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_INT_EN */

union SENINF2_REG_CSI2_INT_STATUS {
	struct {	/* 0x1A041A14 */
		unsigned int  ERR_FRAME_SYNC_STA                    :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  ERR_ID_STA                            :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  ERR_ECC_NO_ERROR_STA                  :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  ERR_ECC_CORRECTED_STA                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  ERR_ECC_DOUBLE_STA                    :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  ERR_CRC_STA                           :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  rsv_6                                 :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  ERR_MULTI_LANE_SYNC_STA               :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD0_STA             :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD1_STA             :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD2_STA             :  1;		/* 10..10, 0x00000400 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD3_STA             :  1;		/* 11..11, 0x00000800 */
		unsigned int  FS_STA                                :  1;		/* 12..12, 0x00001000 */
		unsigned int  LS_STA                                :  1;		/* 13..13, 0x00002000 */
		unsigned int  GS_STA                                :  1;		/* 14..14, 0x00004000 */
		unsigned int  FE_STA                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  ERR_FRAME_SYNC_S0_STA                 :  1;		/* 16..16, 0x00010000 */
		unsigned int  ERR_FRAME_SYNC_S1_STA                 :  1;		/* 17..17, 0x00020000 */
		unsigned int  ERR_FRAME_SYNC_S2_STA                 :  1;		/* 18..18, 0x00040000 */
		unsigned int  ERR_FRAME_SYNC_S3_STA                 :  1;		/* 19..19, 0x00080000 */
		unsigned int  ERR_FRAME_SYNC_S4_STA                 :  1;		/* 20..20, 0x00100000 */
		unsigned int  ERR_FRAME_SYNC_S5_STA                 :  1;		/* 21..21, 0x00200000 */
		unsigned int  ERR_LANE_RESYNC_STA                   :  1;		/* 22..22, 0x00400000 */
		unsigned int  ERR_FRAME_SYNC_S6_STA                 :  1;		/* 23..23, 0x00800000 */
		unsigned int  ERR_FRAME_SYNC_S7_STA                 :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  1;		/* 25..25, 0x02000000 */
		unsigned int  TRIO0_ESCAPE_CODE_DETECT_STA          :  1;		/* 26..26, 0x04000000 */
		unsigned int  TRIO1_ESCAPE_CODE_DETECT_STA          :  1;		/* 27..27, 0x08000000 */
		unsigned int  TRIO2_ESCAPE_CODE_DETECT_STA          :  1;		/* 28..28, 0x10000000 */
		unsigned int  TRIO3_ESCAPE_CODE_DETECT_STA          :  1;		/* 29..29, 0x20000000 */
		unsigned int  MERGE_FIFO_AF                         :  1;		/* 30..30, 0x40000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_INT_STATUS */

union SENINF2_REG_CSI2_DGB_SEL {
	struct {	/* 0x1A041A18 */
		unsigned int  DEBUG_SEL                             :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  rsv_8                                 : 23;		/*  8..30, 0x7FFFFF00 */
		unsigned int  DEBUG_EN                              :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_DGB_SEL */

union SENINF2_REG_CSI2_DBG_PORT {
	struct {	/* 0x1A041A1C */
		unsigned int  CTL_DBG_PORT                          : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_DBG_PORT */

union SENINF2_REG_CSI2_SPARE0 {
	struct {	/* 0x1A041A20 */
		unsigned int  SPARE0                                : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_SPARE0 */

union SENINF2_REG_CSI2_SPARE1 {
	struct {	/* 0x1A041A24 */
		unsigned int  SPARE1                                : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_SPARE1 */

union SENINF2_REG_CSI2_LNRC_FSM {
	struct {	/* 0x1A041A28 */
		unsigned int  LNRC_RX_FSM                           :  6;		/*  0.. 5, 0x0000003F */
		unsigned int  rsv_6                                 : 26;		/*  6..31, 0xFFFFFFC0 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_LNRC_FSM */

union SENINF2_REG_CSI2_LNRD_FSM {
	struct {	/* 0x1A041A2C */
		unsigned int  LNRD0_RX_FSM                          :  7;		/*  0.. 6, 0x0000007F */
		unsigned int  rsv_7                                 :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  LNRD1_RX_FSM                          :  7;		/*  8..14, 0x00007F00 */
		unsigned int  rsv_15                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  LNRD2_RX_FSM                          :  7;		/* 16..22, 0x007F0000 */
		unsigned int  rsv_23                                :  1;		/* 23..23, 0x00800000 */
		unsigned int  LNRD3_RX_FSM                          :  7;		/* 24..30, 0x7F000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_LNRD_FSM */

union SENINF2_REG_CSI2_FRAME_LINE_NUM {
	struct {	/* 0x1A041A30 */
		unsigned int  FRAME_NUM                             : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  LINE_NUM                              : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_FRAME_LINE_NUM */

union SENINF2_REG_CSI2_GENERIC_SHORT {
	struct {	/* 0x1A041A34 */
		unsigned int  GENERIC_SHORT_PACKET_DT               :  6;		/*  0.. 5, 0x0000003F */
		unsigned int  rsv_6                                 : 10;		/*  6..15, 0x0000FFC0 */
		unsigned int  GENERIC_SHORT_PACKET_DATA             : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_GENERIC_SHORT */

union SENINF2_REG_CSI2_HSRX_DBG {
	struct {	/* 0x1A041A38 */
		unsigned int  DATA_LANE0_HSRX_EN                    :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DATA_LANE1_HSRX_EN                    :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DATA_LANE2_HSRX_EN                    :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  DATA_LANE3_HSRX_EN                    :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  CLOCK_LANE_HSRX_EN                    :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  rsv_5                                 : 27;		/*  5..31, 0xFFFFFFE0 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_HSRX_DBG */

union SENINF2_REG_CSI2_DI {
	struct {	/* 0x1A041A3C */
		unsigned int  VC0                                   :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  DT0                                   :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  VC1                                   :  2;		/*  8.. 9, 0x00000300 */
		unsigned int  DT1                                   :  6;		/* 10..15, 0x0000FC00 */
		unsigned int  VC2                                   :  2;		/* 16..17, 0x00030000 */
		unsigned int  DT2                                   :  6;		/* 18..23, 0x00FC0000 */
		unsigned int  VC3                                   :  2;		/* 24..25, 0x03000000 */
		unsigned int  DT3                                   :  6;		/* 26..31, 0xFC000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_DI */

union SENINF2_REG_CSI2_HS_TRAIL {
	struct {	/* 0x1A041A40 */
		unsigned int  HS_TRAIL_PARAMETER                    :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_HS_TRAIL */

union SENINF2_REG_CSI2_DI_CTRL {
	struct {	/* 0x1A041A44 */
		unsigned int  VC0_INTERLEAVING                      :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DT0_INTERLEAVING                      :  2;		/*  1.. 2, 0x00000006 */
		unsigned int  rsv_3                                 :  5;		/*  3.. 7, 0x000000F8 */
		unsigned int  VC1_INTERLEAVING                      :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  DT1_INTERLEAVING                      :  2;		/*  9..10, 0x00000600 */
		unsigned int  rsv_11                                :  5;		/* 11..15, 0x0000F800 */
		unsigned int  VC2_INTERLEAVING                      :  1;		/* 16..16, 0x00010000 */
		unsigned int  DT2_INTERLEAVING                      :  2;		/* 17..18, 0x00060000 */
		unsigned int  rsv_19                                :  5;		/* 19..23, 0x00F80000 */
		unsigned int  VC3_INTERLEAVING                      :  1;		/* 24..24, 0x01000000 */
		unsigned int  DT3_INTERLEAVING                      :  2;		/* 25..26, 0x06000000 */
		unsigned int  rsv_27                                :  5;		/* 27..31, 0xF8000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_DI_CTRL */

union SENINF2_REG_CSI2_DETECT_CON1 {
	struct {	/* 0x1A041A4C */
		unsigned int  DETECT_SYNC_DISABLE                   :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DETECT_SYNC_MASK                      :  7;		/*  1.. 7, 0x000000FE */
		unsigned int  SYNC_WORD                             : 21;		/*  8..28, 0x1FFFFF00 */
		unsigned int  rsv_29                                :  3;		/* 29..31, 0xE0000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_DETECT_CON1 */

union SENINF2_REG_CSI2_DETECT_CON2 {
	struct {	/* 0x1A041A50 */
		unsigned int  DETECT_ESCAPE_DISABLE                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DETECT_ESCAPE_MASK                    :  7;		/*  1.. 7, 0x000000FE */
		unsigned int  ESCAPE_WORD                           : 21;		/*  8..28, 0x1FFFFF00 */
		unsigned int  rsv_29                                :  3;		/* 29..31, 0xE0000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_DETECT_CON2 */

union SENINF2_REG_CSI2_DETECT_CON3 {
	struct {	/* 0x1A041A54 */
		unsigned int  DETECT_POST_DISABLE                   :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DETECT_POST_MASK                      :  7;		/*  1.. 7, 0x000000FE */
		unsigned int  POST_WORD                             : 21;		/*  8..28, 0x1FFFFF00 */
		unsigned int  rsv_29                                :  3;		/* 29..31, 0xE0000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_DETECT_CON3 */

union SENINF2_REG_CSI2_RLR0_CON0 {
	struct {	/* 0x1A041A58 */
		unsigned int  RLR0_PRBS_PATTERN_SEL                 :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  RLR0_PRBS_SEED_0                      :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  RLR0_PRBS_SEED_1                      :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  RLR0_PRBS_SEED_2                      :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_RLR0_CON0 */

union SENINF2_REG_CSI2_RLR1_CON0 {
	struct {	/* 0x1A041A5C */
		unsigned int  RLR1_PRBS_PATTERN_SEL                 :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  RLR1_PRBS_SEED_0                      :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  RLR1_PRBS_SEED_1                      :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  RLR1_PRBS_SEED_2                      :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_RLR1_CON0 */

union SENINF2_REG_CSI2_RLR2_CON0 {
	struct {	/* 0x1A041A60 */
		unsigned int  RLR2_PRBS_PATTERN_SEL                 :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  RLR2_PRBS_SEED_0                      :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  RLR2_PRBS_SEED_1                      :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  RLR2_PRBS_SEED_2                      :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_RLR2_CON0 */

union SENINF2_REG_CSI2_RLR_CON0 {
	struct {	/* 0x1A041A64 */
		unsigned int  RLRN_PRBS_PATTERN_SEL                 :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  RLRN_PRBS_SEED_0                      :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  RLRN_PRBS_SEED_1                      :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  RLRN_PRBS_SEED_2                      :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_RLR_CON0 */

union SENINF2_REG_CSI2_MUX_CON {
	struct {	/* 0x1A041A68 */
		unsigned int  DPHY_RX_EXTERNAL_EN                   :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  CPHY_TX_EXTERNAL_EN                   :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  CPHY_RX_EXTERNAL_EN                   :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RLR_PATTERN_DELAY_EN                  :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  POST_PACKET_IGNORE_EN                 :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  rsv_5                                 : 27;		/*  5..31, 0xFFFFFFE0 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_MUX_CON */

union SENINF2_REG_CSI2_DETECT_DBG0 {
	struct {	/* 0x1A041A6C */
		unsigned int  DETECT_SYNC_LANE0_ST                  :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DETECT_ESCAPE_LANE0_ST                :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DETECT_POST_LANE0_ST                  :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  POSITION_SYNC_LANE0_ST                :  4;		/*  3.. 6, 0x00000078 */
		unsigned int  POSITION_ESCAPE_LANE0_ST              :  4;		/*  7..10, 0x00000780 */
		unsigned int  rsv_11                                :  1;		/* 11..11, 0x00000800 */
		unsigned int  DETECT_SYNC_LANE1_ST                  :  1;		/* 12..12, 0x00001000 */
		unsigned int  DETECT_ESCAPE_LANE1_ST                :  1;		/* 13..13, 0x00002000 */
		unsigned int  DETECT_POST_LANE1_ST                  :  1;		/* 14..14, 0x00004000 */
		unsigned int  POSITION_SYNC_LANE1_ST                :  4;		/* 15..18, 0x00078000 */
		unsigned int  POSITION_ESCAPE_LANE1_ST              :  4;		/* 19..22, 0x00780000 */
		unsigned int  rsv_23                                :  1;		/* 23..23, 0x00800000 */
		unsigned int  DETECT_SYNC_LANE2_ST                  :  1;		/* 24..24, 0x01000000 */
		unsigned int  DETECT_ESCAPE_LANE2_ST                :  1;		/* 25..25, 0x02000000 */
		unsigned int  DETECT_POST_LANE2_ST                  :  1;		/* 26..26, 0x04000000 */
		unsigned int  POSITION_SYNC_LANE2_ST                :  4;		/* 27..30, 0x78000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_DETECT_DBG0 */

union SENINF2_REG_CSI2_DETECT_DBG1 {
	struct {	/* 0x1A041A70 */
		unsigned int  POSITION_ESCAPE_LANE2_ST              :  4;		/*  0.. 3, 0x0000000F */
		unsigned int  rsv_4                                 : 28;		/*  4..31, 0xFFFFFFF0 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_DETECT_DBG1 */


union SENINF2_REG_CSI2_RESYNC_MERGE_CTL {
	struct {	/* 0x1A041A74 */
		unsigned int  CPHY_LANE_RESYNC_CNT                  :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  rsv_3                                 :  5;		/*  3.. 7, 0x000000F8 */
		unsigned int  LANE_RESYNC_FLUSH_EN                  :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  LANE_RESYNC_DATAOUT_OPTION            :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  BYPASS_LANE_RESYNC                    :  1;		/* 10..10, 0x00000400 */
		unsigned int  CDPHY_SEL                             :  1;		/* 11..11, 0x00000800 */
		unsigned int  rsv_12                                : 20;		/* 12..31, 0xFFFFF000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_RESYNC_MERGE_CTL */

union SENINF2_REG_CSI2_CTRL_TRIO_MUX {
	struct {	/* 0x1A041A78 */
		unsigned int  TRIO0_MUX                             :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  TRIO1_MUX                             :  3;		/*  3.. 5, 0x00000038 */
		unsigned int  TRIO2_MUX                             :  3;		/*  6.. 8, 0x000001C0 */
		unsigned int  TRIO3_MUX                             :  3;		/*  9..11, 0x00000E00 */
		unsigned int  rsv_12                                : 20;		/* 12..31, 0xFFFFF000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_CTRL_TRIO_MUX */

union SENINF2_REG_CSI2_CTRL_TRIO_CON {
	struct {	/* 0x1A041A7C */
		unsigned int  TRIO0_LPRX_EN                         :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  TRIO0_HSRX_EN                         :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  TRIO1_LPRX_EN                         :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  TRIO1_HSRX_EN                         :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  TRIO2_LPRX_EN                         :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  TRIO2_HSRX_EN                         :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  TRIO3_LPRX_EN                         :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  TRIO3_HSRX_EN                         :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_CTRL_TRIO_CON */

union SENINF2_REG_FIX_ADDR_CPHY0_DBG {
	struct {	/* 0x1A041A80 */
		unsigned int  rsv_0                                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_COUNT_CPHY0                     :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  WORD_COUNT_OVER_FLOAT_CPHY0           :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  7;		/* 25..31, 0xFE000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_FIX_ADDR_CPHY0_DBG */

union SENINF2_REG_FIX_ADDR_CPHY1_DBG {
	struct {	/* 0x1A041A84 */
		unsigned int  rsv_0                                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_COUNT_CPHY1                     :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  WORD_COUNT_OVER_FLOAT_CPHY1           :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  7;		/* 25..31, 0xFE000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_FIX_ADDR_CPHY1_DBG */

union SENINF2_REG_FIX_ADDR_CPHY2_DBG {
	struct {	/* 0x1A041A88 */
		unsigned int  rsv_0                                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_COUNT_CPHY2                     :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  WORD_COUNT_OVER_FLOAT_CPHY2           :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  7;		/* 25..31, 0xFE000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_FIX_ADDR_CPHY2_DBG */

union SENINF2_REG_FIX_ADDR_DBG {
	struct {	/* 0x1A041A8C */
		unsigned int  rsv_0                                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_COUNT                           :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  WORD_COUNT_OVER_FLOAT                 :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  7;		/* 25..31, 0xFE000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_FIX_ADDR_DBG */

union SENINF2_REG_WIRE_STATE_DECODE_CPHY0_DBG0 {
	struct {	/* 0x1A041A90 */
		unsigned int  SYMBOL_STREAM0_CPHY0                  : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_WIRE_STATE_DECODE_CPHY0_DBG0 */

union SENINF2_REG_WIRE_STATE_DECODE_CPHY0_DBG1 {
	struct {	/* 0x1A041A94 */
		unsigned int  SYMBOL_STREAM1_CPHY0                  : 10;		/*  0.. 9, 0x000003FF */
		unsigned int  SYMBOL_STREAM_VALID_CPHY0             :  1;		/* 10..10, 0x00000400 */
		unsigned int  rsv_11                                : 21;		/* 11..31, 0xFFFFF800 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_WIRE_STATE_DECODE_CPHY0_DBG1 */

union SENINF2_REG_WIRE_STATE_DECODE_CPHY1_DBG0 {
	struct {	/* 0x1A041A98 */
		unsigned int  SYMBOL_STREAM0_CPHY1                  : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_WIRE_STATE_DECODE_CPHY1_DBG0 */

union SENINF2_REG_WIRE_STATE_DECODE_CPHY1_DBG1 {
	struct {	/* 0x1A041A9C */
		unsigned int  SYMBOL_STREAM1_CPHY1                  : 10;		/*  0.. 9, 0x000003FF */
		unsigned int  SYMBOL_STREAM_VALID_CPHY1             :  1;		/* 10..10, 0x00000400 */
		unsigned int  rsv_11                                : 21;		/* 11..31, 0xFFFFF800 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_WIRE_STATE_DECODE_CPHY1_DBG1 */

union SENINF2_REG_WIRE_STATE_DECODE_CPHY2_DBG0 {
	struct {	/* 0x1A041AA0 */
		unsigned int  SYMBOL_STREAM0_CPHY2                  : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_WIRE_STATE_DECODE_CPHY2_DBG0 */

union SENINF2_REG_WIRE_STATE_DECODE_CPHY2_DBG1 {
	struct {	/* 0x1A041AA4 */
		unsigned int  SYMBOL_STREAM1_CPHY2                  : 10;		/*  0.. 9, 0x000003FF */
		unsigned int  SYMBOL_STREAM_VALID_CPHY2             :  1;		/* 10..10, 0x00000400 */
		unsigned int  rsv_11                                : 21;		/* 11..31, 0xFFFFF800 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_WIRE_STATE_DECODE_CPHY2_DBG1 */

union SENINF2_REG_SYNC_RESYNC_CTL {
	struct {	/* 0x1A041AA8 */
		unsigned int  SYNC_DETECTION_SEL                    :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  FLUSH_VALID                           :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  rsv_4                                 : 28;		/*  4..31, 0xFFFFFFF0 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_SYNC_RESYNC_CTL */

union SENINF2_REG_POST_DETECT_CTL {
	struct {	/* 0x1A041AAC */
		unsigned int  POST_DETECT_DISABLE                   :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  POST_EN                               :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  rsv_2                                 : 30;		/*  2..31, 0xFFFFFFFC */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_POST_DETECT_CTL */

union SENINF2_REG_WIRE_STATE_DECODE_CONFIG {
	struct {	/* 0x1A041AB0 */
		unsigned int  INIT_STATE_DECODE                     :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  rsv_3                                 : 29;		/*  3..31, 0xFFFFFFF8 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_WIRE_STATE_DECODE_CONFIG */

union SENINF2_REG_CSI2_CPHY_LNRD_FSM {
	struct {	/* 0x1A041AB4 */
		unsigned int  rsv_0                                 :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  TRIO0_RX_FSM                          :  7;		/*  8..14, 0x00007F00 */
		unsigned int  rsv_15                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  TRIO1_RX_FSM                          :  7;		/* 16..22, 0x007F0000 */
		unsigned int  rsv_23                                :  1;		/* 23..23, 0x00800000 */
		unsigned int  TRIO2_RX_FSM                          :  7;		/* 24..30, 0x7F000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_CPHY_LNRD_FSM */

union SENINF2_REG_FIX_ADDR_CPHY0_DBG0 {
	struct {	/* 0x1A041AB8 */
		unsigned int  WORD_COUNT_CPHY0_DBG0                 : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_FIX_ADDR_CPHY0_DBG0 */

union SENINF2_REG_FIX_ADDR_CPHY0_DBG1 {
	struct {	/* 0x1A041ABC */
		unsigned int  WORD_COUNT_CPHY0_DBG1                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_RECORD_CPHY0_DBG0               : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_FIX_ADDR_CPHY0_DBG1 */

union SENINF2_REG_FIX_ADDR_CPHY0_DBG2 {
	struct {	/* 0x1A041AC0 */
		unsigned int  ERROR_RECORD_CPHY0_DBG1               : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_FIX_ADDR_CPHY0_DBG2 */

union SENINF2_REG_FIX_ADDR_CPHY1_DBG0 {
	struct {	/* 0x1A041AC4 */
		unsigned int  WORD_COUNT_CPHY1_DBG0                 : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_FIX_ADDR_CPHY1_DBG0 */

union SENINF2_REG_FIX_ADDR_CPHY1_DBG1 {
	struct {	/* 0x1A041AC8 */
		unsigned int  WORD_COUNT_CPHY1_DBG1                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_RECORD_CPHY1_DBG0               : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_FIX_ADDR_CPHY1_DBG1 */

union SENINF2_REG_FIX_ADDR_CPHY1_DBG2 {
	struct {	/* 0x1A041ACC */
		unsigned int  ERROR_RECORD_CPHY1_DBG1               : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_FIX_ADDR_CPHY1_DBG2 */

union SENINF2_REG_FIX_ADDR_CPHY2_DBG0 {
	struct {	/* 0x1A041AD0 */
		unsigned int  WORD_COUNT_CPHY2_DBG0                 : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_FIX_ADDR_CPHY2_DBG0 */

union SENINF2_REG_FIX_ADDR_CPHY2_DBG1 {
	struct {	/* 0x1A041AD4 */
		unsigned int  WORD_COUNT_CPHY2_DBG1                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_RECORD_CPHY2_DBG0               : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_FIX_ADDR_CPHY2_DBG1 */

union SENINF2_REG_FIX_ADDR_CPHY2_DBG2 {
	struct {	/* 0x1A041AD8 */
		unsigned int  ERROR_RECORD_CPHY2_DBG1               : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_FIX_ADDR_CPHY2_DBG2 */

union SENINF2_REG_FIX_ADDR_DBG0 {
	struct {	/* 0x1A041ADC */
		unsigned int  WORD_COUNT_DBG0                       : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_FIX_ADDR_DBG0 */

union SENINF2_REG_FIX_ADDR_DBG1 {
	struct {	/* 0x1A041AE0 */
		unsigned int  WORD_COUNT_DBG1                       : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_RECORD_DBG0                     : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_FIX_ADDR_DBG1 */

union SENINF2_REG_FIX_ADDR_DBG2 {
	struct {	/* 0x1A041AE4 */
		unsigned int  ERROR_RECORD_DBG1                     : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_FIX_ADDR_DBG2 */

union SENINF2_REG_CSI2_MODE {
	struct {	/* 0x1A041AE8 */
		unsigned int  csr_csi2_mode                         :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  csr_csi2_header_len                   :  3;		/*  8..10, 0x00000700 */
		unsigned int  rsv_11                                :  5;		/* 11..15, 0x0000F800 */
		unsigned int  csr_cphy_di_pos                       :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  csr_cphy_wc_pos                       :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_MODE */

union SENINF2_REG_CSI2_DI_EXT {
	struct {	/* 0x1A041AF0 */
		unsigned int  VC4                                   :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  DT4                                   :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  VC5                                   :  2;		/*  8.. 9, 0x00000300 */
		unsigned int  DT5                                   :  6;		/* 10..15, 0x0000FC00 */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_DI_EXT */

union SENINF2_REG_CSI2_DI_CTRL_EXT {
	struct {	/* 0x1A041AF4 */
		unsigned int  VC4_INTERLEAVING                      :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DT4_INTERLEAVING                      :  2;		/*  1.. 2, 0x00000006 */
		unsigned int  rsv_3                                 :  5;		/*  3.. 7, 0x000000F8 */
		unsigned int  VC5_INTERLEAVING                      :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  DT5_INTERLEAVING                      :  2;		/*  9..10, 0x00000600 */
		unsigned int  rsv_11                                : 21;		/* 11..31, 0xFFFFF800 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_DI_CTRL_EXT */

union SENINF2_REG_CSI2_CPHY_LOOPBACK {
	struct {	/* 0x1A041AF8 */
		unsigned int  TRIGGER_SYNC_INIT                     :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RELEASE_SYNC_INIT                     :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  rsv_2                                 : 30;		/*  2..31, 0xFFFFFFFC */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_CPHY_LOOPBACK */

union SENINF2_REG_CSI2_PROGSEQ_0 {
	struct {	/* 0x1A041B00 */
		unsigned int  PROGSEQ_S0                            :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  rsv_3                                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  PROGSEQ_S1                            :  3;		/*  4.. 6, 0x00000070 */
		unsigned int  rsv_7                                 :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  PROGSEQ_S2                            :  3;		/*  8..10, 0x00000700 */
		unsigned int  rsv_11                                :  1;		/* 11..11, 0x00000800 */
		unsigned int  PROGSEQ_S3                            :  3;		/* 12..14, 0x00007000 */
		unsigned int  rsv_15                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  PROGSEQ_S4                            :  3;		/* 16..18, 0x00070000 */
		unsigned int  rsv_19                                :  1;		/* 19..19, 0x00080000 */
		unsigned int  PROGSEQ_S5                            :  3;		/* 20..22, 0x00700000 */
		unsigned int  rsv_23                                :  1;		/* 23..23, 0x00800000 */
		unsigned int  PROGSEQ_S6                            :  3;		/* 24..26, 0x07000000 */
		unsigned int  rsv_27                                :  1;		/* 27..27, 0x08000000 */
		unsigned int  PROGSEQ_S7                            :  3;		/* 28..30, 0x70000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_PROGSEQ_0 */

union SENINF2_REG_CSI2_PROGSEQ_1 {
	struct {	/* 0x1A041B04 */
		unsigned int  PROGSEQ_S8                            :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  rsv_3                                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  PROGSEQ_S9                            :  3;		/*  4.. 6, 0x00000070 */
		unsigned int  rsv_7                                 :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  PROGSEQ_S10                           :  3;		/*  8..10, 0x00000700 */
		unsigned int  rsv_11                                :  1;		/* 11..11, 0x00000800 */
		unsigned int  PROGSEQ_S11                           :  3;		/* 12..14, 0x00007000 */
		unsigned int  rsv_15                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  PROGSEQ_S12                           :  3;		/* 16..18, 0x00070000 */
		unsigned int  rsv_19                                :  1;		/* 19..19, 0x00080000 */
		unsigned int  PROGSEQ_S13                           :  3;		/* 20..22, 0x00700000 */
		unsigned int  rsv_23                                :  9;		/* 23..31, 0xFF800000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_PROGSEQ_1 */

union SENINF2_REG_CSI2_INT_EN_EXT {
	struct {	/* 0x1A041B10 */
		unsigned int  rsv_0                                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DPHY0_RESYNC_FIFO_OVERFLOW            :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DPHY1_RESYNC_FIFO_OVERFLOW            :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  DPHY2_RESYNC_FIFO_OVERFLOW            :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  DPHY3_RESYNC_FIFO_OVERFLOW            :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  rsv_5                                 :  3;		/*  5.. 7, 0x000000E0 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO0                 :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO1                 :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO2                 :  1;		/* 10..10, 0x00000400 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO3                 :  1;		/* 11..11, 0x00000800 */
		unsigned int  rsv_12                                : 19;		/* 12..30, 0x7FFFF000 */
		unsigned int  INT_WCLR_EN                           :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_INT_EN_EXT */

union SENINF2_REG_CSI2_INT_STATUS_EXT {
	struct {	/* 0x1A041B14 */
		unsigned int  rsv_0                                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DPHY0_RESYNC_FIFO_OVERFLOW_STA        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DPHY1_RESYNC_FIFO_OVERFLOW_STA        :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  DPHY2_RESYNC_FIFO_OVERFLOW_STA        :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  DPHY3_RESYNC_FIFO_OVERFLOW_STA        :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  rsv_5                                 :  3;		/*  5.. 7, 0x000000E0 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO0                 :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO1                 :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO2                 :  1;		/* 10..10, 0x00000400 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO3                 :  1;		/* 11..11, 0x00000800 */
		unsigned int  rsv_12                                : 20;		/* 12..31, 0xFFFFF000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_INT_STATUS_EXT */

union SENINF2_REG_CSI2_CPHY_FIX_POINT_RST {
	struct {	/* 0x1A041B18 */
		unsigned int  CPHY_FIX_POINT_RST                    :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  CPHY_FIX_POINT_RST_MODE               :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  rsv_2                                 : 30;		/*  2..31, 0xFFFFFFFC */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_CPHY_FIX_POINT_RST */

union SENINF2_REG_CSI2_RLR3_CON0 {
	struct {	/* 0x1A041B1C */
		unsigned int  RLR3_PRBS_PATTERN_SEL                 :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  RLR3_PRBS_SEED_0                      :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  RLR3_PRBS_SEED_1                      :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  RLR3_PRBS_SEED_2                      :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_RLR3_CON0 */


union SENINF2_REG_CSI2_DPHY_SYNC {
	struct {	/* 0x1A041B20 */
		unsigned int  SYNC_SEQ_MASK_0                       : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  SYNC_SEQ_PAT_0                        : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_DPHY_SYNC */

union SENINF2_REG_CSI2_DESKEW_SYNC {
	struct {	/* 0x1A041B24 */
		unsigned int  SYNC_SEQ_MASK_1                       : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  SYNC_SEQ_PAT_1                        : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_DESKEW_SYNC */

union SENINF2_REG_CSI2_DETECT_DBG2 {
	struct {	/* 0x1A041B28 */
		unsigned int  DETECT_SYNC_LANE3_ST                  :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DETECT_ESCAPE_LANE3_ST                :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DETECT_POST_LANE3_ST                  :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  POSITION_SYNC_LANE3_ST                :  4;		/*  3.. 6, 0x00000078 */
		unsigned int  POSITION_ESCAPE_LANE3_ST              :  4;		/*  7..10, 0x00000780 */
		unsigned int  rsv_11                                : 21;		/* 11..31, 0xFFFFF800 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_DETECT_DBG2 */

union SENINF2_REG_FIX_ADDR_CPHY3_DBG0 {
	struct {	/* 0x1A041B30 */
		unsigned int  WORD_COUNT_CPHY3_DBG0                 : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_FIX_ADDR_CPHY3_DBG0 */

union SENINF2_REG_FIX_ADDR_CPHY3_DBG1 {
	struct {	/* 0x1A041B34 */
		unsigned int  WORD_COUNT_CPHY3_DBG1                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_RECORD_CPHY3_DBG0               : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_FIX_ADDR_CPHY3_DBG1 */

union SENINF2_REG_FIX_ADDR_CPHY3_DBG2 {
	struct {	/* 0x1A041B38 */
		unsigned int  ERROR_RECORD_CPHY3_DBG1               : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_FIX_ADDR_CPHY3_DBG2 */

union SENINF2_REG_CSI2_DI_EXT_2 {
	struct {	/* 0x1A041B3C */
		unsigned int  VC6                                   :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  DT6                                   :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  VC7                                   :  2;		/*  8.. 9, 0x00000300 */
		unsigned int  DT7                                   :  6;		/* 10..15, 0x0000FC00 */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_DI_EXT_2 */

union SENINF2_REG_CSI2_DI_CTRL_EXT_2 {
	struct {	/* 0x1A041B40 */
		unsigned int  VC6_INTERLEAVING                      :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DT6_INTERLEAVING                      :  2;		/*  1.. 2, 0x00000006 */
		unsigned int  rsv_3                                 :  5;		/*  3.. 7, 0x000000F8 */
		unsigned int  VC7_INTERLEAVING                      :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  DT7_INTERLEAVING                      :  2;		/*  9..10, 0x00000600 */
		unsigned int  rsv_11                                : 21;		/* 11..31, 0xFFFFF800 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_CSI2_DI_CTRL_EXT_2 */

union SENINF2_REG_WIRE_STATE_DECODE_CPHY3_DBG0 {
	struct {	/* 0x1A041B44 */
		unsigned int  SYMBOL_STREAM0_CPHY3                  : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_WIRE_STATE_DECODE_CPHY3_DBG0 */

union SENINF2_REG_WIRE_STATE_DECODE_CPHY3_DBG1 {
	struct {	/* 0x1A041B48 */
		unsigned int  SYMBOL_STREAM1_CPHY3                  : 10;		/*  0.. 9, 0x000003FF */
		unsigned int  SYMBOL_STREAM_VALID_CPHY3             :  1;		/* 10..10, 0x00000400 */
		unsigned int  rsv_11                                : 21;		/* 11..31, 0xFFFFF800 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_WIRE_STATE_DECODE_CPHY3_DBG1 */

union SENINF2_REG_MUX_CTRL {
	struct {	/* 0x1A041D00 */
		unsigned int  SENINF_MUX_SW_RST                     :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  SENINF_IRQ_SW_RST                     :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  rsv_2                                 :  2;		/*  2.. 3, 0x0000000C */
		unsigned int  SENINF_MUX_RDY_MODE                   :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  SENINF_MUX_RDY_VALUE                  :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  rsv_6                                 :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  SENINF_HSYNC_MASK                     :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  SENINF_PIX_SEL                        :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  SENINF_VSYNC_POL                      :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  SENINF_HSYNC_POL                      :  1;		/* 10..10, 0x00000400 */
		unsigned int  OVERRUN_RST_EN                        :  1;		/* 11..11, 0x00000800 */
		unsigned int  SENINF_SRC_SEL                        :  4;		/* 12..15, 0x0000F000 */
		unsigned int  FIFO_PUSH_EN                          :  6;		/* 16..21, 0x003F0000 */
		unsigned int  FIFO_FLUSH_EN                         :  6;		/* 22..27, 0x0FC00000 */
		unsigned int  FIFO_FULL_WR_EN                       :  2;		/* 28..29, 0x30000000 */
		unsigned int  CROP_EN                               :  1;		/* 30..30, 0x40000000 */
		unsigned int  SENINF_MUX_EN                         :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_MUX_CTRL */

union SENINF2_REG_MUX_INTEN {
	struct {	/* 0x1A041D04 */
		unsigned int  SENINF_OVERRUN_IRQ_EN                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  SENINF_CRCERR_IRQ_EN                  :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  SENINF_FSMERR_IRQ_EN                  :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  SENINF_VSIZEERR_IRQ_EN                :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  SENINF_HSIZEERR_IRQ_EN                :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  SENINF_SENSOR_VSIZEERR_IRQ_EN         :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  SENINF_SENSOR_HSIZEERR_IRQ_EN         :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  rsv_7                                 : 24;		/*  7..30, 0x7FFFFF80 */
		unsigned int  SENINF_IRQ_CLR_SEL                    :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_MUX_INTEN */

union SENINF2_REG_MUX_INTSTA {
	struct {	/* 0x1A041D08 */
		unsigned int  SENINF_OVERRUN_IRQ_STA                :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  SENINF_CRCERR_IRQ_STA                 :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  SENINF_FSMERR_IRQ_STA                 :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  SENINF_VSIZEERR_IRQ_STA               :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  SENINF_HSIZEERR_IRQ_STA               :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  SENINF_SENSOR_VSIZEERR_IRQ_STA        :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  SENINF_SENSOR_HSIZEERR_IRQ_STA        :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  rsv_7                                 : 25;		/*  7..31, 0xFFFFFF80 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_MUX_INTSTA */

union SENINF2_REG_MUX_SIZE {
	struct {	/* 0x1A041D0C */
		unsigned int  SENINF_VSIZE                          : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  SENINF_HSIZE                          : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_MUX_SIZE */

union SENINF2_REG_MUX_DEBUG_1 {
	struct {	/* 0x1A041D10 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_MUX_DEBUG_1 */

union SENINF2_REG_MUX_DEBUG_2 {
	struct {	/* 0x1A041D14 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_MUX_DEBUG_2 */

union SENINF2_REG_MUX_DEBUG_3 {
	struct {	/* 0x1A041D18 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_MUX_DEBUG_3 */

union SENINF2_REG_MUX_DEBUG_4 {
	struct {	/* 0x1A041D1C */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_MUX_DEBUG_4 */

union SENINF2_REG_MUX_DEBUG_5 {
	struct {	/* 0x1A041D20 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_MUX_DEBUG_5 */

union SENINF2_REG_MUX_DEBUG_6 {
	struct {	/* 0x1A041D24 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_MUX_DEBUG_6 */

union SENINF2_REG_MUX_DEBUG_7 {
	struct {	/* 0x1A041D28 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_MUX_DEBUG_7 */

union SENINF2_REG_MUX_SPARE {
	struct {	/* 0x1A041D2C */
		unsigned int  rsv_0                                 :  9;		/*  0.. 8, 0x000001FF */
		unsigned int  SENINF_CRC_SEL                        :  2;		/*  9..10, 0x00000600 */
		unsigned int  SENINF_VCNT_SEL                       :  2;		/* 11..12, 0x00001800 */
		unsigned int  SENINF_FIFO_FULL_SEL                  :  1;		/* 13..13, 0x00002000 */
		unsigned int  SENINF_SPARE                          :  6;		/* 14..19, 0x000FC000 */
		unsigned int  rsv_20                                : 12;		/* 20..31, 0xFFF00000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_MUX_SPARE */

union SENINF2_REG_MUX_DATA {
	struct {	/* 0x1A041D30 */
		unsigned int  SENINF_DATA0                          : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  SENINF_DATA1                          : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_MUX_DATA */

union SENINF2_REG_MUX_DATA_CNT {
	struct {	/* 0x1A041D34 */
		unsigned int  SENINF_DATA_CNT                       : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_MUX_DATA_CNT */

union SENINF2_REG_MUX_CROP {
	struct {	/* 0x1A041D38 */
		unsigned int  SENINF_CROP_X1                        : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  SENINF_CROP_X2                        : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_MUX_CROP */

union SENINF2_REG_MUX_CTRL_EXT {
	struct {	/* 0x1A041D3C */
		unsigned int  SENINF_SRC_SEL_EXT                    :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  rsv_2                                 :  2;		/*  2.. 3, 0x0000000C */
		unsigned int  SENINF_PIX_SEL_EXT                    :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  rsv_5                                 : 27;		/*  5..31, 0xFFFFFFE0 */
	} Bits;
	unsigned int Raw;
};	/* SENINF2_MUX_CTRL_EXT */

union SENINF3_REG_CTRL {
	struct {	/* 0x1A042200 */
		unsigned int  SENINF_EN                             :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  NCSI2_SW_RST                          :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  OCSI2_SW_RST                          :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  CCIR_SW_RST                           :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  CKGEN_SW_RST                          :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  TEST_MODEL_SW_RST                     :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  SCAM_SW_RST                           :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  CSI2_SW_RST                           :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  CSI3_SW_RST                           :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  rsv_9                                 :  3;		/*  9..11, 0x00000E00 */
		unsigned int  SENINF_SRC_SEL                        :  4;		/* 12..15, 0x0000F000 */
		unsigned int  rsv_16                                :  4;		/* 16..19, 0x000F0000 */
		unsigned int  SENINF_DEBUG_SEL                      :  4;		/* 20..23, 0x00F00000 */
		unsigned int  rsv_24                                :  4;		/* 24..27, 0x0F000000 */
		unsigned int  PAD2CAM_DATA_SEL                      :  3;		/* 28..30, 0x70000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CTRL */

union SENINF3_REG_CTRL_EXT {
	struct {	/* 0x1A042204 */
		unsigned int  SENINF_OCSI2_IP_EN                    :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  SENINF_TESTMDL_IP_EN                  :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  rsv_2                                 :  2;		/*  2.. 3, 0x0000000C */
		unsigned int  SENINF_SCAM_IP_EN                     :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  SENINF_NCSI2_IP_EN                    :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  SENINF_CSI2_IP_EN                     :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  SENINF_CSI3_IP_EN                     :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  rsv_8                                 :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  SENINF_SRC_SEL_EXT                    :  2;		/* 16..17, 0x00030000 */
		unsigned int  rsv_18                                : 14;		/* 18..31, 0xFFFC0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CTRL_EXT */

union SENINF3_REG_ASYNC_CTRL {
	struct {	/* 0x1A042208 */
		unsigned int  SENINF_ASYNC_FIFO_RST                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  SENINF_HSYNC_MASK                     :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  SENINF_VSYNC_POL                      :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  SENINF_HSYNC_POL                      :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  rsv_4                                 : 12;		/*  4..15, 0x0000FFF0 */
		unsigned int  FIFO_PUSH_EN                          :  6;		/* 16..21, 0x003F0000 */
		unsigned int  rsv_22                                :  2;		/* 22..23, 0x00C00000 */
		unsigned int  FIFO_FLUSH_EN                         :  6;		/* 24..29, 0x3F000000 */
		unsigned int  rsv_30                                :  2;		/* 30..31, 0xC0000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_ASYNC_CTRL */

union SENINF_REG_TG3_PH_CNT {
	struct {	/* 0x1A042600 */
		unsigned int  TGCLK_SEL                             :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  CLKFL_POL                             :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  rsv_3                                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  EXT_RST                               :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  EXT_PWRDN                             :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  PAD_PCLK_INV                          :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  CAM_PCLK_INV                          :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  rsv_8                                 : 20;		/*  8..27, 0x0FFFFF00 */
		unsigned int  CLKPOL                                :  1;		/* 28..28, 0x10000000 */
		unsigned int  ADCLK_EN                              :  1;		/* 29..29, 0x20000000 */
		unsigned int  rsv_30                                :  1;		/* 30..30, 0x40000000 */
		unsigned int  PCEN                                  :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TG3_PH_CNT */

union SENINF_REG_TG3_SEN_CK {
	struct {	/* 0x1A042604 */
		unsigned int  CLKFL                                 :  6;		/*  0.. 5, 0x0000003F */
		unsigned int  rsv_6                                 :  2;		/*  6.. 7, 0x000000C0 */
		unsigned int  CLKRS                                 :  6;		/*  8..13, 0x00003F00 */
		unsigned int  rsv_14                                :  2;		/* 14..15, 0x0000C000 */
		unsigned int  CLKCNT                                :  6;		/* 16..21, 0x003F0000 */
		unsigned int  rsv_22                                : 10;		/* 22..31, 0xFFC00000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TG3_SEN_CK */

union SENINF_REG_TG3_TM_CTL {
	struct {	/* 0x1A042608 */
		unsigned int  TM_EN                                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  TM_RST                                :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  TM_FMT                                :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  rsv_3                                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  TM_PAT                                :  4;		/*  4.. 7, 0x000000F0 */
		unsigned int  TM_VSYNC                              :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  TM_DUMMYPXL                           :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  rsv_24                                :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TG3_TM_CTL */

union SENINF_REG_TG3_TM_SIZE {
	struct {	/* 0x1A04260C */
		unsigned int  TM_PXL                                : 13;		/*  0..12, 0x00001FFF */
		unsigned int  rsv_13                                :  3;		/* 13..15, 0x0000E000 */
		unsigned int  TM_LINE                               : 14;		/* 16..29, 0x3FFF0000 */
		unsigned int  rsv_30                                :  2;		/* 30..31, 0xC0000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TG3_TM_SIZE */

union SENINF_REG_TG3_TM_CLK {
	struct {	/* 0x1A042610 */
		unsigned int  TM_CLK_CNT                            :  4;		/*  0.. 3, 0x0000000F */
		unsigned int  rsv_4                                 : 12;		/*  4..15, 0x0000FFF0 */
		unsigned int  TM_CLRBAR_OFT                         : 10;		/* 16..25, 0x03FF0000 */
		unsigned int  rsv_26                                :  2;		/* 26..27, 0x0C000000 */
		unsigned int  TM_CLRBAR_IDX                         :  3;		/* 28..30, 0x70000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TG3_TM_CLK */

union SENINF_REG_TG3_TM_STP {
	struct {	/* 0x1A042614 */
		unsigned int  TG1_TM_STP                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TG3_TM_STP */

union MIPI_REG_RX_CON24_CSI2 {
	struct {	/* 0x1A042824 */
		unsigned int  CSI0_BIST_NUM                         :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  CSI0_BIST_EN                          :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  rsv_3                                 :  2;		/*  3.. 4, 0x00000018 */
		unsigned int  CSI0_BIST_FIX_PAT                     :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  CSI0_BIST_CLK_SEL                     :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  CSI0_BIST_CLK4X_SEL                   :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  CSI0_BIST_TERM_DELAY                  :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  CSI0_BIST_SETTLE_DELAY                :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  CSI0_BIST_LN0_MUX                     :  2;		/* 24..25, 0x03000000 */
		unsigned int  CSI0_BIST_LN1_MUX                     :  2;		/* 26..27, 0x0C000000 */
		unsigned int  CSI0_BIST_LN2_MUX                     :  2;		/* 28..29, 0x30000000 */
		unsigned int  CSI0_BIST_LN3_MUX                     :  2;		/* 30..31, 0xC0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON24_CSI2 */

union MIPI_REG_RX_CON28_CSI2 {
	struct {	/* 0x1A042828 */
		unsigned int  CSI0_BIST_START                       :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  CSI0_BIST_DATA_OK                     :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  CSI0_BIST_HS_FSM_OK                   :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  CSI0_BIST_LANE_FSM_OK                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  CSI0_BIST_CSI2_DATA_OK                :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  rsv_5                                 : 27;		/*  5..31, 0xFFFFFFE0 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON28_CSI2 */

union MIPI_REG_RX_CON34_CSI2 {
	struct {	/* 0x1A042834 */
		unsigned int  BIST_MODE                             :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  rsv_1                                 : 21;		/*  1..21, 0x003FFFFE */
		unsigned int  CSI0_BIST_HSDET_MUX                   :  2;		/* 22..23, 0x00C00000 */
		unsigned int  CSI0_BIST_LN4_MUX                     :  2;		/* 24..25, 0x03000000 */
		unsigned int  CSI0_BIST_LN5_MUX                     :  2;		/* 26..27, 0x0C000000 */
		unsigned int  CSI0_BIST_LN6_MUX                     :  2;		/* 28..29, 0x30000000 */
		unsigned int  CSI0_BIST_LN7_MUX                     :  2;		/* 30..31, 0xC0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON34_CSI2 */

union MIPI_REG_RX_CON38_CSI2 {
	struct {	/* 0x1A042838 */
		unsigned int  MIPI_RX_SW_CTRL_MODE                  :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  MIPI_RX_SW_CAL_MODE                   :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  MIPI_RX_HW_CAL_START                  :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  MIPI_RX_HW_CAL_OPTION                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  MIPI_RX_SW_RST                        :  5;		/*  4.. 8, 0x000001F0 */
		unsigned int  MIPI_RX_SW_CPHY_TX_MODE               :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  MIPI_RX_SW_CPHY_RX_MODE               :  1;		/* 10..10, 0x00000400 */
		unsigned int  rsv_11                                :  5;		/* 11..15, 0x0000F800 */
		unsigned int  rg_ckphase_trio0                      :  5;		/* 16..20, 0x001F0000 */
		unsigned int  rsv_21                                :  1;		/* 21..21, 0x00200000 */
		unsigned int  rg_ckphase_trio1                      :  5;		/* 22..26, 0x07C00000 */
		unsigned int  rg_ckphase_trio2                      :  5;		/* 27..31, 0xF8000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON38_CSI2 */

union MIPI_REG_RX_CON3C_CSI2 {
	struct {	/* 0x1A04283C */
		unsigned int  MIPI_RX_SW_CTRL_                      : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON3C_CSI2 */

union MIPI_REG_RX_CON7C_CSI2 {
	struct {	/* 0x1A04287C */
		unsigned int  DA_CSI0_LNRD0_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DA_CSI0_LNRD0_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DA_CSI0_LNRD0_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON7C_CSI2 */

union MIPI_REG_RX_CON80_CSI2 {
	struct {	/* 0x1A042880 */
		unsigned int  DA_CSI0_LNRD1_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DA_CSI0_LNRD1_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DA_CSI0_LNRD1_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON80_CSI2 */

union MIPI_REG_RX_CON84_CSI2 {
	struct {	/* 0x1A042884 */
		unsigned int  DA_CSI0_LNRD2_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DA_CSI0_LNRD2_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DA_CSI0_LNRD2_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON84_CSI2 */

union MIPI_REG_RX_CON88_CSI2 {
	struct {	/* 0x1A042888 */
		unsigned int  DA_CSI0_LNRD3_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DA_CSI0_LNRD3_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DA_CSI0_LNRD3_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON88_CSI2 */

union MIPI_REG_RX_CON8C_CSI2 {
	struct {	/* 0x1A04288C */
		unsigned int  RG_CSI0_LNRD0_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0_LNRD0_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0_LNRD0_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON8C_CSI2 */

union MIPI_REG_RX_CON90_CSI2 {
	struct {	/* 0x1A042890 */
		unsigned int  RG_CSI0_LNRD1_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0_LNRD1_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0_LNRD1_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON90_CSI2 */

union MIPI_REG_RX_CON94_CSI2 {
	struct {	/* 0x1A042894 */
		unsigned int  RG_CSI0_LNRD2_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0_LNRD2_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0_LNRD2_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON94_CSI2 */

union MIPI_REG_RX_CON98_CSI2 {
	struct {	/* 0x1A042898 */
		unsigned int  RG_CSI0_LNRD3_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0_LNRD3_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0_LNRD3_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON98_CSI2 */

union MIPI_REG_RX_CONA0_CSI2 {
	struct {	/* 0x1A0428A0 */
		unsigned int  RG_CSI0_LNRC_HSRX_DELAY_EN            :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0_LNRC_HSRX_DELAY_APPLY         :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0_LNRC_HSRX_DELAY_CODE          :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONA0_CSI2 */

union MIPI_REG_RX_CONB0_CSI2 {
	struct {	/* 0x1A0428B0 */
		unsigned int  Delay_APPLY_MODE                      :  4;		/*  0.. 3, 0x0000000F */
		unsigned int  rsv_4                                 :  3;		/*  4.. 6, 0x00000070 */
		unsigned int  DESKEW_SW_RST                         :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  DESKEW_TRIGGER_MODE                   :  3;		/*  8..10, 0x00000700 */
		unsigned int  rsv_11                                :  1;		/* 11..11, 0x00000800 */
		unsigned int  DESKEW_ACC_MODE                       :  4;		/* 12..15, 0x0000F000 */
		unsigned int  DESKEW_CSI2_RST_ENABLE                :  1;		/* 16..16, 0x00010000 */
		unsigned int  rsv_17                                : 13;		/* 17..29, 0x3FFE0000 */
		unsigned int  DESKEW_IP_SEL                         :  1;		/* 30..30, 0x40000000 */
		unsigned int  DESKEW_ENABLE                         :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONB0_CSI2 */

union MIPI_REG_RX_CONB4_CSI2 {
	struct {	/* 0x1A0428B4 */
		unsigned int  SYNC_CODE_MASK                        : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  EXPECTED_SYNC_CODE                    : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONB4_CSI2 */

union MIPI_REG_RX_CONB8_CSI2 {
	struct {	/* 0x1A0428B8 */
		unsigned int  DESKEW_SETUP_TIME                     :  4;		/*  0.. 3, 0x0000000F */
		unsigned int  rsv_4                                 :  4;		/*  4.. 7, 0x000000F0 */
		unsigned int  DESKEW_HOLD_TIME                      :  4;		/*  8..11, 0x00000F00 */
		unsigned int  rsv_12                                :  4;		/* 12..15, 0x0000F000 */
		unsigned int  DESKEW_TIME_OUT                       :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  DESKEW_TIME_OUT_EN                    :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  7;		/* 25..31, 0xFE000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONB8_CSI2 */

union MIPI_REG_RX_CONBC_CSI2 {
	struct {	/* 0x1A0428BC */
		unsigned int  DESKEW_DETECTION_MODE                 :  4;		/*  0.. 3, 0x0000000F */
		unsigned int  rsv_4                                 :  4;		/*  4.. 7, 0x000000F0 */
		unsigned int  DESKEW_DETECTION_CNT                  :  7;		/*  8..14, 0x00007F00 */
		unsigned int  rsv_15                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  DESKEW_DELAY_APPLY_MODE               :  4;		/* 16..19, 0x000F0000 */
		unsigned int  rsv_20                                :  4;		/* 20..23, 0x00F00000 */
		unsigned int  DESKEW_LANE_NUMBER                    :  2;		/* 24..25, 0x03000000 */
		unsigned int  rsv_26                                :  6;		/* 26..31, 0xFC000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONBC_CSI2 */

union MIPI_REG_RX_CONC0_CSI2 {
	struct {	/* 0x1A0428C0 */
		unsigned int  DESKEW_INTERRUPT_ENABLE               : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  rsv_16                                : 15;		/* 16..30, 0x7FFF0000 */
		unsigned int  DESKEW_INTERRUPT_W1C_EN               :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONC0_CSI2 */

union MIPI_REG_RX_CONC4_CSI2 {
	struct {	/* 0x1A0428C4 */
		unsigned int  DESKEW_INTERRUPT_STATUS               : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONC4_CSI2 */

union MIPI_REG_RX_CONC8_CSI2 {
	struct {	/* 0x1A0428C8 */
		unsigned int  DESKEW_DEBUG_MUX_SELECT               :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONC8_CSI2 */

union MIPI_REG_RX_CONCC_CSI2 {
	struct {	/* 0x1A0428CC */
		unsigned int  DESKEW_DEBUG_OUTPUTS                  : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONCC_CSI2 */

union MIPI_REG_RX_COND0_CSI2 {
	struct {	/* 0x1A0428D0 */
		unsigned int  DESKEW_DELAY_LENGTH                   :  6;		/*  0.. 5, 0x0000003F */
		unsigned int  rsv_6                                 : 26;		/*  6..31, 0xFFFFFFC0 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_COND0_CSI2 */

union SENINF3_REG_CSI2_CTL {
	struct {	/* 0x1A042A00 */
		unsigned int  DATA_LANE0_EN                         :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DATA_LANE1_EN                         :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DATA_LANE2_EN                         :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  DATA_LANE3_EN                         :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  CLOCK_LANE_EN                         :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  ECC_EN                                :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  CRC_EN                                :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  HSRX_DET_EN                           :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  HS_PRPR_EN                            :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  HS_END_EN                             :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  rsv_10                                :  2;		/* 10..11, 0x00000C00 */
		unsigned int  GENERIC_LONG_PACKET_EN                :  1;		/* 12..12, 0x00001000 */
		unsigned int  IMAGE_PACKET_EN                       :  1;		/* 13..13, 0x00002000 */
		unsigned int  BYTE2PIXEL_EN                         :  1;		/* 14..14, 0x00004000 */
		unsigned int  VS_TYPE                               :  1;		/* 15..15, 0x00008000 */
		unsigned int  ED_SEL                                :  1;		/* 16..16, 0x00010000 */
		unsigned int  rsv_17                                :  1;		/* 17..17, 0x00020000 */
		unsigned int  FLUSH_MODE                            :  2;		/* 18..19, 0x000C0000 */
		unsigned int  rsv_20                                :  5;		/* 20..24, 0x01F00000 */
		unsigned int  HS_TRAIL_EN                           :  1;		/* 25..25, 0x02000000 */
		unsigned int  rsv_26                                :  1;		/* 26..26, 0x04000000 */
		unsigned int  CLOCK_HS_OPTION                       :  1;		/* 27..27, 0x08000000 */
		unsigned int  VS_OUT_CYCLE_NUMBER                   :  2;		/* 28..29, 0x30000000 */
		unsigned int  rsv_30                                :  2;		/* 30..31, 0xC0000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_CTL */

union SENINF3_REG_CSI2_LNRC_TIMING {
	struct {	/* 0x1A042A04 */
		unsigned int  CLOCK_TERM_PARAMETER                  :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  CLOCK_SETTLE_PARAMETER                :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_LNRC_TIMING */

union SENINF3_REG_CSI2_LNRD_TIMING {
	struct {	/* 0x1A042A08 */
		unsigned int  DATA_TERM_PARAMETER                   :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  DATA_SETTLE_PARAMETER                 :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_LNRD_TIMING */

union SENINF3_REG_CSI2_DPCM {
	struct {	/* 0x1A042A0C */
		unsigned int  DPCM_MODE                             :  4;		/*  0.. 3, 0x0000000F */
		unsigned int  rsv_4                                 :  3;		/*  4.. 6, 0x00000070 */
		unsigned int  DI_30_DPCM_EN                         :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  DI_31_DPCM_EN                         :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  DI_32_DPCM_EN                         :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  DI_33_DPCM_EN                         :  1;		/* 10..10, 0x00000400 */
		unsigned int  DI_34_DPCM_EN                         :  1;		/* 11..11, 0x00000800 */
		unsigned int  DI_35_DPCM_EN                         :  1;		/* 12..12, 0x00001000 */
		unsigned int  DI_36_DPCM_EN                         :  1;		/* 13..13, 0x00002000 */
		unsigned int  DI_37_DPCM_EN                         :  1;		/* 14..14, 0x00004000 */
		unsigned int  DI_2A_DPCM_EN                         :  1;		/* 15..15, 0x00008000 */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_DPCM */

union SENINF3_REG_CSI2_INT_EN {
	struct {	/* 0x1A042A10 */
		unsigned int  ERR_FRAME_SYNC                        :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  ERR_ID                                :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  ERR_ECC_NO_ERROR                      :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  ERR_ECC_CORRECTED                     :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  ERR_ECC_DOUBLE                        :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  ERR_CRC                               :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  ERR_CRC_NO_ERROR                      :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  ERR_MULTI_LANE_SYNC                   :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD0                 :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD1                 :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD2                 :  1;		/* 10..10, 0x00000400 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD3                 :  1;		/* 11..11, 0x00000800 */
		unsigned int  FS                                    :  1;		/* 12..12, 0x00001000 */
		unsigned int  LS                                    :  1;		/* 13..13, 0x00002000 */
		unsigned int  GS                                    :  1;		/* 14..14, 0x00004000 */
		unsigned int  FE                                    :  1;		/* 15..15, 0x00008000 */
		unsigned int  ERR_FRAME_SYNC_S0                     :  1;		/* 16..16, 0x00010000 */
		unsigned int  ERR_FRAME_SYNC_S1                     :  1;		/* 17..17, 0x00020000 */
		unsigned int  ERR_FRAME_SYNC_S2                     :  1;		/* 18..18, 0x00040000 */
		unsigned int  ERR_FRAME_SYNC_S3                     :  1;		/* 19..19, 0x00080000 */
		unsigned int  ERR_FRAME_SYNC_S4                     :  1;		/* 20..20, 0x00100000 */
		unsigned int  ERR_FRAME_SYNC_S5                     :  1;		/* 21..21, 0x00200000 */
		unsigned int  ERR_LANE_RESYNC                       :  1;		/* 22..22, 0x00400000 */
		unsigned int  ERR_FRAME_SYNC_S6                     :  1;		/* 23..23, 0x00800000 */
		unsigned int  ERR_FRAME_SYNC_S7                     :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  1;		/* 25..25, 0x02000000 */
		unsigned int  TRIO0_ESCAPE_CODE_DETECT              :  1;		/* 26..26, 0x04000000 */
		unsigned int  TRIO1_ESCAPE_CODE_DETECT              :  1;		/* 27..27, 0x08000000 */
		unsigned int  TRIO2_ESCAPE_CODE_DETECT              :  1;		/* 28..28, 0x10000000 */
		unsigned int  TRIO3_ESCAPE_CODE_DETECT              :  1;		/* 29..29, 0x20000000 */
		unsigned int  MERGE_FIFO_AF                         :  1;		/* 30..30, 0x40000000 */
		unsigned int  INT_WCLR_EN                           :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_INT_EN */

union SENINF3_REG_CSI2_INT_STATUS {
	struct {	/* 0x1A042A14 */
		unsigned int  ERR_FRAME_SYNC_STA                    :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  ERR_ID_STA                            :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  ERR_ECC_NO_ERROR_STA                  :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  ERR_ECC_CORRECTED_STA                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  ERR_ECC_DOUBLE_STA                    :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  ERR_CRC_STA                           :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  rsv_6                                 :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  ERR_MULTI_LANE_SYNC_STA               :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD0_STA             :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD1_STA             :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD2_STA             :  1;		/* 10..10, 0x00000400 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD3_STA             :  1;		/* 11..11, 0x00000800 */
		unsigned int  FS_STA                                :  1;		/* 12..12, 0x00001000 */
		unsigned int  LS_STA                                :  1;		/* 13..13, 0x00002000 */
		unsigned int  GS_STA                                :  1;		/* 14..14, 0x00004000 */
		unsigned int  FE_STA                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  ERR_FRAME_SYNC_S0_STA                 :  1;		/* 16..16, 0x00010000 */
		unsigned int  ERR_FRAME_SYNC_S1_STA                 :  1;		/* 17..17, 0x00020000 */
		unsigned int  ERR_FRAME_SYNC_S2_STA                 :  1;		/* 18..18, 0x00040000 */
		unsigned int  ERR_FRAME_SYNC_S3_STA                 :  1;		/* 19..19, 0x00080000 */
		unsigned int  ERR_FRAME_SYNC_S4_STA                 :  1;		/* 20..20, 0x00100000 */
		unsigned int  ERR_FRAME_SYNC_S5_STA                 :  1;		/* 21..21, 0x00200000 */
		unsigned int  ERR_LANE_RESYNC_STA                   :  1;		/* 22..22, 0x00400000 */
		unsigned int  ERR_FRAME_SYNC_S6_STA                 :  1;		/* 23..23, 0x00800000 */
		unsigned int  ERR_FRAME_SYNC_S7_STA                 :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  1;		/* 25..25, 0x02000000 */
		unsigned int  TRIO0_ESCAPE_CODE_DETECT_STA          :  1;		/* 26..26, 0x04000000 */
		unsigned int  TRIO1_ESCAPE_CODE_DETECT_STA          :  1;		/* 27..27, 0x08000000 */
		unsigned int  TRIO2_ESCAPE_CODE_DETECT_STA          :  1;		/* 28..28, 0x10000000 */
		unsigned int  TRIO3_ESCAPE_CODE_DETECT_STA          :  1;		/* 29..29, 0x20000000 */
		unsigned int  MERGE_FIFO_AF                         :  1;		/* 30..30, 0x40000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_INT_STATUS */

union SENINF3_REG_CSI2_DGB_SEL {
	struct {	/* 0x1A042A18 */
		unsigned int  DEBUG_SEL                             :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  rsv_8                                 : 23;		/*  8..30, 0x7FFFFF00 */
		unsigned int  DEBUG_EN                              :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_DGB_SEL */

union SENINF3_REG_CSI2_DBG_PORT {
	struct {	/* 0x1A042A1C */
		unsigned int  CTL_DBG_PORT                          : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_DBG_PORT */

union SENINF3_REG_CSI2_SPARE0 {
	struct {	/* 0x1A042A20 */
		unsigned int  SPARE0                                : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_SPARE0 */

union SENINF3_REG_CSI2_SPARE1 {
	struct {	/* 0x1A042A24 */
		unsigned int  SPARE1                                : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_SPARE1 */

union SENINF3_REG_CSI2_LNRC_FSM {
	struct {	/* 0x1A042A28 */
		unsigned int  LNRC_RX_FSM                           :  6;		/*  0.. 5, 0x0000003F */
		unsigned int  rsv_6                                 : 26;		/*  6..31, 0xFFFFFFC0 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_LNRC_FSM */

union SENINF3_REG_CSI2_LNRD_FSM {
	struct {	/* 0x1A042A2C */
		unsigned int  LNRD0_RX_FSM                          :  7;		/*  0.. 6, 0x0000007F */
		unsigned int  rsv_7                                 :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  LNRD1_RX_FSM                          :  7;		/*  8..14, 0x00007F00 */
		unsigned int  rsv_15                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  LNRD2_RX_FSM                          :  7;		/* 16..22, 0x007F0000 */
		unsigned int  rsv_23                                :  1;		/* 23..23, 0x00800000 */
		unsigned int  LNRD3_RX_FSM                          :  7;		/* 24..30, 0x7F000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_LNRD_FSM */

union SENINF3_REG_CSI2_FRAME_LINE_NUM {
	struct {	/* 0x1A042A30 */
		unsigned int  FRAME_NUM                             : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  LINE_NUM                              : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_FRAME_LINE_NUM */

union SENINF3_REG_CSI2_GENERIC_SHORT {
	struct {	/* 0x1A042A34 */
		unsigned int  GENERIC_SHORT_PACKET_DT               :  6;		/*  0.. 5, 0x0000003F */
		unsigned int  rsv_6                                 : 10;		/*  6..15, 0x0000FFC0 */
		unsigned int  GENERIC_SHORT_PACKET_DATA             : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_GENERIC_SHORT */

union SENINF3_REG_CSI2_HSRX_DBG {
	struct {	/* 0x1A042A38 */
		unsigned int  DATA_LANE0_HSRX_EN                    :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DATA_LANE1_HSRX_EN                    :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DATA_LANE2_HSRX_EN                    :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  DATA_LANE3_HSRX_EN                    :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  CLOCK_LANE_HSRX_EN                    :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  rsv_5                                 : 27;		/*  5..31, 0xFFFFFFE0 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_HSRX_DBG */

union SENINF3_REG_CSI2_DI {
	struct {	/* 0x1A042A3C */
		unsigned int  VC0                                   :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  DT0                                   :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  VC1                                   :  2;		/*  8.. 9, 0x00000300 */
		unsigned int  DT1                                   :  6;		/* 10..15, 0x0000FC00 */
		unsigned int  VC2                                   :  2;		/* 16..17, 0x00030000 */
		unsigned int  DT2                                   :  6;		/* 18..23, 0x00FC0000 */
		unsigned int  VC3                                   :  2;		/* 24..25, 0x03000000 */
		unsigned int  DT3                                   :  6;		/* 26..31, 0xFC000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_DI */

union SENINF3_REG_CSI2_HS_TRAIL {
	struct {	/* 0x1A042A40 */
		unsigned int  HS_TRAIL_PARAMETER                    :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_HS_TRAIL */

union SENINF3_REG_CSI2_DI_CTRL {
	struct {	/* 0x1A042A44 */
		unsigned int  VC0_INTERLEAVING                      :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DT0_INTERLEAVING                      :  2;		/*  1.. 2, 0x00000006 */
		unsigned int  rsv_3                                 :  5;		/*  3.. 7, 0x000000F8 */
		unsigned int  VC1_INTERLEAVING                      :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  DT1_INTERLEAVING                      :  2;		/*  9..10, 0x00000600 */
		unsigned int  rsv_11                                :  5;		/* 11..15, 0x0000F800 */
		unsigned int  VC2_INTERLEAVING                      :  1;		/* 16..16, 0x00010000 */
		unsigned int  DT2_INTERLEAVING                      :  2;		/* 17..18, 0x00060000 */
		unsigned int  rsv_19                                :  5;		/* 19..23, 0x00F80000 */
		unsigned int  VC3_INTERLEAVING                      :  1;		/* 24..24, 0x01000000 */
		unsigned int  DT3_INTERLEAVING                      :  2;		/* 25..26, 0x06000000 */
		unsigned int  rsv_27                                :  5;		/* 27..31, 0xF8000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_DI_CTRL */

union SENINF3_REG_CSI2_DETECT_CON1 {
	struct {	/* 0x1A042A4C */
		unsigned int  DETECT_SYNC_DISABLE                   :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DETECT_SYNC_MASK                      :  7;		/*  1.. 7, 0x000000FE */
		unsigned int  SYNC_WORD                             : 21;		/*  8..28, 0x1FFFFF00 */
		unsigned int  rsv_29                                :  3;		/* 29..31, 0xE0000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_DETECT_CON1 */

union SENINF3_REG_CSI2_DETECT_CON2 {
	struct {	/* 0x1A042A50 */
		unsigned int  DETECT_ESCAPE_DISABLE                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DETECT_ESCAPE_MASK                    :  7;		/*  1.. 7, 0x000000FE */
		unsigned int  ESCAPE_WORD                           : 21;		/*  8..28, 0x1FFFFF00 */
		unsigned int  rsv_29                                :  3;		/* 29..31, 0xE0000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_DETECT_CON2 */

union SENINF3_REG_CSI2_DETECT_CON3 {
	struct {	/* 0x1A042A54 */
		unsigned int  DETECT_POST_DISABLE                   :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DETECT_POST_MASK                      :  7;		/*  1.. 7, 0x000000FE */
		unsigned int  POST_WORD                             : 21;		/*  8..28, 0x1FFFFF00 */
		unsigned int  rsv_29                                :  3;		/* 29..31, 0xE0000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_DETECT_CON3 */

union SENINF3_REG_CSI2_RLR0_CON0 {
	struct {	/* 0x1A042A58 */
		unsigned int  RLR0_PRBS_PATTERN_SEL                 :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  RLR0_PRBS_SEED_0                      :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  RLR0_PRBS_SEED_1                      :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  RLR0_PRBS_SEED_2                      :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_RLR0_CON0 */

union SENINF3_REG_CSI2_RLR1_CON0 {
	struct {	/* 0x1A042A5C */
		unsigned int  RLR1_PRBS_PATTERN_SEL                 :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  RLR1_PRBS_SEED_0                      :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  RLR1_PRBS_SEED_1                      :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  RLR1_PRBS_SEED_2                      :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_RLR1_CON0 */

union SENINF3_REG_CSI2_RLR2_CON0 {
	struct {	/* 0x1A042A60 */
		unsigned int  RLR2_PRBS_PATTERN_SEL                 :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  RLR2_PRBS_SEED_0                      :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  RLR2_PRBS_SEED_1                      :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  RLR2_PRBS_SEED_2                      :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_RLR2_CON0 */

union SENINF3_REG_CSI2_RLR_CON0 {
	struct {	/* 0x1A042A64 */
		unsigned int  RLRN_PRBS_PATTERN_SEL                 :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  RLRN_PRBS_SEED_0                      :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  RLRN_PRBS_SEED_1                      :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  RLRN_PRBS_SEED_2                      :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_RLR_CON0 */

union SENINF3_REG_CSI2_MUX_CON {
	struct {	/* 0x1A042A68 */
		unsigned int  DPHY_RX_EXTERNAL_EN                   :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  CPHY_TX_EXTERNAL_EN                   :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  CPHY_RX_EXTERNAL_EN                   :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RLR_PATTERN_DELAY_EN                  :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  POST_PACKET_IGNORE_EN                 :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  rsv_5                                 : 27;		/*  5..31, 0xFFFFFFE0 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_MUX_CON */

union SENINF3_REG_CSI2_DETECT_DBG0 {
	struct {	/* 0x1A042A6C */
		unsigned int  DETECT_SYNC_LANE0_ST                  :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DETECT_ESCAPE_LANE0_ST                :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DETECT_POST_LANE0_ST                  :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  POSITION_SYNC_LANE0_ST                :  4;		/*  3.. 6, 0x00000078 */
		unsigned int  POSITION_ESCAPE_LANE0_ST              :  4;		/*  7..10, 0x00000780 */
		unsigned int  rsv_11                                :  1;		/* 11..11, 0x00000800 */
		unsigned int  DETECT_SYNC_LANE1_ST                  :  1;		/* 12..12, 0x00001000 */
		unsigned int  DETECT_ESCAPE_LANE1_ST                :  1;		/* 13..13, 0x00002000 */
		unsigned int  DETECT_POST_LANE1_ST                  :  1;		/* 14..14, 0x00004000 */
		unsigned int  POSITION_SYNC_LANE1_ST                :  4;		/* 15..18, 0x00078000 */
		unsigned int  POSITION_ESCAPE_LANE1_ST              :  4;		/* 19..22, 0x00780000 */
		unsigned int  rsv_23                                :  1;		/* 23..23, 0x00800000 */
		unsigned int  DETECT_SYNC_LANE2_ST                  :  1;		/* 24..24, 0x01000000 */
		unsigned int  DETECT_ESCAPE_LANE2_ST                :  1;		/* 25..25, 0x02000000 */
		unsigned int  DETECT_POST_LANE2_ST                  :  1;		/* 26..26, 0x04000000 */
		unsigned int  POSITION_SYNC_LANE2_ST                :  4;		/* 27..30, 0x78000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_DETECT_DBG0 */

union SENINF3_REG_CSI2_DETECT_DBG1 {
	struct {	/* 0x1A042A70 */
		unsigned int  POSITION_ESCAPE_LANE2_ST              :  4;		/*  0.. 3, 0x0000000F */
		unsigned int  rsv_4                                 : 28;		/*  4..31, 0xFFFFFFF0 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_DETECT_DBG1 */

union SENINF3_REG_CSI2_RESYNC_MERGE_CTL {
	struct {	/* 0x1A042A74 */
		unsigned int  CPHY_LANE_RESYNC_CNT                  :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  rsv_3                                 :  5;		/*  3.. 7, 0x000000F8 */
		unsigned int  LANE_RESYNC_FLUSH_EN                  :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  LANE_RESYNC_DATAOUT_OPTION            :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  BYPASS_LANE_RESYNC                    :  1;		/* 10..10, 0x00000400 */
		unsigned int  CDPHY_SEL                             :  1;		/* 11..11, 0x00000800 */
		unsigned int  rsv_12                                : 20;		/* 12..31, 0xFFFFF000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_RESYNC_MERGE_CTL */

union SENINF3_REG_CSI2_CTRL_TRIO_MUX {
	struct {	/* 0x1A042A78 */
		unsigned int  TRIO0_MUX                             :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  TRIO1_MUX                             :  3;		/*  3.. 5, 0x00000038 */
		unsigned int  TRIO2_MUX                             :  3;		/*  6.. 8, 0x000001C0 */
		unsigned int  TRIO3_MUX                             :  3;		/*  9..11, 0x00000E00 */
		unsigned int  rsv_12                                : 20;		/* 12..31, 0xFFFFF000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_CTRL_TRIO_MUX */

union SENINF3_REG_CSI2_CTRL_TRIO_CON {
	struct {	/* 0x1A042A7C */
		unsigned int  TRIO0_LPRX_EN                         :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  TRIO0_HSRX_EN                         :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  TRIO1_LPRX_EN                         :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  TRIO1_HSRX_EN                         :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  TRIO2_LPRX_EN                         :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  TRIO2_HSRX_EN                         :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  TRIO3_LPRX_EN                         :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  TRIO3_HSRX_EN                         :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_CTRL_TRIO_CON */

union SENINF3_REG_FIX_ADDR_CPHY0_DBG {
	struct {	/* 0x1A042A80 */
		unsigned int  rsv_0                                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_COUNT_CPHY0                     :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  WORD_COUNT_OVER_FLOAT_CPHY0           :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  7;		/* 25..31, 0xFE000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_FIX_ADDR_CPHY0_DBG */

union SENINF3_REG_FIX_ADDR_CPHY1_DBG {
	struct {	/* 0x1A042A84 */
		unsigned int  rsv_0                                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_COUNT_CPHY1                     :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  WORD_COUNT_OVER_FLOAT_CPHY1           :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  7;		/* 25..31, 0xFE000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_FIX_ADDR_CPHY1_DBG */

union SENINF3_REG_FIX_ADDR_CPHY2_DBG {
	struct {	/* 0x1A042A88 */
		unsigned int  rsv_0                                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_COUNT_CPHY2                     :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  WORD_COUNT_OVER_FLOAT_CPHY2           :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  7;		/* 25..31, 0xFE000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_FIX_ADDR_CPHY2_DBG */

union SENINF3_REG_FIX_ADDR_DBG {
	struct {	/* 0x1A042A8C */
		unsigned int  rsv_0                                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_COUNT                           :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  WORD_COUNT_OVER_FLOAT                 :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  7;		/* 25..31, 0xFE000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_FIX_ADDR_DBG */

union SENINF3_REG_WIRE_STATE_DECODE_CPHY0_DBG0 {
	struct {	/* 0x1A042A90 */
		unsigned int  SYMBOL_STREAM0_CPHY0                  : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_WIRE_STATE_DECODE_CPHY0_DBG0 */

union SENINF3_REG_WIRE_STATE_DECODE_CPHY0_DBG1 {
	struct {	/* 0x1A042A94 */
		unsigned int  SYMBOL_STREAM1_CPHY0                  : 10;		/*  0.. 9, 0x000003FF */
		unsigned int  SYMBOL_STREAM_VALID_CPHY0             :  1;		/* 10..10, 0x00000400 */
		unsigned int  rsv_11                                : 21;		/* 11..31, 0xFFFFF800 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_WIRE_STATE_DECODE_CPHY0_DBG1 */

union SENINF3_REG_WIRE_STATE_DECODE_CPHY1_DBG0 {
	struct {	/* 0x1A042A98 */
		unsigned int  SYMBOL_STREAM0_CPHY1                  : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_WIRE_STATE_DECODE_CPHY1_DBG0 */

union SENINF3_REG_WIRE_STATE_DECODE_CPHY1_DBG1 {
	struct {	/* 0x1A042A9C */
		unsigned int  SYMBOL_STREAM1_CPHY1                  : 10;		/*  0.. 9, 0x000003FF */
		unsigned int  SYMBOL_STREAM_VALID_CPHY1             :  1;		/* 10..10, 0x00000400 */
		unsigned int  rsv_11                                : 21;		/* 11..31, 0xFFFFF800 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_WIRE_STATE_DECODE_CPHY1_DBG1 */

union SENINF3_REG_WIRE_STATE_DECODE_CPHY2_DBG0 {
	struct {	/* 0x1A042AA0 */
		unsigned int  SYMBOL_STREAM0_CPHY2                  : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_WIRE_STATE_DECODE_CPHY2_DBG0 */

union SENINF3_REG_WIRE_STATE_DECODE_CPHY2_DBG1 {
	struct {	/* 0x1A042AA4 */
		unsigned int  SYMBOL_STREAM1_CPHY2                  : 10;		/*  0.. 9, 0x000003FF */
		unsigned int  SYMBOL_STREAM_VALID_CPHY2             :  1;		/* 10..10, 0x00000400 */
		unsigned int  rsv_11                                : 21;		/* 11..31, 0xFFFFF800 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_WIRE_STATE_DECODE_CPHY2_DBG1 */

union SENINF3_REG_SYNC_RESYNC_CTL {
	struct {	/* 0x1A042AA8 */
		unsigned int  SYNC_DETECTION_SEL                    :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  FLUSH_VALID                           :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  rsv_4                                 : 28;		/*  4..31, 0xFFFFFFF0 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_SYNC_RESYNC_CTL */

union SENINF3_REG_POST_DETECT_CTL {
	struct {	/* 0x1A042AAC */
		unsigned int  POST_DETECT_DISABLE                   :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  POST_EN                               :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  rsv_2                                 : 30;		/*  2..31, 0xFFFFFFFC */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_POST_DETECT_CTL */

union SENINF3_REG_WIRE_STATE_DECODE_CONFIG {
	struct {	/* 0x1A042AB0 */
		unsigned int  INIT_STATE_DECODE                     :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  rsv_3                                 : 29;		/*  3..31, 0xFFFFFFF8 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_WIRE_STATE_DECODE_CONFIG */

union SENINF3_REG_CSI2_CPHY_LNRD_FSM {
	struct {	/* 0x1A042AB4 */
		unsigned int  rsv_0                                 :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  TRIO0_RX_FSM                          :  7;		/*  8..14, 0x00007F00 */
		unsigned int  rsv_15                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  TRIO1_RX_FSM                          :  7;		/* 16..22, 0x007F0000 */
		unsigned int  rsv_23                                :  1;		/* 23..23, 0x00800000 */
		unsigned int  TRIO2_RX_FSM                          :  7;		/* 24..30, 0x7F000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_CPHY_LNRD_FSM */

union SENINF3_REG_FIX_ADDR_CPHY0_DBG0 {
	struct {	/* 0x1A042AB8 */
		unsigned int  WORD_COUNT_CPHY0_DBG0                 : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_FIX_ADDR_CPHY0_DBG0 */

union SENINF3_REG_FIX_ADDR_CPHY0_DBG1 {
	struct {	/* 0x1A042ABC */
		unsigned int  WORD_COUNT_CPHY0_DBG1                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_RECORD_CPHY0_DBG0               : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_FIX_ADDR_CPHY0_DBG1 */

union SENINF3_REG_FIX_ADDR_CPHY0_DBG2 {
	struct {	/* 0x1A042AC0 */
		unsigned int  ERROR_RECORD_CPHY0_DBG1               : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_FIX_ADDR_CPHY0_DBG2 */

union SENINF3_REG_FIX_ADDR_CPHY1_DBG0 {
	struct {	/* 0x1A042AC4 */
		unsigned int  WORD_COUNT_CPHY1_DBG0                 : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_FIX_ADDR_CPHY1_DBG0 */

union SENINF3_REG_FIX_ADDR_CPHY1_DBG1 {
	struct {	/* 0x1A042AC8 */
		unsigned int  WORD_COUNT_CPHY1_DBG1                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_RECORD_CPHY1_DBG0               : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_FIX_ADDR_CPHY1_DBG1 */

union SENINF3_REG_FIX_ADDR_CPHY1_DBG2 {
	struct {	/* 0x1A042ACC */
		unsigned int  ERROR_RECORD_CPHY1_DBG1               : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_FIX_ADDR_CPHY1_DBG2 */

union SENINF3_REG_FIX_ADDR_CPHY2_DBG0 {
	struct {	/* 0x1A042AD0 */
		unsigned int  WORD_COUNT_CPHY2_DBG0                 : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_FIX_ADDR_CPHY2_DBG0 */

union SENINF3_REG_FIX_ADDR_CPHY2_DBG1 {
	struct {	/* 0x1A042AD4 */
		unsigned int  WORD_COUNT_CPHY2_DBG1                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_RECORD_CPHY2_DBG0               : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_FIX_ADDR_CPHY2_DBG1 */

union SENINF3_REG_FIX_ADDR_CPHY2_DBG2 {
	struct {	/* 0x1A042AD8 */
		unsigned int  ERROR_RECORD_CPHY2_DBG1               : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_FIX_ADDR_CPHY2_DBG2 */

union SENINF3_REG_FIX_ADDR_DBG0 {
	struct {	/* 0x1A042ADC */
		unsigned int  WORD_COUNT_DBG0                       : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_FIX_ADDR_DBG0 */

union SENINF3_REG_FIX_ADDR_DBG1 {
	struct {	/* 0x1A042AE0 */
		unsigned int  WORD_COUNT_DBG1                       : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_RECORD_DBG0                     : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_FIX_ADDR_DBG1 */

union SENINF3_REG_FIX_ADDR_DBG2 {
	struct {	/* 0x1A042AE4 */
		unsigned int  ERROR_RECORD_DBG1                     : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_FIX_ADDR_DBG2 */

union SENINF3_REG_CSI2_MODE {
	struct {	/* 0x1A042AE8 */
		unsigned int  csr_csi2_mode                         :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  csr_csi2_header_len                   :  3;		/*  8..10, 0x00000700 */
		unsigned int  rsv_11                                :  5;		/* 11..15, 0x0000F800 */
		unsigned int  csr_cphy_di_pos                       :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  csr_cphy_wc_pos                       :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_MODE */

union SENINF3_REG_CSI2_DI_EXT {
	struct {	/* 0x1A042AF0 */
		unsigned int  VC4                                   :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  DT4                                   :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  VC5                                   :  2;		/*  8.. 9, 0x00000300 */
		unsigned int  DT5                                   :  6;		/* 10..15, 0x0000FC00 */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_DI_EXT */

union SENINF3_REG_CSI2_DI_CTRL_EXT {
	struct {	/* 0x1A042AF4 */
		unsigned int  VC4_INTERLEAVING                      :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DT4_INTERLEAVING                      :  2;		/*  1.. 2, 0x00000006 */
		unsigned int  rsv_3                                 :  5;		/*  3.. 7, 0x000000F8 */
		unsigned int  VC5_INTERLEAVING                      :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  DT5_INTERLEAVING                      :  2;		/*  9..10, 0x00000600 */
		unsigned int  rsv_11                                : 21;		/* 11..31, 0xFFFFF800 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_DI_CTRL_EXT */

union SENINF3_REG_CSI2_CPHY_LOOPBACK {
	struct {	/* 0x1A042AF8 */
		unsigned int  TRIGGER_SYNC_INIT                     :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RELEASE_SYNC_INIT                     :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  rsv_2                                 : 30;		/*  2..31, 0xFFFFFFFC */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_CPHY_LOOPBACK */

union SENINF3_REG_CSI2_PROGSEQ_0 {
	struct {	/* 0x1A042B00 */
		unsigned int  PROGSEQ_S0                            :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  rsv_3                                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  PROGSEQ_S1                            :  3;		/*  4.. 6, 0x00000070 */
		unsigned int  rsv_7                                 :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  PROGSEQ_S2                            :  3;		/*  8..10, 0x00000700 */
		unsigned int  rsv_11                                :  1;		/* 11..11, 0x00000800 */
		unsigned int  PROGSEQ_S3                            :  3;		/* 12..14, 0x00007000 */
		unsigned int  rsv_15                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  PROGSEQ_S4                            :  3;		/* 16..18, 0x00070000 */
		unsigned int  rsv_19                                :  1;		/* 19..19, 0x00080000 */
		unsigned int  PROGSEQ_S5                            :  3;		/* 20..22, 0x00700000 */
		unsigned int  rsv_23                                :  1;		/* 23..23, 0x00800000 */
		unsigned int  PROGSEQ_S6                            :  3;		/* 24..26, 0x07000000 */
		unsigned int  rsv_27                                :  1;		/* 27..27, 0x08000000 */
		unsigned int  PROGSEQ_S7                            :  3;		/* 28..30, 0x70000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_PROGSEQ_0 */

union SENINF3_REG_CSI2_PROGSEQ_1 {
	struct {	/* 0x1A042B04 */
		unsigned int  PROGSEQ_S8                            :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  rsv_3                                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  PROGSEQ_S9                            :  3;		/*  4.. 6, 0x00000070 */
		unsigned int  rsv_7                                 :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  PROGSEQ_S10                           :  3;		/*  8..10, 0x00000700 */
		unsigned int  rsv_11                                :  1;		/* 11..11, 0x00000800 */
		unsigned int  PROGSEQ_S11                           :  3;		/* 12..14, 0x00007000 */
		unsigned int  rsv_15                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  PROGSEQ_S12                           :  3;		/* 16..18, 0x00070000 */
		unsigned int  rsv_19                                :  1;		/* 19..19, 0x00080000 */
		unsigned int  PROGSEQ_S13                           :  3;		/* 20..22, 0x00700000 */
		unsigned int  rsv_23                                :  9;		/* 23..31, 0xFF800000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_PROGSEQ_1 */

union SENINF3_REG_CSI2_INT_EN_EXT {
	struct {	/* 0x1A042B10 */
		unsigned int  rsv_0                                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DPHY0_RESYNC_FIFO_OVERFLOW            :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DPHY1_RESYNC_FIFO_OVERFLOW            :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  DPHY2_RESYNC_FIFO_OVERFLOW            :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  DPHY3_RESYNC_FIFO_OVERFLOW            :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  rsv_5                                 :  3;		/*  5.. 7, 0x000000E0 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO0                 :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO1                 :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO2                 :  1;		/* 10..10, 0x00000400 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO3                 :  1;		/* 11..11, 0x00000800 */
		unsigned int  rsv_12                                : 19;		/* 12..30, 0x7FFFF000 */
		unsigned int  INT_WCLR_EN                           :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_INT_EN_EXT */

union SENINF3_REG_CSI2_INT_STATUS_EXT {
	struct {	/* 0x1A042B14 */
		unsigned int  rsv_0                                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DPHY0_RESYNC_FIFO_OVERFLOW_STA        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DPHY1_RESYNC_FIFO_OVERFLOW_STA        :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  DPHY2_RESYNC_FIFO_OVERFLOW_STA        :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  DPHY3_RESYNC_FIFO_OVERFLOW_STA        :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  rsv_5                                 :  3;		/*  5.. 7, 0x000000E0 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO0                 :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO1                 :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO2                 :  1;		/* 10..10, 0x00000400 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO3                 :  1;		/* 11..11, 0x00000800 */
		unsigned int  rsv_12                                : 20;		/* 12..31, 0xFFFFF000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_INT_STATUS_EXT */

union SENINF3_REG_CSI2_CPHY_FIX_POINT_RST {
	struct {	/* 0x1A042B18 */
		unsigned int  CPHY_FIX_POINT_RST                    :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  CPHY_FIX_POINT_RST_MODE               :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  rsv_2                                 : 30;		/*  2..31, 0xFFFFFFFC */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_CPHY_FIX_POINT_RST */

union SENINF3_REG_CSI2_RLR3_CON0 {
	struct {	/* 0x1A042B1C */
		unsigned int  RLR3_PRBS_PATTERN_SEL                 :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  RLR3_PRBS_SEED_0                      :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  RLR3_PRBS_SEED_1                      :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  RLR3_PRBS_SEED_2                      :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_RLR3_CON0 */

union SENINF3_REG_CSI2_DPHY_SYNC {
	struct {	/* 0x1A042B20 */
		unsigned int  SYNC_SEQ_MASK_0                       : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  SYNC_SEQ_PAT_0                        : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_DPHY_SYNC */

union SENINF3_REG_CSI2_DESKEW_SYNC {
	struct {	/* 0x1A042B24 */
		unsigned int  SYNC_SEQ_MASK_1                       : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  SYNC_SEQ_PAT_1                        : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_DESKEW_SYNC */

union SENINF3_REG_CSI2_DETECT_DBG2 {
	struct {	/* 0x1A042B28 */
		unsigned int  DETECT_SYNC_LANE3_ST                  :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DETECT_ESCAPE_LANE3_ST                :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DETECT_POST_LANE3_ST                  :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  POSITION_SYNC_LANE3_ST                :  4;		/*  3.. 6, 0x00000078 */
		unsigned int  POSITION_ESCAPE_LANE3_ST              :  4;		/*  7..10, 0x00000780 */
		unsigned int  rsv_11                                : 21;		/* 11..31, 0xFFFFF800 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_DETECT_DBG2 */

union SENINF3_REG_FIX_ADDR_CPHY3_DBG0 {
	struct {	/* 0x1A042B30 */
		unsigned int  WORD_COUNT_CPHY3_DBG0                 : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_FIX_ADDR_CPHY3_DBG0 */

union SENINF3_REG_FIX_ADDR_CPHY3_DBG1 {
	struct {	/* 0x1A042B34 */
		unsigned int  WORD_COUNT_CPHY3_DBG1                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_RECORD_CPHY3_DBG0               : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_FIX_ADDR_CPHY3_DBG1 */

union SENINF3_REG_FIX_ADDR_CPHY3_DBG2 {
	struct {	/* 0x1A042B38 */
		unsigned int  ERROR_RECORD_CPHY3_DBG1               : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_FIX_ADDR_CPHY3_DBG2 */


union SENINF3_REG_CSI2_DI_EXT_2 {
	struct {	/* 0x1A042B3C */
		unsigned int  VC6                                   :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  DT6                                   :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  VC7                                   :  2;		/*  8.. 9, 0x00000300 */
		unsigned int  DT7                                   :  6;		/* 10..15, 0x0000FC00 */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_DI_EXT_2 */

union SENINF3_REG_CSI2_DI_CTRL_EXT_2 {
	struct {	/* 0x1A042B40 */
		unsigned int  VC6_INTERLEAVING                      :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DT6_INTERLEAVING                      :  2;		/*  1.. 2, 0x00000006 */
		unsigned int  rsv_3                                 :  5;		/*  3.. 7, 0x000000F8 */
		unsigned int  VC7_INTERLEAVING                      :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  DT7_INTERLEAVING                      :  2;		/*  9..10, 0x00000600 */
		unsigned int  rsv_11                                : 21;		/* 11..31, 0xFFFFF800 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_CSI2_DI_CTRL_EXT_2 */

union SENINF3_REG_WIRE_STATE_DECODE_CPHY3_DBG0 {
	struct {	/* 0x1A042B44 */
		unsigned int  SYMBOL_STREAM0_CPHY3                  : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_WIRE_STATE_DECODE_CPHY3_DBG0 */

union SENINF3_REG_WIRE_STATE_DECODE_CPHY3_DBG1 {
	struct {	/* 0x1A042B48 */
		unsigned int  SYMBOL_STREAM1_CPHY3                  : 10;		/*  0.. 9, 0x000003FF */
		unsigned int  SYMBOL_STREAM_VALID_CPHY3             :  1;		/* 10..10, 0x00000400 */
		unsigned int  rsv_11                                : 21;		/* 11..31, 0xFFFFF800 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_WIRE_STATE_DECODE_CPHY3_DBG1 */

union SENINF3_REG_MUX_CTRL {
	struct {	/* 0x1A042D00 */
		unsigned int  SENINF_MUX_SW_RST                     :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  SENINF_IRQ_SW_RST                     :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  rsv_2                                 :  2;		/*  2.. 3, 0x0000000C */
		unsigned int  SENINF_MUX_RDY_MODE                   :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  SENINF_MUX_RDY_VALUE                  :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  rsv_6                                 :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  SENINF_HSYNC_MASK                     :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  SENINF_PIX_SEL                        :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  SENINF_VSYNC_POL                      :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  SENINF_HSYNC_POL                      :  1;		/* 10..10, 0x00000400 */
		unsigned int  OVERRUN_RST_EN                        :  1;		/* 11..11, 0x00000800 */
		unsigned int  SENINF_SRC_SEL                        :  4;		/* 12..15, 0x0000F000 */
		unsigned int  FIFO_PUSH_EN                          :  6;		/* 16..21, 0x003F0000 */
		unsigned int  FIFO_FLUSH_EN                         :  6;		/* 22..27, 0x0FC00000 */
		unsigned int  FIFO_FULL_WR_EN                       :  2;		/* 28..29, 0x30000000 */
		unsigned int  CROP_EN                               :  1;		/* 30..30, 0x40000000 */
		unsigned int  SENINF_MUX_EN                         :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_MUX_CTRL */

union SENINF3_REG_MUX_INTEN {
	struct {	/* 0x1A042D04 */
		unsigned int  SENINF_OVERRUN_IRQ_EN                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  SENINF_CRCERR_IRQ_EN                  :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  SENINF_FSMERR_IRQ_EN                  :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  SENINF_VSIZEERR_IRQ_EN                :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  SENINF_HSIZEERR_IRQ_EN                :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  SENINF_SENSOR_VSIZEERR_IRQ_EN         :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  SENINF_SENSOR_HSIZEERR_IRQ_EN         :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  rsv_7                                 : 24;		/*  7..30, 0x7FFFFF80 */
		unsigned int  SENINF_IRQ_CLR_SEL                    :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_MUX_INTEN */

union SENINF3_REG_MUX_INTSTA {
	struct {	/* 0x1A042D08 */
		unsigned int  SENINF_OVERRUN_IRQ_STA                :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  SENINF_CRCERR_IRQ_STA                 :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  SENINF_FSMERR_IRQ_STA                 :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  SENINF_VSIZEERR_IRQ_STA               :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  SENINF_HSIZEERR_IRQ_STA               :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  SENINF_SENSOR_VSIZEERR_IRQ_STA        :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  SENINF_SENSOR_HSIZEERR_IRQ_STA        :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  rsv_7                                 : 25;		/*  7..31, 0xFFFFFF80 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_MUX_INTSTA */

union SENINF3_REG_MUX_SIZE {
	struct {	/* 0x1A042D0C */
		unsigned int  SENINF_VSIZE                          : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  SENINF_HSIZE                          : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_MUX_SIZE */

union SENINF3_REG_MUX_DEBUG_1 {
	struct {	/* 0x1A042D10 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_MUX_DEBUG_1 */

union SENINF3_REG_MUX_DEBUG_2 {
	struct {	/* 0x1A042D14 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_MUX_DEBUG_2 */

union SENINF3_REG_MUX_DEBUG_3 {
	struct {	/* 0x1A042D18 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_MUX_DEBUG_3 */

union SENINF3_REG_MUX_DEBUG_4 {
	struct {	/* 0x1A042D1C */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_MUX_DEBUG_4 */

union SENINF3_REG_MUX_DEBUG_5 {
	struct {	/* 0x1A042D20 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_MUX_DEBUG_5 */

union SENINF3_REG_MUX_DEBUG_6 {
	struct {	/* 0x1A042D24 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_MUX_DEBUG_6 */

union SENINF3_REG_MUX_DEBUG_7 {
	struct {	/* 0x1A042D28 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_MUX_DEBUG_7 */

union SENINF3_REG_MUX_SPARE {
	struct {	/* 0x1A042D2C */
		unsigned int  rsv_0                                 :  9;		/*  0.. 8, 0x000001FF */
		unsigned int  SENINF_CRC_SEL                        :  2;		/*  9..10, 0x00000600 */
		unsigned int  SENINF_VCNT_SEL                       :  2;		/* 11..12, 0x00001800 */
		unsigned int  SENINF_FIFO_FULL_SEL                  :  1;		/* 13..13, 0x00002000 */
		unsigned int  SENINF_SPARE                          :  6;		/* 14..19, 0x000FC000 */
		unsigned int  rsv_20                                : 12;		/* 20..31, 0xFFF00000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_MUX_SPARE */

union SENINF3_REG_MUX_DATA {
	struct {	/* 0x1A042D30 */
		unsigned int  SENINF_DATA0                          : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  SENINF_DATA1                          : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_MUX_DATA */

union SENINF3_REG_MUX_DATA_CNT {
	struct {	/* 0x1A042D34 */
		unsigned int  SENINF_DATA_CNT                       : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_MUX_DATA_CNT */

union SENINF3_REG_MUX_CROP {
	struct {	/* 0x1A042D38 */
		unsigned int  SENINF_CROP_X1                        : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  SENINF_CROP_X2                        : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_MUX_CROP */

union SENINF3_REG_MUX_CTRL_EXT {
	struct {	/* 0x1A042D3C */
		unsigned int  SENINF_SRC_SEL_EXT                    :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  rsv_2                                 :  2;		/*  2.. 3, 0x0000000C */
		unsigned int  SENINF_PIX_SEL_EXT                    :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  rsv_5                                 : 27;		/*  5..31, 0xFFFFFFE0 */
	} Bits;
	unsigned int Raw;
};	/* SENINF3_MUX_CTRL_EXT */

union SENINF4_REG_CTRL {
	struct {	/* 0x1A043200 */
		unsigned int  SENINF_EN                             :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  NCSI2_SW_RST                          :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  OCSI2_SW_RST                          :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  CCIR_SW_RST                           :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  CKGEN_SW_RST                          :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  TEST_MODEL_SW_RST                     :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  SCAM_SW_RST                           :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  CSI2_SW_RST                           :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  CSI3_SW_RST                           :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  rsv_9                                 :  3;		/*  9..11, 0x00000E00 */
		unsigned int  SENINF_SRC_SEL                        :  4;		/* 12..15, 0x0000F000 */
		unsigned int  rsv_16                                :  4;		/* 16..19, 0x000F0000 */
		unsigned int  SENINF_DEBUG_SEL                      :  4;		/* 20..23, 0x00F00000 */
		unsigned int  rsv_24                                :  4;		/* 24..27, 0x0F000000 */
		unsigned int  PAD2CAM_DATA_SEL                      :  3;		/* 28..30, 0x70000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CTRL */

union SENINF4_REG_CTRL_EXT {
	struct {	/* 0x1A043204 */
		unsigned int  SENINF_OCSI2_IP_EN                    :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  SENINF_TESTMDL_IP_EN                  :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  rsv_2                                 :  2;		/*  2.. 3, 0x0000000C */
		unsigned int  SENINF_SCAM_IP_EN                     :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  SENINF_NCSI2_IP_EN                    :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  SENINF_CSI2_IP_EN                     :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  SENINF_CSI3_IP_EN                     :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  rsv_8                                 :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  SENINF_SRC_SEL_EXT                    :  2;		/* 16..17, 0x00030000 */
		unsigned int  rsv_18                                : 14;		/* 18..31, 0xFFFC0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CTRL_EXT */

union SENINF4_REG_ASYNC_CTRL {
	struct {	/* 0x1A043208 */
		unsigned int  SENINF_ASYNC_FIFO_RST                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  SENINF_HSYNC_MASK                     :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  SENINF_VSYNC_POL                      :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  SENINF_HSYNC_POL                      :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  rsv_4                                 : 12;		/*  4..15, 0x0000FFF0 */
		unsigned int  FIFO_PUSH_EN                          :  6;		/* 16..21, 0x003F0000 */
		unsigned int  rsv_22                                :  2;		/* 22..23, 0x00C00000 */
		unsigned int  FIFO_FLUSH_EN                         :  6;		/* 24..29, 0x3F000000 */
		unsigned int  rsv_30                                :  2;		/* 30..31, 0xC0000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_ASYNC_CTRL */

union SENINF_REG_TG4_PH_CNT {
	struct {	/* 0x1A043600 */
		unsigned int  TGCLK_SEL                             :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  CLKFL_POL                             :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  rsv_3                                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  EXT_RST                               :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  EXT_PWRDN                             :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  PAD_PCLK_INV                          :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  CAM_PCLK_INV                          :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  rsv_8                                 : 20;		/*  8..27, 0x0FFFFF00 */
		unsigned int  CLKPOL                                :  1;		/* 28..28, 0x10000000 */
		unsigned int  ADCLK_EN                              :  1;		/* 29..29, 0x20000000 */
		unsigned int  rsv_30                                :  1;		/* 30..30, 0x40000000 */
		unsigned int  PCEN                                  :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TG4_PH_CNT */

union SENINF_REG_TG4_SEN_CK {
	struct {	/* 0x1A043604 */
		unsigned int  CLKFL                                 :  6;		/*  0.. 5, 0x0000003F */
		unsigned int  rsv_6                                 :  2;		/*  6.. 7, 0x000000C0 */
		unsigned int  CLKRS                                 :  6;		/*  8..13, 0x00003F00 */
		unsigned int  rsv_14                                :  2;		/* 14..15, 0x0000C000 */
		unsigned int  CLKCNT                                :  6;		/* 16..21, 0x003F0000 */
		unsigned int  rsv_22                                : 10;		/* 22..31, 0xFFC00000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TG4_SEN_CK */

union SENINF_REG_TG4_TM_CTL {
	struct {	/* 0x1A043608 */
		unsigned int  TM_EN                                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  TM_RST                                :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  TM_FMT                                :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  rsv_3                                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  TM_PAT                                :  4;		/*  4.. 7, 0x000000F0 */
		unsigned int  TM_VSYNC                              :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  TM_DUMMYPXL                           :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  rsv_24                                :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TG4_TM_CTL */

union SENINF_REG_TG4_TM_SIZE {
	struct {	/* 0x1A04360C */
		unsigned int  TM_PXL                                : 13;		/*  0..12, 0x00001FFF */
		unsigned int  rsv_13                                :  3;		/* 13..15, 0x0000E000 */
		unsigned int  TM_LINE                               : 14;		/* 16..29, 0x3FFF0000 */
		unsigned int  rsv_30                                :  2;		/* 30..31, 0xC0000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TG4_TM_SIZE */

union SENINF_REG_TG4_TM_CLK {
	struct {	/* 0x1A043610 */
		unsigned int  TM_CLK_CNT                            :  4;		/*  0.. 3, 0x0000000F */
		unsigned int  rsv_4                                 : 12;		/*  4..15, 0x0000FFF0 */
		unsigned int  TM_CLRBAR_OFT                         : 10;		/* 16..25, 0x03FF0000 */
		unsigned int  rsv_26                                :  2;		/* 26..27, 0x0C000000 */
		unsigned int  TM_CLRBAR_IDX                         :  3;		/* 28..30, 0x70000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TG4_TM_CLK */

union SENINF_REG_TG4_TM_STP {
	struct {	/* 0x1A043614 */
		unsigned int  TG1_TM_STP                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TG4_TM_STP */

union MIPI_REG_RX_CON24_CSI3 {
	struct {	/* 0x1A043824 */
		unsigned int  CSI0_BIST_NUM                         :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  CSI0_BIST_EN                          :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  rsv_3                                 :  2;		/*  3.. 4, 0x00000018 */
		unsigned int  CSI0_BIST_FIX_PAT                     :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  CSI0_BIST_CLK_SEL                     :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  CSI0_BIST_CLK4X_SEL                   :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  CSI0_BIST_TERM_DELAY                  :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  CSI0_BIST_SETTLE_DELAY                :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  CSI0_BIST_LN0_MUX                     :  2;		/* 24..25, 0x03000000 */
		unsigned int  CSI0_BIST_LN1_MUX                     :  2;		/* 26..27, 0x0C000000 */
		unsigned int  CSI0_BIST_LN2_MUX                     :  2;		/* 28..29, 0x30000000 */
		unsigned int  CSI0_BIST_LN3_MUX                     :  2;		/* 30..31, 0xC0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON24_CSI3 */

union MIPI_REG_RX_CON28_CSI3 {
	struct {	/* 0x1A043828 */
		unsigned int  CSI0_BIST_START                       :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  CSI0_BIST_DATA_OK                     :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  CSI0_BIST_HS_FSM_OK                   :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  CSI0_BIST_LANE_FSM_OK                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  CSI0_BIST_CSI2_DATA_OK                :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  rsv_5                                 : 27;		/*  5..31, 0xFFFFFFE0 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON28_CSI3 */

union MIPI_REG_RX_CON34_CSI3 {
	struct {	/* 0x1A043834 */
		unsigned int  BIST_MODE                             :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  rsv_1                                 : 21;		/*  1..21, 0x003FFFFE */
		unsigned int  CSI0_BIST_HSDET_MUX                   :  2;		/* 22..23, 0x00C00000 */
		unsigned int  CSI0_BIST_LN4_MUX                     :  2;		/* 24..25, 0x03000000 */
		unsigned int  CSI0_BIST_LN5_MUX                     :  2;		/* 26..27, 0x0C000000 */
		unsigned int  CSI0_BIST_LN6_MUX                     :  2;		/* 28..29, 0x30000000 */
		unsigned int  CSI0_BIST_LN7_MUX                     :  2;		/* 30..31, 0xC0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON34_CSI3 */

union MIPI_REG_RX_CON38_CSI3 {
	struct {	/* 0x1A043838 */
		unsigned int  MIPI_RX_SW_CTRL_MODE                  :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  MIPI_RX_SW_CAL_MODE                   :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  MIPI_RX_HW_CAL_START                  :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  MIPI_RX_HW_CAL_OPTION                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  MIPI_RX_SW_RST                        :  5;		/*  4.. 8, 0x000001F0 */
		unsigned int  MIPI_RX_SW_CPHY_TX_MODE               :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  MIPI_RX_SW_CPHY_RX_MODE               :  1;		/* 10..10, 0x00000400 */
		unsigned int  rsv_11                                :  5;		/* 11..15, 0x0000F800 */
		unsigned int  rg_ckphase_trio0                      :  5;		/* 16..20, 0x001F0000 */
		unsigned int  rsv_21                                :  1;		/* 21..21, 0x00200000 */
		unsigned int  rg_ckphase_trio1                      :  5;		/* 22..26, 0x07C00000 */
		unsigned int  rg_ckphase_trio2                      :  5;		/* 27..31, 0xF8000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON38_CSI3 */

union MIPI_REG_RX_CON3C_CSI3 {
	struct {	/* 0x1A04383C */
		unsigned int  MIPI_RX_SW_CTRL_                      : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON3C_CSI3 */

union MIPI_REG_RX_CON7C_CSI3 {
	struct {	/* 0x1A04387C */
		unsigned int  DA_CSI0_LNRD0_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DA_CSI0_LNRD0_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DA_CSI0_LNRD0_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON7C_CSI3 */

union MIPI_REG_RX_CON80_CSI3 {
	struct {	/* 0x1A043880 */
		unsigned int  DA_CSI0_LNRD1_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DA_CSI0_LNRD1_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DA_CSI0_LNRD1_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON80_CSI3 */

union MIPI_REG_RX_CON84_CSI3 {
	struct {	/* 0x1A043884 */
		unsigned int  DA_CSI0_LNRD2_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DA_CSI0_LNRD2_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DA_CSI0_LNRD2_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON84_CSI3 */

union MIPI_REG_RX_CON88_CSI3 {
	struct {	/* 0x1A043888 */
		unsigned int  DA_CSI0_LNRD3_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DA_CSI0_LNRD3_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DA_CSI0_LNRD3_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON88_CSI3 */

union MIPI_REG_RX_CON8C_CSI3 {
	struct {	/* 0x1A04388C */
		unsigned int  RG_CSI0_LNRD0_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0_LNRD0_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0_LNRD0_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON8C_CSI3 */

union MIPI_REG_RX_CON90_CSI3 {
	struct {	/* 0x1A043890 */
		unsigned int  RG_CSI0_LNRD1_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0_LNRD1_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0_LNRD1_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON90_CSI3 */

union MIPI_REG_RX_CON94_CSI3 {
	struct {	/* 0x1A043894 */
		unsigned int  RG_CSI0_LNRD2_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0_LNRD2_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0_LNRD2_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON94_CSI3 */

union MIPI_REG_RX_CON98_CSI3 {
	struct {	/* 0x1A043898 */
		unsigned int  RG_CSI0_LNRD3_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0_LNRD3_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0_LNRD3_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON98_CSI3 */

union MIPI_REG_RX_CONA0_CSI3 {
	struct {	/* 0x1A0438A0 */
		unsigned int  RG_CSI0_LNRC_HSRX_DELAY_EN            :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0_LNRC_HSRX_DELAY_APPLY         :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0_LNRC_HSRX_DELAY_CODE          :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONA0_CSI3 */

union MIPI_REG_RX_CONB0_CSI3 {
	struct {	/* 0x1A0438B0 */
		unsigned int  Delay_APPLY_MODE                      :  4;		/*  0.. 3, 0x0000000F */
		unsigned int  rsv_4                                 :  3;		/*  4.. 6, 0x00000070 */
		unsigned int  DESKEW_SW_RST                         :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  DESKEW_TRIGGER_MODE                   :  3;		/*  8..10, 0x00000700 */
		unsigned int  rsv_11                                :  1;		/* 11..11, 0x00000800 */
		unsigned int  DESKEW_ACC_MODE                       :  4;		/* 12..15, 0x0000F000 */
		unsigned int  DESKEW_CSI2_RST_ENABLE                :  1;		/* 16..16, 0x00010000 */
		unsigned int  rsv_17                                : 13;		/* 17..29, 0x3FFE0000 */
		unsigned int  DESKEW_IP_SEL                         :  1;		/* 30..30, 0x40000000 */
		unsigned int  DESKEW_ENABLE                         :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONB0_CSI3 */

union MIPI_REG_RX_CONB4_CSI3 {
	struct {	/* 0x1A0438B4 */
		unsigned int  SYNC_CODE_MASK                        : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  EXPECTED_SYNC_CODE                    : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONB4_CSI3 */

union MIPI_REG_RX_CONB8_CSI3 {
	struct {	/* 0x1A0438B8 */
		unsigned int  DESKEW_SETUP_TIME                     :  4;		/*  0.. 3, 0x0000000F */
		unsigned int  rsv_4                                 :  4;		/*  4.. 7, 0x000000F0 */
		unsigned int  DESKEW_HOLD_TIME                      :  4;		/*  8..11, 0x00000F00 */
		unsigned int  rsv_12                                :  4;		/* 12..15, 0x0000F000 */
		unsigned int  DESKEW_TIME_OUT                       :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  DESKEW_TIME_OUT_EN                    :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  7;		/* 25..31, 0xFE000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONB8_CSI3 */

union MIPI_REG_RX_CONBC_CSI3 {
	struct {	/* 0x1A0438BC */
		unsigned int  DESKEW_DETECTION_MODE                 :  4;		/*  0.. 3, 0x0000000F */
		unsigned int  rsv_4                                 :  4;		/*  4.. 7, 0x000000F0 */
		unsigned int  DESKEW_DETECTION_CNT                  :  7;		/*  8..14, 0x00007F00 */
		unsigned int  rsv_15                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  DESKEW_DELAY_APPLY_MODE               :  4;		/* 16..19, 0x000F0000 */
		unsigned int  rsv_20                                :  4;		/* 20..23, 0x00F00000 */
		unsigned int  DESKEW_LANE_NUMBER                    :  2;		/* 24..25, 0x03000000 */
		unsigned int  rsv_26                                :  6;		/* 26..31, 0xFC000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONBC_CSI3 */

union MIPI_REG_RX_CONC0_CSI3 {
	struct {	/* 0x1A0438C0 */
		unsigned int  DESKEW_INTERRUPT_ENABLE               : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  rsv_16                                : 15;		/* 16..30, 0x7FFF0000 */
		unsigned int  DESKEW_INTERRUPT_W1C_EN               :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONC0_CSI3 */

union MIPI_REG_RX_CONC4_CSI3 {
	struct {	/* 0x1A0438C4 */
		unsigned int  DESKEW_INTERRUPT_STATUS               : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONC4_CSI3 */

union MIPI_REG_RX_CONC8_CSI3 {
	struct {	/* 0x1A0438C8 */
		unsigned int  DESKEW_DEBUG_MUX_SELECT               :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONC8_CSI3 */

union MIPI_REG_RX_CONCC_CSI3 {
	struct {	/* 0x1A0438CC */
		unsigned int  DESKEW_DEBUG_OUTPUTS                  : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONCC_CSI3 */

union MIPI_REG_RX_COND0_CSI3 {
	struct {	/* 0x1A0438D0 */
		unsigned int  DESKEW_DELAY_LENGTH                   :  6;		/*  0.. 5, 0x0000003F */
		unsigned int  rsv_6                                 : 26;		/*  6..31, 0xFFFFFFC0 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_COND0_CSI3 */

union SENINF4_REG_CSI2_CTL {
	struct {	/* 0x1A043A00 */
		unsigned int  DATA_LANE0_EN                         :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DATA_LANE1_EN                         :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DATA_LANE2_EN                         :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  DATA_LANE3_EN                         :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  CLOCK_LANE_EN                         :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  ECC_EN                                :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  CRC_EN                                :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  HSRX_DET_EN                           :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  HS_PRPR_EN                            :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  HS_END_EN                             :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  rsv_10                                :  2;		/* 10..11, 0x00000C00 */
		unsigned int  GENERIC_LONG_PACKET_EN                :  1;		/* 12..12, 0x00001000 */
		unsigned int  IMAGE_PACKET_EN                       :  1;		/* 13..13, 0x00002000 */
		unsigned int  BYTE2PIXEL_EN                         :  1;		/* 14..14, 0x00004000 */
		unsigned int  VS_TYPE                               :  1;		/* 15..15, 0x00008000 */
		unsigned int  ED_SEL                                :  1;		/* 16..16, 0x00010000 */
		unsigned int  rsv_17                                :  1;		/* 17..17, 0x00020000 */
		unsigned int  FLUSH_MODE                            :  2;		/* 18..19, 0x000C0000 */
		unsigned int  rsv_20                                :  5;		/* 20..24, 0x01F00000 */
		unsigned int  HS_TRAIL_EN                           :  1;		/* 25..25, 0x02000000 */
		unsigned int  rsv_26                                :  1;		/* 26..26, 0x04000000 */
		unsigned int  CLOCK_HS_OPTION                       :  1;		/* 27..27, 0x08000000 */
		unsigned int  VS_OUT_CYCLE_NUMBER                   :  2;		/* 28..29, 0x30000000 */
		unsigned int  rsv_30                                :  2;		/* 30..31, 0xC0000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_CTL */

union SENINF4_REG_CSI2_LNRC_TIMING {
	struct {	/* 0x1A043A04 */
		unsigned int  CLOCK_TERM_PARAMETER                  :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  CLOCK_SETTLE_PARAMETER                :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_LNRC_TIMING */

union SENINF4_REG_CSI2_LNRD_TIMING {
	struct {	/* 0x1A043A08 */
		unsigned int  DATA_TERM_PARAMETER                   :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  DATA_SETTLE_PARAMETER                 :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_LNRD_TIMING */

union SENINF4_REG_CSI2_DPCM {
	struct {	/* 0x1A043A0C */
		unsigned int  DPCM_MODE                             :  4;		/*  0.. 3, 0x0000000F */
		unsigned int  rsv_4                                 :  3;		/*  4.. 6, 0x00000070 */
		unsigned int  DI_30_DPCM_EN                         :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  DI_31_DPCM_EN                         :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  DI_32_DPCM_EN                         :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  DI_33_DPCM_EN                         :  1;		/* 10..10, 0x00000400 */
		unsigned int  DI_34_DPCM_EN                         :  1;		/* 11..11, 0x00000800 */
		unsigned int  DI_35_DPCM_EN                         :  1;		/* 12..12, 0x00001000 */
		unsigned int  DI_36_DPCM_EN                         :  1;		/* 13..13, 0x00002000 */
		unsigned int  DI_37_DPCM_EN                         :  1;		/* 14..14, 0x00004000 */
		unsigned int  DI_2A_DPCM_EN                         :  1;		/* 15..15, 0x00008000 */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_DPCM */

union SENINF4_REG_CSI2_INT_EN {
	struct {	/* 0x1A043A10 */
		unsigned int  ERR_FRAME_SYNC                        :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  ERR_ID                                :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  ERR_ECC_NO_ERROR                      :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  ERR_ECC_CORRECTED                     :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  ERR_ECC_DOUBLE                        :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  ERR_CRC                               :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  ERR_CRC_NO_ERROR                      :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  ERR_MULTI_LANE_SYNC                   :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD0                 :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD1                 :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD2                 :  1;		/* 10..10, 0x00000400 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD3                 :  1;		/* 11..11, 0x00000800 */
		unsigned int  FS                                    :  1;		/* 12..12, 0x00001000 */
		unsigned int  LS                                    :  1;		/* 13..13, 0x00002000 */
		unsigned int  GS                                    :  1;		/* 14..14, 0x00004000 */
		unsigned int  FE                                    :  1;		/* 15..15, 0x00008000 */
		unsigned int  ERR_FRAME_SYNC_S0                     :  1;		/* 16..16, 0x00010000 */
		unsigned int  ERR_FRAME_SYNC_S1                     :  1;		/* 17..17, 0x00020000 */
		unsigned int  ERR_FRAME_SYNC_S2                     :  1;		/* 18..18, 0x00040000 */
		unsigned int  ERR_FRAME_SYNC_S3                     :  1;		/* 19..19, 0x00080000 */
		unsigned int  ERR_FRAME_SYNC_S4                     :  1;		/* 20..20, 0x00100000 */
		unsigned int  ERR_FRAME_SYNC_S5                     :  1;		/* 21..21, 0x00200000 */
		unsigned int  ERR_LANE_RESYNC                       :  1;		/* 22..22, 0x00400000 */
		unsigned int  ERR_FRAME_SYNC_S6                     :  1;		/* 23..23, 0x00800000 */
		unsigned int  ERR_FRAME_SYNC_S7                     :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  1;		/* 25..25, 0x02000000 */
		unsigned int  TRIO0_ESCAPE_CODE_DETECT              :  1;		/* 26..26, 0x04000000 */
		unsigned int  TRIO1_ESCAPE_CODE_DETECT              :  1;		/* 27..27, 0x08000000 */
		unsigned int  TRIO2_ESCAPE_CODE_DETECT              :  1;		/* 28..28, 0x10000000 */
		unsigned int  TRIO3_ESCAPE_CODE_DETECT              :  1;		/* 29..29, 0x20000000 */
		unsigned int  MERGE_FIFO_AF                         :  1;		/* 30..30, 0x40000000 */
		unsigned int  INT_WCLR_EN                           :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_INT_EN */

union SENINF4_REG_CSI2_INT_STATUS {
	struct {	/* 0x1A043A14 */
		unsigned int  ERR_FRAME_SYNC_STA                    :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  ERR_ID_STA                            :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  ERR_ECC_NO_ERROR_STA                  :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  ERR_ECC_CORRECTED_STA                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  ERR_ECC_DOUBLE_STA                    :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  ERR_CRC_STA                           :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  rsv_6                                 :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  ERR_MULTI_LANE_SYNC_STA               :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD0_STA             :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD1_STA             :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD2_STA             :  1;		/* 10..10, 0x00000400 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD3_STA             :  1;		/* 11..11, 0x00000800 */
		unsigned int  FS_STA                                :  1;		/* 12..12, 0x00001000 */
		unsigned int  LS_STA                                :  1;		/* 13..13, 0x00002000 */
		unsigned int  GS_STA                                :  1;		/* 14..14, 0x00004000 */
		unsigned int  FE_STA                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  ERR_FRAME_SYNC_S0_STA                 :  1;		/* 16..16, 0x00010000 */
		unsigned int  ERR_FRAME_SYNC_S1_STA                 :  1;		/* 17..17, 0x00020000 */
		unsigned int  ERR_FRAME_SYNC_S2_STA                 :  1;		/* 18..18, 0x00040000 */
		unsigned int  ERR_FRAME_SYNC_S3_STA                 :  1;		/* 19..19, 0x00080000 */
		unsigned int  ERR_FRAME_SYNC_S4_STA                 :  1;		/* 20..20, 0x00100000 */
		unsigned int  ERR_FRAME_SYNC_S5_STA                 :  1;		/* 21..21, 0x00200000 */
		unsigned int  ERR_LANE_RESYNC_STA                   :  1;		/* 22..22, 0x00400000 */
		unsigned int  ERR_FRAME_SYNC_S6_STA                 :  1;		/* 23..23, 0x00800000 */
		unsigned int  ERR_FRAME_SYNC_S7_STA                 :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  1;		/* 25..25, 0x02000000 */
		unsigned int  TRIO0_ESCAPE_CODE_DETECT_STA          :  1;		/* 26..26, 0x04000000 */
		unsigned int  TRIO1_ESCAPE_CODE_DETECT_STA          :  1;		/* 27..27, 0x08000000 */
		unsigned int  TRIO2_ESCAPE_CODE_DETECT_STA          :  1;		/* 28..28, 0x10000000 */
		unsigned int  TRIO3_ESCAPE_CODE_DETECT_STA          :  1;		/* 29..29, 0x20000000 */
		unsigned int  MERGE_FIFO_AF                         :  1;		/* 30..30, 0x40000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_INT_STATUS */

union SENINF4_REG_CSI2_DGB_SEL {
	struct {	/* 0x1A043A18 */
		unsigned int  DEBUG_SEL                             :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  rsv_8                                 : 23;		/*  8..30, 0x7FFFFF00 */
		unsigned int  DEBUG_EN                              :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_DGB_SEL */

union SENINF4_REG_CSI2_DBG_PORT {
	struct {	/* 0x1A043A1C */
		unsigned int  CTL_DBG_PORT                          : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_DBG_PORT */

union SENINF4_REG_CSI2_SPARE0 {
	struct {	/* 0x1A043A20 */
		unsigned int  SPARE0                                : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_SPARE0 */

union SENINF4_REG_CSI2_SPARE1 {
	struct {	/* 0x1A043A24 */
		unsigned int  SPARE1                                : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_SPARE1 */

union SENINF4_REG_CSI2_LNRC_FSM {
	struct {	/* 0x1A043A28 */
		unsigned int  LNRC_RX_FSM                           :  6;		/*  0.. 5, 0x0000003F */
		unsigned int  rsv_6                                 : 26;		/*  6..31, 0xFFFFFFC0 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_LNRC_FSM */

union SENINF4_REG_CSI2_LNRD_FSM {
	struct {	/* 0x1A043A2C */
		unsigned int  LNRD0_RX_FSM                          :  7;		/*  0.. 6, 0x0000007F */
		unsigned int  rsv_7                                 :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  LNRD1_RX_FSM                          :  7;		/*  8..14, 0x00007F00 */
		unsigned int  rsv_15                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  LNRD2_RX_FSM                          :  7;		/* 16..22, 0x007F0000 */
		unsigned int  rsv_23                                :  1;		/* 23..23, 0x00800000 */
		unsigned int  LNRD3_RX_FSM                          :  7;		/* 24..30, 0x7F000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_LNRD_FSM */

union SENINF4_REG_CSI2_FRAME_LINE_NUM {
	struct {	/* 0x1A043A30 */
		unsigned int  FRAME_NUM                             : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  LINE_NUM                              : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_FRAME_LINE_NUM */

union SENINF4_REG_CSI2_GENERIC_SHORT {
	struct {	/* 0x1A043A34 */
		unsigned int  GENERIC_SHORT_PACKET_DT               :  6;		/*  0.. 5, 0x0000003F */
		unsigned int  rsv_6                                 : 10;		/*  6..15, 0x0000FFC0 */
		unsigned int  GENERIC_SHORT_PACKET_DATA             : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_GENERIC_SHORT */

union SENINF4_REG_CSI2_HSRX_DBG {
	struct {	/* 0x1A043A38 */
		unsigned int  DATA_LANE0_HSRX_EN                    :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DATA_LANE1_HSRX_EN                    :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DATA_LANE2_HSRX_EN                    :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  DATA_LANE3_HSRX_EN                    :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  CLOCK_LANE_HSRX_EN                    :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  rsv_5                                 : 27;		/*  5..31, 0xFFFFFFE0 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_HSRX_DBG */

union SENINF4_REG_CSI2_DI {
	struct {	/* 0x1A043A3C */
		unsigned int  VC0                                   :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  DT0                                   :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  VC1                                   :  2;		/*  8.. 9, 0x00000300 */
		unsigned int  DT1                                   :  6;		/* 10..15, 0x0000FC00 */
		unsigned int  VC2                                   :  2;		/* 16..17, 0x00030000 */
		unsigned int  DT2                                   :  6;		/* 18..23, 0x00FC0000 */
		unsigned int  VC3                                   :  2;		/* 24..25, 0x03000000 */
		unsigned int  DT3                                   :  6;		/* 26..31, 0xFC000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_DI */

union SENINF4_REG_CSI2_HS_TRAIL {
	struct {	/* 0x1A043A40 */
		unsigned int  HS_TRAIL_PARAMETER                    :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_HS_TRAIL */

union SENINF4_REG_CSI2_DI_CTRL {
	struct {	/* 0x1A043A44 */
		unsigned int  VC0_INTERLEAVING                      :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DT0_INTERLEAVING                      :  2;		/*  1.. 2, 0x00000006 */
		unsigned int  rsv_3                                 :  5;		/*  3.. 7, 0x000000F8 */
		unsigned int  VC1_INTERLEAVING                      :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  DT1_INTERLEAVING                      :  2;		/*  9..10, 0x00000600 */
		unsigned int  rsv_11                                :  5;		/* 11..15, 0x0000F800 */
		unsigned int  VC2_INTERLEAVING                      :  1;		/* 16..16, 0x00010000 */
		unsigned int  DT2_INTERLEAVING                      :  2;		/* 17..18, 0x00060000 */
		unsigned int  rsv_19                                :  5;		/* 19..23, 0x00F80000 */
		unsigned int  VC3_INTERLEAVING                      :  1;		/* 24..24, 0x01000000 */
		unsigned int  DT3_INTERLEAVING                      :  2;		/* 25..26, 0x06000000 */
		unsigned int  rsv_27                                :  5;		/* 27..31, 0xF8000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_DI_CTRL */

union SENINF4_REG_CSI2_DETECT_CON1 {
	struct {	/* 0x1A043A4C */
		unsigned int  DETECT_SYNC_DISABLE                   :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DETECT_SYNC_MASK                      :  7;		/*  1.. 7, 0x000000FE */
		unsigned int  SYNC_WORD                             : 21;		/*  8..28, 0x1FFFFF00 */
		unsigned int  rsv_29                                :  3;		/* 29..31, 0xE0000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_DETECT_CON1 */

union SENINF4_REG_CSI2_DETECT_CON2 {
	struct {	/* 0x1A043A50 */
		unsigned int  DETECT_ESCAPE_DISABLE                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DETECT_ESCAPE_MASK                    :  7;		/*  1.. 7, 0x000000FE */
		unsigned int  ESCAPE_WORD                           : 21;		/*  8..28, 0x1FFFFF00 */
		unsigned int  rsv_29                                :  3;		/* 29..31, 0xE0000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_DETECT_CON2 */

union SENINF4_REG_CSI2_DETECT_CON3 {
	struct {	/* 0x1A043A54 */
		unsigned int  DETECT_POST_DISABLE                   :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DETECT_POST_MASK                      :  7;		/*  1.. 7, 0x000000FE */
		unsigned int  POST_WORD                             : 21;		/*  8..28, 0x1FFFFF00 */
		unsigned int  rsv_29                                :  3;		/* 29..31, 0xE0000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_DETECT_CON3 */

union SENINF4_REG_CSI2_RLR0_CON0 {
	struct {	/* 0x1A043A58 */
		unsigned int  RLR0_PRBS_PATTERN_SEL                 :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  RLR0_PRBS_SEED_0                      :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  RLR0_PRBS_SEED_1                      :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  RLR0_PRBS_SEED_2                      :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_RLR0_CON0 */

union SENINF4_REG_CSI2_RLR1_CON0 {
	struct {	/* 0x1A043A5C */
		unsigned int  RLR1_PRBS_PATTERN_SEL                 :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  RLR1_PRBS_SEED_0                      :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  RLR1_PRBS_SEED_1                      :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  RLR1_PRBS_SEED_2                      :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_RLR1_CON0 */

union SENINF4_REG_CSI2_RLR2_CON0 {
	struct {	/* 0x1A043A60 */
		unsigned int  RLR2_PRBS_PATTERN_SEL                 :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  RLR2_PRBS_SEED_0                      :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  RLR2_PRBS_SEED_1                      :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  RLR2_PRBS_SEED_2                      :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_RLR2_CON0 */

union SENINF4_REG_CSI2_RLR_CON0 {
	struct {	/* 0x1A043A64 */
		unsigned int  RLRN_PRBS_PATTERN_SEL                 :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  RLRN_PRBS_SEED_0                      :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  RLRN_PRBS_SEED_1                      :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  RLRN_PRBS_SEED_2                      :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_RLR_CON0 */

union SENINF4_REG_CSI2_MUX_CON {
	struct {	/* 0x1A043A68 */
		unsigned int  DPHY_RX_EXTERNAL_EN                   :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  CPHY_TX_EXTERNAL_EN                   :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  CPHY_RX_EXTERNAL_EN                   :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RLR_PATTERN_DELAY_EN                  :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  POST_PACKET_IGNORE_EN                 :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  rsv_5                                 : 27;		/*  5..31, 0xFFFFFFE0 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_MUX_CON */

union SENINF4_REG_CSI2_DETECT_DBG0 {
	struct {	/* 0x1A043A6C */
		unsigned int  DETECT_SYNC_LANE0_ST                  :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DETECT_ESCAPE_LANE0_ST                :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DETECT_POST_LANE0_ST                  :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  POSITION_SYNC_LANE0_ST                :  4;		/*  3.. 6, 0x00000078 */
		unsigned int  POSITION_ESCAPE_LANE0_ST              :  4;		/*  7..10, 0x00000780 */
		unsigned int  rsv_11                                :  1;		/* 11..11, 0x00000800 */
		unsigned int  DETECT_SYNC_LANE1_ST                  :  1;		/* 12..12, 0x00001000 */
		unsigned int  DETECT_ESCAPE_LANE1_ST                :  1;		/* 13..13, 0x00002000 */
		unsigned int  DETECT_POST_LANE1_ST                  :  1;		/* 14..14, 0x00004000 */
		unsigned int  POSITION_SYNC_LANE1_ST                :  4;		/* 15..18, 0x00078000 */
		unsigned int  POSITION_ESCAPE_LANE1_ST              :  4;		/* 19..22, 0x00780000 */
		unsigned int  rsv_23                                :  1;		/* 23..23, 0x00800000 */
		unsigned int  DETECT_SYNC_LANE2_ST                  :  1;		/* 24..24, 0x01000000 */
		unsigned int  DETECT_ESCAPE_LANE2_ST                :  1;		/* 25..25, 0x02000000 */
		unsigned int  DETECT_POST_LANE2_ST                  :  1;		/* 26..26, 0x04000000 */
		unsigned int  POSITION_SYNC_LANE2_ST                :  4;		/* 27..30, 0x78000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_DETECT_DBG0 */

union SENINF4_REG_CSI2_DETECT_DBG1 {
	struct {	/* 0x1A043A70 */
		unsigned int  POSITION_ESCAPE_LANE2_ST              :  4;		/*  0.. 3, 0x0000000F */
		unsigned int  rsv_4                                 : 28;		/*  4..31, 0xFFFFFFF0 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_DETECT_DBG1 */


union SENINF4_REG_CSI2_RESYNC_MERGE_CTL {
	struct {	/* 0x1A043A74 */
		unsigned int  CPHY_LANE_RESYNC_CNT                  :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  rsv_3                                 :  5;		/*  3.. 7, 0x000000F8 */
		unsigned int  LANE_RESYNC_FLUSH_EN                  :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  LANE_RESYNC_DATAOUT_OPTION            :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  BYPASS_LANE_RESYNC                    :  1;		/* 10..10, 0x00000400 */
		unsigned int  CDPHY_SEL                             :  1;		/* 11..11, 0x00000800 */
		unsigned int  rsv_12                                : 20;		/* 12..31, 0xFFFFF000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_RESYNC_MERGE_CTL */

union SENINF4_REG_CSI2_CTRL_TRIO_MUX {
	struct {	/* 0x1A043A78 */
		unsigned int  TRIO0_MUX                             :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  TRIO1_MUX                             :  3;		/*  3.. 5, 0x00000038 */
		unsigned int  TRIO2_MUX                             :  3;		/*  6.. 8, 0x000001C0 */
		unsigned int  TRIO3_MUX                             :  3;		/*  9..11, 0x00000E00 */
		unsigned int  rsv_12                                : 20;		/* 12..31, 0xFFFFF000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_CTRL_TRIO_MUX */

union SENINF4_REG_CSI2_CTRL_TRIO_CON {
	struct {	/* 0x1A043A7C */
		unsigned int  TRIO0_LPRX_EN                         :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  TRIO0_HSRX_EN                         :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  TRIO1_LPRX_EN                         :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  TRIO1_HSRX_EN                         :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  TRIO2_LPRX_EN                         :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  TRIO2_HSRX_EN                         :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  TRIO3_LPRX_EN                         :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  TRIO3_HSRX_EN                         :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_CTRL_TRIO_CON */

union SENINF4_REG_FIX_ADDR_CPHY0_DBG {
	struct {	/* 0x1A043A80 */
		unsigned int  rsv_0                                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_COUNT_CPHY0                     :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  WORD_COUNT_OVER_FLOAT_CPHY0           :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  7;		/* 25..31, 0xFE000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_FIX_ADDR_CPHY0_DBG */

union SENINF4_REG_FIX_ADDR_CPHY1_DBG {
	struct {	/* 0x1A043A84 */
		unsigned int  rsv_0                                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_COUNT_CPHY1                     :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  WORD_COUNT_OVER_FLOAT_CPHY1           :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  7;		/* 25..31, 0xFE000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_FIX_ADDR_CPHY1_DBG */

union SENINF4_REG_FIX_ADDR_CPHY2_DBG {
	struct {	/* 0x1A043A88 */
		unsigned int  rsv_0                                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_COUNT_CPHY2                     :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  WORD_COUNT_OVER_FLOAT_CPHY2           :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  7;		/* 25..31, 0xFE000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_FIX_ADDR_CPHY2_DBG */

union SENINF4_REG_FIX_ADDR_DBG {
	struct {	/* 0x1A043A8C */
		unsigned int  rsv_0                                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_COUNT                           :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  WORD_COUNT_OVER_FLOAT                 :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  7;		/* 25..31, 0xFE000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_FIX_ADDR_DBG */

union SENINF4_REG_WIRE_STATE_DECODE_CPHY0_DBG0 {
	struct {	/* 0x1A043A90 */
		unsigned int  SYMBOL_STREAM0_CPHY0                  : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_WIRE_STATE_DECODE_CPHY0_DBG0 */

union SENINF4_REG_WIRE_STATE_DECODE_CPHY0_DBG1 {
	struct {	/* 0x1A043A94 */
		unsigned int  SYMBOL_STREAM1_CPHY0                  : 10;		/*  0.. 9, 0x000003FF */
		unsigned int  SYMBOL_STREAM_VALID_CPHY0             :  1;		/* 10..10, 0x00000400 */
		unsigned int  rsv_11                                : 21;		/* 11..31, 0xFFFFF800 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_WIRE_STATE_DECODE_CPHY0_DBG1 */

union SENINF4_REG_WIRE_STATE_DECODE_CPHY1_DBG0 {
	struct {	/* 0x1A043A98 */
		unsigned int  SYMBOL_STREAM0_CPHY1                  : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_WIRE_STATE_DECODE_CPHY1_DBG0 */

union SENINF4_REG_WIRE_STATE_DECODE_CPHY1_DBG1 {
	struct {	/* 0x1A043A9C */
		unsigned int  SYMBOL_STREAM1_CPHY1                  : 10;		/*  0.. 9, 0x000003FF */
		unsigned int  SYMBOL_STREAM_VALID_CPHY1             :  1;		/* 10..10, 0x00000400 */
		unsigned int  rsv_11                                : 21;		/* 11..31, 0xFFFFF800 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_WIRE_STATE_DECODE_CPHY1_DBG1 */

union SENINF4_REG_WIRE_STATE_DECODE_CPHY2_DBG0 {
	struct {	/* 0x1A043AA0 */
		unsigned int  SYMBOL_STREAM0_CPHY2                  : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_WIRE_STATE_DECODE_CPHY2_DBG0 */

union SENINF4_REG_WIRE_STATE_DECODE_CPHY2_DBG1 {
	struct {	/* 0x1A043AA4 */
		unsigned int  SYMBOL_STREAM1_CPHY2                  : 10;		/*  0.. 9, 0x000003FF */
		unsigned int  SYMBOL_STREAM_VALID_CPHY2             :  1;		/* 10..10, 0x00000400 */
		unsigned int  rsv_11                                : 21;		/* 11..31, 0xFFFFF800 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_WIRE_STATE_DECODE_CPHY2_DBG1 */

union SENINF4_REG_SYNC_RESYNC_CTL {
	struct {	/* 0x1A043AA8 */
		unsigned int  SYNC_DETECTION_SEL                    :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  FLUSH_VALID                           :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  rsv_4                                 : 28;		/*  4..31, 0xFFFFFFF0 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_SYNC_RESYNC_CTL */

union SENINF4_REG_POST_DETECT_CTL {
	struct {	/* 0x1A043AAC */
		unsigned int  POST_DETECT_DISABLE                   :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  POST_EN                               :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  rsv_2                                 : 30;		/*  2..31, 0xFFFFFFFC */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_POST_DETECT_CTL */

union SENINF4_REG_WIRE_STATE_DECODE_CONFIG {
	struct {	/* 0x1A043AB0 */
		unsigned int  INIT_STATE_DECODE                     :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  rsv_3                                 : 29;		/*  3..31, 0xFFFFFFF8 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_WIRE_STATE_DECODE_CONFIG */

union SENINF4_REG_CSI2_CPHY_LNRD_FSM {
	struct {	/* 0x1A043AB4 */
		unsigned int  rsv_0                                 :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  TRIO0_RX_FSM                          :  7;		/*  8..14, 0x00007F00 */
		unsigned int  rsv_15                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  TRIO1_RX_FSM                          :  7;		/* 16..22, 0x007F0000 */
		unsigned int  rsv_23                                :  1;		/* 23..23, 0x00800000 */
		unsigned int  TRIO2_RX_FSM                          :  7;		/* 24..30, 0x7F000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_CPHY_LNRD_FSM */

union SENINF4_REG_FIX_ADDR_CPHY0_DBG0 {
	struct {	/* 0x1A043AB8 */
		unsigned int  WORD_COUNT_CPHY0_DBG0                 : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_FIX_ADDR_CPHY0_DBG0 */

union SENINF4_REG_FIX_ADDR_CPHY0_DBG1 {
	struct {	/* 0x1A043ABC */
		unsigned int  WORD_COUNT_CPHY0_DBG1                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_RECORD_CPHY0_DBG0               : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_FIX_ADDR_CPHY0_DBG1 */

union SENINF4_REG_FIX_ADDR_CPHY0_DBG2 {
	struct {	/* 0x1A043AC0 */
		unsigned int  ERROR_RECORD_CPHY0_DBG1               : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_FIX_ADDR_CPHY0_DBG2 */

union SENINF4_REG_FIX_ADDR_CPHY1_DBG0 {
	struct {	/* 0x1A043AC4 */
		unsigned int  WORD_COUNT_CPHY1_DBG0                 : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_FIX_ADDR_CPHY1_DBG0 */

union SENINF4_REG_FIX_ADDR_CPHY1_DBG1 {
	struct {	/* 0x1A043AC8 */
		unsigned int  WORD_COUNT_CPHY1_DBG1                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_RECORD_CPHY1_DBG0               : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_FIX_ADDR_CPHY1_DBG1 */

union SENINF4_REG_FIX_ADDR_CPHY1_DBG2 {
	struct {	/* 0x1A043ACC */
		unsigned int  ERROR_RECORD_CPHY1_DBG1               : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_FIX_ADDR_CPHY1_DBG2 */

union SENINF4_REG_FIX_ADDR_CPHY2_DBG0 {
	struct {	/* 0x1A043AD0 */
		unsigned int  WORD_COUNT_CPHY2_DBG0                 : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_FIX_ADDR_CPHY2_DBG0 */

union SENINF4_REG_FIX_ADDR_CPHY2_DBG1 {
	struct {	/* 0x1A043AD4 */
		unsigned int  WORD_COUNT_CPHY2_DBG1                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_RECORD_CPHY2_DBG0               : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_FIX_ADDR_CPHY2_DBG1 */

union SENINF4_REG_FIX_ADDR_CPHY2_DBG2 {
	struct {	/* 0x1A043AD8 */
		unsigned int  ERROR_RECORD_CPHY2_DBG1               : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_FIX_ADDR_CPHY2_DBG2 */

union SENINF4_REG_FIX_ADDR_DBG0 {
	struct {	/* 0x1A043ADC */
		unsigned int  WORD_COUNT_DBG0                       : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_FIX_ADDR_DBG0 */

union SENINF4_REG_FIX_ADDR_DBG1 {
	struct {	/* 0x1A043AE0 */
		unsigned int  WORD_COUNT_DBG1                       : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_RECORD_DBG0                     : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_FIX_ADDR_DBG1 */

union SENINF4_REG_FIX_ADDR_DBG2 {
	struct {	/* 0x1A043AE4 */
		unsigned int  ERROR_RECORD_DBG1                     : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_FIX_ADDR_DBG2 */

union SENINF4_REG_CSI2_MODE {
	struct {	/* 0x1A043AE8 */
		unsigned int  csr_csi2_mode                         :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  csr_csi2_header_len                   :  3;		/*  8..10, 0x00000700 */
		unsigned int  rsv_11                                :  5;		/* 11..15, 0x0000F800 */
		unsigned int  csr_cphy_di_pos                       :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  csr_cphy_wc_pos                       :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_MODE */


union SENINF4_REG_CSI2_DI_EXT {
	struct {	/* 0x1A043AF0 */
		unsigned int  VC4                                   :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  DT4                                   :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  VC5                                   :  2;		/*  8.. 9, 0x00000300 */
		unsigned int  DT5                                   :  6;		/* 10..15, 0x0000FC00 */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_DI_EXT */

union SENINF4_REG_CSI2_DI_CTRL_EXT {
	struct {	/* 0x1A043AF4 */
		unsigned int  VC4_INTERLEAVING                      :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DT4_INTERLEAVING                      :  2;		/*  1.. 2, 0x00000006 */
		unsigned int  rsv_3                                 :  5;		/*  3.. 7, 0x000000F8 */
		unsigned int  VC5_INTERLEAVING                      :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  DT5_INTERLEAVING                      :  2;		/*  9..10, 0x00000600 */
		unsigned int  rsv_11                                : 21;		/* 11..31, 0xFFFFF800 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_DI_CTRL_EXT */

union SENINF4_REG_CSI2_CPHY_LOOPBACK {
	struct {	/* 0x1A043AF8 */
		unsigned int  TRIGGER_SYNC_INIT                     :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RELEASE_SYNC_INIT                     :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  rsv_2                                 : 30;		/*  2..31, 0xFFFFFFFC */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_CPHY_LOOPBACK */

union SENINF4_REG_CSI2_PROGSEQ_0 {
	struct {	/* 0x1A043B00 */
		unsigned int  PROGSEQ_S0                            :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  rsv_3                                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  PROGSEQ_S1                            :  3;		/*  4.. 6, 0x00000070 */
		unsigned int  rsv_7                                 :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  PROGSEQ_S2                            :  3;		/*  8..10, 0x00000700 */
		unsigned int  rsv_11                                :  1;		/* 11..11, 0x00000800 */
		unsigned int  PROGSEQ_S3                            :  3;		/* 12..14, 0x00007000 */
		unsigned int  rsv_15                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  PROGSEQ_S4                            :  3;		/* 16..18, 0x00070000 */
		unsigned int  rsv_19                                :  1;		/* 19..19, 0x00080000 */
		unsigned int  PROGSEQ_S5                            :  3;		/* 20..22, 0x00700000 */
		unsigned int  rsv_23                                :  1;		/* 23..23, 0x00800000 */
		unsigned int  PROGSEQ_S6                            :  3;		/* 24..26, 0x07000000 */
		unsigned int  rsv_27                                :  1;		/* 27..27, 0x08000000 */
		unsigned int  PROGSEQ_S7                            :  3;		/* 28..30, 0x70000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_PROGSEQ_0 */

union SENINF4_REG_CSI2_PROGSEQ_1 {
	struct {	/* 0x1A043B04 */
		unsigned int  PROGSEQ_S8                            :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  rsv_3                                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  PROGSEQ_S9                            :  3;		/*  4.. 6, 0x00000070 */
		unsigned int  rsv_7                                 :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  PROGSEQ_S10                           :  3;		/*  8..10, 0x00000700 */
		unsigned int  rsv_11                                :  1;		/* 11..11, 0x00000800 */
		unsigned int  PROGSEQ_S11                           :  3;		/* 12..14, 0x00007000 */
		unsigned int  rsv_15                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  PROGSEQ_S12                           :  3;		/* 16..18, 0x00070000 */
		unsigned int  rsv_19                                :  1;		/* 19..19, 0x00080000 */
		unsigned int  PROGSEQ_S13                           :  3;		/* 20..22, 0x00700000 */
		unsigned int  rsv_23                                :  9;		/* 23..31, 0xFF800000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_PROGSEQ_1 */


union SENINF4_REG_CSI2_INT_EN_EXT {
	struct {	/* 0x1A043B10 */
		unsigned int  rsv_0                                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DPHY0_RESYNC_FIFO_OVERFLOW            :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DPHY1_RESYNC_FIFO_OVERFLOW            :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  DPHY2_RESYNC_FIFO_OVERFLOW            :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  DPHY3_RESYNC_FIFO_OVERFLOW            :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  rsv_5                                 :  3;		/*  5.. 7, 0x000000E0 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO0                 :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO1                 :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO2                 :  1;		/* 10..10, 0x00000400 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO3                 :  1;		/* 11..11, 0x00000800 */
		unsigned int  rsv_12                                : 19;		/* 12..30, 0x7FFFF000 */
		unsigned int  INT_WCLR_EN                           :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_INT_EN_EXT */

union SENINF4_REG_CSI2_INT_STATUS_EXT {
	struct {	/* 0x1A043B14 */
		unsigned int  rsv_0                                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DPHY0_RESYNC_FIFO_OVERFLOW_STA        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DPHY1_RESYNC_FIFO_OVERFLOW_STA        :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  DPHY2_RESYNC_FIFO_OVERFLOW_STA        :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  DPHY3_RESYNC_FIFO_OVERFLOW_STA        :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  rsv_5                                 :  3;		/*  5.. 7, 0x000000E0 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO0                 :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO1                 :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO2                 :  1;		/* 10..10, 0x00000400 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO3                 :  1;		/* 11..11, 0x00000800 */
		unsigned int  rsv_12                                : 20;		/* 12..31, 0xFFFFF000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_INT_STATUS_EXT */

union SENINF4_REG_CSI2_CPHY_FIX_POINT_RST {
	struct {	/* 0x1A043B18 */
		unsigned int  CPHY_FIX_POINT_RST                    :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  CPHY_FIX_POINT_RST_MODE               :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  rsv_2                                 : 30;		/*  2..31, 0xFFFFFFFC */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_CPHY_FIX_POINT_RST */

union SENINF4_REG_CSI2_RLR3_CON0 {
	struct {	/* 0x1A043B1C */
		unsigned int  RLR3_PRBS_PATTERN_SEL                 :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  RLR3_PRBS_SEED_0                      :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  RLR3_PRBS_SEED_1                      :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  RLR3_PRBS_SEED_2                      :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_RLR3_CON0 */


union SENINF4_REG_CSI2_DPHY_SYNC {
	struct {	/* 0x1A043B20 */
		unsigned int  SYNC_SEQ_MASK_0                       : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  SYNC_SEQ_PAT_0                        : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_DPHY_SYNC */

union SENINF4_REG_CSI2_DESKEW_SYNC {
	struct {	/* 0x1A043B24 */
		unsigned int  SYNC_SEQ_MASK_1                       : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  SYNC_SEQ_PAT_1                        : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_DESKEW_SYNC */

union SENINF4_REG_CSI2_DETECT_DBG2 {
	struct {	/* 0x1A043B28 */
		unsigned int  DETECT_SYNC_LANE3_ST                  :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DETECT_ESCAPE_LANE3_ST                :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DETECT_POST_LANE3_ST                  :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  POSITION_SYNC_LANE3_ST                :  4;		/*  3.. 6, 0x00000078 */
		unsigned int  POSITION_ESCAPE_LANE3_ST              :  4;		/*  7..10, 0x00000780 */
		unsigned int  rsv_11                                : 21;		/* 11..31, 0xFFFFF800 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_DETECT_DBG2 */

union SENINF4_REG_FIX_ADDR_CPHY3_DBG0 {
	struct {	/* 0x1A043B30 */
		unsigned int  WORD_COUNT_CPHY3_DBG0                 : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_FIX_ADDR_CPHY3_DBG0 */

union SENINF4_REG_FIX_ADDR_CPHY3_DBG1 {
	struct {	/* 0x1A043B34 */
		unsigned int  WORD_COUNT_CPHY3_DBG1                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_RECORD_CPHY3_DBG0               : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_FIX_ADDR_CPHY3_DBG1 */

union SENINF4_REG_FIX_ADDR_CPHY3_DBG2 {
	struct {	/* 0x1A043B38 */
		unsigned int  ERROR_RECORD_CPHY3_DBG1               : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_FIX_ADDR_CPHY3_DBG2 */

union SENINF4_REG_CSI2_DI_EXT_2 {
	struct {	/* 0x1A043B3C */
		unsigned int  VC6                                   :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  DT6                                   :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  VC7                                   :  2;		/*  8.. 9, 0x00000300 */
		unsigned int  DT7                                   :  6;		/* 10..15, 0x0000FC00 */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_DI_EXT_2 */

union SENINF4_REG_CSI2_DI_CTRL_EXT_2 {
	struct {	/* 0x1A043B40 */
		unsigned int  VC6_INTERLEAVING                      :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DT6_INTERLEAVING                      :  2;		/*  1.. 2, 0x00000006 */
		unsigned int  rsv_3                                 :  5;		/*  3.. 7, 0x000000F8 */
		unsigned int  VC7_INTERLEAVING                      :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  DT7_INTERLEAVING                      :  2;		/*  9..10, 0x00000600 */
		unsigned int  rsv_11                                : 21;		/* 11..31, 0xFFFFF800 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_CSI2_DI_CTRL_EXT_2 */


union SENINF4_REG_WIRE_STATE_DECODE_CPHY3_DBG0 {
	struct {	/* 0x1A043B44 */
		unsigned int  SYMBOL_STREAM0_CPHY3                  : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_WIRE_STATE_DECODE_CPHY3_DBG0 */

union SENINF4_REG_WIRE_STATE_DECODE_CPHY3_DBG1 {
	struct {	/* 0x1A043B48 */
		unsigned int  SYMBOL_STREAM1_CPHY3                  : 10;		/*  0.. 9, 0x000003FF */
		unsigned int  SYMBOL_STREAM_VALID_CPHY3             :  1;		/* 10..10, 0x00000400 */
		unsigned int  rsv_11                                : 21;		/* 11..31, 0xFFFFF800 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_WIRE_STATE_DECODE_CPHY3_DBG1 */


union SENINF4_REG_MUX_CTRL {
	struct {	/* 0x1A043D00 */
		unsigned int  SENINF_MUX_SW_RST                     :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  SENINF_IRQ_SW_RST                     :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  rsv_2                                 :  2;		/*  2.. 3, 0x0000000C */
		unsigned int  SENINF_MUX_RDY_MODE                   :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  SENINF_MUX_RDY_VALUE                  :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  rsv_6                                 :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  SENINF_HSYNC_MASK                     :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  SENINF_PIX_SEL                        :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  SENINF_VSYNC_POL                      :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  SENINF_HSYNC_POL                      :  1;		/* 10..10, 0x00000400 */
		unsigned int  OVERRUN_RST_EN                        :  1;		/* 11..11, 0x00000800 */
		unsigned int  SENINF_SRC_SEL                        :  4;		/* 12..15, 0x0000F000 */
		unsigned int  FIFO_PUSH_EN                          :  6;		/* 16..21, 0x003F0000 */
		unsigned int  FIFO_FLUSH_EN                         :  6;		/* 22..27, 0x0FC00000 */
		unsigned int  FIFO_FULL_WR_EN                       :  2;		/* 28..29, 0x30000000 */
		unsigned int  CROP_EN                               :  1;		/* 30..30, 0x40000000 */
		unsigned int  SENINF_MUX_EN                         :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_MUX_CTRL */

union SENINF4_REG_MUX_INTEN {
	struct {	/* 0x1A043D04 */
		unsigned int  SENINF_OVERRUN_IRQ_EN                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  SENINF_CRCERR_IRQ_EN                  :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  SENINF_FSMERR_IRQ_EN                  :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  SENINF_VSIZEERR_IRQ_EN                :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  SENINF_HSIZEERR_IRQ_EN                :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  SENINF_SENSOR_VSIZEERR_IRQ_EN         :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  SENINF_SENSOR_HSIZEERR_IRQ_EN         :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  rsv_7                                 : 24;		/*  7..30, 0x7FFFFF80 */
		unsigned int  SENINF_IRQ_CLR_SEL                    :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_MUX_INTEN */

union SENINF4_REG_MUX_INTSTA {
	struct {	/* 0x1A043D08 */
		unsigned int  SENINF_OVERRUN_IRQ_STA                :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  SENINF_CRCERR_IRQ_STA                 :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  SENINF_FSMERR_IRQ_STA                 :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  SENINF_VSIZEERR_IRQ_STA               :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  SENINF_HSIZEERR_IRQ_STA               :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  SENINF_SENSOR_VSIZEERR_IRQ_STA        :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  SENINF_SENSOR_HSIZEERR_IRQ_STA        :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  rsv_7                                 : 25;		/*  7..31, 0xFFFFFF80 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_MUX_INTSTA */

union SENINF4_REG_MUX_SIZE {
	struct {	/* 0x1A043D0C */
		unsigned int  SENINF_VSIZE                          : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  SENINF_HSIZE                          : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_MUX_SIZE */

union SENINF4_REG_MUX_DEBUG_1 {
	struct {	/* 0x1A043D10 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_MUX_DEBUG_1 */

union SENINF4_REG_MUX_DEBUG_2 {
	struct {	/* 0x1A043D14 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_MUX_DEBUG_2 */

union SENINF4_REG_MUX_DEBUG_3 {
	struct {	/* 0x1A043D18 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_MUX_DEBUG_3 */

union SENINF4_REG_MUX_DEBUG_4 {
	struct {	/* 0x1A043D1C */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_MUX_DEBUG_4 */

union SENINF4_REG_MUX_DEBUG_5 {
	struct {	/* 0x1A043D20 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_MUX_DEBUG_5 */

union SENINF4_REG_MUX_DEBUG_6 {
	struct {	/* 0x1A043D24 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_MUX_DEBUG_6 */

union SENINF4_REG_MUX_DEBUG_7 {
	struct {	/* 0x1A043D28 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_MUX_DEBUG_7 */

union SENINF4_REG_MUX_SPARE {
	struct {	/* 0x1A043D2C */
		unsigned int  rsv_0                                 :  9;		/*  0.. 8, 0x000001FF */
		unsigned int  SENINF_CRC_SEL                        :  2;		/*  9..10, 0x00000600 */
		unsigned int  SENINF_VCNT_SEL                       :  2;		/* 11..12, 0x00001800 */
		unsigned int  SENINF_FIFO_FULL_SEL                  :  1;		/* 13..13, 0x00002000 */
		unsigned int  SENINF_SPARE                          :  6;		/* 14..19, 0x000FC000 */
		unsigned int  rsv_20                                : 12;		/* 20..31, 0xFFF00000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_MUX_SPARE */

union SENINF4_REG_MUX_DATA {
	struct {	/* 0x1A043D30 */
		unsigned int  SENINF_DATA0                          : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  SENINF_DATA1                          : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_MUX_DATA */

union SENINF4_REG_MUX_DATA_CNT {
	struct {	/* 0x1A043D34 */
		unsigned int  SENINF_DATA_CNT                       : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_MUX_DATA_CNT */

union SENINF4_REG_MUX_CROP {
	struct {	/* 0x1A043D38 */
		unsigned int  SENINF_CROP_X1                        : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  SENINF_CROP_X2                        : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_MUX_CROP */

union SENINF4_REG_MUX_CTRL_EXT {
	struct {	/* 0x1A043D3C */
		unsigned int  SENINF_SRC_SEL_EXT                    :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  rsv_2                                 :  2;		/*  2.. 3, 0x0000000C */
		unsigned int  SENINF_PIX_SEL_EXT                    :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  rsv_5                                 : 27;		/*  5..31, 0xFFFFFFE0 */
	} Bits;
	unsigned int Raw;
};	/* SENINF4_MUX_CTRL_EXT */

union SENINF5_REG_CTRL {
	struct {	/* 0x1A044200 */
		unsigned int  SENINF_EN                             :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  NCSI2_SW_RST                          :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  OCSI2_SW_RST                          :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  CCIR_SW_RST                           :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  CKGEN_SW_RST                          :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  TEST_MODEL_SW_RST                     :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  SCAM_SW_RST                           :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  CSI2_SW_RST                           :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  CSI3_SW_RST                           :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  rsv_9                                 :  3;		/*  9..11, 0x00000E00 */
		unsigned int  SENINF_SRC_SEL                        :  4;		/* 12..15, 0x0000F000 */
		unsigned int  rsv_16                                :  4;		/* 16..19, 0x000F0000 */
		unsigned int  SENINF_DEBUG_SEL                      :  4;		/* 20..23, 0x00F00000 */
		unsigned int  rsv_24                                :  4;		/* 24..27, 0x0F000000 */
		unsigned int  PAD2CAM_DATA_SEL                      :  3;		/* 28..30, 0x70000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CTRL */

union SENINF5_REG_CTRL_EXT {
	struct {	/* 0x1A044204 */
		unsigned int  SENINF_OCSI2_IP_EN                    :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  SENINF_TESTMDL_IP_EN                  :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  rsv_2                                 :  2;		/*  2.. 3, 0x0000000C */
		unsigned int  SENINF_SCAM_IP_EN                     :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  SENINF_NCSI2_IP_EN                    :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  SENINF_CSI2_IP_EN                     :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  SENINF_CSI3_IP_EN                     :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  rsv_8                                 :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  SENINF_SRC_SEL_EXT                    :  2;		/* 16..17, 0x00030000 */
		unsigned int  rsv_18                                : 14;		/* 18..31, 0xFFFC0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CTRL_EXT */

union SENINF5_REG_ASYNC_CTRL {
	struct {	/* 0x1A044208 */
		unsigned int  SENINF_ASYNC_FIFO_RST                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  SENINF_HSYNC_MASK                     :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  SENINF_VSYNC_POL                      :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  SENINF_HSYNC_POL                      :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  rsv_4                                 : 12;		/*  4..15, 0x0000FFF0 */
		unsigned int  FIFO_PUSH_EN                          :  6;		/* 16..21, 0x003F0000 */
		unsigned int  rsv_22                                :  2;		/* 22..23, 0x00C00000 */
		unsigned int  FIFO_FLUSH_EN                         :  6;		/* 24..29, 0x3F000000 */
		unsigned int  rsv_30                                :  2;		/* 30..31, 0xC0000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_ASYNC_CTRL */

union SENINF_REG_TG5_PH_CNT {
	struct {	/* 0x1A044600 */
		unsigned int  TGCLK_SEL                             :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  CLKFL_POL                             :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  rsv_3                                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  EXT_RST                               :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  EXT_PWRDN                             :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  PAD_PCLK_INV                          :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  CAM_PCLK_INV                          :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  rsv_8                                 : 20;		/*  8..27, 0x0FFFFF00 */
		unsigned int  CLKPOL                                :  1;		/* 28..28, 0x10000000 */
		unsigned int  ADCLK_EN                              :  1;		/* 29..29, 0x20000000 */
		unsigned int  rsv_30                                :  1;		/* 30..30, 0x40000000 */
		unsigned int  PCEN                                  :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TG5_PH_CNT */

union SENINF_REG_TG5_SEN_CK {
	struct {	/* 0x1A044604 */
		unsigned int  CLKFL                                 :  6;		/*  0.. 5, 0x0000003F */
		unsigned int  rsv_6                                 :  2;		/*  6.. 7, 0x000000C0 */
		unsigned int  CLKRS                                 :  6;		/*  8..13, 0x00003F00 */
		unsigned int  rsv_14                                :  2;		/* 14..15, 0x0000C000 */
		unsigned int  CLKCNT                                :  6;		/* 16..21, 0x003F0000 */
		unsigned int  rsv_22                                : 10;		/* 22..31, 0xFFC00000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TG5_SEN_CK */

union SENINF_REG_TG5_TM_CTL {
	struct {	/* 0x1A044608 */
		unsigned int  TM_EN                                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  TM_RST                                :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  TM_FMT                                :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  rsv_3                                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  TM_PAT                                :  4;		/*  4.. 7, 0x000000F0 */
		unsigned int  TM_VSYNC                              :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  TM_DUMMYPXL                           :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  rsv_24                                :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TG5_TM_CTL */

union SENINF_REG_TG5_TM_SIZE {
	struct {	/* 0x1A04460C */
		unsigned int  TM_PXL                                : 13;		/*  0..12, 0x00001FFF */
		unsigned int  rsv_13                                :  3;		/* 13..15, 0x0000E000 */
		unsigned int  TM_LINE                               : 14;		/* 16..29, 0x3FFF0000 */
		unsigned int  rsv_30                                :  2;		/* 30..31, 0xC0000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TG5_TM_SIZE */

union SENINF_REG_TG5_TM_CLK {
	struct {	/* 0x1A044610 */
		unsigned int  TM_CLK_CNT                            :  4;		/*  0.. 3, 0x0000000F */
		unsigned int  rsv_4                                 : 12;		/*  4..15, 0x0000FFF0 */
		unsigned int  TM_CLRBAR_OFT                         : 10;		/* 16..25, 0x03FF0000 */
		unsigned int  rsv_26                                :  2;		/* 26..27, 0x0C000000 */
		unsigned int  TM_CLRBAR_IDX                         :  3;		/* 28..30, 0x70000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TG5_TM_CLK */

union SENINF_REG_TG5_TM_STP {
	struct {	/* 0x1A044614 */
		unsigned int  TG1_TM_STP                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF_TG5_TM_STP */

union MIPI_REG_RX_CON24_CSI4 {
	struct {	/* 0x1A044824 */
		unsigned int  CSI0_BIST_NUM                         :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  CSI0_BIST_EN                          :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  rsv_3                                 :  2;		/*  3.. 4, 0x00000018 */
		unsigned int  CSI0_BIST_FIX_PAT                     :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  CSI0_BIST_CLK_SEL                     :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  CSI0_BIST_CLK4X_SEL                   :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  CSI0_BIST_TERM_DELAY                  :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  CSI0_BIST_SETTLE_DELAY                :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  CSI0_BIST_LN0_MUX                     :  2;		/* 24..25, 0x03000000 */
		unsigned int  CSI0_BIST_LN1_MUX                     :  2;		/* 26..27, 0x0C000000 */
		unsigned int  CSI0_BIST_LN2_MUX                     :  2;		/* 28..29, 0x30000000 */
		unsigned int  CSI0_BIST_LN3_MUX                     :  2;		/* 30..31, 0xC0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON24_CSI4 */

union MIPI_REG_RX_CON28_CSI4 {
	struct {	/* 0x1A044828 */
		unsigned int  CSI0_BIST_START                       :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  CSI0_BIST_DATA_OK                     :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  CSI0_BIST_HS_FSM_OK                   :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  CSI0_BIST_LANE_FSM_OK                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  CSI0_BIST_CSI2_DATA_OK                :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  rsv_5                                 : 27;		/*  5..31, 0xFFFFFFE0 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON28_CSI4 */

union MIPI_REG_RX_CON34_CSI4 {
	struct {	/* 0x1A044834 */
		unsigned int  BIST_MODE                             :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  rsv_1                                 : 21;		/*  1..21, 0x003FFFFE */
		unsigned int  CSI0_BIST_HSDET_MUX                   :  2;		/* 22..23, 0x00C00000 */
		unsigned int  CSI0_BIST_LN4_MUX                     :  2;		/* 24..25, 0x03000000 */
		unsigned int  CSI0_BIST_LN5_MUX                     :  2;		/* 26..27, 0x0C000000 */
		unsigned int  CSI0_BIST_LN6_MUX                     :  2;		/* 28..29, 0x30000000 */
		unsigned int  CSI0_BIST_LN7_MUX                     :  2;		/* 30..31, 0xC0000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON34_CSI4 */

union MIPI_REG_RX_CON38_CSI4 {
	struct {	/* 0x1A044838 */
		unsigned int  MIPI_RX_SW_CTRL_MODE                  :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  MIPI_RX_SW_CAL_MODE                   :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  MIPI_RX_HW_CAL_START                  :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  MIPI_RX_HW_CAL_OPTION                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  MIPI_RX_SW_RST                        :  5;		/*  4.. 8, 0x000001F0 */
		unsigned int  MIPI_RX_SW_CPHY_TX_MODE               :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  MIPI_RX_SW_CPHY_RX_MODE               :  1;		/* 10..10, 0x00000400 */
		unsigned int  rsv_11                                :  5;		/* 11..15, 0x0000F800 */
		unsigned int  rg_ckphase_trio0                      :  5;		/* 16..20, 0x001F0000 */
		unsigned int  rsv_21                                :  1;		/* 21..21, 0x00200000 */
		unsigned int  rg_ckphase_trio1                      :  5;		/* 22..26, 0x07C00000 */
		unsigned int  rg_ckphase_trio2                      :  5;		/* 27..31, 0xF8000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON38_CSI4 */

union MIPI_REG_RX_CON3C_CSI4 {
	struct {	/* 0x1A04483C */
		unsigned int  MIPI_RX_SW_CTRL_                      : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON3C_CSI4 */

union MIPI_REG_RX_CON7C_CSI4 {
	struct {	/* 0x1A04487C */
		unsigned int  DA_CSI0_LNRD0_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DA_CSI0_LNRD0_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DA_CSI0_LNRD0_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON7C_CSI4 */

union MIPI_REG_RX_CON80_CSI4 {
	struct {	/* 0x1A044880 */
		unsigned int  DA_CSI0_LNRD1_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DA_CSI0_LNRD1_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DA_CSI0_LNRD1_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON80_CSI4 */

union MIPI_REG_RX_CON84_CSI4 {
	struct {	/* 0x1A044884 */
		unsigned int  DA_CSI0_LNRD2_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DA_CSI0_LNRD2_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DA_CSI0_LNRD2_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON84_CSI4 */

union MIPI_REG_RX_CON88_CSI4 {
	struct {	/* 0x1A044888 */
		unsigned int  DA_CSI0_LNRD3_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DA_CSI0_LNRD3_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DA_CSI0_LNRD3_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON88_CSI4 */

union MIPI_REG_RX_CON8C_CSI4 {
	struct {	/* 0x1A04488C */
		unsigned int  RG_CSI0_LNRD0_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0_LNRD0_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0_LNRD0_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON8C_CSI4 */

union MIPI_REG_RX_CON90_CSI4 {
	struct {	/* 0x1A044890 */
		unsigned int  RG_CSI0_LNRD1_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0_LNRD1_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0_LNRD1_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON90_CSI4 */

union MIPI_REG_RX_CON94_CSI4 {
	struct {	/* 0x1A044894 */
		unsigned int  RG_CSI0_LNRD2_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0_LNRD2_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0_LNRD2_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON94_CSI4 */

union MIPI_REG_RX_CON98_CSI4 {
	struct {	/* 0x1A044898 */
		unsigned int  RG_CSI0_LNRD3_HSRX_DELAY_EN           :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0_LNRD3_HSRX_DELAY_APPLY        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0_LNRD3_HSRX_DELAY_CODE         :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CON98_CSI4 */

union MIPI_REG_RX_CONA0_CSI4 {
	struct {	/* 0x1A0448A0 */
		unsigned int  RG_CSI0_LNRC_HSRX_DELAY_EN            :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RG_CSI0_LNRC_HSRX_DELAY_APPLY         :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  RG_CSI0_LNRC_HSRX_DELAY_CODE          :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONA0_CSI4 */

union MIPI_REG_RX_CONB0_CSI4 {
	struct {	/* 0x1A0448B0 */
		unsigned int  Delay_APPLY_MODE                      :  4;		/*  0.. 3, 0x0000000F */
		unsigned int  rsv_4                                 :  3;		/*  4.. 6, 0x00000070 */
		unsigned int  DESKEW_SW_RST                         :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  DESKEW_TRIGGER_MODE                   :  3;		/*  8..10, 0x00000700 */
		unsigned int  rsv_11                                :  1;		/* 11..11, 0x00000800 */
		unsigned int  DESKEW_ACC_MODE                       :  4;		/* 12..15, 0x0000F000 */
		unsigned int  DESKEW_CSI2_RST_ENABLE                :  1;		/* 16..16, 0x00010000 */
		unsigned int  rsv_17                                : 13;		/* 17..29, 0x3FFE0000 */
		unsigned int  DESKEW_IP_SEL                         :  1;		/* 30..30, 0x40000000 */
		unsigned int  DESKEW_ENABLE                         :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONB0_CSI4 */

union MIPI_REG_RX_CONB4_CSI4 {
	struct {	/* 0x1A0448B4 */
		unsigned int  SYNC_CODE_MASK                        : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  EXPECTED_SYNC_CODE                    : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONB4_CSI4 */

union MIPI_REG_RX_CONB8_CSI4 {
	struct {	/* 0x1A0448B8 */
		unsigned int  DESKEW_SETUP_TIME                     :  4;		/*  0.. 3, 0x0000000F */
		unsigned int  rsv_4                                 :  4;		/*  4.. 7, 0x000000F0 */
		unsigned int  DESKEW_HOLD_TIME                      :  4;		/*  8..11, 0x00000F00 */
		unsigned int  rsv_12                                :  4;		/* 12..15, 0x0000F000 */
		unsigned int  DESKEW_TIME_OUT                       :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  DESKEW_TIME_OUT_EN                    :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  7;		/* 25..31, 0xFE000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONB8_CSI4 */

union MIPI_REG_RX_CONBC_CSI4 {
	struct {	/* 0x1A0448BC */
		unsigned int  DESKEW_DETECTION_MODE                 :  4;		/*  0.. 3, 0x0000000F */
		unsigned int  rsv_4                                 :  4;		/*  4.. 7, 0x000000F0 */
		unsigned int  DESKEW_DETECTION_CNT                  :  7;		/*  8..14, 0x00007F00 */
		unsigned int  rsv_15                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  DESKEW_DELAY_APPLY_MODE               :  4;		/* 16..19, 0x000F0000 */
		unsigned int  rsv_20                                :  4;		/* 20..23, 0x00F00000 */
		unsigned int  DESKEW_LANE_NUMBER                    :  2;		/* 24..25, 0x03000000 */
		unsigned int  rsv_26                                :  6;		/* 26..31, 0xFC000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONBC_CSI4 */

union MIPI_REG_RX_CONC0_CSI4 {
	struct {	/* 0x1A0448C0 */
		unsigned int  DESKEW_INTERRUPT_ENABLE               : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  rsv_16                                : 15;		/* 16..30, 0x7FFF0000 */
		unsigned int  DESKEW_INTERRUPT_W1C_EN               :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONC0_CSI4 */

union MIPI_REG_RX_CONC4_CSI4 {
	struct {	/* 0x1A0448C4 */
		unsigned int  DESKEW_INTERRUPT_STATUS               : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONC4_CSI4 */

union MIPI_REG_RX_CONC8_CSI4 {
	struct {	/* 0x1A0448C8 */
		unsigned int  DESKEW_DEBUG_MUX_SELECT               :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONC8_CSI4 */

union MIPI_REG_RX_CONCC_CSI4 {
	struct {	/* 0x1A0448CC */
		unsigned int  DESKEW_DEBUG_OUTPUTS                  : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_CONCC_CSI4 */

union MIPI_REG_RX_COND0_CSI4 {
	struct {	/* 0x1A0448D0 */
		unsigned int  DESKEW_DELAY_LENGTH                   :  6;		/*  0.. 5, 0x0000003F */
		unsigned int  rsv_6                                 : 26;		/*  6..31, 0xFFFFFFC0 */
	} Bits;
	unsigned int Raw;
};	/* MIPI_RX_COND0_CSI4 */

union SENINF5_REG_CSI2_CTL {
	struct {	/* 0x1A044A00 */
		unsigned int  DATA_LANE0_EN                         :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DATA_LANE1_EN                         :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DATA_LANE2_EN                         :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  DATA_LANE3_EN                         :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  CLOCK_LANE_EN                         :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  ECC_EN                                :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  CRC_EN                                :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  HSRX_DET_EN                           :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  HS_PRPR_EN                            :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  HS_END_EN                             :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  rsv_10                                :  2;		/* 10..11, 0x00000C00 */
		unsigned int  GENERIC_LONG_PACKET_EN                :  1;		/* 12..12, 0x00001000 */
		unsigned int  IMAGE_PACKET_EN                       :  1;		/* 13..13, 0x00002000 */
		unsigned int  BYTE2PIXEL_EN                         :  1;		/* 14..14, 0x00004000 */
		unsigned int  VS_TYPE                               :  1;		/* 15..15, 0x00008000 */
		unsigned int  ED_SEL                                :  1;		/* 16..16, 0x00010000 */
		unsigned int  rsv_17                                :  1;		/* 17..17, 0x00020000 */
		unsigned int  FLUSH_MODE                            :  2;		/* 18..19, 0x000C0000 */
		unsigned int  rsv_20                                :  5;		/* 20..24, 0x01F00000 */
		unsigned int  HS_TRAIL_EN                           :  1;		/* 25..25, 0x02000000 */
		unsigned int  rsv_26                                :  1;		/* 26..26, 0x04000000 */
		unsigned int  CLOCK_HS_OPTION                       :  1;		/* 27..27, 0x08000000 */
		unsigned int  VS_OUT_CYCLE_NUMBER                   :  2;		/* 28..29, 0x30000000 */
		unsigned int  rsv_30                                :  2;		/* 30..31, 0xC0000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_CTL */

union SENINF5_REG_CSI2_LNRC_TIMING {
	struct {	/* 0x1A044A04 */
		unsigned int  CLOCK_TERM_PARAMETER                  :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  CLOCK_SETTLE_PARAMETER                :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_LNRC_TIMING */

union SENINF5_REG_CSI2_LNRD_TIMING {
	struct {	/* 0x1A044A08 */
		unsigned int  DATA_TERM_PARAMETER                   :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  DATA_SETTLE_PARAMETER                 :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_LNRD_TIMING */

union SENINF5_REG_CSI2_DPCM {
	struct {	/* 0x1A044A0C */
		unsigned int  DPCM_MODE                             :  4;		/*  0.. 3, 0x0000000F */
		unsigned int  rsv_4                                 :  3;		/*  4.. 6, 0x00000070 */
		unsigned int  DI_30_DPCM_EN                         :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  DI_31_DPCM_EN                         :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  DI_32_DPCM_EN                         :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  DI_33_DPCM_EN                         :  1;		/* 10..10, 0x00000400 */
		unsigned int  DI_34_DPCM_EN                         :  1;		/* 11..11, 0x00000800 */
		unsigned int  DI_35_DPCM_EN                         :  1;		/* 12..12, 0x00001000 */
		unsigned int  DI_36_DPCM_EN                         :  1;		/* 13..13, 0x00002000 */
		unsigned int  DI_37_DPCM_EN                         :  1;		/* 14..14, 0x00004000 */
		unsigned int  DI_2A_DPCM_EN                         :  1;		/* 15..15, 0x00008000 */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_DPCM */

union SENINF5_REG_CSI2_INT_EN {
	struct {	/* 0x1A044A10 */
		unsigned int  ERR_FRAME_SYNC                        :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  ERR_ID                                :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  ERR_ECC_NO_ERROR                      :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  ERR_ECC_CORRECTED                     :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  ERR_ECC_DOUBLE                        :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  ERR_CRC                               :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  ERR_CRC_NO_ERROR                      :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  ERR_MULTI_LANE_SYNC                   :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD0                 :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD1                 :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD2                 :  1;		/* 10..10, 0x00000400 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD3                 :  1;		/* 11..11, 0x00000800 */
		unsigned int  FS                                    :  1;		/* 12..12, 0x00001000 */
		unsigned int  LS                                    :  1;		/* 13..13, 0x00002000 */
		unsigned int  GS                                    :  1;		/* 14..14, 0x00004000 */
		unsigned int  FE                                    :  1;		/* 15..15, 0x00008000 */
		unsigned int  ERR_FRAME_SYNC_S0                     :  1;		/* 16..16, 0x00010000 */
		unsigned int  ERR_FRAME_SYNC_S1                     :  1;		/* 17..17, 0x00020000 */
		unsigned int  ERR_FRAME_SYNC_S2                     :  1;		/* 18..18, 0x00040000 */
		unsigned int  ERR_FRAME_SYNC_S3                     :  1;		/* 19..19, 0x00080000 */
		unsigned int  ERR_FRAME_SYNC_S4                     :  1;		/* 20..20, 0x00100000 */
		unsigned int  ERR_FRAME_SYNC_S5                     :  1;		/* 21..21, 0x00200000 */
		unsigned int  ERR_LANE_RESYNC                       :  1;		/* 22..22, 0x00400000 */
		unsigned int  ERR_FRAME_SYNC_S6                     :  1;		/* 23..23, 0x00800000 */
		unsigned int  ERR_FRAME_SYNC_S7                     :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  1;		/* 25..25, 0x02000000 */
		unsigned int  TRIO0_ESCAPE_CODE_DETECT              :  1;		/* 26..26, 0x04000000 */
		unsigned int  TRIO1_ESCAPE_CODE_DETECT              :  1;		/* 27..27, 0x08000000 */
		unsigned int  TRIO2_ESCAPE_CODE_DETECT              :  1;		/* 28..28, 0x10000000 */
		unsigned int  TRIO3_ESCAPE_CODE_DETECT              :  1;		/* 29..29, 0x20000000 */
		unsigned int  MERGE_FIFO_AF                         :  1;		/* 30..30, 0x40000000 */
		unsigned int  INT_WCLR_EN                           :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_INT_EN */

union SENINF5_REG_CSI2_INT_STATUS {
	struct {	/* 0x1A044A14 */
		unsigned int  ERR_FRAME_SYNC_STA                    :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  ERR_ID_STA                            :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  ERR_ECC_NO_ERROR_STA                  :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  ERR_ECC_CORRECTED_STA                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  ERR_ECC_DOUBLE_STA                    :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  ERR_CRC_STA                           :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  rsv_6                                 :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  ERR_MULTI_LANE_SYNC_STA               :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD0_STA             :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD1_STA             :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD2_STA             :  1;		/* 10..10, 0x00000400 */
		unsigned int  ERR_SOT_SYNC_HS_LNRD3_STA             :  1;		/* 11..11, 0x00000800 */
		unsigned int  FS_STA                                :  1;		/* 12..12, 0x00001000 */
		unsigned int  LS_STA                                :  1;		/* 13..13, 0x00002000 */
		unsigned int  GS_STA                                :  1;		/* 14..14, 0x00004000 */
		unsigned int  FE_STA                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  ERR_FRAME_SYNC_S0_STA                 :  1;		/* 16..16, 0x00010000 */
		unsigned int  ERR_FRAME_SYNC_S1_STA                 :  1;		/* 17..17, 0x00020000 */
		unsigned int  ERR_FRAME_SYNC_S2_STA                 :  1;		/* 18..18, 0x00040000 */
		unsigned int  ERR_FRAME_SYNC_S3_STA                 :  1;		/* 19..19, 0x00080000 */
		unsigned int  ERR_FRAME_SYNC_S4_STA                 :  1;		/* 20..20, 0x00100000 */
		unsigned int  ERR_FRAME_SYNC_S5_STA                 :  1;		/* 21..21, 0x00200000 */
		unsigned int  ERR_LANE_RESYNC_STA                   :  1;		/* 22..22, 0x00400000 */
		unsigned int  ERR_FRAME_SYNC_S6_STA                 :  1;		/* 23..23, 0x00800000 */
		unsigned int  ERR_FRAME_SYNC_S7_STA                 :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  1;		/* 25..25, 0x02000000 */
		unsigned int  TRIO0_ESCAPE_CODE_DETECT_STA          :  1;		/* 26..26, 0x04000000 */
		unsigned int  TRIO1_ESCAPE_CODE_DETECT_STA          :  1;		/* 27..27, 0x08000000 */
		unsigned int  TRIO2_ESCAPE_CODE_DETECT_STA          :  1;		/* 28..28, 0x10000000 */
		unsigned int  TRIO3_ESCAPE_CODE_DETECT_STA          :  1;		/* 29..29, 0x20000000 */
		unsigned int  MERGE_FIFO_AF                         :  1;		/* 30..30, 0x40000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_INT_STATUS */

union SENINF5_REG_CSI2_DGB_SEL {
	struct {	/* 0x1A044A18 */
		unsigned int  DEBUG_SEL                             :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  rsv_8                                 : 23;		/*  8..30, 0x7FFFFF00 */
		unsigned int  DEBUG_EN                              :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_DGB_SEL */

union SENINF5_REG_CSI2_DBG_PORT {
	struct {	/* 0x1A044A1C */
		unsigned int  CTL_DBG_PORT                          : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_DBG_PORT */

union SENINF5_REG_CSI2_SPARE0 {
	struct {	/* 0x1A044A20 */
		unsigned int  SPARE0                                : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_SPARE0 */

union SENINF5_REG_CSI2_SPARE1 {
	struct {	/* 0x1A044A24 */
		unsigned int  SPARE1                                : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_SPARE1 */

union SENINF5_REG_CSI2_LNRC_FSM {
	struct {	/* 0x1A044A28 */
		unsigned int  LNRC_RX_FSM                           :  6;		/*  0.. 5, 0x0000003F */
		unsigned int  rsv_6                                 : 26;		/*  6..31, 0xFFFFFFC0 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_LNRC_FSM */

union SENINF5_REG_CSI2_LNRD_FSM {
	struct {	/* 0x1A044A2C */
		unsigned int  LNRD0_RX_FSM                          :  7;		/*  0.. 6, 0x0000007F */
		unsigned int  rsv_7                                 :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  LNRD1_RX_FSM                          :  7;		/*  8..14, 0x00007F00 */
		unsigned int  rsv_15                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  LNRD2_RX_FSM                          :  7;		/* 16..22, 0x007F0000 */
		unsigned int  rsv_23                                :  1;		/* 23..23, 0x00800000 */
		unsigned int  LNRD3_RX_FSM                          :  7;		/* 24..30, 0x7F000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_LNRD_FSM */

union SENINF5_REG_CSI2_FRAME_LINE_NUM {
	struct {	/* 0x1A044A30 */
		unsigned int  FRAME_NUM                             : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  LINE_NUM                              : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_FRAME_LINE_NUM */

union SENINF5_REG_CSI2_GENERIC_SHORT {
	struct {	/* 0x1A044A34 */
		unsigned int  GENERIC_SHORT_PACKET_DT               :  6;		/*  0.. 5, 0x0000003F */
		unsigned int  rsv_6                                 : 10;		/*  6..15, 0x0000FFC0 */
		unsigned int  GENERIC_SHORT_PACKET_DATA             : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_GENERIC_SHORT */

union SENINF5_REG_CSI2_HSRX_DBG {
	struct {	/* 0x1A044A38 */
		unsigned int  DATA_LANE0_HSRX_EN                    :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DATA_LANE1_HSRX_EN                    :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DATA_LANE2_HSRX_EN                    :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  DATA_LANE3_HSRX_EN                    :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  CLOCK_LANE_HSRX_EN                    :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  rsv_5                                 : 27;		/*  5..31, 0xFFFFFFE0 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_HSRX_DBG */

union SENINF5_REG_CSI2_DI {
	struct {	/* 0x1A044A3C */
		unsigned int  VC0                                   :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  DT0                                   :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  VC1                                   :  2;		/*  8.. 9, 0x00000300 */
		unsigned int  DT1                                   :  6;		/* 10..15, 0x0000FC00 */
		unsigned int  VC2                                   :  2;		/* 16..17, 0x00030000 */
		unsigned int  DT2                                   :  6;		/* 18..23, 0x00FC0000 */
		unsigned int  VC3                                   :  2;		/* 24..25, 0x03000000 */
		unsigned int  DT3                                   :  6;		/* 26..31, 0xFC000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_DI */

union SENINF5_REG_CSI2_HS_TRAIL {
	struct {	/* 0x1A044A40 */
		unsigned int  HS_TRAIL_PARAMETER                    :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_HS_TRAIL */

union SENINF5_REG_CSI2_DI_CTRL {
	struct {	/* 0x1A044A44 */
		unsigned int  VC0_INTERLEAVING                      :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DT0_INTERLEAVING                      :  2;		/*  1.. 2, 0x00000006 */
		unsigned int  rsv_3                                 :  5;		/*  3.. 7, 0x000000F8 */
		unsigned int  VC1_INTERLEAVING                      :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  DT1_INTERLEAVING                      :  2;		/*  9..10, 0x00000600 */
		unsigned int  rsv_11                                :  5;		/* 11..15, 0x0000F800 */
		unsigned int  VC2_INTERLEAVING                      :  1;		/* 16..16, 0x00010000 */
		unsigned int  DT2_INTERLEAVING                      :  2;		/* 17..18, 0x00060000 */
		unsigned int  rsv_19                                :  5;		/* 19..23, 0x00F80000 */
		unsigned int  VC3_INTERLEAVING                      :  1;		/* 24..24, 0x01000000 */
		unsigned int  DT3_INTERLEAVING                      :  2;		/* 25..26, 0x06000000 */
		unsigned int  rsv_27                                :  5;		/* 27..31, 0xF8000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_DI_CTRL */

union SENINF5_REG_CSI2_DETECT_CON1 {
	struct {	/* 0x1A044A4C */
		unsigned int  DETECT_SYNC_DISABLE                   :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DETECT_SYNC_MASK                      :  7;		/*  1.. 7, 0x000000FE */
		unsigned int  SYNC_WORD                             : 21;		/*  8..28, 0x1FFFFF00 */
		unsigned int  rsv_29                                :  3;		/* 29..31, 0xE0000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_DETECT_CON1 */

union SENINF5_REG_CSI2_DETECT_CON2 {
	struct {	/* 0x1A044A50 */
		unsigned int  DETECT_ESCAPE_DISABLE                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DETECT_ESCAPE_MASK                    :  7;		/*  1.. 7, 0x000000FE */
		unsigned int  ESCAPE_WORD                           : 21;		/*  8..28, 0x1FFFFF00 */
		unsigned int  rsv_29                                :  3;		/* 29..31, 0xE0000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_DETECT_CON2 */

union SENINF5_REG_CSI2_DETECT_CON3 {
	struct {	/* 0x1A044A54 */
		unsigned int  DETECT_POST_DISABLE                   :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DETECT_POST_MASK                      :  7;		/*  1.. 7, 0x000000FE */
		unsigned int  POST_WORD                             : 21;		/*  8..28, 0x1FFFFF00 */
		unsigned int  rsv_29                                :  3;		/* 29..31, 0xE0000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_DETECT_CON3 */

union SENINF5_REG_CSI2_RLR0_CON0 {
	struct {	/* 0x1A044A58 */
		unsigned int  RLR0_PRBS_PATTERN_SEL                 :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  RLR0_PRBS_SEED_0                      :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  RLR0_PRBS_SEED_1                      :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  RLR0_PRBS_SEED_2                      :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_RLR0_CON0 */

union SENINF5_REG_CSI2_RLR1_CON0 {
	struct {	/* 0x1A044A5C */
		unsigned int  RLR1_PRBS_PATTERN_SEL                 :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  RLR1_PRBS_SEED_0                      :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  RLR1_PRBS_SEED_1                      :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  RLR1_PRBS_SEED_2                      :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_RLR1_CON0 */

union SENINF5_REG_CSI2_RLR2_CON0 {
	struct {	/* 0x1A044A60 */
		unsigned int  RLR2_PRBS_PATTERN_SEL                 :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  RLR2_PRBS_SEED_0                      :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  RLR2_PRBS_SEED_1                      :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  RLR2_PRBS_SEED_2                      :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_RLR2_CON0 */

union SENINF5_REG_CSI2_RLR_CON0 {
	struct {	/* 0x1A044A64 */
		unsigned int  RLRN_PRBS_PATTERN_SEL                 :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  RLRN_PRBS_SEED_0                      :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  RLRN_PRBS_SEED_1                      :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  RLRN_PRBS_SEED_2                      :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_RLR_CON0 */

union SENINF5_REG_CSI2_MUX_CON {
	struct {	/* 0x1A044A68 */
		unsigned int  DPHY_RX_EXTERNAL_EN                   :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  CPHY_TX_EXTERNAL_EN                   :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  CPHY_RX_EXTERNAL_EN                   :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  RLR_PATTERN_DELAY_EN                  :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  POST_PACKET_IGNORE_EN                 :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  rsv_5                                 : 27;		/*  5..31, 0xFFFFFFE0 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_MUX_CON */

union SENINF5_REG_CSI2_DETECT_DBG0 {
	struct {	/* 0x1A044A6C */
		unsigned int  DETECT_SYNC_LANE0_ST                  :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DETECT_ESCAPE_LANE0_ST                :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DETECT_POST_LANE0_ST                  :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  POSITION_SYNC_LANE0_ST                :  4;		/*  3.. 6, 0x00000078 */
		unsigned int  POSITION_ESCAPE_LANE0_ST              :  4;		/*  7..10, 0x00000780 */
		unsigned int  rsv_11                                :  1;		/* 11..11, 0x00000800 */
		unsigned int  DETECT_SYNC_LANE1_ST                  :  1;		/* 12..12, 0x00001000 */
		unsigned int  DETECT_ESCAPE_LANE1_ST                :  1;		/* 13..13, 0x00002000 */
		unsigned int  DETECT_POST_LANE1_ST                  :  1;		/* 14..14, 0x00004000 */
		unsigned int  POSITION_SYNC_LANE1_ST                :  4;		/* 15..18, 0x00078000 */
		unsigned int  POSITION_ESCAPE_LANE1_ST              :  4;		/* 19..22, 0x00780000 */
		unsigned int  rsv_23                                :  1;		/* 23..23, 0x00800000 */
		unsigned int  DETECT_SYNC_LANE2_ST                  :  1;		/* 24..24, 0x01000000 */
		unsigned int  DETECT_ESCAPE_LANE2_ST                :  1;		/* 25..25, 0x02000000 */
		unsigned int  DETECT_POST_LANE2_ST                  :  1;		/* 26..26, 0x04000000 */
		unsigned int  POSITION_SYNC_LANE2_ST                :  4;		/* 27..30, 0x78000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_DETECT_DBG0 */

union SENINF5_REG_CSI2_DETECT_DBG1 {
	struct {	/* 0x1A044A70 */
		unsigned int  POSITION_ESCAPE_LANE2_ST              :  4;		/*  0.. 3, 0x0000000F */
		unsigned int  rsv_4                                 : 28;		/*  4..31, 0xFFFFFFF0 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_DETECT_DBG1 */


union SENINF5_REG_CSI2_RESYNC_MERGE_CTL {
	struct {	/* 0x1A044A74 */
		unsigned int  CPHY_LANE_RESYNC_CNT                  :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  rsv_3                                 :  5;		/*  3.. 7, 0x000000F8 */
		unsigned int  LANE_RESYNC_FLUSH_EN                  :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  LANE_RESYNC_DATAOUT_OPTION            :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  BYPASS_LANE_RESYNC                    :  1;		/* 10..10, 0x00000400 */
		unsigned int  CDPHY_SEL                             :  1;		/* 11..11, 0x00000800 */
		unsigned int  rsv_12                                : 20;		/* 12..31, 0xFFFFF000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_RESYNC_MERGE_CTL */

union SENINF5_REG_CSI2_CTRL_TRIO_MUX {
	struct {	/* 0x1A044A78 */
		unsigned int  TRIO0_MUX                             :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  TRIO1_MUX                             :  3;		/*  3.. 5, 0x00000038 */
		unsigned int  TRIO2_MUX                             :  3;		/*  6.. 8, 0x000001C0 */
		unsigned int  TRIO3_MUX                             :  3;		/*  9..11, 0x00000E00 */
		unsigned int  rsv_12                                : 20;		/* 12..31, 0xFFFFF000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_CTRL_TRIO_MUX */

union SENINF5_REG_CSI2_CTRL_TRIO_CON {
	struct {	/* 0x1A044A7C */
		unsigned int  TRIO0_LPRX_EN                         :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  TRIO0_HSRX_EN                         :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  TRIO1_LPRX_EN                         :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  TRIO1_HSRX_EN                         :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  TRIO2_LPRX_EN                         :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  TRIO2_HSRX_EN                         :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  TRIO3_LPRX_EN                         :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  TRIO3_HSRX_EN                         :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  rsv_8                                 : 24;		/*  8..31, 0xFFFFFF00 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_CTRL_TRIO_CON */

union SENINF5_REG_FIX_ADDR_CPHY0_DBG {
	struct {	/* 0x1A044A80 */
		unsigned int  rsv_0                                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_COUNT_CPHY0                     :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  WORD_COUNT_OVER_FLOAT_CPHY0           :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  7;		/* 25..31, 0xFE000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_FIX_ADDR_CPHY0_DBG */

union SENINF5_REG_FIX_ADDR_CPHY1_DBG {
	struct {	/* 0x1A044A84 */
		unsigned int  rsv_0                                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_COUNT_CPHY1                     :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  WORD_COUNT_OVER_FLOAT_CPHY1           :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  7;		/* 25..31, 0xFE000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_FIX_ADDR_CPHY1_DBG */

union SENINF5_REG_FIX_ADDR_CPHY2_DBG {
	struct {	/* 0x1A044A88 */
		unsigned int  rsv_0                                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_COUNT_CPHY2                     :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  WORD_COUNT_OVER_FLOAT_CPHY2           :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  7;		/* 25..31, 0xFE000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_FIX_ADDR_CPHY2_DBG */

union SENINF5_REG_FIX_ADDR_DBG {
	struct {	/* 0x1A044A8C */
		unsigned int  rsv_0                                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_COUNT                           :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  WORD_COUNT_OVER_FLOAT                 :  1;		/* 24..24, 0x01000000 */
		unsigned int  rsv_25                                :  7;		/* 25..31, 0xFE000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_FIX_ADDR_DBG */

union SENINF5_REG_WIRE_STATE_DECODE_CPHY0_DBG0 {
	struct {	/* 0x1A044A90 */
		unsigned int  SYMBOL_STREAM0_CPHY0                  : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_WIRE_STATE_DECODE_CPHY0_DBG0 */

union SENINF5_REG_WIRE_STATE_DECODE_CPHY0_DBG1 {
	struct {	/* 0x1A044A94 */
		unsigned int  SYMBOL_STREAM1_CPHY0                  : 10;		/*  0.. 9, 0x000003FF */
		unsigned int  SYMBOL_STREAM_VALID_CPHY0             :  1;		/* 10..10, 0x00000400 */
		unsigned int  rsv_11                                : 21;		/* 11..31, 0xFFFFF800 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_WIRE_STATE_DECODE_CPHY0_DBG1 */

union SENINF5_REG_WIRE_STATE_DECODE_CPHY1_DBG0 {
	struct {	/* 0x1A044A98 */
		unsigned int  SYMBOL_STREAM0_CPHY1                  : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_WIRE_STATE_DECODE_CPHY1_DBG0 */

union SENINF5_REG_WIRE_STATE_DECODE_CPHY1_DBG1 {
	struct {	/* 0x1A044A9C */
		unsigned int  SYMBOL_STREAM1_CPHY1                  : 10;		/*  0.. 9, 0x000003FF */
		unsigned int  SYMBOL_STREAM_VALID_CPHY1             :  1;		/* 10..10, 0x00000400 */
		unsigned int  rsv_11                                : 21;		/* 11..31, 0xFFFFF800 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_WIRE_STATE_DECODE_CPHY1_DBG1 */

union SENINF5_REG_WIRE_STATE_DECODE_CPHY2_DBG0 {
	struct {	/* 0x1A044AA0 */
		unsigned int  SYMBOL_STREAM0_CPHY2                  : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_WIRE_STATE_DECODE_CPHY2_DBG0 */

union SENINF5_REG_WIRE_STATE_DECODE_CPHY2_DBG1 {
	struct {	/* 0x1A044AA4 */
		unsigned int  SYMBOL_STREAM1_CPHY2                  : 10;		/*  0.. 9, 0x000003FF */
		unsigned int  SYMBOL_STREAM_VALID_CPHY2             :  1;		/* 10..10, 0x00000400 */
		unsigned int  rsv_11                                : 21;		/* 11..31, 0xFFFFF800 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_WIRE_STATE_DECODE_CPHY2_DBG1 */

union SENINF5_REG_SYNC_RESYNC_CTL {
	struct {	/* 0x1A044AA8 */
		unsigned int  SYNC_DETECTION_SEL                    :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  FLUSH_VALID                           :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  rsv_4                                 : 28;		/*  4..31, 0xFFFFFFF0 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_SYNC_RESYNC_CTL */

union SENINF5_REG_POST_DETECT_CTL {
	struct {	/* 0x1A044AAC */
		unsigned int  POST_DETECT_DISABLE                   :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  POST_EN                               :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  rsv_2                                 : 30;		/*  2..31, 0xFFFFFFFC */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_POST_DETECT_CTL */

union SENINF5_REG_WIRE_STATE_DECODE_CONFIG {
	struct {	/* 0x1A044AB0 */
		unsigned int  INIT_STATE_DECODE                     :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  rsv_3                                 : 29;		/*  3..31, 0xFFFFFFF8 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_WIRE_STATE_DECODE_CONFIG */

union SENINF5_REG_CSI2_CPHY_LNRD_FSM {
	struct {	/* 0x1A044AB4 */
		unsigned int  rsv_0                                 :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  TRIO0_RX_FSM                          :  7;		/*  8..14, 0x00007F00 */
		unsigned int  rsv_15                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  TRIO1_RX_FSM                          :  7;		/* 16..22, 0x007F0000 */
		unsigned int  rsv_23                                :  1;		/* 23..23, 0x00800000 */
		unsigned int  TRIO2_RX_FSM                          :  7;		/* 24..30, 0x7F000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_CPHY_LNRD_FSM */

union SENINF5_REG_FIX_ADDR_CPHY0_DBG0 {
	struct {	/* 0x1A044AB8 */
		unsigned int  WORD_COUNT_CPHY0_DBG0                 : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_FIX_ADDR_CPHY0_DBG0 */

union SENINF5_REG_FIX_ADDR_CPHY0_DBG1 {
	struct {	/* 0x1A044ABC */
		unsigned int  WORD_COUNT_CPHY0_DBG1                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_RECORD_CPHY0_DBG0               : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_FIX_ADDR_CPHY0_DBG1 */

union SENINF5_REG_FIX_ADDR_CPHY0_DBG2 {
	struct {	/* 0x1A044AC0 */
		unsigned int  ERROR_RECORD_CPHY0_DBG1               : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_FIX_ADDR_CPHY0_DBG2 */

union SENINF5_REG_FIX_ADDR_CPHY1_DBG0 {
	struct {	/* 0x1A044AC4 */
		unsigned int  WORD_COUNT_CPHY1_DBG0                 : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_FIX_ADDR_CPHY1_DBG0 */

union SENINF5_REG_FIX_ADDR_CPHY1_DBG1 {
	struct {	/* 0x1A044AC8 */
		unsigned int  WORD_COUNT_CPHY1_DBG1                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_RECORD_CPHY1_DBG0               : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_FIX_ADDR_CPHY1_DBG1 */

union SENINF5_REG_FIX_ADDR_CPHY1_DBG2 {
	struct {	/* 0x1A044ACC */
		unsigned int  ERROR_RECORD_CPHY1_DBG1               : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_FIX_ADDR_CPHY1_DBG2 */

union SENINF5_REG_FIX_ADDR_CPHY2_DBG0 {
	struct {	/* 0x1A044AD0 */
		unsigned int  WORD_COUNT_CPHY2_DBG0                 : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_FIX_ADDR_CPHY2_DBG0 */

union SENINF5_REG_FIX_ADDR_CPHY2_DBG1 {
	struct {	/* 0x1A044AD4 */
		unsigned int  WORD_COUNT_CPHY2_DBG1                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_RECORD_CPHY2_DBG0               : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_FIX_ADDR_CPHY2_DBG1 */

union SENINF5_REG_FIX_ADDR_CPHY2_DBG2 {
	struct {	/* 0x1A044AD8 */
		unsigned int  ERROR_RECORD_CPHY2_DBG1               : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_FIX_ADDR_CPHY2_DBG2 */

union SENINF5_REG_FIX_ADDR_DBG0 {
	struct {	/* 0x1A044ADC */
		unsigned int  WORD_COUNT_DBG0                       : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_FIX_ADDR_DBG0 */

union SENINF5_REG_FIX_ADDR_DBG1 {
	struct {	/* 0x1A044AE0 */
		unsigned int  WORD_COUNT_DBG1                       : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_RECORD_DBG0                     : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_FIX_ADDR_DBG1 */

union SENINF5_REG_FIX_ADDR_DBG2 {
	struct {	/* 0x1A044AE4 */
		unsigned int  ERROR_RECORD_DBG1                     : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_FIX_ADDR_DBG2 */

union SENINF5_REG_CSI2_MODE {
	struct {	/* 0x1A044AE8 */
		unsigned int  csr_csi2_mode                         :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  csr_csi2_header_len                   :  3;		/*  8..10, 0x00000700 */
		unsigned int  rsv_11                                :  5;		/* 11..15, 0x0000F800 */
		unsigned int  csr_cphy_di_pos                       :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  csr_cphy_wc_pos                       :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_MODE */

union SENINF5_REG_CSI2_DI_EXT {
	struct {	/* 0x1A044AF0 */
		unsigned int  VC4                                   :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  DT4                                   :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  VC5                                   :  2;		/*  8.. 9, 0x00000300 */
		unsigned int  DT5                                   :  6;		/* 10..15, 0x0000FC00 */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_DI_EXT */

union SENINF5_REG_CSI2_DI_CTRL_EXT {
	struct {	/* 0x1A044AF4 */
		unsigned int  VC4_INTERLEAVING                      :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DT4_INTERLEAVING                      :  2;		/*  1.. 2, 0x00000006 */
		unsigned int  rsv_3                                 :  5;		/*  3.. 7, 0x000000F8 */
		unsigned int  VC5_INTERLEAVING                      :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  DT5_INTERLEAVING                      :  2;		/*  9..10, 0x00000600 */
		unsigned int  rsv_11                                : 21;		/* 11..31, 0xFFFFF800 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_DI_CTRL_EXT */

union SENINF5_REG_CSI2_CPHY_LOOPBACK {
	struct {	/* 0x1A044AF8 */
		unsigned int  TRIGGER_SYNC_INIT                     :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  RELEASE_SYNC_INIT                     :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  rsv_2                                 : 30;		/*  2..31, 0xFFFFFFFC */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_CPHY_LOOPBACK */

union SENINF5_REG_CSI2_PROGSEQ_0 {
	struct {	/* 0x1A044B00 */
		unsigned int  PROGSEQ_S0                            :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  rsv_3                                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  PROGSEQ_S1                            :  3;		/*  4.. 6, 0x00000070 */
		unsigned int  rsv_7                                 :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  PROGSEQ_S2                            :  3;		/*  8..10, 0x00000700 */
		unsigned int  rsv_11                                :  1;		/* 11..11, 0x00000800 */
		unsigned int  PROGSEQ_S3                            :  3;		/* 12..14, 0x00007000 */
		unsigned int  rsv_15                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  PROGSEQ_S4                            :  3;		/* 16..18, 0x00070000 */
		unsigned int  rsv_19                                :  1;		/* 19..19, 0x00080000 */
		unsigned int  PROGSEQ_S5                            :  3;		/* 20..22, 0x00700000 */
		unsigned int  rsv_23                                :  1;		/* 23..23, 0x00800000 */
		unsigned int  PROGSEQ_S6                            :  3;		/* 24..26, 0x07000000 */
		unsigned int  rsv_27                                :  1;		/* 27..27, 0x08000000 */
		unsigned int  PROGSEQ_S7                            :  3;		/* 28..30, 0x70000000 */
		unsigned int  rsv_31                                :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_PROGSEQ_0 */

union SENINF5_REG_CSI2_PROGSEQ_1 {
	struct {	/* 0x1A044B04 */
		unsigned int  PROGSEQ_S8                            :  3;		/*  0.. 2, 0x00000007 */
		unsigned int  rsv_3                                 :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  PROGSEQ_S9                            :  3;		/*  4.. 6, 0x00000070 */
		unsigned int  rsv_7                                 :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  PROGSEQ_S10                           :  3;		/*  8..10, 0x00000700 */
		unsigned int  rsv_11                                :  1;		/* 11..11, 0x00000800 */
		unsigned int  PROGSEQ_S11                           :  3;		/* 12..14, 0x00007000 */
		unsigned int  rsv_15                                :  1;		/* 15..15, 0x00008000 */
		unsigned int  PROGSEQ_S12                           :  3;		/* 16..18, 0x00070000 */
		unsigned int  rsv_19                                :  1;		/* 19..19, 0x00080000 */
		unsigned int  PROGSEQ_S13                           :  3;		/* 20..22, 0x00700000 */
		unsigned int  rsv_23                                :  9;		/* 23..31, 0xFF800000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_PROGSEQ_1 */


union SENINF5_REG_CSI2_INT_EN_EXT {
	struct {	/* 0x1A044B10 */
		unsigned int  rsv_0                                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DPHY0_RESYNC_FIFO_OVERFLOW            :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DPHY1_RESYNC_FIFO_OVERFLOW            :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  DPHY2_RESYNC_FIFO_OVERFLOW            :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  DPHY3_RESYNC_FIFO_OVERFLOW            :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  rsv_5                                 :  3;		/*  5.. 7, 0x000000E0 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO0                 :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO1                 :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO2                 :  1;		/* 10..10, 0x00000400 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO3                 :  1;		/* 11..11, 0x00000800 */
		unsigned int  rsv_12                                : 19;		/* 12..30, 0x7FFFF000 */
		unsigned int  INT_WCLR_EN                           :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_INT_EN_EXT */

union SENINF5_REG_CSI2_INT_STATUS_EXT {
	struct {	/* 0x1A044B14 */
		unsigned int  rsv_0                                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DPHY0_RESYNC_FIFO_OVERFLOW_STA        :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DPHY1_RESYNC_FIFO_OVERFLOW_STA        :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  DPHY2_RESYNC_FIFO_OVERFLOW_STA        :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  DPHY3_RESYNC_FIFO_OVERFLOW_STA        :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  rsv_5                                 :  3;		/*  5.. 7, 0x000000E0 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO0                 :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO1                 :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO2                 :  1;		/* 10..10, 0x00000400 */
		unsigned int  ERR_SOT_SYNC_HS_TRIO3                 :  1;		/* 11..11, 0x00000800 */
		unsigned int  rsv_12                                : 20;		/* 12..31, 0xFFFFF000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_INT_STATUS_EXT */

union SENINF5_REG_CSI2_CPHY_FIX_POINT_RST {
	struct {	/* 0x1A044B18 */
		unsigned int  CPHY_FIX_POINT_RST                    :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  CPHY_FIX_POINT_RST_MODE               :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  rsv_2                                 : 30;		/*  2..31, 0xFFFFFFFC */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_CPHY_FIX_POINT_RST */

union SENINF5_REG_CSI2_RLR3_CON0 {
	struct {	/* 0x1A044B1C */
		unsigned int  RLR3_PRBS_PATTERN_SEL                 :  8;		/*  0.. 7, 0x000000FF */
		unsigned int  RLR3_PRBS_SEED_0                      :  8;		/*  8..15, 0x0000FF00 */
		unsigned int  RLR3_PRBS_SEED_1                      :  8;		/* 16..23, 0x00FF0000 */
		unsigned int  RLR3_PRBS_SEED_2                      :  8;		/* 24..31, 0xFF000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_RLR3_CON0 */

union SENINF5_REG_CSI2_DPHY_SYNC {
	struct {	/* 0x1A044B20 */
		unsigned int  SYNC_SEQ_MASK_0                       : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  SYNC_SEQ_PAT_0                        : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_DPHY_SYNC */

union SENINF5_REG_CSI2_DESKEW_SYNC {
	struct {	/* 0x1A044B24 */
		unsigned int  SYNC_SEQ_MASK_1                       : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  SYNC_SEQ_PAT_1                        : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_DESKEW_SYNC */

union SENINF5_REG_CSI2_DETECT_DBG2 {
	struct {	/* 0x1A044B28 */
		unsigned int  DETECT_SYNC_LANE3_ST                  :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DETECT_ESCAPE_LANE3_ST                :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  DETECT_POST_LANE3_ST                  :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  POSITION_SYNC_LANE3_ST                :  4;		/*  3.. 6, 0x00000078 */
		unsigned int  POSITION_ESCAPE_LANE3_ST              :  4;		/*  7..10, 0x00000780 */
		unsigned int  rsv_11                                : 21;		/* 11..31, 0xFFFFF800 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_DETECT_DBG2 */

union SENINF5_REG_FIX_ADDR_CPHY3_DBG0 {
	struct {	/* 0x1A044B30 */
		unsigned int  WORD_COUNT_CPHY3_DBG0                 : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_FIX_ADDR_CPHY3_DBG0 */

union SENINF5_REG_FIX_ADDR_CPHY3_DBG1 {
	struct {	/* 0x1A044B34 */
		unsigned int  WORD_COUNT_CPHY3_DBG1                 : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  ERROR_RECORD_CPHY3_DBG0               : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_FIX_ADDR_CPHY3_DBG1 */

union SENINF5_REG_FIX_ADDR_CPHY3_DBG2 {
	struct {	/* 0x1A044B38 */
		unsigned int  ERROR_RECORD_CPHY3_DBG1               : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_FIX_ADDR_CPHY3_DBG2 */


union SENINF5_REG_CSI2_DI_EXT_2 {
	struct {	/* 0x1A044B3C */
		unsigned int  VC6                                   :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  DT6                                   :  6;		/*  2.. 7, 0x000000FC */
		unsigned int  VC7                                   :  2;		/*  8.. 9, 0x00000300 */
		unsigned int  DT7                                   :  6;		/* 10..15, 0x0000FC00 */
		unsigned int  rsv_16                                : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_DI_EXT_2 */

union SENINF5_REG_CSI2_DI_CTRL_EXT_2 {
	struct {	/* 0x1A044B40 */
		unsigned int  VC6_INTERLEAVING                      :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  DT6_INTERLEAVING                      :  2;		/*  1.. 2, 0x00000006 */
		unsigned int  rsv_3                                 :  5;		/*  3.. 7, 0x000000F8 */
		unsigned int  VC7_INTERLEAVING                      :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  DT7_INTERLEAVING                      :  2;		/*  9..10, 0x00000600 */
		unsigned int  rsv_11                                : 21;		/* 11..31, 0xFFFFF800 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_CSI2_DI_CTRL_EXT_2 */


union SENINF5_REG_WIRE_STATE_DECODE_CPHY3_DBG0 {
	struct {	/* 0x1A044B44 */
		unsigned int  SYMBOL_STREAM0_CPHY3                  : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_WIRE_STATE_DECODE_CPHY3_DBG0 */

union SENINF5_REG_WIRE_STATE_DECODE_CPHY3_DBG1 {
	struct {	/* 0x1A044B48 */
		unsigned int  SYMBOL_STREAM1_CPHY3                  : 10;		/*  0.. 9, 0x000003FF */
		unsigned int  SYMBOL_STREAM_VALID_CPHY3             :  1;		/* 10..10, 0x00000400 */
		unsigned int  rsv_11                                : 21;		/* 11..31, 0xFFFFF800 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_WIRE_STATE_DECODE_CPHY3_DBG1 */

union SENINF5_REG_MUX_CTRL {
	struct {	/* 0x1A044D00 */
		unsigned int  SENINF_MUX_SW_RST                     :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  SENINF_IRQ_SW_RST                     :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  rsv_2                                 :  2;		/*  2.. 3, 0x0000000C */
		unsigned int  SENINF_MUX_RDY_MODE                   :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  SENINF_MUX_RDY_VALUE                  :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  rsv_6                                 :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  SENINF_HSYNC_MASK                     :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  SENINF_PIX_SEL                        :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  SENINF_VSYNC_POL                      :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  SENINF_HSYNC_POL                      :  1;		/* 10..10, 0x00000400 */
		unsigned int  OVERRUN_RST_EN                        :  1;		/* 11..11, 0x00000800 */
		unsigned int  SENINF_SRC_SEL                        :  4;		/* 12..15, 0x0000F000 */
		unsigned int  FIFO_PUSH_EN                          :  6;		/* 16..21, 0x003F0000 */
		unsigned int  FIFO_FLUSH_EN                         :  6;		/* 22..27, 0x0FC00000 */
		unsigned int  FIFO_FULL_WR_EN                       :  2;		/* 28..29, 0x30000000 */
		unsigned int  CROP_EN                               :  1;		/* 30..30, 0x40000000 */
		unsigned int  SENINF_MUX_EN                         :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_MUX_CTRL */

union SENINF5_REG_MUX_INTEN {
	struct {	/* 0x1A044D04 */
		unsigned int  SENINF_OVERRUN_IRQ_EN                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  SENINF_CRCERR_IRQ_EN                  :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  SENINF_FSMERR_IRQ_EN                  :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  SENINF_VSIZEERR_IRQ_EN                :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  SENINF_HSIZEERR_IRQ_EN                :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  SENINF_SENSOR_VSIZEERR_IRQ_EN         :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  SENINF_SENSOR_HSIZEERR_IRQ_EN         :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  rsv_7                                 : 24;		/*  7..30, 0x7FFFFF80 */
		unsigned int  SENINF_IRQ_CLR_SEL                    :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_MUX_INTEN */

union SENINF5_REG_MUX_INTSTA {
	struct {	/* 0x1A044D08 */
		unsigned int  SENINF_OVERRUN_IRQ_STA                :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  SENINF_CRCERR_IRQ_STA                 :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  SENINF_FSMERR_IRQ_STA                 :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  SENINF_VSIZEERR_IRQ_STA               :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  SENINF_HSIZEERR_IRQ_STA               :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  SENINF_SENSOR_VSIZEERR_IRQ_STA        :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  SENINF_SENSOR_HSIZEERR_IRQ_STA        :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  rsv_7                                 : 25;		/*  7..31, 0xFFFFFF80 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_MUX_INTSTA */

union SENINF5_REG_MUX_SIZE {
	struct {	/* 0x1A044D0C */
		unsigned int  SENINF_VSIZE                          : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  SENINF_HSIZE                          : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_MUX_SIZE */

union SENINF5_REG_MUX_DEBUG_1 {
	struct {	/* 0x1A044D10 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_MUX_DEBUG_1 */

union SENINF5_REG_MUX_DEBUG_2 {
	struct {	/* 0x1A044D14 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_MUX_DEBUG_2 */

union SENINF5_REG_MUX_DEBUG_3 {
	struct {	/* 0x1A044D18 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_MUX_DEBUG_3 */

union SENINF5_REG_MUX_DEBUG_4 {
	struct {	/* 0x1A044D1C */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_MUX_DEBUG_4 */

union SENINF5_REG_MUX_DEBUG_5 {
	struct {	/* 0x1A044D20 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_MUX_DEBUG_5 */

union SENINF5_REG_MUX_DEBUG_6 {
	struct {	/* 0x1A044D24 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_MUX_DEBUG_6 */

union SENINF5_REG_MUX_DEBUG_7 {
	struct {	/* 0x1A044D28 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_MUX_DEBUG_7 */

union SENINF5_REG_MUX_SPARE {
	struct {	/* 0x1A044D2C */
		unsigned int  rsv_0                                 :  9;		/*  0.. 8, 0x000001FF */
		unsigned int  SENINF_CRC_SEL                        :  2;		/*  9..10, 0x00000600 */
		unsigned int  SENINF_VCNT_SEL                       :  2;		/* 11..12, 0x00001800 */
		unsigned int  SENINF_FIFO_FULL_SEL                  :  1;		/* 13..13, 0x00002000 */
		unsigned int  SENINF_SPARE                          :  6;		/* 14..19, 0x000FC000 */
		unsigned int  rsv_20                                : 12;		/* 20..31, 0xFFF00000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_MUX_SPARE */

union SENINF5_REG_MUX_DATA {
	struct {	/* 0x1A044D30 */
		unsigned int  SENINF_DATA0                          : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  SENINF_DATA1                          : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_MUX_DATA */

union SENINF5_REG_MUX_DATA_CNT {
	struct {	/* 0x1A044D34 */
		unsigned int  SENINF_DATA_CNT                       : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_MUX_DATA_CNT */

union SENINF5_REG_MUX_CROP {
	struct {	/* 0x1A044D38 */
		unsigned int  SENINF_CROP_X1                        : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  SENINF_CROP_X2                        : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_MUX_CROP */

union SENINF5_REG_MUX_CTRL_EXT {
	struct {	/* 0x1A044D3C */
		unsigned int  SENINF_SRC_SEL_EXT                    :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  rsv_2                                 :  2;		/*  2.. 3, 0x0000000C */
		unsigned int  SENINF_PIX_SEL_EXT                    :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  rsv_5                                 : 27;		/*  5..31, 0xFFFFFFE0 */
	} Bits;
	unsigned int Raw;
};	/* SENINF5_MUX_CTRL_EXT */

union SENINF6_REG_MUX_CTRL {
	struct {	/* 0x1A045D00 */
		unsigned int  SENINF_MUX_SW_RST                     :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  SENINF_IRQ_SW_RST                     :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  rsv_2                                 :  2;		/*  2.. 3, 0x0000000C */
		unsigned int  SENINF_MUX_RDY_MODE                   :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  SENINF_MUX_RDY_VALUE                  :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  rsv_6                                 :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  SENINF_HSYNC_MASK                     :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  SENINF_PIX_SEL                        :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  SENINF_VSYNC_POL                      :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  SENINF_HSYNC_POL                      :  1;		/* 10..10, 0x00000400 */
		unsigned int  OVERRUN_RST_EN                        :  1;		/* 11..11, 0x00000800 */
		unsigned int  SENINF_SRC_SEL                        :  4;		/* 12..15, 0x0000F000 */
		unsigned int  FIFO_PUSH_EN                          :  6;		/* 16..21, 0x003F0000 */
		unsigned int  FIFO_FLUSH_EN                         :  6;		/* 22..27, 0x0FC00000 */
		unsigned int  FIFO_FULL_WR_EN                       :  2;		/* 28..29, 0x30000000 */
		unsigned int  CROP_EN                               :  1;		/* 30..30, 0x40000000 */
		unsigned int  SENINF_MUX_EN                         :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF6_MUX_CTRL */

union SENINF6_REG_MUX_INTEN {
	struct {	/* 0x1A045D04 */
		unsigned int  SENINF_OVERRUN_IRQ_EN                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  SENINF_CRCERR_IRQ_EN                  :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  SENINF_FSMERR_IRQ_EN                  :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  SENINF_VSIZEERR_IRQ_EN                :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  SENINF_HSIZEERR_IRQ_EN                :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  SENINF_SENSOR_VSIZEERR_IRQ_EN         :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  SENINF_SENSOR_HSIZEERR_IRQ_EN         :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  rsv_7                                 : 24;		/*  7..30, 0x7FFFFF80 */
		unsigned int  SENINF_IRQ_CLR_SEL                    :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF6_MUX_INTEN */

union SENINF6_REG_MUX_INTSTA {
	struct {	/* 0x1A045D08 */
		unsigned int  SENINF_OVERRUN_IRQ_STA                :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  SENINF_CRCERR_IRQ_STA                 :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  SENINF_FSMERR_IRQ_STA                 :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  SENINF_VSIZEERR_IRQ_STA               :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  SENINF_HSIZEERR_IRQ_STA               :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  SENINF_SENSOR_VSIZEERR_IRQ_STA        :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  SENINF_SENSOR_HSIZEERR_IRQ_STA        :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  rsv_7                                 : 25;		/*  7..31, 0xFFFFFF80 */
	} Bits;
	unsigned int Raw;
};	/* SENINF6_MUX_INTSTA */

union SENINF6_REG_MUX_SIZE {
	struct {	/* 0x1A045D0C */
		unsigned int  SENINF_VSIZE                          : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  SENINF_HSIZE                          : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF6_MUX_SIZE */

union SENINF6_REG_MUX_DEBUG_1 {
	struct {	/* 0x1A045D10 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF6_MUX_DEBUG_1 */

union SENINF6_REG_MUX_DEBUG_2 {
	struct {	/* 0x1A045D14 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF6_MUX_DEBUG_2 */

union SENINF6_REG_MUX_DEBUG_3 {
	struct {	/* 0x1A045D18 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF6_MUX_DEBUG_3 */

union SENINF6_REG_MUX_DEBUG_4 {
	struct {	/* 0x1A045D1C */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF6_MUX_DEBUG_4 */

union SENINF6_REG_MUX_DEBUG_5 {
	struct {	/* 0x1A045D20 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF6_MUX_DEBUG_5 */

union SENINF6_REG_MUX_DEBUG_6 {
	struct {	/* 0x1A045D24 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF6_MUX_DEBUG_6 */

union SENINF6_REG_MUX_DEBUG_7 {
	struct {	/* 0x1A045D28 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF6_MUX_DEBUG_7 */

union SENINF6_REG_MUX_SPARE {
	struct {	/* 0x1A045D2C */
		unsigned int  rsv_0                                 :  9;		/*  0.. 8, 0x000001FF */
		unsigned int  SENINF_CRC_SEL                        :  2;		/*  9..10, 0x00000600 */
		unsigned int  SENINF_VCNT_SEL                       :  2;		/* 11..12, 0x00001800 */
		unsigned int  SENINF_FIFO_FULL_SEL                  :  1;		/* 13..13, 0x00002000 */
		unsigned int  SENINF_SPARE                          :  6;		/* 14..19, 0x000FC000 */
		unsigned int  rsv_20                                : 12;		/* 20..31, 0xFFF00000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF6_MUX_SPARE */

union SENINF6_REG_MUX_DATA {
	struct {	/* 0x1A045D30 */
		unsigned int  SENINF_DATA0                          : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  SENINF_DATA1                          : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF6_MUX_DATA */

union SENINF6_REG_MUX_DATA_CNT {
	struct {	/* 0x1A045D34 */
		unsigned int  SENINF_DATA_CNT                       : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF6_MUX_DATA_CNT */

union SENINF6_REG_MUX_CROP {
	struct {	/* 0x1A045D38 */
		unsigned int  SENINF_CROP_X1                        : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  SENINF_CROP_X2                        : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF6_MUX_CROP */

union SENINF6_REG_MUX_CTRL_EXT {
	struct {	/* 0x1A045D3C */
		unsigned int  SENINF_SRC_SEL_EXT                    :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  rsv_2                                 :  2;		/*  2.. 3, 0x0000000C */
		unsigned int  SENINF_PIX_SEL_EXT                    :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  rsv_5                                 : 27;		/*  5..31, 0xFFFFFFE0 */
	} Bits;
	unsigned int Raw;
};	/* SENINF6_MUX_CTRL_EXT */

union SENINF7_REG_MUX_CTRL {
	struct {	/* 0x1A046D00 */
		unsigned int  SENINF_MUX_SW_RST                     :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  SENINF_IRQ_SW_RST                     :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  rsv_2                                 :  2;		/*  2.. 3, 0x0000000C */
		unsigned int  SENINF_MUX_RDY_MODE                   :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  SENINF_MUX_RDY_VALUE                  :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  rsv_6                                 :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  SENINF_HSYNC_MASK                     :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  SENINF_PIX_SEL                        :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  SENINF_VSYNC_POL                      :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  SENINF_HSYNC_POL                      :  1;		/* 10..10, 0x00000400 */
		unsigned int  OVERRUN_RST_EN                        :  1;		/* 11..11, 0x00000800 */
		unsigned int  SENINF_SRC_SEL                        :  4;		/* 12..15, 0x0000F000 */
		unsigned int  FIFO_PUSH_EN                          :  6;		/* 16..21, 0x003F0000 */
		unsigned int  FIFO_FLUSH_EN                         :  6;		/* 22..27, 0x0FC00000 */
		unsigned int  FIFO_FULL_WR_EN                       :  2;		/* 28..29, 0x30000000 */
		unsigned int  CROP_EN                               :  1;		/* 30..30, 0x40000000 */
		unsigned int  SENINF_MUX_EN                         :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF7_MUX_CTRL */

union SENINF7_REG_MUX_INTEN {
	struct {	/* 0x1A046D04 */
		unsigned int  SENINF_OVERRUN_IRQ_EN                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  SENINF_CRCERR_IRQ_EN                  :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  SENINF_FSMERR_IRQ_EN                  :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  SENINF_VSIZEERR_IRQ_EN                :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  SENINF_HSIZEERR_IRQ_EN                :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  SENINF_SENSOR_VSIZEERR_IRQ_EN         :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  SENINF_SENSOR_HSIZEERR_IRQ_EN         :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  rsv_7                                 : 24;		/*  7..30, 0x7FFFFF80 */
		unsigned int  SENINF_IRQ_CLR_SEL                    :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF7_MUX_INTEN */

union SENINF7_REG_MUX_INTSTA {
	struct {	/* 0x1A046D08 */
		unsigned int  SENINF_OVERRUN_IRQ_STA                :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  SENINF_CRCERR_IRQ_STA                 :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  SENINF_FSMERR_IRQ_STA                 :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  SENINF_VSIZEERR_IRQ_STA               :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  SENINF_HSIZEERR_IRQ_STA               :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  SENINF_SENSOR_VSIZEERR_IRQ_STA        :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  SENINF_SENSOR_HSIZEERR_IRQ_STA        :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  rsv_7                                 : 25;		/*  7..31, 0xFFFFFF80 */
	} Bits;
	unsigned int Raw;
};	/* SENINF7_MUX_INTSTA */

union SENINF7_REG_MUX_SIZE {
	struct {	/* 0x1A046D0C */
		unsigned int  SENINF_VSIZE                          : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  SENINF_HSIZE                          : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF7_MUX_SIZE */

union SENINF7_REG_MUX_DEBUG_1 {
	struct {	/* 0x1A046D10 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF7_MUX_DEBUG_1 */

union SENINF7_REG_MUX_DEBUG_2 {
	struct {	/* 0x1A046D14 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF7_MUX_DEBUG_2 */

union SENINF7_REG_MUX_DEBUG_3 {
	struct {	/* 0x1A046D18 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF7_MUX_DEBUG_3 */

union SENINF7_REG_MUX_DEBUG_4 {
	struct {	/* 0x1A046D1C */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF7_MUX_DEBUG_4 */

union SENINF7_REG_MUX_DEBUG_5 {
	struct {	/* 0x1A046D20 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF7_MUX_DEBUG_5 */

union SENINF7_REG_MUX_DEBUG_6 {
	struct {	/* 0x1A046D24 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF7_MUX_DEBUG_6 */

union SENINF7_REG_MUX_DEBUG_7 {
	struct {	/* 0x1A046D28 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF7_MUX_DEBUG_7 */

union SENINF7_REG_MUX_SPARE {
	struct {	/* 0x1A046D2C */
		unsigned int  rsv_0                                 :  9;		/*  0.. 8, 0x000001FF */
		unsigned int  SENINF_CRC_SEL                        :  2;		/*  9..10, 0x00000600 */
		unsigned int  SENINF_VCNT_SEL                       :  2;		/* 11..12, 0x00001800 */
		unsigned int  SENINF_FIFO_FULL_SEL                  :  1;		/* 13..13, 0x00002000 */
		unsigned int  SENINF_SPARE                          :  6;		/* 14..19, 0x000FC000 */
		unsigned int  rsv_20                                : 12;		/* 20..31, 0xFFF00000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF7_MUX_SPARE */

union SENINF7_REG_MUX_DATA {
	struct {	/* 0x1A046D30 */
		unsigned int  SENINF_DATA0                          : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  SENINF_DATA1                          : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF7_MUX_DATA */

union SENINF7_REG_MUX_DATA_CNT {
	struct {	/* 0x1A046D34 */
		unsigned int  SENINF_DATA_CNT                       : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF7_MUX_DATA_CNT */

union SENINF7_REG_MUX_CROP {
	struct {	/* 0x1A046D38 */
		unsigned int  SENINF_CROP_X1                        : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  SENINF_CROP_X2                        : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF7_MUX_CROP */

union SENINF7_REG_MUX_CTRL_EXT {
	struct {	/* 0x1A046D3C */
		unsigned int  SENINF_SRC_SEL_EXT                    :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  rsv_2                                 :  2;		/*  2.. 3, 0x0000000C */
		unsigned int  SENINF_PIX_SEL_EXT                    :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  rsv_5                                 : 27;		/*  5..31, 0xFFFFFFE0 */
	} Bits;
	unsigned int Raw;
};	/* SENINF7_MUX_CTRL_EXT */

union SENINF8_REG_MUX_CTRL {
	struct {	/* 0x1A047D00 */
		unsigned int  SENINF_MUX_SW_RST                     :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  SENINF_IRQ_SW_RST                     :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  rsv_2                                 :  2;		/*  2.. 3, 0x0000000C */
		unsigned int  SENINF_MUX_RDY_MODE                   :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  SENINF_MUX_RDY_VALUE                  :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  rsv_6                                 :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  SENINF_HSYNC_MASK                     :  1;		/*  7.. 7, 0x00000080 */
		unsigned int  SENINF_PIX_SEL                        :  1;		/*  8.. 8, 0x00000100 */
		unsigned int  SENINF_VSYNC_POL                      :  1;		/*  9.. 9, 0x00000200 */
		unsigned int  SENINF_HSYNC_POL                      :  1;		/* 10..10, 0x00000400 */
		unsigned int  OVERRUN_RST_EN                        :  1;		/* 11..11, 0x00000800 */
		unsigned int  SENINF_SRC_SEL                        :  4;		/* 12..15, 0x0000F000 */
		unsigned int  FIFO_PUSH_EN                          :  6;		/* 16..21, 0x003F0000 */
		unsigned int  FIFO_FLUSH_EN                         :  6;		/* 22..27, 0x0FC00000 */
		unsigned int  FIFO_FULL_WR_EN                       :  2;		/* 28..29, 0x30000000 */
		unsigned int  CROP_EN                               :  1;		/* 30..30, 0x40000000 */
		unsigned int  SENINF_MUX_EN                         :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF8_MUX_CTRL */

union SENINF8_REG_MUX_INTEN {
	struct {	/* 0x1A047D04 */
		unsigned int  SENINF_OVERRUN_IRQ_EN                 :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  SENINF_CRCERR_IRQ_EN                  :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  SENINF_FSMERR_IRQ_EN                  :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  SENINF_VSIZEERR_IRQ_EN                :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  SENINF_HSIZEERR_IRQ_EN                :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  SENINF_SENSOR_VSIZEERR_IRQ_EN         :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  SENINF_SENSOR_HSIZEERR_IRQ_EN         :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  rsv_7                                 : 24;		/*  7..30, 0x7FFFFF80 */
		unsigned int  SENINF_IRQ_CLR_SEL                    :  1;		/* 31..31, 0x80000000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF8_MUX_INTEN */

union SENINF8_REG_MUX_INTSTA {
	struct {	/* 0x1A047D08 */
		unsigned int  SENINF_OVERRUN_IRQ_STA                :  1;		/*  0.. 0, 0x00000001 */
		unsigned int  SENINF_CRCERR_IRQ_STA                 :  1;		/*  1.. 1, 0x00000002 */
		unsigned int  SENINF_FSMERR_IRQ_STA                 :  1;		/*  2.. 2, 0x00000004 */
		unsigned int  SENINF_VSIZEERR_IRQ_STA               :  1;		/*  3.. 3, 0x00000008 */
		unsigned int  SENINF_HSIZEERR_IRQ_STA               :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  SENINF_SENSOR_VSIZEERR_IRQ_STA        :  1;		/*  5.. 5, 0x00000020 */
		unsigned int  SENINF_SENSOR_HSIZEERR_IRQ_STA        :  1;		/*  6.. 6, 0x00000040 */
		unsigned int  rsv_7                                 : 25;		/*  7..31, 0xFFFFFF80 */
	} Bits;
	unsigned int Raw;
};	/* SENINF8_MUX_INTSTA */

union SENINF8_REG_MUX_SIZE {
	struct {	/* 0x1A047D0C */
		unsigned int  SENINF_VSIZE                          : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  SENINF_HSIZE                          : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF8_MUX_SIZE */

union SENINF8_REG_MUX_DEBUG_1 {
	struct {	/* 0x1A047D10 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF8_MUX_DEBUG_1 */

union SENINF8_REG_MUX_DEBUG_2 {
	struct {	/* 0x1A047D14 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF8_MUX_DEBUG_2 */

union SENINF8_REG_MUX_DEBUG_3 {
	struct {	/* 0x1A047D18 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF8_MUX_DEBUG_3 */

union SENINF8_REG_MUX_DEBUG_4 {
	struct {	/* 0x1A047D1C */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF8_MUX_DEBUG_4 */

union SENINF8_REG_MUX_DEBUG_5 {
	struct {	/* 0x1A047D20 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF8_MUX_DEBUG_5 */

union SENINF8_REG_MUX_DEBUG_6 {
	struct {	/* 0x1A047D24 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF8_MUX_DEBUG_6 */

union SENINF8_REG_MUX_DEBUG_7 {
	struct {	/* 0x1A047D28 */
		unsigned int  DEBUG_INFO                            : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF8_MUX_DEBUG_7 */

union SENINF8_REG_MUX_SPARE {
	struct {	/* 0x1A047D2C */
		unsigned int  rsv_0                                 :  9;		/*  0.. 8, 0x000001FF */
		unsigned int  SENINF_CRC_SEL                        :  2;		/*  9..10, 0x00000600 */
		unsigned int  SENINF_VCNT_SEL                       :  2;		/* 11..12, 0x00001800 */
		unsigned int  SENINF_FIFO_FULL_SEL                  :  1;		/* 13..13, 0x00002000 */
		unsigned int  SENINF_SPARE                          :  6;		/* 14..19, 0x000FC000 */
		unsigned int  rsv_20                                : 12;		/* 20..31, 0xFFF00000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF8_MUX_SPARE */

union SENINF8_REG_MUX_DATA {
	struct {	/* 0x1A047D30 */
		unsigned int  SENINF_DATA0                          : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  SENINF_DATA1                          : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF8_MUX_DATA */

union SENINF8_REG_MUX_DATA_CNT {
	struct {	/* 0x1A047D34 */
		unsigned int  SENINF_DATA_CNT                       : 32;		/*  0..31, 0xFFFFFFFF */
	} Bits;
	unsigned int Raw;
};	/* SENINF8_MUX_DATA_CNT */

union SENINF8_REG_MUX_CROP {
	struct {	/* 0x1A047D38 */
		unsigned int  SENINF_CROP_X1                        : 16;		/*  0..15, 0x0000FFFF */
		unsigned int  SENINF_CROP_X2                        : 16;		/* 16..31, 0xFFFF0000 */
	} Bits;
	unsigned int Raw;
};	/* SENINF8_MUX_CROP */

union SENINF8_REG_MUX_CTRL_EXT {
	struct {	/* 0x1A047D3C */
		unsigned int  SENINF_SRC_SEL_EXT                    :  2;		/*  0.. 1, 0x00000003 */
		unsigned int  rsv_2                                 :  2;		/*  2.. 3, 0x0000000C */
		unsigned int  SENINF_PIX_SEL_EXT                    :  1;		/*  4.. 4, 0x00000010 */
		unsigned int  rsv_5                                 : 27;		/*  5..31, 0xFFFFFFE0 */
	} Bits;
	unsigned int Raw;
};	/* SENINF8_MUX_CTRL_EXT */

struct seninf_top_ctl_reg_base {
	union SENINF_REG_TOP_CTRL                           SENINF_TOP_CTRL;
	union SENINF_REG_TOP_CMODEL_PAR                     SENINF_TOP_CMODEL_PAR;
	union SENINF_REG_TOP_MUX_CTRL                       SENINF_TOP_MUX_CTRL;
	unsigned int                                        rsv_000C;
	union SENINF_REG_TOP_CAM_MUX_CTRL                   SENINF_TOP_CAM_MUX_CTRL;
	union SENINF_REG_TOP_N3D_A_CTL                      SENINF_TOP_N3D_A_CTL;
	union SENINF_REG_TOP_N3D_B_CTL                      SENINF_TOP_N3D_B_CTL;
	union SENINF_REG_TOP_PHY_SENINF_CTL_CSI0            SENINF_TOP_PHY_SENINF_CTL_CSI0;
	union SENINF_REG_TOP_PHY_SENINF_CTL_CSI1            SENINF_TOP_PHY_SENINF_CTL_CSI1;
	union SENINF_REG_TOP_PHY_SENINF_CTL_CSI2            SENINF_TOP_PHY_SENINF_CTL_CSI2;
};

struct seninf_ctl_reg_base {
	union SENINF1_REG_CTRL                              SENINF1_CTRL;
	union SENINF1_REG_CTRL_EXT                          SENINF1_CTRL_EXT;
	union SENINF1_REG_ASYNC_CTRL                        SENINF1_ASYNC_CTRL;
};

struct seninf_tg_reg_base {
	union SENINF_REG_TG1_PH_CNT                           SENINF_TG1_PH_CNT;
	union SENINF_REG_TG1_SEN_CK                           SENINF_TG1_SEN_CK;
	union SENINF_REG_TG1_TM_CTL                           SENINF_TG1_TM_CTL;
	union SENINF_REG_TG1_TM_SIZE                          SENINF_TG1_TM_SIZE;
	union SENINF_REG_TG1_TM_CLK                           SENINF_TG1_TM_CLK;
	union SENINF_REG_TG1_TM_STP                           SENINF_TG1_TM_STP;
};

struct mipi_rx_con_reg_base {
	union MIPI_REG_RX_CON24_CSI0                          MIPI_RX_CON24_CSI0;
	union MIPI_REG_RX_CON28_CSI0                          MIPI_RX_CON28_CSI0;
	unsigned int                                          rsv_082C[2];
	union MIPI_REG_RX_CON34_CSI0                          MIPI_RX_CON34_CSI0;
	union MIPI_REG_RX_CON38_CSI0                          MIPI_RX_CON38_CSI0;
	union MIPI_REG_RX_CON3C_CSI0                          MIPI_RX_CON3C_CSI0;
	unsigned int                                          rsv_0840[15];
	union MIPI_REG_RX_CON7C_CSI0                          MIPI_RX_CON7C_CSI0;
	union MIPI_REG_RX_CON80_CSI0                          MIPI_RX_CON80_CSI0;
	union MIPI_REG_RX_CON84_CSI0                          MIPI_RX_CON84_CSI0;
	union MIPI_REG_RX_CON88_CSI0                          MIPI_RX_CON88_CSI0;
	union MIPI_REG_RX_CON8C_CSI0                          MIPI_RX_CON8C_CSI0;
	union MIPI_REG_RX_CON90_CSI0                          MIPI_RX_CON90_CSI0;
	union MIPI_REG_RX_CON94_CSI0                          MIPI_RX_CON94_CSI0;
	union MIPI_REG_RX_CON98_CSI0                          MIPI_RX_CON98_CSI0;
	unsigned int                                          rsv_089C;
	union MIPI_REG_RX_CONA0_CSI0                          MIPI_RX_CONA0_CSI0;
	unsigned int                                          rsv_08A4[3];
	union MIPI_REG_RX_CONB0_CSI0                          MIPI_RX_CONB0_CSI0;
	union MIPI_REG_RX_CONB4_CSI0                          MIPI_RX_CONB4_CSI0;
	union MIPI_REG_RX_CONB8_CSI0                          MIPI_RX_CONB8_CSI0;
	union MIPI_REG_RX_CONBC_CSI0                          MIPI_RX_CONBC_CSI0;
	union MIPI_REG_RX_CONC0_CSI0                          MIPI_RX_CONC0_CSI0;
	union MIPI_REG_RX_CONC4_CSI0                          MIPI_RX_CONC4_CSI0;
	union MIPI_REG_RX_CONC8_CSI0                          MIPI_RX_CONC8_CSI0;
	union MIPI_REG_RX_CONCC_CSI0                          MIPI_RX_CONCC_CSI0;
	union MIPI_REG_RX_COND0_CSI0                          MIPI_RX_COND0_CSI0;
};

struct seninf_csi2_ctl_reg_base {
	union SENINF1_REG_CSI2_CTL                            SENINF1_CSI2_CTL;
	union SENINF1_REG_CSI2_LNRC_TIMING                    SENINF1_CSI2_LNRC_TIMING;
	union SENINF1_REG_CSI2_LNRD_TIMING                    SENINF1_CSI2_LNRD_TIMING;
	union SENINF1_REG_CSI2_DPCM                           SENINF1_CSI2_DPCM;
	union SENINF1_REG_CSI2_INT_EN                         SENINF1_CSI2_INT_EN;
	union SENINF1_REG_CSI2_INT_STATUS                     SENINF1_CSI2_INT_STATUS;
	union SENINF1_REG_CSI2_DGB_SEL                        SENINF1_CSI2_DGB_SEL;
	union SENINF1_REG_CSI2_DBG_PORT                       SENINF1_CSI2_DBG_PORT;
	union SENINF1_REG_CSI2_SPARE0                         SENINF1_CSI2_SPARE0;
	union SENINF1_REG_CSI2_SPARE1                         SENINF1_CSI2_SPARE1;
	union SENINF1_REG_CSI2_LNRC_FSM                       SENINF1_CSI2_LNRC_FSM;
	union SENINF1_REG_CSI2_LNRD_FSM                       SENINF1_CSI2_LNRD_FSM;
	union SENINF1_REG_CSI2_FRAME_LINE_NUM                 SENINF1_CSI2_FRAME_LINE_NUM;
	union SENINF1_REG_CSI2_GENERIC_SHORT                  SENINF1_CSI2_GENERIC_SHORT;
	union SENINF1_REG_CSI2_HSRX_DBG                       SENINF1_CSI2_HSRX_DBG;
	union SENINF1_REG_CSI2_DI                             SENINF1_CSI2_DI;
	union SENINF1_REG_CSI2_HS_TRAIL                       SENINF1_CSI2_HS_TRAIL;
	union SENINF1_REG_CSI2_DI_CTRL                        SENINF1_CSI2_DI_CTRL;
	unsigned int                                          rsv_0A48;
	union SENINF1_REG_CSI2_DETECT_CON1                    SENINF1_CSI2_DETECT_CON1;
	union SENINF1_REG_CSI2_DETECT_CON2                    SENINF1_CSI2_DETECT_CON2;
	union SENINF1_REG_CSI2_DETECT_CON3                    SENINF1_CSI2_DETECT_CON3;
	union SENINF1_REG_CSI2_RLR0_CON0                      SENINF1_CSI2_RLR0_CON0;
	union SENINF1_REG_CSI2_RLR1_CON0                      SENINF1_CSI2_RLR1_CON0;
	union SENINF1_REG_CSI2_RLR2_CON0                      SENINF1_CSI2_RLR2_CON0;
	union SENINF1_REG_CSI2_RLR_CON0                       SENINF1_CSI2_RLR_CON0;
	union SENINF1_REG_CSI2_MUX_CON                        SENINF1_CSI2_MUX_CON;
	union SENINF1_REG_CSI2_DETECT_DBG0                    SENINF1_CSI2_DETECT_DBG0;
	union SENINF1_REG_CSI2_DETECT_DBG1                    SENINF1_CSI2_DETECT_DBG1;
	union SENINF1_REG_CSI2_RESYNC_MERGE_CTL               SENINF1_CSI2_RESYNC_MERGE_CTL;
	union SENINF1_REG_CSI2_CTRL_TRIO_MUX                  SENINF1_CSI2_CTRL_TRIO_MUX;
	union SENINF1_REG_CSI2_CTRL_TRIO_CON                  SENINF1_CSI2_CTRL_TRIO_CON;
	union SENINF1_REG_FIX_ADDR_CPHY0_DBG                  SENINF1_FIX_ADDR_CPHY0_DBG;
	union SENINF1_REG_FIX_ADDR_CPHY1_DBG                  SENINF1_FIX_ADDR_CPHY1_DBG;
	union SENINF1_REG_FIX_ADDR_CPHY2_DBG                  SENINF1_FIX_ADDR_CPHY2_DBG;
	union SENINF1_REG_FIX_ADDR_DBG                        SENINF1_FIX_ADDR_DBG;
	union SENINF1_REG_WIRE_STATE_DECODE_CPHY0_DBG0        SENINF1_WIRE_STATE_DECODE_CPHY0_DBG0;
	union SENINF1_REG_WIRE_STATE_DECODE_CPHY0_DBG1        SENINF1_WIRE_STATE_DECODE_CPHY0_DBG1;
	union SENINF1_REG_WIRE_STATE_DECODE_CPHY1_DBG0        SENINF1_WIRE_STATE_DECODE_CPHY1_DBG0;
	union SENINF1_REG_WIRE_STATE_DECODE_CPHY1_DBG1        SENINF1_WIRE_STATE_DECODE_CPHY1_DBG1;
	union SENINF1_REG_WIRE_STATE_DECODE_CPHY2_DBG0        SENINF1_WIRE_STATE_DECODE_CPHY2_DBG0;
	union SENINF1_REG_WIRE_STATE_DECODE_CPHY2_DBG1        SENINF1_WIRE_STATE_DECODE_CPHY2_DBG1;
	union SENINF1_REG_SYNC_RESYNC_CTL                     SENINF1_SYNC_RESYNC_CTL;
	union SENINF1_REG_POST_DETECT_CTL                     SENINF1_POST_DETECT_CTL;
	union SENINF1_REG_WIRE_STATE_DECODE_CONFIG            SENINF1_WIRE_STATE_DECODE_CONFIG;
	union SENINF1_REG_CSI2_CPHY_LNRD_FSM                  SENINF1_CSI2_CPHY_LNRD_FSM;
	union SENINF1_REG_FIX_ADDR_CPHY0_DBG0                 SENINF1_FIX_ADDR_CPHY0_DBG0;
	union SENINF1_REG_FIX_ADDR_CPHY0_DBG1                 SENINF1_FIX_ADDR_CPHY0_DBG1;
	union SENINF1_REG_FIX_ADDR_CPHY0_DBG2                 SENINF1_FIX_ADDR_CPHY0_DBG2;
	union SENINF1_REG_FIX_ADDR_CPHY1_DBG0                 SENINF1_FIX_ADDR_CPHY1_DBG0;
	union SENINF1_REG_FIX_ADDR_CPHY1_DBG1                 SENINF1_FIX_ADDR_CPHY1_DBG1;
	union SENINF1_REG_FIX_ADDR_CPHY1_DBG2                 SENINF1_FIX_ADDR_CPHY1_DBG2;
	union SENINF1_REG_FIX_ADDR_CPHY2_DBG0                 SENINF1_FIX_ADDR_CPHY2_DBG0;
	union SENINF1_REG_FIX_ADDR_CPHY2_DBG1                 SENINF1_FIX_ADDR_CPHY2_DBG1;
	union SENINF1_REG_FIX_ADDR_CPHY2_DBG2                 SENINF1_FIX_ADDR_CPHY2_DBG2;
	union SENINF1_REG_FIX_ADDR_DBG0                       SENINF1_FIX_ADDR_DBG0;
	union SENINF1_REG_FIX_ADDR_DBG1                       SENINF1_FIX_ADDR_DBG1;
	union SENINF1_REG_FIX_ADDR_DBG2                       SENINF1_FIX_ADDR_DBG2;
	union SENINF1_REG_CSI2_MODE                           SENINF1_CSI2_MODE;
	unsigned int                                          rsv_0AEC;
	union SENINF1_REG_CSI2_DI_EXT                         SENINF1_CSI2_DI_EXT;
	union SENINF1_REG_CSI2_DI_CTRL_EXT                    SENINF1_CSI2_DI_CTRL_EXT;
	union SENINF1_REG_CSI2_CPHY_LOOPBACK                  SENINF1_CSI2_CPHY_LOOPBACK;
	unsigned int                                          rsv_0AFC;
	union SENINF1_REG_CSI2_PROGSEQ_0                      SENINF1_CSI2_PROGSEQ_0;
	union SENINF1_REG_CSI2_PROGSEQ_1                      SENINF1_CSI2_PROGSEQ_1;
	unsigned int                                          rsv_0B08[2];
	union SENINF1_REG_CSI2_INT_EN_EXT                     SENINF1_CSI2_INT_EN_EXT;
	union SENINF1_REG_CSI2_INT_STATUS_EXT                 SENINF1_CSI2_INT_STATUS_EXT;
	union SENINF1_REG_CSI2_CPHY_FIX_POINT_RST             SENINF1_CSI2_CPHY_FIX_POINT_RST;
	union SENINF1_REG_CSI2_RLR3_CON0                      SENINF1_CSI2_RLR3_CON0;
	union SENINF1_REG_CSI2_DPHY_SYNC                      SENINF1_CSI2_DPHY_SYNC;
	union SENINF1_REG_CSI2_DESKEW_SYNC                    SENINF1_CSI2_DESKEW_SYNC;
	union SENINF1_REG_CSI2_DETECT_DBG2                    SENINF1_CSI2_DETECT_DBG2;
	unsigned int                                          rsv_0B2C;
	union SENINF1_REG_FIX_ADDR_CPHY3_DBG0                 SENINF1_FIX_ADDR_CPHY3_DBG0;
	union SENINF1_REG_FIX_ADDR_CPHY3_DBG1                 SENINF1_FIX_ADDR_CPHY3_DBG1;
	union SENINF1_REG_FIX_ADDR_CPHY3_DBG2                 SENINF1_FIX_ADDR_CPHY3_DBG2;
	union SENINF1_REG_CSI2_DI_EXT_2                       SENINF1_CSI2_DI_EXT_2;
	union SENINF1_REG_CSI2_DI_CTRL_EXT_2                  SENINF1_CSI2_DI_CTRL_EXT_2;
	union SENINF1_REG_WIRE_STATE_DECODE_CPHY3_DBG0        SENINF1_WIRE_STATE_DECODE_CPHY3_DBG0;
	union SENINF1_REG_WIRE_STATE_DECODE_CPHY3_DBG1        SENINF1_WIRE_STATE_DECODE_CPHY3_DBG1;
};

struct seninf_reg_t {	/* 0x1A040000..0x1A047D8F */
	union SENINF_REG_TOP_CTRL                             SENINF_TOP_CTRL;
	union SENINF_REG_TOP_CMODEL_PAR                       SENINF_TOP_CMODEL_PAR;
	union SENINF_REG_TOP_MUX_CTRL                         SENINF_TOP_MUX_CTRL;
	unsigned int                                          rsv_000C;
	union SENINF_REG_TOP_CAM_MUX_CTRL                     SENINF_TOP_CAM_MUX_CTRL;
	union SENINF_REG_TOP_N3D_A_CTL                        SENINF_TOP_N3D_A_CTL;
	union SENINF_REG_TOP_N3D_B_CTL                        SENINF_TOP_N3D_B_CTL;
	union SENINF_REG_TOP_PHY_SENINF_CTL_CSI0              SENINF_TOP_PHY_SENINF_CTL_CSI0;
	union SENINF_REG_TOP_PHY_SENINF_CTL_CSI1              SENINF_TOP_PHY_SENINF_CTL_CSI1;
	union SENINF_REG_TOP_PHY_SENINF_CTL_CSI2              SENINF_TOP_PHY_SENINF_CTL_CSI2;
	unsigned int                                          rsv_0028[54];
	union SENINF_REG_N3D_A_CTL                            SENINF_N3D_A_CTL;
	union SENINF_REG_N3D_A_POS                            SENINF_N3D_A_POS;
	union SENINF_REG_N3D_A_TRIG                           SENINF_N3D_A_TRIG;
	union SENINF_REG_N3D_A_INT                            SENINF_N3D_A_INT;
	union SENINF_REG_N3D_A_CNT0                           SENINF_N3D_A_CNT0;
	union SENINF_REG_N3D_A_CNT1                           SENINF_N3D_A_CNT1;
	union SENINF_REG_N3D_A_DBG                            SENINF_N3D_A_DBG;
	union SENINF_REG_N3D_A_DIFF_THR                       SENINF_N3D_A_DIFF_THR;
	union SENINF_REG_N3D_A_DIFF_CNT                       SENINF_N3D_A_DIFF_CNT;
	union SENINF_REG_N3D_A_DBG_1                          SENINF_N3D_A_DBG_1;
	union SENINF_REG_N3D_A_VALID_TG_CNT                   SENINF_N3D_A_VALID_TG_CNT;
	union SENINF_REG_N3D_A_SYNC_A_PERIOD                  SENINF_N3D_A_SYNC_A_PERIOD;
	union SENINF_REG_N3D_A_SYNC_B_PERIOD                  SENINF_N3D_A_SYNC_B_PERIOD;
	union SENINF_REG_N3D_A_SYNC_A_PULSE_LEN               SENINF_N3D_A_SYNC_A_PULSE_LEN;
	union SENINF_REG_N3D_A_SYNC_B_PULSE_LEN               SENINF_N3D_A_SYNC_B_PULSE_LEN;
	union SENINF_REG_N3D_A_SUB_CNT                        SENINF_N3D_A_SUB_CNT;
	union SENINF_REG_N3D_A_VSYNC_CNT                      SENINF_N3D_A_VSYNC_CNT;
	unsigned int                                          rsv_0144[47];
	union SENINF1_REG_CTRL                                SENINF1_CTRL;
	union SENINF1_REG_CTRL_EXT                            SENINF1_CTRL_EXT;
	union SENINF1_REG_ASYNC_CTRL                          SENINF1_ASYNC_CTRL;
	unsigned int                                          rsv_020C[253];
	union SENINF_REG_TG1_PH_CNT                           SENINF_TG1_PH_CNT;
	union SENINF_REG_TG1_SEN_CK                           SENINF_TG1_SEN_CK;
	union SENINF_REG_TG1_TM_CTL                           SENINF_TG1_TM_CTL;
	union SENINF_REG_TG1_TM_SIZE                          SENINF_TG1_TM_SIZE;
	union SENINF_REG_TG1_TM_CLK                           SENINF_TG1_TM_CLK;
	union SENINF_REG_TG1_TM_STP                           SENINF_TG1_TM_STP;
	unsigned int                                          rsv_0618[131];
	union MIPI_REG_RX_CON24_CSI0                          MIPI_RX_CON24_CSI0;
	union MIPI_REG_RX_CON28_CSI0                          MIPI_RX_CON28_CSI0;
	unsigned int                                          rsv_082C[2];
	union MIPI_REG_RX_CON34_CSI0                          MIPI_RX_CON34_CSI0;
	union MIPI_REG_RX_CON38_CSI0                          MIPI_RX_CON38_CSI0;
	union MIPI_REG_RX_CON3C_CSI0                          MIPI_RX_CON3C_CSI0;
	unsigned int                                          rsv_0840[15];
	union MIPI_REG_RX_CON7C_CSI0                          MIPI_RX_CON7C_CSI0;
	union MIPI_REG_RX_CON80_CSI0                          MIPI_RX_CON80_CSI0;
	union MIPI_REG_RX_CON84_CSI0                          MIPI_RX_CON84_CSI0;
	union MIPI_REG_RX_CON88_CSI0                          MIPI_RX_CON88_CSI0;
	union MIPI_REG_RX_CON8C_CSI0                          MIPI_RX_CON8C_CSI0;
	union MIPI_REG_RX_CON90_CSI0                          MIPI_RX_CON90_CSI0;
	union MIPI_REG_RX_CON94_CSI0                          MIPI_RX_CON94_CSI0;
	union MIPI_REG_RX_CON98_CSI0                          MIPI_RX_CON98_CSI0;
	unsigned int                                          rsv_089C;
	union MIPI_REG_RX_CONA0_CSI0                          MIPI_RX_CONA0_CSI0;
	unsigned int                                          rsv_08A4[3];
	union MIPI_REG_RX_CONB0_CSI0                          MIPI_RX_CONB0_CSI0;
	union MIPI_REG_RX_CONB4_CSI0                          MIPI_RX_CONB4_CSI0;
	union MIPI_REG_RX_CONB8_CSI0                          MIPI_RX_CONB8_CSI0;
	union MIPI_REG_RX_CONBC_CSI0                          MIPI_RX_CONBC_CSI0;
	union MIPI_REG_RX_CONC0_CSI0                          MIPI_RX_CONC0_CSI0;
	union MIPI_REG_RX_CONC4_CSI0                          MIPI_RX_CONC4_CSI0;
	union MIPI_REG_RX_CONC8_CSI0                          MIPI_RX_CONC8_CSI0;
	union MIPI_REG_RX_CONCC_CSI0                          MIPI_RX_CONCC_CSI0;
	union MIPI_REG_RX_COND0_CSI0                          MIPI_RX_COND0_CSI0;
	unsigned int                                          rsv_08D4[75];
	union SENINF1_REG_CSI2_CTL                            SENINF1_CSI2_CTL;
	union SENINF1_REG_CSI2_LNRC_TIMING                    SENINF1_CSI2_LNRC_TIMING;
	union SENINF1_REG_CSI2_LNRD_TIMING                    SENINF1_CSI2_LNRD_TIMING;
	union SENINF1_REG_CSI2_DPCM                           SENINF1_CSI2_DPCM;
	union SENINF1_REG_CSI2_INT_EN                         SENINF1_CSI2_INT_EN;
	union SENINF1_REG_CSI2_INT_STATUS                     SENINF1_CSI2_INT_STATUS;
	union SENINF1_REG_CSI2_DGB_SEL                        SENINF1_CSI2_DGB_SEL;
	union SENINF1_REG_CSI2_DBG_PORT                       SENINF1_CSI2_DBG_PORT;
	union SENINF1_REG_CSI2_SPARE0                         SENINF1_CSI2_SPARE0;
	union SENINF1_REG_CSI2_SPARE1                         SENINF1_CSI2_SPARE1;
	union SENINF1_REG_CSI2_LNRC_FSM                       SENINF1_CSI2_LNRC_FSM;
	union SENINF1_REG_CSI2_LNRD_FSM                       SENINF1_CSI2_LNRD_FSM;
	union SENINF1_REG_CSI2_FRAME_LINE_NUM                 SENINF1_CSI2_FRAME_LINE_NUM;
	union SENINF1_REG_CSI2_GENERIC_SHORT                  SENINF1_CSI2_GENERIC_SHORT;
	union SENINF1_REG_CSI2_HSRX_DBG                       SENINF1_CSI2_HSRX_DBG;
	union SENINF1_REG_CSI2_DI                             SENINF1_CSI2_DI;
	union SENINF1_REG_CSI2_HS_TRAIL                       SENINF1_CSI2_HS_TRAIL;
	union SENINF1_REG_CSI2_DI_CTRL                        SENINF1_CSI2_DI_CTRL;
	unsigned int                                          rsv_0A48;
	union SENINF1_REG_CSI2_DETECT_CON1                    SENINF1_CSI2_DETECT_CON1;
	union SENINF1_REG_CSI2_DETECT_CON2                    SENINF1_CSI2_DETECT_CON2;
	union SENINF1_REG_CSI2_DETECT_CON3                    SENINF1_CSI2_DETECT_CON3;
	union SENINF1_REG_CSI2_RLR0_CON0                      SENINF1_CSI2_RLR0_CON0;
	union SENINF1_REG_CSI2_RLR1_CON0                      SENINF1_CSI2_RLR1_CON0;
	union SENINF1_REG_CSI2_RLR2_CON0                      SENINF1_CSI2_RLR2_CON0;
	union SENINF1_REG_CSI2_RLR_CON0                       SENINF1_CSI2_RLR_CON0;
	union SENINF1_REG_CSI2_MUX_CON                        SENINF1_CSI2_MUX_CON;
	union SENINF1_REG_CSI2_DETECT_DBG0                    SENINF1_CSI2_DETECT_DBG0;
	union SENINF1_REG_CSI2_DETECT_DBG1                    SENINF1_CSI2_DETECT_DBG1;
	union SENINF1_REG_CSI2_RESYNC_MERGE_CTL               SENINF1_CSI2_RESYNC_MERGE_CTL;
	union SENINF1_REG_CSI2_CTRL_TRIO_MUX                  SENINF1_CSI2_CTRL_TRIO_MUX;
	union SENINF1_REG_CSI2_CTRL_TRIO_CON                  SENINF1_CSI2_CTRL_TRIO_CON;
	union SENINF1_REG_FIX_ADDR_CPHY0_DBG                  SENINF1_FIX_ADDR_CPHY0_DBG;
	union SENINF1_REG_FIX_ADDR_CPHY1_DBG                  SENINF1_FIX_ADDR_CPHY1_DBG;
	union SENINF1_REG_FIX_ADDR_CPHY2_DBG                  SENINF1_FIX_ADDR_CPHY2_DBG;
	union SENINF1_REG_FIX_ADDR_DBG                        SENINF1_FIX_ADDR_DBG;
	union SENINF1_REG_WIRE_STATE_DECODE_CPHY0_DBG0        SENINF1_WIRE_STATE_DECODE_CPHY0_DBG0;
	union SENINF1_REG_WIRE_STATE_DECODE_CPHY0_DBG1        SENINF1_WIRE_STATE_DECODE_CPHY0_DBG1;
	union SENINF1_REG_WIRE_STATE_DECODE_CPHY1_DBG0        SENINF1_WIRE_STATE_DECODE_CPHY1_DBG0;
	union SENINF1_REG_WIRE_STATE_DECODE_CPHY1_DBG1        SENINF1_WIRE_STATE_DECODE_CPHY1_DBG1;
	union SENINF1_REG_WIRE_STATE_DECODE_CPHY2_DBG0        SENINF1_WIRE_STATE_DECODE_CPHY2_DBG0;
	union SENINF1_REG_WIRE_STATE_DECODE_CPHY2_DBG1        SENINF1_WIRE_STATE_DECODE_CPHY2_DBG1;
	union SENINF1_REG_SYNC_RESYNC_CTL                     SENINF1_SYNC_RESYNC_CTL;
	union SENINF1_REG_POST_DETECT_CTL                     SENINF1_POST_DETECT_CTL;
	union SENINF1_REG_WIRE_STATE_DECODE_CONFIG            SENINF1_WIRE_STATE_DECODE_CONFIG;
	union SENINF1_REG_CSI2_CPHY_LNRD_FSM                  SENINF1_CSI2_CPHY_LNRD_FSM;
	union SENINF1_REG_FIX_ADDR_CPHY0_DBG0                 SENINF1_FIX_ADDR_CPHY0_DBG0;
	union SENINF1_REG_FIX_ADDR_CPHY0_DBG1                 SENINF1_FIX_ADDR_CPHY0_DBG1;
	union SENINF1_REG_FIX_ADDR_CPHY0_DBG2                 SENINF1_FIX_ADDR_CPHY0_DBG2;
	union SENINF1_REG_FIX_ADDR_CPHY1_DBG0                 SENINF1_FIX_ADDR_CPHY1_DBG0;
	union SENINF1_REG_FIX_ADDR_CPHY1_DBG1                 SENINF1_FIX_ADDR_CPHY1_DBG1;
	union SENINF1_REG_FIX_ADDR_CPHY1_DBG2                 SENINF1_FIX_ADDR_CPHY1_DBG2;
	union SENINF1_REG_FIX_ADDR_CPHY2_DBG0                 SENINF1_FIX_ADDR_CPHY2_DBG0;
	union SENINF1_REG_FIX_ADDR_CPHY2_DBG1                 SENINF1_FIX_ADDR_CPHY2_DBG1;
	union SENINF1_REG_FIX_ADDR_CPHY2_DBG2                 SENINF1_FIX_ADDR_CPHY2_DBG2;
	union SENINF1_REG_FIX_ADDR_DBG0                       SENINF1_FIX_ADDR_DBG0;
	union SENINF1_REG_FIX_ADDR_DBG1                       SENINF1_FIX_ADDR_DBG1;
	union SENINF1_REG_FIX_ADDR_DBG2                       SENINF1_FIX_ADDR_DBG2;
	union SENINF1_REG_CSI2_MODE                           SENINF1_CSI2_MODE;
	unsigned int                                          rsv_0AEC;
	union SENINF1_REG_CSI2_DI_EXT                         SENINF1_CSI2_DI_EXT;
	union SENINF1_REG_CSI2_DI_CTRL_EXT                    SENINF1_CSI2_DI_CTRL_EXT;
	union SENINF1_REG_CSI2_CPHY_LOOPBACK                  SENINF1_CSI2_CPHY_LOOPBACK;
	unsigned int                                          rsv_0AFC;
	union SENINF1_REG_CSI2_PROGSEQ_0                      SENINF1_CSI2_PROGSEQ_0;
	union SENINF1_REG_CSI2_PROGSEQ_1                      SENINF1_CSI2_PROGSEQ_1;
	unsigned int                                          rsv_0B08[2];
	union SENINF1_REG_CSI2_INT_EN_EXT                     SENINF1_CSI2_INT_EN_EXT;
	union SENINF1_REG_CSI2_INT_STATUS_EXT                 SENINF1_CSI2_INT_STATUS_EXT;
	union SENINF1_REG_CSI2_CPHY_FIX_POINT_RST             SENINF1_CSI2_CPHY_FIX_POINT_RST;
	union SENINF1_REG_CSI2_RLR3_CON0                      SENINF1_CSI2_RLR3_CON0;
	union SENINF1_REG_CSI2_DPHY_SYNC                      SENINF1_CSI2_DPHY_SYNC;
	union SENINF1_REG_CSI2_DESKEW_SYNC                    SENINF1_CSI2_DESKEW_SYNC;
	union SENINF1_REG_CSI2_DETECT_DBG2                    SENINF1_CSI2_DETECT_DBG2;
	unsigned int                                          rsv_0B2C;
	union SENINF1_REG_FIX_ADDR_CPHY3_DBG0                 SENINF1_FIX_ADDR_CPHY3_DBG0;
	union SENINF1_REG_FIX_ADDR_CPHY3_DBG1                 SENINF1_FIX_ADDR_CPHY3_DBG1;
	union SENINF1_REG_FIX_ADDR_CPHY3_DBG2                 SENINF1_FIX_ADDR_CPHY3_DBG2;
	union SENINF1_REG_CSI2_DI_EXT_2                       SENINF1_CSI2_DI_EXT_2;
	union SENINF1_REG_CSI2_DI_CTRL_EXT_2                  SENINF1_CSI2_DI_CTRL_EXT_2;
	union SENINF1_REG_WIRE_STATE_DECODE_CPHY3_DBG0        SENINF1_WIRE_STATE_DECODE_CPHY3_DBG0;
	union SENINF1_REG_WIRE_STATE_DECODE_CPHY3_DBG1        SENINF1_WIRE_STATE_DECODE_CPHY3_DBG1;
	unsigned int                                          rsv_0B4C[109];
	union SENINF1_REG_MUX_CTRL                            SENINF1_MUX_CTRL;
	union SENINF1_REG_MUX_INTEN                           SENINF1_MUX_INTEN;
	union SENINF1_REG_MUX_INTSTA                          SENINF1_MUX_INTSTA;
	union SENINF1_REG_MUX_SIZE                            SENINF1_MUX_SIZE;
	union SENINF1_REG_MUX_DEBUG_1                         SENINF1_MUX_DEBUG_1;
	union SENINF1_REG_MUX_DEBUG_2                         SENINF1_MUX_DEBUG_2;
	union SENINF1_REG_MUX_DEBUG_3                         SENINF1_MUX_DEBUG_3;
	union SENINF1_REG_MUX_DEBUG_4                         SENINF1_MUX_DEBUG_4;
	union SENINF1_REG_MUX_DEBUG_5                         SENINF1_MUX_DEBUG_5;
	union SENINF1_REG_MUX_DEBUG_6                         SENINF1_MUX_DEBUG_6;
	union SENINF1_REG_MUX_DEBUG_7                         SENINF1_MUX_DEBUG_7;
	union SENINF1_REG_MUX_SPARE                           SENINF1_MUX_SPARE;
	union SENINF1_REG_MUX_DATA                            SENINF1_MUX_DATA;
	union SENINF1_REG_MUX_DATA_CNT                        SENINF1_MUX_DATA_CNT;
	union SENINF1_REG_MUX_CROP                            SENINF1_MUX_CROP;
	union SENINF1_REG_MUX_CTRL_EXT                        SENINF1_MUX_CTRL_EXT;
	unsigned int                                          rsv_0D40[240];
	union SENINF_REG_N3D_B_CTL                            SENINF_N3D_B_CTL;
	union SENINF_REG_N3D_B_POS                            SENINF_N3D_B_POS;
	union SENINF_REG_N3D_B_TRIG                           SENINF_N3D_B_TRIG;
	union SENINF_REG_N3D_B_INT                            SENINF_N3D_B_INT;
	union SENINF_REG_N3D_B_CNT0                           SENINF_N3D_B_CNT0;
	union SENINF_REG_N3D_B_CNT1                           SENINF_N3D_B_CNT1;
	union SENINF_REG_N3D_B_DBG                            SENINF_N3D_B_DBG;
	union SENINF_REG_N3D_B_DIFF_THR                       SENINF_N3D_B_DIFF_THR;
	union SENINF_REG_N3D_B_DIFF_CNT                       SENINF_N3D_B_DIFF_CNT;
	union SENINF_REG_N3D_B_DBG_1                          SENINF_N3D_B_DBG_1;
	union SENINF_REG_N3D_B_VALID_TG_CNT                   SENINF_N3D_B_VALID_TG_CNT;
	union SENINF_REG_N3D_B_SYNC_A_PERIOD                  SENINF_N3D_B_SYNC_A_PERIOD;
	union SENINF_REG_N3D_B_SYNC_B_PERIOD                  SENINF_N3D_B_SYNC_B_PERIOD;
	union SENINF_REG_N3D_B_SYNC_A_PULSE_LEN               SENINF_N3D_B_SYNC_A_PULSE_LEN;
	union SENINF_REG_N3D_B_SYNC_B_PULSE_LEN               SENINF_N3D_B_SYNC_B_PULSE_LEN;
	union SENINF_REG_N3D_B_SUB_CNT                        SENINF_N3D_B_SUB_CNT;
	union SENINF_REG_N3D_B_VSYNC_CNT                      SENINF_N3D_B_VSYNC_CNT;
	unsigned int                                          rsv_1144[47];
	union SENINF2_REG_CTRL                                SENINF2_CTRL;
	union SENINF2_REG_CTRL_EXT                            SENINF2_CTRL_EXT;
	union SENINF2_REG_ASYNC_CTRL                          SENINF2_ASYNC_CTRL;
	unsigned int                                          rsv_120C[253];
	union SENINF_REG_TG2_PH_CNT                           SENINF_TG2_PH_CNT;
	union SENINF_REG_TG2_SEN_CK                           SENINF_TG2_SEN_CK;
	union SENINF_REG_TG2_TM_CTL                           SENINF_TG2_TM_CTL;
	union SENINF_REG_TG2_TM_SIZE                          SENINF_TG2_TM_SIZE;
	union SENINF_REG_TG2_TM_CLK                           SENINF_TG2_TM_CLK;
	union SENINF_REG_TG2_TM_STP                           SENINF_TG2_TM_STP;
	unsigned int                                          rsv_1618[131];
	union MIPI_REG_RX_CON24_CSI1                          MIPI_RX_CON24_CSI1;
	union MIPI_REG_RX_CON28_CSI1                          MIPI_RX_CON28_CSI1;
	unsigned int                                          rsv_182C[2];
	union MIPI_REG_RX_CON34_CSI1                          MIPI_RX_CON34_CSI1;
	union MIPI_REG_RX_CON38_CSI1                          MIPI_RX_CON38_CSI1;
	union MIPI_REG_RX_CON3C_CSI1                          MIPI_RX_CON3C_CSI1;
	unsigned int                                          rsv_1840[15];
	union MIPI_REG_RX_CON7C_CSI1                          MIPI_RX_CON7C_CSI1;
	union MIPI_REG_RX_CON80_CSI1                          MIPI_RX_CON80_CSI1;
	union MIPI_REG_RX_CON84_CSI1                          MIPI_RX_CON84_CSI1;
	union MIPI_REG_RX_CON88_CSI1                          MIPI_RX_CON88_CSI1;
	union MIPI_REG_RX_CON8C_CSI1                          MIPI_RX_CON8C_CSI1;
	union MIPI_REG_RX_CON90_CSI1                          MIPI_RX_CON90_CSI1;
	union MIPI_REG_RX_CON94_CSI1                          MIPI_RX_CON94_CSI1;
	union MIPI_REG_RX_CON98_CSI1                          MIPI_RX_CON98_CSI1;
	unsigned int                                          rsv_189C;
	union MIPI_REG_RX_CONA0_CSI1                          MIPI_RX_CONA0_CSI1;
	unsigned int                                          rsv_18A4[3];
	union MIPI_REG_RX_CONB0_CSI1                          MIPI_RX_CONB0_CSI1;
	union MIPI_REG_RX_CONB4_CSI1                          MIPI_RX_CONB4_CSI1;
	union MIPI_REG_RX_CONB8_CSI1                          MIPI_RX_CONB8_CSI1;
	union MIPI_REG_RX_CONBC_CSI1                          MIPI_RX_CONBC_CSI1;
	union MIPI_REG_RX_CONC0_CSI1                          MIPI_RX_CONC0_CSI1;
	union MIPI_REG_RX_CONC4_CSI1                          MIPI_RX_CONC4_CSI1;
	union MIPI_REG_RX_CONC8_CSI1                          MIPI_RX_CONC8_CSI1;
	union MIPI_REG_RX_CONCC_CSI1                          MIPI_RX_CONCC_CSI1;
	union MIPI_REG_RX_COND0_CSI1                          MIPI_RX_COND0_CSI1;
	unsigned int                                          rsv_18D4[75];
	union SENINF2_REG_CSI2_CTL                            SENINF2_CSI2_CTL;
	union SENINF2_REG_CSI2_LNRC_TIMING                    SENINF2_CSI2_LNRC_TIMING;
	union SENINF2_REG_CSI2_LNRD_TIMING                    SENINF2_CSI2_LNRD_TIMING;
	union SENINF2_REG_CSI2_DPCM                           SENINF2_CSI2_DPCM;
	union SENINF2_REG_CSI2_INT_EN                         SENINF2_CSI2_INT_EN;
	union SENINF2_REG_CSI2_INT_STATUS                     SENINF2_CSI2_INT_STATUS;
	union SENINF2_REG_CSI2_DGB_SEL                        SENINF2_CSI2_DGB_SEL;
	union SENINF2_REG_CSI2_DBG_PORT                       SENINF2_CSI2_DBG_PORT;
	union SENINF2_REG_CSI2_SPARE0                         SENINF2_CSI2_SPARE0;
	union SENINF2_REG_CSI2_SPARE1                         SENINF2_CSI2_SPARE1;
	union SENINF2_REG_CSI2_LNRC_FSM                       SENINF2_CSI2_LNRC_FSM;
	union SENINF2_REG_CSI2_LNRD_FSM                       SENINF2_CSI2_LNRD_FSM;
	union SENINF2_REG_CSI2_FRAME_LINE_NUM                 SENINF2_CSI2_FRAME_LINE_NUM;
	union SENINF2_REG_CSI2_GENERIC_SHORT                  SENINF2_CSI2_GENERIC_SHORT;
	union SENINF2_REG_CSI2_HSRX_DBG                       SENINF2_CSI2_HSRX_DBG;
	union SENINF2_REG_CSI2_DI                             SENINF2_CSI2_DI;
	union SENINF2_REG_CSI2_HS_TRAIL                       SENINF2_CSI2_HS_TRAIL;
	union SENINF2_REG_CSI2_DI_CTRL                        SENINF2_CSI2_DI_CTRL;
	unsigned int                                          rsv_1A48;
	union SENINF2_REG_CSI2_DETECT_CON1                    SENINF2_CSI2_DETECT_CON1;
	union SENINF2_REG_CSI2_DETECT_CON2                    SENINF2_CSI2_DETECT_CON2;
	union SENINF2_REG_CSI2_DETECT_CON3                    SENINF2_CSI2_DETECT_CON3;
	union SENINF2_REG_CSI2_RLR0_CON0                      SENINF2_CSI2_RLR0_CON0;
	union SENINF2_REG_CSI2_RLR1_CON0                      SENINF2_CSI2_RLR1_CON0;
	union SENINF2_REG_CSI2_RLR2_CON0                      SENINF2_CSI2_RLR2_CON0;
	union SENINF2_REG_CSI2_RLR_CON0                       SENINF2_CSI2_RLR_CON0;
	union SENINF2_REG_CSI2_MUX_CON                        SENINF2_CSI2_MUX_CON;
	union SENINF2_REG_CSI2_DETECT_DBG0                    SENINF2_CSI2_DETECT_DBG0;
	union SENINF2_REG_CSI2_DETECT_DBG1                    SENINF2_CSI2_DETECT_DBG1;
	union SENINF2_REG_CSI2_RESYNC_MERGE_CTL               SENINF2_CSI2_RESYNC_MERGE_CTL;
	union SENINF2_REG_CSI2_CTRL_TRIO_MUX                  SENINF2_CSI2_CTRL_TRIO_MUX;
	union SENINF2_REG_CSI2_CTRL_TRIO_CON                  SENINF2_CSI2_CTRL_TRIO_CON;
	union SENINF2_REG_FIX_ADDR_CPHY0_DBG                  SENINF2_FIX_ADDR_CPHY0_DBG;
	union SENINF2_REG_FIX_ADDR_CPHY1_DBG                  SENINF2_FIX_ADDR_CPHY1_DBG;
	union SENINF2_REG_FIX_ADDR_CPHY2_DBG                  SENINF2_FIX_ADDR_CPHY2_DBG;
	union SENINF2_REG_FIX_ADDR_DBG                        SENINF2_FIX_ADDR_DBG;
	union SENINF2_REG_WIRE_STATE_DECODE_CPHY0_DBG0        SENINF2_WIRE_STATE_DECODE_CPHY0_DBG0;
	union SENINF2_REG_WIRE_STATE_DECODE_CPHY0_DBG1        SENINF2_WIRE_STATE_DECODE_CPHY0_DBG1;
	union SENINF2_REG_WIRE_STATE_DECODE_CPHY1_DBG0        SENINF2_WIRE_STATE_DECODE_CPHY1_DBG0;
	union SENINF2_REG_WIRE_STATE_DECODE_CPHY1_DBG1        SENINF2_WIRE_STATE_DECODE_CPHY1_DBG1;
	union SENINF2_REG_WIRE_STATE_DECODE_CPHY2_DBG0        SENINF2_WIRE_STATE_DECODE_CPHY2_DBG0;
	union SENINF2_REG_WIRE_STATE_DECODE_CPHY2_DBG1        SENINF2_WIRE_STATE_DECODE_CPHY2_DBG1;
	union SENINF2_REG_SYNC_RESYNC_CTL                     SENINF2_SYNC_RESYNC_CTL;
	union SENINF2_REG_POST_DETECT_CTL                     SENINF2_POST_DETECT_CTL;
	union SENINF2_REG_WIRE_STATE_DECODE_CONFIG            SENINF2_WIRE_STATE_DECODE_CONFIG;
	union SENINF2_REG_CSI2_CPHY_LNRD_FSM                  SENINF2_CSI2_CPHY_LNRD_FSM;
	union SENINF2_REG_FIX_ADDR_CPHY0_DBG0                 SENINF2_FIX_ADDR_CPHY0_DBG0;
	union SENINF2_REG_FIX_ADDR_CPHY0_DBG1                 SENINF2_FIX_ADDR_CPHY0_DBG1;
	union SENINF2_REG_FIX_ADDR_CPHY0_DBG2                 SENINF2_FIX_ADDR_CPHY0_DBG2;
	union SENINF2_REG_FIX_ADDR_CPHY1_DBG0                 SENINF2_FIX_ADDR_CPHY1_DBG0;
	union SENINF2_REG_FIX_ADDR_CPHY1_DBG1                 SENINF2_FIX_ADDR_CPHY1_DBG1;
	union SENINF2_REG_FIX_ADDR_CPHY1_DBG2                 SENINF2_FIX_ADDR_CPHY1_DBG2;
	union SENINF2_REG_FIX_ADDR_CPHY2_DBG0                 SENINF2_FIX_ADDR_CPHY2_DBG0;
	union SENINF2_REG_FIX_ADDR_CPHY2_DBG1                 SENINF2_FIX_ADDR_CPHY2_DBG1;
	union SENINF2_REG_FIX_ADDR_CPHY2_DBG2                 SENINF2_FIX_ADDR_CPHY2_DBG2;
	union SENINF2_REG_FIX_ADDR_DBG0                       SENINF2_FIX_ADDR_DBG0;
	union SENINF2_REG_FIX_ADDR_DBG1                       SENINF2_FIX_ADDR_DBG1;
	union SENINF2_REG_FIX_ADDR_DBG2                       SENINF2_FIX_ADDR_DBG2;
	union SENINF2_REG_CSI2_MODE                           SENINF2_CSI2_MODE;
	unsigned int                                          rsv_1AEC;
	union SENINF2_REG_CSI2_DI_EXT                         SENINF2_CSI2_DI_EXT;
	union SENINF2_REG_CSI2_DI_CTRL_EXT                    SENINF2_CSI2_DI_CTRL_EXT;
	union SENINF2_REG_CSI2_CPHY_LOOPBACK                  SENINF2_CSI2_CPHY_LOOPBACK;
	unsigned int                                          rsv_1AFC;
	union SENINF2_REG_CSI2_PROGSEQ_0                      SENINF2_CSI2_PROGSEQ_0;
	union SENINF2_REG_CSI2_PROGSEQ_1                      SENINF2_CSI2_PROGSEQ_1;
	unsigned int                                          rsv_1B08[2];
	union SENINF2_REG_CSI2_INT_EN_EXT                     SENINF2_CSI2_INT_EN_EXT;
	union SENINF2_REG_CSI2_INT_STATUS_EXT                 SENINF2_CSI2_INT_STATUS_EXT;
	union SENINF2_REG_CSI2_CPHY_FIX_POINT_RST             SENINF2_CSI2_CPHY_FIX_POINT_RST;
	union SENINF2_REG_CSI2_RLR3_CON0                      SENINF2_CSI2_RLR3_CON0;
	union SENINF2_REG_CSI2_DPHY_SYNC                      SENINF2_CSI2_DPHY_SYNC;
	union SENINF2_REG_CSI2_DESKEW_SYNC                    SENINF2_CSI2_DESKEW_SYNC;
	union SENINF2_REG_CSI2_DETECT_DBG2                    SENINF2_CSI2_DETECT_DBG2;
	unsigned int                                          rsv_1B2C;
	union SENINF2_REG_FIX_ADDR_CPHY3_DBG0                 SENINF2_FIX_ADDR_CPHY3_DBG0;
	union SENINF2_REG_FIX_ADDR_CPHY3_DBG1                 SENINF2_FIX_ADDR_CPHY3_DBG1;
	union SENINF2_REG_FIX_ADDR_CPHY3_DBG2                 SENINF2_FIX_ADDR_CPHY3_DBG2;
	union SENINF2_REG_CSI2_DI_EXT_2                       SENINF2_CSI2_DI_EXT_2;
	union SENINF2_REG_CSI2_DI_CTRL_EXT_2                  SENINF2_CSI2_DI_CTRL_EXT_2;
	union SENINF2_REG_WIRE_STATE_DECODE_CPHY3_DBG0        SENINF2_WIRE_STATE_DECODE_CPHY3_DBG0;
	union SENINF2_REG_WIRE_STATE_DECODE_CPHY3_DBG1        SENINF2_WIRE_STATE_DECODE_CPHY3_DBG1;
	unsigned int                                          rsv_1B4C[109];
	union SENINF2_REG_MUX_CTRL                            SENINF2_MUX_CTRL;
	union SENINF2_REG_MUX_INTEN                           SENINF2_MUX_INTEN;
	union SENINF2_REG_MUX_INTSTA                          SENINF2_MUX_INTSTA;
	union SENINF2_REG_MUX_SIZE                            SENINF2_MUX_SIZE;
	union SENINF2_REG_MUX_DEBUG_1                         SENINF2_MUX_DEBUG_1;
	union SENINF2_REG_MUX_DEBUG_2                         SENINF2_MUX_DEBUG_2;
	union SENINF2_REG_MUX_DEBUG_3                         SENINF2_MUX_DEBUG_3;
	union SENINF2_REG_MUX_DEBUG_4                         SENINF2_MUX_DEBUG_4;
	union SENINF2_REG_MUX_DEBUG_5                         SENINF2_MUX_DEBUG_5;
	union SENINF2_REG_MUX_DEBUG_6                         SENINF2_MUX_DEBUG_6;
	union SENINF2_REG_MUX_DEBUG_7                         SENINF2_MUX_DEBUG_7;
	union SENINF2_REG_MUX_SPARE                           SENINF2_MUX_SPARE;
	union SENINF2_REG_MUX_DATA                            SENINF2_MUX_DATA;
	union SENINF2_REG_MUX_DATA_CNT                        SENINF2_MUX_DATA_CNT;
	union SENINF2_REG_MUX_CROP                            SENINF2_MUX_CROP;
	union SENINF2_REG_MUX_CTRL_EXT                        SENINF2_MUX_CTRL_EXT;
	unsigned int                                          rsv_1D40[304];
	union SENINF3_REG_CTRL                                SENINF3_CTRL;
	union SENINF3_REG_CTRL_EXT                            SENINF3_CTRL_EXT;
	union SENINF3_REG_ASYNC_CTRL                          SENINF3_ASYNC_CTRL;
	unsigned int                                          rsv_220C[253];
	union SENINF_REG_TG3_PH_CNT                           SENINF_TG3_PH_CNT;
	union SENINF_REG_TG3_SEN_CK                           SENINF_TG3_SEN_CK;
	union SENINF_REG_TG3_TM_CTL                           SENINF_TG3_TM_CTL;
	union SENINF_REG_TG3_TM_SIZE                          SENINF_TG3_TM_SIZE;
	union SENINF_REG_TG3_TM_CLK                           SENINF_TG3_TM_CLK;
	union SENINF_REG_TG3_TM_STP                           SENINF_TG3_TM_STP;
	unsigned int                                          rsv_2618[131];
	union MIPI_REG_RX_CON24_CSI2                          MIPI_RX_CON24_CSI2;
	union MIPI_REG_RX_CON28_CSI2                          MIPI_RX_CON28_CSI2;
	unsigned int                                          rsv_282C[2];
	union MIPI_REG_RX_CON34_CSI2                          MIPI_RX_CON34_CSI2;
	union MIPI_REG_RX_CON38_CSI2                          MIPI_RX_CON38_CSI2;
	union MIPI_REG_RX_CON3C_CSI2                          MIPI_RX_CON3C_CSI2;
	unsigned int                                          rsv_2840[15];
	union MIPI_REG_RX_CON7C_CSI2                          MIPI_RX_CON7C_CSI2;
	union MIPI_REG_RX_CON80_CSI2                          MIPI_RX_CON80_CSI2;
	union MIPI_REG_RX_CON84_CSI2                          MIPI_RX_CON84_CSI2;
	union MIPI_REG_RX_CON88_CSI2                          MIPI_RX_CON88_CSI2;
	union MIPI_REG_RX_CON8C_CSI2                          MIPI_RX_CON8C_CSI2;
	union MIPI_REG_RX_CON90_CSI2                          MIPI_RX_CON90_CSI2;
	union MIPI_REG_RX_CON94_CSI2                          MIPI_RX_CON94_CSI2;
	union MIPI_REG_RX_CON98_CSI2                          MIPI_RX_CON98_CSI2;
	unsigned int                                          rsv_289C;
	union MIPI_REG_RX_CONA0_CSI2                          MIPI_RX_CONA0_CSI2;
	unsigned int                                          rsv_28A4[3];
	union MIPI_REG_RX_CONB0_CSI2                          MIPI_RX_CONB0_CSI2;
	union MIPI_REG_RX_CONB4_CSI2                          MIPI_RX_CONB4_CSI2;
	union MIPI_REG_RX_CONB8_CSI2                          MIPI_RX_CONB8_CSI2;
	union MIPI_REG_RX_CONBC_CSI2                          MIPI_RX_CONBC_CSI2;
	union MIPI_REG_RX_CONC0_CSI2                          MIPI_RX_CONC0_CSI2;
	union MIPI_REG_RX_CONC4_CSI2                          MIPI_RX_CONC4_CSI2;
	union MIPI_REG_RX_CONC8_CSI2                          MIPI_RX_CONC8_CSI2;
	union MIPI_REG_RX_CONCC_CSI2                          MIPI_RX_CONCC_CSI2;
	union MIPI_REG_RX_COND0_CSI2                          MIPI_RX_COND0_CSI2;
	unsigned int                                          rsv_28D4[75];
	union SENINF3_REG_CSI2_CTL                            SENINF3_CSI2_CTL;
	union SENINF3_REG_CSI2_LNRC_TIMING                    SENINF3_CSI2_LNRC_TIMING;
	union SENINF3_REG_CSI2_LNRD_TIMING                    SENINF3_CSI2_LNRD_TIMING;
	union SENINF3_REG_CSI2_DPCM                           SENINF3_CSI2_DPCM;
	union SENINF3_REG_CSI2_INT_EN                         SENINF3_CSI2_INT_EN;
	union SENINF3_REG_CSI2_INT_STATUS                     SENINF3_CSI2_INT_STATUS;
	union SENINF3_REG_CSI2_DGB_SEL                        SENINF3_CSI2_DGB_SEL;
	union SENINF3_REG_CSI2_DBG_PORT                       SENINF3_CSI2_DBG_PORT;
	union SENINF3_REG_CSI2_SPARE0                         SENINF3_CSI2_SPARE0;
	union SENINF3_REG_CSI2_SPARE1                         SENINF3_CSI2_SPARE1;
	union SENINF3_REG_CSI2_LNRC_FSM                       SENINF3_CSI2_LNRC_FSM;
	union SENINF3_REG_CSI2_LNRD_FSM                       SENINF3_CSI2_LNRD_FSM;
	union SENINF3_REG_CSI2_FRAME_LINE_NUM                 SENINF3_CSI2_FRAME_LINE_NUM;
	union SENINF3_REG_CSI2_GENERIC_SHORT                  SENINF3_CSI2_GENERIC_SHORT;
	union SENINF3_REG_CSI2_HSRX_DBG                       SENINF3_CSI2_HSRX_DBG;
	union SENINF3_REG_CSI2_DI                             SENINF3_CSI2_DI;
	union SENINF3_REG_CSI2_HS_TRAIL                       SENINF3_CSI2_HS_TRAIL;
	union SENINF3_REG_CSI2_DI_CTRL                        SENINF3_CSI2_DI_CTRL;
	unsigned int                                          rsv_2A48;
	union SENINF3_REG_CSI2_DETECT_CON1                    SENINF3_CSI2_DETECT_CON1;
	union SENINF3_REG_CSI2_DETECT_CON2                    SENINF3_CSI2_DETECT_CON2;
	union SENINF3_REG_CSI2_DETECT_CON3                    SENINF3_CSI2_DETECT_CON3;
	union SENINF3_REG_CSI2_RLR0_CON0                      SENINF3_CSI2_RLR0_CON0;
	union SENINF3_REG_CSI2_RLR1_CON0                      SENINF3_CSI2_RLR1_CON0;
	union SENINF3_REG_CSI2_RLR2_CON0                      SENINF3_CSI2_RLR2_CON0;
	union SENINF3_REG_CSI2_RLR_CON0                       SENINF3_CSI2_RLR_CON0;
	union SENINF3_REG_CSI2_MUX_CON                        SENINF3_CSI2_MUX_CON;
	union SENINF3_REG_CSI2_DETECT_DBG0                    SENINF3_CSI2_DETECT_DBG0;
	union SENINF3_REG_CSI2_DETECT_DBG1                    SENINF3_CSI2_DETECT_DBG1;
	union SENINF3_REG_CSI2_RESYNC_MERGE_CTL               SENINF3_CSI2_RESYNC_MERGE_CTL;
	union SENINF3_REG_CSI2_CTRL_TRIO_MUX                  SENINF3_CSI2_CTRL_TRIO_MUX;
	union SENINF3_REG_CSI2_CTRL_TRIO_CON                  SENINF3_CSI2_CTRL_TRIO_CON;
	union SENINF3_REG_FIX_ADDR_CPHY0_DBG                  SENINF3_FIX_ADDR_CPHY0_DBG;
	union SENINF3_REG_FIX_ADDR_CPHY1_DBG                  SENINF3_FIX_ADDR_CPHY1_DBG;
	union SENINF3_REG_FIX_ADDR_CPHY2_DBG                  SENINF3_FIX_ADDR_CPHY2_DBG;
	union SENINF3_REG_FIX_ADDR_DBG                        SENINF3_FIX_ADDR_DBG;
	union SENINF3_REG_WIRE_STATE_DECODE_CPHY0_DBG0        SENINF3_WIRE_STATE_DECODE_CPHY0_DBG0;
	union SENINF3_REG_WIRE_STATE_DECODE_CPHY0_DBG1        SENINF3_WIRE_STATE_DECODE_CPHY0_DBG1;
	union SENINF3_REG_WIRE_STATE_DECODE_CPHY1_DBG0        SENINF3_WIRE_STATE_DECODE_CPHY1_DBG0;
	union SENINF3_REG_WIRE_STATE_DECODE_CPHY1_DBG1        SENINF3_WIRE_STATE_DECODE_CPHY1_DBG1;
	union SENINF3_REG_WIRE_STATE_DECODE_CPHY2_DBG0        SENINF3_WIRE_STATE_DECODE_CPHY2_DBG0;
	union SENINF3_REG_WIRE_STATE_DECODE_CPHY2_DBG1        SENINF3_WIRE_STATE_DECODE_CPHY2_DBG1;
	union SENINF3_REG_SYNC_RESYNC_CTL                     SENINF3_SYNC_RESYNC_CTL;
	union SENINF3_REG_POST_DETECT_CTL                     SENINF3_POST_DETECT_CTL;
	union SENINF3_REG_WIRE_STATE_DECODE_CONFIG            SENINF3_WIRE_STATE_DECODE_CONFIG;
	union SENINF3_REG_CSI2_CPHY_LNRD_FSM                  SENINF3_CSI2_CPHY_LNRD_FSM;
	union SENINF3_REG_FIX_ADDR_CPHY0_DBG0                 SENINF3_FIX_ADDR_CPHY0_DBG0;
	union SENINF3_REG_FIX_ADDR_CPHY0_DBG1                 SENINF3_FIX_ADDR_CPHY0_DBG1;
	union SENINF3_REG_FIX_ADDR_CPHY0_DBG2                 SENINF3_FIX_ADDR_CPHY0_DBG2;
	union SENINF3_REG_FIX_ADDR_CPHY1_DBG0                 SENINF3_FIX_ADDR_CPHY1_DBG0;
	union SENINF3_REG_FIX_ADDR_CPHY1_DBG1                 SENINF3_FIX_ADDR_CPHY1_DBG1;
	union SENINF3_REG_FIX_ADDR_CPHY1_DBG2                 SENINF3_FIX_ADDR_CPHY1_DBG2;
	union SENINF3_REG_FIX_ADDR_CPHY2_DBG0                 SENINF3_FIX_ADDR_CPHY2_DBG0;
	union SENINF3_REG_FIX_ADDR_CPHY2_DBG1                 SENINF3_FIX_ADDR_CPHY2_DBG1;
	union SENINF3_REG_FIX_ADDR_CPHY2_DBG2                 SENINF3_FIX_ADDR_CPHY2_DBG2;
	union SENINF3_REG_FIX_ADDR_DBG0                       SENINF3_FIX_ADDR_DBG0;
	union SENINF3_REG_FIX_ADDR_DBG1                       SENINF3_FIX_ADDR_DBG1;
	union SENINF3_REG_FIX_ADDR_DBG2                       SENINF3_FIX_ADDR_DBG2;
	union SENINF3_REG_CSI2_MODE                           SENINF3_CSI2_MODE;
	unsigned int                                          rsv_2AEC;
	union SENINF3_REG_CSI2_DI_EXT                         SENINF3_CSI2_DI_EXT;
	union SENINF3_REG_CSI2_DI_CTRL_EXT                    SENINF3_CSI2_DI_CTRL_EXT;
	union SENINF3_REG_CSI2_CPHY_LOOPBACK                  SENINF3_CSI2_CPHY_LOOPBACK;
	unsigned int                                          rsv_2AFC;
	union SENINF3_REG_CSI2_PROGSEQ_0                      SENINF3_CSI2_PROGSEQ_0;
	union SENINF3_REG_CSI2_PROGSEQ_1                      SENINF3_CSI2_PROGSEQ_1;
	unsigned int                                          rsv_2B08[2];
	union SENINF3_REG_CSI2_INT_EN_EXT                     SENINF3_CSI2_INT_EN_EXT;
	union SENINF3_REG_CSI2_INT_STATUS_EXT                 SENINF3_CSI2_INT_STATUS_EXT;
	union SENINF3_REG_CSI2_CPHY_FIX_POINT_RST             SENINF3_CSI2_CPHY_FIX_POINT_RST;
	union SENINF3_REG_CSI2_RLR3_CON0                      SENINF3_CSI2_RLR3_CON0;
	union SENINF3_REG_CSI2_DPHY_SYNC                      SENINF3_CSI2_DPHY_SYNC;
	union SENINF3_REG_CSI2_DESKEW_SYNC                    SENINF3_CSI2_DESKEW_SYNC;
	union SENINF3_REG_CSI2_DETECT_DBG2                    SENINF3_CSI2_DETECT_DBG2;
	unsigned int                                          rsv_2B2C;
	union SENINF3_REG_FIX_ADDR_CPHY3_DBG0                 SENINF3_FIX_ADDR_CPHY3_DBG0;
	union SENINF3_REG_FIX_ADDR_CPHY3_DBG1                 SENINF3_FIX_ADDR_CPHY3_DBG1;
	union SENINF3_REG_FIX_ADDR_CPHY3_DBG2                 SENINF3_FIX_ADDR_CPHY3_DBG2;
	union SENINF3_REG_CSI2_DI_EXT_2                       SENINF3_CSI2_DI_EXT_2;
	union SENINF3_REG_CSI2_DI_CTRL_EXT_2                  SENINF3_CSI2_DI_CTRL_EXT_2;
	union SENINF3_REG_WIRE_STATE_DECODE_CPHY3_DBG0        SENINF3_WIRE_STATE_DECODE_CPHY3_DBG0;
	union SENINF3_REG_WIRE_STATE_DECODE_CPHY3_DBG1        SENINF3_WIRE_STATE_DECODE_CPHY3_DBG1;
	unsigned int                                          rsv_2B4C[109];
	union SENINF3_REG_MUX_CTRL                            SENINF3_MUX_CTRL;
	union SENINF3_REG_MUX_INTEN                           SENINF3_MUX_INTEN;
	union SENINF3_REG_MUX_INTSTA                          SENINF3_MUX_INTSTA;
	union SENINF3_REG_MUX_SIZE                            SENINF3_MUX_SIZE;
	union SENINF3_REG_MUX_DEBUG_1                         SENINF3_MUX_DEBUG_1;
	union SENINF3_REG_MUX_DEBUG_2                         SENINF3_MUX_DEBUG_2;
	union SENINF3_REG_MUX_DEBUG_3                         SENINF3_MUX_DEBUG_3;
	union SENINF3_REG_MUX_DEBUG_4                         SENINF3_MUX_DEBUG_4;
	union SENINF3_REG_MUX_DEBUG_5                         SENINF3_MUX_DEBUG_5;
	union SENINF3_REG_MUX_DEBUG_6                         SENINF3_MUX_DEBUG_6;
	union SENINF3_REG_MUX_DEBUG_7                         SENINF3_MUX_DEBUG_7;
	union SENINF3_REG_MUX_SPARE                           SENINF3_MUX_SPARE;
	union SENINF3_REG_MUX_DATA                            SENINF3_MUX_DATA;
	union SENINF3_REG_MUX_DATA_CNT                        SENINF3_MUX_DATA_CNT;
	union SENINF3_REG_MUX_CROP                            SENINF3_MUX_CROP;
	union SENINF3_REG_MUX_CTRL_EXT                        SENINF3_MUX_CTRL_EXT;
	unsigned int                                          rsv_2D40[304];
	union SENINF4_REG_CTRL                                SENINF4_CTRL;
	union SENINF4_REG_CTRL_EXT                            SENINF4_CTRL_EXT;
	union SENINF4_REG_ASYNC_CTRL                          SENINF4_ASYNC_CTRL;
	unsigned int                                          rsv_320C[253];
	union SENINF_REG_TG4_PH_CNT                           SENINF_TG4_PH_CNT;
	union SENINF_REG_TG4_SEN_CK                           SENINF_TG4_SEN_CK;
	union SENINF_REG_TG4_TM_CTL                           SENINF_TG4_TM_CTL;
	union SENINF_REG_TG4_TM_SIZE                          SENINF_TG4_TM_SIZE;
	union SENINF_REG_TG4_TM_CLK                           SENINF_TG4_TM_CLK;
	union SENINF_REG_TG4_TM_STP                           SENINF_TG4_TM_STP;
	unsigned int                                          rsv_3618[131];
	union MIPI_REG_RX_CON24_CSI3                          MIPI_RX_CON24_CSI3;
	union MIPI_REG_RX_CON28_CSI3                          MIPI_RX_CON28_CSI3;
	unsigned int                                          rsv_382C[2];
	union MIPI_REG_RX_CON34_CSI3                          MIPI_RX_CON34_CSI3;
	union MIPI_REG_RX_CON38_CSI3                          MIPI_RX_CON38_CSI3;
	union MIPI_REG_RX_CON3C_CSI3                          MIPI_RX_CON3C_CSI3;
	unsigned int                                          rsv_3840[15];
	union MIPI_REG_RX_CON7C_CSI3                          MIPI_RX_CON7C_CSI3;
	union MIPI_REG_RX_CON80_CSI3                          MIPI_RX_CON80_CSI3;
	union MIPI_REG_RX_CON84_CSI3                          MIPI_RX_CON84_CSI3;
	union MIPI_REG_RX_CON88_CSI3                          MIPI_RX_CON88_CSI3;
	union MIPI_REG_RX_CON8C_CSI3                          MIPI_RX_CON8C_CSI3;
	union MIPI_REG_RX_CON90_CSI3                          MIPI_RX_CON90_CSI3;
	union MIPI_REG_RX_CON94_CSI3                          MIPI_RX_CON94_CSI3;
	union MIPI_REG_RX_CON98_CSI3                          MIPI_RX_CON98_CSI3;
	unsigned int                                          rsv_389C;
	union MIPI_REG_RX_CONA0_CSI3                          MIPI_RX_CONA0_CSI3;
	unsigned int                                          rsv_38A4[3];
	union MIPI_REG_RX_CONB0_CSI3                          MIPI_RX_CONB0_CSI3;
	union MIPI_REG_RX_CONB4_CSI3                          MIPI_RX_CONB4_CSI3;
	union MIPI_REG_RX_CONB8_CSI3                          MIPI_RX_CONB8_CSI3;
	union MIPI_REG_RX_CONBC_CSI3                          MIPI_RX_CONBC_CSI3;
	union MIPI_REG_RX_CONC0_CSI3                          MIPI_RX_CONC0_CSI3;
	union MIPI_REG_RX_CONC4_CSI3                          MIPI_RX_CONC4_CSI3;
	union MIPI_REG_RX_CONC8_CSI3                          MIPI_RX_CONC8_CSI3;
	union MIPI_REG_RX_CONCC_CSI3                          MIPI_RX_CONCC_CSI3;
	union MIPI_REG_RX_COND0_CSI3                          MIPI_RX_COND0_CSI3;
	unsigned int                                          rsv_38D4[75];
	union SENINF4_REG_CSI2_CTL                            SENINF4_CSI2_CTL;
	union SENINF4_REG_CSI2_LNRC_TIMING                    SENINF4_CSI2_LNRC_TIMING;
	union SENINF4_REG_CSI2_LNRD_TIMING                    SENINF4_CSI2_LNRD_TIMING;
	union SENINF4_REG_CSI2_DPCM                           SENINF4_CSI2_DPCM;
	union SENINF4_REG_CSI2_INT_EN                         SENINF4_CSI2_INT_EN;
	union SENINF4_REG_CSI2_INT_STATUS                     SENINF4_CSI2_INT_STATUS;
	union SENINF4_REG_CSI2_DGB_SEL                        SENINF4_CSI2_DGB_SEL;
	union SENINF4_REG_CSI2_DBG_PORT                       SENINF4_CSI2_DBG_PORT;
	union SENINF4_REG_CSI2_SPARE0                         SENINF4_CSI2_SPARE0;
	union SENINF4_REG_CSI2_SPARE1                         SENINF4_CSI2_SPARE1;
	union SENINF4_REG_CSI2_LNRC_FSM                       SENINF4_CSI2_LNRC_FSM;
	union SENINF4_REG_CSI2_LNRD_FSM                       SENINF4_CSI2_LNRD_FSM;
	union SENINF4_REG_CSI2_FRAME_LINE_NUM                 SENINF4_CSI2_FRAME_LINE_NUM;
	union SENINF4_REG_CSI2_GENERIC_SHORT                  SENINF4_CSI2_GENERIC_SHORT;
	union SENINF4_REG_CSI2_HSRX_DBG                       SENINF4_CSI2_HSRX_DBG;
	union SENINF4_REG_CSI2_DI                             SENINF4_CSI2_DI;
	union SENINF4_REG_CSI2_HS_TRAIL                       SENINF4_CSI2_HS_TRAIL;
	union SENINF4_REG_CSI2_DI_CTRL                        SENINF4_CSI2_DI_CTRL;
	unsigned int                                          rsv_3A48;
	union SENINF4_REG_CSI2_DETECT_CON1                    SENINF4_CSI2_DETECT_CON1;
	union SENINF4_REG_CSI2_DETECT_CON2                    SENINF4_CSI2_DETECT_CON2;
	union SENINF4_REG_CSI2_DETECT_CON3                    SENINF4_CSI2_DETECT_CON3;
	union SENINF4_REG_CSI2_RLR0_CON0                      SENINF4_CSI2_RLR0_CON0;
	union SENINF4_REG_CSI2_RLR1_CON0                      SENINF4_CSI2_RLR1_CON0;
	union SENINF4_REG_CSI2_RLR2_CON0                      SENINF4_CSI2_RLR2_CON0;
	union SENINF4_REG_CSI2_RLR_CON0                       SENINF4_CSI2_RLR_CON0;
	union SENINF4_REG_CSI2_MUX_CON                        SENINF4_CSI2_MUX_CON;
	union SENINF4_REG_CSI2_DETECT_DBG0                    SENINF4_CSI2_DETECT_DBG0;
	union SENINF4_REG_CSI2_DETECT_DBG1                    SENINF4_CSI2_DETECT_DBG1;
	union SENINF4_REG_CSI2_RESYNC_MERGE_CTL               SENINF4_CSI2_RESYNC_MERGE_CTL;
	union SENINF4_REG_CSI2_CTRL_TRIO_MUX                  SENINF4_CSI2_CTRL_TRIO_MUX;
	union SENINF4_REG_CSI2_CTRL_TRIO_CON                  SENINF4_CSI2_CTRL_TRIO_CON;
	union SENINF4_REG_FIX_ADDR_CPHY0_DBG                  SENINF4_FIX_ADDR_CPHY0_DBG;
	union SENINF4_REG_FIX_ADDR_CPHY1_DBG                  SENINF4_FIX_ADDR_CPHY1_DBG;
	union SENINF4_REG_FIX_ADDR_CPHY2_DBG                  SENINF4_FIX_ADDR_CPHY2_DBG;
	union SENINF4_REG_FIX_ADDR_DBG                        SENINF4_FIX_ADDR_DBG;
	union SENINF4_REG_WIRE_STATE_DECODE_CPHY0_DBG0        SENINF4_WIRE_STATE_DECODE_CPHY0_DBG0;
	union SENINF4_REG_WIRE_STATE_DECODE_CPHY0_DBG1        SENINF4_WIRE_STATE_DECODE_CPHY0_DBG1;
	union SENINF4_REG_WIRE_STATE_DECODE_CPHY1_DBG0        SENINF4_WIRE_STATE_DECODE_CPHY1_DBG0;
	union SENINF4_REG_WIRE_STATE_DECODE_CPHY1_DBG1        SENINF4_WIRE_STATE_DECODE_CPHY1_DBG1;
	union SENINF4_REG_WIRE_STATE_DECODE_CPHY2_DBG0        SENINF4_WIRE_STATE_DECODE_CPHY2_DBG0;
	union SENINF4_REG_WIRE_STATE_DECODE_CPHY2_DBG1        SENINF4_WIRE_STATE_DECODE_CPHY2_DBG1;
	union SENINF4_REG_SYNC_RESYNC_CTL                     SENINF4_SYNC_RESYNC_CTL;
	union SENINF4_REG_POST_DETECT_CTL                     SENINF4_POST_DETECT_CTL;
	union SENINF4_REG_WIRE_STATE_DECODE_CONFIG            SENINF4_WIRE_STATE_DECODE_CONFIG;
	union SENINF4_REG_CSI2_CPHY_LNRD_FSM                  SENINF4_CSI2_CPHY_LNRD_FSM;
	union SENINF4_REG_FIX_ADDR_CPHY0_DBG0                 SENINF4_FIX_ADDR_CPHY0_DBG0;
	union SENINF4_REG_FIX_ADDR_CPHY0_DBG1                 SENINF4_FIX_ADDR_CPHY0_DBG1;
	union SENINF4_REG_FIX_ADDR_CPHY0_DBG2                 SENINF4_FIX_ADDR_CPHY0_DBG2;
	union SENINF4_REG_FIX_ADDR_CPHY1_DBG0                 SENINF4_FIX_ADDR_CPHY1_DBG0;
	union SENINF4_REG_FIX_ADDR_CPHY1_DBG1                 SENINF4_FIX_ADDR_CPHY1_DBG1;
	union SENINF4_REG_FIX_ADDR_CPHY1_DBG2                 SENINF4_FIX_ADDR_CPHY1_DBG2;
	union SENINF4_REG_FIX_ADDR_CPHY2_DBG0                 SENINF4_FIX_ADDR_CPHY2_DBG0;
	union SENINF4_REG_FIX_ADDR_CPHY2_DBG1                 SENINF4_FIX_ADDR_CPHY2_DBG1;
	union SENINF4_REG_FIX_ADDR_CPHY2_DBG2                 SENINF4_FIX_ADDR_CPHY2_DBG2;
	union SENINF4_REG_FIX_ADDR_DBG0                       SENINF4_FIX_ADDR_DBG0;
	union SENINF4_REG_FIX_ADDR_DBG1                       SENINF4_FIX_ADDR_DBG1;
	union SENINF4_REG_FIX_ADDR_DBG2                       SENINF4_FIX_ADDR_DBG2;
	union SENINF4_REG_CSI2_MODE                           SENINF4_CSI2_MODE;
	unsigned int                                          rsv_3AEC;
	union SENINF4_REG_CSI2_DI_EXT                         SENINF4_CSI2_DI_EXT;
	union SENINF4_REG_CSI2_DI_CTRL_EXT                    SENINF4_CSI2_DI_CTRL_EXT;
	union SENINF4_REG_CSI2_CPHY_LOOPBACK                  SENINF4_CSI2_CPHY_LOOPBACK;
	unsigned int                                          rsv_3AFC;
	union SENINF4_REG_CSI2_PROGSEQ_0                      SENINF4_CSI2_PROGSEQ_0;
	union SENINF4_REG_CSI2_PROGSEQ_1                      SENINF4_CSI2_PROGSEQ_1;
	unsigned int                                          rsv_3B08[2];
	union SENINF4_REG_CSI2_INT_EN_EXT                     SENINF4_CSI2_INT_EN_EXT;
	union SENINF4_REG_CSI2_INT_STATUS_EXT                 SENINF4_CSI2_INT_STATUS_EXT;
	union SENINF4_REG_CSI2_CPHY_FIX_POINT_RST             SENINF4_CSI2_CPHY_FIX_POINT_RST;
	union SENINF4_REG_CSI2_RLR3_CON0                      SENINF4_CSI2_RLR3_CON0;
	union SENINF4_REG_CSI2_DPHY_SYNC                      SENINF4_CSI2_DPHY_SYNC;
	union SENINF4_REG_CSI2_DESKEW_SYNC                    SENINF4_CSI2_DESKEW_SYNC;
	union SENINF4_REG_CSI2_DETECT_DBG2                    SENINF4_CSI2_DETECT_DBG2;
	unsigned int                                          rsv_3B2C;
	union SENINF4_REG_FIX_ADDR_CPHY3_DBG0                 SENINF4_FIX_ADDR_CPHY3_DBG0;
	union SENINF4_REG_FIX_ADDR_CPHY3_DBG1                 SENINF4_FIX_ADDR_CPHY3_DBG1;
	union SENINF4_REG_FIX_ADDR_CPHY3_DBG2                 SENINF4_FIX_ADDR_CPHY3_DBG2;
	union SENINF4_REG_CSI2_DI_EXT_2                       SENINF4_CSI2_DI_EXT_2;
	union SENINF4_REG_CSI2_DI_CTRL_EXT_2                  SENINF4_CSI2_DI_CTRL_EXT_2;
	union SENINF4_REG_WIRE_STATE_DECODE_CPHY3_DBG0        SENINF4_WIRE_STATE_DECODE_CPHY3_DBG0;
	union SENINF4_REG_WIRE_STATE_DECODE_CPHY3_DBG1        SENINF4_WIRE_STATE_DECODE_CPHY3_DBG1;
	unsigned int                                          rsv_3B4C[109];
	union SENINF4_REG_MUX_CTRL                            SENINF4_MUX_CTRL;
	union SENINF4_REG_MUX_INTEN                           SENINF4_MUX_INTEN;
	union SENINF4_REG_MUX_INTSTA                          SENINF4_MUX_INTSTA;
	union SENINF4_REG_MUX_SIZE                            SENINF4_MUX_SIZE;
	union SENINF4_REG_MUX_DEBUG_1                         SENINF4_MUX_DEBUG_1;
	union SENINF4_REG_MUX_DEBUG_2                         SENINF4_MUX_DEBUG_2;
	union SENINF4_REG_MUX_DEBUG_3                         SENINF4_MUX_DEBUG_3;
	union SENINF4_REG_MUX_DEBUG_4                         SENINF4_MUX_DEBUG_4;
	union SENINF4_REG_MUX_DEBUG_5                         SENINF4_MUX_DEBUG_5;
	union SENINF4_REG_MUX_DEBUG_6                         SENINF4_MUX_DEBUG_6;
	union SENINF4_REG_MUX_DEBUG_7                         SENINF4_MUX_DEBUG_7;
	union SENINF4_REG_MUX_SPARE                           SENINF4_MUX_SPARE;
	union SENINF4_REG_MUX_DATA                            SENINF4_MUX_DATA;
	union SENINF4_REG_MUX_DATA_CNT                        SENINF4_MUX_DATA_CNT;
	union SENINF4_REG_MUX_CROP                            SENINF4_MUX_CROP;
	union SENINF4_REG_MUX_CTRL_EXT                        SENINF4_MUX_CTRL_EXT;
	unsigned int                                          rsv_3D40[304];
	union SENINF5_REG_CTRL                                SENINF5_CTRL;
	union SENINF5_REG_CTRL_EXT                            SENINF5_CTRL_EXT;
	union SENINF5_REG_ASYNC_CTRL                          SENINF5_ASYNC_CTRL;
	unsigned int                                          rsv_420C[253];
	union SENINF_REG_TG5_PH_CNT                           SENINF_TG5_PH_CNT;
	union SENINF_REG_TG5_SEN_CK                           SENINF_TG5_SEN_CK;
	union SENINF_REG_TG5_TM_CTL                           SENINF_TG5_TM_CTL;
	union SENINF_REG_TG5_TM_SIZE                          SENINF_TG5_TM_SIZE;
	union SENINF_REG_TG5_TM_CLK                           SENINF_TG5_TM_CLK;
	union SENINF_REG_TG5_TM_STP                           SENINF_TG5_TM_STP;
	unsigned int                                          rsv_4618[131];
	union MIPI_REG_RX_CON24_CSI4                          MIPI_RX_CON24_CSI4;
	union MIPI_REG_RX_CON28_CSI4                          MIPI_RX_CON28_CSI4;
	unsigned int                                          rsv_482C[2];
	union MIPI_REG_RX_CON34_CSI4                          MIPI_RX_CON34_CSI4;
	union MIPI_REG_RX_CON38_CSI4                          MIPI_RX_CON38_CSI4;
	union MIPI_REG_RX_CON3C_CSI4                          MIPI_RX_CON3C_CSI4;
	unsigned int                                          rsv_4840[15];
	union MIPI_REG_RX_CON7C_CSI4                          MIPI_RX_CON7C_CSI4;
	union MIPI_REG_RX_CON80_CSI4                          MIPI_RX_CON80_CSI4;
	union MIPI_REG_RX_CON84_CSI4                          MIPI_RX_CON84_CSI4;
	union MIPI_REG_RX_CON88_CSI4                          MIPI_RX_CON88_CSI4;
	union MIPI_REG_RX_CON8C_CSI4                          MIPI_RX_CON8C_CSI4;
	union MIPI_REG_RX_CON90_CSI4                          MIPI_RX_CON90_CSI4;
	union MIPI_REG_RX_CON94_CSI4                          MIPI_RX_CON94_CSI4;
	union MIPI_REG_RX_CON98_CSI4                          MIPI_RX_CON98_CSI4;
	unsigned int                                          rsv_489C;
	union MIPI_REG_RX_CONA0_CSI4                          MIPI_RX_CONA0_CSI4;
	unsigned int                                          rsv_48A4[3];
	union MIPI_REG_RX_CONB0_CSI4                          MIPI_RX_CONB0_CSI4;
	union MIPI_REG_RX_CONB4_CSI4                          MIPI_RX_CONB4_CSI4;
	union MIPI_REG_RX_CONB8_CSI4                          MIPI_RX_CONB8_CSI4;
	union MIPI_REG_RX_CONBC_CSI4                          MIPI_RX_CONBC_CSI4;
	union MIPI_REG_RX_CONC0_CSI4                          MIPI_RX_CONC0_CSI4;
	union MIPI_REG_RX_CONC4_CSI4                          MIPI_RX_CONC4_CSI4;
	union MIPI_REG_RX_CONC8_CSI4                          MIPI_RX_CONC8_CSI4;
	union MIPI_REG_RX_CONCC_CSI4                          MIPI_RX_CONCC_CSI4;
	union MIPI_REG_RX_COND0_CSI4                          MIPI_RX_COND0_CSI4;
	unsigned int                                          rsv_48D4[75];
	union SENINF5_REG_CSI2_CTL                            SENINF5_CSI2_CTL;
	union SENINF5_REG_CSI2_LNRC_TIMING                    SENINF5_CSI2_LNRC_TIMING;
	union SENINF5_REG_CSI2_LNRD_TIMING                    SENINF5_CSI2_LNRD_TIMING;
	union SENINF5_REG_CSI2_DPCM                           SENINF5_CSI2_DPCM;
	union SENINF5_REG_CSI2_INT_EN                         SENINF5_CSI2_INT_EN;
	union SENINF5_REG_CSI2_INT_STATUS                     SENINF5_CSI2_INT_STATUS;
	union SENINF5_REG_CSI2_DGB_SEL                        SENINF5_CSI2_DGB_SEL;
	union SENINF5_REG_CSI2_DBG_PORT                       SENINF5_CSI2_DBG_PORT;
	union SENINF5_REG_CSI2_SPARE0                         SENINF5_CSI2_SPARE0;
	union SENINF5_REG_CSI2_SPARE1                         SENINF5_CSI2_SPARE1;
	union SENINF5_REG_CSI2_LNRC_FSM                       SENINF5_CSI2_LNRC_FSM;
	union SENINF5_REG_CSI2_LNRD_FSM                       SENINF5_CSI2_LNRD_FSM;
	union SENINF5_REG_CSI2_FRAME_LINE_NUM                 SENINF5_CSI2_FRAME_LINE_NUM;
	union SENINF5_REG_CSI2_GENERIC_SHORT                  SENINF5_CSI2_GENERIC_SHORT;
	union SENINF5_REG_CSI2_HSRX_DBG                       SENINF5_CSI2_HSRX_DBG;
	union SENINF5_REG_CSI2_DI                             SENINF5_CSI2_DI;
	union SENINF5_REG_CSI2_HS_TRAIL                       SENINF5_CSI2_HS_TRAIL;
	union SENINF5_REG_CSI2_DI_CTRL                        SENINF5_CSI2_DI_CTRL;
	unsigned int                                          rsv_4A48;
	union SENINF5_REG_CSI2_DETECT_CON1                    SENINF5_CSI2_DETECT_CON1;
	union SENINF5_REG_CSI2_DETECT_CON2                    SENINF5_CSI2_DETECT_CON2;
	union SENINF5_REG_CSI2_DETECT_CON3                    SENINF5_CSI2_DETECT_CON3;
	union SENINF5_REG_CSI2_RLR0_CON0                      SENINF5_CSI2_RLR0_CON0;
	union SENINF5_REG_CSI2_RLR1_CON0                      SENINF5_CSI2_RLR1_CON0;
	union SENINF5_REG_CSI2_RLR2_CON0                      SENINF5_CSI2_RLR2_CON0;
	union SENINF5_REG_CSI2_RLR_CON0                       SENINF5_CSI2_RLR_CON0;
	union SENINF5_REG_CSI2_MUX_CON                        SENINF5_CSI2_MUX_CON;
	union SENINF5_REG_CSI2_DETECT_DBG0                    SENINF5_CSI2_DETECT_DBG0;
	union SENINF5_REG_CSI2_DETECT_DBG1                    SENINF5_CSI2_DETECT_DBG1;
	union SENINF5_REG_CSI2_RESYNC_MERGE_CTL               SENINF5_CSI2_RESYNC_MERGE_CTL;
	union SENINF5_REG_CSI2_CTRL_TRIO_MUX                  SENINF5_CSI2_CTRL_TRIO_MUX;
	union SENINF5_REG_CSI2_CTRL_TRIO_CON                  SENINF5_CSI2_CTRL_TRIO_CON;
	union SENINF5_REG_FIX_ADDR_CPHY0_DBG                  SENINF5_FIX_ADDR_CPHY0_DBG;
	union SENINF5_REG_FIX_ADDR_CPHY1_DBG                  SENINF5_FIX_ADDR_CPHY1_DBG;
	union SENINF5_REG_FIX_ADDR_CPHY2_DBG                  SENINF5_FIX_ADDR_CPHY2_DBG;
	union SENINF5_REG_FIX_ADDR_DBG                        SENINF5_FIX_ADDR_DBG;
	union SENINF5_REG_WIRE_STATE_DECODE_CPHY0_DBG0        SENINF5_WIRE_STATE_DECODE_CPHY0_DBG0;
	union SENINF5_REG_WIRE_STATE_DECODE_CPHY0_DBG1        SENINF5_WIRE_STATE_DECODE_CPHY0_DBG1;
	union SENINF5_REG_WIRE_STATE_DECODE_CPHY1_DBG0        SENINF5_WIRE_STATE_DECODE_CPHY1_DBG0;
	union SENINF5_REG_WIRE_STATE_DECODE_CPHY1_DBG1        SENINF5_WIRE_STATE_DECODE_CPHY1_DBG1;
	union SENINF5_REG_WIRE_STATE_DECODE_CPHY2_DBG0        SENINF5_WIRE_STATE_DECODE_CPHY2_DBG0;
	union SENINF5_REG_WIRE_STATE_DECODE_CPHY2_DBG1        SENINF5_WIRE_STATE_DECODE_CPHY2_DBG1;
	union SENINF5_REG_SYNC_RESYNC_CTL                     SENINF5_SYNC_RESYNC_CTL;
	union SENINF5_REG_POST_DETECT_CTL                     SENINF5_POST_DETECT_CTL;
	union SENINF5_REG_WIRE_STATE_DECODE_CONFIG            SENINF5_WIRE_STATE_DECODE_CONFIG;
	union SENINF5_REG_CSI2_CPHY_LNRD_FSM                  SENINF5_CSI2_CPHY_LNRD_FSM;
	union SENINF5_REG_FIX_ADDR_CPHY0_DBG0                 SENINF5_FIX_ADDR_CPHY0_DBG0;
	union SENINF5_REG_FIX_ADDR_CPHY0_DBG1                 SENINF5_FIX_ADDR_CPHY0_DBG1;
	union SENINF5_REG_FIX_ADDR_CPHY0_DBG2                 SENINF5_FIX_ADDR_CPHY0_DBG2;
	union SENINF5_REG_FIX_ADDR_CPHY1_DBG0                 SENINF5_FIX_ADDR_CPHY1_DBG0;
	union SENINF5_REG_FIX_ADDR_CPHY1_DBG1                 SENINF5_FIX_ADDR_CPHY1_DBG1;
	union SENINF5_REG_FIX_ADDR_CPHY1_DBG2                 SENINF5_FIX_ADDR_CPHY1_DBG2;
	union SENINF5_REG_FIX_ADDR_CPHY2_DBG0                 SENINF5_FIX_ADDR_CPHY2_DBG0;
	union SENINF5_REG_FIX_ADDR_CPHY2_DBG1                 SENINF5_FIX_ADDR_CPHY2_DBG1;
	union SENINF5_REG_FIX_ADDR_CPHY2_DBG2                 SENINF5_FIX_ADDR_CPHY2_DBG2;
	union SENINF5_REG_FIX_ADDR_DBG0                       SENINF5_FIX_ADDR_DBG0;
	union SENINF5_REG_FIX_ADDR_DBG1                       SENINF5_FIX_ADDR_DBG1;
	union SENINF5_REG_FIX_ADDR_DBG2                       SENINF5_FIX_ADDR_DBG2;
	union SENINF5_REG_CSI2_MODE                           SENINF5_CSI2_MODE;
	unsigned int                                          rsv_4AEC;
	union SENINF5_REG_CSI2_DI_EXT                         SENINF5_CSI2_DI_EXT;
	union SENINF5_REG_CSI2_DI_CTRL_EXT                    SENINF5_CSI2_DI_CTRL_EXT;
	union SENINF5_REG_CSI2_CPHY_LOOPBACK                  SENINF5_CSI2_CPHY_LOOPBACK;
	unsigned int                                          rsv_4AFC;
	union SENINF5_REG_CSI2_PROGSEQ_0                      SENINF5_CSI2_PROGSEQ_0;
	union SENINF5_REG_CSI2_PROGSEQ_1                      SENINF5_CSI2_PROGSEQ_1;
	unsigned int                                          rsv_4B08[2];
	union SENINF5_REG_CSI2_INT_EN_EXT                     SENINF5_CSI2_INT_EN_EXT;
	union SENINF5_REG_CSI2_INT_STATUS_EXT                 SENINF5_CSI2_INT_STATUS_EXT;
	union SENINF5_REG_CSI2_CPHY_FIX_POINT_RST             SENINF5_CSI2_CPHY_FIX_POINT_RST;
	union SENINF5_REG_CSI2_RLR3_CON0                      SENINF5_CSI2_RLR3_CON0;
	union SENINF5_REG_CSI2_DPHY_SYNC                      SENINF5_CSI2_DPHY_SYNC;
	union SENINF5_REG_CSI2_DESKEW_SYNC                    SENINF5_CSI2_DESKEW_SYNC;
	union SENINF5_REG_CSI2_DETECT_DBG2                    SENINF5_CSI2_DETECT_DBG2;
	unsigned int                                          rsv_4B2C;
	union SENINF5_REG_FIX_ADDR_CPHY3_DBG0                 SENINF5_FIX_ADDR_CPHY3_DBG0;
	union SENINF5_REG_FIX_ADDR_CPHY3_DBG1                 SENINF5_FIX_ADDR_CPHY3_DBG1;
	union SENINF5_REG_FIX_ADDR_CPHY3_DBG2                 SENINF5_FIX_ADDR_CPHY3_DBG2;
	union SENINF5_REG_CSI2_DI_EXT_2                       SENINF5_CSI2_DI_EXT_2;
	union SENINF5_REG_CSI2_DI_CTRL_EXT_2                  SENINF5_CSI2_DI_CTRL_EXT_2;
	union SENINF5_REG_WIRE_STATE_DECODE_CPHY3_DBG0        SENINF5_WIRE_STATE_DECODE_CPHY3_DBG0;
	union SENINF5_REG_WIRE_STATE_DECODE_CPHY3_DBG1        SENINF5_WIRE_STATE_DECODE_CPHY3_DBG1;
	unsigned int                                          rsv_4B4C[109];
	union SENINF5_REG_MUX_CTRL                            SENINF5_MUX_CTRL;
	union SENINF5_REG_MUX_INTEN                           SENINF5_MUX_INTEN;
	union SENINF5_REG_MUX_INTSTA                          SENINF5_MUX_INTSTA;
	union SENINF5_REG_MUX_SIZE                            SENINF5_MUX_SIZE;
	union SENINF5_REG_MUX_DEBUG_1                         SENINF5_MUX_DEBUG_1;
	union SENINF5_REG_MUX_DEBUG_2                         SENINF5_MUX_DEBUG_2;
	union SENINF5_REG_MUX_DEBUG_3                         SENINF5_MUX_DEBUG_3;
	union SENINF5_REG_MUX_DEBUG_4                         SENINF5_MUX_DEBUG_4;
	union SENINF5_REG_MUX_DEBUG_5                         SENINF5_MUX_DEBUG_5;
	union SENINF5_REG_MUX_DEBUG_6                         SENINF5_MUX_DEBUG_6;
	union SENINF5_REG_MUX_DEBUG_7                         SENINF5_MUX_DEBUG_7;
	union SENINF5_REG_MUX_SPARE                           SENINF5_MUX_SPARE;
	union SENINF5_REG_MUX_DATA                            SENINF5_MUX_DATA;
	union SENINF5_REG_MUX_DATA_CNT                        SENINF5_MUX_DATA_CNT;
	union SENINF5_REG_MUX_CROP                            SENINF5_MUX_CROP;
	union SENINF5_REG_MUX_CTRL_EXT                        SENINF5_MUX_CTRL_EXT;
	unsigned int                                          rsv_4D40[1008];
	union SENINF6_REG_MUX_CTRL                            SENINF6_MUX_CTRL;
	union SENINF6_REG_MUX_INTEN                           SENINF6_MUX_INTEN;
	union SENINF6_REG_MUX_INTSTA                          SENINF6_MUX_INTSTA;
	union SENINF6_REG_MUX_SIZE                            SENINF6_MUX_SIZE;
	union SENINF6_REG_MUX_DEBUG_1                         SENINF6_MUX_DEBUG_1;
	union SENINF6_REG_MUX_DEBUG_2                         SENINF6_MUX_DEBUG_2;
	union SENINF6_REG_MUX_DEBUG_3                         SENINF6_MUX_DEBUG_3;
	union SENINF6_REG_MUX_DEBUG_4                         SENINF6_MUX_DEBUG_4;
	union SENINF6_REG_MUX_DEBUG_5                         SENINF6_MUX_DEBUG_5;
	union SENINF6_REG_MUX_DEBUG_6                         SENINF6_MUX_DEBUG_6;
	union SENINF6_REG_MUX_DEBUG_7                         SENINF6_MUX_DEBUG_7;
	union SENINF6_REG_MUX_SPARE                           SENINF6_MUX_SPARE;
	union SENINF6_REG_MUX_DATA                            SENINF6_MUX_DATA;
	union SENINF6_REG_MUX_DATA_CNT                        SENINF6_MUX_DATA_CNT;
	union SENINF6_REG_MUX_CROP                            SENINF6_MUX_CROP;
	union SENINF6_REG_MUX_CTRL_EXT                        SENINF6_MUX_CTRL_EXT;
	unsigned int                                          rsv_5D40[1008];
	union SENINF7_REG_MUX_CTRL                            SENINF7_MUX_CTRL;
	union SENINF7_REG_MUX_INTEN                           SENINF7_MUX_INTEN;
	union SENINF7_REG_MUX_INTSTA                          SENINF7_MUX_INTSTA;
	union SENINF7_REG_MUX_SIZE                            SENINF7_MUX_SIZE;
	union SENINF7_REG_MUX_DEBUG_1                         SENINF7_MUX_DEBUG_1;
	union SENINF7_REG_MUX_DEBUG_2                         SENINF7_MUX_DEBUG_2;
	union SENINF7_REG_MUX_DEBUG_3                         SENINF7_MUX_DEBUG_3;
	union SENINF7_REG_MUX_DEBUG_4                         SENINF7_MUX_DEBUG_4;
	union SENINF7_REG_MUX_DEBUG_5                         SENINF7_MUX_DEBUG_5;
	union SENINF7_REG_MUX_DEBUG_6                         SENINF7_MUX_DEBUG_6;
	union SENINF7_REG_MUX_DEBUG_7                         SENINF7_MUX_DEBUG_7;
	union SENINF7_REG_MUX_SPARE                           SENINF7_MUX_SPARE;
	union SENINF7_REG_MUX_DATA                            SENINF7_MUX_DATA;
	union SENINF7_REG_MUX_DATA_CNT                        SENINF7_MUX_DATA_CNT;
	union SENINF7_REG_MUX_CROP                            SENINF7_MUX_CROP;
	union SENINF7_REG_MUX_CTRL_EXT                        SENINF7_MUX_CTRL_EXT;
	unsigned int                                          rsv_6D40[1008];
	union SENINF8_REG_MUX_CTRL                            SENINF8_MUX_CTRL;
	union SENINF8_REG_MUX_INTEN                           SENINF8_MUX_INTEN;
	union SENINF8_REG_MUX_INTSTA                          SENINF8_MUX_INTSTA;
	union SENINF8_REG_MUX_SIZE                            SENINF8_MUX_SIZE;
	union SENINF8_REG_MUX_DEBUG_1                         SENINF8_MUX_DEBUG_1;
	union SENINF8_REG_MUX_DEBUG_2                         SENINF8_MUX_DEBUG_2;
	union SENINF8_REG_MUX_DEBUG_3                         SENINF8_MUX_DEBUG_3;
	union SENINF8_REG_MUX_DEBUG_4                         SENINF8_MUX_DEBUG_4;
	union SENINF8_REG_MUX_DEBUG_5                         SENINF8_MUX_DEBUG_5;
	union SENINF8_REG_MUX_DEBUG_6                         SENINF8_MUX_DEBUG_6;
	union SENINF8_REG_MUX_DEBUG_7                         SENINF8_MUX_DEBUG_7;
	union SENINF8_REG_MUX_SPARE                           SENINF8_MUX_SPARE;
	union SENINF8_REG_MUX_DATA                            SENINF8_MUX_DATA;
	union SENINF8_REG_MUX_DATA_CNT                        SENINF8_MUX_DATA_CNT;
	union SENINF8_REG_MUX_CROP                            SENINF8_MUX_CROP;
	union SENINF8_REG_MUX_CTRL_EXT                        SENINF8_MUX_CTRL_EXT;
	unsigned int                                          rsv_7D40[20];
};


struct seninf_mux_reg_t_base { /* 0x1A040d00..0x1A040d3c */
	union SENINF1_REG_MUX_CTRL                            SENINF1_MUX_CTRL;
	union SENINF1_REG_MUX_INTEN                           SENINF1_MUX_INTEN;
	union SENINF1_REG_MUX_INTSTA                          SENINF1_MUX_INTSTA;
	union SENINF1_REG_MUX_SIZE                            SENINF1_MUX_SIZE;
	union SENINF1_REG_MUX_DEBUG_1                         SENINF1_MUX_DEBUG_1;
	union SENINF1_REG_MUX_DEBUG_2                         SENINF1_MUX_DEBUG_2;
	union SENINF1_REG_MUX_DEBUG_3                         SENINF1_MUX_DEBUG_3;
	union SENINF1_REG_MUX_DEBUG_4                         SENINF1_MUX_DEBUG_4;
	union SENINF1_REG_MUX_DEBUG_5                         SENINF1_MUX_DEBUG_5;
	union SENINF1_REG_MUX_DEBUG_6                         SENINF1_MUX_DEBUG_6;
	union SENINF1_REG_MUX_DEBUG_7                         SENINF1_MUX_DEBUG_7;
	union SENINF1_REG_MUX_SPARE                           SENINF1_MUX_SPARE;
	union SENINF1_REG_MUX_DATA                            SENINF1_MUX_DATA;
	union SENINF1_REG_MUX_DATA_CNT                        SENINF1_MUX_DATA_CNT;
	union SENINF1_REG_MUX_CROP                            SENINF1_MUX_CROP;
	union SENINF1_REG_MUX_CTRL_EXT                        SENINF1_MUX_CTRL_EXT;
};

#endif /* _SENINF_REG_H_ */
