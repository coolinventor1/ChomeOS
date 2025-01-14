/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2024 MediaTek Inc.
 */

#ifndef __MTK_DP_REG_V2_H__
#define __MTK_DP_REG_V2_H__

#ifdef __cplusplus
extern "C" {
#endif

#define DPTX_BASE		0x3EC00000
#define DPTX_PHY_BASE	0x128B0000
#define DP_TX_SECURE_BASE	0x3EC14000

#define DP_INTF_BASE	0x32430000

//DPCD address
#define DPCD_00000		0x00000
#define DPCD_00001		0x00001
#define DPCD_00002		0x00002
#define DPCD_00003		0x00003
#define DPCD_00004		0x00004
#define DPCD_00005		0x00005
#define DPCD_0000A		0x0000A
#define DPCD_0000E		0x0000E
#define DPCD_00020		0x00020
#define DPCD_00021		0x00021
#define DPCD_00030		0x00030
#define DPCD_00060		0x00060
#define DPCD_00080		0x00080
#define DPCD_00090		0x00090
#define DPCD_00100		0x00100
#define DPCD_00101		0x00101
#define DPCD_00102		0x00102
#define DPCD_00103		0x00103
#define DPCD_00104		0x00104
#define DPCD_00105		0x00105
#define DPCD_00106		0x00106
#define DPCD_00107		0x00107
#define DPCD_00111		0x00111
#define DPCD_00112		0x00112
#define DPCD_00113		0x00113
#define DPCD_00114		0x00114
#define DPCD_00115		0x00115
#define DPCD_00116		0x00116
#define DPCD_00117		0x00117
#define DPCD_00118		0x00118
#define DPCD_00120		0x00120
#define DPCD_0015C		0x0015C
#define DPCD_00160		0x00160
#define DPCD_001A0		0x001A0
#define DPCD_001A1		0x001A1
#define DPCD_001C0		0x001C0
#define DPCD_001C1		0x001C1
#define DPCD_001C2		0x001C2
#define DPCD_00200		0x00200
#define DPCD_00201		0x00201
#define DPCD_00202		0x00202
#define DPCD_00203		0x00203
#define DPCD_00204		0x00204
#define DPCD_00205		0x00205
#define DPCD_00206		0x00206
#define DPCD_00210		0x00210
#define DPCD_00218		0x00218
#define DPCD_00219		0x00219
#define DPCD_00220		0x00220
#define DPCD_00230		0x00230
#define DPCD_00248		0x00248
#define DPCD_00250		0x00250
#define DPCD_00260		0x00260
#define DPCD_00261		0x00261
#define DPCD_00270		0x00270
#define DPCD_00271		0x00271
#define DPCD_00280		0x00280
#define DPCD_00281		0x00281
#define DPCD_00282		0x00282
#define DPCD_002C0		0x002C0
#define DPCD_002C1		0x002C1
#define DPCD_00300		0x00300
#define DPCD_00400		0x00400
#define DPCD_00500		0x00500
#define DPCD_00503		0x00503
#define DPCD_00509		0x00509
#define DPCD_0050A		0x0050A
#define DPCD_00600		0x00600
#define DPCD_01000		0x01000
#define DPCD_01200		0x01200
#define DPCD_01400		0x01400
#define DPCD_01600		0x01600
#define DPCD_02002		0x02002
#define DPCD_02003		0x02003
#define DPCD_0200C		0x0200C
#define DPCD_0200D		0x0200D
#define DPCD_0200E		0x0200E
#define DPCD_0200F		0x0200F
#define DPCD_02200		0x02200
#define DPCD_02201		0x02201
#define DPCD_02202		0x02202
#define DPCD_02203		0x02203
#define DPCD_02204		0x02204
#define DPCD_02205		0x02205
#define DPCD_02206		0x02206
#define DPCD_02207		0x02207
#define DPCD_02208		0x02208
#define DPCD_02209		0x02209
#define DPCD_0220A		0x0220A
#define DPCD_0220B		0x0220B
#define DPCD_0220C		0x0220C
#define DPCD_0220D		0x0220D
#define DPCD_0220E		0x0220E
#define DPCD_0220F		0x0220F
#define DPCD_02210		0x02210
#define DPCD_02211		0x02211
#define DPCD_68000		0x68000
#define DPCD_68005		0x68005
#define DPCD_68007		0x68007
#define DPCD_6800C		0x6800C
#define DPCD_68014		0x68014
#define DPCD_68018		0x68018
#define DPCD_6801C		0x6801C
#define DPCD_68020		0x68020
#define DPCD_68024		0x68024
#define DPCD_68028		0x68028
#define DPCD_68029		0x68029
#define DPCD_6802A		0x6802A
#define DPCD_6802C		0x6802C
#define DPCD_6803B		0x6803B
#define DPCD_6921D		0x6921D
#define DPCD_69000		0x69000
#define DPCD_69008		0x69008
#define DPCD_6900B		0x6900B
#define DPCD_69215		0x69215
#define DPCD_6921D		0x6921D
#define DPCD_69220		0x69220
#define DPCD_692A0		0x692A0
#define DPCD_692B0		0x692B0
#define DPCD_692C0		0x692C0
#define DPCD_692E0		0x692E0
#define DPCD_692F0		0x692F0
#define DPCD_692F8		0x692F8
#define DPCD_69318		0x69318
#define DPCD_69328		0x69328
#define DPCD_69330		0x69330
#define DPCD_69332		0x69332
#define DPCD_69335		0x69335
#define DPCD_69345		0x69345
#define DPCD_693E0		0x693E0
#define DPCD_693F0		0x693F0
#define DPCD_693F3		0x693F3
#define DPCD_693F5		0x693F5
#define DPCD_69473		0x69473
#define DPCD_69493		0x69493
#define DPCD_69494		0x69494
#define DPCD_69518		0x69518

#define PHYD_OFFSET             (0x0000)
#define PHYD_ANA_GLB_OFFSET     (0x0000)
#define PHYD_ANA_LAN0_OFFSET    (0x0100)
#define PHYD_ANA_LAN1_OFFSET    (0x0200)
#define PHYD_ANA_LAN2_OFFSET    (0x0300)
#define PHYD_ANA_LAN3_OFFSET    (0x0400)
#define PHYD_ANA_GLB_SPHY3_OFFSET    (0x0600)

#define PHYD_DIG_GLB_OFFSET     (0x1000)
#define PHYD_DIG_LAN0_OFFSET    (0x1100)
#define PHYD_DIG_LAN1_OFFSET    (0x1200)
#define PHYD_DIG_LAN2_OFFSET    (0x1300)
#define PHYD_DIG_LAN3_OFFSET    (0x1400)

#define TOP_OFFSET		(0x2000)
#define ENC0_p0_OFFSET	(0x3000)
#define ENC1_p0_OFFSET	(0x3200)
#define TRANS_OFFSET		(0x3400)
#define AUX_OFFSET		(0x3600)
#define MST_OFFSET		(0x3800)
#define ENC0_p1_OFFSET	(0x3A00)
#define ENC1_p1_OFFSET	(0x3C00)
#define SEC_OFFSET		(0x14000)
#define SEC_1_OFFSET		(0x14100)

#define DP_PHY_GLB_BIAS_GEN_00                                            (0x00)
#define RG_XTP_GLB_ATTACH_LANE_FLDMASK                                    0xf
#define RG_XTP_GLB_ATTACH_LANE_FLDMASK_POS                                0
#define RG_XTP_GLB_ATTACH_LANE_FLDMASK_LEN                                4

#define RG_XTP_GLB_TPLL0_MONCK_SEL_FLDMASK                              0x30
#define RG_XTP_GLB_TPLL0_MONCK_SEL_FLDMASK_POS                          4
#define RG_XTP_GLB_TPLL0_MONCK_SEL_FLDMASK_LEN                          2

#define RG_XTP_GLB_MPX_EN_FLDMASK                                         0x80
#define RG_XTP_GLB_MPX_EN_FLDMASK_POS                                     7
#define RG_XTP_GLB_MPX_EN_FLDMASK_LEN                                     1

#define RG_XTP_GLB_MPX_SEL_FLDMASK                                      0xff00
#define RG_XTP_GLB_MPX_SEL_FLDMASK_POS                                  8
#define RG_XTP_GLB_MPX_SEL_FLDMASK_LEN                                  8

#define RG_XTP_GLB_BIAS_VRT_SEL_FLDMASK                                 0x70000
#define RG_XTP_GLB_BIAS_VRT_SEL_FLDMASK_POS                             16
#define RG_XTP_GLB_BIAS_VRT_SEL_FLDMASK_LEN                             3

#define RG_XTP_GLB_BIAS_MON_EN_FLDMASK                                  0x80000
#define RG_XTP_GLB_BIAS_MON_EN_FLDMASK_POS                              19
#define RG_XTP_GLB_BIAS_MON_EN_FLDMASK_LEN                              1

#define RG_XTP_GLB_LDO_VREF_SEL_FLDMASK                                 0x700000
#define RG_XTP_GLB_LDO_VREF_SEL_FLDMASK_POS                             20
#define RG_XTP_GLB_LDO_VREF_SEL_FLDMASK_LEN                             3

#define RG_XTP_GLB_LDO_VREF_SOURCE_SEL_FLDMASK                          0x800000
#define RG_XTP_GLB_LDO_VREF_SOURCE_SEL_FLDMASK_POS                      23
#define RG_XTP_GLB_LDO_VREF_SOURCE_SEL_FLDMASK_LEN                      1

#define RG_XTP_GLB_BIAS_BGCHP_EN_FLDMASK                                0x1000000
#define RG_XTP_GLB_BIAS_BGCHP_EN_FLDMASK_POS                            24
#define RG_XTP_GLB_BIAS_BGCHP_EN_FLDMASK_LEN                            1

#define RG_XTP_GLB_BIAS_BGCHP_DIV_FLDMASK                               0x6000000
#define RG_XTP_GLB_BIAS_BGCHP_DIV_FLDMASK_POS                           25
#define RG_XTP_GLB_BIAS_BGCHP_DIV_FLDMASK_LEN                           2

#define RG_XTP_GLB_BG_SOURCE_SEL_FLDMASK                                0x8000000
#define RG_XTP_GLB_BG_SOURCE_SEL_FLDMASK_POS                            27
#define RG_XTP_GLB_BG_SOURCE_SEL_FLDMASK_LEN                            1

#define DP_PHY_GLB_BIAS_GEN_01 (0x04)
#define RG_XTP_GLB_CKBG_RESERVE_FLDMASK                                 0xffff
#define RG_XTP_GLB_CKBG_RESERVE_FLDMASK_POS                             0
#define RG_XTP_GLB_CKBG_RESERVE_FLDMASK_LEN                             16

#define DP_PHY_GLB_DPAUX_TX                                               (0x08)
#define RG_XTP_GLB_CKDET_VTH_FLDMASK                                      0x3
#define RG_XTP_GLB_CKDET_VTH_FLDMASK_POS                                  0
#define RG_XTP_GLB_CKDET_VTH_FLDMASK_LEN                                  2

#define RG_XTP_GLB_CKDET_BPS_FLDMASK                                    0x4
#define RG_XTP_GLB_CKDET_BPS_FLDMASK_POS                                2
#define RG_XTP_GLB_CKDET_BPS_FLDMASK_LEN                                1

#define RG_CKM_CKTX_AMP_FLDMASK                                         0x78
#define RG_CKM_CKTX_AMP_FLDMASK_POS                                     3
#define RG_CKM_CKTX_AMP_FLDMASK_LEN                                     4

#define RG_CKM_CKTX_OFFSET_FLDMASK                                      0x180
#define RG_CKM_CKTX_OFFSET_FLDMASK_POS                                  7
#define RG_CKM_CKTX_OFFSET_FLDMASK_LEN                                  2

#define RG_CKM_CKTX_SLEW_FLDMASK                                        0x1e00
#define RG_CKM_CKTX_SLEW_FLDMASK_POS                                    9
#define RG_CKM_CKTX_SLEW_FLDMASK_LEN                                    4

#define RG_CKM_PT0_CKTX_R50_EN_FLDMASK                                  0x2000
#define RG_CKM_PT0_CKTX_R50_EN_FLDMASK_POS                              13
#define RG_CKM_PT0_CKTX_R50_EN_FLDMASK_LEN                              1

#define DP_PHY_GLB_DPAUX_RX (0x0C)
#define RG_CKM_DPAUX_RX_CKDET_EN_FLDMASK                                0x1
#define RG_CKM_DPAUX_RX_CKDET_EN_FLDMASK_POS                            0
#define RG_CKM_DPAUX_RX_CKDET_EN_FLDMASK_LEN                            1

#define RG_CKM_DPAUX_RX_SCHIMTT_EN_FLDMASK                              0x2
#define RG_CKM_DPAUX_RX_SCHIMTT_EN_FLDMASK_POS                          1
#define RG_CKM_DPAUX_RX_SCHIMTT_EN_FLDMASK_LEN                          1

#define RG_CKM_DPAUX_RX_CKDIV_SEL_FLDMASK                               0xc
#define RG_CKM_DPAUX_RX_CKDIV_SEL_FLDMASK_POS                           2
#define RG_CKM_DPAUX_RX_CKDIV_SEL_FLDMASK_LEN                           2

#define RG_CKM_DPAUX_RX_VTH_FLDMASK                                     0x70
#define RG_CKM_DPAUX_RX_VTH_FLDMASK_POS                                 4
#define RG_CKM_DPAUX_RX_VTH_FLDMASK_LEN                                 3

#define RG_DPAUX_RX_RESERVE0_FLDMASK                                      0xf00
#define RG_DPAUX_RX_RESERVE0_FLDMASK_POS                                  8
#define RG_DPAUX_RX_RESERVE0_FLDMASK_LEN                                  4

#define DP_PHY_GLB_TPLL0_D2A (0x10)
#define RG_XTP_GLB_TPLL0_TCL_EN_FLDMASK                                 0x1
#define RG_XTP_GLB_TPLL0_TCL_EN_FLDMASK_POS                             0
#define RG_XTP_GLB_TPLL0_TCL_EN_FLDMASK_LEN                             1

#define RG_XTP_GLB_TPLL0_PFD_OFFSET_FLDMASK                             0xc
#define RG_XTP_GLB_TPLL0_PFD_OFFSET_FLDMASK_POS                         2
#define RG_XTP_GLB_TPLL0_PFD_OFFSET_FLDMASK_LEN                         2

#define RG_XTP_GLB_TPLL0_LVR_SEL_FLDMASK                                0x30
#define RG_XTP_GLB_TPLL0_LVR_SEL_FLDMASK_POS                            4
#define RG_XTP_GLB_TPLL0_LVR_SEL_FLDMASK_LEN                            2

#define RG_XTP_GLB_TPLL0_PCW_CHG_FLDMASK                                0x40
#define RG_XTP_GLB_TPLL0_PCW_CHG_FLDMASK_POS                            6
#define RG_XTP_GLB_TPLL0_PCW_CHG_FLDMASK_LEN                            1

#define RG_XTP_GLB_TPLL0_HR_EN_FLDMASK                                  0x80
#define RG_XTP_GLB_TPLL0_HR_EN_FLDMASK_POS                              7
#define RG_XTP_GLB_TPLL0_HR_EN_FLDMASK_LEN                              1

#define RG_XTP_GLB_TPLL0_MONREF_EN_FLDMASK                              0x200
#define RG_XTP_GLB_TPLL0_MONREF_EN_FLDMASK_POS                          9
#define RG_XTP_GLB_TPLL0_MONREF_EN_FLDMASK_LEN                          1

#define RG_XTP_GLB_TPLL0_MONCK_EN_FLDMASK                               0x400
#define RG_XTP_GLB_TPLL0_MONCK_EN_FLDMASK_POS                           10
#define RG_XTP_GLB_TPLL0_MONCK_EN_FLDMASK_LEN                           1

#define RG_XTP_GLB_TPLL0_MONVC_EN_FLDMASK                               0x800
#define RG_XTP_GLB_TPLL0_MONVC_EN_FLDMASK_POS                           11
#define RG_XTP_GLB_TPLL0_MONVC_EN_FLDMASK_LEN                           1

#define RG_XTP_GLB_TPLL0_RSEL_TCL_FLDMASK                               0x7000
#define RG_XTP_GLB_TPLL0_RSEL_TCL_FLDMASK_POS                           12
#define RG_XTP_GLB_TPLL0_RSEL_TCL_FLDMASK_LEN                           3

#define RG_XTP_GLB_TPLL0_BP2_FLDMASK                                    0x8000
#define RG_XTP_GLB_TPLL0_BP2_FLDMASK_POS                                15
#define RG_XTP_GLB_TPLL0_BP2_FLDMASK_LEN                                1

#define RG_XTP_GLB_TPLL0_FRA_EN_FLDMASK                                 0x10000
#define RG_XTP_GLB_TPLL0_FRA_EN_FLDMASK_POS                             16
#define RG_XTP_GLB_TPLL0_FRA_EN_FLDMASK_LEN                             1

#define DP_PHY_GLB_TPLL0_D2D (0x14)
#define RG_XTP_GLB_TPLL0_LOAD_FLDMASK                                   0x1
#define RG_XTP_GLB_TPLL0_LOAD_FLDMASK_POS                               0
#define RG_XTP_GLB_TPLL0_LOAD_FLDMASK_LEN                               1

#define RG_XTP_GLB_TPLL0_KFC_FLDMASK                                    0xc
#define RG_XTP_GLB_TPLL0_KFC_FLDMASK_POS                                2
#define RG_XTP_GLB_TPLL0_KFC_FLDMASK_LEN                                2

#define RG_XTP_GLB_TPLL0_RST_DLY_FLDMASK                                0x30
#define RG_XTP_GLB_TPLL0_RST_DLY_FLDMASK_POS                            4
#define RG_XTP_GLB_TPLL0_RST_DLY_FLDMASK_LEN                            2

#define RG_XTP_GLB_TPLL0_DEBUG_SEL_FLDMASK                              0x40
#define RG_XTP_GLB_TPLL0_DEBUG_SEL_FLDMASK_POS                          6
#define RG_XTP_GLB_TPLL0_DEBUG_SEL_FLDMASK_LEN                          1

#define RG_XTP_GLB_TPLL0_SSC_DIR_FLDMASK                                0x300
#define RG_XTP_GLB_TPLL0_SSC_DIR_FLDMASK_POS                            8
#define RG_XTP_GLB_TPLL0_SSC_DIR_FLDMASK_LEN                            2

#define DP_PHY_GLB_TPLL0_RSV (0x18)
#define RG_XTP_GLB_TPLL0_RESERVE_FLDMASK                                0xff
#define RG_XTP_GLB_TPLL0_RESERVE_FLDMASK_POS                            0
#define RG_XTP_GLB_TPLL0_RESERVE_FLDMASK_LEN                            8

#define DP_PHY_GLB_SYSPLL_D2A                                             (0x1C)
#define RG_XTP_GLB_SPLL_TCL_EN_FLDMASK                                    0x1
#define RG_XTP_GLB_SPLL_TCL_EN_FLDMASK_POS                                0
#define RG_XTP_GLB_SPLL_TCL_EN_FLDMASK_LEN                                1

#define RG_XTP_GLB_SPLL_PFD_OFFSET_FLDMASK                                0xc
#define RG_XTP_GLB_SPLL_PFD_OFFSET_FLDMASK_POS                            2
#define RG_XTP_GLB_SPLL_PFD_OFFSET_FLDMASK_LEN                            2

#define RG_XTP_GLB_SPLL_LVR_SEL_FLDMASK                                   0x30
#define RG_XTP_GLB_SPLL_LVR_SEL_FLDMASK_POS                               4
#define RG_XTP_GLB_SPLL_LVR_SEL_FLDMASK_LEN                               2

#define RG_XTP_GLB_SPLL_PCW_CHG_FLDMASK                                   0x40
#define RG_XTP_GLB_SPLL_PCW_CHG_FLDMASK_POS                               6
#define RG_XTP_GLB_SPLL_PCW_CHG_FLDMASK_LEN                               1

#define RG_XTP_GLB_SPLL_HR_EN_FLDMASK                                     0x80
#define RG_XTP_GLB_SPLL_HR_EN_FLDMASK_POS                                 7
#define RG_XTP_GLB_SPLL_HR_EN_FLDMASK_LEN                                 1

#define RG_XTP_GLB_SPLL_MONREF_EN_FLDMASK                                 0x200
#define RG_XTP_GLB_SPLL_MONREF_EN_FLDMASK_POS                             9
#define RG_XTP_GLB_SPLL_MONREF_EN_FLDMASK_LEN                             1

#define RG_XTP_GLB_SPLL_MONCK_EN_FLDMASK                                  0x400
#define RG_XTP_GLB_SPLL_MONCK_EN_FLDMASK_POS                              10
#define RG_XTP_GLB_SPLL_MONCK_EN_FLDMASK_LEN                              1

#define RG_XTP_GLB_SPLL_MONVC_EN_FLDMASK                                0x800
#define RG_XTP_GLB_SPLL_MONVC_EN_FLDMASK_POS                            11
#define RG_XTP_GLB_SPLL_MONVC_EN_FLDMASK_LEN                            1

#define RG_XTP_GLB_SPLL_RSEL_TCL_FLDMASK                                0x7000
#define RG_XTP_GLB_SPLL_RSEL_TCL_FLDMASK_POS                            12
#define RG_XTP_GLB_SPLL_RSEL_TCL_FLDMASK_LEN                            3

#define RG_XTP_GLB_SPLL_BP2_FLDMASK                                     0x8000
#define RG_XTP_GLB_SPLL_BP2_FLDMASK_POS                                 15
#define RG_XTP_GLB_SPLL_BP2_FLDMASK_LEN                                 1

#define RG_XTP_GLB_SPLL_FRA_EN_FLDMASK                                  0x10000
#define RG_XTP_GLB_SPLL_FRA_EN_FLDMASK_POS                              16
#define RG_XTP_GLB_SPLL_FRA_EN_FLDMASK_LEN                              1

#define DP_PHY_GLB_SYSPLL_D2D                                             (0x20)
#define RG_XTP_GLB_SPLL_LOAD_FLDMASK                                      0x1
#define RG_XTP_GLB_SPLL_LOAD_FLDMASK_POS                                  0
#define RG_XTP_GLB_SPLL_LOAD_FLDMASK_LEN                                  1

#define RG_XTP_GLB_SPLL_KFC_FLDMASK                                       0x6
#define RG_XTP_GLB_SPLL_KFC_FLDMASK_POS                                   1
#define RG_XTP_GLB_SPLL_KFC_FLDMASK_LEN                                   2

#define RG_XTP_GLB_SPLL_RST_DLY_FLDMASK                                   0x18
#define RG_XTP_GLB_SPLL_RST_DLY_FLDMASK_POS                               3
#define RG_XTP_GLB_SPLL_RST_DLY_FLDMASK_LEN                               2

#define RG_XTP_GLB_SPLL_DEBUG_SEL_FLDMASK                                 0x20
#define RG_XTP_GLB_SPLL_DEBUG_SEL_FLDMASK_POS                             5
#define RG_XTP_GLB_SPLL_DEBUG_SEL_FLDMASK_LEN                             1

#define RG_XTP_GLB_SPLL_SSC_DIR_FLDMASK                                   0x180
#define RG_XTP_GLB_SPLL_SSC_DIR_FLDMASK_POS                               7
#define RG_XTP_GLB_SPLL_SSC_DIR_FLDMASK_LEN                               2

#define RG_XTP_GLB_SPLL_SSC_PRD_FLDMASK                                   0xffff0000
#define RG_XTP_GLB_SPLL_SSC_PRD_FLDMASK_POS                               16
#define RG_XTP_GLB_SPLL_SSC_PRD_FLDMASK_LEN                               16

#define DP_PHY_GLB_SYSPLL_RSV                                             (0x24)
#define RG_XTP_GLB_SPLL_RESERVE_FLDMASK                                   0xffff
#define RG_XTP_GLB_SPLL_RESERVE_FLDMASK_POS                               0
#define RG_XTP_GLB_SPLL_RESERVE_FLDMASK_LEN                               16

#define DP_PHY_GLB_FORCE_CTRL_00                                          (0x30)
#define DA_XTP_GLB_CLK_SEL_FORCE_EN_FLDMASK                               0x1
#define DA_XTP_GLB_CLK_SEL_FORCE_EN_FLDMASK_POS                           0
#define DA_XTP_GLB_CLK_SEL_FORCE_EN_FLDMASK_LEN                           1

#define DA_XTP_GLB_CLK_SEL_FORCE_VAL_FLDMASK                            0x30
#define DA_XTP_GLB_CLK_SEL_FORCE_VAL_FLDMASK_POS                        4
#define DA_XTP_GLB_CLK_SEL_FORCE_VAL_FLDMASK_LEN                        2

#define DP_PHY_GLB_FORCE_CTRL_01 (0x34)
#define DA_XTP_GLB_MTCMOS_EN_FORCE_EN_FLDMASK                           0x1
#define DA_XTP_GLB_MTCMOS_EN_FORCE_EN_FLDMASK_POS                       0
#define DA_XTP_GLB_MTCMOS_EN_FORCE_EN_FLDMASK_LEN                       1

#define DA_XTP_GLB_MTCMOS_EN_FORCE_VAL_FLDMASK                          0x2
#define DA_XTP_GLB_MTCMOS_EN_FORCE_VAL_FLDMASK_POS                      1
#define DA_XTP_GLB_MTCMOS_EN_FORCE_VAL_FLDMASK_LEN                      1

#define DA_XTP_GLB_AVD10_ON_FORCE_EN_FLDMASK                              0x4
#define DA_XTP_GLB_AVD10_ON_FORCE_EN_FLDMASK_POS                          2
#define DA_XTP_GLB_AVD10_ON_FORCE_EN_FLDMASK_LEN                          1

#define DA_XTP_GLB_AVD10_ON_FORCE_VAL_FLDMASK                             0x8
#define DA_XTP_GLB_AVD10_ON_FORCE_VAL_FLDMASK_POS                         3
#define DA_XTP_GLB_AVD10_ON_FORCE_VAL_FLDMASK_LEN                         1

#define DA_CKM_BIAS_EN_FORCE_EN_FLDMASK                                   0x10
#define DA_CKM_BIAS_EN_FORCE_EN_FLDMASK_POS                               4
#define DA_CKM_BIAS_EN_FORCE_EN_FLDMASK_LEN                               1

#define DA_CKM_BIAS_EN_FORCE_VAL_FLDMASK                                  0x20
#define DA_CKM_BIAS_EN_FORCE_VAL_FLDMASK_POS                              5
#define DA_CKM_BIAS_EN_FORCE_VAL_FLDMASK_LEN                              1

#define DA_CKM_BIAS_LPF_EN_FORCE_EN_FLDMASK                               0x40
#define DA_CKM_BIAS_LPF_EN_FORCE_EN_FLDMASK_POS                           6
#define DA_CKM_BIAS_LPF_EN_FORCE_EN_FLDMASK_LEN                           1

#define DA_CKM_BIAS_LPF_EN_FORCE_VAL_FLDMASK                              0x80
#define DA_CKM_BIAS_LPF_EN_FORCE_VAL_FLDMASK_POS                          7
#define DA_CKM_BIAS_LPF_EN_FORCE_VAL_FLDMASK_LEN                          1

#define DA_CKM_XTAL_CK_FORCE_EN_FLDMASK                                   0x100
#define DA_CKM_XTAL_CK_FORCE_EN_FLDMASK_POS                               8
#define DA_CKM_XTAL_CK_FORCE_EN_FLDMASK_LEN                               1

#define DA_CKM_XTAL_CK_FORCE_VAL_FLDMASK                                  0x200
#define DA_CKM_XTAL_CK_FORCE_VAL_FLDMASK_POS                              9
#define DA_CKM_XTAL_CK_FORCE_VAL_FLDMASK_LEN                              1

#define DA_CKM_CKTX_EN_FORCE_EN_FLDMASK                                 0x400
#define DA_CKM_CKTX_EN_FORCE_EN_FLDMASK_POS                             10
#define DA_CKM_CKTX_EN_FORCE_EN_FLDMASK_LEN                             1

#define DA_CKM_CKTX_EN_FORCE_VAL_FLDMASK                                0x800
#define DA_CKM_CKTX_EN_FORCE_VAL_FLDMASK_POS                            11
#define DA_CKM_CKTX_EN_FORCE_VAL_FLDMASK_LEN                            1

#define DA_CKM_INTCKTX_EN_FORCE_EN_FLDMASK                                0x1000
#define DA_CKM_INTCKTX_EN_FORCE_EN_FLDMASK_POS                            12
#define DA_CKM_INTCKTX_EN_FORCE_EN_FLDMASK_LEN                            1

#define DA_CKM_INTCKTX_EN_FORCE_VAL_FLDMASK                               0x2000
#define DA_CKM_INTCKTX_EN_FORCE_VAL_FLDMASK_POS                           13
#define DA_CKM_INTCKTX_EN_FORCE_VAL_FLDMASK_LEN                           1

#define DA_XTP_GLB_CKDET_EN_FORCE_EN_FLDMASK                              0x4000
#define DA_XTP_GLB_CKDET_EN_FORCE_EN_FLDMASK_POS                          14
#define DA_XTP_GLB_CKDET_EN_FORCE_EN_FLDMASK_LEN                          1

#define DA_XTP_GLB_CKDET_EN_FORCE_VAL_FLDMASK                             0x8000
#define DA_XTP_GLB_CKDET_EN_FORCE_VAL_FLDMASK_POS                         15
#define DA_XTP_GLB_CKDET_EN_FORCE_VAL_FLDMASK_LEN                         1

#define DP_PHY_GLB_FORCE_CTRL_02 (0x38)
#define DA_CKM_DPAUX_TX_EN_FORCE_EN_FLDMASK                             0x1
#define DA_CKM_DPAUX_TX_EN_FORCE_EN_FLDMASK_POS                         0
#define DA_CKM_DPAUX_TX_EN_FORCE_EN_FLDMASK_LEN                         1

#define DA_CKM_DPAUX_TX_EN_FORCE_VAL_FLDMASK                            0x2
#define DA_CKM_DPAUX_TX_EN_FORCE_VAL_FLDMASK_POS                        1
#define DA_CKM_DPAUX_TX_EN_FORCE_VAL_FLDMASK_LEN                        1

#define DA_CKM_DPAUX_TX_DATA_EN_FORCE_EN_FLDMASK                        0x4
#define DA_CKM_DPAUX_TX_DATA_EN_FORCE_EN_FLDMASK_POS                    2
#define DA_CKM_DPAUX_TX_DATA_EN_FORCE_EN_FLDMASK_LEN                    1

#define DA_CKM_DPAUX_TX_DATA_EN_FORCE_VAL_FLDMASK                       0x8
#define DA_CKM_DPAUX_TX_DATA_EN_FORCE_VAL_FLDMASK_POS                   3
#define DA_CKM_DPAUX_TX_DATA_EN_FORCE_VAL_FLDMASK_LEN                   1

#define DA_CKM_DPAUX_TX_CK_FORCE_EN_FLDMASK                             0x10
#define DA_CKM_DPAUX_TX_CK_FORCE_EN_FLDMASK_POS                         4
#define DA_CKM_DPAUX_TX_CK_FORCE_EN_FLDMASK_LEN                         1

#define DA_CKM_DPAUX_TX_CK_FORCE_VAL_FLDMASK                            0x20
#define DA_CKM_DPAUX_TX_CK_FORCE_VAL_FLDMASK_POS                        5
#define DA_CKM_DPAUX_TX_CK_FORCE_VAL_FLDMASK_LEN                        1

#define DA_CKM_DPAUX_TX_DATA_FORCE_EN_FLDMASK                           0x40
#define DA_CKM_DPAUX_TX_DATA_FORCE_EN_FLDMASK_POS                       6
#define DA_CKM_DPAUX_TX_DATA_FORCE_EN_FLDMASK_LEN                       1

#define DA_CKM_DPAUX_TX_DATA_FORCE_VAL_FLDMASK                          0x80
#define DA_CKM_DPAUX_TX_DATA_FORCE_VAL_FLDMASK_POS                      7
#define DA_CKM_DPAUX_TX_DATA_FORCE_VAL_FLDMASK_LEN                      1

#define DA_CKM_DPAUX_RX_EN_FORCE_EN_FLDMASK                             0x100
#define DA_CKM_DPAUX_RX_EN_FORCE_EN_FLDMASK_POS                         8
#define DA_CKM_DPAUX_RX_EN_FORCE_EN_FLDMASK_LEN                         1

#define DA_CKM_DPAUX_RX_EN_FORCE_VAL_FLDMASK                            0x200
#define DA_CKM_DPAUX_RX_EN_FORCE_VAL_FLDMASK_POS                        9
#define DA_CKM_DPAUX_RX_EN_FORCE_VAL_FLDMASK_LEN                        1

#define DA_CKM_DPAUX_RX_CAL_EN_FORCE_EN_FLDMASK                         0x400
#define DA_CKM_DPAUX_RX_CAL_EN_FORCE_EN_FLDMASK_POS                     10
#define DA_CKM_DPAUX_RX_CAL_EN_FORCE_EN_FLDMASK_LEN                     1

#define DA_CKM_DPAUX_RX_CAL_EN_FORCE_VAL_FLDMASK                        0x800
#define DA_CKM_DPAUX_RX_CAL_EN_FORCE_VAL_FLDMASK_POS                    11
#define DA_CKM_DPAUX_RX_CAL_EN_FORCE_VAL_FLDMASK_LEN                    1

#define DA_CKM_DPAUX_RX_OS_FORCE_EN_FLDMASK                             0x1000
#define DA_CKM_DPAUX_RX_OS_FORCE_EN_FLDMASK_POS                         12
#define DA_CKM_DPAUX_RX_OS_FORCE_EN_FLDMASK_LEN                         1

#define DA_CKM_DPAUX_RX_OS_FORCE_VAL_FLDMASK                            0x1e000
#define DA_CKM_DPAUX_RX_OS_FORCE_VAL_FLDMASK_POS                        13
#define DA_CKM_DPAUX_RX_OS_FORCE_VAL_FLDMASK_LEN                        4

#define DP_PHY_GLB_FORCE_CTRL_03 (0x3C)
#define DA_XTP_GLB_TPLL0_PWR_ON_FORCE_EN_FLDMASK                        0x1
#define DA_XTP_GLB_TPLL0_PWR_ON_FORCE_EN_FLDMASK_POS                    0
#define DA_XTP_GLB_TPLL0_PWR_ON_FORCE_EN_FLDMASK_LEN                    1

#define DA_XTP_GLB_TPLL0_PWR_ON_FORCE_VAL_FLDMASK                       0x2
#define DA_XTP_GLB_TPLL0_PWR_ON_FORCE_VAL_FLDMASK_POS                   1
#define DA_XTP_GLB_TPLL0_PWR_ON_FORCE_VAL_FLDMASK_LEN                   1

#define DA_XTP_GLB_TPLL0_ISO_EN_FORCE_EN_FLDMASK                        0x4
#define DA_XTP_GLB_TPLL0_ISO_EN_FORCE_EN_FLDMASK_POS                    2
#define DA_XTP_GLB_TPLL0_ISO_EN_FORCE_EN_FLDMASK_LEN                    1

#define DA_XTP_GLB_TPLL0_ISO_EN_FORCE_VAL_FLDMASK                       0x8
#define DA_XTP_GLB_TPLL0_ISO_EN_FORCE_VAL_FLDMASK_POS                   3
#define DA_XTP_GLB_TPLL0_ISO_EN_FORCE_VAL_FLDMASK_LEN                   1

#define DA_XTP_GLB_TPLL0_EN_FORCE_EN_FLDMASK                            0x10
#define DA_XTP_GLB_TPLL0_EN_FORCE_EN_FLDMASK_POS                        4
#define DA_XTP_GLB_TPLL0_EN_FORCE_EN_FLDMASK_LEN                        1

#define DA_XTP_GLB_TPLL0_EN_FORCE_VAL_FLDMASK                           0x20
#define DA_XTP_GLB_TPLL0_EN_FORCE_VAL_FLDMASK_POS                       5
#define DA_XTP_GLB_TPLL0_EN_FORCE_VAL_FLDMASK_LEN                       1

#define DA_XTP_GLB_TPLL0_PFD_OFFSET_EN_FORCE_EN_FLDMASK                 0x40
#define DA_XTP_GLB_TPLL0_PFD_OFFSET_EN_FORCE_EN_FLDMASK_POS             6
#define DA_XTP_GLB_TPLL0_PFD_OFFSET_EN_FORCE_EN_FLDMASK_LEN             1

#define DA_XTP_GLB_TPLL0_PFD_OFFSET_EN_FORCE_VAL_FLDMASK                0x80
#define DA_XTP_GLB_TPLL0_PFD_OFFSET_EN_FORCE_VAL_FLDMASK_POS            7
#define DA_XTP_GLB_TPLL0_PFD_OFFSET_EN_FORCE_VAL_FLDMASK_LEN            1

#define DA_XTP_GLB_TPLL0_HIKVCO_FORCE_EN_FLDMASK                        0x100
#define DA_XTP_GLB_TPLL0_HIKVCO_FORCE_EN_FLDMASK_POS                    8
#define DA_XTP_GLB_TPLL0_HIKVCO_FORCE_EN_FLDMASK_LEN                    1

#define DA_XTP_GLB_TPLL0_HIKVCO_FORCE_VAL_FLDMASK                       0x200
#define DA_XTP_GLB_TPLL0_HIKVCO_FORCE_VAL_FLDMASK_POS                   9
#define DA_XTP_GLB_TPLL0_HIKVCO_FORCE_VAL_FLDMASK_LEN                   1

#define DA_XTP_GLB_TPLL0_IC_FORCE_EN_FLDMASK                            0x2000
#define DA_XTP_GLB_TPLL0_IC_FORCE_EN_FLDMASK_POS                        13
#define DA_XTP_GLB_TPLL0_IC_FORCE_EN_FLDMASK_LEN                        1

#define DA_XTP_GLB_TPLL0_IC_FORCE_VAL_FLDMASK                           0x7c000
#define DA_XTP_GLB_TPLL0_IC_FORCE_VAL_FLDMASK_POS                       14
#define DA_XTP_GLB_TPLL0_IC_FORCE_VAL_FLDMASK_LEN                       5

#define DA_XTP_GLB_TPLL0_BR_FORCE_EN_FLDMASK                            0x80000
#define DA_XTP_GLB_TPLL0_BR_FORCE_EN_FLDMASK_POS                        19
#define DA_XTP_GLB_TPLL0_BR_FORCE_EN_FLDMASK_LEN                        1

#define DA_XTP_GLB_TPLL0_BR_FORCE_VAL_FLDMASK                           0x1f00000
#define DA_XTP_GLB_TPLL0_BR_FORCE_VAL_FLDMASK_POS                       20
#define DA_XTP_GLB_TPLL0_BR_FORCE_VAL_FLDMASK_LEN                       5

#define DA_XTP_GLB_TPLL0_IR_FORCE_EN_FLDMASK                            0x2000000
#define DA_XTP_GLB_TPLL0_IR_FORCE_EN_FLDMASK_POS                        25
#define DA_XTP_GLB_TPLL0_IR_FORCE_EN_FLDMASK_LEN                        1

#define DA_XTP_GLB_TPLL0_IR_FORCE_VAL_FLDMASK                           0x7c000000
#define DA_XTP_GLB_TPLL0_IR_FORCE_VAL_FLDMASK_POS                       26
#define DA_XTP_GLB_TPLL0_IR_FORCE_VAL_FLDMASK_LEN                       5

#define DP_PHY_GLB_FORCE_CTRL_04 (0x40)
#define DA_XTP_GLB_TPLL0_BP_FORCE_EN_FLDMASK                            0x1
#define DA_XTP_GLB_TPLL0_BP_FORCE_EN_FLDMASK_POS                        0
#define DA_XTP_GLB_TPLL0_BP_FORCE_EN_FLDMASK_LEN                        1

#define DA_XTP_GLB_TPLL0_BP_FORCE_VAL_FLDMASK                           0xf8
#define DA_XTP_GLB_TPLL0_BP_FORCE_VAL_FLDMASK_POS                       3
#define DA_XTP_GLB_TPLL0_BP_FORCE_VAL_FLDMASK_LEN                       5

#define DA_XTP_GLB_TPLL0_BAND_FORCE_EN_FLDMASK                          0x100
#define DA_XTP_GLB_TPLL0_BAND_FORCE_EN_FLDMASK_POS                      8
#define DA_XTP_GLB_TPLL0_BAND_FORCE_EN_FLDMASK_LEN                      1

#define DA_XTP_GLB_TPLL0_BAND_FORCE_VAL_FLDMASK                         0x7fe00
#define DA_XTP_GLB_TPLL0_BAND_FORCE_VAL_FLDMASK_POS                     9
#define DA_XTP_GLB_TPLL0_BAND_FORCE_VAL_FLDMASK_LEN                     10

#define DP_PHY_GLB_FORCE_CTRL_05 (0x44)
#define DA_XTP_GLB_TPLL0_FBKDIV_FORCE_EN_FLDMASK                        0x1
#define DA_XTP_GLB_TPLL0_FBKDIV_FORCE_EN_FLDMASK_POS                    0
#define DA_XTP_GLB_TPLL0_FBKDIV_FORCE_EN_FLDMASK_LEN                    1

#define DA_XTP_GLB_TPLL0_FBKDIV_32_FORCE_VAL_FLDMASK                    0x2
#define DA_XTP_GLB_TPLL0_FBKDIV_32_FORCE_VAL_FLDMASK_POS                1
#define DA_XTP_GLB_TPLL0_FBKDIV_32_FORCE_VAL_FLDMASK_LEN                1

#define DA_XTP_GLB_TPLL0_IBAND_FIX_EN_FORCE_EN_FLDMASK                  0x4
#define DA_XTP_GLB_TPLL0_IBAND_FIX_EN_FORCE_EN_FLDMASK_POS              2
#define DA_XTP_GLB_TPLL0_IBAND_FIX_EN_FORCE_EN_FLDMASK_LEN              1

#define DA_XTP_GLB_TPLL0_IBAND_FIX_EN_FORCE_VAL_FLDMASK                 0x8
#define DA_XTP_GLB_TPLL0_IBAND_FIX_EN_FORCE_VAL_FLDMASK_POS             3
#define DA_XTP_GLB_TPLL0_IBAND_FIX_EN_FORCE_VAL_FLDMASK_LEN             1

#define DA_XTP_GLB_TPLL0_BC_FORCE_EN_FLDMASK                            0x400
#define DA_XTP_GLB_TPLL0_BC_FORCE_EN_FLDMASK_POS                        10
#define DA_XTP_GLB_TPLL0_BC_FORCE_EN_FLDMASK_LEN                        1

#define DA_XTP_GLB_TPLL0_BC_FORCE_VAL_FLDMASK                           0x1f800
#define DA_XTP_GLB_TPLL0_BC_FORCE_VAL_FLDMASK_POS                       11
#define DA_XTP_GLB_TPLL0_BC_FORCE_VAL_FLDMASK_LEN                       6

#define DP_PHY_GLB_FORCE_CTRL_06 (0x48)
#define DA_XTP_GLB_TPLL0_FBKDIV_FORCE_VAL_FLDMASK                       0xffffffff
#define DA_XTP_GLB_TPLL0_FBKDIV_FORCE_VAL_FLDMASK_POS                   0
#define DA_XTP_GLB_TPLL0_FBKDIV_FORCE_VAL_FLDMASK_LEN                   32

#define DP_PHY_GLB_FORCE_CTRL_07 (0x4C)
#define DA_XTP_GLB_TPLL0_PREDIV_FORCE_EN_FLDMASK                        0x1
#define DA_XTP_GLB_TPLL0_PREDIV_FORCE_EN_FLDMASK_POS                    0
#define DA_XTP_GLB_TPLL0_PREDIV_FORCE_EN_FLDMASK_LEN                    1

#define DA_XTP_GLB_TPLL0_PREDIV_FORCE_VAL_FLDMASK                       0x6
#define DA_XTP_GLB_TPLL0_PREDIV_FORCE_VAL_FLDMASK_POS                   1
#define DA_XTP_GLB_TPLL0_PREDIV_FORCE_VAL_FLDMASK_LEN                   2

#define DA_XTP_GLB_TPLL0_KBAND_PREDIV_FORCE_EN_FLDMASK                  0x8
#define DA_XTP_GLB_TPLL0_KBAND_PREDIV_FORCE_EN_FLDMASK_POS              3
#define DA_XTP_GLB_TPLL0_KBAND_PREDIV_FORCE_EN_FLDMASK_LEN              1

#define DA_XTP_GLB_TPLL0_KBAND_PREDIV_FORCE_VAL_FLDMASK                 0x30
#define DA_XTP_GLB_TPLL0_KBAND_PREDIV_FORCE_VAL_FLDMASK_POS             4
#define DA_XTP_GLB_TPLL0_KBAND_PREDIV_FORCE_VAL_FLDMASK_LEN             2

#define DA_XTP_GLB_TPLL0_SSC_EN_FORCE_EN_FLDMASK                        0x40
#define DA_XTP_GLB_TPLL0_SSC_EN_FORCE_EN_FLDMASK_POS                    6
#define DA_XTP_GLB_TPLL0_SSC_EN_FORCE_EN_FLDMASK_LEN                    1

#define DA_XTP_GLB_TPLL0_SSC_EN_FORCE_VAL_FLDMASK                       0x80
#define DA_XTP_GLB_TPLL0_SSC_EN_FORCE_VAL_FLDMASK_POS                   7
#define DA_XTP_GLB_TPLL0_SSC_EN_FORCE_VAL_FLDMASK_LEN                   1

#define DP_PHY_GLB_FORCE_CTRL_09                                          (0x54)
#define DA_XTP_GLB_SPLL_PWR_ON_FORCE_EN_FLDMASK                           0x1
#define DA_XTP_GLB_SPLL_PWR_ON_FORCE_EN_FLDMASK_POS                       0
#define DA_XTP_GLB_SPLL_PWR_ON_FORCE_EN_FLDMASK_LEN                       1

#define DA_XTP_GLB_SPLL_PWR_ON_FORCE_VAL_FLDMASK                          0x2
#define DA_XTP_GLB_SPLL_PWR_ON_FORCE_VAL_FLDMASK_POS                      1
#define DA_XTP_GLB_SPLL_PWR_ON_FORCE_VAL_FLDMASK_LEN                      1

#define DA_XTP_GLB_SPLL_ISO_EN_FORCE_EN_FLDMASK                           0x4
#define DA_XTP_GLB_SPLL_ISO_EN_FORCE_EN_FLDMASK_POS                       2
#define DA_XTP_GLB_SPLL_ISO_EN_FORCE_EN_FLDMASK_LEN                       1

#define DA_XTP_GLB_SPLL_ISO_EN_FORCE_VAL_FLDMASK                          0x8
#define DA_XTP_GLB_SPLL_ISO_EN_FORCE_VAL_FLDMASK_POS                      3
#define DA_XTP_GLB_SPLL_ISO_EN_FORCE_VAL_FLDMASK_LEN                      1

#define DA_XTP_GLB_SPLL_EN_FORCE_EN_FLDMASK                               0x10
#define DA_XTP_GLB_SPLL_EN_FORCE_EN_FLDMASK_POS                           4
#define DA_XTP_GLB_SPLL_EN_FORCE_EN_FLDMASK_LEN                           1

#define DA_XTP_GLB_SPLL_EN_FORCE_VAL_FLDMASK                              0x20
#define DA_XTP_GLB_SPLL_EN_FORCE_VAL_FLDMASK_POS                          5
#define DA_XTP_GLB_SPLL_EN_FORCE_VAL_FLDMASK_LEN                          1

#define DA_XTP_GLB_SPLL_PFD_OFFSET_EN_FORCE_EN_FLDMASK                    0x40
#define DA_XTP_GLB_SPLL_PFD_OFFSET_EN_FORCE_EN_FLDMASK_POS                6
#define DA_XTP_GLB_SPLL_PFD_OFFSET_EN_FORCE_EN_FLDMASK_LEN                1

#define DA_XTP_GLB_SPLL_PFD_OFFSET_EN_FORCE_VAL_FLDMASK                   0x80
#define DA_XTP_GLB_SPLL_PFD_OFFSET_EN_FORCE_VAL_FLDMASK_POS               7
#define DA_XTP_GLB_SPLL_PFD_OFFSET_EN_FORCE_VAL_FLDMASK_LEN               1

#define DA_XTP_GLB_SPLL_HIKVCO_FORCE_EN_FLDMASK                           0x100
#define DA_XTP_GLB_SPLL_HIKVCO_FORCE_EN_FLDMASK_POS                       8
#define DA_XTP_GLB_SPLL_HIKVCO_FORCE_EN_FLDMASK_LEN                       1

#define DA_XTP_GLB_SPLL_HIKVCO_FORCE_VAL_FLDMASK                          0x200
#define DA_XTP_GLB_SPLL_HIKVCO_FORCE_VAL_FLDMASK_POS                      9
#define DA_XTP_GLB_SPLL_HIKVCO_FORCE_VAL_FLDMASK_LEN                      1

#define DA_XTP_GLB_SPLL_BC_FORCE_EN_FLDMASK                             0x400
#define DA_XTP_GLB_SPLL_BC_FORCE_EN_FLDMASK_POS                         10
#define DA_XTP_GLB_SPLL_BC_FORCE_EN_FLDMASK_LEN                         1

#define DA_XTP_GLB_SPLL_BC_FORCE_VAL_FLDMASK                            0x1800
#define DA_XTP_GLB_SPLL_BC_FORCE_VAL_FLDMASK_POS                        11
#define DA_XTP_GLB_SPLL_BC_FORCE_VAL_FLDMASK_LEN                        2

#define DA_XTP_GLB_SPLL_IC_FORCE_EN_FLDMASK                             0x2000
#define DA_XTP_GLB_SPLL_IC_FORCE_EN_FLDMASK_POS                         13
#define DA_XTP_GLB_SPLL_IC_FORCE_EN_FLDMASK_LEN                         1

#define DA_XTP_GLB_SPLL_IC_FORCE_VAL_FLDMASK                            0x7c000
#define DA_XTP_GLB_SPLL_IC_FORCE_VAL_FLDMASK_POS                        14
#define DA_XTP_GLB_SPLL_IC_FORCE_VAL_FLDMASK_LEN                        5

#define DA_XTP_GLB_SPLL_BR_FORCE_EN_FLDMASK                             0x80000
#define DA_XTP_GLB_SPLL_BR_FORCE_EN_FLDMASK_POS                         19
#define DA_XTP_GLB_SPLL_BR_FORCE_EN_FLDMASK_LEN                         1

#define DA_XTP_GLB_SPLL_BR_FORCE_VAL_FLDMASK                            0x700000
#define DA_XTP_GLB_SPLL_BR_FORCE_VAL_FLDMASK_POS                        20
#define DA_XTP_GLB_SPLL_BR_FORCE_VAL_FLDMASK_LEN                        3

#define DA_XTP_GLB_SPLL_IR_FORCE_EN_FLDMASK                             0x800000
#define DA_XTP_GLB_SPLL_IR_FORCE_EN_FLDMASK_POS                         23
#define DA_XTP_GLB_SPLL_IR_FORCE_EN_FLDMASK_LEN                         1

#define DA_XTP_GLB_SPLL_IR_FORCE_VAL_FLDMASK                            0x1f000000
#define DA_XTP_GLB_SPLL_IR_FORCE_VAL_FLDMASK_POS                        24
#define DA_XTP_GLB_SPLL_IR_FORCE_VAL_FLDMASK_LEN                        5

#define DP_PHY_GLB_FORCE_CTRL_10 (0x58)
#define DA_XTP_GLB_SPLL_BP_FORCE_EN_FLDMASK                             0x1
#define DA_XTP_GLB_SPLL_BP_FORCE_EN_FLDMASK_POS                         0
#define DA_XTP_GLB_SPLL_BP_FORCE_EN_FLDMASK_LEN                         1

#define DA_XTP_GLB_SPLL_BP_FORCE_VAL_FLDMASK                            0xf0
#define DA_XTP_GLB_SPLL_BP_FORCE_VAL_FLDMASK_POS                        4
#define DA_XTP_GLB_SPLL_BP_FORCE_VAL_FLDMASK_LEN                        4

#define DA_XTP_GLB_SPLL_BAND_FORCE_EN_FLDMASK                           0x100
#define DA_XTP_GLB_SPLL_BAND_FORCE_EN_FLDMASK_POS                       8
#define DA_XTP_GLB_SPLL_BAND_FORCE_EN_FLDMASK_LEN                       1

#define DA_XTP_GLB_SPLL_BAND_FORCE_VAL_FLDMASK                          0x7fe00
#define DA_XTP_GLB_SPLL_BAND_FORCE_VAL_FLDMASK_POS                      9
#define DA_XTP_GLB_SPLL_BAND_FORCE_VAL_FLDMASK_LEN                      10

#define DA_XTP_GLB_SPLL_FBKSEL_FORCE_EN_FLDMASK                         0x80000
#define DA_XTP_GLB_SPLL_FBKSEL_FORCE_EN_FLDMASK_POS                     19
#define DA_XTP_GLB_SPLL_FBKSEL_FORCE_EN_FLDMASK_LEN                     1

#define DA_XTP_GLB_SPLL_FBKSEL_FORCE_VAL_FLDMASK                        0x100000
#define DA_XTP_GLB_SPLL_FBKSEL_FORCE_VAL_FLDMASK_POS                    20
#define DA_XTP_GLB_SPLL_FBKSEL_FORCE_VAL_FLDMASK_LEN                    1

#define DP_PHY_GLB_FORCE_CTRL_11 (0x5C)
#define DA_XTP_GLB_SPLL_FBKDIV_FORCE_EN_FLDMASK                           0x1
#define DA_XTP_GLB_SPLL_FBKDIV_FORCE_EN_FLDMASK_POS                       0
#define DA_XTP_GLB_SPLL_FBKDIV_FORCE_EN_FLDMASK_LEN                       1

#define DA_XTP_GLB_SPLL_FBKDIV_32_FORCE_VAL_FLDMASK                       0x2
#define DA_XTP_GLB_SPLL_FBKDIV_32_FORCE_VAL_FLDMASK_POS                   1
#define DA_XTP_GLB_SPLL_FBKDIV_32_FORCE_VAL_FLDMASK_LEN                   1

#define DA_XTP_GLB_SPLL_IBAND_FIX_EN_FORCE_EN_FLDMASK                     0x4
#define DA_XTP_GLB_SPLL_IBAND_FIX_EN_FORCE_EN_FLDMASK_POS                 2
#define DA_XTP_GLB_SPLL_IBAND_FIX_EN_FORCE_EN_FLDMASK_LEN                 1

#define DA_XTP_GLB_SPLL_IBAND_FIX_EN_FORCE_VAL_FLDMASK                    0x8
#define DA_XTP_GLB_SPLL_IBAND_FIX_EN_FORCE_VAL_FLDMASK_POS                3
#define DA_XTP_GLB_SPLL_IBAND_FIX_EN_FORCE_VAL_FLDMASK_LEN                1

#define DP_PHY_GLB_FORCE_CTRL_12                                          (0x60)
#define DA_XTP_GLB_SPLL_FBKDIV_FORCE_VAL_FLDMASK                          0xffffffff
#define DA_XTP_GLB_SPLL_FBKDIV_FORCE_VAL_FLDMASK_POS                      0
#define DA_XTP_GLB_SPLL_FBKDIV_FORCE_VAL_FLDMASK_LEN                      32

#define DP_PHY_GLB_FORCE_CTRL_13                                          (0x64)
#define DA_XTP_GLB_SPLL_PREDIV_FORCE_EN_FLDMASK                           0x1
#define DA_XTP_GLB_SPLL_PREDIV_FORCE_EN_FLDMASK_POS                       0
#define DA_XTP_GLB_SPLL_PREDIV_FORCE_EN_FLDMASK_LEN                       1

#define DA_XTP_GLB_SPLL_PREDIV_FORCE_VAL_FLDMASK                          0x6
#define DA_XTP_GLB_SPLL_PREDIV_FORCE_VAL_FLDMASK_POS                      1
#define DA_XTP_GLB_SPLL_PREDIV_FORCE_VAL_FLDMASK_LEN                      2

#define DA_XTP_GLB_SPLL_KBAND_PREDIV_FORCE_EN_FLDMASK                     0x8
#define DA_XTP_GLB_SPLL_KBAND_PREDIV_FORCE_EN_FLDMASK_POS                 3
#define DA_XTP_GLB_SPLL_KBAND_PREDIV_FORCE_EN_FLDMASK_LEN                 1

#define DA_XTP_GLB_SPLL_KBAND_PREDIV_FORCE_VAL_FLDMASK                    0x30
#define DA_XTP_GLB_SPLL_KBAND_PREDIV_FORCE_VAL_FLDMASK_POS                4
#define DA_XTP_GLB_SPLL_KBAND_PREDIV_FORCE_VAL_FLDMASK_LEN                2

#define DA_XTP_GLB_SPLL_SSC_EN_FORCE_EN_FLDMASK                           0x40
#define DA_XTP_GLB_SPLL_SSC_EN_FORCE_EN_FLDMASK_POS                       6
#define DA_XTP_GLB_SPLL_SSC_EN_FORCE_EN_FLDMASK_LEN                       1

#define DA_XTP_GLB_SPLL_SSC_EN_FORCE_VAL_FLDMASK                          0x80
#define DA_XTP_GLB_SPLL_SSC_EN_FORCE_VAL_FLDMASK_POS                      7
#define DA_XTP_GLB_SPLL_SSC_EN_FORCE_VAL_FLDMASK_LEN                      1

#define DA_XTP_GLB_SPLL_SSC_DELTA1_FORCE_EN_FLDMASK                       0x100
#define DA_XTP_GLB_SPLL_SSC_DELTA1_FORCE_EN_FLDMASK_POS                   8
#define DA_XTP_GLB_SPLL_SSC_DELTA1_FORCE_EN_FLDMASK_LEN                   1

#define DA_XTP_GLB_SPLL_SSC_DELTA1_FORCE_VAL_FLDMASK                      0xffff0000
#define DA_XTP_GLB_SPLL_SSC_DELTA1_FORCE_VAL_FLDMASK_POS                  16
#define DA_XTP_GLB_SPLL_SSC_DELTA1_FORCE_VAL_FLDMASK_LEN                  16

#define DP_PHY_GLB_FORCE_CTRL_14                                          (0x68)
#define DA_XTP_GLB_SPLL_SSC_DELTA_FORCE_EN_FLDMASK                        0x1
#define DA_XTP_GLB_SPLL_SSC_DELTA_FORCE_EN_FLDMASK_POS                    0
#define DA_XTP_GLB_SPLL_SSC_DELTA_FORCE_EN_FLDMASK_LEN                    1

#define DA_XTP_GLB_SPLL_SSC_DELTA_FORCE_VAL_FLDMASK                       0xffff0000
#define DA_XTP_GLB_SPLL_SSC_DELTA_FORCE_VAL_FLDMASK_POS                   16
#define DA_XTP_GLB_SPLL_SSC_DELTA_FORCE_VAL_FLDMASK_LEN                   16

#define DP_PHY_GLB_FORCE_CTRL_15                                          (0x6C)
#define DA_XTP_GLB_SPLL_POSTDIV_EN_FORCE_EN_FLDMASK                       0x1
#define DA_XTP_GLB_SPLL_POSTDIV_EN_FORCE_EN_FLDMASK_POS                   0
#define DA_XTP_GLB_SPLL_POSTDIV_EN_FORCE_EN_FLDMASK_LEN                   1

#define DA_XTP_GLB_SPLL_POSTDIV_EN_FORCE_VAL_FLDMASK                      0x2
#define DA_XTP_GLB_SPLL_POSTDIV_EN_FORCE_VAL_FLDMASK_POS                  1
#define DA_XTP_GLB_SPLL_POSTDIV_EN_FORCE_VAL_FLDMASK_LEN                  1

#define DA_XTP_GLB_MODE_FORCE_EN_FLDMASK                                0x4
#define DA_XTP_GLB_MODE_FORCE_EN_FLDMASK_POS                            2
#define DA_XTP_GLB_MODE_FORCE_EN_FLDMASK_LEN                            1

#define DA_XTP_GLB_MODE_FORCE_VAL_FLDMASK                               0x38
#define DA_XTP_GLB_MODE_FORCE_VAL_FLDMASK_POS                           3
#define DA_XTP_GLB_MODE_FORCE_VAL_FLDMASK_LEN                           3

#define DA_XTP_GLB_SPEED_FORCE_EN_FLDMASK                               0x40
#define DA_XTP_GLB_SPEED_FORCE_EN_FLDMASK_POS                           6
#define DA_XTP_GLB_SPEED_FORCE_EN_FLDMASK_LEN                           1

#define DA_XTP_GLB_SPEED_FORCE_VAL_FLDMASK                              0x380
#define DA_XTP_GLB_SPEED_FORCE_VAL_FLDMASK_POS                          7
#define DA_XTP_GLB_SPEED_FORCE_VAL_FLDMASK_LEN                          3

#define DA_XTP_GLB_SSC_INFO_SEL_FORCE_EN_FLDMASK                        0x400
#define DA_XTP_GLB_SSC_INFO_SEL_FORCE_EN_FLDMASK_POS                    10
#define DA_XTP_GLB_SSC_INFO_SEL_FORCE_EN_FLDMASK_LEN                    1

#define DA_XTP_GLB_SSC_INFO_SEL_FORCE_VAL_FLDMASK                       0x800
#define DA_XTP_GLB_SSC_INFO_SEL_FORCE_VAL_FLDMASK_POS                   11
#define DA_XTP_GLB_SSC_INFO_SEL_FORCE_VAL_FLDMASK_LEN                   1

#define DA_XTP_GLB_TX_DATA_EN_A_FORCE_EN_FLDMASK                        0x1000
#define DA_XTP_GLB_TX_DATA_EN_A_FORCE_EN_FLDMASK_POS                    12
#define DA_XTP_GLB_TX_DATA_EN_A_FORCE_EN_FLDMASK_LEN                    1

#define DA_XTP_GLB_TX_DATA_EN_A_FORCE_VAL_FLDMASK                       0x2000
#define DA_XTP_GLB_TX_DATA_EN_A_FORCE_VAL_FLDMASK_POS                   13
#define DA_XTP_GLB_TX_DATA_EN_A_FORCE_VAL_FLDMASK_LEN                   1

#define DA_XTP_GLB_TX_DATA_EN_C_FORCE_EN_FLDMASK                        0x4000
#define DA_XTP_GLB_TX_DATA_EN_C_FORCE_EN_FLDMASK_POS                    14
#define DA_XTP_GLB_TX_DATA_EN_C_FORCE_EN_FLDMASK_LEN                    1

#define DA_XTP_GLB_TX_DATA_EN_C_FORCE_VAL_FLDMASK                       0x8000
#define DA_XTP_GLB_TX_DATA_EN_C_FORCE_VAL_FLDMASK_POS                   15
#define DA_XTP_GLB_TX_DATA_EN_C_FORCE_VAL_FLDMASK_LEN                   1

#define DP_PHY_GLB_EFUSE (0x88)
#define RG_XTP_GLB_BIAS_INTR_CTRL_FLDMASK                               0x3f
#define RG_XTP_GLB_BIAS_INTR_CTRL_FLDMASK_POS                           0
#define RG_XTP_GLB_BIAS_INTR_CTRL_FLDMASK_LEN                           6

#define RG_CKM_CKTX_IMPSEL_FLDMASK                                      0x3c0
#define RG_CKM_CKTX_IMPSEL_FLDMASK_POS                                  6
#define RG_CKM_CKTX_IMPSEL_FLDMASK_LEN                                  4

#define RG_XTP_LN0_TX_IMPSEL_PMOS_FLDMASK                               0x7c00
#define RG_XTP_LN0_TX_IMPSEL_PMOS_FLDMASK_POS                           10
#define RG_XTP_LN0_TX_IMPSEL_PMOS_FLDMASK_LEN                           5

#define RG_XTP_LN0_TX_IMPSEL_NMOS_FLDMASK                               0xf8000
#define RG_XTP_LN0_TX_IMPSEL_NMOS_FLDMASK_POS                           15
#define RG_XTP_LN0_TX_IMPSEL_NMOS_FLDMASK_LEN                           5

#define RG_XTP_LN1_TX_IMPSEL_PMOS_FLDMASK                               0x1f00000
#define RG_XTP_LN1_TX_IMPSEL_PMOS_FLDMASK_POS                           20
#define RG_XTP_LN1_TX_IMPSEL_PMOS_FLDMASK_LEN                           5

#define RG_XTP_LN1_TX_IMPSEL_NMOS_FLDMASK                               0x3e000000
#define RG_XTP_LN1_TX_IMPSEL_NMOS_FLDMASK_POS                           25
#define RG_XTP_LN1_TX_IMPSEL_NMOS_FLDMASK_LEN                           5

#define DP_PHY_GLB_EFUSE_01 (0x8C)
#define RG_XTP_LN2_TX_IMPSEL_PMOS_FLDMASK                               0x1f
#define RG_XTP_LN2_TX_IMPSEL_PMOS_FLDMASK_POS                           0
#define RG_XTP_LN2_TX_IMPSEL_PMOS_FLDMASK_LEN                           5

#define RG_XTP_LN2_TX_IMPSEL_NMOS_FLDMASK                               0x1f00
#define RG_XTP_LN2_TX_IMPSEL_NMOS_FLDMASK_POS                           8
#define RG_XTP_LN2_TX_IMPSEL_NMOS_FLDMASK_LEN                           5

#define RG_XTP_LN3_TX_IMPSEL_PMOS_FLDMASK                               0x1f0000
#define RG_XTP_LN3_TX_IMPSEL_PMOS_FLDMASK_POS                           16
#define RG_XTP_LN3_TX_IMPSEL_PMOS_FLDMASK_LEN                           5

#define RG_XTP_LN3_TX_IMPSEL_NMOS_FLDMASK                               0x1f000000
#define RG_XTP_LN3_TX_IMPSEL_NMOS_FLDMASK_POS                           24
#define RG_XTP_LN3_TX_IMPSEL_NMOS_FLDMASK_LEN                           5

#define DP_PHY_TX_RXDET_HZ_SETTING (0x90)
#define RG_XTP_LN0_TX_RXDET_HZ_FLDMASK                                  0x1
#define RG_XTP_LN0_TX_RXDET_HZ_FLDMASK_POS                              0
#define RG_XTP_LN0_TX_RXDET_HZ_FLDMASK_LEN                              1

#define RG_XTP_LN1_TX_RXDET_HZ_FLDMASK                                  0x2
#define RG_XTP_LN1_TX_RXDET_HZ_FLDMASK_POS                              1
#define RG_XTP_LN1_TX_RXDET_HZ_FLDMASK_LEN                              1

#define RG_XTP_LN2_TX_RXDET_HZ_FLDMASK                                  0x4
#define RG_XTP_LN2_TX_RXDET_HZ_FLDMASK_POS                              2
#define RG_XTP_LN2_TX_RXDET_HZ_FLDMASK_LEN                              1

#define RG_XTP_LN3_TX_RXDET_HZ_FLDMASK                                  0x8
#define RG_XTP_LN3_TX_RXDET_HZ_FLDMASK_POS                              3
#define RG_XTP_LN3_TX_RXDET_HZ_FLDMASK_LEN                              1

/*-----------------------------------------------------*/
#define DP_PHY_LANE_TOP                                                   (0x00)
#define RG_XTP_LN_LPBK_T2R_EN_FLDMASK                                     0x1
#define RG_XTP_LN_LPBK_T2R_EN_FLDMASK_POS                                 0
#define RG_XTP_LN_LPBK_T2R_EN_FLDMASK_LEN                                 1

#define RG_XTP_LN_LPBK_R2T_EN_FLDMASK                                     0x2
#define RG_XTP_LN_LPBK_R2T_EN_FLDMASK_POS                                 1
#define RG_XTP_LN_LPBK_R2T_EN_FLDMASK_LEN                                 1

#define RG_XTP_LN_LNMPX_SEL_FLDMASK                                       0xfc
#define RG_XTP_LN_LNMPX_SEL_FLDMASK_POS                                   2
#define RG_XTP_LN_LNMPX_SEL_FLDMASK_LEN                                   6

#define RG_XTP_LN_MONCK_SEL_FLDMASK                                       0xf00
#define RG_XTP_LN_MONCK_SEL_FLDMASK_POS                                   8
#define RG_XTP_LN_MONCK_SEL_FLDMASK_LEN                                   4

#define RG_XTP_LN_TX_READ_SEL_FLDMASK                                   0x3000
#define RG_XTP_LN_TX_READ_SEL_FLDMASK_POS                               12
#define RG_XTP_LN_TX_READ_SEL_FLDMASK_LEN                               2

#define RG_XTP_LN_TX_TFIFO_PRB_OUT_EN_FLDMASK                           0x4000
#define RG_XTP_LN_TX_TFIFO_PRB_OUT_EN_FLDMASK_POS                       14
#define RG_XTP_LN_TX_TFIFO_PRB_OUT_EN_FLDMASK_LEN                       1

#define DP_PHY_LANE_TX_0 (0x04)
#define RG_XTP_LN_TX_RESERVE_FLDMASK                                    0xffff
#define RG_XTP_LN_TX_RESERVE_FLDMASK_POS                                0
#define RG_XTP_LN_TX_RESERVE_FLDMASK_LEN                                16

#define RG_XTP_LN_TX500MCK_INV_FLDMASK                                  0x10000
#define RG_XTP_LN_TX500MCK_INV_FLDMASK_POS                              16
#define RG_XTP_LN_TX500MCK_INV_FLDMASK_LEN                              1

#define RG_XTP_LN_TX_INTRCAL_EN_FLDMASK                                 0x20000
#define RG_XTP_LN_TX_INTRCAL_EN_FLDMASK_POS                             17
#define RG_XTP_LN_TX_INTRCAL_EN_FLDMASK_LEN                             1

#define RG_XTP_LN_TX_IMPCAL_EN_FLDMASK                                  0x40000
#define RG_XTP_LN_TX_IMPCAL_EN_FLDMASK_POS                              18
#define RG_XTP_LN_TX_IMPCAL_EN_FLDMASK_LEN                              1

#define RG_XTP_LN_TX_RSWN_IMPSEL_FLDMASK                                0x380000
#define RG_XTP_LN_TX_RSWN_IMPSEL_FLDMASK_POS                            19
#define RG_XTP_LN_TX_RSWN_IMPSEL_FLDMASK_LEN                            3

#define DP_PHY_LANE_TX_1 (0x08)
#define RG_XTP_LN_TX_CMDRV_PD_FLDMASK                                   0x1
#define RG_XTP_LN_TX_CMDRV_PD_FLDMASK_POS                               0
#define RG_XTP_LN_TX_CMDRV_PD_FLDMASK_LEN                               1

#define RG_XTP_LN_TX_CMDRV_C0SEL_FLDMASK                                0xe
#define RG_XTP_LN_TX_CMDRV_C0SEL_FLDMASK_POS                            1
#define RG_XTP_LN_TX_CMDRV_C0SEL_FLDMASK_LEN                            3

#define RG_XTP_LN_TX_RXDET_VTH_FLDMASK                                  0x30
#define RG_XTP_LN_TX_RXDET_VTH_FLDMASK_POS                              4
#define RG_XTP_LN_TX_RXDET_VTH_FLDMASK_LEN                              2

#define RG_XTP_LN_TX_MONCK_EN_FLDMASK                                   0x40
#define RG_XTP_LN_TX_MONCK_EN_FLDMASK_POS                               6
#define RG_XTP_LN_TX_MONCK_EN_FLDMASK_LEN                               1

#define RG_XTP_LN_TX_DEGLITCH_EN_FLDMASK                                0x100
#define RG_XTP_LN_TX_DEGLITCH_EN_FLDMASK_POS                            8
#define RG_XTP_LN_TX_DEGLITCH_EN_FLDMASK_LEN                            1

#define DP_PHY_LANE_TX_2                                                  (0x0C)
#define RG_XTP_LN_TX_T2R_EN_FLDMASK                                       0x1
#define RG_XTP_LN_TX_T2R_EN_FLDMASK_POS                                   0
#define RG_XTP_LN_TX_T2R_EN_FLDMASK_LEN                                   1

#define RG_XTP_LN_BISTRX_CKPH_SEL_FLDMASK                                 0x6
#define RG_XTP_LN_BISTRX_CKPH_SEL_FLDMASK_POS                             1
#define RG_XTP_LN_BISTRX_CKPH_SEL_FLDMASK_LEN                             2

#define RG_XTP_LN_BISTRX_PWD_FLDMASK                                      0x8
#define RG_XTP_LN_BISTRX_PWD_FLDMASK_POS                                  3
#define RG_XTP_LN_BISTRX_PWD_FLDMASK_LEN                                  1

#define RG_XTP_LN_BISTRX_MON_EN_FLDMASK                                   0x10
#define RG_XTP_LN_BISTRX_MON_EN_FLDMASK_POS                               4
#define RG_XTP_LN_BISTRX_MON_EN_FLDMASK_LEN                               1

#define RG_XTP_LN_BISTRX_PS_I_FLDMASK                                     0xff00
#define RG_XTP_LN_BISTRX_PS_I_FLDMASK_POS                                 8
#define RG_XTP_LN_BISTRX_PS_I_FLDMASK_LEN                                 8

#define DP_PHY_LANE_FORCE_CTRL_00 (0x60)
#define DA_XTP_LN_TX_ACJTAG_EN_FORCE_EN_FLDMASK                         0x1
#define DA_XTP_LN_TX_ACJTAG_EN_FORCE_EN_FLDMASK_POS                     0
#define DA_XTP_LN_TX_ACJTAG_EN_FORCE_EN_FLDMASK_LEN                     1

#define DA_XTP_LN_TX_ACJTAG_EN_FORCE_VAL_FLDMASK                        0x2
#define DA_XTP_LN_TX_ACJTAG_EN_FORCE_VAL_FLDMASK_POS                    1
#define DA_XTP_LN_TX_ACJTAG_EN_FORCE_VAL_FLDMASK_LEN                    1

#define DA_XTP_LN_TX_ACJTAG_DATA_FORCE_EN_FLDMASK                       0x4
#define DA_XTP_LN_TX_ACJTAG_DATA_FORCE_EN_FLDMASK_POS                   2
#define DA_XTP_LN_TX_ACJTAG_DATA_FORCE_EN_FLDMASK_LEN                   1

#define DA_XTP_LN_TX_ACJTAG_DATA_FORCE_VAL_FLDMASK                      0x8
#define DA_XTP_LN_TX_ACJTAG_DATA_FORCE_VAL_FLDMASK_POS                  3
#define DA_XTP_LN_TX_ACJTAG_DATA_FORCE_VAL_FLDMASK_LEN                  1

#define DA_XTP_LN_TX_RXDET_EN_FORCE_EN_FLDMASK                          0x10
#define DA_XTP_LN_TX_RXDET_EN_FORCE_EN_FLDMASK_POS                      4
#define DA_XTP_LN_TX_RXDET_EN_FORCE_EN_FLDMASK_LEN                      1

#define DA_XTP_LN_TX_RXDET_EN_FORCE_VAL_FLDMASK                         0x20
#define DA_XTP_LN_TX_RXDET_EN_FORCE_VAL_FLDMASK_POS                     5
#define DA_XTP_LN_TX_RXDET_EN_FORCE_VAL_FLDMASK_LEN                     1

#define DA_XTP_LN_TX_CMKP_EN_FORCE_EN_FLDMASK                           0x40
#define DA_XTP_LN_TX_CMKP_EN_FORCE_EN_FLDMASK_POS                       6
#define DA_XTP_LN_TX_CMKP_EN_FORCE_EN_FLDMASK_LEN                       1

#define DA_XTP_LN_TX_CMKP_EN_FORCE_VAL_FLDMASK                          0x80
#define DA_XTP_LN_TX_CMKP_EN_FORCE_VAL_FLDMASK_POS                      7
#define DA_XTP_LN_TX_CMKP_EN_FORCE_VAL_FLDMASK_LEN                      1

#define DA_XTP_LN_TX_BIAS_EN_FORCE_EN_FLDMASK                           0x100
#define DA_XTP_LN_TX_BIAS_EN_FORCE_EN_FLDMASK_POS                       8
#define DA_XTP_LN_TX_BIAS_EN_FORCE_EN_FLDMASK_LEN                       1

#define DA_XTP_LN_TX_BIAS_EN_FORCE_VAL_FLDMASK                          0x200
#define DA_XTP_LN_TX_BIAS_EN_FORCE_VAL_FLDMASK_POS                      9
#define DA_XTP_LN_TX_BIAS_EN_FORCE_VAL_FLDMASK_LEN                      1

#define DA_XTP_LN_TX_DRV_EN_FORCE_EN_FLDMASK                            0x400
#define DA_XTP_LN_TX_DRV_EN_FORCE_EN_FLDMASK_POS                        10
#define DA_XTP_LN_TX_DRV_EN_FORCE_EN_FLDMASK_LEN                        1

#define DA_XTP_LN_TX_DRV_EN_FORCE_VAL_FLDMASK                           0x800
#define DA_XTP_LN_TX_DRV_EN_FORCE_VAL_FLDMASK_POS                       11
#define DA_XTP_LN_TX_DRV_EN_FORCE_VAL_FLDMASK_LEN                       1

#define DA_XTP_LN_TX_SER_EN_FORCE_EN_FLDMASK                            0x1000
#define DA_XTP_LN_TX_SER_EN_FORCE_EN_FLDMASK_POS                        12
#define DA_XTP_LN_TX_SER_EN_FORCE_EN_FLDMASK_LEN                        1

#define DA_XTP_LN_TX_SER_EN_FORCE_VAL_FLDMASK                           0x2000
#define DA_XTP_LN_TX_SER_EN_FORCE_VAL_FLDMASK_POS                       13
#define DA_XTP_LN_TX_SER_EN_FORCE_VAL_FLDMASK_LEN                       1

#define DA_XTP_LN_TX_LFPS_EN_FORCE_EN_FLDMASK                           0x4000
#define DA_XTP_LN_TX_LFPS_EN_FORCE_EN_FLDMASK_POS                       14
#define DA_XTP_LN_TX_LFPS_EN_FORCE_EN_FLDMASK_LEN                       1

#define DA_XTP_LN_TX_LFPS_EN_FORCE_VAL_FLDMASK                          0x8000
#define DA_XTP_LN_TX_LFPS_EN_FORCE_VAL_FLDMASK_POS                      15
#define DA_XTP_LN_TX_LFPS_EN_FORCE_VAL_FLDMASK_LEN                      1

#define DA_XTP_LN_TX_LFPS_FORCE_EN_FLDMASK                              0x10000
#define DA_XTP_LN_TX_LFPS_FORCE_EN_FLDMASK_POS                          16
#define DA_XTP_LN_TX_LFPS_FORCE_EN_FLDMASK_LEN                          1

#define DA_XTP_LN_TX_LFPS_FORCE_VAL_FLDMASK                             0x20000
#define DA_XTP_LN_TX_LFPS_FORCE_VAL_FLDMASK_POS                         17
#define DA_XTP_LN_TX_LFPS_FORCE_VAL_FLDMASK_LEN                         1

#define DA_XTP_LN_TX_SER_DCC_EN_FORCE_EN_FLDMASK                        0x40000
#define DA_XTP_LN_TX_SER_DCC_EN_FORCE_EN_FLDMASK_POS                    18
#define DA_XTP_LN_TX_SER_DCC_EN_FORCE_EN_FLDMASK_LEN                    1

#define DA_XTP_LN_TX_SER_DCC_EN_FORCE_VAL_FLDMASK                       0x80000
#define DA_XTP_LN_TX_SER_DCC_EN_FORCE_VAL_FLDMASK_POS                   19
#define DA_XTP_LN_TX_SER_DCC_EN_FORCE_VAL_FLDMASK_LEN                   1

#define DP_PHY_LANE_FORCE_CTRL_01                                         (0x64)
#define DA_XTP_LN_TX_LCTXCM1_FORCE_EN_FLDMASK                             0x1
#define DA_XTP_LN_TX_LCTXCM1_FORCE_EN_FLDMASK_POS                         0
#define DA_XTP_LN_TX_LCTXCM1_FORCE_EN_FLDMASK_LEN                         1

#define DA_XTP_LN_TX_LCTXCM1_FORCE_VAL_FLDMASK                            0x7e
#define DA_XTP_LN_TX_LCTXCM1_FORCE_VAL_FLDMASK_POS                        1
#define DA_XTP_LN_TX_LCTXCM1_FORCE_VAL_FLDMASK_LEN                        6

#define DA_XTP_LN_TX_LCTXC0_FORCE_EN_FLDMASK                              0x80
#define DA_XTP_LN_TX_LCTXC0_FORCE_EN_FLDMASK_POS                          7
#define DA_XTP_LN_TX_LCTXC0_FORCE_EN_FLDMASK_LEN                          1

#define DA_XTP_LN_TX_LCTXC0_FORCE_VAL_FLDMASK                             0x3f00
#define DA_XTP_LN_TX_LCTXC0_FORCE_VAL_FLDMASK_POS                         8
#define DA_XTP_LN_TX_LCTXC0_FORCE_VAL_FLDMASK_LEN                         6

#define DA_XTP_LN_TX_LCTXCP1_FORCE_EN_FLDMASK                             0x4000
#define DA_XTP_LN_TX_LCTXCP1_FORCE_EN_FLDMASK_POS                         14
#define DA_XTP_LN_TX_LCTXCP1_FORCE_EN_FLDMASK_LEN                         1

#define DA_XTP_LN_TX_LCTXCP1_FORCE_VAL_FLDMASK                            0x1f8000
#define DA_XTP_LN_TX_LCTXCP1_FORCE_VAL_FLDMASK_POS                        15
#define DA_XTP_LN_TX_LCTXCP1_FORCE_VAL_FLDMASK_LEN                        6

#define DA_XTP_LN_TX_SER_LOADSEL_FORCE_EN_FLDMASK                       0x200000
#define DA_XTP_LN_TX_SER_LOADSEL_FORCE_EN_FLDMASK_POS                   21
#define DA_XTP_LN_TX_SER_LOADSEL_FORCE_EN_FLDMASK_LEN                   1

#define DA_XTP_LN_TX_SER_LOADSEL_FORCE_VAL_FLDMASK                      0xc00000
#define DA_XTP_LN_TX_SER_LOADSEL_FORCE_VAL_FLDMASK_POS                  22
#define DA_XTP_LN_TX_SER_LOADSEL_FORCE_VAL_FLDMASK_LEN                  2

#define DA_XTP_LN_TX_RSWN_EN_FORCE_EN_FLDMASK                           0x1000000
#define DA_XTP_LN_TX_RSWN_EN_FORCE_EN_FLDMASK_POS                       24
#define DA_XTP_LN_TX_RSWN_EN_FORCE_EN_FLDMASK_LEN                       1

#define DA_XTP_LN_TX_RSWN_EN_FORCE_VAL_FLDMASK                          0x2000000
#define DA_XTP_LN_TX_RSWN_EN_FORCE_VAL_FLDMASK_POS                      25
#define DA_XTP_LN_TX_RSWN_EN_FORCE_VAL_FLDMASK_LEN                      1

#define DP_PHY_LANE_FORCE_CTRL_02                                         (0x68)
#define DA_XTP_LN_TX_DATA_EN_FORCE_EN_FLDMASK                             0x1
#define DA_XTP_LN_TX_DATA_EN_FORCE_EN_FLDMASK_POS                         0
#define DA_XTP_LN_TX_DATA_EN_FORCE_EN_FLDMASK_LEN                         1

#define DA_XTP_LN_TX_DATA_EN_FORCE_VAL_FLDMASK                            0x2
#define DA_XTP_LN_TX_DATA_EN_FORCE_VAL_FLDMASK_POS                        1
#define DA_XTP_LN_TX_DATA_EN_FORCE_VAL_FLDMASK_LEN                        1

#define DA_XTP_LN_TX_DATA_FORCE_EN_FLDMASK                                0x4
#define DA_XTP_LN_TX_DATA_FORCE_EN_FLDMASK_POS                            2
#define DA_XTP_LN_TX_DATA_FORCE_EN_FLDMASK_LEN                            1

#define DP_PHY_LANE_FORCE_CTRL_03                                         (0x6C)
#define DA_XTP_LN_TX_DATA_FORCE_VAL_FLDMASK                               0xffffffff
#define DA_XTP_LN_TX_DATA_FORCE_VAL_FLDMASK_POS                           0
#define DA_XTP_LN_TX_DATA_FORCE_VAL_FLDMASK_LEN                           32

#define DP_PHY_LANE_FORCE_CTRL_04                                         (0x70)
#define DA_XTP_LN_BISTRX_PICLK_DIV_FORCE_EN_FLDMASK                       0x1
#define DA_XTP_LN_BISTRX_PICLK_DIV_FORCE_EN_FLDMASK_POS                   0
#define DA_XTP_LN_BISTRX_PICLK_DIV_FORCE_EN_FLDMASK_LEN                   1

#define DA_XTP_LN_BISTRX_PICLK_DIV_FORCE_VAL_FLDMASK                      0x6
#define DA_XTP_LN_BISTRX_PICLK_DIV_FORCE_VAL_FLDMASK_POS                  1
#define DA_XTP_LN_BISTRX_PICLK_DIV_FORCE_VAL_FLDMASK_LEN                  2

#define DA_XTP_LN_TX_CK_FORCE_EN_FLDMASK                                0x8
#define DA_XTP_LN_TX_CK_FORCE_EN_FLDMASK_POS                            3
#define DA_XTP_LN_TX_CK_FORCE_EN_FLDMASK_LEN                            1

#define DA_XTP_LN_TX_CK_FORCE_VAL_FLDMASK                               0x10
#define DA_XTP_LN_TX_CK_FORCE_VAL_FLDMASK_POS                           4
#define DA_XTP_LN_TX_CK_FORCE_VAL_FLDMASK_LEN                           1

#define DP_PHY_LANE_FORCE_CTRL_05_SPHY3 (0x80)
#define DA_XTP_LN_MODE_FORCE_EN_FLDMASK                                 0x1
#define DA_XTP_LN_MODE_FORCE_EN_FLDMASK_POS                             0
#define DA_XTP_LN_MODE_FORCE_EN_FLDMASK_LEN                             1

#define DA_XTP_LN_MODE_FORCE_VAL_FLDMASK                                0xe
#define DA_XTP_LN_MODE_FORCE_VAL_FLDMASK_POS                            1
#define DA_XTP_LN_MODE_FORCE_VAL_FLDMASK_LEN                            3

#define DA_XTP_LN_SPEED_FORCE_EN_FLDMASK                                0x10
#define DA_XTP_LN_SPEED_FORCE_EN_FLDMASK_POS                            4
#define DA_XTP_LN_SPEED_FORCE_EN_FLDMASK_LEN                            1

#define DA_XTP_LN_SPEED_FORCE_VAL_FLDMASK                               0xe0
#define DA_XTP_LN_SPEED_FORCE_VAL_FLDMASK_POS                           5
#define DA_XTP_LN_SPEED_FORCE_VAL_FLDMASK_LEN                           3

#define DA_XTP_LN_TPLL_SEL_FORCE_EN_FLDMASK                             0x100
#define DA_XTP_LN_TPLL_SEL_FORCE_EN_FLDMASK_POS                         8
#define DA_XTP_LN_TPLL_SEL_FORCE_EN_FLDMASK_LEN                         1

#define DA_XTP_LN_TPLL_SEL_FORCE_VAL_FLDMASK                            0x600
#define DA_XTP_LN_TPLL_SEL_FORCE_VAL_FLDMASK_POS                        9
#define DA_XTP_LN_TPLL_SEL_FORCE_VAL_FLDMASK_LEN                        2

#define DP_PHY_LANE_TX_3_SPHY3 (0xA0)
#define RG_XTP_LN_DATA_EN_EXT_SEL_FLDMASK                               0x1
#define RG_XTP_LN_DATA_EN_EXT_SEL_FLDMASK_POS                           0
#define RG_XTP_LN_DATA_EN_EXT_SEL_FLDMASK_LEN                           1

#define RG_XTP_LN_TX_WEIDLE_SEL_FLDMASK                                 0x1e
#define RG_XTP_LN_TX_WEIDLE_SEL_FLDMASK_POS                             1
#define RG_XTP_LN_TX_WEIDLE_SEL_FLDMASK_LEN                             4

#define RG_XTP_LN_TX_CKBUF_VOD_EN_FLDMASK                               0x20
#define RG_XTP_LN_TX_CKBUF_VOD_EN_FLDMASK_POS                           5
#define RG_XTP_LN_TX_CKBUF_VOD_EN_FLDMASK_LEN                           1

#define RG_XTP_LN_ACTIVATE_FLDMASK                                      0x40
#define RG_XTP_LN_ACTIVATE_FLDMASK_POS                                  6
#define RG_XTP_LN_ACTIVATE_FLDMASK_LEN                                  1

/*-----------------------------------------------------*/
#define DP_PHY_DIG_PROB_SEL (0x00)
#define DP_SUB_PRB_SEL_FLDMASK                                            0x7
#define DP_SUB_PRB_SEL_FLDMASK_POS                                      0
#define DP_SUB_PRB_SEL_FLDMASK_LEN                                      3

#define DP_TOP_PRB_SEL_FLDMASK                                          0x1f0
#define DP_TOP_PRB_SEL_FLDMASK_POS                                      4
#define DP_TOP_PRB_SEL_FLDMASK_LEN                                      5

#define DP_SW_PROB_VALUE_FLDMASK                                        0xffff0000
#define DP_SW_PROB_VALUE_FLDMASK_POS                                    16
#define DP_SW_PROB_VALUE_FLDMASK_LEN                                      16

#define DP_PHY_DIG_CKGEN_CTL_0                                            (0x04)
#define CKGEN_FORCE_XTAL_STABLE_EN_FLDMASK                                0x1
#define CKGEN_FORCE_XTAL_STABLE_EN_FLDMASK_POS                            0
#define CKGEN_FORCE_XTAL_STABLE_EN_FLDMASK_LEN                            1

#define CKGEN_FORCE_XTAL_STABLE_VAL_FLDMASK                               0x2
#define CKGEN_FORCE_XTAL_STABLE_VAL_FLDMASK_POS                           1
#define CKGEN_FORCE_XTAL_STABLE_VAL_FLDMASK_LEN                           1

#define CKGEN_FORCE_PLL_STABLE_EN_FLDMASK                                 0x4
#define CKGEN_FORCE_PLL_STABLE_EN_FLDMASK_POS                             2
#define CKGEN_FORCE_PLL_STABLE_EN_FLDMASK_LEN                             1

#define CKGEN_FORCE_PLL_STABLE_VAL_FLDMASK                                0x8
#define CKGEN_FORCE_PLL_STABLE_VAL_FLDMASK_POS                            3
#define CKGEN_FORCE_PLL_STABLE_VAL_FLDMASK_LEN                            1

#define DP_PHY_DIG_CKGEN_CTL_1                                            (0x08)
#define REF_CK_ENA_FLDMASK                                                0x1
#define REF_CK_ENA_FLDMASK_POS                                            0
#define REF_CK_ENA_FLDMASK_LEN                                            1

#define LS_CK_ENA_FLDMASK                                                 0x2
#define LS_CK_ENA_FLDMASK_POS                                             1
#define LS_CK_ENA_FLDMASK_LEN                                             1

#define STR_CK_ENA_FLDMASK                                                0x4
#define STR_CK_ENA_FLDMASK_POS                                            2
#define STR_CK_ENA_FLDMASK_LEN                                            1

#define ML0_CK_ENA_FLDMASK                                                0x8
#define ML0_CK_ENA_FLDMASK_POS                                            3
#define ML0_CK_ENA_FLDMASK_LEN                                            1

#define ML1_CK_ENA_FLDMASK                                                0x10
#define ML1_CK_ENA_FLDMASK_POS                                            4
#define ML1_CK_ENA_FLDMASK_LEN                                            1

#define ML2_CK_ENA_FLDMASK                                                0x20
#define ML2_CK_ENA_FLDMASK_POS                                            5
#define ML2_CK_ENA_FLDMASK_LEN                                            1

#define ML3_CK_ENA_FLDMASK                                                0x40
#define ML3_CK_ENA_FLDMASK_POS                                            6
#define ML3_CK_ENA_FLDMASK_LEN                                            1

#define STR_CK_X2_ENA_FLDMASK                                             0x80
#define STR_CK_X2_ENA_FLDMASK_POS                                         7
#define STR_CK_X2_ENA_FLDMASK_LEN                                         1

#define LINK_CK_ENA_FLDMASK                                               0x100
#define LINK_CK_ENA_FLDMASK_POS                                           8
#define LINK_CK_ENA_FLDMASK_LEN                                           1

#define DP_PHY_DIG_CKGEN_CTL_2                                            (0x0C)
#define REF_CK_INV_FLDMASK                                                0x1
#define REF_CK_INV_FLDMASK_POS                                            0
#define REF_CK_INV_FLDMASK_LEN                                            1

#define LS_CK_INV_FLDMASK                                                 0x2
#define LS_CK_INV_FLDMASK_POS                                             1
#define LS_CK_INV_FLDMASK_LEN                                             1

#define STR_CK_INV_FLDMASK                                                0x4
#define STR_CK_INV_FLDMASK_POS                                            2
#define STR_CK_INV_FLDMASK_LEN                                            1

#define STR_CK_X2_INV_FLDMASK                                             0x8
#define STR_CK_X2_INV_FLDMASK_POS                                         3
#define STR_CK_X2_INV_FLDMASK_LEN                                         1

#define LINK_CK_INV_FLDMASK                                               0x10
#define LINK_CK_INV_FLDMASK_POS                                           4
#define LINK_CK_INV_FLDMASK_LEN                                           1

#define DP_PHY_DIG_PLL_CTL_0                                              (0x10)
#define FORCE_PWR_STATE_EN_FLDMASK                                        0x1
#define FORCE_PWR_STATE_EN_FLDMASK_POS                                    0
#define FORCE_PWR_STATE_EN_FLDMASK_LEN                                    1

#define FORCE_PWR_STATE_VAL_FLDMASK                                       0x6
#define FORCE_PWR_STATE_VAL_FLDMASK_POS                                   1
#define FORCE_PWR_STATE_VAL_FLDMASK_LEN                                   2

#define FORCE_SPLL_ON_EN_FLDMASK                                          0x10
#define FORCE_SPLL_ON_EN_FLDMASK_POS                                      4
#define FORCE_SPLL_ON_EN_FLDMASK_LEN                                      1

#define FORCE_SPLL_ON_VAL_FLDMASK                                         0x20
#define FORCE_SPLL_ON_VAL_FLDMASK_POS                                   5
#define FORCE_SPLL_ON_VAL_FLDMASK_LEN                                   1

#define FORCE_TPLL0_ON_EN_FLDMASK                                       0x40
#define FORCE_TPLL0_ON_EN_FLDMASK_POS                                   6
#define FORCE_TPLL0_ON_EN_FLDMASK_LEN                                   1

#define FORCE_TPLL0_ON_VAL_FLDMASK                                      0x80
#define FORCE_TPLL0_ON_VAL_FLDMASK_POS                                  7
#define FORCE_TPLL0_ON_VAL_FLDMASK_LEN                                  1

#define DP_PHY_DIG_PLL_CTL_1 (0x14)
#define SKIP_SPLL_ON_FLDMASK                                            0x1
#define SKIP_SPLL_ON_FLDMASK_POS                                          0
#define SKIP_SPLL_ON_FLDMASK_LEN                                          1

#define BIAS_LPF_EN_FLDMASK                                               0x2
#define BIAS_LPF_EN_FLDMASK_POS                                           1
#define BIAS_LPF_EN_FLDMASK_LEN                                           1

#define SPLL_SSC_EN_FLDMASK                                               0x4
#define SPLL_SSC_EN_FLDMASK_POS                                         2
#define SPLL_SSC_EN_FLDMASK_LEN                                         1

#define TPLL_SSC_EN_FLDMASK                                            0x8
#define TPLL_SSC_EN_FLDMASK_POS                                        3
#define TPLL_SSC_EN_FLDMASK_LEN                                        1

#define DP_PHY_DIG_PLL_CTL_2 (0x18)
#define FORCE_BIAS_RDY_EN_FLDMASK                                       0x1
#define FORCE_BIAS_RDY_EN_FLDMASK_POS                                     0
#define FORCE_BIAS_RDY_EN_FLDMASK_LEN                                     1

#define FORCE_BIAS_RDY_VAL_FLDMASK                                        0x2
#define FORCE_BIAS_RDY_VAL_FLDMASK_POS                                    1
#define FORCE_BIAS_RDY_VAL_FLDMASK_LEN                                    1

#define FORCE_SPLL_RDY_EN_FLDMASK                                         0x4
#define FORCE_SPLL_RDY_EN_FLDMASK_POS                                     2
#define FORCE_SPLL_RDY_EN_FLDMASK_LEN                                     1

#define FORCE_SPLL_RDY_VAL_FLDMASK                                        0x8
#define FORCE_SPLL_RDY_VAL_FLDMASK_POS                                  3
#define FORCE_SPLL_RDY_VAL_FLDMASK_LEN                                  1

#define FORCE_TPLL0_RDY_EN_FLDMASK                                      0x10
#define FORCE_TPLL0_RDY_EN_FLDMASK_POS                                  4
#define FORCE_TPLL0_RDY_EN_FLDMASK_LEN                                  1

#define FORCE_TPLL0_RDY_VAL_FLDMASK                                     0x20
#define FORCE_TPLL0_RDY_VAL_FLDMASK_POS                                 5
#define FORCE_TPLL0_RDY_VAL_FLDMASK_LEN                                 1

#define DP_PHY_DIG_PLL_CTL_3 (0x1C)
#define TCYC_BIAS_RDY_FLDMASK                                           0xffff
#define TCYC_BIAS_RDY_FLDMASK_POS                                         0
#define TCYC_BIAS_RDY_FLDMASK_LEN                                         16

#define SPLL_TCYC_ISO_DIS_FLDMASK                                         0xffff0000
#define SPLL_TCYC_ISO_DIS_FLDMASK_POS                                     16
#define SPLL_TCYC_ISO_DIS_FLDMASK_LEN                                     16

#define DP_PHY_DIG_PLL_CTL_4                                              (0x20)
#define SPLL_TCYC_PLL_EN_FLDMASK                                          0xffff
#define SPLL_TCYC_PLL_EN_FLDMASK_POS                                      0
#define SPLL_TCYC_PLL_EN_FLDMASK_LEN                                      16

#define SPLL_TCYC_PLL_RDY_FLDMASK                                         0xffff0000
#define SPLL_TCYC_PLL_RDY_FLDMASK_POS                                     16
#define SPLL_TCYC_PLL_RDY_FLDMASK_LEN                                   16

#define DP_PHY_DIG_PLL_CTL_5 (0x24)
#define TPLL0_TCYC_ISO_DIS_FLDMASK                                      0xffff
#define TPLL0_TCYC_ISO_DIS_FLDMASK_POS                                  0
#define TPLL0_TCYC_ISO_DIS_FLDMASK_LEN                                  16

#define TPLL0_TCYC_PLL_EN_FLDMASK                                       0xffff0000
#define TPLL0_TCYC_PLL_EN_FLDMASK_POS                                   16
#define TPLL0_TCYC_PLL_EN_FLDMASK_LEN                                   16

#define DP_PHY_DIG_PLL_CTL_6 (0x28)
#define TPLL0_TCYC_PLL_RDY_ACTV_FLDMASK                                 0xffff
#define TPLL0_TCYC_PLL_RDY_ACTV_FLDMASK_POS                             0
#define TPLL0_TCYC_PLL_RDY_ACTV_FLDMASK_LEN                             16

#define TCYC_GLB_BIAS_RDY_FLDMASK                                       0xffff0000
#define TCYC_GLB_BIAS_RDY_FLDMASK_POS                                   16
#define TCYC_GLB_BIAS_RDY_FLDMASK_LEN                                   16

#define DP_PHY_DIG_GLB_CTRL_00 (0x2C)
#define DP_SYNC_FLDMASK                                                 0x1
#define DP_SYNC_FLDMASK_POS                                               0
#define DP_SYNC_FLDMASK_LEN                                               1

#define DP_DPTXPHY_MODE_FLDMASK                                           0xe
#define DP_DPTXPHY_MODE_FLDMASK_POS                                       1
#define DP_DPTXPHY_MODE_FLDMASK_LEN                                       3

#define DP_SCRAMBLE_EN_FLDMASK                                            0x10
#define DP_SCRAMBLE_EN_FLDMASK_POS                                        4
#define DP_SCRAMBLE_EN_FLDMASK_LEN                                        1

#define DP_PRBS7_EN_FLDMASK                                               0x20
#define DP_PRBS7_EN_FLDMASK_POS                                           5
#define DP_PRBS7_EN_FLDMASK_LEN                                           1

#define DP_LOOPPAT_EN_FLDMASK                                             0x40
#define DP_LOOPPAT_EN_FLDMASK_POS                                         6
#define DP_LOOPPAT_EN_FLDMASK_LEN                                         1

#define DP_MAINLINK_BYPASS_FLDMASK                                        0x80
#define DP_MAINLINK_BYPASS_FLDMASK_POS                                    7
#define DP_MAINLINK_BYPASS_FLDMASK_LEN                                    1

#define DP_MAINLINK_ENABLE_FLDMASK                                        0x100
#define DP_MAINLINK_ENABLE_FLDMASK_POS                                    8
#define DP_MAINLINK_ENABLE_FLDMASK_LEN                                    1

#define DP_SCRAMBLE_EN_FORCE_FLDMASK                                      0x200
#define DP_SCRAMBLE_EN_FORCE_FLDMASK_POS                                  9
#define DP_SCRAMBLE_EN_FORCE_FLDMASK_LEN                                  1

#define DP_DISP_RST_SEL_FLDMASK                                           0x400
#define DP_DISP_RST_SEL_FLDMASK_POS                                       10
#define DP_DISP_RST_SEL_FLDMASK_LEN                                       1

#define DP_PRBS7_CHK_EN_FLDMASK                                           0x800
#define DP_PRBS7_CHK_EN_FLDMASK_POS                                     11
#define DP_PRBS7_CHK_EN_FLDMASK_LEN                                     1

#define DP_FLIP_EN_FORCE_EN_FLDMASK                                     0x1000
#define DP_FLIP_EN_FORCE_EN_FLDMASK_POS                                 12
#define DP_FLIP_EN_FORCE_EN_FLDMASK_LEN                                 1

#define DP_FLIP_EN_FORCE_VAL_FLDMASK                                    0x2000
#define DP_FLIP_EN_FORCE_VAL_FLDMASK_POS                                13
#define DP_FLIP_EN_FORCE_VAL_FLDMASK_LEN                                1

#define DP_PHY_DIG_GLB_CTRL_01 (0x30)
#define DP_TX0_SYNCSKEW_FLDMASK                                         0x3
#define DP_TX0_SYNCSKEW_FLDMASK_POS                                       0
#define DP_TX0_SYNCSKEW_FLDMASK_LEN                                       2

#define DP_TX1_SYNCSKEW_FLDMASK                                           0xc
#define DP_TX1_SYNCSKEW_FLDMASK_POS                                       2
#define DP_TX1_SYNCSKEW_FLDMASK_LEN                                       2

#define DP_TX2_SYNCSKEW_FLDMASK                                           0x30
#define DP_TX2_SYNCSKEW_FLDMASK_POS                                       4
#define DP_TX2_SYNCSKEW_FLDMASK_LEN                                       2

#define DP_TX3_SYNCSKEW_FLDMASK                                           0xc0
#define DP_TX3_SYNCSKEW_FLDMASK_POS                                       6
#define DP_TX3_SYNCSKEW_FLDMASK_LEN                                       2

#define DP_TX0_INPUT_SEL_FLDMASK                                          0x300
#define DP_TX0_INPUT_SEL_FLDMASK_POS                                      8
#define DP_TX0_INPUT_SEL_FLDMASK_LEN                                      2

#define DP_TX1_INPUT_SEL_FLDMASK                                          0xc00
#define DP_TX1_INPUT_SEL_FLDMASK_POS                                      10
#define DP_TX1_INPUT_SEL_FLDMASK_LEN                                      2

#define DP_TX2_INPUT_SEL_FLDMASK                                          0x3000
#define DP_TX2_INPUT_SEL_FLDMASK_POS                                      12
#define DP_TX2_INPUT_SEL_FLDMASK_LEN                                      2

#define DP_TX3_INPUT_SEL_FLDMASK                                          0xc000
#define DP_TX3_INPUT_SEL_FLDMASK_POS                                      14
#define DP_TX3_INPUT_SEL_FLDMASK_LEN                                      2

#define DP_TX0_PN_SWAP_FLDMASK                                            0x10000
#define DP_TX0_PN_SWAP_FLDMASK_POS                                        16
#define DP_TX0_PN_SWAP_FLDMASK_LEN                                        1

#define DP_TX1_PN_SWAP_FLDMASK                                            0x20000
#define DP_TX1_PN_SWAP_FLDMASK_POS                                        17
#define DP_TX1_PN_SWAP_FLDMASK_LEN                                        1

#define DP_TX2_PN_SWAP_FLDMASK                                            0x40000
#define DP_TX2_PN_SWAP_FLDMASK_POS                                        18
#define DP_TX2_PN_SWAP_FLDMASK_LEN                                        1

#define DP_TX3_PN_SWAP_FLDMASK                                            0x80000
#define DP_TX3_PN_SWAP_FLDMASK_POS                                        19
#define DP_TX3_PN_SWAP_FLDMASK_LEN                                        1

#define DP_PHY_DIG_GLB_CTRL_02                                            (0x34)
#define XTP_GLB_AVD10_ON_FLDMASK                                          0x1
#define XTP_GLB_AVD10_ON_FLDMASK_POS                                    0
#define XTP_GLB_AVD10_ON_FLDMASK_LEN                                    1

#define XTP_GLB_MODE_FLDMASK                                            0xe
#define XTP_GLB_MODE_FLDMASK_POS                                        1
#define XTP_GLB_MODE_FLDMASK_LEN                                        3

#define XTP_GLB_SPEED_RBR_FLDMASK                                       0x70
#define XTP_GLB_SPEED_RBR_FLDMASK_POS                                   4
#define XTP_GLB_SPEED_RBR_FLDMASK_LEN                                   3

#define XTP_GLB_SPEED_HBR_FLDMASK                                       0x380
#define XTP_GLB_SPEED_HBR_FLDMASK_POS                                   7
#define XTP_GLB_SPEED_HBR_FLDMASK_LEN                                   3

#define XTP_GLB_SPEED_HBR2_FLDMASK                                      0x1c00
#define XTP_GLB_SPEED_HBR2_FLDMASK_POS                                  10
#define XTP_GLB_SPEED_HBR2_FLDMASK_LEN                                  3

#define XTP_GLB_SPEED_HBR3_FLDMASK                                      0xe000
#define XTP_GLB_SPEED_HBR3_FLDMASK_POS                                  13
#define XTP_GLB_SPEED_HBR3_FLDMASK_LEN                                  3

#define XTP_GLB_SSC_INFO_SEL_FLDMASK                                    0x10000
#define XTP_GLB_SSC_INFO_SEL_FLDMASK_POS                                16
#define XTP_GLB_SSC_INFO_SEL_FLDMASK_LEN                                1

#define DP_PHY_DIG_SW_RST (0x38)
#define DP_GLB_SW_RST_B_FLDMASK                                         0xff
#define DP_GLB_SW_RST_B_FLDMASK_POS                                       0
#define DP_GLB_SW_RST_B_FLDMASK_LEN                                       8

#define DP_PHY_DIG_BIT_RATE                                               (0x3C)
#define BIT_RATE_FLDMASK                                                  0x3
#define BIT_RATE_FLDMASK_POS                                              0
#define BIT_RATE_FLDMASK_LEN                                              2

#define DP_PHY_DIG_AUX_RX_CTL                                             (0x40)
#define DPAUX_RX_EN_FLDMASK                                               0x1
#define DPAUX_RX_EN_FLDMASK_POS                                           0
#define DPAUX_RX_EN_FLDMASK_LEN                                           1

#define XTP_GLB_CKDET_EN_FLDMASK                                          0x2
#define XTP_GLB_CKDET_EN_FLDMASK_POS                                      1
#define XTP_GLB_CKDET_EN_FLDMASK_LEN                                      1

#define DPAUX_RX_VALID_DEGLITCH_EN_FLDMASK                                0x4
#define DPAUX_RX_VALID_DEGLITCH_EN_FLDMASK_POS                            2
#define DPAUX_RX_VALID_DEGLITCH_EN_FLDMASK_LEN                            1

#define DP_PHY_DIG_TX_CTL_0                                               (0x44)
#define TX_LN_INIT_MANUALLY_FLDMASK                                       0x1
#define TX_LN_INIT_MANUALLY_FLDMASK_POS                                   0
#define TX_LN_INIT_MANUALLY_FLDMASK_LEN                                   1

#define TX_LN_EN_FLDMASK                                                  0xf0
#define TX_LN_EN_FLDMASK_POS                                              4
#define TX_LN_EN_FLDMASK_LEN                                              4

#define DP_PHY_DIG_TX_CTL_1                                               (0x48)
#define TCYC_TX_BIAS_EN_FLDMASK                                           0xffff
#define TCYC_TX_BIAS_EN_FLDMASK_POS                                       0
#define TCYC_TX_BIAS_EN_FLDMASK_LEN                                       16

#define TCYC_TX_DRV_EN_FLDMASK                                            0xffff0000
#define TCYC_TX_DRV_EN_FLDMASK_POS                                        16
#define TCYC_TX_DRV_EN_FLDMASK_LEN                                        16

#define DP_PHY_DIG_TX_CTL_2                                               (0x4C)
#define TCYC_TX_SER_EN_FLDMASK                                            0xffff
#define TCYC_TX_SER_EN_FLDMASK_POS                                        0
#define TCYC_TX_SER_EN_FLDMASK_LEN                                        16

#define TCYC_TX_READY_FLDMASK                                             0xffff0000
#define TCYC_TX_READY_FLDMASK_POS                                         16
#define TCYC_TX_READY_FLDMASK_LEN                                         16

#define DP_PHY_DIG_AUX_DRV_CTL                                            (0x50)
#define AUX_DRV2DATA_5U_STEPS_FLDMASK                                     0xff
#define AUX_DRV2DATA_5U_STEPS_FLDMASK_POS                                 0
#define AUX_DRV2DATA_5U_STEPS_FLDMASK_LEN                                 8

#define AUX_TX_FIFO_SAMPLE_CKDIV_FLDMASK                                  0xff00
#define AUX_TX_FIFO_SAMPLE_CKDIV_FLDMASK_POS                              8
#define AUX_TX_FIFO_SAMPLE_CKDIV_FLDMASK_LEN                              8

#define AUX_TX_FIFO_BYPASS_FLDMASK                                        0x10000
#define AUX_TX_FIFO_BYPASS_FLDMASK_POS                                    16
#define AUX_TX_FIFO_BYPASS_FLDMASK_LEN                                    1

#define AUX_TX_CK_CG_FREERUN_FLDMASK                                      0x20000
#define AUX_TX_CK_CG_FREERUN_FLDMASK_POS                                  17
#define AUX_TX_CK_CG_FREERUN_FLDMASK_LEN                                  1

#define AUX_1US_CKDIV_FLDMASK                                             0xff000000
#define AUX_1US_CKDIV_FLDMASK_POS                                         24
#define AUX_1US_CKDIV_FLDMASK_LEN                                         8

#define DP_PHY_DIG_AUX_PATGEN                                             (0x54)
#define AUX_PATGEN_EN_FLDMASK                                             0x1
#define AUX_PATGEN_EN_FLDMASK_POS                                         0
#define AUX_PATGEN_EN_FLDMASK_LEN                                         1

#define AUX_PATGEN_1MHZ_MODE_FLDMASK                                      0x2
#define AUX_PATGEN_1MHZ_MODE_FLDMASK_POS                                  1
#define AUX_PATGEN_1MHZ_MODE_FLDMASK_LEN                                  1

#define AUX_PATGEN_PRBS7_MODE_FLDMASK                                     0x4
#define AUX_PATGEN_PRBS7_MODE_FLDMASK_POS                                 2
#define AUX_PATGEN_PRBS7_MODE_FLDMASK_LEN                                 1

#define AUX_PATGEN_DATA_AUTO_INC_FLDMASK                                  0x8
#define AUX_PATGEN_DATA_AUTO_INC_FLDMASK_POS                              3
#define AUX_PATGEN_DATA_AUTO_INC_FLDMASK_LEN                              1

#define AUX_PATGEN_DATA_4BIT_FLDMASK                                      0xf0
#define AUX_PATGEN_DATA_4BIT_FLDMASK_POS                                  4
#define AUX_PATGEN_DATA_4BIT_FLDMASK_LEN                                  4

#define AUX_PATGEN_SYNC_COUNT_FLDMASK                                     0xff00
#define AUX_PATGEN_SYNC_COUNT_FLDMASK_POS                                 8
#define AUX_PATGEN_SYNC_COUNT_FLDMASK_LEN                                 8

#define DP_PHY_DIG_AUX_PRBS7_CHK                                          (0x58)
#define AUX_PRBS7_CHK_EN_FLDMASK                                          0x1
#define AUX_PRBS7_CHK_EN_FLDMASK_POS                                      0
#define AUX_PRBS7_CHK_EN_FLDMASK_LEN                                      1

#define DP_PHY_DIG_FUSE_SEL                                               (0x5c)
#define XTP_GLB_BIAS_INTR_CTRL_USE_EFUSE_FLDMASK                          0x1
#define XTP_GLB_BIAS_INTR_CTRL_USE_EFUSE_FLDMASK_POS                      0
#define XTP_GLB_BIAS_INTR_CTRL_USE_EFUSE_FLDMASK_LEN                      1

#define XTP_LN0_TX_IMPSEL_PMOS_USE_EFUSE_FLDMASK                          0x2
#define XTP_LN0_TX_IMPSEL_PMOS_USE_EFUSE_FLDMASK_POS                      1
#define XTP_LN0_TX_IMPSEL_PMOS_USE_EFUSE_FLDMASK_LEN                      1

#define XTP_LN0_TX_IMPSEL_NMOS_USE_EFUSE_FLDMASK                          0x4
#define XTP_LN0_TX_IMPSEL_NMOS_USE_EFUSE_FLDMASK_POS                      2
#define XTP_LN0_TX_IMPSEL_NMOS_USE_EFUSE_FLDMASK_LEN                      1

#define XTP_LN1_TX_IMPSEL_PMOS_USE_EFUSE_FLDMASK                          0x8
#define XTP_LN1_TX_IMPSEL_PMOS_USE_EFUSE_FLDMASK_POS                      3
#define XTP_LN1_TX_IMPSEL_PMOS_USE_EFUSE_FLDMASK_LEN                      1

#define XTP_LN1_TX_IMPSEL_NMOS_USE_EFUSE_FLDMASK                          0x10
#define XTP_LN1_TX_IMPSEL_NMOS_USE_EFUSE_FLDMASK_POS                      4
#define XTP_LN1_TX_IMPSEL_NMOS_USE_EFUSE_FLDMASK_LEN                      1

#define XTP_LN2_TX_IMPSEL_PMOS_USE_EFUSE_FLDMASK                          0x20
#define XTP_LN2_TX_IMPSEL_PMOS_USE_EFUSE_FLDMASK_POS                      5
#define XTP_LN2_TX_IMPSEL_PMOS_USE_EFUSE_FLDMASK_LEN                      1

#define XTP_LN2_TX_IMPSEL_NMOS_USE_EFUSE_FLDMASK                          0x40
#define XTP_LN2_TX_IMPSEL_NMOS_USE_EFUSE_FLDMASK_POS                      6
#define XTP_LN2_TX_IMPSEL_NMOS_USE_EFUSE_FLDMASK_LEN                      1

#define XTP_LN3_TX_IMPSEL_PMOS_USE_EFUSE_FLDMASK                          0x80
#define XTP_LN3_TX_IMPSEL_PMOS_USE_EFUSE_FLDMASK_POS                      7
#define XTP_LN3_TX_IMPSEL_PMOS_USE_EFUSE_FLDMASK_LEN                      1

#define XTP_LN3_TX_IMPSEL_NMOS_USE_EFUSE_FLDMASK                          0x100
#define XTP_LN3_TX_IMPSEL_NMOS_USE_EFUSE_FLDMASK_POS                      8
#define XTP_LN3_TX_IMPSEL_NMOS_USE_EFUSE_FLDMASK_LEN                      1

#define DP_PHY_DIG_RSV_0                                                  (0x60)
#define RSV_00_FLDMASK                                                    0xffffffff
#define RSV_00_FLDMASK_POS                                              0
#define RSV_00_FLDMASK_LEN                                              32

#define DP_PHY_DIG_GLB_CTRL_03 (0x64)
#define TCYC_TEMP_STABLE_CNT_FLDMASK                                    0xffff
#define TCYC_TEMP_STABLE_CNT_FLDMASK_POS                                0
#define TCYC_TEMP_STABLE_CNT_FLDMASK_LEN                                16

#define XTP_GLB_TEMP_FLDMASK                                            0x3f0000
#define XTP_GLB_TEMP_FLDMASK_POS                                        16
#define XTP_GLB_TEMP_FLDMASK_LEN                                        6

#define TEMP_BYPASS_FLDMASK                                             0x400000
#define TEMP_BYPASS_FLDMASK_POS                                         22
#define TEMP_BYPASS_FLDMASK_LEN                                         1

#define DP_PHY_DIG_AUX_CAL_0 (0x68)
#define XTP_AUXK_WAIT_STB_FLDMASK                                       0xff
#define XTP_AUXK_WAIT_STB_FLDMASK_POS                                     0
#define XTP_AUXK_WAIT_STB_FLDMASK_LEN                                     8

#define XTP_AUXK_RX_EN_STB_FLDMASK                                        0xff00
#define XTP_AUXK_RX_EN_STB_FLDMASK_POS                                    8
#define XTP_AUXK_RX_EN_STB_FLDMASK_LEN                                    8

#define XTP_AUXK_RX_CAL_EN_STB_FLDMASK                                    0xff0000
#define XTP_AUXK_RX_CAL_EN_STB_FLDMASK_POS                                16
#define XTP_AUXK_RX_CAL_EN_STB_FLDMASK_LEN                                8

#define XTP_AUXK_RX_CAL_OFF_STB_FLDMASK                                   0xff000000
#define XTP_AUXK_RX_CAL_OFF_STB_FLDMASK_POS                               24
#define XTP_AUXK_RX_CAL_OFF_STB_FLDMASK_LEN                               8

#define DP_PHY_DIG_AUX_CAL_1                                              (0x6C)
#define XTP_AUXK_RX_EN_OFF_STB_FLDMASK                                    0xff
#define XTP_AUXK_RX_EN_OFF_STB_FLDMASK_POS                                0
#define XTP_AUXK_RX_EN_OFF_STB_FLDMASK_LEN                                8

#define XTP_AUXK_RECAL_FLDMASK                                            0x100
#define XTP_AUXK_RECAL_FLDMASK_POS                                        8
#define XTP_AUXK_RECAL_FLDMASK_LEN                                        1

#define XTP_AUXK_CAL_STB_FLDMASK                                          0xff0000
#define XTP_AUXK_CAL_STB_FLDMASK_POS                                      16
#define XTP_AUXK_CAL_STB_FLDMASK_LEN                                      8

#define XTP_AUXK_TIMES_FLDMASK                                            0x3f000000
#define XTP_AUXK_TIMES_FLDMASK_POS                                        24
#define XTP_AUXK_TIMES_FLDMASK_LEN                                        6

#define XTP_AUXK_PN_SWAP_FLDMASK                                          0x40000000
#define XTP_AUXK_PN_SWAP_FLDMASK_POS                                      30
#define XTP_AUXK_PN_SWAP_FLDMASK_LEN                                      1

#define DP_PHY_DIG_GLB_STATUS_00                                          (0x80)
#define RGS_DP_PHYD_VERSION_FLDMASK                                       0xffffffff
#define RGS_DP_PHYD_VERSION_FLDMASK_POS                                   0
#define RGS_DP_PHYD_VERSION_FLDMASK_LEN                                   32

#define DP_PHY_DIG_GLB_STATUS_01                                          (0x84)
#define RGS_DP_PHYA_MODEL_FLDMASK                                         0xffffffff
#define RGS_DP_PHYA_MODEL_FLDMASK_POS                                     0
#define RGS_DP_PHYA_MODEL_FLDMASK_LEN                                     32

#define DP_PHY_DIG_GLB_STATUS_02                                          (0x88)
#define RGS_BIAS_READY_FLDMASK                                            0x1
#define RGS_BIAS_READY_FLDMASK_POS                                        0
#define RGS_BIAS_READY_FLDMASK_LEN                                        1

#define RGS_SPLL_READY_FLDMASK                                            0x2
#define RGS_SPLL_READY_FLDMASK_POS                                      1
#define RGS_SPLL_READY_FLDMASK_LEN                                      1

#define RGS_TPLL0_READY_FLDMASK                                         0x4
#define RGS_TPLL0_READY_FLDMASK_POS                                     2
#define RGS_TPLL0_READY_FLDMASK_LEN                                     1

#define RGS_TX_LN0_READY_FLDMASK                                        0x8
#define RGS_TX_LN0_READY_FLDMASK_POS                                    3
#define RGS_TX_LN0_READY_FLDMASK_LEN                                      1

#define RGS_TX_LN1_READY_FLDMASK                                          0x10
#define RGS_TX_LN1_READY_FLDMASK_POS                                      4
#define RGS_TX_LN1_READY_FLDMASK_LEN                                      1

#define RGS_TX_LN2_READY_FLDMASK                                          0x20
#define RGS_TX_LN2_READY_FLDMASK_POS                                      5
#define RGS_TX_LN2_READY_FLDMASK_LEN                                      1

#define RGS_TX_LN3_READY_FLDMASK                                          0x40
#define RGS_TX_LN3_READY_FLDMASK_POS                                    6
#define RGS_TX_LN3_READY_FLDMASK_LEN                                    1

#define RGS_TPLL1_READY_FLDMASK                                         0x80
#define RGS_TPLL1_READY_FLDMASK_POS                                     7
#define RGS_TPLL1_READY_FLDMASK_LEN                                     1

#define DP_PHY_DIG_GLB_PROB_VAL (0x90)
#define RGS_PROBE_VALUE_FLDMASK                                         0xffff
#define RGS_PROBE_VALUE_FLDMASK_POS                                       0
#define RGS_PROBE_VALUE_FLDMASK_LEN                                       16

#define DP_PHY_DIG_AUX_CHK_STATUS                                         (0x94)
#define RGS_AUX_PRBS7_LOCK_FLDMASK                                        0x1
#define RGS_AUX_PRBS7_LOCK_FLDMASK_POS                                    0
#define RGS_AUX_PRBS7_LOCK_FLDMASK_LEN                                    1

#define RGS_AUX_PRBS7_PASS_FLDMASK                                        0x2
#define RGS_AUX_PRBS7_PASS_FLDMASK_POS                                    1
#define RGS_AUX_PRBS7_PASS_FLDMASK_LEN                                    1

#define RGS_AUX_PRBS7_ERRCNT_FLDMASK                                      0xffff0000
#define RGS_AUX_PRBS7_ERRCNT_FLDMASK_POS                                  16
#define RGS_AUX_PRBS7_ERRCNT_FLDMASK_LEN                                  16

#define DP_PHY_DIG_AUX_CAL_STATUS                                         (0x98)
#define RGS_XTP_AUXK_CS_FLDMASK                                           0x7
#define RGS_XTP_AUXK_CS_FLDMASK_POS                                       0
#define RGS_XTP_AUXK_CS_FLDMASK_LEN                                       3

#define RGS_XTP_AUXK_RX_OS_FLDMASK                                        0xf0
#define RGS_XTP_AUXK_RX_OS_FLDMASK_POS                                    4
#define RGS_XTP_AUXK_RX_OS_FLDMASK_LEN                                  4

#define DP_PHY_DIG_GLB_DA_REG_00 (0xA0)
#define XTP_GLB_SPLL_POSTDIV_EN_FLDMASK                                 0x1
#define XTP_GLB_SPLL_POSTDIV_EN_FLDMASK_POS                             0
#define XTP_GLB_SPLL_POSTDIV_EN_FLDMASK_LEN                             1

#define XTP_GLB_TPLL0_PFD_OFFSET_EN_FLDMASK                             0x2
#define XTP_GLB_TPLL0_PFD_OFFSET_EN_FLDMASK_POS                         1
#define XTP_GLB_TPLL0_PFD_OFFSET_EN_FLDMASK_LEN                         1

#define XTP_GLB_TXPLL_HIKVCO_FLDMASK                                    0x4
#define XTP_GLB_TXPLL_HIKVCO_FLDMASK_POS                                2
#define XTP_GLB_TXPLL_HIKVCO_FLDMASK_LEN                                1

#define XTP_GLB_TPLL0_BC_RBR_FLDMASK                                    0x1f8
#define XTP_GLB_TPLL0_BC_RBR_FLDMASK_POS                                3
#define XTP_GLB_TPLL0_BC_RBR_FLDMASK_LEN                                6

#define XTP_GLB_TPLL0_BC_HBR_FLDMASK                                    0x7e00
#define XTP_GLB_TPLL0_BC_HBR_FLDMASK_POS                                9
#define XTP_GLB_TPLL0_BC_HBR_FLDMASK_LEN                                6

#define XTP_GLB_TPLL0_BC_HBR2_FLDMASK                                   0x1f8000
#define XTP_GLB_TPLL0_BC_HBR2_FLDMASK_POS                               15
#define XTP_GLB_TPLL0_BC_HBR2_FLDMASK_LEN                               6

#define XTP_GLB_TPLL0_BC_HBR3_FLDMASK                                   0x7e00000
#define XTP_GLB_TPLL0_BC_HBR3_FLDMASK_POS                               21
#define XTP_GLB_TPLL0_BC_HBR3_FLDMASK_LEN                               6

#define XTP_GLB_TXPLL_IC_RBR_FLDMASK                                    0xf8000000
#define XTP_GLB_TXPLL_IC_RBR_FLDMASK_POS                                27
#define XTP_GLB_TXPLL_IC_RBR_FLDMASK_LEN                                5

#define DP_PHY_DIG_GLB_DA_REG_01 (0xA4)
#define XTP_GLB_TXPLL_IC_HBR_FLDMASK                                      0x1f
#define XTP_GLB_TXPLL_IC_HBR_FLDMASK_POS                                  0
#define XTP_GLB_TXPLL_IC_HBR_FLDMASK_LEN                                  5

#define XTP_GLB_TXPLL_IC_HBR2_FLDMASK                                     0x1f00
#define XTP_GLB_TXPLL_IC_HBR2_FLDMASK_POS                                 8
#define XTP_GLB_TXPLL_IC_HBR2_FLDMASK_LEN                                 5

#define XTP_GLB_TXPLL_IC_HBR3_FLDMASK                                     0x1f0000
#define XTP_GLB_TXPLL_IC_HBR3_FLDMASK_POS                                 16
#define XTP_GLB_TXPLL_IC_HBR3_FLDMASK_LEN                               5

#define DP_PHY_DIG_GLB_DA_REG_02 (0xA8)
#define XTP_GLB_TPLL0_BR_RBR_FLDMASK                                    0x1f
#define XTP_GLB_TPLL0_BR_RBR_FLDMASK_POS                                0
#define XTP_GLB_TPLL0_BR_RBR_FLDMASK_LEN                                5

#define XTP_GLB_TPLL0_BR_HBR_FLDMASK                                    0x3e0
#define XTP_GLB_TPLL0_BR_HBR_FLDMASK_POS                                5
#define XTP_GLB_TPLL0_BR_HBR_FLDMASK_LEN                                5

#define XTP_GLB_TPLL0_BR_HBR2_FLDMASK                                   0x7c00
#define XTP_GLB_TPLL0_BR_HBR2_FLDMASK_POS                               10
#define XTP_GLB_TPLL0_BR_HBR2_FLDMASK_LEN                               5

#define XTP_GLB_TPLL0_BR_HBR3_FLDMASK                                   0xf8000
#define XTP_GLB_TPLL0_BR_HBR3_FLDMASK_POS                               15
#define XTP_GLB_TPLL0_BR_HBR3_FLDMASK_LEN                               5

#define XTP_GLB_TXPLL_IR_RBR_FLDMASK                                    0x1f00000
#define XTP_GLB_TXPLL_IR_RBR_FLDMASK_POS                                20
#define XTP_GLB_TXPLL_IR_RBR_FLDMASK_LEN                                5

#define XTP_GLB_TXPLL_IR_HBR_FLDMASK                                    0x3e000000
#define XTP_GLB_TXPLL_IR_HBR_FLDMASK_POS                                25
#define XTP_GLB_TXPLL_IR_HBR_FLDMASK_LEN                                5

#define DP_PHY_DIG_GLB_DA_REG_03 (0xAC)
#define XTP_GLB_TXPLL_IR_HBR2_FLDMASK                                     0x1f
#define XTP_GLB_TXPLL_IR_HBR2_FLDMASK_POS                                 0
#define XTP_GLB_TXPLL_IR_HBR2_FLDMASK_LEN                                 5

#define XTP_GLB_TXPLL_IR_HBR3_FLDMASK                                     0x1f00
#define XTP_GLB_TXPLL_IR_HBR3_FLDMASK_POS                               8
#define XTP_GLB_TXPLL_IR_HBR3_FLDMASK_LEN                               5

#define DP_PHY_DIG_GLB_DA_REG_04 (0xB0)
#define XTP_GLB_TPLL0_BP2_RBR_FLDMASK                                   0x3
#define XTP_GLB_TPLL0_BP2_RBR_FLDMASK_POS                               0
#define XTP_GLB_TPLL0_BP2_RBR_FLDMASK_LEN                               2

#define XTP_GLB_TPLL0_BP2_HBR_FLDMASK                                   0xc
#define XTP_GLB_TPLL0_BP2_HBR_FLDMASK_POS                               2
#define XTP_GLB_TPLL0_BP2_HBR_FLDMASK_LEN                               2

#define XTP_GLB_TPLL0_BP2_HBR2_FLDMASK                                  0x30
#define XTP_GLB_TPLL0_BP2_HBR2_FLDMASK_POS                              4
#define XTP_GLB_TPLL0_BP2_HBR2_FLDMASK_LEN                              2

#define XTP_GLB_TPLL0_BP2_HBR3_FLDMASK                                  0xc0
#define XTP_GLB_TPLL0_BP2_HBR3_FLDMASK_POS                              6
#define XTP_GLB_TPLL0_BP2_HBR3_FLDMASK_LEN                              2

#define XTP_GLB_TXPLL_BAND_RBR_FLDMASK                                  0x3ff00
#define XTP_GLB_TXPLL_BAND_RBR_FLDMASK_POS                              8
#define XTP_GLB_TXPLL_BAND_RBR_FLDMASK_LEN                                10

#define DP_PHY_DIG_GLB_DA_REG_05                                          (0xB4)
#define XTP_GLB_TXPLL_BAND_HBR_FLDMASK                                    0x3ff
#define XTP_GLB_TXPLL_BAND_HBR_FLDMASK_POS                                0
#define XTP_GLB_TXPLL_BAND_HBR_FLDMASK_LEN                                10

#define XTP_GLB_TXPLL_BAND_HBR2_FLDMASK                                   0x3ff0000
#define XTP_GLB_TXPLL_BAND_HBR2_FLDMASK_POS                               16
#define XTP_GLB_TXPLL_BAND_HBR2_FLDMASK_LEN                               10

#define DP_PHY_DIG_GLB_DA_REG_06                                          (0xB8)
#define XTP_GLB_TXPLL_BAND_HBR3_FLDMASK                                   0x3ff
#define XTP_GLB_TXPLL_BAND_HBR3_FLDMASK_POS                               0
#define XTP_GLB_TXPLL_BAND_HBR3_FLDMASK_LEN                               10

#define XTP_GLB_TXPLL_FBKSEL_RBR_FLDMASK                                  0x400
#define XTP_GLB_TXPLL_FBKSEL_RBR_FLDMASK_POS                              10
#define XTP_GLB_TXPLL_FBKSEL_RBR_FLDMASK_LEN                              1

#define XTP_GLB_TXPLL_FBKSEL_HBR_FLDMASK                                  0x800
#define XTP_GLB_TXPLL_FBKSEL_HBR_FLDMASK_POS                              11
#define XTP_GLB_TXPLL_FBKSEL_HBR_FLDMASK_LEN                              1

#define XTP_GLB_TXPLL_FBKSEL_HBR2_FLDMASK                                 0x1000
#define XTP_GLB_TXPLL_FBKSEL_HBR2_FLDMASK_POS                             12
#define XTP_GLB_TXPLL_FBKSEL_HBR2_FLDMASK_LEN                             1

#define XTP_GLB_TXPLL_FBKSEL_HBR3_FLDMASK                                 0x2000
#define XTP_GLB_TXPLL_FBKSEL_HBR3_FLDMASK_POS                             13
#define XTP_GLB_TXPLL_FBKSEL_HBR3_FLDMASK_LEN                             1

#define DP_PHY_DIG_GLB_DA_REG_07                                          (0xBC)
#define XTP_GLB_TXPLL_FBKDIV_RBR_FLDMASK                                  0xffffffff
#define XTP_GLB_TXPLL_FBKDIV_RBR_FLDMASK_POS                              0
#define XTP_GLB_TXPLL_FBKDIV_RBR_FLDMASK_LEN                              32

#define DP_PHY_DIG_GLB_DA_REG_08                                          (0xC0)
#define XTP_GLB_TXPLL_FBKDIV_HBR_FLDMASK                                  0xffffffff
#define XTP_GLB_TXPLL_FBKDIV_HBR_FLDMASK_POS                              0
#define XTP_GLB_TXPLL_FBKDIV_HBR_FLDMASK_LEN                              32

#define DP_PHY_DIG_GLB_DA_REG_09                                          (0xC4)
#define XTP_GLB_TXPLL_FBKDIV_HBR2_FLDMASK                                 0xffffffff
#define XTP_GLB_TXPLL_FBKDIV_HBR2_FLDMASK_POS                             0
#define XTP_GLB_TXPLL_FBKDIV_HBR2_FLDMASK_LEN                             32

#define DP_PHY_DIG_GLB_DA_REG_10                                          (0xC8)
#define XTP_GLB_TXPLL_FBKDIV_HBR3_FLDMASK                                 0xffffffff
#define XTP_GLB_TXPLL_FBKDIV_HBR3_FLDMASK_POS                             0
#define XTP_GLB_TXPLL_FBKDIV_HBR3_FLDMASK_LEN                             32

#define DP_PHY_DIG_GLB_DA_REG_11                                          (0xCC)
#define XTP_GLB_TXPLL_FBKDIV_32_RBR_FLDMASK                               0x1
#define XTP_GLB_TXPLL_FBKDIV_32_RBR_FLDMASK_POS                           0
#define XTP_GLB_TXPLL_FBKDIV_32_RBR_FLDMASK_LEN                           1

#define XTP_GLB_TXPLL_FBKDIV_32_HBR_FLDMASK                               0x2
#define XTP_GLB_TXPLL_FBKDIV_32_HBR_FLDMASK_POS                           1
#define XTP_GLB_TXPLL_FBKDIV_32_HBR_FLDMASK_LEN                           1

#define XTP_GLB_TXPLL_FBKDIV_32_HBR2_FLDMASK                              0x4
#define XTP_GLB_TXPLL_FBKDIV_32_HBR2_FLDMASK_POS                          2
#define XTP_GLB_TXPLL_FBKDIV_32_HBR2_FLDMASK_LEN                          1

#define XTP_GLB_TXPLL_FBKDIV_32_HBR3_FLDMASK                              0x8
#define XTP_GLB_TXPLL_FBKDIV_32_HBR3_FLDMASK_POS                        3
#define XTP_GLB_TXPLL_FBKDIV_32_HBR3_FLDMASK_LEN                        1

#define XTP_GLB_TPLL0_PREDIV_RBR_FLDMASK                                0x30
#define XTP_GLB_TPLL0_PREDIV_RBR_FLDMASK_POS                            4
#define XTP_GLB_TPLL0_PREDIV_RBR_FLDMASK_LEN                            2

#define XTP_GLB_TPLL0_PREDIV_HBR_FLDMASK                                0xc0
#define XTP_GLB_TPLL0_PREDIV_HBR_FLDMASK_POS                            6
#define XTP_GLB_TPLL0_PREDIV_HBR_FLDMASK_LEN                            2

#define XTP_GLB_TPLL0_PREDIV_HBR2_FLDMASK                               0x300
#define XTP_GLB_TPLL0_PREDIV_HBR2_FLDMASK_POS                           8
#define XTP_GLB_TPLL0_PREDIV_HBR2_FLDMASK_LEN                           2

#define XTP_GLB_TPLL0_PREDIV_HBR3_FLDMASK                               0xc00
#define XTP_GLB_TPLL0_PREDIV_HBR3_FLDMASK_POS                           10
#define XTP_GLB_TPLL0_PREDIV_HBR3_FLDMASK_LEN                           2

#define XTP_GLB_TXPLL_KBAND_PREDIV_RBR_FLDMASK                          0x3000
#define XTP_GLB_TXPLL_KBAND_PREDIV_RBR_FLDMASK_POS                      12
#define XTP_GLB_TXPLL_KBAND_PREDIV_RBR_FLDMASK_LEN                        2

#define XTP_GLB_TXPLL_KBAND_PREDIV_HBR_FLDMASK                            0xc000
#define XTP_GLB_TXPLL_KBAND_PREDIV_HBR_FLDMASK_POS                        14
#define XTP_GLB_TXPLL_KBAND_PREDIV_HBR_FLDMASK_LEN                        2

#define XTP_GLB_TXPLL_KBAND_PREDIV_HBR2_FLDMASK                           0x30000
#define XTP_GLB_TXPLL_KBAND_PREDIV_HBR2_FLDMASK_POS                       16
#define XTP_GLB_TXPLL_KBAND_PREDIV_HBR2_FLDMASK_LEN                       2

#define XTP_GLB_TXPLL_KBAND_PREDIV_HBR3_FLDMASK                           0xc0000
#define XTP_GLB_TXPLL_KBAND_PREDIV_HBR3_FLDMASK_POS                       18
#define XTP_GLB_TXPLL_KBAND_PREDIV_HBR3_FLDMASK_LEN                       2

#define XTP_GLB_TXPLL_IBAND_FIX_EN_RBR_FLDMASK                            0x100000
#define XTP_GLB_TXPLL_IBAND_FIX_EN_RBR_FLDMASK_POS                        20
#define XTP_GLB_TXPLL_IBAND_FIX_EN_RBR_FLDMASK_LEN                        1

#define XTP_GLB_TXPLL_IBAND_FIX_EN_HBR_FLDMASK                            0x200000
#define XTP_GLB_TXPLL_IBAND_FIX_EN_HBR_FLDMASK_POS                        21
#define XTP_GLB_TXPLL_IBAND_FIX_EN_HBR_FLDMASK_LEN                        1

#define XTP_GLB_TXPLL_IBAND_FIX_EN_HBR2_FLDMASK                           0x400000
#define XTP_GLB_TXPLL_IBAND_FIX_EN_HBR2_FLDMASK_POS                       22
#define XTP_GLB_TXPLL_IBAND_FIX_EN_HBR2_FLDMASK_LEN                       1

#define XTP_GLB_TXPLL_IBAND_FIX_EN_HBR3_FLDMASK                           0x800000
#define XTP_GLB_TXPLL_IBAND_FIX_EN_HBR3_FLDMASK_POS                       23
#define XTP_GLB_TXPLL_IBAND_FIX_EN_HBR3_FLDMASK_LEN                       1

#define DP_PHY_DIG_GLB_DA_REG_12                                          (0xD0)
#define XTP_GLB_TXPLL_SSC_DELTA1_RBR_FLDMASK                              0xffff
#define XTP_GLB_TXPLL_SSC_DELTA1_RBR_FLDMASK_POS                          0
#define XTP_GLB_TXPLL_SSC_DELTA1_RBR_FLDMASK_LEN                          16

#define XTP_GLB_TXPLL_SSC_DELTA1_HBR_FLDMASK                              0xffff0000
#define XTP_GLB_TXPLL_SSC_DELTA1_HBR_FLDMASK_POS                          16
#define XTP_GLB_TXPLL_SSC_DELTA1_HBR_FLDMASK_LEN                          16

#define DP_PHY_DIG_GLB_DA_REG_13                                          (0xD4)
#define XTP_GLB_TXPLL_SSC_DELTA1_HBR2_FLDMASK                             0xffff
#define XTP_GLB_TXPLL_SSC_DELTA1_HBR2_FLDMASK_POS                         0
#define XTP_GLB_TXPLL_SSC_DELTA1_HBR2_FLDMASK_LEN                         16

#define XTP_GLB_TXPLL_SSC_DELTA1_HBR3_FLDMASK                             0xffff0000
#define XTP_GLB_TXPLL_SSC_DELTA1_HBR3_FLDMASK_POS                         16
#define XTP_GLB_TXPLL_SSC_DELTA1_HBR3_FLDMASK_LEN                         16

#define DP_PHY_DIG_GLB_DA_REG_14                                          (0xD8)
#define XTP_GLB_TXPLL_SSC_DELTA_RBR_FLDMASK                               0xffff
#define XTP_GLB_TXPLL_SSC_DELTA_RBR_FLDMASK_POS                           0
#define XTP_GLB_TXPLL_SSC_DELTA_RBR_FLDMASK_LEN                           16

#define XTP_GLB_TXPLL_SSC_DELTA_HBR_FLDMASK                               0xffff0000
#define XTP_GLB_TXPLL_SSC_DELTA_HBR_FLDMASK_POS                           16
#define XTP_GLB_TXPLL_SSC_DELTA_HBR_FLDMASK_LEN                           16

#define DP_PHY_DIG_GLB_DA_REG_15                                          (0xDC)
#define XTP_GLB_TXPLL_SSC_DELTA_HBR2_FLDMASK                              0xffff
#define XTP_GLB_TXPLL_SSC_DELTA_HBR2_FLDMASK_POS                          0
#define XTP_GLB_TXPLL_SSC_DELTA_HBR2_FLDMASK_LEN                          16

#define XTP_GLB_TXPLL_SSC_DELTA_HBR3_FLDMASK                              0xffff0000
#define XTP_GLB_TXPLL_SSC_DELTA_HBR3_FLDMASK_POS                        16
#define XTP_GLB_TXPLL_SSC_DELTA_HBR3_FLDMASK_LEN                        16

#define DP_PHY_DIG_GLB_DA_REG_16 (0xE0)
#define XTP_GLB_TPLL0_BP_RBR_FLDMASK                                    0x1f
#define XTP_GLB_TPLL0_BP_RBR_FLDMASK_POS                                0
#define XTP_GLB_TPLL0_BP_RBR_FLDMASK_LEN                                5

#define XTP_GLB_TPLL0_BP_HBR_FLDMASK                                    0x3e0
#define XTP_GLB_TPLL0_BP_HBR_FLDMASK_POS                                5
#define XTP_GLB_TPLL0_BP_HBR_FLDMASK_LEN                                5

#define XTP_GLB_TPLL0_BP_HBR2_FLDMASK                                   0x7c00
#define XTP_GLB_TPLL0_BP_HBR2_FLDMASK_POS                               10
#define XTP_GLB_TPLL0_BP_HBR2_FLDMASK_LEN                               5

#define XTP_GLB_TPLL0_BP_HBR3_FLDMASK                                   0xf8000
#define XTP_GLB_TPLL0_BP_HBR3_FLDMASK_POS                               15
#define XTP_GLB_TPLL0_BP_HBR3_FLDMASK_LEN                               5

#define XTP_GLB_TPLL1_SYNC_CK_DIV_RBR_FLDMASK                           0x100000
#define XTP_GLB_TPLL1_SYNC_CK_DIV_RBR_FLDMASK_POS                       20
#define XTP_GLB_TPLL1_SYNC_CK_DIV_RBR_FLDMASK_LEN                       1

#define XTP_GLB_TPLL1_SYNC_CK_DIV_HBR_FLDMASK                           0x200000
#define XTP_GLB_TPLL1_SYNC_CK_DIV_HBR_FLDMASK_POS                       21
#define XTP_GLB_TPLL1_SYNC_CK_DIV_HBR_FLDMASK_LEN                       1

#define XTP_GLB_TPLL1_SYNC_CK_DIV_HBR2_FLDMASK                          0x400000
#define XTP_GLB_TPLL1_SYNC_CK_DIV_HBR2_FLDMASK_POS                      22
#define XTP_GLB_TPLL1_SYNC_CK_DIV_HBR2_FLDMASK_LEN                      1

#define XTP_GLB_TPLL1_SYNC_CK_DIV_HBR3_FLDMASK                          0x800000
#define XTP_GLB_TPLL1_SYNC_CK_DIV_HBR3_FLDMASK_POS                      23
#define XTP_GLB_TPLL1_SYNC_CK_DIV_HBR3_FLDMASK_LEN                      1

#define XTP_GLB_TPLL0_SYNC_CK_EN_RBR_FLDMASK                            0x3000000
#define XTP_GLB_TPLL0_SYNC_CK_EN_RBR_FLDMASK_POS                        24
#define XTP_GLB_TPLL0_SYNC_CK_EN_RBR_FLDMASK_LEN                        2

#define XTP_GLB_TPLL0_SYNC_CK_EN_HBR_FLDMASK                            0xc000000
#define XTP_GLB_TPLL0_SYNC_CK_EN_HBR_FLDMASK_POS                        26
#define XTP_GLB_TPLL0_SYNC_CK_EN_HBR_FLDMASK_LEN                        2

#define XTP_GLB_TPLL0_SYNC_CK_EN_HBR2_FLDMASK                           0x30000000
#define XTP_GLB_TPLL0_SYNC_CK_EN_HBR2_FLDMASK_POS                       28
#define XTP_GLB_TPLL0_SYNC_CK_EN_HBR2_FLDMASK_LEN                       2

#define XTP_GLB_TPLL0_SYNC_CK_EN_HBR3_FLDMASK                           0xc0000000
#define XTP_GLB_TPLL0_SYNC_CK_EN_HBR3_FLDMASK_POS                       30
#define XTP_GLB_TPLL0_SYNC_CK_EN_HBR3_FLDMASK_LEN                       2

#define DP_PHY_DIG_TX_CTL_3 (0xE4)
#define TCYC_TX_LFPS_SETUP_FLDMASK                                      0xffff
#define TCYC_TX_LFPS_SETUP_FLDMASK_POS                                  0
#define TCYC_TX_LFPS_SETUP_FLDMASK_LEN                                  16

#define TCYC_TX_LFPS_SILENCE_FLDMASK                                    0xffff0000
#define TCYC_TX_LFPS_SILENCE_FLDMASK_POS                                16
#define TCYC_TX_LFPS_SILENCE_FLDMASK_LEN                                16

#define DP_PHY_DIG_PLL_CTL_7 (0xE8)
#define TPLL1_TCYC_PLL_DIG_EN_FLDMASK                                   0xffff
#define TPLL1_TCYC_PLL_DIG_EN_FLDMASK_POS                               0
#define TPLL1_TCYC_PLL_DIG_EN_FLDMASK_LEN                               16

#define TPLL1_TCYC_PLL_RDY_FLDMASK                                      0xffff0000
#define TPLL1_TCYC_PLL_RDY_FLDMASK_POS                                  16
#define TPLL1_TCYC_PLL_RDY_FLDMASK_LEN                                  16

#define DP_PHY_DIG_PLL_CTL_8 (0xEC)
#define TPLL0_TCYC_PLL_RDY_PASV_FLDMASK                                 0xffff
#define TPLL0_TCYC_PLL_RDY_PASV_FLDMASK_POS                             0
#define TPLL0_TCYC_PLL_RDY_PASV_FLDMASK_LEN                             16

#define TPLL0_TCYC_PLL_SSC_EN_FLDMASK                                   0xffff0000
#define TPLL0_TCYC_PLL_SSC_EN_FLDMASK_POS                               16
#define TPLL0_TCYC_PLL_SSC_EN_FLDMASK_LEN                               16

#define DP_PHY_DIG_PLL_CTL_9 (0xF0)
#define FORCE_TPLL1_ON_EN_FLDMASK                                       0x1
#define FORCE_TPLL1_ON_EN_FLDMASK_POS                                   0
#define FORCE_TPLL1_ON_EN_FLDMASK_LEN                                   1

#define FORCE_TPLL1_ON_VAL_FLDMASK                                      0x2
#define FORCE_TPLL1_ON_VAL_FLDMASK_POS                                  1
#define FORCE_TPLL1_ON_VAL_FLDMASK_LEN                                  1

#define FORCE_TPLL1_RDY_EN_FLDMASK                                      0x4
#define FORCE_TPLL1_RDY_EN_FLDMASK_POS                                  2
#define FORCE_TPLL1_RDY_EN_FLDMASK_LEN                                  1

#define FORCE_TPLL1_RDY_VAL_FLDMASK                                     0x8
#define FORCE_TPLL1_RDY_VAL_FLDMASK_POS                                 3
#define FORCE_TPLL1_RDY_VAL_FLDMASK_LEN                                 1

#define FORCE_TPLL1_DIG_EN_FLDMASK                                      0x10
#define FORCE_TPLL1_DIG_EN_FLDMASK_POS                                  4
#define FORCE_TPLL1_DIG_EN_FLDMASK_LEN                                  1

#define FORCE_TPLL1_DIG_EN_VAL_FLDMASK                                  0x20
#define FORCE_TPLL1_DIG_EN_VAL_FLDMASK_POS                              5
#define FORCE_TPLL1_DIG_EN_VAL_FLDMASK_LEN                              1

#define DP_CKCFG_MODE (0xF4)
#define CKCFG_MODE_SEL_FLDMASK                                          0x3
#define CKCFG_MODE_SEL_FLDMASK_POS                                      0
#define CKCFG_MODE_SEL_FLDMASK_LEN                                      2

/*-----------------------------------------------------*/
#define MAINLINK_CTRL (0x00)
#define DP_TX_DPTXPHY_MODE_FLDMASK                                        0x7
#define DP_TX_DPTXPHY_MODE_FLDMASK_POS                                    0
#define DP_TX_DPTXPHY_MODE_FLDMASK_LEN                                    3

#define DP_TX_SCRAMBLE_EN_FLDMASK                                         0x8
#define DP_TX_SCRAMBLE_EN_FLDMASK_POS                                     3
#define DP_TX_SCRAMBLE_EN_FLDMASK_LEN                                     1

#define DP_TX_HBR2PATLEN_FLDMASK                                          0x3fff0
#define DP_TX_HBR2PATLEN_FLDMASK_POS                                      4
#define DP_TX_HBR2PATLEN_FLDMASK_LEN                                      14

#define DP_TX_TX_CNT_EN_FLDMASK                                           0x100000
#define DP_TX_TX_CNT_EN_FLDMASK_POS                                       20
#define DP_TX_TX_CNT_EN_FLDMASK_LEN                                       1

#define DP_TX_TX_CNT_CLR_FLDMASK                                          0x200000
#define DP_TX_TX_CNT_CLR_FLDMASK_POS                                      21
#define DP_TX_TX_CNT_CLR_FLDMASK_LEN                                      1

#define DP_TX_MAINLINK_BYPASS_FLDMASK                                     0x400000
#define DP_TX_MAINLINK_BYPASS_FLDMASK_POS                                 22
#define DP_TX_MAINLINK_BYPASS_FLDMASK_LEN                                 1

#define DP_TX_MAINLINK_ENABLE_FLDMASK                                     0x800000
#define DP_TX_MAINLINK_ENABLE_FLDMASK_POS                                 23
#define DP_TX_MAINLINK_ENABLE_FLDMASK_LEN                                 1

#define DP_TX_TFIFO_ENDIAN_FLDMASK                                        0x1000000
#define DP_TX_TFIFO_ENDIAN_FLDMASK_POS                                  24
#define DP_TX_TFIFO_ENDIAN_FLDMASK_LEN                                  1

#define DP_TX_LN_CK_INV_FLDMASK                                         0x2000000
#define DP_TX_LN_CK_INV_FLDMASK_POS                                     25
#define DP_TX_LN_CK_INV_FLDMASK_LEN                                     1

#define SCRAMBLE_CTRL (0x04)
#define DP_TX_LFSRSEED_FLDMASK                                          0xffff
#define DP_TX_LFSRSEED_FLDMASK_POS                                        0
#define DP_TX_LFSRSEED_FLDMASK_LEN                                        16

#define DP_TX_LFSR_RST_SYMB_FLDMASK                                       0x1ff0000
#define DP_TX_LFSR_RST_SYMB_FLDMASK_POS                                   16
#define DP_TX_LFSR_RST_SYMB_FLDMASK_LEN                                   9

#define DP_TX_LFSR_RST_COND_FLDMASK                                       0x70000000
#define DP_TX_LFSR_RST_COND_FLDMASK_POS                                   28
#define DP_TX_LFSR_RST_COND_FLDMASK_LEN                                   3

#define PATTERN_GEN_0                                                     (0x08)
#define DP_TX_PRBS7_EN_FLDMASK                                            0x1
#define DP_TX_PRBS7_EN_FLDMASK_POS                                        0
#define DP_TX_PRBS7_EN_FLDMASK_LEN                                        1

#define DP_TX_LOOPPAT_EN_FLDMASK                                          0x2
#define DP_TX_LOOPPAT_EN_FLDMASK_POS                                      1
#define DP_TX_LOOPPAT_EN_FLDMASK_LEN                                      1

#define DP_TX_ERR_EN_FLDMASK                                              0xffff0000
#define DP_TX_ERR_EN_FLDMASK_POS                                          16
#define DP_TX_ERR_EN_FLDMASK_LEN                                          16

#define PATTERN_GEN_1                                                     (0x0C)
#define DP_TX_LOOPPAT_L_FLDMASK                                           0xffffffff
#define DP_TX_LOOPPAT_L_FLDMASK_POS                                       0
#define DP_TX_LOOPPAT_L_FLDMASK_LEN                                       32

#define PATTERN_GEN_2                                                     (0x10)
#define DP_TX_LOOPPAT_M_FLDMASK                                           0xffffffff
#define DP_TX_LOOPPAT_M_FLDMASK_POS                                       0
#define DP_TX_LOOPPAT_M_FLDMASK_LEN                                       32

#define PATTERN_GEN_3                                                     (0x14)
#define DP_TX_LOOPPAT_H_FLDMASK                                           0xffff
#define DP_TX_LOOPPAT_H_FLDMASK_POS                                       0
#define DP_TX_LOOPPAT_H_FLDMASK_LEN                                       16

#define DRIVING_FORCE                                                     (0x18)
#define DP_TX_FORCE_VOLT_SWING_EN_FLDMASK                                 0x1
#define DP_TX_FORCE_VOLT_SWING_EN_FLDMASK_POS                             0
#define DP_TX_FORCE_VOLT_SWING_EN_FLDMASK_LEN                             1

#define DP_TX_FORCE_VOLT_SWING_VAL_FLDMASK                                0x6
#define DP_TX_FORCE_VOLT_SWING_VAL_FLDMASK_POS                            1
#define DP_TX_FORCE_VOLT_SWING_VAL_FLDMASK_LEN                            2

#define DP_TX_FORCE_PRE_EMPH_EN_FLDMASK                                   0x10
#define DP_TX_FORCE_PRE_EMPH_EN_FLDMASK_POS                               4
#define DP_TX_FORCE_PRE_EMPH_EN_FLDMASK_LEN                               1

#define DP_TX_FORCE_PRE_EMPH_VAL_FLDMASK                                  0x60
#define DP_TX_FORCE_PRE_EMPH_VAL_FLDMASK_POS                              5
#define DP_TX_FORCE_PRE_EMPH_VAL_FLDMASK_LEN                              2

#define LANE_TIMING                                                       (0x1C)
#define XTP_LN_TX_CMKP_EN_FLDMASK                                         0x1
#define XTP_LN_TX_CMKP_EN_FLDMASK_POS                                     0
#define XTP_LN_TX_CMKP_EN_FLDMASK_LEN                                     1

#define XTP_LN_TX_BIAS_EN_FLDMASK                                         0x2
#define XTP_LN_TX_BIAS_EN_FLDMASK_POS                                     1
#define XTP_LN_TX_BIAS_EN_FLDMASK_LEN                                     1

#define XTP_LN_TX_DRV_EN_FLDMASK                                          0x4
#define XTP_LN_TX_DRV_EN_FLDMASK_POS                                      2
#define XTP_LN_TX_DRV_EN_FLDMASK_LEN                                      1

#define XTP_LN_TX_SER_EN_FLDMASK                                          0x8
#define XTP_LN_TX_SER_EN_FLDMASK_POS                                      3
#define XTP_LN_TX_SER_EN_FLDMASK_LEN                                      1

#define DP_TX_FORCE_READY_FLDMASK                                         0x10
#define DP_TX_FORCE_READY_FLDMASK_POS                                     4
#define DP_TX_FORCE_READY_FLDMASK_LEN                                   1

#define PHYA_DA_REG_0 (0x20)
#define XTP_LN_TX_ACJTAG_EN_FLDMASK                                     0x1
#define XTP_LN_TX_ACJTAG_EN_FLDMASK_POS                                 0
#define XTP_LN_TX_ACJTAG_EN_FLDMASK_LEN                                 1

#define XTP_LN_TX_ACJTAG_DATA_FLDMASK                                   0x2
#define XTP_LN_TX_ACJTAG_DATA_FLDMASK_POS                               1
#define XTP_LN_TX_ACJTAG_DATA_FLDMASK_LEN                               1

#define XTP_LN_TX_RXDET_EN_FLDMASK                                      0x4
#define XTP_LN_TX_RXDET_EN_FLDMASK_POS                                  2
#define XTP_LN_TX_RXDET_EN_FLDMASK_LEN                                  1

#define XTP_LN_TX_LFPS_EN_FLDMASK                                       0x8
#define XTP_LN_TX_LFPS_EN_FLDMASK_POS                                   3
#define XTP_LN_TX_LFPS_EN_FLDMASK_LEN                                   1

#define XTP_LN_TX_LFPS_FLDMASK                                          0x10
#define XTP_LN_TX_LFPS_FLDMASK_POS                                      4
#define XTP_LN_TX_LFPS_FLDMASK_LEN                                      1

#define PHYA_DA_REG_1 (0x24)
#define XTP_LN_TX_SER_LOADSEL_RBR_FLDMASK                               0x3
#define XTP_LN_TX_SER_LOADSEL_RBR_FLDMASK_POS                           0
#define XTP_LN_TX_SER_LOADSEL_RBR_FLDMASK_LEN                           2

#define XTP_LN_TX_SER_LOADSEL_HBR_FLDMASK                                 0xc
#define XTP_LN_TX_SER_LOADSEL_HBR_FLDMASK_POS                             2
#define XTP_LN_TX_SER_LOADSEL_HBR_FLDMASK_LEN                             2

#define XTP_LN_TX_SER_LOADSEL_HBR2_FLDMASK                                0x30
#define XTP_LN_TX_SER_LOADSEL_HBR2_FLDMASK_POS                            4
#define XTP_LN_TX_SER_LOADSEL_HBR2_FLDMASK_LEN                            2

#define XTP_LN_TX_SER_LOADSEL_HBR3_FLDMASK                                0xc0
#define XTP_LN_TX_SER_LOADSEL_HBR3_FLDMASK_POS                          6
#define XTP_LN_TX_SER_LOADSEL_HBR3_FLDMASK_LEN                          2

#define XTP_LN_TX_SER_DCC_EN_RBR_FLDMASK                                0x100
#define XTP_LN_TX_SER_DCC_EN_RBR_FLDMASK_POS                            8
#define XTP_LN_TX_SER_DCC_EN_RBR_FLDMASK_LEN                            1

#define XTP_LN_TX_SER_DCC_EN_HBR_FLDMASK                                0x200
#define XTP_LN_TX_SER_DCC_EN_HBR_FLDMASK_POS                            9
#define XTP_LN_TX_SER_DCC_EN_HBR_FLDMASK_LEN                            1

#define XTP_LN_TX_SER_DCC_EN_HBR2_FLDMASK                               0x400
#define XTP_LN_TX_SER_DCC_EN_HBR2_FLDMASK_POS                           10
#define XTP_LN_TX_SER_DCC_EN_HBR2_FLDMASK_LEN                           1

#define XTP_LN_TX_SER_DCC_EN_HBR3_FLDMASK                               0x800
#define XTP_LN_TX_SER_DCC_EN_HBR3_FLDMASK_POS                           11
#define XTP_LN_TX_SER_DCC_EN_HBR3_FLDMASK_LEN                           1

#define XTP_LN_TX_RSWN_EN_FLDMASK                                       0x1000
#define XTP_LN_TX_RSWN_EN_FLDMASK_POS                                   12
#define XTP_LN_TX_RSWN_EN_FLDMASK_LEN                                   1

#define DRIVING_PARAM_0 (0x2C)
#define XTP_LN_TX_LCTXCM1_SW0_PRE0_FLDMASK                              0x3f
#define XTP_LN_TX_LCTXCM1_SW0_PRE0_FLDMASK_POS                            0
#define XTP_LN_TX_LCTXCM1_SW0_PRE0_FLDMASK_LEN                            6

#define XTP_LN_TX_LCTXCM1_SW0_PRE1_FLDMASK                                0x3f00
#define XTP_LN_TX_LCTXCM1_SW0_PRE1_FLDMASK_POS                            8
#define XTP_LN_TX_LCTXCM1_SW0_PRE1_FLDMASK_LEN                            6

#define XTP_LN_TX_LCTXCM1_SW0_PRE2_FLDMASK                                0x3f0000
#define XTP_LN_TX_LCTXCM1_SW0_PRE2_FLDMASK_POS                            16
#define XTP_LN_TX_LCTXCM1_SW0_PRE2_FLDMASK_LEN                            6

#define XTP_LN_TX_LCTXCM1_SW0_PRE3_FLDMASK                                0x3f000000
#define XTP_LN_TX_LCTXCM1_SW0_PRE3_FLDMASK_POS                            24
#define XTP_LN_TX_LCTXCM1_SW0_PRE3_FLDMASK_LEN                            6

#define DRIVING_PARAM_1                                                   (0x30)
#define XTP_LN_TX_LCTXCM1_SW1_PRE0_FLDMASK                                0x3f
#define XTP_LN_TX_LCTXCM1_SW1_PRE0_FLDMASK_POS                            0
#define XTP_LN_TX_LCTXCM1_SW1_PRE0_FLDMASK_LEN                            6

#define XTP_LN_TX_LCTXCM1_SW1_PRE1_FLDMASK                                0x3f00
#define XTP_LN_TX_LCTXCM1_SW1_PRE1_FLDMASK_POS                            8
#define XTP_LN_TX_LCTXCM1_SW1_PRE1_FLDMASK_LEN                            6

#define XTP_LN_TX_LCTXCM1_SW1_PRE2_FLDMASK                                0x3f0000
#define XTP_LN_TX_LCTXCM1_SW1_PRE2_FLDMASK_POS                            16
#define XTP_LN_TX_LCTXCM1_SW1_PRE2_FLDMASK_LEN                            6

#define XTP_LN_TX_LCTXCM1_SW2_PRE0_FLDMASK                                0x3f000000
#define XTP_LN_TX_LCTXCM1_SW2_PRE0_FLDMASK_POS                            24
#define XTP_LN_TX_LCTXCM1_SW2_PRE0_FLDMASK_LEN                            6

#define DRIVING_PARAM_2                                                   (0x34)
#define XTP_LN_TX_LCTXCM1_SW2_PRE1_FLDMASK                                0x3f
#define XTP_LN_TX_LCTXCM1_SW2_PRE1_FLDMASK_POS                            0
#define XTP_LN_TX_LCTXCM1_SW2_PRE1_FLDMASK_LEN                            6

#define XTP_LN_TX_LCTXCM1_SW3_PRE0_FLDMASK                                0x3f00
#define XTP_LN_TX_LCTXCM1_SW3_PRE0_FLDMASK_POS                            8
#define XTP_LN_TX_LCTXCM1_SW3_PRE0_FLDMASK_LEN                            6

#define DRIVING_PARAM_3                                                   (0x38)
#define XTP_LN_TX_LCTXC0_SW0_PRE0_FLDMASK                                 0x3f
#define XTP_LN_TX_LCTXC0_SW0_PRE0_FLDMASK_POS                             0
#define XTP_LN_TX_LCTXC0_SW0_PRE0_FLDMASK_LEN                             6

#define XTP_LN_TX_LCTXC0_SW0_PRE1_FLDMASK                                 0x3f00
#define XTP_LN_TX_LCTXC0_SW0_PRE1_FLDMASK_POS                             8
#define XTP_LN_TX_LCTXC0_SW0_PRE1_FLDMASK_LEN                             6

#define XTP_LN_TX_LCTXC0_SW0_PRE2_FLDMASK                                 0x3f0000
#define XTP_LN_TX_LCTXC0_SW0_PRE2_FLDMASK_POS                             16
#define XTP_LN_TX_LCTXC0_SW0_PRE2_FLDMASK_LEN                             6

#define XTP_LN_TX_LCTXC0_SW0_PRE3_FLDMASK                                 0x3f000000
#define XTP_LN_TX_LCTXC0_SW0_PRE3_FLDMASK_POS                             24
#define XTP_LN_TX_LCTXC0_SW0_PRE3_FLDMASK_LEN                             6

#define DRIVING_PARAM_4                                                   (0x3C)
#define XTP_LN_TX_LCTXC0_SW1_PRE0_FLDMASK                                 0x3f
#define XTP_LN_TX_LCTXC0_SW1_PRE0_FLDMASK_POS                             0
#define XTP_LN_TX_LCTXC0_SW1_PRE0_FLDMASK_LEN                             6

#define XTP_LN_TX_LCTXC0_SW1_PRE1_FLDMASK                                 0x3f00
#define XTP_LN_TX_LCTXC0_SW1_PRE1_FLDMASK_POS                             8
#define XTP_LN_TX_LCTXC0_SW1_PRE1_FLDMASK_LEN                             6

#define XTP_LN_TX_LCTXC0_SW1_PRE2_FLDMASK                                 0x3f0000
#define XTP_LN_TX_LCTXC0_SW1_PRE2_FLDMASK_POS                             16
#define XTP_LN_TX_LCTXC0_SW1_PRE2_FLDMASK_LEN                             6

#define XTP_LN_TX_LCTXC0_SW2_PRE0_FLDMASK                                 0x3f000000
#define XTP_LN_TX_LCTXC0_SW2_PRE0_FLDMASK_POS                             24
#define XTP_LN_TX_LCTXC0_SW2_PRE0_FLDMASK_LEN                             6

#define DRIVING_PARAM_5                                                   (0x40)
#define XTP_LN_TX_LCTXC0_SW2_PRE1_FLDMASK                                 0x3f
#define XTP_LN_TX_LCTXC0_SW2_PRE1_FLDMASK_POS                             0
#define XTP_LN_TX_LCTXC0_SW2_PRE1_FLDMASK_LEN                             6

#define XTP_LN_TX_LCTXC0_SW3_PRE0_FLDMASK                                 0x3f00
#define XTP_LN_TX_LCTXC0_SW3_PRE0_FLDMASK_POS                             8
#define XTP_LN_TX_LCTXC0_SW3_PRE0_FLDMASK_LEN                             6

#define DRIVING_PARAM_6                                                   (0x44)
#define XTP_LN_TX_LCTXCP1_SW0_PRE0_FLDMASK                                0x3f
#define XTP_LN_TX_LCTXCP1_SW0_PRE0_FLDMASK_POS                            0
#define XTP_LN_TX_LCTXCP1_SW0_PRE0_FLDMASK_LEN                            6

#define XTP_LN_TX_LCTXCP1_SW0_PRE1_FLDMASK                                0x3f00
#define XTP_LN_TX_LCTXCP1_SW0_PRE1_FLDMASK_POS                            8
#define XTP_LN_TX_LCTXCP1_SW0_PRE1_FLDMASK_LEN                            6

#define XTP_LN_TX_LCTXCP1_SW0_PRE2_FLDMASK                                0x3f0000
#define XTP_LN_TX_LCTXCP1_SW0_PRE2_FLDMASK_POS                            16
#define XTP_LN_TX_LCTXCP1_SW0_PRE2_FLDMASK_LEN                            6

#define XTP_LN_TX_LCTXCP1_SW0_PRE3_FLDMASK                                0x3f000000
#define XTP_LN_TX_LCTXCP1_SW0_PRE3_FLDMASK_POS                            24
#define XTP_LN_TX_LCTXCP1_SW0_PRE3_FLDMASK_LEN                            6

#define DRIVING_PARAM_7                                                   (0x48)
#define XTP_LN_TX_LCTXCP1_SW1_PRE0_FLDMASK                                0x3f
#define XTP_LN_TX_LCTXCP1_SW1_PRE0_FLDMASK_POS                            0
#define XTP_LN_TX_LCTXCP1_SW1_PRE0_FLDMASK_LEN                            6

#define XTP_LN_TX_LCTXCP1_SW1_PRE1_FLDMASK                                0x3f00
#define XTP_LN_TX_LCTXCP1_SW1_PRE1_FLDMASK_POS                            8
#define XTP_LN_TX_LCTXCP1_SW1_PRE1_FLDMASK_LEN                            6

#define XTP_LN_TX_LCTXCP1_SW1_PRE2_FLDMASK                                0x3f0000
#define XTP_LN_TX_LCTXCP1_SW1_PRE2_FLDMASK_POS                            16
#define XTP_LN_TX_LCTXCP1_SW1_PRE2_FLDMASK_LEN                            6

#define XTP_LN_TX_LCTXCP1_SW2_PRE0_FLDMASK                                0x3f000000
#define XTP_LN_TX_LCTXCP1_SW2_PRE0_FLDMASK_POS                            24
#define XTP_LN_TX_LCTXCP1_SW2_PRE0_FLDMASK_LEN                            6

#define DRIVING_PARAM_8                                                   (0x4C)
#define XTP_LN_TX_LCTXCP1_SW2_PRE1_FLDMASK                                0x3f
#define XTP_LN_TX_LCTXCP1_SW2_PRE1_FLDMASK_POS                            0
#define XTP_LN_TX_LCTXCP1_SW2_PRE1_FLDMASK_LEN                            6

#define XTP_LN_TX_LCTXCP1_SW3_PRE0_FLDMASK                                0x3f00
#define XTP_LN_TX_LCTXCP1_SW3_PRE0_FLDMASK_POS                            8
#define XTP_LN_TX_LCTXCP1_SW3_PRE0_FLDMASK_LEN                            6

#define ML_PRBS7_CHK                                                      (0x50)
#define DP_TX_PRBS7_CHK_EN_FLDMASK                                        0x1
#define DP_TX_PRBS7_CHK_EN_FLDMASK_POS                                    0
#define DP_TX_PRBS7_CHK_EN_FLDMASK_LEN                                    1

#define DP_PHY_DIG_LANE_STATUS_00                                         (0x60)
#define RGS_DP_TX_TXBYTECNT_L_FLDMASK                                     0xffffffff
#define RGS_DP_TX_TXBYTECNT_L_FLDMASK_POS                                 0
#define RGS_DP_TX_TXBYTECNT_L_FLDMASK_LEN                                 32

#define DP_PHY_DIG_LANE_STATUS_01                                         (0x64)
#define RGS_DP_TX_TXBYTECNT_H_FLDMASK                                     0xffff
#define RGS_DP_TX_TXBYTECNT_H_FLDMASK_POS                                 0
#define RGS_DP_TX_TXBYTECNT_H_FLDMASK_LEN                                 16

#define ML_PRBS7_CHK_STATUS                                               (0x68)
#define RGS_DP_TX_PRBS7_CHK_LOCK_FLDMASK                                  0x1
#define RGS_DP_TX_PRBS7_CHK_LOCK_FLDMASK_POS                              0
#define RGS_DP_TX_PRBS7_CHK_LOCK_FLDMASK_LEN                              1

#define RGS_DP_TX_PRBS7_CHK_PASS_FLDMASK                                  0x2
#define RGS_DP_TX_PRBS7_CHK_PASS_FLDMASK_POS                              1
#define RGS_DP_TX_PRBS7_CHK_PASS_FLDMASK_LEN                              1

#define RGS_DP_TX_PRBS7_CHK_ERRCNT_FLDMASK                                0xffff0000
#define RGS_DP_TX_PRBS7_CHK_ERRCNT_FLDMASK_POS                            16
#define RGS_DP_TX_PRBS7_CHK_ERRCNT_FLDMASK_LEN                            16

#define PHYA_DA_REG_2_SPHY3 (0x80)
#define XTP_LN_SPEED_RBR_FLDMASK                                        0x7
#define XTP_LN_SPEED_RBR_FLDMASK_POS                                    0
#define XTP_LN_SPEED_RBR_FLDMASK_LEN                                    3

#define XTP_LN_SPEED_HBR_FLDMASK                                        0x38
#define XTP_LN_SPEED_HBR_FLDMASK_POS                                    3
#define XTP_LN_SPEED_HBR_FLDMASK_LEN                                    3

#define XTP_LN_SPEED_HBR2_FLDMASK                                       0x1c0
#define XTP_LN_SPEED_HBR2_FLDMASK_POS                                   6
#define XTP_LN_SPEED_HBR2_FLDMASK_LEN                                   3

#define XTP_LN_SPEED_HBR3_FLDMASK                                       0xe00
#define XTP_LN_SPEED_HBR3_FLDMASK_POS                                   9
#define XTP_LN_SPEED_HBR3_FLDMASK_LEN                                   3

#define XTP_LN_TPLL_SEL_RBR_FLDMASK                                     0x3000
#define XTP_LN_TPLL_SEL_RBR_FLDMASK_POS                                 12
#define XTP_LN_TPLL_SEL_RBR_FLDMASK_LEN                                 2

#define XTP_LN_TPLL_SEL_HBR_FLDMASK                                     0xc000
#define XTP_LN_TPLL_SEL_HBR_FLDMASK_POS                                 14
#define XTP_LN_TPLL_SEL_HBR_FLDMASK_LEN                                 2

#define XTP_LN_TPLL_SEL_HBR2_FLDMASK                                    0x30000
#define XTP_LN_TPLL_SEL_HBR2_FLDMASK_POS                                16
#define XTP_LN_TPLL_SEL_HBR2_FLDMASK_LEN                                2

#define XTP_LN_TPLL_SEL_HBR3_FLDMASK                                    0xc0000
#define XTP_LN_TPLL_SEL_HBR3_FLDMASK_POS                                18
#define XTP_LN_TPLL_SEL_HBR3_FLDMASK_LEN                                2

/*-----------------------------------------------------*/
//PHYD_ANA_GLB_SPHY3
#define DP_SPHY3_RG_XTP_GLB_03          (0x10)
#define RG_XTP_GLB_TPLL1_KBAND_KF_FLDMASK            0xC00
#define RG_XTP_GLB_TPLL1_KBAND_KF_FLDMASK_POS   10
#define RG_XTP_GLB_TPLL1_KBAND_KF_FLDMASK_LEN    2

#define DP_SPHY3_DA_XTP_GLB_FORCE_BYSPEED_00          (0x30)
#define DA_XTP_GLB_TPLL0_HSCK_DIV_FORCE_EN_FLDMASK            0x1
#define DA_XTP_GLB_TPLL0_HSCK_DIV_FORCE_EN_FLDMASK_POS   0
#define DA_XTP_GLB_TPLL0_HSCK_DIV_FORCE_EN_FLDMASK_LEN    1

#define DA_XTP_GLB_TPLL0_HSCK_DIV_FORCE_VAL_FLDMASK            0x6
#define DA_XTP_GLB_TPLL0_HSCK_DIV_FORCE_VAL_FLDMASK_POS   1
#define DA_XTP_GLB_TPLL0_HSCK_DIV_FORCE_VAL_FLDMASK_LEN    2

#define DA_XTP_GLB_TPLL0_LPF_RCLPF_BW_FORCE_EN_FLDMASK            0x8
#define DA_XTP_GLB_TPLL0_LPF_RCLPF_BW_FORCE_EN_FLDMASK_POS   3
#define DA_XTP_GLB_TPLL0_LPF_RCLPF_BW_FORCE_EN_FLDMASK_LEN    1

#define DA_XTP_GLB_TPLL0_LPF_RCLPF_BW_FORCE_VAL_FLDMASK            0x30
#define DA_XTP_GLB_TPLL0_LPF_RCLPF_BW_FORCE_VAL_FLDMASK_POS   4
#define DA_XTP_GLB_TPLL0_LPF_RCLPF_BW_FORCE_VAL_FLDMASK_LEN    2

#define DA_XTP_GLB_TPLL0_CHP_IBIAS_FORCE_EN_FLDMASK            0x40
#define DA_XTP_GLB_TPLL0_CHP_IBIAS_FORCE_EN_FLDMASK_POS   6
#define DA_XTP_GLB_TPLL0_CHP_IBIAS_FORCE_EN_FLDMASK_LEN    1

#define DA_XTP_GLB_TPLL0_CHP_IBIAS_FORCE_VAL_FLDMASK            0x3F80
#define DA_XTP_GLB_TPLL0_CHP_IBIAS_FORCE_VAL_FLDMASK_POS   7
#define DA_XTP_GLB_TPLL0_CHP_IBIAS_FORCE_VAL_FLDMASK_LEN    7

#define DA_XTP_GLB_TPLL0_BP2_FORCE_EN_FLDMASK            0x4000000
#define DA_XTP_GLB_TPLL0_BP2_FORCE_EN_FLDMASK_POS   26
#define DA_XTP_GLB_TPLL0_BP2_FORCE_EN_FLDMASK_LEN    1

#define DA_XTP_GLB_TPLL0_BP2_FORCE_VAL_FLDMASK            0x18000000
#define DA_XTP_GLB_TPLL0_BP2_FORCE_VAL_FLDMASK_POS   27
#define DA_XTP_GLB_TPLL0_BP2_FORCE_VAL_FLDMASK_LEN    2
/*-----------------------------------------------------*/
#define DP_TX_TOP_PWR_STATE (0x2000)
#define DP_PWR_STATE_FLDMASK                                              0x3
#define DP_PWR_STATE_FLDMASK_POS                                          0
#define DP_PWR_STATE_FLDMASK_LEN                                          2

#define DP_SCRAMB_EN_FLDMASK                                              0x4
#define DP_SCRAMB_EN_FLDMASK_POS                                          2
#define DP_SCRAMB_EN_FLDMASK_LEN                                          1

#define DP_DISP_RST_FLDMASK                                               0x8
#define DP_DISP_RST_FLDMASK_POS                                           3
#define DP_DISP_RST_FLDMASK_LEN                                           1

#define DP_TX_TOP_SWING_EMP                                               (0x2004)
#define DP_TX0_VOLT_SWING_FLDMASK                                         0x3
#define DP_TX0_VOLT_SWING_FLDMASK_POS                                     0
#define DP_TX0_VOLT_SWING_FLDMASK_LEN                                     2

#define DP_TX0_PRE_EMPH_FLDMASK                                           0xc
#define DP_TX0_PRE_EMPH_FLDMASK_POS                                       2
#define DP_TX0_PRE_EMPH_FLDMASK_LEN                                       2

#define DP_TX0_DATAK_FLDMASK                                              0xf0
#define DP_TX0_DATAK_FLDMASK_POS                                          4
#define DP_TX0_DATAK_FLDMASK_LEN                                          4

#define DP_TX1_VOLT_SWING_FLDMASK                                         0x300
#define DP_TX1_VOLT_SWING_FLDMASK_POS                                     8
#define DP_TX1_VOLT_SWING_FLDMASK_LEN                                     2

#define DP_TX1_PRE_EMPH_FLDMASK                                           0xc00
#define DP_TX1_PRE_EMPH_FLDMASK_POS                                       10
#define DP_TX1_PRE_EMPH_FLDMASK_LEN                                       2

#define DP_TX1_DATAK_FLDMASK                                              0xf000
#define DP_TX1_DATAK_FLDMASK_POS                                          12
#define DP_TX1_DATAK_FLDMASK_LEN                                          4

#define DP_TX2_VOLT_SWING_FLDMASK                                         0x30000
#define DP_TX2_VOLT_SWING_FLDMASK_POS                                     16
#define DP_TX2_VOLT_SWING_FLDMASK_LEN                                     2

#define DP_TX2_PRE_EMPH_FLDMASK                                           0xc0000
#define DP_TX2_PRE_EMPH_FLDMASK_POS                                       18
#define DP_TX2_PRE_EMPH_FLDMASK_LEN                                       2

#define DP_TX2_DATAK_FLDMASK                                              0xf00000
#define DP_TX2_DATAK_FLDMASK_POS                                          20
#define DP_TX2_DATAK_FLDMASK_LEN                                          4

#define DP_TX3_VOLT_SWING_FLDMASK                                         0x3000000
#define DP_TX3_VOLT_SWING_FLDMASK_POS                                     24
#define DP_TX3_VOLT_SWING_FLDMASK_LEN                                     2

#define DP_TX3_PRE_EMPH_FLDMASK                                           0xc000000
#define DP_TX3_PRE_EMPH_FLDMASK_POS                                       26
#define DP_TX3_PRE_EMPH_FLDMASK_LEN                                       2

#define DP_TX3_DATAK_FLDMASK                                              0xf0000000
#define DP_TX3_DATAK_FLDMASK_POS                                          28
#define DP_TX3_DATAK_FLDMASK_LEN                                        4

#define DP_TX_TOP_CLOCK_EN (0x2008)
#define DPTX_CKEN_FLDMASK                                               0xffff
#define DPTX_CKEN_FLDMASK_POS                                           0
#define DPTX_CKEN_FLDMASK_LEN                                           16

#define DP_TX_TOP_SW2_RESET (0x200c)
#define SW2_RST_B_FLDMASK                                               0xffff
#define SW2_RST_B_FLDMASK_POS                                           0
#define SW2_RST_B_FLDMASK_LEN                                           16

#define DP_TX_TOP_APB_WSTRB (0x2010)
#define APB_WSTRB_FLDMASK                                               0xf
#define APB_WSTRB_FLDMASK_POS                                             0
#define APB_WSTRB_FLDMASK_LEN                                             4

#define APB_WSTRB_EN_FLDMASK                                              0x10
#define APB_WSTRB_EN_FLDMASK_POS                                          4
#define APB_WSTRB_EN_FLDMASK_LEN                                          1

#define DP_TX_TOP_RESERVED                                                (0x2014)
#define RESERVED_FLDMASK                                                  0xffffffff
#define RESERVED_FLDMASK_POS                                              0
#define RESERVED_FLDMASK_LEN                                            32

#define DP_TX_TOP_RESET_AND_PROBE (0x2020)
#define SW_RST_B_FLDMASK                                                0xff
#define SW_RST_B_FLDMASK_POS                                            0
#define SW_RST_B_FLDMASK_LEN                                            8

#define PROBE_LOW_SEL_FLDMASK                                           0x70000
#define PROBE_LOW_SEL_FLDMASK_POS                                       16
#define PROBE_LOW_SEL_FLDMASK_LEN                                         3

#define PROBE_HIGH_SEL_FLDMASK                                            0x700000
#define PROBE_HIGH_SEL_FLDMASK_POS                                        20
#define PROBE_HIGH_SEL_FLDMASK_LEN                                        3

#define PROBE_LOW_HIGH_SWAP_FLDMASK                                       0x800000
#define PROBE_LOW_HIGH_SWAP_FLDMASK_POS                                   23
#define PROBE_LOW_HIGH_SWAP_FLDMASK_LEN                                   1

#define DP_TX_TOP_SOFT_PROBE                                              (0x2024)
#define SW_PROBE_VALUE_FLDMASK                                            0xffffffff
#define SW_PROBE_VALUE_FLDMASK_POS                                        0
#define SW_PROBE_VALUE_FLDMASK_LEN                                      32

#define DP_TX_TOP_IRQ_STATUS (0x2028)
#define RGS_IRQ_STATUS_FLDMASK                                          0xff
#define RGS_IRQ_STATUS_FLDMASK_POS                                      0
#define RGS_IRQ_STATUS_FLDMASK_LEN                                      8

#define DP_TX_TOP_IRQ_MASK (0x202c)
#define IRQ_MASK_FLDMASK                                                0xff
#define IRQ_MASK_FLDMASK_POS                                            0
#define IRQ_MASK_FLDMASK_LEN                                            8

#define IRQ_OUT_HIGH_ACTIVE_FLDMASK                                     0x100
#define IRQ_OUT_HIGH_ACTIVE_FLDMASK_POS                                 8
#define IRQ_OUT_HIGH_ACTIVE_FLDMASK_LEN                                   1

#define DP_TX_TOP_BLACK_SCREEN                                            (0x2030)
#define BLACK_SCREEN_ENABLE_FLDMASK                                       0x1
#define BLACK_SCREEN_ENABLE_FLDMASK_POS                                 0
#define BLACK_SCREEN_ENABLE_FLDMASK_LEN                                 1

#define BLACK_SCREEN_ENABLE_P1_FLDMASK                                  0x2
#define BLACK_SCREEN_ENABLE_P1_FLDMASK_POS                              1
#define BLACK_SCREEN_ENABLE_P1_FLDMASK_LEN                              1

#define DP_TX_TOP_MEM_PD (0x2038)
#define MEM_ISO_EN_FLDMASK                                              0x1
#define MEM_ISO_EN_FLDMASK_POS                                            0
#define MEM_ISO_EN_FLDMASK_LEN                                            1

#define MEM_PD_FLDMASK                                                    0x2
#define MEM_PD_FLDMASK_POS                                                1
#define MEM_PD_FLDMASK_LEN                                                1

#define FUSE_SEL_FLDMASK                                                  0x4
#define FUSE_SEL_FLDMASK_POS                                              2
#define FUSE_SEL_FLDMASK_LEN                                              1

#define LOAD_PREFUSE_FLDMASK                                              0x8
#define LOAD_PREFUSE_FLDMASK_POS                                          3
#define LOAD_PREFUSE_FLDMASK_LEN                                        1

#define DP_TX_TOP_MBIST_PREFUSE (0x203c)
#define RGS_PREFUSE_FLDMASK                                             0xffffffff
#define RGS_PREFUSE_FLDMASK_POS                                         0
#define RGS_PREFUSE_FLDMASK_LEN                                         32

#define DP_TX_TOP_MEM_DELSEL_0 (0x2040)
#define DELSEL_0_FLDMASK                                                0xfffff
#define DELSEL_0_FLDMASK_POS                                              0
#define DELSEL_0_FLDMASK_LEN                                              20

#define USE_DEFAULT_DELSEL_0_FLDMASK                                      0x100000
#define USE_DEFAULT_DELSEL_0_FLDMASK_POS                                  20
#define USE_DEFAULT_DELSEL_0_FLDMASK_LEN                                  1

#define DP_TX_TOP_MEM_DELSEL_1                                            (0x2044)
#define DELSEL_1_FLDMASK                                                  0xfffff
#define DELSEL_1_FLDMASK_POS                                              0
#define DELSEL_1_FLDMASK_LEN                                              20

#define USE_DEFAULT_DELSEL_1_FLDMASK                                      0x100000
#define USE_DEFAULT_DELSEL_1_FLDMASK_POS                                  20
#define USE_DEFAULT_DELSEL_1_FLDMASK_LEN                                  1

#define DP_TX_TOP_MEM_DELSEL_2                                            (0x2048)
#define DELSEL_2_FLDMASK                                                  0xfffff
#define DELSEL_2_FLDMASK_POS                                              0
#define DELSEL_2_FLDMASK_LEN                                              20

#define USE_DEFAULT_DELSEL_2_FLDMASK                                      0x100000
#define USE_DEFAULT_DELSEL_2_FLDMASK_POS                                  20
#define USE_DEFAULT_DELSEL_2_FLDMASK_LEN                                  1

#define DP_TX_TOP_MEM_DELSEL_3                                            (0x204c)
#define DELSEL_3_FLDMASK                                                  0xfffff
#define DELSEL_3_FLDMASK_POS                                              0
#define DELSEL_3_FLDMASK_LEN                                              20

#define USE_DEFAULT_DELSEL_3_FLDMASK                                      0x100000
#define USE_DEFAULT_DELSEL_3_FLDMASK_POS                                  20
#define USE_DEFAULT_DELSEL_3_FLDMASK_LEN                                  1

#define DP_TX_TOP_MEM_DELSEL_4                                            (0x2050)
#define DELSEL_4_FLDMASK                                                  0xfffff
#define DELSEL_4_FLDMASK_POS                                              0
#define DELSEL_4_FLDMASK_LEN                                              20

#define USE_DEFAULT_DELSEL_4_FLDMASK                                      0x100000
#define USE_DEFAULT_DELSEL_4_FLDMASK_POS                                  20
#define USE_DEFAULT_DELSEL_4_FLDMASK_LEN                                  1

#define DP_TX_TOP_MEM_DELSEL_5                                            (0x2054)
#define DELSEL_5_FLDMASK                                                  0xfffff
#define DELSEL_5_FLDMASK_POS                                              0
#define DELSEL_5_FLDMASK_LEN                                              20

#define USE_DEFAULT_DELSEL_5_FLDMASK                                      0x100000
#define USE_DEFAULT_DELSEL_5_FLDMASK_POS                                  20
#define USE_DEFAULT_DELSEL_5_FLDMASK_LEN                                  1

#define DP_TX_TOP_MEM_DELSEL_6                                            (0x2058)
#define DELSEL_6_FLDMASK                                                  0xfffff
#define DELSEL_6_FLDMASK_POS                                              0
#define DELSEL_6_FLDMASK_LEN                                              20

#define USE_DEFAULT_DELSEL_6_FLDMASK                                      0x100000
#define USE_DEFAULT_DELSEL_6_FLDMASK_POS                                  20
#define USE_DEFAULT_DELSEL_6_FLDMASK_LEN                                  1

#define DP_TX_TOP_MEM_DELSEL_7                                            (0x205c)
#define DELSEL_7_FLDMASK                                                  0xfffff
#define DELSEL_7_FLDMASK_POS                                              0
#define DELSEL_7_FLDMASK_LEN                                              20

#define USE_DEFAULT_DELSEL_7_FLDMASK                                      0x100000
#define USE_DEFAULT_DELSEL_7_FLDMASK_POS                                  20
#define USE_DEFAULT_DELSEL_7_FLDMASK_LEN                                  1

#define DP_TX_TOP_MEM_DELSEL_8                                            (0x2060)
#define DELSEL_8_FLDMASK                                                  0xfffff
#define DELSEL_8_FLDMASK_POS                                              0
#define DELSEL_8_FLDMASK_LEN                                              20

#define USE_DEFAULT_DELSEL_8_FLDMASK                                      0x100000
#define USE_DEFAULT_DELSEL_8_FLDMASK_POS                                  20
#define USE_DEFAULT_DELSEL_8_FLDMASK_LEN                                  1

#define DP_TX_TOP_MEM_DELSEL_9                                            (0x2064)
#define DELSEL_9_FLDMASK                                                  0xfffff
#define DELSEL_9_FLDMASK_POS                                              0
#define DELSEL_9_FLDMASK_LEN                                              20

#define USE_DEFAULT_DELSEL_9_FLDMASK                                      0x100000
#define USE_DEFAULT_DELSEL_9_FLDMASK_POS                                  20
#define USE_DEFAULT_DELSEL_9_FLDMASK_LEN                                  1

#define DP_TX_TOP_MEM_DELSEL_10                                           (0x2068)
#define DELSEL_10_FLDMASK                                                 0xfffff
#define DELSEL_10_FLDMASK_POS                                             0
#define DELSEL_10_FLDMASK_LEN                                             20

#define USE_DEFAULT_DELSEL_10_FLDMASK                                     0x100000
#define USE_DEFAULT_DELSEL_10_FLDMASK_POS                                 20
#define USE_DEFAULT_DELSEL_10_FLDMASK_LEN                                 1

#define DP_TX_TOP_MEM_DELSEL_11                                           (0x206c)
#define DELSEL_11_FLDMASK                                                 0xfffff
#define DELSEL_11_FLDMASK_POS                                             0
#define DELSEL_11_FLDMASK_LEN                                             20

#define USE_DEFAULT_DELSEL_11_FLDMASK                                     0x100000
#define USE_DEFAULT_DELSEL_11_FLDMASK_POS                                 20
#define USE_DEFAULT_DELSEL_11_FLDMASK_LEN                                 1

#define DP_TX_TOP_MEM_DELSEL_12                                           (0x2070)
#define DELSEL_12_FLDMASK                                                 0xfffff
#define DELSEL_12_FLDMASK_POS                                             0
#define DELSEL_12_FLDMASK_LEN                                             20

#define USE_DEFAULT_DELSEL_12_FLDMASK                                     0x100000
#define USE_DEFAULT_DELSEL_12_FLDMASK_POS                                 20
#define USE_DEFAULT_DELSEL_12_FLDMASK_LEN                                 1

#define DP_TX_TOP_PWR_ACK                                                 (0x2080)
#define RGS_DP_TX_PWR_ACK_FLDMASK                                         0x1
#define RGS_DP_TX_PWR_ACK_FLDMASK_POS                                     0
#define RGS_DP_TX_PWR_ACK_FLDMASK_LEN                                     1

#define RGS_DP_TX_PWR_ACK_2ND_FLDMASK                                     0x2
#define RGS_DP_TX_PWR_ACK_2ND_FLDMASK_POS                               1
#define RGS_DP_TX_PWR_ACK_2ND_FLDMASK_LEN                               1

#define DP_TX_TOP_PHYD_CLK (0x2084)
#define DPTX_LSO_CLK_DIS_FLDMASK                                        0x1
#define DPTX_LSO_CLK_DIS_FLDMASK_POS                                    0
#define DPTX_LSO_CLK_DIS_FLDMASK_LEN                                    1

#define DPTX_AUXO_CLK_DIS_FLDMASK                                       0x2
#define DPTX_AUXO_CLK_DIS_FLDMASK_POS                                   1
#define DPTX_AUXO_CLK_DIS_FLDMASK_LEN                                   1

#define DPTX_TOP_REMOVE_RESET_FLOW (0x2088)
#define DPTX_REMOVE_RESET_FLOW_FLDMASK                                  0xf
#define DPTX_REMOVE_RESET_FLOW_FLDMASK_POS                              0
#define DPTX_REMOVE_RESET_FLOW_FLDMASK_LEN                              4

#define DPTX_VIDEO_SHADOW_MODE (0x208c)
#define VIDEO_SHADOW_MODE_FLDMASK                                       0x3
#define VIDEO_SHADOW_MODE_FLDMASK_POS                                   0
#define VIDEO_SHADOW_MODE_FLDMASK_LEN                                   2

#define VIDEO_SHADOW_MODE_P1_FLDMASK                                    0xc
#define VIDEO_SHADOW_MODE_P1_FLDMASK_POS                                2
#define VIDEO_SHADOW_MODE_P1_FLDMASK_LEN                                2

#define DP_TX_TOP_DUMMY_0 (0x20f8)
#define DP_TX_TOP_DUMMY_0_FLDMASK                                       0xff
#define DP_TX_TOP_DUMMY_0_FLDMASK_POS                                   0
#define DP_TX_TOP_DUMMY_0_FLDMASK_LEN                                   8

#define DP_TX_TOP_DUMMY_1_FLDMASK                                       0xff00
#define DP_TX_TOP_DUMMY_1_FLDMASK_POS                                   8
#define DP_TX_TOP_DUMMY_1_FLDMASK_LEN                                   8

#define DP_TX_TOP_DUMMY_2_FLDMASK                                       0xff0000
#define DP_TX_TOP_DUMMY_2_FLDMASK_POS                                   16
#define DP_TX_TOP_DUMMY_2_FLDMASK_LEN                                   8

#define DP_TX_TOP_DUMMY_3_FLDMASK                                       0xff000000
#define DP_TX_TOP_DUMMY_3_FLDMASK_POS                                   24
#define DP_TX_TOP_DUMMY_3_FLDMASK_LEN                                   8

#define DP_TX_TOP_DUMMY_1 (0x20fc)
#define DP_TX_TOP_DUMMY_4_FLDMASK                                       0xff
#define DP_TX_TOP_DUMMY_4_FLDMASK_POS                                   0
#define DP_TX_TOP_DUMMY_4_FLDMASK_LEN                                   8

#define DP_TX_TOP_DUMMY_5_FLDMASK                                       0xff00
#define DP_TX_TOP_DUMMY_5_FLDMASK_POS                                   8
#define DP_TX_TOP_DUMMY_5_FLDMASK_LEN                                   8

#define DP_TX_TOP_DUMMY_6_FLDMASK                                       0xff0000
#define DP_TX_TOP_DUMMY_6_FLDMASK_POS                                   16
#define DP_TX_TOP_DUMMY_6_FLDMASK_LEN                                   8

#define DP_TX_TOP_DUMMY_7_FLDMASK                                       0xff000000
#define DP_TX_TOP_DUMMY_7_FLDMASK_POS                                   24
#define DP_TX_TOP_DUMMY_7_FLDMASK_LEN                                   8
/*-----------------------------------------------------*/
#define REG_3000_DP_ENCODER0_P0                                           (0x3000)
#define LANE_NUM_DP_ENCODER0_P0_FLDMASK                                   0x3
#define LANE_NUM_DP_ENCODER0_P0_FLDMASK_POS                               0
#define LANE_NUM_DP_ENCODER0_P0_FLDMASK_LEN                               2

#define VIDEO_MUTE_SW_DP_ENCODER0_P0_FLDMASK                              0x4
#define VIDEO_MUTE_SW_DP_ENCODER0_P0_FLDMASK_POS                          2
#define VIDEO_MUTE_SW_DP_ENCODER0_P0_FLDMASK_LEN                          1

#define VIDEO_MUTE_SEL_DP_ENCODER0_P0_FLDMASK                             0x8
#define VIDEO_MUTE_SEL_DP_ENCODER0_P0_FLDMASK_POS                         3
#define VIDEO_MUTE_SEL_DP_ENCODER0_P0_FLDMASK_LEN                         1

#define ENHANCED_FRAME_EN_DP_ENCODER0_P0_FLDMASK                          0x10
#define ENHANCED_FRAME_EN_DP_ENCODER0_P0_FLDMASK_POS                      4
#define ENHANCED_FRAME_EN_DP_ENCODER0_P0_FLDMASK_LEN                      1

#define HDCP_FRAME_EN_DP_ENCODER0_P0_FLDMASK                              0x20
#define HDCP_FRAME_EN_DP_ENCODER0_P0_FLDMASK_POS                          5
#define HDCP_FRAME_EN_DP_ENCODER0_P0_FLDMASK_LEN                          1

#define IDP_EN_DP_ENCODER0_P0_FLDMASK                                     0x40
#define IDP_EN_DP_ENCODER0_P0_FLDMASK_POS                                 6
#define IDP_EN_DP_ENCODER0_P0_FLDMASK_LEN                                 1

#define BS_SYMBOL_CNT_RESET_DP_ENCODER0_P0_FLDMASK                        0x80
#define BS_SYMBOL_CNT_RESET_DP_ENCODER0_P0_FLDMASK_POS                    7
#define BS_SYMBOL_CNT_RESET_DP_ENCODER0_P0_FLDMASK_LEN                    1

#define MIXER_DUMMY_DATA_DP_ENCODER0_P0_FLDMASK                           0xff00
#define MIXER_DUMMY_DATA_DP_ENCODER0_P0_FLDMASK_POS                       8
#define MIXER_DUMMY_DATA_DP_ENCODER0_P0_FLDMASK_LEN                       8

#define REG_3004_DP_ENCODER0_P0                                           (0x3004)
#define MIXER_STUFF_DUMMY_DATA_DP_ENCODER0_P0_FLDMASK                     0xff
#define MIXER_STUFF_DUMMY_DATA_DP_ENCODER0_P0_FLDMASK_POS                 0
#define MIXER_STUFF_DUMMY_DATA_DP_ENCODER0_P0_FLDMASK_LEN                 8

#define VIDEO_M_CODE_SEL_DP_ENCODER0_P0_FLDMASK                           0x100
#define VIDEO_M_CODE_SEL_DP_ENCODER0_P0_FLDMASK_POS                       8
#define VIDEO_M_CODE_SEL_DP_ENCODER0_P0_FLDMASK_LEN                       1

#define DP_TX_ENCODER_4P_RESET_SW_DP_ENCODER0_P0_FLDMASK                  0x200
#define DP_TX_ENCODER_4P_RESET_SW_DP_ENCODER0_P0_FLDMASK_POS              9
#define DP_TX_ENCODER_4P_RESET_SW_DP_ENCODER0_P0_FLDMASK_LEN              1

#define MIXER_RESET_SW_DP_ENCODER0_P0_FLDMASK                             0x400
#define MIXER_RESET_SW_DP_ENCODER0_P0_FLDMASK_POS                         10
#define MIXER_RESET_SW_DP_ENCODER0_P0_FLDMASK_LEN                         1

#define VIDEO_RESET_SW_DP_ENCODER0_P0_FLDMASK                             0x800
#define VIDEO_RESET_SW_DP_ENCODER0_P0_FLDMASK_POS                         11
#define VIDEO_RESET_SW_DP_ENCODER0_P0_FLDMASK_LEN                         1

#define VIDEO_PATTERN_GEN_RESET_SW_DP_ENCODER0_P0_FLDMASK                 0x1000
#define VIDEO_PATTERN_GEN_RESET_SW_DP_ENCODER0_P0_FLDMASK_POS             12
#define VIDEO_PATTERN_GEN_RESET_SW_DP_ENCODER0_P0_FLDMASK_LEN             1

#define SDP_RESET_SW_DP_ENCODER0_P0_FLDMASK                               0x2000
#define SDP_RESET_SW_DP_ENCODER0_P0_FLDMASK_POS                           13
#define SDP_RESET_SW_DP_ENCODER0_P0_FLDMASK_LEN                           1

#define DP_TX_MUX_DP_ENCODER0_P0_FLDMASK                                  0x4000
#define DP_TX_MUX_DP_ENCODER0_P0_FLDMASK_POS                              14
#define DP_TX_MUX_DP_ENCODER0_P0_FLDMASK_LEN                              1

#define MIXER_FSM_RESET_DP_ENCODER0_P0_FLDMASK                            0x8000
#define MIXER_FSM_RESET_DP_ENCODER0_P0_FLDMASK_POS                        15
#define MIXER_FSM_RESET_DP_ENCODER0_P0_FLDMASK_LEN                        1

#define REG_3008_DP_ENCODER0_P0                                           (0x3008)
#define VIDEO_M_CODE_SW_0_DP_ENCODER0_P0_FLDMASK                          0xffff
#define VIDEO_M_CODE_SW_0_DP_ENCODER0_P0_FLDMASK_POS                      0
#define VIDEO_M_CODE_SW_0_DP_ENCODER0_P0_FLDMASK_LEN                      16

#define REG_300C_DP_ENCODER0_P0                                           (0x300C)
#define VIDEO_M_CODE_SW_1_DP_ENCODER0_P0_FLDMASK                          0xff
#define VIDEO_M_CODE_SW_1_DP_ENCODER0_P0_FLDMASK_POS                      0
#define VIDEO_M_CODE_SW_1_DP_ENCODER0_P0_FLDMASK_LEN                      8

#define VIDEO_M_CODE_PULSE_DP_ENCODER0_P0_FLDMASK                         0x100
#define VIDEO_M_CODE_PULSE_DP_ENCODER0_P0_FLDMASK_POS                     8
#define VIDEO_M_CODE_PULSE_DP_ENCODER0_P0_FLDMASK_LEN                     1

#define COMPRESSEDSTREAM_FLAG_DP_ENCODER0_P0_FLDMASK                      0x200
#define COMPRESSEDSTREAM_FLAG_DP_ENCODER0_P0_FLDMASK_POS                  9
#define COMPRESSEDSTREAM_FLAG_DP_ENCODER0_P0_FLDMASK_LEN                  1

#define SDP_SPLIT_EN_DP_ENCODER0_P0_FLDMASK                               0x400
#define SDP_SPLIT_EN_DP_ENCODER0_P0_FLDMASK_POS                           10
#define SDP_SPLIT_EN_DP_ENCODER0_P0_FLDMASK_LEN                           1

#define SDP_SPLIT_FIFO_RST_DP_ENCODER0_P0_FLDMASK                         0x800
#define SDP_SPLIT_FIFO_RST_DP_ENCODER0_P0_FLDMASK_POS                     11
#define SDP_SPLIT_FIFO_RST_DP_ENCODER0_P0_FLDMASK_LEN                     1

#define VIDEO_M_CODE_MULT_DIV_SEL_DP_ENCODER0_P0_FLDMASK                  0x7000
#define VIDEO_M_CODE_MULT_DIV_SEL_DP_ENCODER0_P0_FLDMASK_POS              12
#define VIDEO_M_CODE_MULT_DIV_SEL_DP_ENCODER0_P0_FLDMASK_LEN              3

#define SDP_AUDIO_ONE_SAMPLE_MODE_DP_ENCODER0_P0_FLDMASK                  0x8000
#define SDP_AUDIO_ONE_SAMPLE_MODE_DP_ENCODER0_P0_FLDMASK_POS              15
#define SDP_AUDIO_ONE_SAMPLE_MODE_DP_ENCODER0_P0_FLDMASK_LEN              1

#define REG_3010_DP_ENCODER0_P0                                           (0x3010)
#define HTOTAL_SW_DP_ENCODER0_P0_FLDMASK                                  0xffff
#define HTOTAL_SW_DP_ENCODER0_P0_FLDMASK_POS                              0
#define HTOTAL_SW_DP_ENCODER0_P0_FLDMASK_LEN                              16

#define REG_3014_DP_ENCODER0_P0                                           (0x3014)
#define VTOTAL_SW_DP_ENCODER0_P0_FLDMASK                                  0xffff
#define VTOTAL_SW_DP_ENCODER0_P0_FLDMASK_POS                              0
#define VTOTAL_SW_DP_ENCODER0_P0_FLDMASK_LEN                              16

#define REG_3018_DP_ENCODER0_P0                                           (0x3018)
#define HSTART_SW_DP_ENCODER0_P0_FLDMASK                                  0xffff
#define HSTART_SW_DP_ENCODER0_P0_FLDMASK_POS                              0
#define HSTART_SW_DP_ENCODER0_P0_FLDMASK_LEN                              16

#define REG_301C_DP_ENCODER0_P0                                           (0x301C)
#define VSTART_SW_DP_ENCODER0_P0_FLDMASK                                  0xffff
#define VSTART_SW_DP_ENCODER0_P0_FLDMASK_POS                              0
#define VSTART_SW_DP_ENCODER0_P0_FLDMASK_LEN                              16

#define REG_3020_DP_ENCODER0_P0                                           (0x3020)
#define HWIDTH_SW_DP_ENCODER0_P0_FLDMASK                                  0xffff
#define HWIDTH_SW_DP_ENCODER0_P0_FLDMASK_POS                              0
#define HWIDTH_SW_DP_ENCODER0_P0_FLDMASK_LEN                              16

#define REG_3024_DP_ENCODER0_P0                                           (0x3024)
#define VHEIGHT_SW_DP_ENCODER0_P0_FLDMASK                                 0xffff
#define VHEIGHT_SW_DP_ENCODER0_P0_FLDMASK_POS                             0
#define VHEIGHT_SW_DP_ENCODER0_P0_FLDMASK_LEN                             16

#define REG_3028_DP_ENCODER0_P0                                           (0x3028)
#define HSW_SW_DP_ENCODER0_P0_FLDMASK                                     0x7fff
#define HSW_SW_DP_ENCODER0_P0_FLDMASK_POS                                 0
#define HSW_SW_DP_ENCODER0_P0_FLDMASK_LEN                                 15

#define HSP_SW_DP_ENCODER0_P0_FLDMASK                                     0x8000
#define HSP_SW_DP_ENCODER0_P0_FLDMASK_POS                                 15
#define HSP_SW_DP_ENCODER0_P0_FLDMASK_LEN                                 1

#define REG_302C_DP_ENCODER0_P0                                           (0x302C)
#define VSW_SW_DP_ENCODER0_P0_FLDMASK                                     0x7fff
#define VSW_SW_DP_ENCODER0_P0_FLDMASK_POS                                 0
#define VSW_SW_DP_ENCODER0_P0_FLDMASK_LEN                                 15

#define VSP_SW_DP_ENCODER0_P0_FLDMASK                                     0x8000
#define VSP_SW_DP_ENCODER0_P0_FLDMASK_POS                                 15
#define VSP_SW_DP_ENCODER0_P0_FLDMASK_LEN                                 1

#define REG_3030_DP_ENCODER0_P0                                           (0x3030)
#define HTOTAL_SEL_DP_ENCODER0_P0_FLDMASK                                 0x1
#define HTOTAL_SEL_DP_ENCODER0_P0_FLDMASK_POS                             0
#define HTOTAL_SEL_DP_ENCODER0_P0_FLDMASK_LEN                             1

#define VTOTAL_SEL_DP_ENCODER0_P0_FLDMASK                                 0x2
#define VTOTAL_SEL_DP_ENCODER0_P0_FLDMASK_POS                             1
#define VTOTAL_SEL_DP_ENCODER0_P0_FLDMASK_LEN                             1

#define HSTART_SEL_DP_ENCODER0_P0_FLDMASK                                 0x4
#define HSTART_SEL_DP_ENCODER0_P0_FLDMASK_POS                             2
#define HSTART_SEL_DP_ENCODER0_P0_FLDMASK_LEN                             1

#define VSTART_SEL_DP_ENCODER0_P0_FLDMASK                                 0x8
#define VSTART_SEL_DP_ENCODER0_P0_FLDMASK_POS                             3
#define VSTART_SEL_DP_ENCODER0_P0_FLDMASK_LEN                             1

#define HWIDTH_SEL_DP_ENCODER0_P0_FLDMASK                                 0x10
#define HWIDTH_SEL_DP_ENCODER0_P0_FLDMASK_POS                             4
#define HWIDTH_SEL_DP_ENCODER0_P0_FLDMASK_LEN                             1

#define VHEIGHT_SEL_DP_ENCODER0_P0_FLDMASK                                0x20
#define VHEIGHT_SEL_DP_ENCODER0_P0_FLDMASK_POS                            5
#define VHEIGHT_SEL_DP_ENCODER0_P0_FLDMASK_LEN                            1

#define HSP_SEL_DP_ENCODER0_P0_FLDMASK                                    0x40
#define HSP_SEL_DP_ENCODER0_P0_FLDMASK_POS                                6
#define HSP_SEL_DP_ENCODER0_P0_FLDMASK_LEN                                1

#define HSW_SEL_DP_ENCODER0_P0_FLDMASK                                    0x80
#define HSW_SEL_DP_ENCODER0_P0_FLDMASK_POS                                7
#define HSW_SEL_DP_ENCODER0_P0_FLDMASK_LEN                                1

#define VSP_SEL_DP_ENCODER0_P0_FLDMASK                                    0x100
#define VSP_SEL_DP_ENCODER0_P0_FLDMASK_POS                                8
#define VSP_SEL_DP_ENCODER0_P0_FLDMASK_LEN                                1

#define VSW_SEL_DP_ENCODER0_P0_FLDMASK                                    0x200
#define VSW_SEL_DP_ENCODER0_P0_FLDMASK_POS                                9
#define VSW_SEL_DP_ENCODER0_P0_FLDMASK_LEN                                1

#define TX_VBID_SW_EN_DP_ENCODER0_P0_FLDMASK                              0x400
#define TX_VBID_SW_EN_DP_ENCODER0_P0_FLDMASK_POS                          10
#define TX_VBID_SW_EN_DP_ENCODER0_P0_FLDMASK_LEN                          1

#define VBID_AUDIO_MUTE_FLAG_SW_DP_ENCODER0_P0_FLDMASK                    0x800
#define VBID_AUDIO_MUTE_FLAG_SW_DP_ENCODER0_P0_FLDMASK_POS                11
#define VBID_AUDIO_MUTE_FLAG_SW_DP_ENCODER0_P0_FLDMASK_LEN                1

#define VBID_AUDIO_MUTE_FLAG_SEL_DP_ENCODER0_P0_FLDMASK                   0x1000
#define VBID_AUDIO_MUTE_FLAG_SEL_DP_ENCODER0_P0_FLDMASK_POS               12
#define VBID_AUDIO_MUTE_FLAG_SEL_DP_ENCODER0_P0_FLDMASK_LEN               1

#define VBID_INTERLACE_FLAG_SW_DP_ENCODER0_P0_FLDMASK                     0x2000
#define VBID_INTERLACE_FLAG_SW_DP_ENCODER0_P0_FLDMASK_POS                 13
#define VBID_INTERLACE_FLAG_SW_DP_ENCODER0_P0_FLDMASK_LEN                 1

#define VBID_INTERLACE_FLAG_SEL_DP_ENCODER0_P0_FLDMASK                    0x4000
#define VBID_INTERLACE_FLAG_SEL_DP_ENCODER0_P0_FLDMASK_POS                14
#define VBID_INTERLACE_FLAG_SEL_DP_ENCODER0_P0_FLDMASK_LEN                1

#define MIXER_SDP_EN_DP_ENCODER0_P0_FLDMASK                               0x8000
#define MIXER_SDP_EN_DP_ENCODER0_P0_FLDMASK_POS                           15
#define MIXER_SDP_EN_DP_ENCODER0_P0_FLDMASK_LEN                           1

#define REG_3034_DP_ENCODER0_P0                                           (0x3034)
#define MISC0_DATA_DP_ENCODER0_P0_FLDMASK                                 0xff
#define MISC0_DATA_DP_ENCODER0_P0_FLDMASK_POS                             0
#define MISC0_DATA_DP_ENCODER0_P0_FLDMASK_LEN                             8

#define MISC1_DATA_DP_ENCODER0_P0_FLDMASK                                 0xff00
#define MISC1_DATA_DP_ENCODER0_P0_FLDMASK_POS                             8
#define MISC1_DATA_DP_ENCODER0_P0_FLDMASK_LEN                             8

#define REG_3038_DP_ENCODER0_P0                                           (0x3038)
#define TX_VBID_SW_DP_ENCODER0_P0_FLDMASK                                 0xff
#define TX_VBID_SW_DP_ENCODER0_P0_FLDMASK_POS                             0
#define TX_VBID_SW_DP_ENCODER0_P0_FLDMASK_LEN                             8

#define VIDEO_DATA_SWAP_DP_ENCODER0_P0_FLDMASK                            0x700
#define VIDEO_DATA_SWAP_DP_ENCODER0_P0_FLDMASK_POS                        8
#define VIDEO_DATA_SWAP_DP_ENCODER0_P0_FLDMASK_LEN                        3

#define VIDEO_SOURCE_SEL_DP_ENCODER0_P0_FLDMASK                           0x800
#define VIDEO_SOURCE_SEL_DP_ENCODER0_P0_FLDMASK_POS                       11
#define VIDEO_SOURCE_SEL_DP_ENCODER0_P0_FLDMASK_LEN                       1

#define FIELD_VBID_SW_EN_DP_ENCODER0_P0_FLDMASK                           0x1000
#define FIELD_VBID_SW_EN_DP_ENCODER0_P0_FLDMASK_POS                       12
#define FIELD_VBID_SW_EN_DP_ENCODER0_P0_FLDMASK_LEN                       1

#define FIELD_SW_DP_ENCODER0_P0_FLDMASK                                   0x2000
#define FIELD_SW_DP_ENCODER0_P0_FLDMASK_POS                               13
#define FIELD_SW_DP_ENCODER0_P0_FLDMASK_LEN                               1

//#define 3D_EN_SW_DP_ENCODER0_P0_FLDMASK                                 0x4000
//#define 3D_EN_SW_DP_ENCODER0_P0_FLDMASK_POS                             14
//#define 3D_EN_SW_DP_ENCODER0_P0_FLDMASK_LEN                             1

//#define 3D_LR_HW_SWAP_DP_ENCODER0_P0_FLDMASK                            0x8000
//#define 3D_LR_HW_SWAP_DP_ENCODER0_P0_FLDMASK_POS                        15
//#define 3D_LR_HW_SWAP_DP_ENCODER0_P0_FLDMASK_LEN                        1

#define REG_303C_DP_ENCODER0_P0 (0x303C)
#define SRAM_START_READ_THRD_DP_ENCODER0_P0_FLDMASK                     0x3f
#define SRAM_START_READ_THRD_DP_ENCODER0_P0_FLDMASK_POS                   0
#define SRAM_START_READ_THRD_DP_ENCODER0_P0_FLDMASK_LEN                   6

#define VIDEO_COLOR_DEPTH_DP_ENCODER0_P0_FLDMASK                          0x700
#define VIDEO_COLOR_DEPTH_DP_ENCODER0_P0_FLDMASK_POS                      8
#define VIDEO_COLOR_DEPTH_DP_ENCODER0_P0_FLDMASK_LEN                      3

#define PIXEL_ENCODE_FORMAT_DP_ENCODER0_P0_FLDMASK                        0x7000
#define PIXEL_ENCODE_FORMAT_DP_ENCODER0_P0_FLDMASK_POS                    12
#define PIXEL_ENCODE_FORMAT_DP_ENCODER0_P0_FLDMASK_LEN                    3

#define VIDEO_MN_GEN_EN_DP_ENCODER0_P0_FLDMASK                            0x8000
#define VIDEO_MN_GEN_EN_DP_ENCODER0_P0_FLDMASK_POS                        15
#define VIDEO_MN_GEN_EN_DP_ENCODER0_P0_FLDMASK_LEN                        1

#define REG_3040_DP_ENCODER0_P0                                           (0x3040)
#define SDP_DOWN_CNT_INIT_DP_ENCODER0_P0_FLDMASK                          0xfff
#define SDP_DOWN_CNT_INIT_DP_ENCODER0_P0_FLDMASK_POS                      0
#define SDP_DOWN_CNT_INIT_DP_ENCODER0_P0_FLDMASK_LEN                      12

#define AUDIO_32CH_EN_DP_ENCODER0_P0_FLDMASK                              0x1000
#define AUDIO_32CH_EN_DP_ENCODER0_P0_FLDMASK_POS                          12
#define AUDIO_32CH_EN_DP_ENCODER0_P0_FLDMASK_LEN                          1

#define AUDIO_32CH_SEL_DP_ENCODER0_P0_FLDMASK                             0x2000
#define AUDIO_32CH_SEL_DP_ENCODER0_P0_FLDMASK_POS                         13
#define AUDIO_32CH_SEL_DP_ENCODER0_P0_FLDMASK_LEN                         1

#define AUDIO_16CH_EN_DP_ENCODER0_P0_FLDMASK                              0x4000
#define AUDIO_16CH_EN_DP_ENCODER0_P0_FLDMASK_POS                          14
#define AUDIO_16CH_EN_DP_ENCODER0_P0_FLDMASK_LEN                          1

#define AUDIO_16CH_SEL_DP_ENCODER0_P0_FLDMASK                             0x8000
#define AUDIO_16CH_SEL_DP_ENCODER0_P0_FLDMASK_POS                         15
#define AUDIO_16CH_SEL_DP_ENCODER0_P0_FLDMASK_LEN                         1

#define REG_3044_DP_ENCODER0_P0                                           (0x3044)
#define VIDEO_N_CODE_0_DP_ENCODER0_P0_FLDMASK                             0xffff
#define VIDEO_N_CODE_0_DP_ENCODER0_P0_FLDMASK_POS                         0
#define VIDEO_N_CODE_0_DP_ENCODER0_P0_FLDMASK_LEN                         16

#define REG_3048_DP_ENCODER0_P0                                           (0x3048)
#define VIDEO_N_CODE_1_DP_ENCODER0_P0_FLDMASK                             0xff
#define VIDEO_N_CODE_1_DP_ENCODER0_P0_FLDMASK_POS                         0
#define VIDEO_N_CODE_1_DP_ENCODER0_P0_FLDMASK_LEN                         8

#define REG_304C_DP_ENCODER0_P0                                           (0x304C)
#define VIDEO_SRAM_MODE_DP_ENCODER0_P0_FLDMASK                            0x3
#define VIDEO_SRAM_MODE_DP_ENCODER0_P0_FLDMASK_POS                        0
#define VIDEO_SRAM_MODE_DP_ENCODER0_P0_FLDMASK_LEN                        2

#define VBID_VIDEO_MUTE_DP_ENCODER0_P0_FLDMASK                            0x4
#define VBID_VIDEO_MUTE_DP_ENCODER0_P0_FLDMASK_POS                        2
#define VBID_VIDEO_MUTE_DP_ENCODER0_P0_FLDMASK_LEN                        1

#define VBID_VIDEO_MUTE_IDLE_PATTERN_SYNC_EN_DP_ENCODER0_P0_FLDMASK       0x8
#define VBID_VIDEO_MUTE_IDLE_PATTERN_SYNC_EN_DP_ENCODER0_P0_FLDMASK_POS   3
#define VBID_VIDEO_MUTE_IDLE_PATTERN_SYNC_EN_DP_ENCODER0_P0_FLDMASK_LEN   1

#define HDCP_SYNC_SEL_DP_ENCODER0_P0_FLDMASK                              0x10
#define HDCP_SYNC_SEL_DP_ENCODER0_P0_FLDMASK_POS                          4
#define HDCP_SYNC_SEL_DP_ENCODER0_P0_FLDMASK_LEN                          1

#define HDCP_SYNC_SW_DP_ENCODER0_P0_FLDMASK                               0x20
#define HDCP_SYNC_SW_DP_ENCODER0_P0_FLDMASK_POS                           5
#define HDCP_SYNC_SW_DP_ENCODER0_P0_FLDMASK_LEN                           1

#define IDLE_PATTERN_MN_FORCE_DP_ENCODER0_P0_FLDMASK                      0x40
#define IDLE_PATTERN_MN_FORCE_DP_ENCODER0_P0_FLDMASK_POS                  6
#define IDLE_PATTERN_MN_FORCE_DP_ENCODER0_P0_FLDMASK_LEN                  1

#define SDP_DOWN_CNT_NEW_MODE_DP_ENCODER0_P0_FLDMASK                      0x80
#define SDP_DOWN_CNT_NEW_MODE_DP_ENCODER0_P0_FLDMASK_POS                  7
#define SDP_DOWN_CNT_NEW_MODE_DP_ENCODER0_P0_FLDMASK_LEN                  1

#define SDP_VSYNC_RISING_MASK_DP_ENCODER0_P0_FLDMASK                      0x100
#define SDP_VSYNC_RISING_MASK_DP_ENCODER0_P0_FLDMASK_POS                  8
#define SDP_VSYNC_RISING_MASK_DP_ENCODER0_P0_FLDMASK_LEN                  1

#define VIDEO_DATA_VALID_THRD_DP_ENCODER0_P0_FLDMASK                      0xf000
#define VIDEO_DATA_VALID_THRD_DP_ENCODER0_P0_FLDMASK_POS                  12
#define VIDEO_DATA_VALID_THRD_DP_ENCODER0_P0_FLDMASK_LEN                  4

#define REG_3050_DP_ENCODER0_P0 (0x3050)
#define VIDEO_N_CODE_MN_GEN_0_DP_ENCODER0_P0_FLDMASK                      0xffff
#define VIDEO_N_CODE_MN_GEN_0_DP_ENCODER0_P0_FLDMASK_POS                  0
#define VIDEO_N_CODE_MN_GEN_0_DP_ENCODER0_P0_FLDMASK_LEN                  16

#define REG_3054_DP_ENCODER0_P0                                           (0x3054)
#define VIDEO_N_CODE_MN_GEN_1_DP_ENCODER0_P0_FLDMASK                      0xff
#define VIDEO_N_CODE_MN_GEN_1_DP_ENCODER0_P0_FLDMASK_POS                  0
#define VIDEO_N_CODE_MN_GEN_1_DP_ENCODER0_P0_FLDMASK_LEN                  8

#define REG_3058_DP_ENCODER0_P0                                           (0x3058)
#define AUDIO_N_CODE_MN_GEN_0_DP_ENCODER0_P0_FLDMASK                      0xffff
#define AUDIO_N_CODE_MN_GEN_0_DP_ENCODER0_P0_FLDMASK_POS                  0
#define AUDIO_N_CODE_MN_GEN_0_DP_ENCODER0_P0_FLDMASK_LEN                  16

#define REG_305C_DP_ENCODER0_P0                                           (0x305C)
#define AUDIO_N_CODE_MN_GEN_1_DP_ENCODER0_P0_FLDMASK                      0xff
#define AUDIO_N_CODE_MN_GEN_1_DP_ENCODER0_P0_FLDMASK_POS                  0
#define AUDIO_N_CODE_MN_GEN_1_DP_ENCODER0_P0_FLDMASK_LEN                  8

#define REG_3060_DP_ENCODER0_P0                                           (0x3060)
#define NUM_INTERLACE_FRAME_DP_ENCODER0_P0_FLDMASK                        0x7
#define NUM_INTERLACE_FRAME_DP_ENCODER0_P0_FLDMASK_POS                    0
#define NUM_INTERLACE_FRAME_DP_ENCODER0_P0_FLDMASK_LEN                    3

#define INTERLACE_DET_EVEN_EN_DP_ENCODER0_P0_FLDMASK                      0x8
#define INTERLACE_DET_EVEN_EN_DP_ENCODER0_P0_FLDMASK_POS                  3
#define INTERLACE_DET_EVEN_EN_DP_ENCODER0_P0_FLDMASK_LEN                  1

#define FIELD_DETECT_EN_DP_ENCODER0_P0_FLDMASK                            0x10
#define FIELD_DETECT_EN_DP_ENCODER0_P0_FLDMASK_POS                        4
#define FIELD_DETECT_EN_DP_ENCODER0_P0_FLDMASK_LEN                        1

#define FIELD_DETECT_UPDATE_THRD_DP_ENCODER0_P0_FLDMASK                   0xff00
#define FIELD_DETECT_UPDATE_THRD_DP_ENCODER0_P0_FLDMASK_POS               8
#define FIELD_DETECT_UPDATE_THRD_DP_ENCODER0_P0_FLDMASK_LEN               8

#define REG_3064_DP_ENCODER0_P0                                           (0x3064)
#define HDE_NUM_LAST_DP_ENCODER0_P0_FLDMASK                               0xffff
#define HDE_NUM_LAST_DP_ENCODER0_P0_FLDMASK_POS                           0
#define HDE_NUM_LAST_DP_ENCODER0_P0_FLDMASK_LEN                           16

#define REG_3068_DP_ENCODER0_P0 (0x3068)
#define LANE_NUM_TU_DP_ENCODER0_P0_FLDMASK                                0x3
#define LANE_NUM_TU_DP_ENCODER0_P0_FLDMASK_POS                            0
#define LANE_NUM_TU_DP_ENCODER0_P0_FLDMASK_LEN                            2

#define DSC_CHUNK_DUMMY_NUM_THRD_OV_EN_DP_ENCODER0_P0_FLDMASK             0x4
#define DSC_CHUNK_DUMMY_NUM_THRD_OV_EN_DP_ENCODER0_P0_FLDMASK_POS         2
#define DSC_CHUNK_DUMMY_NUM_THRD_OV_EN_DP_ENCODER0_P0_FLDMASK_LEN         1

#define DSC_CHUNK_NUM_THRD_OV_EN_DP_ENCODER0_P0_FLDMASK                   0x8
#define DSC_CHUNK_NUM_THRD_OV_EN_DP_ENCODER0_P0_FLDMASK_POS               3
#define DSC_CHUNK_NUM_THRD_OV_EN_DP_ENCODER0_P0_FLDMASK_LEN               1

#define DSC_MODE_SEL_DP_ENCODER0_P0_FLDMASK                               0x10
#define DSC_MODE_SEL_DP_ENCODER0_P0_FLDMASK_POS                           4
#define DSC_MODE_SEL_DP_ENCODER0_P0_FLDMASK_LEN                           1

#define REG_306C_DP_ENCODER0_P0 (0x306C)
#define DSC_CHUNK_DUMMY_NUM_THRD_OV_DP_ENCODER0_P0_FLDMASK                0xffff
#define DSC_CHUNK_DUMMY_NUM_THRD_OV_DP_ENCODER0_P0_FLDMASK_POS            0
#define DSC_CHUNK_DUMMY_NUM_THRD_OV_DP_ENCODER0_P0_FLDMASK_LEN            16

#define REG_3070_DP_ENCODER0_P0 (0x3070)
#define DSC_CHUNK_NUM_THRD_OV_DP_ENCODER0_P0_FLDMASK                      0xffff
#define DSC_CHUNK_NUM_THRD_OV_DP_ENCODER0_P0_FLDMASK_POS                  0
#define DSC_CHUNK_NUM_THRD_OV_DP_ENCODER0_P0_FLDMASK_LEN                  16

#define REG_3074_DP_ENCODER0_P0 (0x3074)
#define DSC_CHUNK_DUMMY_NUM_THRD_DP_ENCODER0_P0_FLDMASK                   0xffff
#define DSC_CHUNK_DUMMY_NUM_THRD_DP_ENCODER0_P0_FLDMASK_POS               0
#define DSC_CHUNK_DUMMY_NUM_THRD_DP_ENCODER0_P0_FLDMASK_LEN               16

#define REG_3078_DP_ENCODER0_P0 (0x3078)
#define DSC_CHUNK_NUM_THRD_DP_ENCODER0_P0_FLDMASK                         0xffff
#define DSC_CHUNK_NUM_THRD_DP_ENCODER0_P0_FLDMASK_POS                     0
#define DSC_CHUNK_NUM_THRD_DP_ENCODER0_P0_FLDMASK_LEN                     16

#define REG_307C_DP_ENCODER0_P0 (0x307C)
#define HBLANK_SPACE_FOR_SDP_HW_EN_DP_ENCODER0_P0_FLDMASK                 0x1
#define HBLANK_SPACE_FOR_SDP_HW_EN_DP_ENCODER0_P0_FLDMASK_POS             0
#define HBLANK_SPACE_FOR_SDP_HW_EN_DP_ENCODER0_P0_FLDMASK_LEN             1

#define HBLANK_SPACE_FOR_SDP_READ_SEL_DP_ENCODER0_P0_FLDMASK              0x6
#define HBLANK_SPACE_FOR_SDP_READ_SEL_DP_ENCODER0_P0_FLDMASK_POS          1
#define HBLANK_SPACE_FOR_SDP_READ_SEL_DP_ENCODER0_P0_FLDMASK_LEN          2

#define HBLANK_SPACE_FOR_SDP_TOL_TIME_DP_ENCODER0_P0_FLDMASK              0xf0
#define HBLANK_SPACE_FOR_SDP_TOL_TIME_DP_ENCODER0_P0_FLDMASK_POS          4
#define HBLANK_SPACE_FOR_SDP_TOL_TIME_DP_ENCODER0_P0_FLDMASK_LEN          4

#define REG_3080_DP_ENCODER0_P0 (0x3080)
#define HBLANK_SPACE_FOR_SDP_TOL_CYCLE_DP_ENCODER0_P0_FLDMASK             0xff
#define HBLANK_SPACE_FOR_SDP_TOL_CYCLE_DP_ENCODER0_P0_FLDMASK_POS         0
#define HBLANK_SPACE_FOR_SDP_TOL_CYCLE_DP_ENCODER0_P0_FLDMASK_LEN         8

#define HBLANK_SPACE_FOR_SDP_JILTER_DP_ENCODER0_P0_FLDMASK                0xff00
#define HBLANK_SPACE_FOR_SDP_JILTER_DP_ENCODER0_P0_FLDMASK_POS            8
#define HBLANK_SPACE_FOR_SDP_JILTER_DP_ENCODER0_P0_FLDMASK_LEN            8

#define REG_3084_DP_ENCODER0_P0 (0x3084)
#define HBLANK_SPACE_FOR_SDP_DP_ENCODER0_P0_FLDMASK                       0xffff
#define HBLANK_SPACE_FOR_SDP_DP_ENCODER0_P0_FLDMASK_POS                   0
#define HBLANK_SPACE_FOR_SDP_DP_ENCODER0_P0_FLDMASK_LEN                   16

#define REG_3088_DP_ENCODER0_P0                                           (0x3088)
#define AUDIO_DETECT_EN_DP_ENCODER0_P0_FLDMASK                            0x20
#define AUDIO_DETECT_EN_DP_ENCODER0_P0_FLDMASK_POS                        5
#define AUDIO_DETECT_EN_DP_ENCODER0_P0_FLDMASK_LEN                        1

#define AU_EN_DP_ENCODER0_P0_FLDMASK                                      0x40
#define AU_EN_DP_ENCODER0_P0_FLDMASK_POS                                  6
#define AU_EN_DP_ENCODER0_P0_FLDMASK_LEN                                  1

#define AUDIO_8CH_EN_DP_ENCODER0_P0_FLDMASK                               0x80
#define AUDIO_8CH_EN_DP_ENCODER0_P0_FLDMASK_POS                           7
#define AUDIO_8CH_EN_DP_ENCODER0_P0_FLDMASK_LEN                           1

#define AUDIO_8CH_SEL_DP_ENCODER0_P0_FLDMASK                              0x100
#define AUDIO_8CH_SEL_DP_ENCODER0_P0_FLDMASK_POS                          8
#define AUDIO_8CH_SEL_DP_ENCODER0_P0_FLDMASK_LEN                          1

#define AU_GEN_EN_DP_ENCODER0_P0_FLDMASK                                  0x200
#define AU_GEN_EN_DP_ENCODER0_P0_FLDMASK_POS                              9
#define AU_GEN_EN_DP_ENCODER0_P0_FLDMASK_LEN                              1

#define AUDIO_MN_GEN_EN_DP_ENCODER0_P0_FLDMASK                            0x1000
#define AUDIO_MN_GEN_EN_DP_ENCODER0_P0_FLDMASK_POS                        12
#define AUDIO_MN_GEN_EN_DP_ENCODER0_P0_FLDMASK_LEN                        1

#define DIS_ASP_DP_ENCODER0_P0_FLDMASK                                    0x2000
#define DIS_ASP_DP_ENCODER0_P0_FLDMASK_POS                                13
#define DIS_ASP_DP_ENCODER0_P0_FLDMASK_LEN                                1

#define AUDIO_2CH_EN_DP_ENCODER0_P0_FLDMASK                               0x4000
#define AUDIO_2CH_EN_DP_ENCODER0_P0_FLDMASK_POS                           14
#define AUDIO_2CH_EN_DP_ENCODER0_P0_FLDMASK_LEN                           1

#define AUDIO_2CH_SEL_DP_ENCODER0_P0_FLDMASK                              0x8000
#define AUDIO_2CH_SEL_DP_ENCODER0_P0_FLDMASK_POS                          15
#define AUDIO_2CH_SEL_DP_ENCODER0_P0_FLDMASK_LEN                          1

#define REG_308C_DP_ENCODER0_P0                                           (0x308C)
#define CH_STATUS_0_DP_ENCODER0_P0_FLDMASK                                0xffff
#define CH_STATUS_0_DP_ENCODER0_P0_FLDMASK_POS                            0
#define CH_STATUS_0_DP_ENCODER0_P0_FLDMASK_LEN                            16

#define REG_3090_DP_ENCODER0_P0                                           (0x3090)
#define CH_STATUS_1_DP_ENCODER0_P0_FLDMASK                                0xffff
#define CH_STATUS_1_DP_ENCODER0_P0_FLDMASK_POS                            0
#define CH_STATUS_1_DP_ENCODER0_P0_FLDMASK_LEN                            16

#define REG_3094_DP_ENCODER0_P0                                           (0x3094)
#define CH_STATUS_2_DP_ENCODER0_P0_FLDMASK                                0xff
#define CH_STATUS_2_DP_ENCODER0_P0_FLDMASK_POS                            0
#define CH_STATUS_2_DP_ENCODER0_P0_FLDMASK_LEN                            8

#define REG_3098_DP_ENCODER0_P0                                           (0x3098)
#define USER_DATA_0_DP_ENCODER0_P0_FLDMASK                                0xffff
#define USER_DATA_0_DP_ENCODER0_P0_FLDMASK_POS                            0
#define USER_DATA_0_DP_ENCODER0_P0_FLDMASK_LEN                            16

#define REG_309C_DP_ENCODER0_P0                                           (0x309C)
#define USER_DATA_1_DP_ENCODER0_P0_FLDMASK                                0xffff
#define USER_DATA_1_DP_ENCODER0_P0_FLDMASK_POS                            0
#define USER_DATA_1_DP_ENCODER0_P0_FLDMASK_LEN                            16

#define REG_30A0_DP_ENCODER0_P0                                           (0x30A0)
#define USER_DATA_2_DP_ENCODER0_P0_FLDMASK                                0xff
#define USER_DATA_2_DP_ENCODER0_P0_FLDMASK_POS                            0
#define USER_DATA_2_DP_ENCODER0_P0_FLDMASK_LEN                            8

#define VSC_EXT_VESA_CFG_DP_ENCODER0_P0_FLDMASK                           0xf00
#define VSC_EXT_VESA_CFG_DP_ENCODER0_P0_FLDMASK_POS                       8
#define VSC_EXT_VESA_CFG_DP_ENCODER0_P0_FLDMASK_LEN                       4

#define VSC_EXT_CEA_CFG_DP_ENCODER0_P0_FLDMASK                            0xf000
#define VSC_EXT_CEA_CFG_DP_ENCODER0_P0_FLDMASK_POS                        12
#define VSC_EXT_CEA_CFG_DP_ENCODER0_P0_FLDMASK_LEN                        4

#define REG_30A4_DP_ENCODER0_P0                                           (0x30A4)
#define AU_TS_CFG_DP_ENCODER0_P0_FLDMASK                                  0xff
#define AU_TS_CFG_DP_ENCODER0_P0_FLDMASK_POS                              0
#define AU_TS_CFG_DP_ENCODER0_P0_FLDMASK_LEN                              8

#define AVI_CFG_DP_ENCODER0_P0_FLDMASK                                    0xff00
#define AVI_CFG_DP_ENCODER0_P0_FLDMASK_POS                                8
#define AVI_CFG_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define REG_30A8_DP_ENCODER0_P0                                           (0x30A8)
#define AUI_CFG_DP_ENCODER0_P0_FLDMASK                                    0xff
#define AUI_CFG_DP_ENCODER0_P0_FLDMASK_POS                                0
#define AUI_CFG_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define SPD_CFG_DP_ENCODER0_P0_FLDMASK                                    0xff00
#define SPD_CFG_DP_ENCODER0_P0_FLDMASK_POS                                8
#define SPD_CFG_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define REG_30AC_DP_ENCODER0_P0                                           (0x30AC)
#define MPEG_CFG_DP_ENCODER0_P0_FLDMASK                                   0xff
#define MPEG_CFG_DP_ENCODER0_P0_FLDMASK_POS                               0
#define MPEG_CFG_DP_ENCODER0_P0_FLDMASK_LEN                               8

#define NTSC_CFG_DP_ENCODER0_P0_FLDMASK                                   0xff00
#define NTSC_CFG_DP_ENCODER0_P0_FLDMASK_POS                               8
#define NTSC_CFG_DP_ENCODER0_P0_FLDMASK_LEN                               8

#define REG_30B0_DP_ENCODER0_P0                                           (0x30B0)
#define VSP_CFG_DP_ENCODER0_P0_FLDMASK                                    0xff
#define VSP_CFG_DP_ENCODER0_P0_FLDMASK_POS                                0
#define VSP_CFG_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define EXT_CFG_DP_ENCODER0_P0_FLDMASK                                    0xff00
#define EXT_CFG_DP_ENCODER0_P0_FLDMASK_POS                                8
#define EXT_CFG_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define REG_30B4_DP_ENCODER0_P0                                           (0x30B4)
#define ACM_CFG_DP_ENCODER0_P0_FLDMASK                                    0xff
#define ACM_CFG_DP_ENCODER0_P0_FLDMASK_POS                                0
#define ACM_CFG_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define ISRC_CFG_DP_ENCODER0_P0_FLDMASK                                   0xff00
#define ISRC_CFG_DP_ENCODER0_P0_FLDMASK_POS                               8
#define ISRC_CFG_DP_ENCODER0_P0_FLDMASK_LEN                               8

#define REG_30B8_DP_ENCODER0_P0                                           (0x30B8)
#define VSC_CFG_DP_ENCODER0_P0_FLDMASK                                    0xff
#define VSC_CFG_DP_ENCODER0_P0_FLDMASK_POS                                0
#define VSC_CFG_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define MSA_CFG_DP_ENCODER0_P0_FLDMASK                                    0xff00
#define MSA_CFG_DP_ENCODER0_P0_FLDMASK_POS                                8
#define MSA_CFG_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define REG_30BC_DP_ENCODER0_P0                                           (0x30BC)
#define ISRC_CONT_DP_ENCODER0_P0_FLDMASK                                  0x1
#define ISRC_CONT_DP_ENCODER0_P0_FLDMASK_POS                              0
#define ISRC_CONT_DP_ENCODER0_P0_FLDMASK_LEN                              1

#define MSA_BY_SDP_DP_ENCODER0_P0_FLDMASK                                 0x2
#define MSA_BY_SDP_DP_ENCODER0_P0_FLDMASK_POS                             1
#define MSA_BY_SDP_DP_ENCODER0_P0_FLDMASK_LEN                             1

#define SDP_EN_DP_ENCODER0_P0_FLDMASK                                     0x4
#define SDP_EN_DP_ENCODER0_P0_FLDMASK_POS                                 2
#define SDP_EN_DP_ENCODER0_P0_FLDMASK_LEN                                 1

#define NIBBLE_INTERLEAVER_EN_DP_ENCODER0_P0_FLDMASK                      0x8
#define NIBBLE_INTERLEAVER_EN_DP_ENCODER0_P0_FLDMASK_POS                  3
#define NIBBLE_INTERLEAVER_EN_DP_ENCODER0_P0_FLDMASK_LEN                  1

#define ECC_EN_DP_ENCODER0_P0_FLDMASK                                     0x10
#define ECC_EN_DP_ENCODER0_P0_FLDMASK_POS                                 4
#define ECC_EN_DP_ENCODER0_P0_FLDMASK_LEN                                 1

#define ASP_MIN_PL_SIZE_DP_ENCODER0_P0_FLDMASK                            0x60
#define ASP_MIN_PL_SIZE_DP_ENCODER0_P0_FLDMASK_POS                        5
#define ASP_MIN_PL_SIZE_DP_ENCODER0_P0_FLDMASK_LEN                        2

#define AUDIO_M_CODE_MULT_DIV_SEL_DP_ENCODER0_P0_FLDMASK                  0x700
#define AUDIO_M_CODE_MULT_DIV_SEL_DP_ENCODER0_P0_FLDMASK_POS              8
#define AUDIO_M_CODE_MULT_DIV_SEL_DP_ENCODER0_P0_FLDMASK_LEN              3

#define AUDIO_M_CODE_SEL_DP_ENCODER0_P0_FLDMASK                           0x4000
#define AUDIO_M_CODE_SEL_DP_ENCODER0_P0_FLDMASK_POS                       14
#define AUDIO_M_CODE_SEL_DP_ENCODER0_P0_FLDMASK_LEN                       1

#define ASP_HB23_SEL_DP_ENCODER0_P0_FLDMASK                               0x8000
#define ASP_HB23_SEL_DP_ENCODER0_P0_FLDMASK_POS                           15
#define ASP_HB23_SEL_DP_ENCODER0_P0_FLDMASK_LEN                           1

#define REG_30C0_DP_ENCODER0_P0                                           (0x30C0)
#define AU_TS_HB0_DP_ENCODER0_P0_FLDMASK                                  0xff
#define AU_TS_HB0_DP_ENCODER0_P0_FLDMASK_POS                              0
#define AU_TS_HB0_DP_ENCODER0_P0_FLDMASK_LEN                              8

#define AU_TS_HB1_DP_ENCODER0_P0_FLDMASK                                  0xff00
#define AU_TS_HB1_DP_ENCODER0_P0_FLDMASK_POS                              8
#define AU_TS_HB1_DP_ENCODER0_P0_FLDMASK_LEN                              8

#define REG_30C4_DP_ENCODER0_P0                                           (0x30C4)
#define AU_TS_HB2_DP_ENCODER0_P0_FLDMASK                                  0xff
#define AU_TS_HB2_DP_ENCODER0_P0_FLDMASK_POS                              0
#define AU_TS_HB2_DP_ENCODER0_P0_FLDMASK_LEN                              8

#define AU_TS_HB3_DP_ENCODER0_P0_FLDMASK                                  0xff00
#define AU_TS_HB3_DP_ENCODER0_P0_FLDMASK_POS                              8
#define AU_TS_HB3_DP_ENCODER0_P0_FLDMASK_LEN                              8

#define REG_30C8_DP_ENCODER0_P0                                           (0x30C8)
#define AUDIO_M_CODE_SW_0_DP_ENCODER0_P0_FLDMASK                          0xffff
#define AUDIO_M_CODE_SW_0_DP_ENCODER0_P0_FLDMASK_POS                      0
#define AUDIO_M_CODE_SW_0_DP_ENCODER0_P0_FLDMASK_LEN                      16

#define REG_30CC_DP_ENCODER0_P0                                           (0x30CC)
#define AUDIO_M_CODE_SW_1_DP_ENCODER0_P0_FLDMASK                          0xff
#define AUDIO_M_CODE_SW_1_DP_ENCODER0_P0_FLDMASK_POS                      0
#define AUDIO_M_CODE_SW_1_DP_ENCODER0_P0_FLDMASK_LEN                      8

#define REG_30D0_DP_ENCODER0_P0                                           (0x30D0)
#define AUDIO_N_CODE_0_DP_ENCODER0_P0_FLDMASK                             0xffff
#define AUDIO_N_CODE_0_DP_ENCODER0_P0_FLDMASK_POS                         0
#define AUDIO_N_CODE_0_DP_ENCODER0_P0_FLDMASK_LEN                         16

#define REG_30D4_DP_ENCODER0_P0                                           (0x30D4)
#define AUDIO_N_CODE_1_DP_ENCODER0_P0_FLDMASK                             0xff
#define AUDIO_N_CODE_1_DP_ENCODER0_P0_FLDMASK_POS                         0
#define AUDIO_N_CODE_1_DP_ENCODER0_P0_FLDMASK_LEN                         8

#define REG_30D8_DP_ENCODER0_P0                                           (0x30D8)
#define ACM_HB0_DP_ENCODER0_P0_FLDMASK                                    0xff
#define ACM_HB0_DP_ENCODER0_P0_FLDMASK_POS                                0
#define ACM_HB0_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define ACM_HB1_DP_ENCODER0_P0_FLDMASK                                    0xff00
#define ACM_HB1_DP_ENCODER0_P0_FLDMASK_POS                                8
#define ACM_HB1_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define REG_30DC_DP_ENCODER0_P0                                           (0x30DC)
#define ACM_HB2_DP_ENCODER0_P0_FLDMASK                                    0xff
#define ACM_HB2_DP_ENCODER0_P0_FLDMASK_POS                                0
#define ACM_HB2_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define ACM_HB3_DP_ENCODER0_P0_FLDMASK                                    0xff00
#define ACM_HB3_DP_ENCODER0_P0_FLDMASK_POS                                8
#define ACM_HB3_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define REG_30E0_DP_ENCODER0_P0                                           (0x30E0)
#define ISRC_HB0_DP_ENCODER0_P0_FLDMASK                                   0xff
#define ISRC_HB0_DP_ENCODER0_P0_FLDMASK_POS                               0
#define ISRC_HB0_DP_ENCODER0_P0_FLDMASK_LEN                               8

#define ISRC_HB1_DP_ENCODER0_P0_FLDMASK                                   0xff00
#define ISRC_HB1_DP_ENCODER0_P0_FLDMASK_POS                               8
#define ISRC_HB1_DP_ENCODER0_P0_FLDMASK_LEN                               8

#define REG_30E4_DP_ENCODER0_P0                                           (0x30E4)
#define ISRC_HB2_DP_ENCODER0_P0_FLDMASK                                   0xff
#define ISRC_HB2_DP_ENCODER0_P0_FLDMASK_POS                               0
#define ISRC_HB2_DP_ENCODER0_P0_FLDMASK_LEN                               8

#define ISRC0_HB3_DP_ENCODER0_P0_FLDMASK                                  0xff00
#define ISRC0_HB3_DP_ENCODER0_P0_FLDMASK_POS                              8
#define ISRC0_HB3_DP_ENCODER0_P0_FLDMASK_LEN                              8

#define REG_30E8_DP_ENCODER0_P0                                           (0x30E8)
#define AVI_HB0_DP_ENCODER0_P0_FLDMASK                                    0xff
#define AVI_HB0_DP_ENCODER0_P0_FLDMASK_POS                                0
#define AVI_HB0_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define AVI_HB1_DP_ENCODER0_P0_FLDMASK                                    0xff00
#define AVI_HB1_DP_ENCODER0_P0_FLDMASK_POS                                8
#define AVI_HB1_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define REG_30EC_DP_ENCODER0_P0                                           (0x30EC)
#define AVI_HB2_DP_ENCODER0_P0_FLDMASK                                    0xff
#define AVI_HB2_DP_ENCODER0_P0_FLDMASK_POS                                0
#define AVI_HB2_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define AVI_HB3_DP_ENCODER0_P0_FLDMASK                                    0xff00
#define AVI_HB3_DP_ENCODER0_P0_FLDMASK_POS                                8
#define AVI_HB3_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define REG_30F0_DP_ENCODER0_P0                                           (0x30F0)
#define AUI_HB0_DP_ENCODER0_P0_FLDMASK                                    0xff
#define AUI_HB0_DP_ENCODER0_P0_FLDMASK_POS                                0
#define AUI_HB0_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define AUI_HB1_DP_ENCODER0_P0_FLDMASK                                    0xff00
#define AUI_HB1_DP_ENCODER0_P0_FLDMASK_POS                                8
#define AUI_HB1_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define REG_30F4_DP_ENCODER0_P0                                           (0x30F4)
#define AUI_HB2_DP_ENCODER0_P0_FLDMASK                                    0xff
#define AUI_HB2_DP_ENCODER0_P0_FLDMASK_POS                                0
#define AUI_HB2_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define AUI_HB3_DP_ENCODER0_P0_FLDMASK                                    0xff00
#define AUI_HB3_DP_ENCODER0_P0_FLDMASK_POS                                8
#define AUI_HB3_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define REG_30F8_DP_ENCODER0_P0                                           (0x30F8)
#define SPD_HB0_DP_ENCODER0_P0_FLDMASK                                    0xff
#define SPD_HB0_DP_ENCODER0_P0_FLDMASK_POS                                0
#define SPD_HB0_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define SPD_HB1_DP_ENCODER0_P0_FLDMASK                                    0xff00
#define SPD_HB1_DP_ENCODER0_P0_FLDMASK_POS                                8
#define SPD_HB1_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define REG_30FC_DP_ENCODER0_P0                                           (0x30FC)
#define SPD_HB2_DP_ENCODER0_P0_FLDMASK                                    0xff
#define SPD_HB2_DP_ENCODER0_P0_FLDMASK_POS                                0
#define SPD_HB2_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define SPD_HB3_DP_ENCODER0_P0_FLDMASK                                    0xff00
#define SPD_HB3_DP_ENCODER0_P0_FLDMASK_POS                                8
#define SPD_HB3_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define REG_3100_DP_ENCODER0_P0                                           (0x3100)
#define MPEG_HB0_DP_ENCODER0_P0_FLDMASK                                   0xff
#define MPEG_HB0_DP_ENCODER0_P0_FLDMASK_POS                               0
#define MPEG_HB0_DP_ENCODER0_P0_FLDMASK_LEN                               8

#define MPEG_HB1_DP_ENCODER0_P0_FLDMASK                                   0xff00
#define MPEG_HB1_DP_ENCODER0_P0_FLDMASK_POS                               8
#define MPEG_HB1_DP_ENCODER0_P0_FLDMASK_LEN                               8

#define REG_3104_DP_ENCODER0_P0                                           (0x3104)
#define MPEG_HB2_DP_ENCODER0_P0_FLDMASK                                   0xff
#define MPEG_HB2_DP_ENCODER0_P0_FLDMASK_POS                               0
#define MPEG_HB2_DP_ENCODER0_P0_FLDMASK_LEN                               8

#define MPEG_HB3_DP_ENCODER0_P0_FLDMASK                                   0xff00
#define MPEG_HB3_DP_ENCODER0_P0_FLDMASK_POS                               8
#define MPEG_HB3_DP_ENCODER0_P0_FLDMASK_LEN                               8

#define REG_3108_DP_ENCODER0_P0                                           (0x3108)
#define NTSC_HB0_DP_ENCODER0_P0_FLDMASK                                   0xff
#define NTSC_HB0_DP_ENCODER0_P0_FLDMASK_POS                               0
#define NTSC_HB0_DP_ENCODER0_P0_FLDMASK_LEN                               8

#define NTSC_HB1_DP_ENCODER0_P0_FLDMASK                                   0xff00
#define NTSC_HB1_DP_ENCODER0_P0_FLDMASK_POS                               8
#define NTSC_HB1_DP_ENCODER0_P0_FLDMASK_LEN                               8

#define REG_310C_DP_ENCODER0_P0                                           (0x310C)
#define NTSC_HB2_DP_ENCODER0_P0_FLDMASK                                   0xff
#define NTSC_HB2_DP_ENCODER0_P0_FLDMASK_POS                               0
#define NTSC_HB2_DP_ENCODER0_P0_FLDMASK_LEN                               8

#define NTSC_HB3_DP_ENCODER0_P0_FLDMASK                                   0xff00
#define NTSC_HB3_DP_ENCODER0_P0_FLDMASK_POS                               8
#define NTSC_HB3_DP_ENCODER0_P0_FLDMASK_LEN                               8

#define REG_3110_DP_ENCODER0_P0                                           (0x3110)
#define VSP_HB0_DP_ENCODER0_P0_FLDMASK                                    0xff
#define VSP_HB0_DP_ENCODER0_P0_FLDMASK_POS                                0
#define VSP_HB0_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define VSP_HB1_DP_ENCODER0_P0_FLDMASK                                    0xff00
#define VSP_HB1_DP_ENCODER0_P0_FLDMASK_POS                                8
#define VSP_HB1_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define REG_3114_DP_ENCODER0_P0                                           (0x3114)
#define VSP_HB2_DP_ENCODER0_P0_FLDMASK                                    0xff
#define VSP_HB2_DP_ENCODER0_P0_FLDMASK_POS                                0
#define VSP_HB2_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define VSP_HB3_DP_ENCODER0_P0_FLDMASK                                    0xff00
#define VSP_HB3_DP_ENCODER0_P0_FLDMASK_POS                                8
#define VSP_HB3_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define REG_3118_DP_ENCODER0_P0                                           (0x3118)
#define VSC_HB0_DP_ENCODER0_P0_FLDMASK                                    0xff
#define VSC_HB0_DP_ENCODER0_P0_FLDMASK_POS                                0
#define VSC_HB0_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define VSC_HB1_DP_ENCODER0_P0_FLDMASK                                    0xff00
#define VSC_HB1_DP_ENCODER0_P0_FLDMASK_POS                                8
#define VSC_HB1_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define REG_311C_DP_ENCODER0_P0                                           (0x311C)
#define VSC_HB2_DP_ENCODER0_P0_FLDMASK                                    0xff
#define VSC_HB2_DP_ENCODER0_P0_FLDMASK_POS                                0
#define VSC_HB2_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define VSC_HB3_DP_ENCODER0_P0_FLDMASK                                    0xff00
#define VSC_HB3_DP_ENCODER0_P0_FLDMASK_POS                                8
#define VSC_HB3_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define REG_3120_DP_ENCODER0_P0                                           (0x3120)
#define EXT_HB0_DP_ENCODER0_P0_FLDMASK                                    0xff
#define EXT_HB0_DP_ENCODER0_P0_FLDMASK_POS                                0
#define EXT_HB0_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define EXT_HB1_DP_ENCODER0_P0_FLDMASK                                    0xff00
#define EXT_HB1_DP_ENCODER0_P0_FLDMASK_POS                                8
#define EXT_HB1_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define REG_3124_DP_ENCODER0_P0                                           (0x3124)
#define EXT_HB2_DP_ENCODER0_P0_FLDMASK                                    0xff
#define EXT_HB2_DP_ENCODER0_P0_FLDMASK_POS                                0
#define EXT_HB2_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define EXT_HB3_DP_ENCODER0_P0_FLDMASK                                    0xff00
#define EXT_HB3_DP_ENCODER0_P0_FLDMASK_POS                                8
#define EXT_HB3_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define REG_3128_DP_ENCODER0_P0                                           (0x3128)
#define ASP_HB0_DP_ENCODER0_P0_FLDMASK                                    0xff
#define ASP_HB0_DP_ENCODER0_P0_FLDMASK_POS                                0
#define ASP_HB0_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define ASP_HB1_DP_ENCODER0_P0_FLDMASK                                    0xff00
#define ASP_HB1_DP_ENCODER0_P0_FLDMASK_POS                                8
#define ASP_HB1_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define REG_312C_DP_ENCODER0_P0                                           (0x312C)
#define ASP_HB2_DP_ENCODER0_P0_FLDMASK                                    0xff
#define ASP_HB2_DP_ENCODER0_P0_FLDMASK_POS                                0
#define ASP_HB2_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define ASP_HB3_DP_ENCODER0_P0_FLDMASK                                    0xff00
#define ASP_HB3_DP_ENCODER0_P0_FLDMASK_POS                                8
#define ASP_HB3_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define REG_3130_DP_ENCODER0_P0                                           (0x3130)
#define PPS_HB0_DP_ENCODER0_P0_FLDMASK                                    0xff
#define PPS_HB0_DP_ENCODER0_P0_FLDMASK_POS                                0
#define PPS_HB0_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define PPS_HB1_DP_ENCODER0_P0_FLDMASK                                    0xff00
#define PPS_HB1_DP_ENCODER0_P0_FLDMASK_POS                                8
#define PPS_HB1_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define REG_3134_DP_ENCODER0_P0                                           (0x3134)
#define PPS_HB2_DP_ENCODER0_P0_FLDMASK                                    0xff
#define PPS_HB2_DP_ENCODER0_P0_FLDMASK_POS                                0
#define PPS_HB2_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define PPS_HB3_DP_ENCODER0_P0_FLDMASK                                    0xff00
#define PPS_HB3_DP_ENCODER0_P0_FLDMASK_POS                                8
#define PPS_HB3_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define REG_3138_DP_ENCODER0_P0                                           (0x3138)
#define HDR0_HB0_DP_ENCODER0_P0_FLDMASK                                   0xff
#define HDR0_HB0_DP_ENCODER0_P0_FLDMASK_POS                               0
#define HDR0_HB0_DP_ENCODER0_P0_FLDMASK_LEN                               8

#define HDR0_HB1_DP_ENCODER0_P0_FLDMASK                                   0xff00
#define HDR0_HB1_DP_ENCODER0_P0_FLDMASK_POS                               8
#define HDR0_HB1_DP_ENCODER0_P0_FLDMASK_LEN                               8

#define REG_313C_DP_ENCODER0_P0                                           (0x313C)
#define HDR0_HB2_DP_ENCODER0_P0_FLDMASK                                   0xff
#define HDR0_HB2_DP_ENCODER0_P0_FLDMASK_POS                               0
#define HDR0_HB2_DP_ENCODER0_P0_FLDMASK_LEN                               8

#define HDR0_HB3_DP_ENCODER0_P0_FLDMASK                                   0xff00
#define HDR0_HB3_DP_ENCODER0_P0_FLDMASK_POS                               8
#define HDR0_HB3_DP_ENCODER0_P0_FLDMASK_LEN                               8

#define REG_3140_DP_ENCODER0_P0                                           (0x3140)
#define PGEN_CURSOR_V_DP_ENCODER0_P0_FLDMASK                              0x1fff
#define PGEN_CURSOR_V_DP_ENCODER0_P0_FLDMASK_POS                          0
#define PGEN_CURSOR_V_DP_ENCODER0_P0_FLDMASK_LEN                          13

#define PGEN_TG_SEL_DP_ENCODER0_P0_FLDMASK                                0x2000
#define PGEN_TG_SEL_DP_ENCODER0_P0_FLDMASK_POS                            13
#define PGEN_TG_SEL_DP_ENCODER0_P0_FLDMASK_LEN                            1

#define PGEN_PG_SEL_DP_ENCODER0_P0_FLDMASK                                0x4000
#define PGEN_PG_SEL_DP_ENCODER0_P0_FLDMASK_POS                            14
#define PGEN_PG_SEL_DP_ENCODER0_P0_FLDMASK_LEN                            1

#define PGEN_CURSOR_EN_DP_ENCODER0_P0_FLDMASK                             0x8000
#define PGEN_CURSOR_EN_DP_ENCODER0_P0_FLDMASK_POS                         15
#define PGEN_CURSOR_EN_DP_ENCODER0_P0_FLDMASK_LEN                         1

#define REG_3144_DP_ENCODER0_P0                                           (0x3144)
#define PGEN_CURSOR_H_DP_ENCODER0_P0_FLDMASK                              0x3fff
#define PGEN_CURSOR_H_DP_ENCODER0_P0_FLDMASK_POS                          0
#define PGEN_CURSOR_H_DP_ENCODER0_P0_FLDMASK_LEN                          14

#define REG_3148_DP_ENCODER0_P0                                           (0x3148)
#define PGEN_CURSOR_RGB_COLOR_CODE_0_DP_ENCODER0_P0_FLDMASK               0xffff
#define PGEN_CURSOR_RGB_COLOR_CODE_0_DP_ENCODER0_P0_FLDMASK_POS           0
#define PGEN_CURSOR_RGB_COLOR_CODE_0_DP_ENCODER0_P0_FLDMASK_LEN           16

#define REG_314C_DP_ENCODER0_P0                                           (0x314C)
#define PGEN_CURSOR_RGB_COLOR_CODE_1_DP_ENCODER0_P0_FLDMASK               0xffff
#define PGEN_CURSOR_RGB_COLOR_CODE_1_DP_ENCODER0_P0_FLDMASK_POS           0
#define PGEN_CURSOR_RGB_COLOR_CODE_1_DP_ENCODER0_P0_FLDMASK_LEN           16

#define REG_3150_DP_ENCODER0_P0                                           (0x3150)
#define PGEN_CURSOR_RGB_COLOR_CODE_2_DP_ENCODER0_P0_FLDMASK               0xf
#define PGEN_CURSOR_RGB_COLOR_CODE_2_DP_ENCODER0_P0_FLDMASK_POS           0
#define PGEN_CURSOR_RGB_COLOR_CODE_2_DP_ENCODER0_P0_FLDMASK_LEN           4

#define REG_3154_DP_ENCODER0_P0                                           (0x3154)
#define PGEN_HTOTAL_DP_ENCODER0_P0_FLDMASK                                0x3fff
#define PGEN_HTOTAL_DP_ENCODER0_P0_FLDMASK_POS                            0
#define PGEN_HTOTAL_DP_ENCODER0_P0_FLDMASK_LEN                            14

#define REG_3158_DP_ENCODER0_P0                                           (0x3158)
#define PGEN_HSYNC_RISING_DP_ENCODER0_P0_FLDMASK                          0x3fff
#define PGEN_HSYNC_RISING_DP_ENCODER0_P0_FLDMASK_POS                      0
#define PGEN_HSYNC_RISING_DP_ENCODER0_P0_FLDMASK_LEN                      14

#define REG_315C_DP_ENCODER0_P0                                           (0x315C)
#define PGEN_HSYNC_PULSE_WIDTH_DP_ENCODER0_P0_FLDMASK                     0x3fff
#define PGEN_HSYNC_PULSE_WIDTH_DP_ENCODER0_P0_FLDMASK_POS                 0
#define PGEN_HSYNC_PULSE_WIDTH_DP_ENCODER0_P0_FLDMASK_LEN                 14

#define REG_3160_DP_ENCODER0_P0                                           (0x3160)
#define PGEN_HFDE_START_DP_ENCODER0_P0_FLDMASK                            0x3fff
#define PGEN_HFDE_START_DP_ENCODER0_P0_FLDMASK_POS                        0
#define PGEN_HFDE_START_DP_ENCODER0_P0_FLDMASK_LEN                        14

#define REG_3164_DP_ENCODER0_P0                                           (0x3164)
#define PGEN_HFDE_ACTIVE_WIDTH_DP_ENCODER0_P0_FLDMASK                     0x3fff
#define PGEN_HFDE_ACTIVE_WIDTH_DP_ENCODER0_P0_FLDMASK_POS                 0
#define PGEN_HFDE_ACTIVE_WIDTH_DP_ENCODER0_P0_FLDMASK_LEN                 14

#define REG_3168_DP_ENCODER0_P0                                           (0x3168)
#define PGEN_VTOTAL_DP_ENCODER0_P0_FLDMASK                                0x1fff
#define PGEN_VTOTAL_DP_ENCODER0_P0_FLDMASK_POS                            0
#define PGEN_VTOTAL_DP_ENCODER0_P0_FLDMASK_LEN                            13

#define REG_316C_DP_ENCODER0_P0                                           (0x316C)
#define PGEN_VSYNC_RISING_DP_ENCODER0_P0_FLDMASK                          0x1fff
#define PGEN_VSYNC_RISING_DP_ENCODER0_P0_FLDMASK_POS                      0
#define PGEN_VSYNC_RISING_DP_ENCODER0_P0_FLDMASK_LEN                      13

#define REG_3170_DP_ENCODER0_P0                                           (0x3170)
#define PGEN_VSYNC_PULSE_WIDTH_DP_ENCODER0_P0_FLDMASK                     0x1fff
#define PGEN_VSYNC_PULSE_WIDTH_DP_ENCODER0_P0_FLDMASK_POS                 0
#define PGEN_VSYNC_PULSE_WIDTH_DP_ENCODER0_P0_FLDMASK_LEN                 13

#define REG_3174_DP_ENCODER0_P0                                           (0x3174)
#define PGEN_VFDE_START_DP_ENCODER0_P0_FLDMASK                            0x1fff
#define PGEN_VFDE_START_DP_ENCODER0_P0_FLDMASK_POS                        0
#define PGEN_VFDE_START_DP_ENCODER0_P0_FLDMASK_LEN                        13

#define REG_3178_DP_ENCODER0_P0                                           (0x3178)
#define PGEN_VFDE_ACTIVE_WIDTH_DP_ENCODER0_P0_FLDMASK                     0x1fff
#define PGEN_VFDE_ACTIVE_WIDTH_DP_ENCODER0_P0_FLDMASK_POS                 0
#define PGEN_VFDE_ACTIVE_WIDTH_DP_ENCODER0_P0_FLDMASK_LEN                 13

#define REG_317C_DP_ENCODER0_P0                                           (0x317C)
#define PGEN_PAT_BASE_PIXEL_0_DP_ENCODER0_P0_FLDMASK                      0xfff
#define PGEN_PAT_BASE_PIXEL_0_DP_ENCODER0_P0_FLDMASK_POS                  0
#define PGEN_PAT_BASE_PIXEL_0_DP_ENCODER0_P0_FLDMASK_LEN                  12

#define REG_3180_DP_ENCODER0_P0                                           (0x3180)
#define PGEN_PAT_BASE_PIXEL_1_DP_ENCODER0_P0_FLDMASK                      0xfff
#define PGEN_PAT_BASE_PIXEL_1_DP_ENCODER0_P0_FLDMASK_POS                  0
#define PGEN_PAT_BASE_PIXEL_1_DP_ENCODER0_P0_FLDMASK_LEN                  12

#define REG_3184_DP_ENCODER0_P0                                           (0x3184)
#define PGEN_PAT_BASE_PIXEL_2_DP_ENCODER0_P0_FLDMASK                      0xfff
#define PGEN_PAT_BASE_PIXEL_2_DP_ENCODER0_P0_FLDMASK_POS                  0
#define PGEN_PAT_BASE_PIXEL_2_DP_ENCODER0_P0_FLDMASK_LEN                  12

#define REG_3188_DP_ENCODER0_P0                                           (0x3188)
#define PGEN_INITIAL_H_CNT_DP_ENCODER0_P0_FLDMASK                         0x3fff
#define PGEN_INITIAL_H_CNT_DP_ENCODER0_P0_FLDMASK_POS                     0
#define PGEN_INITIAL_H_CNT_DP_ENCODER0_P0_FLDMASK_LEN                     14

#define REG_318C_DP_ENCODER0_P0                                           (0x318C)
#define PGEN_INITIAL_V_CNT_DP_ENCODER0_P0_FLDMASK                         0x1fff
#define PGEN_INITIAL_V_CNT_DP_ENCODER0_P0_FLDMASK_POS                     0
#define PGEN_INITIAL_V_CNT_DP_ENCODER0_P0_FLDMASK_LEN                     13

#define REG_3190_DP_ENCODER0_P0                                           (0x3190)
#define PGEN_INITIAL_CB_SEL_DP_ENCODER0_P0_FLDMASK                        0x7
#define PGEN_INITIAL_CB_SEL_DP_ENCODER0_P0_FLDMASK_POS                    0
#define PGEN_INITIAL_CB_SEL_DP_ENCODER0_P0_FLDMASK_LEN                    3

#define PGEN_FRAME_8K4K_MODE_EN_DP_ENCODER0_P0_FLDMASK                    0x10
#define PGEN_FRAME_8K4K_MODE_EN_DP_ENCODER0_P0_FLDMASK_POS                4
#define PGEN_FRAME_8K4K_MODE_EN_DP_ENCODER0_P0_FLDMASK_LEN                1

#define PGEN_FRAME_8K4K_MODE_SET_DP_ENCODER0_P0_FLDMASK                   0x20
#define PGEN_FRAME_8K4K_MODE_SET_DP_ENCODER0_P0_FLDMASK_POS               5
#define PGEN_FRAME_8K4K_MODE_SET_DP_ENCODER0_P0_FLDMASK_LEN               1

#define PGEN_INITIAL_H_GRAD_FLAG_DP_ENCODER0_P0_FLDMASK                   0x40
#define PGEN_INITIAL_H_GRAD_FLAG_DP_ENCODER0_P0_FLDMASK_POS               6
#define PGEN_INITIAL_H_GRAD_FLAG_DP_ENCODER0_P0_FLDMASK_LEN               1

#define PGEN_INITIAL_V_GRAD_FLAG_DP_ENCODER0_P0_FLDMASK                   0x80
#define PGEN_INITIAL_V_GRAD_FLAG_DP_ENCODER0_P0_FLDMASK_POS               7
#define PGEN_INITIAL_V_GRAD_FLAG_DP_ENCODER0_P0_FLDMASK_LEN               1

#define PGEN_FRAME_END_H_EN_DP_ENCODER0_P0_FLDMASK                        0x100
#define PGEN_FRAME_END_H_EN_DP_ENCODER0_P0_FLDMASK_POS                    8
#define PGEN_FRAME_END_H_EN_DP_ENCODER0_P0_FLDMASK_LEN                    1

#define PGEN_FRAME_END_V_EN_DP_ENCODER0_P0_FLDMASK                        0x200
#define PGEN_FRAME_END_V_EN_DP_ENCODER0_P0_FLDMASK_POS                    9
#define PGEN_FRAME_END_V_EN_DP_ENCODER0_P0_FLDMASK_LEN                    1

#define REG_3194_DP_ENCODER0_P0                                           (0x3194)
#define PGEN_PAT_EXTRA_PIXEL_0_DP_ENCODER0_P0_FLDMASK                     0xfff
#define PGEN_PAT_EXTRA_PIXEL_0_DP_ENCODER0_P0_FLDMASK_POS                 0
#define PGEN_PAT_EXTRA_PIXEL_0_DP_ENCODER0_P0_FLDMASK_LEN                 12

#define REG_3198_DP_ENCODER0_P0                                           (0x3198)
#define PGEN_PAT_EXTRA_PIXEL_1_DP_ENCODER0_P0_FLDMASK                     0xfff
#define PGEN_PAT_EXTRA_PIXEL_1_DP_ENCODER0_P0_FLDMASK_POS                 0
#define PGEN_PAT_EXTRA_PIXEL_1_DP_ENCODER0_P0_FLDMASK_LEN                 12

#define REG_319C_DP_ENCODER0_P0                                           (0x319C)
#define PGEN_PAT_EXTRA_PIXEL_2_DP_ENCODER0_P0_FLDMASK                     0xfff
#define PGEN_PAT_EXTRA_PIXEL_2_DP_ENCODER0_P0_FLDMASK_POS                 0
#define PGEN_PAT_EXTRA_PIXEL_2_DP_ENCODER0_P0_FLDMASK_LEN                 12

#define REG_31A0_DP_ENCODER0_P0                                           (0x31A0)
#define PGEN_PAT_INCREMENT_0_DP_ENCODER0_P0_FLDMASK                       0xffff
#define PGEN_PAT_INCREMENT_0_DP_ENCODER0_P0_FLDMASK_POS                   0
#define PGEN_PAT_INCREMENT_0_DP_ENCODER0_P0_FLDMASK_LEN                   16

#define REG_31A4_DP_ENCODER0_P0                                           (0x31A4)
#define PGEN_PAT_INCREMENT_1_DP_ENCODER0_P0_FLDMASK                       0x1
#define PGEN_PAT_INCREMENT_1_DP_ENCODER0_P0_FLDMASK_POS                   0
#define PGEN_PAT_INCREMENT_1_DP_ENCODER0_P0_FLDMASK_LEN                   1

#define REG_31A8_DP_ENCODER0_P0                                           (0x31A8)
#define PGEN_PAT_HWIDTH_DP_ENCODER0_P0_FLDMASK                            0x3fff
#define PGEN_PAT_HWIDTH_DP_ENCODER0_P0_FLDMASK_POS                        0
#define PGEN_PAT_HWIDTH_DP_ENCODER0_P0_FLDMASK_LEN                        14

#define REG_31AC_DP_ENCODER0_P0                                           (0x31AC)
#define PGEN_PAT_VWIDTH_DP_ENCODER0_P0_FLDMASK                            0x1fff
#define PGEN_PAT_VWIDTH_DP_ENCODER0_P0_FLDMASK_POS                        0
#define PGEN_PAT_VWIDTH_DP_ENCODER0_P0_FLDMASK_LEN                        13

#define REG_31B0_DP_ENCODER0_P0                                           (0x31B0)
#define PGEN_PAT_RGB_ENABLE_DP_ENCODER0_P0_FLDMASK                        0x7
#define PGEN_PAT_RGB_ENABLE_DP_ENCODER0_P0_FLDMASK_POS                    0
#define PGEN_PAT_RGB_ENABLE_DP_ENCODER0_P0_FLDMASK_LEN                    3

#define PGEN_PATTERN_SEL_DP_ENCODER0_P0_FLDMASK                           0x70
#define PGEN_PATTERN_SEL_DP_ENCODER0_P0_FLDMASK_POS                       4
#define PGEN_PATTERN_SEL_DP_ENCODER0_P0_FLDMASK_LEN                       3

#define PGEN_PAT_DIRECTION_DP_ENCODER0_P0_FLDMASK                         0x80
#define PGEN_PAT_DIRECTION_DP_ENCODER0_P0_FLDMASK_POS                     7
#define PGEN_PAT_DIRECTION_DP_ENCODER0_P0_FLDMASK_LEN                     1

#define PGEN_PAT_GRADIENT_NORMAL_MODE_DP_ENCODER0_P0_FLDMASK              0x100
#define PGEN_PAT_GRADIENT_NORMAL_MODE_DP_ENCODER0_P0_FLDMASK_POS          8
#define PGEN_PAT_GRADIENT_NORMAL_MODE_DP_ENCODER0_P0_FLDMASK_LEN          1

#define PGEN_PAT_COLOR_BAR_GRADIENT_EN_DP_ENCODER0_P0_FLDMASK             0x200
#define PGEN_PAT_COLOR_BAR_GRADIENT_EN_DP_ENCODER0_P0_FLDMASK_POS         9
#define PGEN_PAT_COLOR_BAR_GRADIENT_EN_DP_ENCODER0_P0_FLDMASK_LEN         1

#define PGEN_PAT_CHESSBOARD_NORMAL_MODE_DP_ENCODER0_P0_FLDMASK            0x400
#define PGEN_PAT_CHESSBOARD_NORMAL_MODE_DP_ENCODER0_P0_FLDMASK_POS        10
#define PGEN_PAT_CHESSBOARD_NORMAL_MODE_DP_ENCODER0_P0_FLDMASK_LEN        1

#define PGEN_PAT_EXCHANGE_DP_ENCODER0_P0_FLDMASK                          0x800
#define PGEN_PAT_EXCHANGE_DP_ENCODER0_P0_FLDMASK_POS                      11
#define PGEN_PAT_EXCHANGE_DP_ENCODER0_P0_FLDMASK_LEN                      1

#define PGEN_PAT_RGB_SUB_PIXEL_MASK_DP_ENCODER0_P0_FLDMASK                0x1000
#define PGEN_PAT_RGB_SUB_PIXEL_MASK_DP_ENCODER0_P0_FLDMASK_POS            12
#define PGEN_PAT_RGB_SUB_PIXEL_MASK_DP_ENCODER0_P0_FLDMASK_LEN            1

#define REG_31B4_DP_ENCODER0_P0                                           (0x31B4)
#define PGEN_PAT_THICKNESS_DP_ENCODER0_P0_FLDMASK                         0xf
#define PGEN_PAT_THICKNESS_DP_ENCODER0_P0_FLDMASK_POS                     0
#define PGEN_PAT_THICKNESS_DP_ENCODER0_P0_FLDMASK_LEN                     4

#define REG_31B8_DP_ENCODER0_P0 (0x31B8)
#define ARVR_HB0_DP_ENCODER0_P0_FLDMASK                                   0xff
#define ARVR_HB0_DP_ENCODER0_P0_FLDMASK_POS                               0
#define ARVR_HB0_DP_ENCODER0_P0_FLDMASK_LEN                               8

#define ARVR_HB1_DP_ENCODER0_P0_FLDMASK                                   0xff00
#define ARVR_HB1_DP_ENCODER0_P0_FLDMASK_POS                               8
#define ARVR_HB1_DP_ENCODER0_P0_FLDMASK_LEN                               8

#define REG_31BC_DP_ENCODER0_P0 (0x31BC)
#define ARVR_HB2_DP_ENCODER0_P0_FLDMASK                                   0xff
#define ARVR_HB2_DP_ENCODER0_P0_FLDMASK_POS                               0
#define ARVR_HB2_DP_ENCODER0_P0_FLDMASK_LEN                               8

#define ARVR_HB3_DP_ENCODER0_P0_FLDMASK                                   0xff00
#define ARVR_HB3_DP_ENCODER0_P0_FLDMASK_POS                               8
#define ARVR_HB3_DP_ENCODER0_P0_FLDMASK_LEN                               8

#define REG_31C0_DP_ENCODER0_P0                                           (0x31C0)
#define VIDEO_MUTE_CNT_THRD_DP_ENCODER0_P0_FLDMASK                        0xfff
#define VIDEO_MUTE_CNT_THRD_DP_ENCODER0_P0_FLDMASK_POS                    0
#define VIDEO_MUTE_CNT_THRD_DP_ENCODER0_P0_FLDMASK_LEN                    12

#define REG_31C4_DP_ENCODER0_P0                                           (0x31C4)
#define SPD_HW_BYPASS_MASK_DP_ENCODER0_P0_FLDMASK                         0x400
#define SPD_HW_BYPASS_MASK_DP_ENCODER0_P0_FLDMASK_POS                     10
#define SPD_HW_BYPASS_MASK_DP_ENCODER0_P0_FLDMASK_LEN                     1

#define PPS_HW_BYPASS_MASK_DP_ENCODER0_P0_FLDMASK                         0x800
#define PPS_HW_BYPASS_MASK_DP_ENCODER0_P0_FLDMASK_POS                     11
#define PPS_HW_BYPASS_MASK_DP_ENCODER0_P0_FLDMASK_LEN                     1

#define MST_EN_DP_ENCODER0_P0_FLDMASK                                     0x1000
#define MST_EN_DP_ENCODER0_P0_FLDMASK_POS                                 12
#define MST_EN_DP_ENCODER0_P0_FLDMASK_LEN                                 1

#define DSC_BYPASS_EN_DP_ENCODER0_P0_FLDMASK                              0x2000
#define DSC_BYPASS_EN_DP_ENCODER0_P0_FLDMASK_POS                          13
#define DSC_BYPASS_EN_DP_ENCODER0_P0_FLDMASK_LEN                          1

#define VSC_HW_BYPASS_MASK_DP_ENCODER0_P0_FLDMASK                         0x4000
#define VSC_HW_BYPASS_MASK_DP_ENCODER0_P0_FLDMASK_POS                     14
#define VSC_HW_BYPASS_MASK_DP_ENCODER0_P0_FLDMASK_LEN                     1

#define HDR0_HW_BYPASS_MASK_DP_ENCODER0_P0_FLDMASK                        0x8000
#define HDR0_HW_BYPASS_MASK_DP_ENCODER0_P0_FLDMASK_POS                    15
#define HDR0_HW_BYPASS_MASK_DP_ENCODER0_P0_FLDMASK_LEN                    1

#define REG_31C8_DP_ENCODER0_P0                                           (0x31C8)
#define VSC_EXT_VESA_HB0_DP_ENCODER0_P0_FLDMASK                           0xff
#define VSC_EXT_VESA_HB0_DP_ENCODER0_P0_FLDMASK_POS                       0
#define VSC_EXT_VESA_HB0_DP_ENCODER0_P0_FLDMASK_LEN                       8

#define VSC_EXT_VESA_HB1_DP_ENCODER0_P0_FLDMASK                           0xff00
#define VSC_EXT_VESA_HB1_DP_ENCODER0_P0_FLDMASK_POS                       8
#define VSC_EXT_VESA_HB1_DP_ENCODER0_P0_FLDMASK_LEN                       8

#define REG_31CC_DP_ENCODER0_P0                                           (0x31CC)
#define VSC_EXT_VESA_HB2_DP_ENCODER0_P0_FLDMASK                           0xff
#define VSC_EXT_VESA_HB2_DP_ENCODER0_P0_FLDMASK_POS                       0
#define VSC_EXT_VESA_HB2_DP_ENCODER0_P0_FLDMASK_LEN                       8

#define VSC_EXT_VESA_HB3_DP_ENCODER0_P0_FLDMASK                           0xff00
#define VSC_EXT_VESA_HB3_DP_ENCODER0_P0_FLDMASK_POS                       8
#define VSC_EXT_VESA_HB3_DP_ENCODER0_P0_FLDMASK_LEN                       8

#define REG_31D0_DP_ENCODER0_P0                                           (0x31D0)
#define VSC_EXT_CEA_HB0_DP_ENCODER0_P0_FLDMASK                            0xff
#define VSC_EXT_CEA_HB0_DP_ENCODER0_P0_FLDMASK_POS                        0
#define VSC_EXT_CEA_HB0_DP_ENCODER0_P0_FLDMASK_LEN                        8

#define VSC_EXT_CEA_HB1_DP_ENCODER0_P0_FLDMASK                            0xff00
#define VSC_EXT_CEA_HB1_DP_ENCODER0_P0_FLDMASK_POS                        8
#define VSC_EXT_CEA_HB1_DP_ENCODER0_P0_FLDMASK_LEN                        8

#define REG_31D4_DP_ENCODER0_P0                                           (0x31D4)
#define VSC_EXT_CEA_HB2_DP_ENCODER0_P0_FLDMASK                            0xff
#define VSC_EXT_CEA_HB2_DP_ENCODER0_P0_FLDMASK_POS                        0
#define VSC_EXT_CEA_HB2_DP_ENCODER0_P0_FLDMASK_LEN                        8

#define VSC_EXT_CEA_HB3_DP_ENCODER0_P0_FLDMASK                            0xff00
#define VSC_EXT_CEA_HB3_DP_ENCODER0_P0_FLDMASK_POS                        8
#define VSC_EXT_CEA_HB3_DP_ENCODER0_P0_FLDMASK_LEN                        8

#define REG_31D8_DP_ENCODER0_P0                                           (0x31D8)
#define VSC_EXT_VESA_NUM_DP_ENCODER0_P0_FLDMASK                           0x3f
#define VSC_EXT_VESA_NUM_DP_ENCODER0_P0_FLDMASK_POS                       0
#define VSC_EXT_VESA_NUM_DP_ENCODER0_P0_FLDMASK_LEN                       6

#define VSC_EXT_CEA_NUM_DP_ENCODER0_P0_FLDMASK                            0x3f00
#define VSC_EXT_CEA_NUM_DP_ENCODER0_P0_FLDMASK_POS                        8
#define VSC_EXT_CEA_NUM_DP_ENCODER0_P0_FLDMASK_LEN                        6

#define REG_31DC_DP_ENCODER0_P0                                           (0x31DC)
#define HDR0_CFG_DP_ENCODER0_P0_FLDMASK                                   0xff
#define HDR0_CFG_DP_ENCODER0_P0_FLDMASK_POS                               0
#define HDR0_CFG_DP_ENCODER0_P0_FLDMASK_LEN                               8

#define RESERVED_CFG_DP_ENCODER0_P0_FLDMASK                               0xff00
#define RESERVED_CFG_DP_ENCODER0_P0_FLDMASK_POS                           8
#define RESERVED_CFG_DP_ENCODER0_P0_FLDMASK_LEN                           8

#define REG_31E0_DP_ENCODER0_P0                                           (0x31E0)
#define RESERVED_HB0_DP_ENCODER0_P0_FLDMASK                               0xff
#define RESERVED_HB0_DP_ENCODER0_P0_FLDMASK_POS                           0
#define RESERVED_HB0_DP_ENCODER0_P0_FLDMASK_LEN                           8

#define RESERVED_HB1_DP_ENCODER0_P0_FLDMASK                               0xff00
#define RESERVED_HB1_DP_ENCODER0_P0_FLDMASK_POS                           8
#define RESERVED_HB1_DP_ENCODER0_P0_FLDMASK_LEN                           8

#define REG_31E4_DP_ENCODER0_P0                                           (0x31E4)
#define RESERVED_HB2_DP_ENCODER0_P0_FLDMASK                               0xff
#define RESERVED_HB2_DP_ENCODER0_P0_FLDMASK_POS                           0
#define RESERVED_HB2_DP_ENCODER0_P0_FLDMASK_LEN                           8

#define RESERVED_HB3_DP_ENCODER0_P0_FLDMASK                               0xff00
#define RESERVED_HB3_DP_ENCODER0_P0_FLDMASK_POS                           8
#define RESERVED_HB3_DP_ENCODER0_P0_FLDMASK_LEN                           8

#define REG_31E8_DP_ENCODER0_P0                                           (0x31E8)
#define PPS_CFG_DP_ENCODER0_P0_FLDMASK                                    0xff
#define PPS_CFG_DP_ENCODER0_P0_FLDMASK_POS                                0
#define PPS_CFG_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define SDP_SPLIT_FIFO_READ_START_POINT_DP_ENCODER0_P0_FLDMASK            0xf000
#define SDP_SPLIT_FIFO_READ_START_POINT_DP_ENCODER0_P0_FLDMASK_POS        12
#define SDP_SPLIT_FIFO_READ_START_POINT_DP_ENCODER0_P0_FLDMASK_LEN        4

#define REG_31EC_DP_ENCODER0_P0                                           (0x31EC)
#define VIDEO_M_CODE_FROM_DPRX_DP_ENCODER0_P0_FLDMASK                     0x1
#define VIDEO_M_CODE_FROM_DPRX_DP_ENCODER0_P0_FLDMASK_POS                 0
#define VIDEO_M_CODE_FROM_DPRX_DP_ENCODER0_P0_FLDMASK_LEN                 1

#define MSA_MISC_FROM_DPRX_DP_ENCODER0_P0_FLDMASK                         0x2
#define MSA_MISC_FROM_DPRX_DP_ENCODER0_P0_FLDMASK_POS                     1
#define MSA_MISC_FROM_DPRX_DP_ENCODER0_P0_FLDMASK_LEN                     1

#define ADS_CFG_DP_ENCODER0_P0_FLDMASK                                    0x4
#define ADS_CFG_DP_ENCODER0_P0_FLDMASK_POS                                2
#define ADS_CFG_DP_ENCODER0_P0_FLDMASK_LEN                                1

#define ADS_MODE_DP_ENCODER0_P0_FLDMASK                                   0x8
#define ADS_MODE_DP_ENCODER0_P0_FLDMASK_POS                               3
#define ADS_MODE_DP_ENCODER0_P0_FLDMASK_LEN                               1

#define AUDIO_CH_SRC_SEL_DP_ENCODER0_P0_FLDMASK                           0x10
#define AUDIO_CH_SRC_SEL_DP_ENCODER0_P0_FLDMASK_POS                       4
#define AUDIO_CH_SRC_SEL_DP_ENCODER0_P0_FLDMASK_LEN                       1
#define AUDIO_M_CODE_FROM_DPRX_DP_ENCODER0_P0_FLDMASK                     0x20
#define AUDIO_M_CODE_FROM_DPRX_DP_ENCODER0_P0_FLDMASK_POS                 5
#define AUDIO_M_CODE_FROM_DPRX_DP_ENCODER0_P0_FLDMASK_LEN                 1

#define ISRC1_HB3_DP_ENCODER0_P0_FLDMASK                                  0xff00
#define ISRC1_HB3_DP_ENCODER0_P0_FLDMASK_POS                              8
#define ISRC1_HB3_DP_ENCODER0_P0_FLDMASK_LEN                              8

#define REG_31F0_DP_ENCODER0_P0                                           (0x31F0)
#define ADS_HB0_DP_ENCODER0_P0_FLDMASK                                    0xff
#define ADS_HB0_DP_ENCODER0_P0_FLDMASK_POS                                0
#define ADS_HB0_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define ADS_HB1_DP_ENCODER0_P0_FLDMASK                                    0xff00
#define ADS_HB1_DP_ENCODER0_P0_FLDMASK_POS                                8
#define ADS_HB1_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define REG_31F8_DP_ENCODER0_P0                                           (0x31F8)
#define ADS_HB2_DP_ENCODER0_P0_FLDMASK                                    0xff
#define ADS_HB2_DP_ENCODER0_P0_FLDMASK_POS                                0
#define ADS_HB2_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define ADS_HB3_DP_ENCODER0_P0_FLDMASK                                    0xff00
#define ADS_HB3_DP_ENCODER0_P0_FLDMASK_POS                                8
#define ADS_HB3_DP_ENCODER0_P0_FLDMASK_LEN                                8

#define REG_31FC_DP_ENCODER0_P0                                           (0x31FC)
#define VIDEO_ARBITER_DE_LAST_NUM0_SW_DP_ENCODER0_P0_FLDMASK              0x3
#define VIDEO_ARBITER_DE_LAST_NUM0_SW_DP_ENCODER0_P0_FLDMASK_POS          0
#define VIDEO_ARBITER_DE_LAST_NUM0_SW_DP_ENCODER0_P0_FLDMASK_LEN          2

#define VIDEO_ARBITER_DE_LAST_NUM1_SW_DP_ENCODER0_P0_FLDMASK              0xc
#define VIDEO_ARBITER_DE_LAST_NUM1_SW_DP_ENCODER0_P0_FLDMASK_POS          2
#define VIDEO_ARBITER_DE_LAST_NUM1_SW_DP_ENCODER0_P0_FLDMASK_LEN          2

#define VIDEO_ARBITER_DE_LAST_NUM2_SW_DP_ENCODER0_P0_FLDMASK              0x30
#define VIDEO_ARBITER_DE_LAST_NUM2_SW_DP_ENCODER0_P0_FLDMASK_POS          4
#define VIDEO_ARBITER_DE_LAST_NUM2_SW_DP_ENCODER0_P0_FLDMASK_LEN          2

#define VIDEO_ARBITER_DE_LAST_NUM3_SW_DP_ENCODER0_P0_FLDMASK              0xc0
#define VIDEO_ARBITER_DE_LAST_NUM3_SW_DP_ENCODER0_P0_FLDMASK_POS          6
#define VIDEO_ARBITER_DE_LAST_NUM3_SW_DP_ENCODER0_P0_FLDMASK_LEN          2

#define HDE_NUM_EVEN_EN_SW_LANE0_DP_ENCODER0_P0_FLDMASK                   0x100
#define HDE_NUM_EVEN_EN_SW_LANE0_DP_ENCODER0_P0_FLDMASK_POS               8
#define HDE_NUM_EVEN_EN_SW_LANE0_DP_ENCODER0_P0_FLDMASK_LEN               1

#define HDE_NUM_EVEN_EN_SW_LANE1_DP_ENCODER0_P0_FLDMASK                   0x200
#define HDE_NUM_EVEN_EN_SW_LANE1_DP_ENCODER0_P0_FLDMASK_POS               9
#define HDE_NUM_EVEN_EN_SW_LANE1_DP_ENCODER0_P0_FLDMASK_LEN               1

#define HDE_NUM_EVEN_EN_SW_LANE2_DP_ENCODER0_P0_FLDMASK                   0x400
#define HDE_NUM_EVEN_EN_SW_LANE2_DP_ENCODER0_P0_FLDMASK_POS               10
#define HDE_NUM_EVEN_EN_SW_LANE2_DP_ENCODER0_P0_FLDMASK_LEN               1

#define HDE_NUM_EVEN_EN_SW_LANE3_DP_ENCODER0_P0_FLDMASK                   0x800
#define HDE_NUM_EVEN_EN_SW_LANE3_DP_ENCODER0_P0_FLDMASK_POS               11
#define HDE_NUM_EVEN_EN_SW_LANE3_DP_ENCODER0_P0_FLDMASK_LEN               1

#define DE_LAST_NUM_SW_DP_ENCODER0_P0_FLDMASK                             0x3000
#define DE_LAST_NUM_SW_DP_ENCODER0_P0_FLDMASK_POS                         12
#define DE_LAST_NUM_SW_DP_ENCODER0_P0_FLDMASK_LEN                         2

#define REG_3200_DP_ENCODER1_P0                                           (0x3200)
#define SDP_DB0_DP_ENCODER1_P0_FLDMASK                                    0xff
#define SDP_DB0_DP_ENCODER1_P0_FLDMASK_POS                                0
#define SDP_DB0_DP_ENCODER1_P0_FLDMASK_LEN                                8

#define SDP_DB1_DP_ENCODER1_P0_FLDMASK                                    0xff00
#define SDP_DB1_DP_ENCODER1_P0_FLDMASK_POS                                8
#define SDP_DB1_DP_ENCODER1_P0_FLDMASK_LEN                                8

#define REG_3204_DP_ENCODER1_P0                                           (0x3204)
#define SDP_DB2_DP_ENCODER1_P0_FLDMASK                                    0xff
#define SDP_DB2_DP_ENCODER1_P0_FLDMASK_POS                                0
#define SDP_DB2_DP_ENCODER1_P0_FLDMASK_LEN                                8

#define SDP_DB3_DP_ENCODER1_P0_FLDMASK                                    0xff00
#define SDP_DB3_DP_ENCODER1_P0_FLDMASK_POS                                8
#define SDP_DB3_DP_ENCODER1_P0_FLDMASK_LEN                                8

#define REG_3208_DP_ENCODER1_P0                                           (0x3208)
#define SDP_DB4_DP_ENCODER1_P0_FLDMASK                                    0xff
#define SDP_DB4_DP_ENCODER1_P0_FLDMASK_POS                                0
#define SDP_DB4_DP_ENCODER1_P0_FLDMASK_LEN                                8

#define SDP_DB5_DP_ENCODER1_P0_FLDMASK                                    0xff00
#define SDP_DB5_DP_ENCODER1_P0_FLDMASK_POS                                8
#define SDP_DB5_DP_ENCODER1_P0_FLDMASK_LEN                                8

#define REG_320C_DP_ENCODER1_P0                                           (0x320C)
#define SDP_DB6_DP_ENCODER1_P0_FLDMASK                                    0xff
#define SDP_DB6_DP_ENCODER1_P0_FLDMASK_POS                                0
#define SDP_DB6_DP_ENCODER1_P0_FLDMASK_LEN                                8

#define SDP_DB7_DP_ENCODER1_P0_FLDMASK                                    0xff00
#define SDP_DB7_DP_ENCODER1_P0_FLDMASK_POS                                8
#define SDP_DB7_DP_ENCODER1_P0_FLDMASK_LEN                                8

#define REG_3210_DP_ENCODER1_P0                                           (0x3210)
#define SDP_DB8_DP_ENCODER1_P0_FLDMASK                                    0xff
#define SDP_DB8_DP_ENCODER1_P0_FLDMASK_POS                                0
#define SDP_DB8_DP_ENCODER1_P0_FLDMASK_LEN                                8

#define SDP_DB9_DP_ENCODER1_P0_FLDMASK                                    0xff00
#define SDP_DB9_DP_ENCODER1_P0_FLDMASK_POS                                8
#define SDP_DB9_DP_ENCODER1_P0_FLDMASK_LEN                                8

#define REG_3214_DP_ENCODER1_P0                                           (0x3214)
#define SDP_DB10_DP_ENCODER1_P0_FLDMASK                                   0xff
#define SDP_DB10_DP_ENCODER1_P0_FLDMASK_POS                               0
#define SDP_DB10_DP_ENCODER1_P0_FLDMASK_LEN                               8

#define SDP_DB11_DP_ENCODER1_P0_FLDMASK                                   0xff00
#define SDP_DB11_DP_ENCODER1_P0_FLDMASK_POS                               8
#define SDP_DB11_DP_ENCODER1_P0_FLDMASK_LEN                               8

#define REG_3218_DP_ENCODER1_P0                                           (0x3218)
#define SDP_DB12_DP_ENCODER1_P0_FLDMASK                                   0xff
#define SDP_DB12_DP_ENCODER1_P0_FLDMASK_POS                               0
#define SDP_DB12_DP_ENCODER1_P0_FLDMASK_LEN                               8

#define SDP_DB13_DP_ENCODER1_P0_FLDMASK                                   0xff00
#define SDP_DB13_DP_ENCODER1_P0_FLDMASK_POS                               8
#define SDP_DB13_DP_ENCODER1_P0_FLDMASK_LEN                               8

#define REG_321C_DP_ENCODER1_P0                                           (0x321C)
#define SDP_DB14_DP_ENCODER1_P0_FLDMASK                                   0xff
#define SDP_DB14_DP_ENCODER1_P0_FLDMASK_POS                               0
#define SDP_DB14_DP_ENCODER1_P0_FLDMASK_LEN                               8

#define SDP_DB15_DP_ENCODER1_P0_FLDMASK                                   0xff00
#define SDP_DB15_DP_ENCODER1_P0_FLDMASK_POS                               8
#define SDP_DB15_DP_ENCODER1_P0_FLDMASK_LEN                               8

#define REG_3220_DP_ENCODER1_P0                                           (0x3220)
#define SDP_DB16_DP_ENCODER1_P0_FLDMASK                                   0xff
#define SDP_DB16_DP_ENCODER1_P0_FLDMASK_POS                               0
#define SDP_DB16_DP_ENCODER1_P0_FLDMASK_LEN                               8

#define SDP_DB17_DP_ENCODER1_P0_FLDMASK                                   0xff00
#define SDP_DB17_DP_ENCODER1_P0_FLDMASK_POS                               8
#define SDP_DB17_DP_ENCODER1_P0_FLDMASK_LEN                               8

#define REG_3224_DP_ENCODER1_P0                                           (0x3224)
#define SDP_DB18_DP_ENCODER1_P0_FLDMASK                                   0xff
#define SDP_DB18_DP_ENCODER1_P0_FLDMASK_POS                               0
#define SDP_DB18_DP_ENCODER1_P0_FLDMASK_LEN                               8

#define SDP_DB19_DP_ENCODER1_P0_FLDMASK                                   0xff00
#define SDP_DB19_DP_ENCODER1_P0_FLDMASK_POS                               8
#define SDP_DB19_DP_ENCODER1_P0_FLDMASK_LEN                               8

#define REG_3228_DP_ENCODER1_P0                                           (0x3228)
#define SDP_DB20_DP_ENCODER1_P0_FLDMASK                                   0xff
#define SDP_DB20_DP_ENCODER1_P0_FLDMASK_POS                               0
#define SDP_DB20_DP_ENCODER1_P0_FLDMASK_LEN                               8

#define SDP_DB21_DP_ENCODER1_P0_FLDMASK                                   0xff00
#define SDP_DB21_DP_ENCODER1_P0_FLDMASK_POS                               8
#define SDP_DB21_DP_ENCODER1_P0_FLDMASK_LEN                               8

#define REG_322C_DP_ENCODER1_P0                                           (0x322C)
#define SDP_DB22_DP_ENCODER1_P0_FLDMASK                                   0xff
#define SDP_DB22_DP_ENCODER1_P0_FLDMASK_POS                               0
#define SDP_DB22_DP_ENCODER1_P0_FLDMASK_LEN                               8

#define SDP_DB23_DP_ENCODER1_P0_FLDMASK                                   0xff00
#define SDP_DB23_DP_ENCODER1_P0_FLDMASK_POS                               8
#define SDP_DB23_DP_ENCODER1_P0_FLDMASK_LEN                               8

#define REG_3230_DP_ENCODER1_P0                                           (0x3230)
#define SDP_DB24_DP_ENCODER1_P0_FLDMASK                                   0xff
#define SDP_DB24_DP_ENCODER1_P0_FLDMASK_POS                               0
#define SDP_DB24_DP_ENCODER1_P0_FLDMASK_LEN                               8

#define SDP_DB25_DP_ENCODER1_P0_FLDMASK                                   0xff00
#define SDP_DB25_DP_ENCODER1_P0_FLDMASK_POS                               8
#define SDP_DB25_DP_ENCODER1_P0_FLDMASK_LEN                               8

#define REG_3234_DP_ENCODER1_P0                                           (0x3234)
#define SDP_DB26_DP_ENCODER1_P0_FLDMASK                                   0xff
#define SDP_DB26_DP_ENCODER1_P0_FLDMASK_POS                               0
#define SDP_DB26_DP_ENCODER1_P0_FLDMASK_LEN                               8

#define SDP_DB27_DP_ENCODER1_P0_FLDMASK                                   0xff00
#define SDP_DB27_DP_ENCODER1_P0_FLDMASK_POS                               8
#define SDP_DB27_DP_ENCODER1_P0_FLDMASK_LEN                               8

#define REG_3238_DP_ENCODER1_P0                                           (0x3238)
#define SDP_DB28_DP_ENCODER1_P0_FLDMASK                                   0xff
#define SDP_DB28_DP_ENCODER1_P0_FLDMASK_POS                               0
#define SDP_DB28_DP_ENCODER1_P0_FLDMASK_LEN                               8

#define SDP_DB29_DP_ENCODER1_P0_FLDMASK                                   0xff00
#define SDP_DB29_DP_ENCODER1_P0_FLDMASK_POS                               8
#define SDP_DB29_DP_ENCODER1_P0_FLDMASK_LEN                               8

#define REG_323C_DP_ENCODER1_P0                                           (0x323C)
#define SDP_DB30_DP_ENCODER1_P0_FLDMASK                                   0xff
#define SDP_DB30_DP_ENCODER1_P0_FLDMASK_POS                               0
#define SDP_DB30_DP_ENCODER1_P0_FLDMASK_LEN                               8

#define SDP_DB31_DP_ENCODER1_P0_FLDMASK                                   0xff00
#define SDP_DB31_DP_ENCODER1_P0_FLDMASK_POS                               8
#define SDP_DB31_DP_ENCODER1_P0_FLDMASK_LEN                               8

#define REG_3240_DP_ENCODER1_P0                                           (0x3240)
#define SDP_DB0_R_DP_ENCODER1_P0_FLDMASK                                  0xff
#define SDP_DB0_R_DP_ENCODER1_P0_FLDMASK_POS                              0
#define SDP_DB0_R_DP_ENCODER1_P0_FLDMASK_LEN                              8

#define SDP_DB1_R_DP_ENCODER1_P0_FLDMASK                                  0xff00
#define SDP_DB1_R_DP_ENCODER1_P0_FLDMASK_POS                              8
#define SDP_DB1_R_DP_ENCODER1_P0_FLDMASK_LEN                              8

#define REG_3244_DP_ENCODER1_P0                                           (0x3244)
#define SDP_DB2_R_DP_ENCODER1_P0_FLDMASK                                  0xff
#define SDP_DB2_R_DP_ENCODER1_P0_FLDMASK_POS                              0
#define SDP_DB2_R_DP_ENCODER1_P0_FLDMASK_LEN                              8

#define SDP_DB3_R_DP_ENCODER1_P0_FLDMASK                                  0xff00
#define SDP_DB3_R_DP_ENCODER1_P0_FLDMASK_POS                              8
#define SDP_DB3_R_DP_ENCODER1_P0_FLDMASK_LEN                              8

#define REG_3248_DP_ENCODER1_P0                                           (0x3248)
#define SDP_DB4_R_DP_ENCODER1_P0_FLDMASK                                  0xff
#define SDP_DB4_R_DP_ENCODER1_P0_FLDMASK_POS                              0
#define SDP_DB4_R_DP_ENCODER1_P0_FLDMASK_LEN                              8

#define SDP_DB5_R_DP_ENCODER1_P0_FLDMASK                                  0xff00
#define SDP_DB5_R_DP_ENCODER1_P0_FLDMASK_POS                              8
#define SDP_DB5_R_DP_ENCODER1_P0_FLDMASK_LEN                              8

#define REG_324C_DP_ENCODER1_P0                                           (0x324C)
#define SDP_DB6_R_DP_ENCODER1_P0_FLDMASK                                  0xff
#define SDP_DB6_R_DP_ENCODER1_P0_FLDMASK_POS                              0
#define SDP_DB6_R_DP_ENCODER1_P0_FLDMASK_LEN                              8

#define SDP_DB7_R_DP_ENCODER1_P0_FLDMASK                                  0xff00
#define SDP_DB7_R_DP_ENCODER1_P0_FLDMASK_POS                              8
#define SDP_DB7_R_DP_ENCODER1_P0_FLDMASK_LEN                              8

#define REG_3250_DP_ENCODER1_P0                                           (0x3250)
#define SDP_DB8_R_DP_ENCODER1_P0_FLDMASK                                  0xff
#define SDP_DB8_R_DP_ENCODER1_P0_FLDMASK_POS                              0
#define SDP_DB8_R_DP_ENCODER1_P0_FLDMASK_LEN                              8

#define SDP_DB9_R_DP_ENCODER1_P0_FLDMASK                                  0xff00
#define SDP_DB9_R_DP_ENCODER1_P0_FLDMASK_POS                              8
#define SDP_DB9_R_DP_ENCODER1_P0_FLDMASK_LEN                              8

#define REG_3254_DP_ENCODER1_P0                                           (0x3254)
#define SDP_DB10_R_DP_ENCODER1_P0_FLDMASK                                 0xff
#define SDP_DB10_R_DP_ENCODER1_P0_FLDMASK_POS                             0
#define SDP_DB10_R_DP_ENCODER1_P0_FLDMASK_LEN                             8

#define SDP_DB11_R_DP_ENCODER1_P0_FLDMASK                                 0xff00
#define SDP_DB11_R_DP_ENCODER1_P0_FLDMASK_POS                             8
#define SDP_DB11_R_DP_ENCODER1_P0_FLDMASK_LEN                             8

#define REG_3258_DP_ENCODER1_P0                                           (0x3258)
#define SDP_DB12_R_DP_ENCODER1_P0_FLDMASK                                 0xff
#define SDP_DB12_R_DP_ENCODER1_P0_FLDMASK_POS                             0
#define SDP_DB12_R_DP_ENCODER1_P0_FLDMASK_LEN                             8

#define SDP_DB13_R_DP_ENCODER1_P0_FLDMASK                                 0xff00
#define SDP_DB13_R_DP_ENCODER1_P0_FLDMASK_POS                             8
#define SDP_DB13_R_DP_ENCODER1_P0_FLDMASK_LEN                             8

#define REG_325C_DP_ENCODER1_P0                                           (0x325C)
#define SDP_DB14_R_DP_ENCODER1_P0_FLDMASK                                 0xff
#define SDP_DB14_R_DP_ENCODER1_P0_FLDMASK_POS                             0
#define SDP_DB14_R_DP_ENCODER1_P0_FLDMASK_LEN                             8

#define SDP_DB15_R_DP_ENCODER1_P0_FLDMASK                                 0xff00
#define SDP_DB15_R_DP_ENCODER1_P0_FLDMASK_POS                             8
#define SDP_DB15_R_DP_ENCODER1_P0_FLDMASK_LEN                             8

#define REG_3260_DP_ENCODER1_P0                                           (0x3260)
#define SDP_DB16_R_DP_ENCODER1_P0_FLDMASK                                 0xff
#define SDP_DB16_R_DP_ENCODER1_P0_FLDMASK_POS                             0
#define SDP_DB16_R_DP_ENCODER1_P0_FLDMASK_LEN                             8

#define SDP_DB17_R_DP_ENCODER1_P0_FLDMASK                                 0xff00
#define SDP_DB17_R_DP_ENCODER1_P0_FLDMASK_POS                             8
#define SDP_DB17_R_DP_ENCODER1_P0_FLDMASK_LEN                             8

#define REG_3264_DP_ENCODER1_P0                                           (0x3264)
#define SDP_DB18_R_DP_ENCODER1_P0_FLDMASK                                 0xff
#define SDP_DB18_R_DP_ENCODER1_P0_FLDMASK_POS                             0
#define SDP_DB18_R_DP_ENCODER1_P0_FLDMASK_LEN                             8

#define SDP_DB19_R_DP_ENCODER1_P0_FLDMASK                                 0xff00
#define SDP_DB19_R_DP_ENCODER1_P0_FLDMASK_POS                             8
#define SDP_DB19_R_DP_ENCODER1_P0_FLDMASK_LEN                             8

#define REG_3268_DP_ENCODER1_P0                                           (0x3268)
#define SDP_DB20_R_DP_ENCODER1_P0_FLDMASK                                 0xff
#define SDP_DB20_R_DP_ENCODER1_P0_FLDMASK_POS                             0
#define SDP_DB20_R_DP_ENCODER1_P0_FLDMASK_LEN                             8

#define SDP_DB21_R_DP_ENCODER1_P0_FLDMASK                                 0xff00
#define SDP_DB21_R_DP_ENCODER1_P0_FLDMASK_POS                             8
#define SDP_DB21_R_DP_ENCODER1_P0_FLDMASK_LEN                             8

#define REG_326C_DP_ENCODER1_P0                                           (0x326C)
#define SDP_DB22_R_DP_ENCODER1_P0_FLDMASK                                 0xff
#define SDP_DB22_R_DP_ENCODER1_P0_FLDMASK_POS                             0
#define SDP_DB22_R_DP_ENCODER1_P0_FLDMASK_LEN                             8

#define SDP_DB23_R_DP_ENCODER1_P0_FLDMASK                                 0xff00
#define SDP_DB23_R_DP_ENCODER1_P0_FLDMASK_POS                             8
#define SDP_DB23_R_DP_ENCODER1_P0_FLDMASK_LEN                             8

#define REG_3270_DP_ENCODER1_P0                                           (0x3270)
#define SDP_DB24_R_DP_ENCODER1_P0_FLDMASK                                 0xff
#define SDP_DB24_R_DP_ENCODER1_P0_FLDMASK_POS                             0
#define SDP_DB24_R_DP_ENCODER1_P0_FLDMASK_LEN                             8

#define SDP_DB25_R_DP_ENCODER1_P0_FLDMASK                                 0xff00
#define SDP_DB25_R_DP_ENCODER1_P0_FLDMASK_POS                             8
#define SDP_DB25_R_DP_ENCODER1_P0_FLDMASK_LEN                             8

#define REG_3274_DP_ENCODER1_P0                                           (0x3274)
#define SDP_DB26_R_DP_ENCODER1_P0_FLDMASK                                 0xff
#define SDP_DB26_R_DP_ENCODER1_P0_FLDMASK_POS                             0
#define SDP_DB26_R_DP_ENCODER1_P0_FLDMASK_LEN                             8

#define SDP_DB27_R_DP_ENCODER1_P0_FLDMASK                                 0xff00
#define SDP_DB27_R_DP_ENCODER1_P0_FLDMASK_POS                             8
#define SDP_DB27_R_DP_ENCODER1_P0_FLDMASK_LEN                             8

#define REG_3278_DP_ENCODER1_P0                                           (0x3278)
#define SDP_DB28_R_DP_ENCODER1_P0_FLDMASK                                 0xff
#define SDP_DB28_R_DP_ENCODER1_P0_FLDMASK_POS                             0
#define SDP_DB28_R_DP_ENCODER1_P0_FLDMASK_LEN                             8

#define SDP_DB29_R_DP_ENCODER1_P0_FLDMASK                                 0xff00
#define SDP_DB29_R_DP_ENCODER1_P0_FLDMASK_POS                             8
#define SDP_DB29_R_DP_ENCODER1_P0_FLDMASK_LEN                             8

#define REG_327C_DP_ENCODER1_P0                                           (0x327C)
#define SDP_DB30_R_DP_ENCODER1_P0_FLDMASK                                 0xff
#define SDP_DB30_R_DP_ENCODER1_P0_FLDMASK_POS                             0
#define SDP_DB30_R_DP_ENCODER1_P0_FLDMASK_LEN                             8

#define SDP_DB31_R_DP_ENCODER1_P0_FLDMASK                                 0xff00
#define SDP_DB31_R_DP_ENCODER1_P0_FLDMASK_POS                             8
#define SDP_DB31_R_DP_ENCODER1_P0_FLDMASK_LEN                             8

#define REG_3280_DP_ENCODER1_P0                                           (0x3280)
#define SDP_PACKET_TYPE_DP_ENCODER1_P0_FLDMASK                            0x1f
#define SDP_PACKET_TYPE_DP_ENCODER1_P0_FLDMASK_POS                        0
#define SDP_PACKET_TYPE_DP_ENCODER1_P0_FLDMASK_LEN                        5

#define SDP_PACKET_W_DP_ENCODER1_P0_FLDMASK                               0x20
#define SDP_PACKET_W_DP_ENCODER1_P0_FLDMASK_POS                           5
#define SDP_PACKET_W_DP_ENCODER1_P0_FLDMASK_LEN                           1

#define SDP_PACKET_R_DP_ENCODER1_P0_FLDMASK                               0x40
#define SDP_PACKET_R_DP_ENCODER1_P0_FLDMASK_POS                           6
#define SDP_PACKET_R_DP_ENCODER1_P0_FLDMASK_LEN                           1

#define REG_3284_DP_ENCODER1_P0 (0x3284)
#define MN_COMPRESSED_RATIO_EN_DP_ENCODER1_P0_FLDMASK                     0x1
#define MN_COMPRESSED_RATIO_EN_DP_ENCODER1_P0_FLDMASK_POS                 0
#define MN_COMPRESSED_RATIO_EN_DP_ENCODER1_P0_FLDMASK_LEN                 1

#define MN_GATED_BY_PSR_ACTIVE_EN_DP_ENCODER1_P0_FLDMASK                  0x2
#define MN_GATED_BY_PSR_ACTIVE_EN_DP_ENCODER1_P0_FLDMASK_POS              1
#define MN_GATED_BY_PSR_ACTIVE_EN_DP_ENCODER1_P0_FLDMASK_LEN              1

#define MN_COMPRESSED_RATIO_INT_DP_ENCODER1_P0_FLDMASK                    0x70
#define MN_COMPRESSED_RATIO_INT_DP_ENCODER1_P0_FLDMASK_POS                4
#define MN_COMPRESSED_RATIO_INT_DP_ENCODER1_P0_FLDMASK_LEN                3

#define PSR_PWR_CTRL_RESET_SW_DP_ENCODER1_P0_FLDMASK                      0x80
#define PSR_PWR_CTRL_RESET_SW_DP_ENCODER1_P0_FLDMASK_POS                  7
#define PSR_PWR_CTRL_RESET_SW_DP_ENCODER1_P0_FLDMASK_LEN                  1

#define PSR_SDP_RESET_SW_DP_ENCODER1_P0_FLDMASK                           0x100
#define PSR_SDP_RESET_SW_DP_ENCODER1_P0_FLDMASK_POS                       8
#define PSR_SDP_RESET_SW_DP_ENCODER1_P0_FLDMASK_LEN                       1

#define TIMING_GEN_RESET_SW_DP_ENCODER1_P0_FLDMASK                        0x200
#define TIMING_GEN_RESET_SW_DP_ENCODER1_P0_FLDMASK_POS                    9
#define TIMING_GEN_RESET_SW_DP_ENCODER1_P0_FLDMASK_LEN                    1

#define TIMING_DETECT_RESET_SW_DP_ENCODER1_P0_FLDMASK                     0x400
#define TIMING_DETECT_RESET_SW_DP_ENCODER1_P0_FLDMASK_POS                 10
#define TIMING_DETECT_RESET_SW_DP_ENCODER1_P0_FLDMASK_LEN                 1

#define DSC_PACKER_RESET_SW_DP_ENCODER1_P0_FLDMASK                        0x800
#define DSC_PACKER_RESET_SW_DP_ENCODER1_P0_FLDMASK_POS                    11
#define DSC_PACKER_RESET_SW_DP_ENCODER1_P0_FLDMASK_LEN                    1

#define CRC_RESET_SW_DP_ENCODER1_P0_FLDMASK                               0x1000
#define CRC_RESET_SW_DP_ENCODER1_P0_FLDMASK_POS                           12
#define CRC_RESET_SW_DP_ENCODER1_P0_FLDMASK_LEN                           1

#define FRAME_SYNC_RESET_SW_DP_ENCODER1_P0_FLDMASK                        0x2000
#define FRAME_SYNC_RESET_SW_DP_ENCODER1_P0_FLDMASK_POS                    13
#define FRAME_SYNC_RESET_SW_DP_ENCODER1_P0_FLDMASK_LEN                    1

#define HBLANK_FOR_SDP_RESET_SW_DP_ENCODER1_P0_FLDMASK                    0x4000
#define HBLANK_FOR_SDP_RESET_SW_DP_ENCODER1_P0_FLDMASK_POS                14
#define HBLANK_FOR_SDP_RESET_SW_DP_ENCODER1_P0_FLDMASK_LEN                1

#define MN_GEN_FOR_MSA_RESET_SW_DP_ENCODER1_P0_FLDMASK                    0x8000
#define MN_GEN_FOR_MSA_RESET_SW_DP_ENCODER1_P0_FLDMASK_POS                15
#define MN_GEN_FOR_MSA_RESET_SW_DP_ENCODER1_P0_FLDMASK_LEN                1

#define REG_3288_DP_ENCODER1_P0 (0x3288)
#define MN_COMPRESSED_RATIO_DENOM_DP_ENCODER1_P0_FLDMASK                  0x7f
#define MN_COMPRESSED_RATIO_DENOM_DP_ENCODER1_P0_FLDMASK_POS              0
#define MN_COMPRESSED_RATIO_DENOM_DP_ENCODER1_P0_FLDMASK_LEN              7

#define MN_COMPRESSED_RATIO_NUMER_DP_ENCODER1_P0_FLDMASK                  0x7f00
#define MN_COMPRESSED_RATIO_NUMER_DP_ENCODER1_P0_FLDMASK_POS              8
#define MN_COMPRESSED_RATIO_NUMER_DP_ENCODER1_P0_FLDMASK_LEN              7

#define REG_328C_DP_ENCODER1_P0 (0x328C)
#define VSC_SW_HW_SEL_VESA_DP_ENCODER1_P0_FLDMASK                         0x1
#define VSC_SW_HW_SEL_VESA_DP_ENCODER1_P0_FLDMASK_POS                     0
#define VSC_SW_HW_SEL_VESA_DP_ENCODER1_P0_FLDMASK_LEN                     1

#define VSC_SRAM_HW_RST_VESA_DP_ENCODER1_P0_FLDMASK                       0x2
#define VSC_SRAM_HW_RST_VESA_DP_ENCODER1_P0_FLDMASK_POS                   1
#define VSC_SRAM_HW_RST_VESA_DP_ENCODER1_P0_FLDMASK_LEN                   1

#define VSC_SRAM_SW_RST_VESA_DP_ENCODER1_P0_FLDMASK                       0x4
#define VSC_SRAM_SW_RST_VESA_DP_ENCODER1_P0_FLDMASK_POS                   2
#define VSC_SRAM_SW_RST_VESA_DP_ENCODER1_P0_FLDMASK_LEN                   1

#define VSC_SRAM_HW_EMPTY_VESA_DP_ENCODER1_P0_FLDMASK                     0x8
#define VSC_SRAM_HW_EMPTY_VESA_DP_ENCODER1_P0_FLDMASK_POS                 3
#define VSC_SRAM_HW_EMPTY_VESA_DP_ENCODER1_P0_FLDMASK_LEN                 1

#define VSC_SRAM_HW_FULL_VESA_DP_ENCODER1_P0_FLDMASK                      0x10
#define VSC_SRAM_HW_FULL_VESA_DP_ENCODER1_P0_FLDMASK_POS                  4
#define VSC_SRAM_HW_FULL_VESA_DP_ENCODER1_P0_FLDMASK_LEN                  1

#define VSC_SRAM_HW_FULL_CLR_VESA_DP_ENCODER1_P0_FLDMASK                  0x20
#define VSC_SRAM_HW_FULL_CLR_VESA_DP_ENCODER1_P0_FLDMASK_POS              5
#define VSC_SRAM_HW_FULL_CLR_VESA_DP_ENCODER1_P0_FLDMASK_LEN              1

#define VSC_DATA_TOGGLE_VESA_DP_ENCODER1_P0_FLDMASK                       0x40
#define VSC_DATA_TOGGLE_VESA_DP_ENCODER1_P0_FLDMASK_POS                   6
#define VSC_DATA_TOGGLE_VESA_DP_ENCODER1_P0_FLDMASK_LEN                   1

#define VSC_DATA_RDY_VESA_DP_ENCODER1_P0_FLDMASK                          0x80
#define VSC_DATA_RDY_VESA_DP_ENCODER1_P0_FLDMASK_POS                      7
#define VSC_DATA_RDY_VESA_DP_ENCODER1_P0_FLDMASK_LEN                      1

#define VSC_SRAM_SW_EMPTY_VESA_DP_ENCODER1_P0_FLDMASK                     0x100
#define VSC_SRAM_SW_EMPTY_VESA_DP_ENCODER1_P0_FLDMASK_POS                 8
#define VSC_SRAM_SW_EMPTY_VESA_DP_ENCODER1_P0_FLDMASK_LEN                 1

#define REG_3290_DP_ENCODER1_P0                                           (0x3290)
#define VSC_DATA_BYTE0_VESA_DP_ENCODER1_P0_FLDMASK                        0xff
#define VSC_DATA_BYTE0_VESA_DP_ENCODER1_P0_FLDMASK_POS                    0
#define VSC_DATA_BYTE0_VESA_DP_ENCODER1_P0_FLDMASK_LEN                    8

#define VSC_DATA_BYTE1_VESA_DP_ENCODER1_P0_FLDMASK                        0xff00
#define VSC_DATA_BYTE1_VESA_DP_ENCODER1_P0_FLDMASK_POS                    8
#define VSC_DATA_BYTE1_VESA_DP_ENCODER1_P0_FLDMASK_LEN                    8

#define REG_3294_DP_ENCODER1_P0                                           (0x3294)
#define VSC_DATA_BYTE2_VESA_DP_ENCODER1_P0_FLDMASK                        0xff
#define VSC_DATA_BYTE2_VESA_DP_ENCODER1_P0_FLDMASK_POS                    0
#define VSC_DATA_BYTE2_VESA_DP_ENCODER1_P0_FLDMASK_LEN                    8

#define VSC_DATA_BYTE3_VESA_DP_ENCODER1_P0_FLDMASK                        0xff00
#define VSC_DATA_BYTE3_VESA_DP_ENCODER1_P0_FLDMASK_POS                    8
#define VSC_DATA_BYTE3_VESA_DP_ENCODER1_P0_FLDMASK_LEN                    8

#define REG_3298_DP_ENCODER1_P0                                           (0x3298)
#define VSC_DATA_BYTE4_VESA_DP_ENCODER1_P0_FLDMASK                        0xff
#define VSC_DATA_BYTE4_VESA_DP_ENCODER1_P0_FLDMASK_POS                    0
#define VSC_DATA_BYTE4_VESA_DP_ENCODER1_P0_FLDMASK_LEN                    8

#define VSC_DATA_BYTE5_VESA_DP_ENCODER1_P0_FLDMASK                        0xff00
#define VSC_DATA_BYTE5_VESA_DP_ENCODER1_P0_FLDMASK_POS                    8
#define VSC_DATA_BYTE5_VESA_DP_ENCODER1_P0_FLDMASK_LEN                    8

#define REG_329C_DP_ENCODER1_P0                                           (0x329C)
#define VSC_DATA_BYTE6_VESA_DP_ENCODER1_P0_FLDMASK                        0xff
#define VSC_DATA_BYTE6_VESA_DP_ENCODER1_P0_FLDMASK_POS                    0
#define VSC_DATA_BYTE6_VESA_DP_ENCODER1_P0_FLDMASK_LEN                    8

#define VSC_DATA_BYTE7_VESA_DP_ENCODER1_P0_FLDMASK                        0xff00
#define VSC_DATA_BYTE7_VESA_DP_ENCODER1_P0_FLDMASK_POS                    8
#define VSC_DATA_BYTE7_VESA_DP_ENCODER1_P0_FLDMASK_LEN                    8

#define REG_32A0_DP_ENCODER1_P0                                           (0x32A0)
#define VSC_SW_HW_SEL_CEA_DP_ENCODER1_P0_FLDMASK                          0x1
#define VSC_SW_HW_SEL_CEA_DP_ENCODER1_P0_FLDMASK_POS                      0
#define VSC_SW_HW_SEL_CEA_DP_ENCODER1_P0_FLDMASK_LEN                      1

#define VSC_SRAM_HW_RST_CEA_DP_ENCODER1_P0_FLDMASK                        0x2
#define VSC_SRAM_HW_RST_CEA_DP_ENCODER1_P0_FLDMASK_POS                    1
#define VSC_SRAM_HW_RST_CEA_DP_ENCODER1_P0_FLDMASK_LEN                    1

#define VSC_SRAM_SW_RST_CEA_DP_ENCODER1_P0_FLDMASK                        0x4
#define VSC_SRAM_SW_RST_CEA_DP_ENCODER1_P0_FLDMASK_POS                    2
#define VSC_SRAM_SW_RST_CEA_DP_ENCODER1_P0_FLDMASK_LEN                    1

#define VSC_SRAM_HW_EMPTY_CEA_DP_ENCODER1_P0_FLDMASK                      0x8
#define VSC_SRAM_HW_EMPTY_CEA_DP_ENCODER1_P0_FLDMASK_POS                  3
#define VSC_SRAM_HW_EMPTY_CEA_DP_ENCODER1_P0_FLDMASK_LEN                  1

#define VSC_SRAM_HW_FULL_CEA_DP_ENCODER1_P0_FLDMASK                       0x10
#define VSC_SRAM_HW_FULL_CEA_DP_ENCODER1_P0_FLDMASK_POS                   4
#define VSC_SRAM_HW_FULL_CEA_DP_ENCODER1_P0_FLDMASK_LEN                   1

#define VSC_SRAM_HW_FULL_CLR_CEA_DP_ENCODER1_P0_FLDMASK                   0x20
#define VSC_SRAM_HW_FULL_CLR_CEA_DP_ENCODER1_P0_FLDMASK_POS               5
#define VSC_SRAM_HW_FULL_CLR_CEA_DP_ENCODER1_P0_FLDMASK_LEN               1

#define VSC_DATA_TOGGLE_CEA_DP_ENCODER1_P0_FLDMASK                        0x40
#define VSC_DATA_TOGGLE_CEA_DP_ENCODER1_P0_FLDMASK_POS                    6
#define VSC_DATA_TOGGLE_CEA_DP_ENCODER1_P0_FLDMASK_LEN                    1

#define VSC_DATA_RDY_CEA_DP_ENCODER1_P0_FLDMASK                           0x80
#define VSC_DATA_RDY_CEA_DP_ENCODER1_P0_FLDMASK_POS                       7
#define VSC_DATA_RDY_CEA_DP_ENCODER1_P0_FLDMASK_LEN                       1

#define VSC_SRAM_SW_EMPTY_CEA_DP_ENCODER1_P0_FLDMASK                      0x100
#define VSC_SRAM_SW_EMPTY_CEA_DP_ENCODER1_P0_FLDMASK_POS                  8
#define VSC_SRAM_SW_EMPTY_CEA_DP_ENCODER1_P0_FLDMASK_LEN                  1

#define REG_32A4_DP_ENCODER1_P0                                           (0x32A4)
#define VSC_DATA_BYTE0_CEA_DP_ENCODER1_P0_FLDMASK                         0xff
#define VSC_DATA_BYTE0_CEA_DP_ENCODER1_P0_FLDMASK_POS                     0
#define VSC_DATA_BYTE0_CEA_DP_ENCODER1_P0_FLDMASK_LEN                     8

#define VSC_DATA_BYTE1_CEA_DP_ENCODER1_P0_FLDMASK                         0xff00
#define VSC_DATA_BYTE1_CEA_DP_ENCODER1_P0_FLDMASK_POS                     8
#define VSC_DATA_BYTE1_CEA_DP_ENCODER1_P0_FLDMASK_LEN                     8

#define REG_32A8_DP_ENCODER1_P0                                           (0x32A8)
#define VSC_DATA_BYTE2_CEA_DP_ENCODER1_P0_FLDMASK                         0xff
#define VSC_DATA_BYTE2_CEA_DP_ENCODER1_P0_FLDMASK_POS                     0
#define VSC_DATA_BYTE2_CEA_DP_ENCODER1_P0_FLDMASK_LEN                     8

#define VSC_DATA_BYTE3_CEA_DP_ENCODER1_P0_FLDMASK                         0xff00
#define VSC_DATA_BYTE3_CEA_DP_ENCODER1_P0_FLDMASK_POS                     8
#define VSC_DATA_BYTE3_CEA_DP_ENCODER1_P0_FLDMASK_LEN                     8

#define REG_32AC_DP_ENCODER1_P0                                           (0x32AC)
#define VSC_DATA_BYTE4_CEA_DP_ENCODER1_P0_FLDMASK                         0xff
#define VSC_DATA_BYTE4_CEA_DP_ENCODER1_P0_FLDMASK_POS                     0
#define VSC_DATA_BYTE4_CEA_DP_ENCODER1_P0_FLDMASK_LEN                     8

#define VSC_DATA_BYTE5_CEA_DP_ENCODER1_P0_FLDMASK                         0xff00
#define VSC_DATA_BYTE5_CEA_DP_ENCODER1_P0_FLDMASK_POS                     8
#define VSC_DATA_BYTE5_CEA_DP_ENCODER1_P0_FLDMASK_LEN                     8

#define REG_32B0_DP_ENCODER1_P0                                           (0x32B0)
#define VSC_DATA_BYTE6_CEA_DP_ENCODER1_P0_FLDMASK                         0xff
#define VSC_DATA_BYTE6_CEA_DP_ENCODER1_P0_FLDMASK_POS                     0
#define VSC_DATA_BYTE6_CEA_DP_ENCODER1_P0_FLDMASK_LEN                     8

#define VSC_DATA_BYTE7_CEA_DP_ENCODER1_P0_FLDMASK                         0xff00
#define VSC_DATA_BYTE7_CEA_DP_ENCODER1_P0_FLDMASK_POS                     8
#define VSC_DATA_BYTE7_CEA_DP_ENCODER1_P0_FLDMASK_LEN                     8

#define REG_32B4_DP_ENCODER1_P0                                           (0x32B4)
#define VSC_DATA_SW_CAN_WRITE_VESA_DP_ENCODER1_P0_FLDMASK                 0x1
#define VSC_DATA_SW_CAN_WRITE_VESA_DP_ENCODER1_P0_FLDMASK_POS             0
#define VSC_DATA_SW_CAN_WRITE_VESA_DP_ENCODER1_P0_FLDMASK_LEN             1

#define VSC_DATA_SW_CAN_WRITE_CEA_DP_ENCODER1_P0_FLDMASK                  0x2
#define VSC_DATA_SW_CAN_WRITE_CEA_DP_ENCODER1_P0_FLDMASK_POS              1
#define VSC_DATA_SW_CAN_WRITE_CEA_DP_ENCODER1_P0_FLDMASK_LEN              1

#define VSC_DATA_TRANSMIT_SEL_VESA_DP_ENCODER1_P0_FLDMASK                 0x4
#define VSC_DATA_TRANSMIT_SEL_VESA_DP_ENCODER1_P0_FLDMASK_POS             2
#define VSC_DATA_TRANSMIT_SEL_VESA_DP_ENCODER1_P0_FLDMASK_LEN             1

#define VSC_DATA_TRANSMIT_SEL_CEA_DP_ENCODER1_P0_FLDMASK                  0x8
#define VSC_DATA_TRANSMIT_SEL_CEA_DP_ENCODER1_P0_FLDMASK_POS              3
#define VSC_DATA_TRANSMIT_SEL_CEA_DP_ENCODER1_P0_FLDMASK_LEN              1

#define REG_32B8_DP_ENCODER1_P0 (0x32B8)
#define BS2BS_CNT_FEC_MERGE_0_DP_ENCODER1_P0_FLDMASK                      0xffff
#define BS2BS_CNT_FEC_MERGE_0_DP_ENCODER1_P0_FLDMASK_POS                  0
#define BS2BS_CNT_FEC_MERGE_0_DP_ENCODER1_P0_FLDMASK_LEN                  16

#define REG_32BC_DP_ENCODER1_P0 (0x32BC)
#define BS2BS_CNT_FEC_MERGE_1_DP_ENCODER1_P0_FLDMASK                      0xff
#define BS2BS_CNT_FEC_MERGE_1_DP_ENCODER1_P0_FLDMASK_POS                  0
#define BS2BS_CNT_FEC_MERGE_1_DP_ENCODER1_P0_FLDMASK_LEN                  8

#define REG_32C0_DP_ENCODER1_P0 (0x32C0)
#define IRQ_MASK_DP_ENCODER1_P0_FLDMASK                                   0xffff
#define IRQ_MASK_DP_ENCODER1_P0_FLDMASK_POS                               0
#define IRQ_MASK_DP_ENCODER1_P0_FLDMASK_LEN                               16

#define REG_32C4_DP_ENCODER1_P0                                           (0x32C4)
#define IRQ_CLR_DP_ENCODER1_P0_FLDMASK                                    0xffff
#define IRQ_CLR_DP_ENCODER1_P0_FLDMASK_POS                                0
#define IRQ_CLR_DP_ENCODER1_P0_FLDMASK_LEN                                16

#define REG_32C8_DP_ENCODER1_P0                                           (0x32C8)
#define IRQ_FORCE_DP_ENCODER1_P0_FLDMASK                                  0xffff
#define IRQ_FORCE_DP_ENCODER1_P0_FLDMASK_POS                              0
#define IRQ_FORCE_DP_ENCODER1_P0_FLDMASK_LEN                              16

#define REG_32CC_DP_ENCODER1_P0                                           (0x32CC)
#define IRQ_STATUS_DP_ENCODER1_P0_FLDMASK                                 0xffff
#define IRQ_STATUS_DP_ENCODER1_P0_FLDMASK_POS                             0
#define IRQ_STATUS_DP_ENCODER1_P0_FLDMASK_LEN                             16

#define REG_32D0_DP_ENCODER1_P0                                           (0x32D0)
#define IRQ_FINAL_STATUS_DP_ENCODER1_P0_FLDMASK                           0xffff
#define IRQ_FINAL_STATUS_DP_ENCODER1_P0_FLDMASK_POS                       0
#define IRQ_FINAL_STATUS_DP_ENCODER1_P0_FLDMASK_LEN                       16

#define REG_32D4_DP_ENCODER1_P0                                           (0x32D4)
#define IRQ_MASK_51_DP_ENCODER1_P0_FLDMASK                                0xffff
#define IRQ_MASK_51_DP_ENCODER1_P0_FLDMASK_POS                            0
#define IRQ_MASK_51_DP_ENCODER1_P0_FLDMASK_LEN                            16

#define REG_32D8_DP_ENCODER1_P0                                           (0x32D8)
#define IRQ_CLR_51_DP_ENCODER1_P0_FLDMASK                                 0xffff
#define IRQ_CLR_51_DP_ENCODER1_P0_FLDMASK_POS                             0
#define IRQ_CLR_51_DP_ENCODER1_P0_FLDMASK_LEN                             16

#define REG_32DC_DP_ENCODER1_P0                                           (0x32DC)
#define IRQ_FORCE_51_DP_ENCODER1_P0_FLDMASK                               0xffff
#define IRQ_FORCE_51_DP_ENCODER1_P0_FLDMASK_POS                           0
#define IRQ_FORCE_51_DP_ENCODER1_P0_FLDMASK_LEN                           16

#define REG_32E0_DP_ENCODER1_P0                                           (0x32E0)
#define IRQ_STATUS_51_DP_ENCODER1_P0_FLDMASK                              0xffff
#define IRQ_STATUS_51_DP_ENCODER1_P0_FLDMASK_POS                          0
#define IRQ_STATUS_51_DP_ENCODER1_P0_FLDMASK_LEN                          16

#define REG_32E4_DP_ENCODER1_P0                                           (0x32E4)
#define IRQ_FINAL_STATUS_51_DP_ENCODER1_P0_FLDMASK                        0xffff
#define IRQ_FINAL_STATUS_51_DP_ENCODER1_P0_FLDMASK_POS                    0
#define IRQ_FINAL_STATUS_51_DP_ENCODER1_P0_FLDMASK_LEN                    16

#define REG_32E8_DP_ENCODER1_P0                                           (0x32E8)
#define AUDIO_SRAM_WRITE_ADDR_0_DP_ENCODER1_P0_FLDMASK                    0x7f
#define AUDIO_SRAM_WRITE_ADDR_0_DP_ENCODER1_P0_FLDMASK_POS                0
#define AUDIO_SRAM_WRITE_ADDR_0_DP_ENCODER1_P0_FLDMASK_LEN                7

#define AUDIO_SRAM_WRITE_ADDR_1_DP_ENCODER1_P0_FLDMASK                    0x7f00
#define AUDIO_SRAM_WRITE_ADDR_1_DP_ENCODER1_P0_FLDMASK_POS                8
#define AUDIO_SRAM_WRITE_ADDR_1_DP_ENCODER1_P0_FLDMASK_LEN                7

#define REG_32EC_DP_ENCODER1_P0                                           (0x32EC)
#define AUDIO_SRAM_WRITE_ADDR_2_DP_ENCODER1_P0_FLDMASK                    0x7f
#define AUDIO_SRAM_WRITE_ADDR_2_DP_ENCODER1_P0_FLDMASK_POS                0
#define AUDIO_SRAM_WRITE_ADDR_2_DP_ENCODER1_P0_FLDMASK_LEN                7

#define AUDIO_SRAM_WRITE_ADDR_3_DP_ENCODER1_P0_FLDMASK                    0x7f00
#define AUDIO_SRAM_WRITE_ADDR_3_DP_ENCODER1_P0_FLDMASK_POS                8
#define AUDIO_SRAM_WRITE_ADDR_3_DP_ENCODER1_P0_FLDMASK_LEN                7

#define REG_32F0_DP_ENCODER1_P0                                           (0x32F0)
#define M_CODE_FEC_MERGE_0_DP_ENCODER1_P0_FLDMASK                         0xffff
#define M_CODE_FEC_MERGE_0_DP_ENCODER1_P0_FLDMASK_POS                     0
#define M_CODE_FEC_MERGE_0_DP_ENCODER1_P0_FLDMASK_LEN                     16

#define REG_32F4_DP_ENCODER1_P0                                           (0x32F4)
#define M_CODE_FEC_MERGE_1_DP_ENCODER1_P0_FLDMASK                         0xff
#define M_CODE_FEC_MERGE_1_DP_ENCODER1_P0_FLDMASK_POS                     0
#define M_CODE_FEC_MERGE_1_DP_ENCODER1_P0_FLDMASK_LEN                     8

#define REG_32F8_DP_ENCODER1_P0                                           (0x32F8)
#define MSA_UPDATE_LINE_CNT_THRD_DP_ENCODER1_P0_FLDMASK                   0xff
#define MSA_UPDATE_LINE_CNT_THRD_DP_ENCODER1_P0_FLDMASK_POS               0
#define MSA_UPDATE_LINE_CNT_THRD_DP_ENCODER1_P0_FLDMASK_LEN               8

#define BS2BS_FEC_MODE_DP_ENCODER1_P0_FLDMASK                             0x100
#define BS2BS_FEC_MODE_DP_ENCODER1_P0_FLDMASK_POS                         8
#define BS2BS_FEC_MODE_DP_ENCODER1_P0_FLDMASK_LEN                         1

#define SDP_SPLIT_BUG_FIX_DP_ENCODER1_P0_FLDMASK                          0x200
#define SDP_SPLIT_BUG_FIX_DP_ENCODER1_P0_FLDMASK_POS                      9
#define SDP_SPLIT_BUG_FIX_DP_ENCODER1_P0_FLDMASK_LEN                      1

#define MSA_MUTE_MASK_DP_ENCODER1_P0_FLDMASK                              0x400
#define MSA_MUTE_MASK_DP_ENCODER1_P0_FLDMASK_POS                          10
#define MSA_MUTE_MASK_DP_ENCODER1_P0_FLDMASK_LEN                          1

#define MSA_UPDATE_SEL_DP_ENCODER1_P0_FLDMASK                             0x3000
#define MSA_UPDATE_SEL_DP_ENCODER1_P0_FLDMASK_POS                         12
#define MSA_UPDATE_SEL_DP_ENCODER1_P0_FLDMASK_LEN                         2

#define VIDEO_MUTE_TOGGLE_SEL_DP_ENCODER1_P0_FLDMASK                      0xc000
#define VIDEO_MUTE_TOGGLE_SEL_DP_ENCODER1_P0_FLDMASK_POS                  14
#define VIDEO_MUTE_TOGGLE_SEL_DP_ENCODER1_P0_FLDMASK_LEN                  2

#define REG_32FC_DP_ENCODER1_P0 (0x32FC)
#define AUDIO_SAMPLE_PRESENT_CHANNEL_DP_ENCODER1_P0_FLDMASK               0xff
#define AUDIO_SAMPLE_PRESENT_CHANNEL_DP_ENCODER1_P0_FLDMASK_POS           0
#define AUDIO_SAMPLE_PRESENT_CHANNEL_DP_ENCODER1_P0_FLDMASK_LEN           8

#define REG_3300_DP_ENCODER1_P0 (0x3300)
#define AUDIO_AFIFO_CNT_SEL_DP_ENCODER1_P0_FLDMASK                        0x1
#define AUDIO_AFIFO_CNT_SEL_DP_ENCODER1_P0_FLDMASK_POS                    0
#define AUDIO_AFIFO_CNT_SEL_DP_ENCODER1_P0_FLDMASK_LEN                    1

#define AUDIO_SRAM_CNT_SEL_DP_ENCODER1_P0_FLDMASK                         0x2
#define AUDIO_SRAM_CNT_SEL_DP_ENCODER1_P0_FLDMASK_POS                     1
#define AUDIO_SRAM_CNT_SEL_DP_ENCODER1_P0_FLDMASK_LEN                     1

#define AUDIO_AFIFO_CNT_DP_ENCODER1_P0_FLDMASK                            0xf0
#define AUDIO_AFIFO_CNT_DP_ENCODER1_P0_FLDMASK_POS                        4
#define AUDIO_AFIFO_CNT_DP_ENCODER1_P0_FLDMASK_LEN                        4

#define VIDEO_AFIFO_RDY_SEL_DP_ENCODER1_P0_FLDMASK                        0x300
#define VIDEO_AFIFO_RDY_SEL_DP_ENCODER1_P0_FLDMASK_POS                    8
#define VIDEO_AFIFO_RDY_SEL_DP_ENCODER1_P0_FLDMASK_LEN                    2

#define REG_3304_DP_ENCODER1_P0                                           (0x3304)
#define AUDIO_SRAM_CNT_DP_ENCODER1_P0_FLDMASK                             0x7f
#define AUDIO_SRAM_CNT_DP_ENCODER1_P0_FLDMASK_POS                         0
#define AUDIO_SRAM_CNT_DP_ENCODER1_P0_FLDMASK_LEN                         7

#define AU_PRTY_REGEN_DP_ENCODER1_P0_FLDMASK                              0x100
#define AU_PRTY_REGEN_DP_ENCODER1_P0_FLDMASK_POS                          8
#define AU_PRTY_REGEN_DP_ENCODER1_P0_FLDMASK_LEN                          1

#define AU_CH_STS_REGEN_DP_ENCODER1_P0_FLDMASK                            0x200
#define AU_CH_STS_REGEN_DP_ENCODER1_P0_FLDMASK_POS                        9
#define AU_CH_STS_REGEN_DP_ENCODER1_P0_FLDMASK_LEN                        1

#define AUDIO_VALIDITY_REGEN_DP_ENCODER1_P0_FLDMASK                       0x400
#define AUDIO_VALIDITY_REGEN_DP_ENCODER1_P0_FLDMASK_POS                   10
#define AUDIO_VALIDITY_REGEN_DP_ENCODER1_P0_FLDMASK_LEN                   1

#define AUDIO_RESERVED_REGEN_DP_ENCODER1_P0_FLDMASK                       0x800
#define AUDIO_RESERVED_REGEN_DP_ENCODER1_P0_FLDMASK_POS                   11
#define AUDIO_RESERVED_REGEN_DP_ENCODER1_P0_FLDMASK_LEN                   1

#define AUDIO_SAMPLE_PRESENT_REGEN_DP_ENCODER1_P0_FLDMASK                 0x1000
#define AUDIO_SAMPLE_PRESENT_REGEN_DP_ENCODER1_P0_FLDMASK_POS             12
#define AUDIO_SAMPLE_PRESENT_REGEN_DP_ENCODER1_P0_FLDMASK_LEN             1

#define REG_3308_DP_ENCODER1_P0 (0x3308)
#define MST_RESET_SW_DP_ENCODER1_P0_FLDMASK                               0x1
#define MST_RESET_SW_DP_ENCODER1_P0_FLDMASK_POS                           0
#define MST_RESET_SW_DP_ENCODER1_P0_FLDMASK_LEN                           1

#define DP2P0_ENCODER_EN_DP_ENCODER1_P0_FLDMASK                           0x2
#define DP2P0_ENCODER_EN_DP_ENCODER1_P0_FLDMASK_POS                       1
#define DP2P0_ENCODER_EN_DP_ENCODER1_P0_FLDMASK_LEN                       1

#define DP_MST_EN_DP_ENCODER1_P0_FLDMASK                                  0x4
#define DP_MST_EN_DP_ENCODER1_P0_FLDMASK_POS                              2
#define DP_MST_EN_DP_ENCODER1_P0_FLDMASK_LEN                              1

#define DP2P0_SDP_CRC_EN_DP_ENCODER1_P0_FLDMASK                           0x8
#define DP2P0_SDP_CRC_EN_DP_ENCODER1_P0_FLDMASK_POS                       3
#define DP2P0_SDP_CRC_EN_DP_ENCODER1_P0_FLDMASK_LEN                       1

#define MST_SDP_FIFO_RST_DP_ENCODER1_P0_FLDMASK                           0x10
#define MST_SDP_FIFO_RST_DP_ENCODER1_P0_FLDMASK_POS                       4
#define MST_SDP_FIFO_RST_DP_ENCODER1_P0_FLDMASK_LEN                       1

#define MST_SDP_FIFO_FULL_CLR_DP_ENCODER1_P0_FLDMASK                      0x20
#define MST_SDP_FIFO_FULL_CLR_DP_ENCODER1_P0_FLDMASK_POS                  5
#define MST_SDP_FIFO_FULL_CLR_DP_ENCODER1_P0_FLDMASK_LEN                  1

#define MST_SDP_FIFO_FULL_DP_ENCODER1_P0_FLDMASK                          0x40
#define MST_SDP_FIFO_FULL_DP_ENCODER1_P0_FLDMASK_POS                      6
#define MST_SDP_FIFO_FULL_DP_ENCODER1_P0_FLDMASK_LEN                      1

#define VIDEO_PIXEL0_MUX_DP_ENCODER1_P0_FLDMASK                           0x300
#define VIDEO_PIXEL0_MUX_DP_ENCODER1_P0_FLDMASK_POS                       8
#define VIDEO_PIXEL0_MUX_DP_ENCODER1_P0_FLDMASK_LEN                       2

#define VIDEO_PIXEL1_MUX_DP_ENCODER1_P0_FLDMASK                           0xc00
#define VIDEO_PIXEL1_MUX_DP_ENCODER1_P0_FLDMASK_POS                       10
#define VIDEO_PIXEL1_MUX_DP_ENCODER1_P0_FLDMASK_LEN                       2

#define VIDEO_PIXEL2_MUX_DP_ENCODER1_P0_FLDMASK                           0x3000
#define VIDEO_PIXEL2_MUX_DP_ENCODER1_P0_FLDMASK_POS                       12
#define VIDEO_PIXEL2_MUX_DP_ENCODER1_P0_FLDMASK_LEN                       2

#define VIDEO_PIXEL3_MUX_DP_ENCODER1_P0_FLDMASK                           0xc000
#define VIDEO_PIXEL3_MUX_DP_ENCODER1_P0_FLDMASK_POS                       14
#define VIDEO_PIXEL3_MUX_DP_ENCODER1_P0_FLDMASK_LEN                       2

#define REG_330C_DP_ENCODER1_P0 (0x330C)
#define SDP_MST_INSERT_CNT_DP_ENCODER1_P0_FLDMASK                         0xfff
#define SDP_MST_INSERT_CNT_DP_ENCODER1_P0_FLDMASK_POS                     0
#define SDP_MST_INSERT_CNT_DP_ENCODER1_P0_FLDMASK_LEN                     12

#define MST_MTP_CNT_VIDEO_MASK_DP_ENCODER1_P0_FLDMASK                     0x1000
#define MST_MTP_CNT_VIDEO_MASK_DP_ENCODER1_P0_FLDMASK_POS                 12
#define MST_MTP_CNT_VIDEO_MASK_DP_ENCODER1_P0_FLDMASK_LEN                 1

#define REG_3310_DP_ENCODER1_P0 (0x3310)
#define MST_MTP_SIZE_DP_ENCODER1_P0_FLDMASK                               0x7f
#define MST_MTP_SIZE_DP_ENCODER1_P0_FLDMASK_POS                           0
#define MST_MTP_SIZE_DP_ENCODER1_P0_FLDMASK_LEN                           7

#define MST_TIME_SLOT_DP_ENCODER1_P0_FLDMASK                              0x7f00
#define MST_TIME_SLOT_DP_ENCODER1_P0_FLDMASK_POS                          8
#define MST_TIME_SLOT_DP_ENCODER1_P0_FLDMASK_LEN                          7

#define REG_3314_DP_ENCODER1_P0 (0x3314)
#define VIDEO_M_CODE_ADJUST_VALUE_0_DP_ENCODER1_P0_FLDMASK                0xffff
#define VIDEO_M_CODE_ADJUST_VALUE_0_DP_ENCODER1_P0_FLDMASK_POS            0
#define VIDEO_M_CODE_ADJUST_VALUE_0_DP_ENCODER1_P0_FLDMASK_LEN            16

#define REG_3318_DP_ENCODER1_P0 (0x3318)
#define VIDEO_M_CODE_ADJUST_VALUE_1_DP_ENCODER1_P0_FLDMASK                0xff
#define VIDEO_M_CODE_ADJUST_VALUE_1_DP_ENCODER1_P0_FLDMASK_POS            0
#define VIDEO_M_CODE_ADJUST_VALUE_1_DP_ENCODER1_P0_FLDMASK_LEN            8

#define VIDEO_M_CODE_ADJUST_DP_ENCODER1_P0_FLDMASK                        0x300
#define VIDEO_M_CODE_ADJUST_DP_ENCODER1_P0_FLDMASK_POS                    8
#define VIDEO_M_CODE_ADJUST_DP_ENCODER1_P0_FLDMASK_LEN                    2

#define REG_331C_DP_ENCODER1_P0 (0x331C)
#define TDM_AUDIO_DATA_EN_DP_ENCODER1_P0_FLDMASK                           0x1
#define TDM_AUDIO_DATA_EN_DP_ENCODER1_P0_FLDMASK_POS                       0
#define TDM_AUDIO_DATA_EN_DP_ENCODER1_P0_FLDMASK_LEN                       1

#define TDM_AUDIO_RST_DP_ENCODER1_P0_FLDMASK                           0x2
#define TDM_AUDIO_RST_DP_ENCODER1_P0_FLDMASK_POS                       1
#define TDM_AUDIO_RST_DP_ENCODER1_P0_FLDMASK_LEN                       1

#define TDM_AUDIO_DATA_CH_NUM_DP_ENCODER1_P0_FLDMASK                           0x70
#define TDM_AUDIO_DATA_CH_NUM_DP_ENCODER1_P0_FLDMASK_POS                       4
#define TDM_AUDIO_DATA_CH_NUM_DP_ENCODER1_P0_FLDMASK_LEN                       3

#define TDM_AUDIO_DATA_BIT_DP_ENCODER1_P0_FLDMASK                         0x1f00
#define TDM_AUDIO_DATA_BIT_DP_ENCODER1_P0_FLDMASK_POS                       8
#define TDM_AUDIO_DATA_BIT_DP_ENCODER1_P0_FLDMASK_LEN                       5

#define TDM_AUDIO_DATA_SHIFT_DP_ENCODER1_P0_FLDMASK                           0x2000
#define TDM_AUDIO_DATA_SHIFT_DP_ENCODER1_P0_FLDMASK_POS                       13
#define TDM_AUDIO_DATA_SHIFT_DP_ENCODER1_P0_FLDMASK_LEN                       1

#define REG_3320_DP_ENCODER1_P0                                           (0x3320)
#define AUDIO_PATTERN_GEN_DSTB_CNT_THRD_DP_ENCODER1_P0_FLDMASK            0x1ff
#define AUDIO_PATTERN_GEN_DSTB_CNT_THRD_DP_ENCODER1_P0_FLDMASK_POS        0
#define AUDIO_PATTERN_GEN_DSTB_CNT_THRD_DP_ENCODER1_P0_FLDMASK_LEN        9

#define REG_3324_DP_ENCODER1_P0                                           (0x3324)
#define AUDIO_SOURCE_MUX_DP_ENCODER1_P0_FLDMASK                           0x700
#define AUDIO_SOURCE_MUX_DP_ENCODER1_P0_FLDMASK_POS                       8
#define AUDIO_SOURCE_MUX_DP_ENCODER1_P0_FLDMASK_LEN                       3

#define AUDIO_PATTERN_GEN_CH_NUM_DP_ENCODER1_P0_FLDMASK                   0x3000
#define AUDIO_PATTERN_GEN_CH_NUM_DP_ENCODER1_P0_FLDMASK_POS               12
#define AUDIO_PATTERN_GEN_CH_NUM_DP_ENCODER1_P0_FLDMASK_LEN               2

#define AUDIO_PATTERN_GEN_FS_SEL_DP_ENCODER1_P0_FLDMASK                   0xc000
#define AUDIO_PATTERN_GEN_FS_SEL_DP_ENCODER1_P0_FLDMASK_POS               14
#define AUDIO_PATTERN_GEN_FS_SEL_DP_ENCODER1_P0_FLDMASK_LEN               2

#define REG_3328_DP_ENCODER1_P0                                           (0x3328)
#define VSYNC_DETECT_POL_DP_ENCODER1_P0_FLDMASK                           0x1
#define VSYNC_DETECT_POL_DP_ENCODER1_P0_FLDMASK_POS                       0
#define VSYNC_DETECT_POL_DP_ENCODER1_P0_FLDMASK_LEN                       1

#define HSYNC_DETECT_POL_DP_ENCODER1_P0_FLDMASK                           0x2
#define HSYNC_DETECT_POL_DP_ENCODER1_P0_FLDMASK_POS                       1
#define HSYNC_DETECT_POL_DP_ENCODER1_P0_FLDMASK_LEN                       1

#define HTOTAL_DETECT_STABLE_DP_ENCODER1_P0_FLDMASK                       0x4
#define HTOTAL_DETECT_STABLE_DP_ENCODER1_P0_FLDMASK_POS                   2
#define HTOTAL_DETECT_STABLE_DP_ENCODER1_P0_FLDMASK_LEN                   1

#define HDE_DETECT_STABLE_DP_ENCODER1_P0_FLDMASK                          0x8
#define HDE_DETECT_STABLE_DP_ENCODER1_P0_FLDMASK_POS                      3
#define HDE_DETECT_STABLE_DP_ENCODER1_P0_FLDMASK_LEN                      1

#define VIDEO_PIXEL_CLK_CHG_THRD_DP_ENCODER1_P0_FLDMASK                   0xff00
#define VIDEO_PIXEL_CLK_CHG_THRD_DP_ENCODER1_P0_FLDMASK_POS               8
#define VIDEO_PIXEL_CLK_CHG_THRD_DP_ENCODER1_P0_FLDMASK_LEN               8
#define REG_332C_DP_ENCODER1_P0                                           (0x332C)
#define VTOTAL_DETECT_DP_ENCODER1_P0_FLDMASK                              0xffff
#define VTOTAL_DETECT_DP_ENCODER1_P0_FLDMASK_POS                          0
#define VTOTAL_DETECT_DP_ENCODER1_P0_FLDMASK_LEN                          16

#define REG_3330_DP_ENCODER1_P0                                           (0x3330)
#define VDE_DETECT_DP_ENCODER1_P0_FLDMASK                                 0xffff
#define VDE_DETECT_DP_ENCODER1_P0_FLDMASK_POS                             0
#define VDE_DETECT_DP_ENCODER1_P0_FLDMASK_LEN                             16

#define REG_3334_DP_ENCODER1_P0                                           (0x3334)
#define HTOTAL_DETECT_DP_ENCODER1_P0_FLDMASK                              0xffff
#define HTOTAL_DETECT_DP_ENCODER1_P0_FLDMASK_POS                          0
#define HTOTAL_DETECT_DP_ENCODER1_P0_FLDMASK_LEN                          16

#define REG_3338_DP_ENCODER1_P0                                           (0x3338)
#define HDE_DETECT_DP_ENCODER1_P0_FLDMASK                                 0xffff
#define HDE_DETECT_DP_ENCODER1_P0_FLDMASK_POS                             0
#define HDE_DETECT_DP_ENCODER1_P0_FLDMASK_LEN                             16

#define REG_333C_DP_ENCODER1_P0 (0x333C)
#define VIDEO_PIXEL_CLK_CHG_DP_ENCODER1_P0_FLDMASK                        0x1
#define VIDEO_PIXEL_CLK_CHG_DP_ENCODER1_P0_FLDMASK_POS                    0
#define VIDEO_PIXEL_CLK_CHG_DP_ENCODER1_P0_FLDMASK_LEN                    1

#define VIDEO_PIXEL_CLK_CHG_CLR_DP_ENCODER1_P0_FLDMASK                    0x2
#define VIDEO_PIXEL_CLK_CHG_CLR_DP_ENCODER1_P0_FLDMASK_POS                1
#define VIDEO_PIXEL_CLK_CHG_CLR_DP_ENCODER1_P0_FLDMASK_LEN                1

#define VIDEO_HDE_CHG_DP_ENCODER1_P0_FLDMASK                              0x4
#define VIDEO_HDE_CHG_DP_ENCODER1_P0_FLDMASK_POS                          2
#define VIDEO_HDE_CHG_DP_ENCODER1_P0_FLDMASK_LEN                          1

#define VIDEO_HDE_CHG_CLR_DP_ENCODER1_P0_FLDMASK                          0x8
#define VIDEO_HDE_CHG_CLR_DP_ENCODER1_P0_FLDMASK_POS                      3
#define VIDEO_HDE_CHG_CLR_DP_ENCODER1_P0_FLDMASK_LEN                      1

#define VIDEO_HTT_CHG_DP_ENCODER1_P0_FLDMASK                              0x10
#define VIDEO_HTT_CHG_DP_ENCODER1_P0_FLDMASK_POS                          4
#define VIDEO_HTT_CHG_DP_ENCODER1_P0_FLDMASK_LEN                          1

#define VIDEO_HTT_CHG_CLR_DP_ENCODER1_P0_FLDMASK                          0x20
#define VIDEO_HTT_CHG_CLR_DP_ENCODER1_P0_FLDMASK_POS                      5
#define VIDEO_HTT_CHG_CLR_DP_ENCODER1_P0_FLDMASK_LEN                      1

#define VIDEO_VDE_CHG_DP_ENCODER1_P0_FLDMASK                              0x40
#define VIDEO_VDE_CHG_DP_ENCODER1_P0_FLDMASK_POS                          6
#define VIDEO_VDE_CHG_DP_ENCODER1_P0_FLDMASK_LEN                          1

#define VIDEO_VDE_CHG_CLR_DP_ENCODER1_P0_FLDMASK                          0x80
#define VIDEO_VDE_CHG_CLR_DP_ENCODER1_P0_FLDMASK_POS                      7
#define VIDEO_VDE_CHG_CLR_DP_ENCODER1_P0_FLDMASK_LEN                      1

#define VIDEO_VTT_CHG_DP_ENCODER1_P0_FLDMASK                              0x100
#define VIDEO_VTT_CHG_DP_ENCODER1_P0_FLDMASK_POS                          8
#define VIDEO_VTT_CHG_DP_ENCODER1_P0_FLDMASK_LEN                          1

#define VIDEO_VTT_CHG_CLR_DP_ENCODER1_P0_FLDMASK                          0x200
#define VIDEO_VTT_CHG_CLR_DP_ENCODER1_P0_FLDMASK_POS                      9
#define VIDEO_VTT_CHG_CLR_DP_ENCODER1_P0_FLDMASK_LEN                      1

#define REG_3340_DP_ENCODER1_P0                                           (0x3340)
#define BIST_FAIL_VIDEO_L0_DP_ENCODER1_P0_FLDMASK                         0x1
#define BIST_FAIL_VIDEO_L0_DP_ENCODER1_P0_FLDMASK_POS                     0
#define BIST_FAIL_VIDEO_L0_DP_ENCODER1_P0_FLDMASK_LEN                     1

#define BIST_FAIL_VIDEO_L1_DP_ENCODER1_P0_FLDMASK                         0x2
#define BIST_FAIL_VIDEO_L1_DP_ENCODER1_P0_FLDMASK_POS                     1
#define BIST_FAIL_VIDEO_L1_DP_ENCODER1_P0_FLDMASK_LEN                     1

#define BIST_FAIL_VIDEO_L2_DP_ENCODER1_P0_FLDMASK                         0x4
#define BIST_FAIL_VIDEO_L2_DP_ENCODER1_P0_FLDMASK_POS                     2
#define BIST_FAIL_VIDEO_L2_DP_ENCODER1_P0_FLDMASK_LEN                     1

#define BIST_FAIL_VIDEO_L3_DP_ENCODER1_P0_FLDMASK                         0x8
#define BIST_FAIL_VIDEO_L3_DP_ENCODER1_P0_FLDMASK_POS                     3
#define BIST_FAIL_VIDEO_L3_DP_ENCODER1_P0_FLDMASK_LEN                     1

#define BIST_FAIL_AUDIO_L0_DP_ENCODER1_P0_FLDMASK                         0x10
#define BIST_FAIL_AUDIO_L0_DP_ENCODER1_P0_FLDMASK_POS                     4
#define BIST_FAIL_AUDIO_L0_DP_ENCODER1_P0_FLDMASK_LEN                     1

#define BIST_FAIL_AUDIO_L1_DP_ENCODER1_P0_FLDMASK                         0x20
#define BIST_FAIL_AUDIO_L1_DP_ENCODER1_P0_FLDMASK_POS                     5
#define BIST_FAIL_AUDIO_L1_DP_ENCODER1_P0_FLDMASK_LEN                     1

#define BIST_FAIL_AUDIO_L2_DP_ENCODER1_P0_FLDMASK                         0x40
#define BIST_FAIL_AUDIO_L2_DP_ENCODER1_P0_FLDMASK_POS                     6
#define BIST_FAIL_AUDIO_L2_DP_ENCODER1_P0_FLDMASK_LEN                     1

#define BIST_FAIL_AUDIO_L3_DP_ENCODER1_P0_FLDMASK                         0x80
#define BIST_FAIL_AUDIO_L3_DP_ENCODER1_P0_FLDMASK_POS                     7
#define BIST_FAIL_AUDIO_L3_DP_ENCODER1_P0_FLDMASK_LEN                     1

#define BIST_FAIL_VSC_VESA_HW_DP_ENCODER1_P0_FLDMASK                      0x100
#define BIST_FAIL_VSC_VESA_HW_DP_ENCODER1_P0_FLDMASK_POS                  8
#define BIST_FAIL_VSC_VESA_HW_DP_ENCODER1_P0_FLDMASK_LEN                  1

#define BIST_FAIL_VSC_CEA_HW_DP_ENCODER1_P0_FLDMASK                       0x200
#define BIST_FAIL_VSC_CEA_HW_DP_ENCODER1_P0_FLDMASK_POS                   9
#define BIST_FAIL_VSC_CEA_HW_DP_ENCODER1_P0_FLDMASK_LEN                   1

#define BIST_FAIL_VSC_VESA_SW_DP_ENCODER1_P0_FLDMASK                      0x400
#define BIST_FAIL_VSC_VESA_SW_DP_ENCODER1_P0_FLDMASK_POS                  10
#define BIST_FAIL_VSC_VESA_SW_DP_ENCODER1_P0_FLDMASK_LEN                  1

#define BIST_FAIL_VSC_CEA_SW_DP_ENCODER1_P0_FLDMASK                       0x800
#define BIST_FAIL_VSC_CEA_SW_DP_ENCODER1_P0_FLDMASK_POS                   11
#define BIST_FAIL_VSC_CEA_SW_DP_ENCODER1_P0_FLDMASK_LEN                   1

#define LR_FIELD_SYNC_SEL_DP_ENCODER1_P0_FLDMASK                          0x7000
#define LR_FIELD_SYNC_SEL_DP_ENCODER1_P0_FLDMASK_POS                      12
#define LR_FIELD_SYNC_SEL_DP_ENCODER1_P0_FLDMASK_LEN                      3

#define REG_3344_DP_ENCODER1_P0 (0x3344)
#define ADS_HW_BYPASS_MASK_DP_ENCODER1_P0_FLDMASK                         0x1
#define ADS_HW_BYPASS_MASK_DP_ENCODER1_P0_FLDMASK_POS                     0
#define ADS_HW_BYPASS_MASK_DP_ENCODER1_P0_FLDMASK_LEN                     1

#define EXT_HW_BYPASS_MASK_DP_ENCODER1_P0_FLDMASK                         0x2
#define EXT_HW_BYPASS_MASK_DP_ENCODER1_P0_FLDMASK_POS                     1
#define EXT_HW_BYPASS_MASK_DP_ENCODER1_P0_FLDMASK_LEN                     1

#define ISRC_HW_BYPASS_MASK_DP_ENCODER1_P0_FLDMASK                        0x4
#define ISRC_HW_BYPASS_MASK_DP_ENCODER1_P0_FLDMASK_POS                    2
#define ISRC_HW_BYPASS_MASK_DP_ENCODER1_P0_FLDMASK_LEN                    1

#define VSP_HW_BYPASS_MASK_DP_ENCODER1_P0_FLDMASK                         0x8
#define VSP_HW_BYPASS_MASK_DP_ENCODER1_P0_FLDMASK_POS                     3
#define VSP_HW_BYPASS_MASK_DP_ENCODER1_P0_FLDMASK_LEN                     1

#define AVI_HW_BYPASS_MASK_DP_ENCODER1_P0_FLDMASK                         0x10
#define AVI_HW_BYPASS_MASK_DP_ENCODER1_P0_FLDMASK_POS                     4
#define AVI_HW_BYPASS_MASK_DP_ENCODER1_P0_FLDMASK_LEN                     1

#define AUI_HW_BYPASS_MASK_DP_ENCODER1_P0_FLDMASK                         0x20
#define AUI_HW_BYPASS_MASK_DP_ENCODER1_P0_FLDMASK_POS                     5
#define AUI_HW_BYPASS_MASK_DP_ENCODER1_P0_FLDMASK_LEN                     1

#define MPEG_HW_BYPASS_MASK_DP_ENCODER1_P0_FLDMASK                        0x40
#define MPEG_HW_BYPASS_MASK_DP_ENCODER1_P0_FLDMASK_POS                    6
#define MPEG_HW_BYPASS_MASK_DP_ENCODER1_P0_FLDMASK_LEN                    1

#define NTSC_HW_BYPASS_MASK_DP_ENCODER1_P0_FLDMASK                        0x80
#define NTSC_HW_BYPASS_MASK_DP_ENCODER1_P0_FLDMASK_POS                    7
#define NTSC_HW_BYPASS_MASK_DP_ENCODER1_P0_FLDMASK_LEN                    1

#define ARVR_HW_BYPASS_MASK_DP_ENCODER1_P0_FLDMASK                        0x100
#define ARVR_HW_BYPASS_MASK_DP_ENCODER1_P0_FLDMASK_POS                    8
#define ARVR_HW_BYPASS_MASK_DP_ENCODER1_P0_FLDMASK_LEN                    1

#define REG_3354_DP_ENCODER1_P0 (0x3354)
#define DP_S2P_LAUNCH_CFG_DP_ENCODER1_P0_FLDMASK                          0x7f
#define DP_S2P_LAUNCH_CFG_DP_ENCODER1_P0_FLDMASK_POS                      0
#define DP_S2P_LAUNCH_CFG_DP_ENCODER1_P0_FLDMASK_LEN                      7

#define AUDIO_HAYDN_EN_FORCE_DP_ENCODER1_P0_FLDMASK                       0x1000
#define AUDIO_HAYDN_EN_FORCE_DP_ENCODER1_P0_FLDMASK_POS                   12
#define AUDIO_HAYDN_EN_FORCE_DP_ENCODER1_P0_FLDMASK_LEN                   1

#define AUDIO_HAYDN_FORMAT_DP_ENCODER1_P0_FLDMASK                         0xf00
#define AUDIO_HAYDN_FORMAT_DP_ENCODER1_P0_FLDMASK_POS                     8
#define AUDIO_HAYDN_FORMAT_DP_ENCODER1_P0_FLDMASK_LEN                     4

#define REG_3358_DP_ENCODER1_P0                                           (0x3358)
#define TU_SIZE_DP_ENCODER1_P0_FLDMASK                                    0x7f
#define TU_SIZE_DP_ENCODER1_P0_FLDMASK_POS                                0
#define TU_SIZE_DP_ENCODER1_P0_FLDMASK_LEN                                7

#define TU_CALC_SW_DP_ENCODER1_P0_FLDMASK                                 0x80
#define TU_CALC_SW_DP_ENCODER1_P0_FLDMASK_POS                             7
#define TU_CALC_SW_DP_ENCODER1_P0_FLDMASK_LEN                             1

#define REG_335C_DP_ENCODER1_P0                                           (0x335C)
#define SYMBOL_DATA_PER_TU_SW_0_DP_ENCODER1_P0_FLDMASK                    0xffff
#define SYMBOL_DATA_PER_TU_SW_0_DP_ENCODER1_P0_FLDMASK_POS                0
#define SYMBOL_DATA_PER_TU_SW_0_DP_ENCODER1_P0_FLDMASK_LEN                16

#define REG_3360_DP_ENCODER1_P0                                           (0x3360)
#define SYMBOL_DATA_PER_TU_SW_1_DP_ENCODER1_P0_FLDMASK                    0x7fff
#define SYMBOL_DATA_PER_TU_SW_1_DP_ENCODER1_P0_FLDMASK_POS                0
#define SYMBOL_DATA_PER_TU_SW_1_DP_ENCODER1_P0_FLDMASK_LEN                15

#define REG_3364_DP_ENCODER1_P0                                           (0x3364)
#define SDP_DOWN_CNT_INIT_IN_HBLANK_DP_ENCODER1_P0_FLDMASK                0xfff
#define SDP_DOWN_CNT_INIT_IN_HBLANK_DP_ENCODER1_P0_FLDMASK_POS            0
#define SDP_DOWN_CNT_INIT_IN_HBLANK_DP_ENCODER1_P0_FLDMASK_LEN            12

#define FIFO_READ_START_POINT_DP_ENCODER1_P0_FLDMASK                      0xf000
#define FIFO_READ_START_POINT_DP_ENCODER1_P0_FLDMASK_POS                  12
#define FIFO_READ_START_POINT_DP_ENCODER1_P0_FLDMASK_LEN                  4

#define REG_3368_DP_ENCODER1_P0                                           (0x3368)
#define VIDEO_SRAM_FIFO_CNT_RESET_SEL_DP_ENCODER1_P0_FLDMASK              0x3
#define VIDEO_SRAM_FIFO_CNT_RESET_SEL_DP_ENCODER1_P0_FLDMASK_POS          0
#define VIDEO_SRAM_FIFO_CNT_RESET_SEL_DP_ENCODER1_P0_FLDMASK_LEN          2

#define VIDEO_STABLE_EN_DP_ENCODER1_P0_FLDMASK                            0x4
#define VIDEO_STABLE_EN_DP_ENCODER1_P0_FLDMASK_POS                        2
#define VIDEO_STABLE_EN_DP_ENCODER1_P0_FLDMASK_LEN                        1

#define VIDEO_STABLE_CNT_THRD_DP_ENCODER1_P0_FLDMASK                      0xf0
#define VIDEO_STABLE_CNT_THRD_DP_ENCODER1_P0_FLDMASK_POS                  4
#define VIDEO_STABLE_CNT_THRD_DP_ENCODER1_P0_FLDMASK_LEN                  4

#define SDP_DP13_EN_DP_ENCODER1_P0_FLDMASK                                0x100
#define SDP_DP13_EN_DP_ENCODER1_P0_FLDMASK_POS                            8
#define SDP_DP13_EN_DP_ENCODER1_P0_FLDMASK_LEN                            1

#define BS2BS_MODE_DP_ENCODER1_P0_FLDMASK                                 0x7000
#define BS2BS_MODE_DP_ENCODER1_P0_FLDMASK_POS                             12
#define BS2BS_MODE_DP_ENCODER1_P0_FLDMASK_LEN                             3

#define BS_FOLLOW_SEL_DP_ENCODER1_P0_FLDMASK                                 0x8000
#define BS_FOLLOW_SEL_DP_ENCODER1_P0_FLDMASK_POS                             15
#define BS_FOLLOW_SEL_DP_ENCODER1_P0_FLDMASK_LEN                             1

#define REG_336C_DP_ENCODER1_P0                                           (0x336C)
#define DSC_EN_DP_ENCODER1_P0_FLDMASK                                     0x1
#define DSC_EN_DP_ENCODER1_P0_FLDMASK_POS                                 0
#define DSC_EN_DP_ENCODER1_P0_FLDMASK_LEN                                 1

#define DSC_BYTE_SWAP_DP_ENCODER1_P0_FLDMASK                              0x2
#define DSC_BYTE_SWAP_DP_ENCODER1_P0_FLDMASK_POS                          1
#define DSC_BYTE_SWAP_DP_ENCODER1_P0_FLDMASK_LEN                          1

#define DSC_SLICE_NUM_DP_ENCODER1_P0_FLDMASK                              0xf0
#define DSC_SLICE_NUM_DP_ENCODER1_P0_FLDMASK_POS                          4
#define DSC_SLICE_NUM_DP_ENCODER1_P0_FLDMASK_LEN                          4

#define DSC_CHUNK_REMAINDER_DP_ENCODER1_P0_FLDMASK                        0xf00
#define DSC_CHUNK_REMAINDER_DP_ENCODER1_P0_FLDMASK_POS                    8
#define DSC_CHUNK_REMAINDER_DP_ENCODER1_P0_FLDMASK_LEN                    4

#define REG_3370_DP_ENCODER1_P0                                           (0x3370)
#define DSC_CHUNK_NUM_DP_ENCODER1_P0_FLDMASK                              0xffff
#define DSC_CHUNK_NUM_DP_ENCODER1_P0_FLDMASK_POS                          0
#define DSC_CHUNK_NUM_DP_ENCODER1_P0_FLDMASK_LEN                          16

#define REG_3374_DP_ENCODER1_P0 (0x3374)
#define SDP_DOWN_ASP_CNT_INIT_DP_ENCODER1_P0_FLDMASK                      0xfff
#define SDP_DOWN_ASP_CNT_INIT_DP_ENCODER1_P0_FLDMASK_POS                  0
#define SDP_DOWN_ASP_CNT_INIT_DP_ENCODER1_P0_FLDMASK_LEN                  12

#define SDP_ASP_INSERT_IN_HBLANK_DP_ENCODER1_P0_FLDMASK                   0x1000
#define SDP_ASP_INSERT_IN_HBLANK_DP_ENCODER1_P0_FLDMASK_POS               12
#define SDP_ASP_INSERT_IN_HBLANK_DP_ENCODER1_P0_FLDMASK_LEN               1

#define REG_3378_DP_ENCODER1_P0 (0x3378)
#define AUDIO_M_CODE_ADJUST_VALUE_0_DP_ENCODER1_P0_FLDMASK                0xffff
#define AUDIO_M_CODE_ADJUST_VALUE_0_DP_ENCODER1_P0_FLDMASK_POS            0
#define AUDIO_M_CODE_ADJUST_VALUE_0_DP_ENCODER1_P0_FLDMASK_LEN            16

#define REG_337C_DP_ENCODER1_P0 (0x337C)
#define AUDIO_M_CODE_ADJUST_VALUE_1_DP_ENCODER1_P0_FLDMASK                0xff
#define AUDIO_M_CODE_ADJUST_VALUE_1_DP_ENCODER1_P0_FLDMASK_POS            0
#define AUDIO_M_CODE_ADJUST_VALUE_1_DP_ENCODER1_P0_FLDMASK_LEN            8

#define AUDIO_M_CODE_ADJUST_DP_ENCODER1_P0_FLDMASK                        0x300
#define AUDIO_M_CODE_ADJUST_DP_ENCODER1_P0_FLDMASK_POS                    8
#define AUDIO_M_CODE_ADJUST_DP_ENCODER1_P0_FLDMASK_LEN                    2

#define REG_3380_DP_ENCODER1_P0 (0x3380)
#define AUDIO_SAMPLE_RATE_DETECT_MAX_DP_ENCODER1_P0_FLDMASK               0x3ff
#define AUDIO_SAMPLE_RATE_DETECT_MAX_DP_ENCODER1_P0_FLDMASK_POS           0
#define AUDIO_SAMPLE_RATE_DETECT_MAX_DP_ENCODER1_P0_FLDMASK_LEN           10

#define REG_3384_DP_ENCODER1_P0 (0x3384)
#define AUDIO_SAMPLE_RATE_DETECT_MIN_DP_ENCODER1_P0_FLDMASK               0x3ff
#define AUDIO_SAMPLE_RATE_DETECT_MIN_DP_ENCODER1_P0_FLDMASK_POS           0
#define AUDIO_SAMPLE_RATE_DETECT_MIN_DP_ENCODER1_P0_FLDMASK_LEN           10

#define REG_3388_DP_ENCODER1_P0 (0x3388)
#define XTAL_FREQ_DP_ENCODER1_P0_FLDMASK                                  0xff
#define XTAL_FREQ_DP_ENCODER1_P0_FLDMASK_POS                              0
#define XTAL_FREQ_DP_ENCODER1_P0_FLDMASK_LEN                              8

#define VIDEO_M_CODE_TU_UPDATE_THRD_DP_ENCODER1_P0_FLDMASK                0xff00
#define VIDEO_M_CODE_TU_UPDATE_THRD_DP_ENCODER1_P0_FLDMASK_POS            8
#define VIDEO_M_CODE_TU_UPDATE_THRD_DP_ENCODER1_P0_FLDMASK_LEN            8

#define REG_338C_DP_ENCODER1_P0 (0x338C)
#define AVI_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK                           0x1
#define AVI_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK_POS                       0
#define AVI_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK_LEN                       1

#define AUI_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK                           0x2
#define AUI_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK_POS                       1
#define AUI_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK_LEN                       1

#define SPD_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK                           0x4
#define SPD_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK_POS                       2
#define SPD_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK_LEN                       1

#define MPEG_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK                          0x8
#define MPEG_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK_POS                      3
#define MPEG_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK_LEN                      1

#define NTSC_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK                          0x10
#define NTSC_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK_POS                      4
#define NTSC_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK_LEN                      1

#define VSP_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK                           0x20
#define VSP_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK_POS                       5
#define VSP_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK_LEN                       1

#define EXT_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK                           0x40
#define EXT_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK_POS                       6
#define EXT_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK_LEN                       1

#define ACM_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK                           0x80
#define ACM_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK_POS                       7
#define ACM_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK_LEN                       1

#define ISRC_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK                          0x100
#define ISRC_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK_POS                      8
#define ISRC_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK_LEN                      1

#define VSC_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK                           0x200
#define VSC_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK_POS                       9
#define VSC_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK_LEN                       1

#define HDR0_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK                          0x400
#define HDR0_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK_POS                      10
#define HDR0_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK_LEN                      1

#define RESERVED_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK                      0x800
#define RESERVED_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK_POS                  11
#define RESERVED_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK_LEN                  1

#define PPS_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK                           0x1000
#define PPS_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK_POS                       12
#define PPS_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK_LEN                       1

#define VSC_EXT_VESA_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK                  0x2000
#define VSC_EXT_VESA_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK_POS              13
#define VSC_EXT_VESA_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK_LEN              1

#define VSC_EXT_CEA_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK                   0x4000
#define VSC_EXT_CEA_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK_POS               14
#define VSC_EXT_CEA_CFG_ONE_TIME_DP_ENCODER1_P0_FLDMASK_LEN               1

#define REG_3390_DP_ENCODER1_P0 (0x3390)
#define AVI_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK                       0x1
#define AVI_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK_POS                   0
#define AVI_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK_LEN                   1

#define AUI_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK                       0x2
#define AUI_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK_POS                   1
#define AUI_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK_LEN                   1

#define SPD_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK                       0x4
#define SPD_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK_POS                   2
#define SPD_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK_LEN                   1

#define MPEG_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK                      0x8
#define MPEG_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK_POS                  3
#define MPEG_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK_LEN                  1

#define NTSC_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK                      0x10
#define NTSC_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK_POS                  4
#define NTSC_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK_LEN                  1

#define VSP_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK                       0x20
#define VSP_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK_POS                   5
#define VSP_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK_LEN                   1

#define EXT_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK                       0x40
#define EXT_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK_POS                   6
#define EXT_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK_LEN                   1

#define ACM_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK                       0x80
#define ACM_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK_POS                   7
#define ACM_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK_LEN                   1

#define ISRC_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK                      0x100
#define ISRC_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK_POS                  8
#define ISRC_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK_LEN                  1

#define VSC_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK                       0x200
#define VSC_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK_POS                   9
#define VSC_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK_LEN                   1

#define HDR0_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK                      0x400
#define HDR0_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK_POS                  10
#define HDR0_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK_LEN                  1

#define RESERVED_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK                  0x800
#define RESERVED_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK_POS              11
#define RESERVED_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK_LEN              1

#define PPS_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK                       0x1000
#define PPS_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK_POS                   12
#define PPS_CFG_ONE_TIME_SEL_DP_ENCODER1_P0_FLDMASK_LEN                   1

#define REG_3394_DP_ENCODER1_P0 (0x3394)
#define DSC_CONVERT_SRAM_READ_DELAY_DP_ENCODER1_P0_FLDMASK                0x1f
#define DSC_CONVERT_SRAM_READ_DELAY_DP_ENCODER1_P0_FLDMASK_POS            0
#define DSC_CONVERT_SRAM_READ_DELAY_DP_ENCODER1_P0_FLDMASK_LEN            5

#define FORCE_DSC_CONVERT_DP_ENCODER1_P0_FLDMASK                          0x20
#define FORCE_DSC_CONVERT_DP_ENCODER1_P0_FLDMASK_POS                      5
#define FORCE_DSC_CONVERT_DP_ENCODER1_P0_FLDMASK_LEN                      1

#define DSC_PKT_3D_EN_DP_ENCODER1_P0_FLDMASK                              0x40
#define DSC_PKT_3D_EN_DP_ENCODER1_P0_FLDMASK_POS                          6
#define DSC_PKT_3D_EN_DP_ENCODER1_P0_FLDMASK_LEN                          1

#define DSC_INV_PKT_LR_DP_ENCODER1_P0_FLDMASK                             0x80
#define DSC_INV_PKT_LR_DP_ENCODER1_P0_FLDMASK_POS                         7
#define DSC_INV_PKT_LR_DP_ENCODER1_P0_FLDMASK_LEN                         1

#define DSC_DUMMY_SYMBOL_DP_ENCODER1_P0_FLDMASK                           0xff00
#define DSC_DUMMY_SYMBOL_DP_ENCODER1_P0_FLDMASK_POS                       8
#define DSC_DUMMY_SYMBOL_DP_ENCODER1_P0_FLDMASK_LEN                       8

#define REG_3398_DP_ENCODER1_P0 (0x3398)
#define DSC_BUFFER_FULL_ERR_DP_ENCODER1_P0_FLDMASK                        0x1
#define DSC_BUFFER_FULL_ERR_DP_ENCODER1_P0_FLDMASK_POS                    0
#define DSC_BUFFER_FULL_ERR_DP_ENCODER1_P0_FLDMASK_LEN                    1

#define CLEAR_DSC_BUFFER_FULL_ERR_DP_ENCODER1_P0_FLDMASK                  0x2
#define CLEAR_DSC_BUFFER_FULL_ERR_DP_ENCODER1_P0_FLDMASK_POS              1
#define CLEAR_DSC_BUFFER_FULL_ERR_DP_ENCODER1_P0_FLDMASK_LEN              1

#define DSC_BUFFER_EMPTY_READ_ERR_DP_ENCODER1_P0_FLDMASK                  0x4
#define DSC_BUFFER_EMPTY_READ_ERR_DP_ENCODER1_P0_FLDMASK_POS              2
#define DSC_BUFFER_EMPTY_READ_ERR_DP_ENCODER1_P0_FLDMASK_LEN              1

#define CLEAR_DSC_BUFFER_EMPTY_READ_ERR_DP_ENCODER1_P0_FLDMASK            0x8
#define CLEAR_DSC_BUFFER_EMPTY_READ_ERR_DP_ENCODER1_P0_FLDMASK_POS        3
#define CLEAR_DSC_BUFFER_EMPTY_READ_ERR_DP_ENCODER1_P0_FLDMASK_LEN        1

#define DSC_CONVERT_REMOVE_DUMMY_EN_DP_ENCODER1_P0_FLDMASK                0x10
#define DSC_CONVERT_REMOVE_DUMMY_EN_DP_ENCODER1_P0_FLDMASK_POS            4
#define DSC_CONVERT_REMOVE_DUMMY_EN_DP_ENCODER1_P0_FLDMASK_LEN            1

#define REG_339C_DP_ENCODER1_P0 (0x339C)
#define DSC_SRAM_WPTR_DP_ENCODER1_P0_FLDMASK                              0x3f
#define DSC_SRAM_WPTR_DP_ENCODER1_P0_FLDMASK_POS                          0
#define DSC_SRAM_WPTR_DP_ENCODER1_P0_FLDMASK_LEN                          6

#define DSC_SRAM_W_DP_ENCODER1_P0_FLDMASK                                 0x40
#define DSC_SRAM_W_DP_ENCODER1_P0_FLDMASK_POS                             6
#define DSC_SRAM_W_DP_ENCODER1_P0_FLDMASK_LEN                             1

#define DSC_SRAM_FULL_DP_ENCODER1_P0_FLDMASK                              0x80
#define DSC_SRAM_FULL_DP_ENCODER1_P0_FLDMASK_POS                          7
#define DSC_SRAM_FULL_DP_ENCODER1_P0_FLDMASK_LEN                          1

#define DSC_SRAM_RPTR_DP_ENCODER1_P0_FLDMASK                              0x3f00
#define DSC_SRAM_RPTR_DP_ENCODER1_P0_FLDMASK_POS                          8
#define DSC_SRAM_RPTR_DP_ENCODER1_P0_FLDMASK_LEN                          6

#define DSC_SRAM_R_DP_ENCODER1_P0_FLDMASK                                 0x4000
#define DSC_SRAM_R_DP_ENCODER1_P0_FLDMASK_POS                             14
#define DSC_SRAM_R_DP_ENCODER1_P0_FLDMASK_LEN                             1

#define DSC_SRAM_EMPTY_DP_ENCODER1_P0_FLDMASK                             0x8000
#define DSC_SRAM_EMPTY_DP_ENCODER1_P0_FLDMASK_POS                         15
#define DSC_SRAM_EMPTY_DP_ENCODER1_P0_FLDMASK_LEN                         1

#define REG_33AC_DP_ENCODER1_P0 (0x33AC)
#define TEST_CRC_R_CR_DP_ENCODER1_P0_FLDMASK                              0xffff
#define TEST_CRC_R_CR_DP_ENCODER1_P0_FLDMASK_POS                          0
#define TEST_CRC_R_CR_DP_ENCODER1_P0_FLDMASK_LEN                          16

#define REG_33B0_DP_ENCODER1_P0                                           (0x33B0)
#define TEST_CRC_G_Y_DP_ENCODER1_P0_FLDMASK                               0xffff
#define TEST_CRC_G_Y_DP_ENCODER1_P0_FLDMASK_POS                           0
#define TEST_CRC_G_Y_DP_ENCODER1_P0_FLDMASK_LEN                           16

#define REG_33B4_DP_ENCODER1_P0                                           (0x33B4)
#define TEST_CRC_B_CB_DP_ENCODER1_P0_FLDMASK                              0xffff
#define TEST_CRC_B_CB_DP_ENCODER1_P0_FLDMASK_POS                          0
#define TEST_CRC_B_CB_DP_ENCODER1_P0_FLDMASK_LEN                          16

#define REG_33B8_DP_ENCODER1_P0                                           (0x33B8)
#define TEST_CRC_WRAP_CNT_DP_ENCODER1_P0_FLDMASK                          0xf
#define TEST_CRC_WRAP_CNT_DP_ENCODER1_P0_FLDMASK_POS                      0
#define TEST_CRC_WRAP_CNT_DP_ENCODER1_P0_FLDMASK_LEN                      4

#define CRC_COLOR_FORMAT_DP_ENCODER1_P0_FLDMASK                           0x1f0
#define CRC_COLOR_FORMAT_DP_ENCODER1_P0_FLDMASK_POS                       4
#define CRC_COLOR_FORMAT_DP_ENCODER1_P0_FLDMASK_LEN                       5

#define CRC_TEST_SINK_START_DP_ENCODER1_P0_FLDMASK                        0x200
#define CRC_TEST_SINK_START_DP_ENCODER1_P0_FLDMASK_POS                    9
#define CRC_TEST_SINK_START_DP_ENCODER1_P0_FLDMASK_LEN                    1

#define REG_33BC_DP_ENCODER1_P0                                           (0x33BC)
#define CRC_TEST_CONFIG_DP_ENCODER1_P0_FLDMASK                            0x1fff
#define CRC_TEST_CONFIG_DP_ENCODER1_P0_FLDMASK_POS                        0
#define CRC_TEST_CONFIG_DP_ENCODER1_P0_FLDMASK_LEN                        13

#define REG_33C0_DP_ENCODER1_P0                                           (0x33C0)
#define VIDEO_TU_VALUE_DP_ENCODER1_P0_FLDMASK                             0x7f
#define VIDEO_TU_VALUE_DP_ENCODER1_P0_FLDMASK_POS                         0
#define VIDEO_TU_VALUE_DP_ENCODER1_P0_FLDMASK_LEN                         7

#define DP_TX_SDP_TESTBUS_SEL_BIT4_DP_ENCODER1_P0_FLDMASK                 0x80
#define DP_TX_SDP_TESTBUS_SEL_BIT4_DP_ENCODER1_P0_FLDMASK_POS             7
#define DP_TX_SDP_TESTBUS_SEL_BIT4_DP_ENCODER1_P0_FLDMASK_LEN             1

#define DP_TX_MIXER_TESTBUS_SEL_DP_ENCODER1_P0_FLDMASK                    0xf00
#define DP_TX_MIXER_TESTBUS_SEL_DP_ENCODER1_P0_FLDMASK_POS                8
#define DP_TX_MIXER_TESTBUS_SEL_DP_ENCODER1_P0_FLDMASK_LEN                4

#define DP_TX_SDP_TESTBUS_SEL_DP_ENCODER1_P0_FLDMASK                      0xf000
#define DP_TX_SDP_TESTBUS_SEL_DP_ENCODER1_P0_FLDMASK_POS                  12
#define DP_TX_SDP_TESTBUS_SEL_DP_ENCODER1_P0_FLDMASK_LEN                  4

#define REG_33C4_DP_ENCODER1_P0                                           (0x33C4)
#define DP_TX_VIDEO_TESTBUS_SEL_DP_ENCODER1_P0_FLDMASK                    0x1f
#define DP_TX_VIDEO_TESTBUS_SEL_DP_ENCODER1_P0_FLDMASK_POS                0
#define DP_TX_VIDEO_TESTBUS_SEL_DP_ENCODER1_P0_FLDMASK_LEN                5

#define DP_TX_ENCODER_TESTBUS_SEL_DP_ENCODER1_P0_FLDMASK                  0x60
#define DP_TX_ENCODER_TESTBUS_SEL_DP_ENCODER1_P0_FLDMASK_POS              5
#define DP_TX_ENCODER_TESTBUS_SEL_DP_ENCODER1_P0_FLDMASK_LEN              2

#define REG_33C8_DP_ENCODER1_P0                                           (0x33C8)
#define VIDEO_M_CODE_READ_0_DP_ENCODER1_P0_FLDMASK                        0xffff
#define VIDEO_M_CODE_READ_0_DP_ENCODER1_P0_FLDMASK_POS                    0
#define VIDEO_M_CODE_READ_0_DP_ENCODER1_P0_FLDMASK_LEN                    16

#define REG_33CC_DP_ENCODER1_P0                                           (0x33CC)
#define VIDEO_M_CODE_READ_1_DP_ENCODER1_P0_FLDMASK                        0xff
#define VIDEO_M_CODE_READ_1_DP_ENCODER1_P0_FLDMASK_POS                    0
#define VIDEO_M_CODE_READ_1_DP_ENCODER1_P0_FLDMASK_LEN                    8

#define REG_33D0_DP_ENCODER1_P0                                           (0x33D0)
#define AUDIO_M_CODE_READ_0_DP_ENCODER1_P0_FLDMASK                        0xffff
#define AUDIO_M_CODE_READ_0_DP_ENCODER1_P0_FLDMASK_POS                    0
#define AUDIO_M_CODE_READ_0_DP_ENCODER1_P0_FLDMASK_LEN                    16

#define REG_33D4_DP_ENCODER1_P0                                           (0x33D4)
#define AUDIO_M_CODE_READ_1_DP_ENCODER1_P0_FLDMASK                        0xff
#define AUDIO_M_CODE_READ_1_DP_ENCODER1_P0_FLDMASK_POS                    0
#define AUDIO_M_CODE_READ_1_DP_ENCODER1_P0_FLDMASK_LEN                    8

#define REG_33D8_DP_ENCODER1_P0                                           (0x33D8)
#define VSC_EXT_CFG_DP_ENCODER1_P0_FLDMASK                                0xff
#define VSC_EXT_CFG_DP_ENCODER1_P0_FLDMASK_POS                            0
#define VSC_EXT_CFG_DP_ENCODER1_P0_FLDMASK_LEN                            8

#define SDP_SPLIT_FIFO_EMPTY_DP_ENCODER1_P0_FLDMASK                       0x100
#define SDP_SPLIT_FIFO_EMPTY_DP_ENCODER1_P0_FLDMASK_POS                   8
#define SDP_SPLIT_FIFO_EMPTY_DP_ENCODER1_P0_FLDMASK_LEN                   1

#define SDP_SPLIT_FIFO_FULL_DP_ENCODER1_P0_FLDMASK                        0x200
#define SDP_SPLIT_FIFO_FULL_DP_ENCODER1_P0_FLDMASK_POS                    9
#define SDP_SPLIT_FIFO_FULL_DP_ENCODER1_P0_FLDMASK_LEN                    1

#define SDP_SPLIT_FIFO_FULL_CLR_DP_ENCODER1_P0_FLDMASK                    0x400
#define SDP_SPLIT_FIFO_FULL_CLR_DP_ENCODER1_P0_FLDMASK_POS                10
#define SDP_SPLIT_FIFO_FULL_CLR_DP_ENCODER1_P0_FLDMASK_LEN                1

#define SDP_SPLIT_INSERT_INVALID_CNT_THRD_DP_ENCODER1_P0_FLDMASK          0xf000
#define SDP_SPLIT_INSERT_INVALID_CNT_THRD_DP_ENCODER1_P0_FLDMASK_POS      12
#define SDP_SPLIT_INSERT_INVALID_CNT_THRD_DP_ENCODER1_P0_FLDMASK_LEN      4

#define REG_33DC_DP_ENCODER1_P0                                           (0x33DC)
#define VIDEO_SRAM0_FULL_DP_ENCODER1_P0_FLDMASK                           0x1
#define VIDEO_SRAM0_FULL_DP_ENCODER1_P0_FLDMASK_POS                       0
#define VIDEO_SRAM0_FULL_DP_ENCODER1_P0_FLDMASK_LEN                       1

#define VIDEO_SRAM0_FULL_CLR_DP_ENCODER1_P0_FLDMASK                       0x2
#define VIDEO_SRAM0_FULL_CLR_DP_ENCODER1_P0_FLDMASK_POS                   1
#define VIDEO_SRAM0_FULL_CLR_DP_ENCODER1_P0_FLDMASK_LEN                   1

#define VIDEO_SRAM1_FULL_DP_ENCODER1_P0_FLDMASK                           0x4
#define VIDEO_SRAM1_FULL_DP_ENCODER1_P0_FLDMASK_POS                       2
#define VIDEO_SRAM1_FULL_DP_ENCODER1_P0_FLDMASK_LEN                       1

#define VIDEO_SRAM1_FULL_CLR_DP_ENCODER1_P0_FLDMASK                       0x8
#define VIDEO_SRAM1_FULL_CLR_DP_ENCODER1_P0_FLDMASK_POS                   3
#define VIDEO_SRAM1_FULL_CLR_DP_ENCODER1_P0_FLDMASK_LEN                   1

#define VIDEO_SRAM2_FULL_DP_ENCODER1_P0_FLDMASK                           0x10
#define VIDEO_SRAM2_FULL_DP_ENCODER1_P0_FLDMASK_POS                       4
#define VIDEO_SRAM2_FULL_DP_ENCODER1_P0_FLDMASK_LEN                       1

#define VIDEO_SRAM2_FULL_CLR_DP_ENCODER1_P0_FLDMASK                       0x20
#define VIDEO_SRAM2_FULL_CLR_DP_ENCODER1_P0_FLDMASK_POS                   5
#define VIDEO_SRAM2_FULL_CLR_DP_ENCODER1_P0_FLDMASK_LEN                   1

#define VIDEO_SRAM3_FULL_DP_ENCODER1_P0_FLDMASK                           0x40
#define VIDEO_SRAM3_FULL_DP_ENCODER1_P0_FLDMASK_POS                       6
#define VIDEO_SRAM3_FULL_DP_ENCODER1_P0_FLDMASK_LEN                       1

#define VIDEO_SRAM3_FULL_CLR_DP_ENCODER1_P0_FLDMASK                       0x80
#define VIDEO_SRAM3_FULL_CLR_DP_ENCODER1_P0_FLDMASK_POS                   7
#define VIDEO_SRAM3_FULL_CLR_DP_ENCODER1_P0_FLDMASK_LEN                   1

#define VIDEO_SRAM0_EMPTY_DP_ENCODER1_P0_FLDMASK                          0x100
#define VIDEO_SRAM0_EMPTY_DP_ENCODER1_P0_FLDMASK_POS                      8
#define VIDEO_SRAM0_EMPTY_DP_ENCODER1_P0_FLDMASK_LEN                      1

#define VIDEO_SRAM0_EMPTY_CLR_DP_ENCODER1_P0_FLDMASK                      0x200
#define VIDEO_SRAM0_EMPTY_CLR_DP_ENCODER1_P0_FLDMASK_POS                  9
#define VIDEO_SRAM0_EMPTY_CLR_DP_ENCODER1_P0_FLDMASK_LEN                  1

#define VIDEO_SRAM1_EMPTY_DP_ENCODER1_P0_FLDMASK                          0x400
#define VIDEO_SRAM1_EMPTY_DP_ENCODER1_P0_FLDMASK_POS                      10
#define VIDEO_SRAM1_EMPTY_DP_ENCODER1_P0_FLDMASK_LEN                      1

#define VIDEO_SRAM1_EMPTY_CLR_DP_ENCODER1_P0_FLDMASK                      0x800
#define VIDEO_SRAM1_EMPTY_CLR_DP_ENCODER1_P0_FLDMASK_POS                  11
#define VIDEO_SRAM1_EMPTY_CLR_DP_ENCODER1_P0_FLDMASK_LEN                  1

#define VIDEO_SRAM2_EMPTY_DP_ENCODER1_P0_FLDMASK                          0x1000
#define VIDEO_SRAM2_EMPTY_DP_ENCODER1_P0_FLDMASK_POS                      12
#define VIDEO_SRAM2_EMPTY_DP_ENCODER1_P0_FLDMASK_LEN                      1

#define VIDEO_SRAM2_EMPTY_CLR_DP_ENCODER1_P0_FLDMASK                      0x2000
#define VIDEO_SRAM2_EMPTY_CLR_DP_ENCODER1_P0_FLDMASK_POS                  13
#define VIDEO_SRAM2_EMPTY_CLR_DP_ENCODER1_P0_FLDMASK_LEN                  1

#define VIDEO_SRAM3_EMPTY_DP_ENCODER1_P0_FLDMASK                          0x4000
#define VIDEO_SRAM3_EMPTY_DP_ENCODER1_P0_FLDMASK_POS                      14
#define VIDEO_SRAM3_EMPTY_DP_ENCODER1_P0_FLDMASK_LEN                      1

#define VIDEO_SRAM3_EMPTY_CLR_DP_ENCODER1_P0_FLDMASK                      0x8000
#define VIDEO_SRAM3_EMPTY_CLR_DP_ENCODER1_P0_FLDMASK_POS                  15
#define VIDEO_SRAM3_EMPTY_CLR_DP_ENCODER1_P0_FLDMASK_LEN                  1

#define REG_33E0_DP_ENCODER1_P0                                           (0x33E0)
#define BS2BS_CNT_SW_DP_ENCODER1_P0_FLDMASK                               0xffff
#define BS2BS_CNT_SW_DP_ENCODER1_P0_FLDMASK_POS                           0
#define BS2BS_CNT_SW_DP_ENCODER1_P0_FLDMASK_LEN                           16

#define REG_33E4_DP_ENCODER1_P0                                           (0x33E4)
#define MIXER_STATE_0_DP_ENCODER1_P0_FLDMASK                              0xffff
#define MIXER_STATE_0_DP_ENCODER1_P0_FLDMASK_POS                          0
#define MIXER_STATE_0_DP_ENCODER1_P0_FLDMASK_LEN                          16

#define REG_33E8_DP_ENCODER1_P0                                           (0x33E8)
#define MIXER_STATE_1_DP_ENCODER1_P0_FLDMASK                              0xffff
#define MIXER_STATE_1_DP_ENCODER1_P0_FLDMASK_POS                          0
#define MIXER_STATE_1_DP_ENCODER1_P0_FLDMASK_LEN                          16

#define REG_33EC_DP_ENCODER1_P0                                           (0x33EC)
#define MIXER_STATE_2_DP_ENCODER1_P0_FLDMASK                              0xff
#define MIXER_STATE_2_DP_ENCODER1_P0_FLDMASK_POS                          0
#define MIXER_STATE_2_DP_ENCODER1_P0_FLDMASK_LEN                          8

#define VIDEO_PERIOD_ENABLE_DP_ENCODER1_P0_FLDMASK                        0x200
#define VIDEO_PERIOD_ENABLE_DP_ENCODER1_P0_FLDMASK_POS                    9
#define VIDEO_PERIOD_ENABLE_DP_ENCODER1_P0_FLDMASK_LEN                    1

#define BS2BS_CNT_SW_SEL_DP_ENCODER1_P0_FLDMASK                           0x400
#define BS2BS_CNT_SW_SEL_DP_ENCODER1_P0_FLDMASK_POS                       10
#define BS2BS_CNT_SW_SEL_DP_ENCODER1_P0_FLDMASK_LEN                       1

#define AUDIO_SRAM_FULL_DP_ENCODER1_P0_FLDMASK                            0x800
#define AUDIO_SRAM_FULL_DP_ENCODER1_P0_FLDMASK_POS                        11
#define AUDIO_SRAM_FULL_DP_ENCODER1_P0_FLDMASK_LEN                        1

#define AUDIO_SRAM_FULL_CLR_DP_ENCODER1_P0_FLDMASK                        0x1000
#define AUDIO_SRAM_FULL_CLR_DP_ENCODER1_P0_FLDMASK_POS                    12
#define AUDIO_SRAM_FULL_CLR_DP_ENCODER1_P0_FLDMASK_LEN                    1

#define AUDIO_SRAM_EMPTY_DP_ENCODER1_P0_FLDMASK                           0x2000
#define AUDIO_SRAM_EMPTY_DP_ENCODER1_P0_FLDMASK_POS                       13
#define AUDIO_SRAM_EMPTY_DP_ENCODER1_P0_FLDMASK_LEN                       1

#define REG_33F0_DP_ENCODER1_P0                                           (0x33F0)
#define DP_ENCODER_DUMMY_RW_0_DP_ENCODER1_P0_FLDMASK                      0xffff
#define DP_ENCODER_DUMMY_RW_0_DP_ENCODER1_P0_FLDMASK_POS                  0
#define DP_ENCODER_DUMMY_RW_0_DP_ENCODER1_P0_FLDMASK_LEN                  16

#define REG_33F4_DP_ENCODER1_P0                                           (0x33F4)
#define DP_ENCODER_DUMMY_RW_1_DP_ENCODER1_P0_FLDMASK                      0xffff
#define DP_ENCODER_DUMMY_RW_1_DP_ENCODER1_P0_FLDMASK_POS                  0
#define DP_ENCODER_DUMMY_RW_1_DP_ENCODER1_P0_FLDMASK_LEN                  16

#define REG_33F8_DP_ENCODER1_P0                                           (0x33F8)
#define VIDEO_M_CODE_ADJUST_VALUE_FOR_MSA_0_DP_ENCODER1_P0_FLDMASK        0xffff
#define VIDEO_M_CODE_ADJUST_VALUE_FOR_MSA_0_DP_ENCODER1_P0_FLDMASK_POS    0
#define VIDEO_M_CODE_ADJUST_VALUE_FOR_MSA_0_DP_ENCODER1_P0_FLDMASK_LEN    16

#define REG_33FC_DP_ENCODER1_P0                                           (0x33FC)
#define VIDEO_M_CODE_ADJUST_VALUE_FOR_MSA_1_DP_ENCODER1_P0_FLDMASK        0xff
#define VIDEO_M_CODE_ADJUST_VALUE_FOR_MSA_1_DP_ENCODER1_P0_FLDMASK_POS    0
#define VIDEO_M_CODE_ADJUST_VALUE_FOR_MSA_1_DP_ENCODER1_P0_FLDMASK_LEN    8

#define REG_3400_DP_TRANS_P0                                              (0x3400)
#define PRE_MISC_LANE0_MUX_DP_TRANS_P0_FLDMASK                            0x3
#define PRE_MISC_LANE0_MUX_DP_TRANS_P0_FLDMASK_POS                        0
#define PRE_MISC_LANE0_MUX_DP_TRANS_P0_FLDMASK_LEN                        2

#define PRE_MISC_LANE1_MUX_DP_TRANS_P0_FLDMASK                            0xc
#define PRE_MISC_LANE1_MUX_DP_TRANS_P0_FLDMASK_POS                        2
#define PRE_MISC_LANE1_MUX_DP_TRANS_P0_FLDMASK_LEN                        2

#define PRE_MISC_LANE2_MUX_DP_TRANS_P0_FLDMASK                            0x30
#define PRE_MISC_LANE2_MUX_DP_TRANS_P0_FLDMASK_POS                        4
#define PRE_MISC_LANE2_MUX_DP_TRANS_P0_FLDMASK_LEN                        2

#define PRE_MISC_LANE3_MUX_DP_TRANS_P0_FLDMASK                            0xc0
#define PRE_MISC_LANE3_MUX_DP_TRANS_P0_FLDMASK_POS                        6
#define PRE_MISC_LANE3_MUX_DP_TRANS_P0_FLDMASK_LEN                        2

#define PRE_MISC_PORT_MUX_DP_TRANS_P0_FLDMASK                             0x700
#define PRE_MISC_PORT_MUX_DP_TRANS_P0_FLDMASK_POS                         8
#define PRE_MISC_PORT_MUX_DP_TRANS_P0_FLDMASK_LEN                         3

#define HDCP_SEL_DP_TRANS_P0_FLDMASK                                      0x800
#define HDCP_SEL_DP_TRANS_P0_FLDMASK_POS                                  11
#define HDCP_SEL_DP_TRANS_P0_FLDMASK_LEN                                  1

#define PATTERN1_EN_DP_TRANS_P0_FLDMASK                                   0x1000
#define PATTERN1_EN_DP_TRANS_P0_FLDMASK_POS                               12
#define PATTERN1_EN_DP_TRANS_P0_FLDMASK_LEN                               1

#define PATTERN2_EN_DP_TRANS_P0_FLDMASK                                   0x2000
#define PATTERN2_EN_DP_TRANS_P0_FLDMASK_POS                               13
#define PATTERN2_EN_DP_TRANS_P0_FLDMASK_LEN                               1

#define PATTERN3_EN_DP_TRANS_P0_FLDMASK                                   0x4000
#define PATTERN3_EN_DP_TRANS_P0_FLDMASK_POS                               14
#define PATTERN3_EN_DP_TRANS_P0_FLDMASK_LEN                               1

#define PATTERN4_EN_DP_TRANS_P0_FLDMASK                                   0x8000
#define PATTERN4_EN_DP_TRANS_P0_FLDMASK_POS                               15
#define PATTERN4_EN_DP_TRANS_P0_FLDMASK_LEN                               1

#define REG_3404_DP_TRANS_P0                                              (0x3404)
#define DP_SCR_EN_DP_TRANS_P0_FLDMASK                                     0x1
#define DP_SCR_EN_DP_TRANS_P0_FLDMASK_POS                                 0
#define DP_SCR_EN_DP_TRANS_P0_FLDMASK_LEN                                 1

#define ALTER_SCRAMBLER_RESET_EN_DP_TRANS_P0_FLDMASK                      0x2
#define ALTER_SCRAMBLER_RESET_EN_DP_TRANS_P0_FLDMASK_POS                  1
#define ALTER_SCRAMBLER_RESET_EN_DP_TRANS_P0_FLDMASK_LEN                  1

#define SCRAMB_BYPASS_IN_EN_DP_TRANS_P0_FLDMASK                           0x4
#define SCRAMB_BYPASS_IN_EN_DP_TRANS_P0_FLDMASK_POS                       2
#define SCRAMB_BYPASS_IN_EN_DP_TRANS_P0_FLDMASK_LEN                       1

#define SCRAMB_BYPASS_MASK_DP_TRANS_P0_FLDMASK                            0x8
#define SCRAMB_BYPASS_MASK_DP_TRANS_P0_FLDMASK_POS                        3
#define SCRAMB_BYPASS_MASK_DP_TRANS_P0_FLDMASK_LEN                        1

#define INDEX_SCR_MODE_DP_TRANS_P0_FLDMASK                                0x30
#define INDEX_SCR_MODE_DP_TRANS_P0_FLDMASK_POS                            4
#define INDEX_SCR_MODE_DP_TRANS_P0_FLDMASK_LEN                            2

#define PAT_INIT_DISPARITY_DP_TRANS_P0_FLDMASK                            0x40
#define PAT_INIT_DISPARITY_DP_TRANS_P0_FLDMASK_POS                        6
#define PAT_INIT_DISPARITY_DP_TRANS_P0_FLDMASK_LEN                        1

#define TPS_DISPARITY_RESET_DP_TRANS_P0_FLDMASK                           0x80
#define TPS_DISPARITY_RESET_DP_TRANS_P0_FLDMASK_POS                       7
#define TPS_DISPARITY_RESET_DP_TRANS_P0_FLDMASK_LEN                       1

#define REG_3408_DP_TRANS_P0                                              (0x3408)
#define LANE_SKEW_SEL_LANE0_DP_TRANS_P0_FLDMASK                           0x3
#define LANE_SKEW_SEL_LANE0_DP_TRANS_P0_FLDMASK_POS                       0
#define LANE_SKEW_SEL_LANE0_DP_TRANS_P0_FLDMASK_LEN                       2

#define LANE_SKEW_SEL_LANE1_DP_TRANS_P0_FLDMASK                           0xc
#define LANE_SKEW_SEL_LANE1_DP_TRANS_P0_FLDMASK_POS                       2
#define LANE_SKEW_SEL_LANE1_DP_TRANS_P0_FLDMASK_LEN                       2

#define LANE_SKEW_SEL_LANE2_DP_TRANS_P0_FLDMASK                           0x30
#define LANE_SKEW_SEL_LANE2_DP_TRANS_P0_FLDMASK_POS                       4
#define LANE_SKEW_SEL_LANE2_DP_TRANS_P0_FLDMASK_LEN                       2

#define LANE_SKEW_SEL_LANE3_DP_TRANS_P0_FLDMASK                           0xc0
#define LANE_SKEW_SEL_LANE3_DP_TRANS_P0_FLDMASK_POS                       6
#define LANE_SKEW_SEL_LANE3_DP_TRANS_P0_FLDMASK_LEN                       2

#define POST_MISC_LANE0_MUX_DP_TRANS_P0_FLDMASK                           0x300
#define POST_MISC_LANE0_MUX_DP_TRANS_P0_FLDMASK_POS                       8
#define POST_MISC_LANE0_MUX_DP_TRANS_P0_FLDMASK_LEN                       2

#define POST_MISC_LANE1_MUX_DP_TRANS_P0_FLDMASK                           0xc00
#define POST_MISC_LANE1_MUX_DP_TRANS_P0_FLDMASK_POS                       10
#define POST_MISC_LANE1_MUX_DP_TRANS_P0_FLDMASK_LEN                       2

#define POST_MISC_LANE2_MUX_DP_TRANS_P0_FLDMASK                           0x3000
#define POST_MISC_LANE2_MUX_DP_TRANS_P0_FLDMASK_POS                       12
#define POST_MISC_LANE2_MUX_DP_TRANS_P0_FLDMASK_LEN                       2

#define POST_MISC_LANE3_MUX_DP_TRANS_P0_FLDMASK                           0xc000
#define POST_MISC_LANE3_MUX_DP_TRANS_P0_FLDMASK_POS                       14
#define POST_MISC_LANE3_MUX_DP_TRANS_P0_FLDMASK_LEN                       2

#define REG_340C_DP_TRANS_P0                                              (0x340C)
#define TOP_RESET_SW_DP_TRANS_P0_FLDMASK                                  0x100
#define TOP_RESET_SW_DP_TRANS_P0_FLDMASK_POS                              8
#define TOP_RESET_SW_DP_TRANS_P0_FLDMASK_LEN                              1

#define LANE0_RESET_SW_DP_TRANS_P0_FLDMASK                                0x200
#define LANE0_RESET_SW_DP_TRANS_P0_FLDMASK_POS                            9
#define LANE0_RESET_SW_DP_TRANS_P0_FLDMASK_LEN                            1

#define LANE1_RESET_SW_DP_TRANS_P0_FLDMASK                                0x400
#define LANE1_RESET_SW_DP_TRANS_P0_FLDMASK_POS                            10
#define LANE1_RESET_SW_DP_TRANS_P0_FLDMASK_LEN                            1

#define LANE2_RESET_SW_DP_TRANS_P0_FLDMASK                                0x800
#define LANE2_RESET_SW_DP_TRANS_P0_FLDMASK_POS                            11
#define LANE2_RESET_SW_DP_TRANS_P0_FLDMASK_LEN                            1

#define LANE3_RESET_SW_DP_TRANS_P0_FLDMASK                                0x1000
#define LANE3_RESET_SW_DP_TRANS_P0_FLDMASK_POS                            12
#define LANE3_RESET_SW_DP_TRANS_P0_FLDMASK_LEN                            1

#define DP_TX_TRANSMITTER_4P_RESET_SW_DP_TRANS_P0_FLDMASK                 0x2000
#define DP_TX_TRANSMITTER_4P_RESET_SW_DP_TRANS_P0_FLDMASK_POS             13
#define DP_TX_TRANSMITTER_4P_RESET_SW_DP_TRANS_P0_FLDMASK_LEN             1

#define HDCP13_RST_SW_DP_TRANS_P0_FLDMASK                                 0x4000
#define HDCP13_RST_SW_DP_TRANS_P0_FLDMASK_POS                             14
#define HDCP13_RST_SW_DP_TRANS_P0_FLDMASK_LEN                             1

#define HDCP22_RST_SW_DP_TRANS_P0_FLDMASK                                 0x8000
#define HDCP22_RST_SW_DP_TRANS_P0_FLDMASK_POS                             15
#define HDCP22_RST_SW_DP_TRANS_P0_FLDMASK_LEN                             1

#define REG_3410_DP_TRANS_P0                                              (0x3410)
#define HPD_DEB_THD_DP_TRANS_P0_FLDMASK                                   0xf
#define HPD_DEB_THD_DP_TRANS_P0_FLDMASK_POS                               0
#define HPD_DEB_THD_DP_TRANS_P0_FLDMASK_LEN                               4

#define HPD_INT_THD_DP_TRANS_P0_FLDMASK                                   0xf0
#define HPD_INT_THD_DP_TRANS_P0_FLDMASK_POS                               4
#define HPD_INT_THD_DP_TRANS_P0_FLDMASK_LEN                               4

#define HPD_DISC_THD_DP_TRANS_P0_FLDMASK                                  0xf00
#define HPD_DISC_THD_DP_TRANS_P0_FLDMASK_POS                              8
#define HPD_DISC_THD_DP_TRANS_P0_FLDMASK_LEN                              4

#define HPD_CONN_THD_DP_TRANS_P0_FLDMASK                                  0xf000
#define HPD_CONN_THD_DP_TRANS_P0_FLDMASK_POS                              12
#define HPD_CONN_THD_DP_TRANS_P0_FLDMASK_LEN                              4

#define REG_3414_DP_TRANS_P0                                              (0x3414)
#define HPD_OVR_EN_DP_TRANS_P0_FLDMASK                                    0x1
#define HPD_OVR_EN_DP_TRANS_P0_FLDMASK_POS                                0
#define HPD_OVR_EN_DP_TRANS_P0_FLDMASK_LEN                                1

#define HPD_SET_DP_TRANS_P0_FLDMASK                                       0x2
#define HPD_SET_DP_TRANS_P0_FLDMASK_POS                                   1
#define HPD_SET_DP_TRANS_P0_FLDMASK_LEN                                   1

#define HPD_DB_DP_TRANS_P0_FLDMASK                                        0x4
#define HPD_DB_DP_TRANS_P0_FLDMASK_POS                                    2
#define HPD_DB_DP_TRANS_P0_FLDMASK_LEN                                    1

#define REG_3418_DP_TRANS_P0                                              (0x3418)
#define IRQ_CLR_DP_TRANS_P0_FLDMASK                                       0xf
#define IRQ_CLR_DP_TRANS_P0_FLDMASK_POS                                   0
#define IRQ_CLR_DP_TRANS_P0_FLDMASK_LEN                                   4

#define IRQ_MASK_DP_TRANS_P0_FLDMASK                                      0xf0
#define IRQ_MASK_DP_TRANS_P0_FLDMASK_POS                                  4
#define IRQ_MASK_DP_TRANS_P0_FLDMASK_LEN                                  4

#define IRQ_FORCE_DP_TRANS_P0_FLDMASK                                     0xf00
#define IRQ_FORCE_DP_TRANS_P0_FLDMASK_POS                                 8
#define IRQ_FORCE_DP_TRANS_P0_FLDMASK_LEN                                 4

#define IRQ_STATUS_DP_TRANS_P0_FLDMASK                                    0xf000
#define IRQ_STATUS_DP_TRANS_P0_FLDMASK_POS                                12
#define IRQ_STATUS_DP_TRANS_P0_FLDMASK_LEN                                4

#define REG_341C_DP_TRANS_P0                                              (0x341C)
#define IRQ_CLR_51_DP_TRANS_P0_FLDMASK                                    0xf
#define IRQ_CLR_51_DP_TRANS_P0_FLDMASK_POS                                0
#define IRQ_CLR_51_DP_TRANS_P0_FLDMASK_LEN                                4

#define IRQ_MASK_51_DP_TRANS_P0_FLDMASK                                   0xf0
#define IRQ_MASK_51_DP_TRANS_P0_FLDMASK_POS                               4
#define IRQ_MASK_51_DP_TRANS_P0_FLDMASK_LEN                               4

#define IRQ_FORCE_51_DP_TRANS_P0_FLDMASK                                  0xf00
#define IRQ_FORCE_51_DP_TRANS_P0_FLDMASK_POS                              8
#define IRQ_FORCE_51_DP_TRANS_P0_FLDMASK_LEN                              4

#define IRQ_STATUS_51_DP_TRANS_P0_FLDMASK                                 0xf000
#define IRQ_STATUS_51_DP_TRANS_P0_FLDMASK_POS                             12
#define IRQ_STATUS_51_DP_TRANS_P0_FLDMASK_LEN                             4

#define REG_3420_DP_TRANS_P0                                              (0x3420)
#define HPD_STATUS_DP_TRANS_P0_FLDMASK                                    0x1
#define HPD_STATUS_DP_TRANS_P0_FLDMASK_POS                                0
#define HPD_STATUS_DP_TRANS_P0_FLDMASK_LEN                                1

#define REG_3424_DP_TRANS_P0 (0x3424)
#define IDLE_PATTERN_VBID_VALUE_DP_TRANS_P0_FLDMASK                       0xff
#define IDLE_PATTERN_VBID_VALUE_DP_TRANS_P0_FLDMASK_POS                   0
#define IDLE_PATTERN_VBID_VALUE_DP_TRANS_P0_FLDMASK_LEN                   8
#define IDLE_PATTERN_EN_DP_TRANS_P0_FLDMASK                               0x100
#define IDLE_PATTERN_EN_DP_TRANS_P0_FLDMASK_POS                           8
#define IDLE_PATTERN_EN_DP_TRANS_P0_FLDMASK_LEN                           1
#define REG_3428_DP_TRANS_P0                                              (0x3428)
#define POST_MISC_BIT_REVERSE_EN_LANE0_DP_TRANS_P0_FLDMASK                0x1
#define POST_MISC_BIT_REVERSE_EN_LANE0_DP_TRANS_P0_FLDMASK_POS            0
#define POST_MISC_BIT_REVERSE_EN_LANE0_DP_TRANS_P0_FLDMASK_LEN            1

#define POST_MISC_BIT_REVERSE_EN_LANE1_DP_TRANS_P0_FLDMASK                0x2
#define POST_MISC_BIT_REVERSE_EN_LANE1_DP_TRANS_P0_FLDMASK_POS            1
#define POST_MISC_BIT_REVERSE_EN_LANE1_DP_TRANS_P0_FLDMASK_LEN            1

#define POST_MISC_BIT_REVERSE_EN_LANE2_DP_TRANS_P0_FLDMASK                0x4
#define POST_MISC_BIT_REVERSE_EN_LANE2_DP_TRANS_P0_FLDMASK_POS            2
#define POST_MISC_BIT_REVERSE_EN_LANE2_DP_TRANS_P0_FLDMASK_LEN            1

#define POST_MISC_BIT_REVERSE_EN_LANE3_DP_TRANS_P0_FLDMASK                0x8
#define POST_MISC_BIT_REVERSE_EN_LANE3_DP_TRANS_P0_FLDMASK_POS            3
#define POST_MISC_BIT_REVERSE_EN_LANE3_DP_TRANS_P0_FLDMASK_LEN            1

#define POST_MISC_PN_SWAP_EN_LANE0_DP_TRANS_P0_FLDMASK                    0x10
#define POST_MISC_PN_SWAP_EN_LANE0_DP_TRANS_P0_FLDMASK_POS                4
#define POST_MISC_PN_SWAP_EN_LANE0_DP_TRANS_P0_FLDMASK_LEN                1

#define POST_MISC_PN_SWAP_EN_LANE1_DP_TRANS_P0_FLDMASK                    0x20
#define POST_MISC_PN_SWAP_EN_LANE1_DP_TRANS_P0_FLDMASK_POS                5
#define POST_MISC_PN_SWAP_EN_LANE1_DP_TRANS_P0_FLDMASK_LEN                1

#define POST_MISC_PN_SWAP_EN_LANE2_DP_TRANS_P0_FLDMASK                    0x40
#define POST_MISC_PN_SWAP_EN_LANE2_DP_TRANS_P0_FLDMASK_POS                6
#define POST_MISC_PN_SWAP_EN_LANE2_DP_TRANS_P0_FLDMASK_LEN                1

#define POST_MISC_PN_SWAP_EN_LANE3_DP_TRANS_P0_FLDMASK                    0x80
#define POST_MISC_PN_SWAP_EN_LANE3_DP_TRANS_P0_FLDMASK_POS                7
#define POST_MISC_PN_SWAP_EN_LANE3_DP_TRANS_P0_FLDMASK_LEN                1

#define POST_MISC_DATA_SWAP_EN_LANE0_DP_TRANS_P0_FLDMASK                  0x100
#define POST_MISC_DATA_SWAP_EN_LANE0_DP_TRANS_P0_FLDMASK_POS              8
#define POST_MISC_DATA_SWAP_EN_LANE0_DP_TRANS_P0_FLDMASK_LEN              1

#define POST_MISC_DATA_SWAP_EN_LANE1_DP_TRANS_P0_FLDMASK                  0x200
#define POST_MISC_DATA_SWAP_EN_LANE1_DP_TRANS_P0_FLDMASK_POS              9
#define POST_MISC_DATA_SWAP_EN_LANE1_DP_TRANS_P0_FLDMASK_LEN              1

#define POST_MISC_DATA_SWAP_EN_LANE2_DP_TRANS_P0_FLDMASK                  0x400
#define POST_MISC_DATA_SWAP_EN_LANE2_DP_TRANS_P0_FLDMASK_POS              10
#define POST_MISC_DATA_SWAP_EN_LANE2_DP_TRANS_P0_FLDMASK_LEN              1

#define POST_MISC_DATA_SWAP_EN_LANE3_DP_TRANS_P0_FLDMASK                  0x800
#define POST_MISC_DATA_SWAP_EN_LANE3_DP_TRANS_P0_FLDMASK_POS              11
#define POST_MISC_DATA_SWAP_EN_LANE3_DP_TRANS_P0_FLDMASK_LEN              1

#define REG_342C_DP_TRANS_P0                                              (0x342C)
#define XTAL_FREQ_DP_TRANS_P0_FLDMASK                                     0xff
#define XTAL_FREQ_DP_TRANS_P0_FLDMASK_POS                                 0
#define XTAL_FREQ_DP_TRANS_P0_FLDMASK_LEN                                 8

#define REG_3430_DP_TRANS_P0                                              (0x3430)
#define HPD_INT_THD_ECO_DP_TRANS_P0_FLDMASK                               0x3
#define HPD_INT_THD_ECO_DP_TRANS_P0_FLDMASK_POS                           0
#define HPD_INT_THD_ECO_DP_TRANS_P0_FLDMASK_LEN                           2
#define REG_3434_DP_TRANS_P0 (0x3434)
#define OUT_ADAPTER_MODE_DP_TRANS_P0_FLDMASK                              0x1
#define OUT_ADAPTER_MODE_DP_TRANS_P0_FLDMASK_POS                          0
#define OUT_ADAPTER_MODE_DP_TRANS_P0_FLDMASK_LEN                          1
#define IN_ADAPTER_MODE_DP_TRANS_P0_FLDMASK                               0x2
#define IN_ADAPTER_MODE_DP_TRANS_P0_FLDMASK_POS                           1
#define IN_ADAPTER_MODE_DP_TRANS_P0_FLDMASK_LEN                           1
#define MST_OV_EN_DP_TRANS_P0_FLDMASK                                     0x4
#define MST_OV_EN_DP_TRANS_P0_FLDMASK_POS                                 2
#define MST_OV_EN_DP_TRANS_P0_FLDMASK_LEN                                 1
#define LANE_NUM_OV_EN_DP_TRANS_P0_FLDMASK                                0x8
#define LANE_NUM_OV_EN_DP_TRANS_P0_FLDMASK_POS                            3
#define LANE_NUM_OV_EN_DP_TRANS_P0_FLDMASK_LEN                            1
#define TRAINING_PATTERN_OV_EN_DP_TRANS_P0_FLDMASK                        0x10
#define TRAINING_PATTERN_OV_EN_DP_TRANS_P0_FLDMASK_POS                    4
#define TRAINING_PATTERN_OV_EN_DP_TRANS_P0_FLDMASK_LEN                    1

#define REG_3440_DP_TRANS_P0                                              (0x3440)
#define PGM_PAT_EN_DP_TRANS_P0_FLDMASK                                    0xf
#define PGM_PAT_EN_DP_TRANS_P0_FLDMASK_POS                                0
#define PGM_PAT_EN_DP_TRANS_P0_FLDMASK_LEN                                4

#define PGM_PAT_SEL_L0_DP_TRANS_P0_FLDMASK                                0x70
#define PGM_PAT_SEL_L0_DP_TRANS_P0_FLDMASK_POS                            4
#define PGM_PAT_SEL_L0_DP_TRANS_P0_FLDMASK_LEN                            3

#define PGM_PAT_SEL_L1_DP_TRANS_P0_FLDMASK                                0x700
#define PGM_PAT_SEL_L1_DP_TRANS_P0_FLDMASK_POS                            8
#define PGM_PAT_SEL_L1_DP_TRANS_P0_FLDMASK_LEN                            3

#define PGM_PAT_SEL_L2_DP_TRANS_P0_FLDMASK                                0x7000
#define PGM_PAT_SEL_L2_DP_TRANS_P0_FLDMASK_POS                            12
#define PGM_PAT_SEL_L2_DP_TRANS_P0_FLDMASK_LEN                            3

#define REG_3444_DP_TRANS_P0                                              (0x3444)
#define PGM_PAT_SEL_L3_DP_TRANS_P0_FLDMASK                                0x7
#define PGM_PAT_SEL_L3_DP_TRANS_P0_FLDMASK_POS                            0
#define PGM_PAT_SEL_L3_DP_TRANS_P0_FLDMASK_LEN                            3

#define PRBS_EN_DP_TRANS_P0_FLDMASK                                       0x8
#define PRBS_EN_DP_TRANS_P0_FLDMASK_POS                                   3
#define PRBS_EN_DP_TRANS_P0_FLDMASK_LEN                                   1

#define REG_3448_DP_TRANS_P0                                              (0x3448)
#define PGM_PAT_L0_0_DP_TRANS_P0_FLDMASK                                  0xffff
#define PGM_PAT_L0_0_DP_TRANS_P0_FLDMASK_POS                              0
#define PGM_PAT_L0_0_DP_TRANS_P0_FLDMASK_LEN                              16

#define REG_344C_DP_TRANS_P0                                              (0x344C)
#define PGM_PAT_L0_1_DP_TRANS_P0_FLDMASK                                  0xffff
#define PGM_PAT_L0_1_DP_TRANS_P0_FLDMASK_POS                              0
#define PGM_PAT_L0_1_DP_TRANS_P0_FLDMASK_LEN                              16

#define REG_3450_DP_TRANS_P0                                              (0x3450)
#define PGM_PAT_L0_2_DP_TRANS_P0_FLDMASK                                  0xff
#define PGM_PAT_L0_2_DP_TRANS_P0_FLDMASK_POS                              0
#define PGM_PAT_L0_2_DP_TRANS_P0_FLDMASK_LEN                              8

#define REG_3454_DP_TRANS_P0                                              (0x3454)
#define PGM_PAT_L1_0_DP_TRANS_P0_FLDMASK                                  0xffff
#define PGM_PAT_L1_0_DP_TRANS_P0_FLDMASK_POS                              0
#define PGM_PAT_L1_0_DP_TRANS_P0_FLDMASK_LEN                              16

#define REG_3458_DP_TRANS_P0                                              (0x3458)
#define PGM_PAT_L1_1_DP_TRANS_P0_FLDMASK                                  0xffff
#define PGM_PAT_L1_1_DP_TRANS_P0_FLDMASK_POS                              0
#define PGM_PAT_L1_1_DP_TRANS_P0_FLDMASK_LEN                              16

#define REG_345C_DP_TRANS_P0                                              (0x345C)
#define PGM_PAT_L1_2_DP_TRANS_P0_FLDMASK                                  0xff
#define PGM_PAT_L1_2_DP_TRANS_P0_FLDMASK_POS                              0
#define PGM_PAT_L1_2_DP_TRANS_P0_FLDMASK_LEN                              8

#define REG_3460_DP_TRANS_P0                                              (0x3460)
#define PGM_PAT_L2_0_DP_TRANS_P0_FLDMASK                                  0xffff
#define PGM_PAT_L2_0_DP_TRANS_P0_FLDMASK_POS                              0
#define PGM_PAT_L2_0_DP_TRANS_P0_FLDMASK_LEN                              16

#define REG_3464_DP_TRANS_P0                                              (0x3464)
#define PGM_PAT_L2_1_DP_TRANS_P0_FLDMASK                                  0xffff
#define PGM_PAT_L2_1_DP_TRANS_P0_FLDMASK_POS                              0
#define PGM_PAT_L2_1_DP_TRANS_P0_FLDMASK_LEN                              16

#define REG_3468_DP_TRANS_P0                                              (0x3468)
#define PGM_PAT_L2_2_DP_TRANS_P0_FLDMASK                                  0xff
#define PGM_PAT_L2_2_DP_TRANS_P0_FLDMASK_POS                              0
#define PGM_PAT_L2_2_DP_TRANS_P0_FLDMASK_LEN                              8

#define REG_346C_DP_TRANS_P0                                              (0x346C)
#define PGM_PAT_L3_0_DP_TRANS_P0_FLDMASK                                  0xffff
#define PGM_PAT_L3_0_DP_TRANS_P0_FLDMASK_POS                              0
#define PGM_PAT_L3_0_DP_TRANS_P0_FLDMASK_LEN                              16

#define REG_3470_DP_TRANS_P0                                              (0x3470)
#define PGM_PAT_L3_1_DP_TRANS_P0_FLDMASK                                  0xffff
#define PGM_PAT_L3_1_DP_TRANS_P0_FLDMASK_POS                              0
#define PGM_PAT_L3_1_DP_TRANS_P0_FLDMASK_LEN                              16

#define REG_3474_DP_TRANS_P0                                              (0x3474)
#define PGM_PAT_L3_2_DP_TRANS_P0_FLDMASK                                  0xff
#define PGM_PAT_L3_2_DP_TRANS_P0_FLDMASK_POS                              0
#define PGM_PAT_L3_2_DP_TRANS_P0_FLDMASK_LEN                              8

#define REG_3478_DP_TRANS_P0                                              (0x3478)
#define CP2520_PATTERN1_DP_TRANS_P0_FLDMASK                               0x1
#define CP2520_PATTERN1_DP_TRANS_P0_FLDMASK_POS                           0
#define CP2520_PATTERN1_DP_TRANS_P0_FLDMASK_LEN                           1

#define CP2520_PATTERN2_DP_TRANS_P0_FLDMASK                               0x2
#define CP2520_PATTERN2_DP_TRANS_P0_FLDMASK_POS                           1
#define CP2520_PATTERN2_DP_TRANS_P0_FLDMASK_LEN                           1

#define CP2520_PATTERN1_KCODE_ERROR_LANE0_DP_TRANS_P0_FLDMASK             0x10
#define CP2520_PATTERN1_KCODE_ERROR_LANE0_DP_TRANS_P0_FLDMASK_POS         4
#define CP2520_PATTERN1_KCODE_ERROR_LANE0_DP_TRANS_P0_FLDMASK_LEN         1

#define CP2520_PATTERN1_KCODE_ERROR_LANE1_DP_TRANS_P0_FLDMASK             0x20
#define CP2520_PATTERN1_KCODE_ERROR_LANE1_DP_TRANS_P0_FLDMASK_POS         5
#define CP2520_PATTERN1_KCODE_ERROR_LANE1_DP_TRANS_P0_FLDMASK_LEN         1

#define CP2520_PATTERN1_KCODE_ERROR_LANE2_DP_TRANS_P0_FLDMASK             0x40
#define CP2520_PATTERN1_KCODE_ERROR_LANE2_DP_TRANS_P0_FLDMASK_POS         6
#define CP2520_PATTERN1_KCODE_ERROR_LANE2_DP_TRANS_P0_FLDMASK_LEN         1

#define CP2520_PATTERN1_KCODE_ERROR_LANE3_DP_TRANS_P0_FLDMASK             0x80
#define CP2520_PATTERN1_KCODE_ERROR_LANE3_DP_TRANS_P0_FLDMASK_POS         7
#define CP2520_PATTERN1_KCODE_ERROR_LANE3_DP_TRANS_P0_FLDMASK_LEN         1

#define CP2520_PATTERN1_DCODE_ERROR_LANE0_DP_TRANS_P0_FLDMASK             0x100
#define CP2520_PATTERN1_DCODE_ERROR_LANE0_DP_TRANS_P0_FLDMASK_POS         8
#define CP2520_PATTERN1_DCODE_ERROR_LANE0_DP_TRANS_P0_FLDMASK_LEN         1

#define CP2520_PATTERN1_DCODE_ERROR_LANE1_DP_TRANS_P0_FLDMASK             0x200
#define CP2520_PATTERN1_DCODE_ERROR_LANE1_DP_TRANS_P0_FLDMASK_POS         9
#define CP2520_PATTERN1_DCODE_ERROR_LANE1_DP_TRANS_P0_FLDMASK_LEN         1

#define CP2520_PATTERN1_DCODE_ERROR_LANE2_DP_TRANS_P0_FLDMASK             0x400
#define CP2520_PATTERN1_DCODE_ERROR_LANE2_DP_TRANS_P0_FLDMASK_POS         10
#define CP2520_PATTERN1_DCODE_ERROR_LANE2_DP_TRANS_P0_FLDMASK_LEN         1

#define CP2520_PATTERN1_DCODE_ERROR_LANE3_DP_TRANS_P0_FLDMASK             0x800
#define CP2520_PATTERN1_DCODE_ERROR_LANE3_DP_TRANS_P0_FLDMASK_POS         11
#define CP2520_PATTERN1_DCODE_ERROR_LANE3_DP_TRANS_P0_FLDMASK_LEN         1

#define REG_347C_DP_TRANS_P0                                              (0x347C)
#define CP2520_PATTERN2_KCODE_ERROR_LANE0_DP_TRANS_P0_FLDMASK             0x1
#define CP2520_PATTERN2_KCODE_ERROR_LANE0_DP_TRANS_P0_FLDMASK_POS         0
#define CP2520_PATTERN2_KCODE_ERROR_LANE0_DP_TRANS_P0_FLDMASK_LEN         1

#define CP2520_PATTERN2_KCODE_ERROR_LANE1_DP_TRANS_P0_FLDMASK             0x2
#define CP2520_PATTERN2_KCODE_ERROR_LANE1_DP_TRANS_P0_FLDMASK_POS         1
#define CP2520_PATTERN2_KCODE_ERROR_LANE1_DP_TRANS_P0_FLDMASK_LEN         1

#define CP2520_PATTERN2_KCODE_ERROR_LANE2_DP_TRANS_P0_FLDMASK             0x4
#define CP2520_PATTERN2_KCODE_ERROR_LANE2_DP_TRANS_P0_FLDMASK_POS         2
#define CP2520_PATTERN2_KCODE_ERROR_LANE2_DP_TRANS_P0_FLDMASK_LEN         1

#define CP2520_PATTERN2_KCODE_ERROR_LANE3_DP_TRANS_P0_FLDMASK             0x8
#define CP2520_PATTERN2_KCODE_ERROR_LANE3_DP_TRANS_P0_FLDMASK_POS         3
#define CP2520_PATTERN2_KCODE_ERROR_LANE3_DP_TRANS_P0_FLDMASK_LEN         1

#define CP2520_PATTERN2_DCODE_ERROR_LANE0_DP_TRANS_P0_FLDMASK             0x10
#define CP2520_PATTERN2_DCODE_ERROR_LANE0_DP_TRANS_P0_FLDMASK_POS         4
#define CP2520_PATTERN2_DCODE_ERROR_LANE0_DP_TRANS_P0_FLDMASK_LEN         1

#define CP2520_PATTERN2_DCODE_ERROR_LANE1_DP_TRANS_P0_FLDMASK             0x20
#define CP2520_PATTERN2_DCODE_ERROR_LANE1_DP_TRANS_P0_FLDMASK_POS         5
#define CP2520_PATTERN2_DCODE_ERROR_LANE1_DP_TRANS_P0_FLDMASK_LEN         1

#define CP2520_PATTERN2_DCODE_ERROR_LANE2_DP_TRANS_P0_FLDMASK             0x40
#define CP2520_PATTERN2_DCODE_ERROR_LANE2_DP_TRANS_P0_FLDMASK_POS         6
#define CP2520_PATTERN2_DCODE_ERROR_LANE2_DP_TRANS_P0_FLDMASK_LEN         1

#define CP2520_PATTERN2_DCODE_ERROR_LANE3_DP_TRANS_P0_FLDMASK             0x80
#define CP2520_PATTERN2_DCODE_ERROR_LANE3_DP_TRANS_P0_FLDMASK_POS         7
#define CP2520_PATTERN2_DCODE_ERROR_LANE3_DP_TRANS_P0_FLDMASK_LEN         1

#define CP2520_PATTERN3_KCODE_ERROR_LANE0_DP_TRANS_P0_FLDMASK             0x100
#define CP2520_PATTERN3_KCODE_ERROR_LANE0_DP_TRANS_P0_FLDMASK_POS         8
#define CP2520_PATTERN3_KCODE_ERROR_LANE0_DP_TRANS_P0_FLDMASK_LEN         1

#define CP2520_PATTERN3_KCODE_ERROR_LANE1_DP_TRANS_P0_FLDMASK             0x200
#define CP2520_PATTERN3_KCODE_ERROR_LANE1_DP_TRANS_P0_FLDMASK_POS         9
#define CP2520_PATTERN3_KCODE_ERROR_LANE1_DP_TRANS_P0_FLDMASK_LEN         1

#define CP2520_PATTERN3_KCODE_ERROR_LANE2_DP_TRANS_P0_FLDMASK             0x400
#define CP2520_PATTERN3_KCODE_ERROR_LANE2_DP_TRANS_P0_FLDMASK_POS         10
#define CP2520_PATTERN3_KCODE_ERROR_LANE2_DP_TRANS_P0_FLDMASK_LEN         1

#define CP2520_PATTERN3_KCODE_ERROR_LANE3_DP_TRANS_P0_FLDMASK             0x800
#define CP2520_PATTERN3_KCODE_ERROR_LANE3_DP_TRANS_P0_FLDMASK_POS         11
#define CP2520_PATTERN3_KCODE_ERROR_LANE3_DP_TRANS_P0_FLDMASK_LEN         1

#define CP2520_PATTERN3_DCODE_ERROR_LANE0_DP_TRANS_P0_FLDMASK             0x1000
#define CP2520_PATTERN3_DCODE_ERROR_LANE0_DP_TRANS_P0_FLDMASK_POS         12
#define CP2520_PATTERN3_DCODE_ERROR_LANE0_DP_TRANS_P0_FLDMASK_LEN         1

#define CP2520_PATTERN3_DCODE_ERROR_LANE1_DP_TRANS_P0_FLDMASK             0x2000
#define CP2520_PATTERN3_DCODE_ERROR_LANE1_DP_TRANS_P0_FLDMASK_POS         13
#define CP2520_PATTERN3_DCODE_ERROR_LANE1_DP_TRANS_P0_FLDMASK_LEN         1

#define CP2520_PATTERN3_DCODE_ERROR_LANE2_DP_TRANS_P0_FLDMASK             0x4000
#define CP2520_PATTERN3_DCODE_ERROR_LANE2_DP_TRANS_P0_FLDMASK_POS         14
#define CP2520_PATTERN3_DCODE_ERROR_LANE2_DP_TRANS_P0_FLDMASK_LEN         1

#define CP2520_PATTERN3_DCODE_ERROR_LANE3_DP_TRANS_P0_FLDMASK             0x8000
#define CP2520_PATTERN3_DCODE_ERROR_LANE3_DP_TRANS_P0_FLDMASK_POS         15
#define CP2520_PATTERN3_DCODE_ERROR_LANE3_DP_TRANS_P0_FLDMASK_LEN         1

#define REG_3480_DP_TRANS_P0                                              (0x3480)
#define DP_EN_DP_TRANS_P0_FLDMASK                                         0x1
#define DP_EN_DP_TRANS_P0_FLDMASK_POS                                     0
#define DP_EN_DP_TRANS_P0_FLDMASK_LEN                                     1

#define HDCP_CAPABLE_DP_TRANS_P0_FLDMASK                                  0x2
#define HDCP_CAPABLE_DP_TRANS_P0_FLDMASK_POS                              1
#define HDCP_CAPABLE_DP_TRANS_P0_FLDMASK_LEN                              1

#define SELECT_INTERNAL_AN_DP_TRANS_P0_FLDMASK                            0x4
#define SELECT_INTERNAL_AN_DP_TRANS_P0_FLDMASK_POS                        2
#define SELECT_INTERNAL_AN_DP_TRANS_P0_FLDMASK_LEN                        1

#define AN_FREERUN_DP_TRANS_P0_FLDMASK                                    0x8
#define AN_FREERUN_DP_TRANS_P0_FLDMASK_POS                                3
#define AN_FREERUN_DP_TRANS_P0_FLDMASK_LEN                                1

#define KM_GENERATED_DP_TRANS_P0_FLDMASK                                  0x10
#define KM_GENERATED_DP_TRANS_P0_FLDMASK_POS                              4
#define KM_GENERATED_DP_TRANS_P0_FLDMASK_LEN                              1

#define HDCP_MST_TYPE_UPDATE_DP_TRANS_P0_FLDMASK                          0x20
#define HDCP_MST_TYPE_UPDATE_DP_TRANS_P0_FLDMASK_POS                      5
#define HDCP_MST_TYPE_UPDATE_DP_TRANS_P0_FLDMASK_LEN                      1
#define HDCP_MST_TIMESLOT_UPDATE_DP_TRANS_P0_FLDMASK                      0x40
#define HDCP_MST_TIMESLOT_UPDATE_DP_TRANS_P0_FLDMASK_POS                  6
#define HDCP_MST_TIMESLOT_UPDATE_DP_TRANS_P0_FLDMASK_LEN                  1
#define HDCP_MST_TIMESLOT_BIT0_UPDATE_DP_TRANS_P0_FLDMASK                 0x80
#define HDCP_MST_TIMESLOT_BIT0_UPDATE_DP_TRANS_P0_FLDMASK_POS             7
#define HDCP_MST_TIMESLOT_BIT0_UPDATE_DP_TRANS_P0_FLDMASK_LEN             1
#define REQ_BLOCK_CIPHER_AUTH_DP_TRANS_P0_FLDMASK                         0x1000
#define REQ_BLOCK_CIPHER_AUTH_DP_TRANS_P0_FLDMASK_POS                     12
#define REQ_BLOCK_CIPHER_AUTH_DP_TRANS_P0_FLDMASK_LEN                     1

#define HDCP_1LANE_SEL_DP_TRANS_P0_FLDMASK                                0x2000
#define HDCP_1LANE_SEL_DP_TRANS_P0_FLDMASK_POS                            13
#define HDCP_1LANE_SEL_DP_TRANS_P0_FLDMASK_LEN                            1

#define HDCP_24LANE_SEL_DP_TRANS_P0_FLDMASK                               0x4000
#define HDCP_24LANE_SEL_DP_TRANS_P0_FLDMASK_POS                           14
#define HDCP_24LANE_SEL_DP_TRANS_P0_FLDMASK_LEN                           1

#define MST_EN_DP_TRANS_P0_FLDMASK                                        0x8000
#define MST_EN_DP_TRANS_P0_FLDMASK_POS                                    15
#define MST_EN_DP_TRANS_P0_FLDMASK_LEN                                    1

#define REG_34A4_DP_TRANS_P0                                              (0x34A4)
#define EN_COPY_2LANE_MSA_DP_TRANS_P0_FLDMASK                             0x1
#define EN_COPY_2LANE_MSA_DP_TRANS_P0_FLDMASK_POS                         0
#define EN_COPY_2LANE_MSA_DP_TRANS_P0_FLDMASK_LEN                         1

#define EN_COPY_4LANE_MSA_DP_TRANS_P0_FLDMASK                             0x2
#define EN_COPY_4LANE_MSA_DP_TRANS_P0_FLDMASK_POS                         1
#define EN_COPY_4LANE_MSA_DP_TRANS_P0_FLDMASK_LEN                         1

#define LANE_NUM_DP_TRANS_P0_FLDMASK                                      0xc
#define LANE_NUM_DP_TRANS_P0_FLDMASK_POS                                  2
#define LANE_NUM_DP_TRANS_P0_FLDMASK_LEN                                  2

#define HDCP22_AUTH_DONE_DP_TRANS_P0_FLDMASK                              0x10
#define HDCP22_AUTH_DONE_DP_TRANS_P0_FLDMASK_POS                          4
#define HDCP22_AUTH_DONE_DP_TRANS_P0_FLDMASK_LEN                          1

#define DISCARD_UNUSED_CIPHER_DP_TRANS_P0_FLDMASK                         0x20
#define DISCARD_UNUSED_CIPHER_DP_TRANS_P0_FLDMASK_POS                     5
#define DISCARD_UNUSED_CIPHER_DP_TRANS_P0_FLDMASK_LEN                     1

#define HDCP22_CIPHER_REVERSE_DP_TRANS_P0_FLDMASK                         0x40
#define HDCP22_CIPHER_REVERSE_DP_TRANS_P0_FLDMASK_POS                     6
#define HDCP22_CIPHER_REVERSE_DP_TRANS_P0_FLDMASK_LEN                     1

#define MST_DELAY_CYCLE_FLAG_SEL_DP_TRANS_P0_FLDMASK                      0x80
#define MST_DELAY_CYCLE_FLAG_SEL_DP_TRANS_P0_FLDMASK_POS                  7
#define MST_DELAY_CYCLE_FLAG_SEL_DP_TRANS_P0_FLDMASK_LEN                  1

#define TEST_CONFIG_HDCP22_DP_TRANS_P0_FLDMASK                            0xf00
#define TEST_CONFIG_HDCP22_DP_TRANS_P0_FLDMASK_POS                        8
#define TEST_CONFIG_HDCP22_DP_TRANS_P0_FLDMASK_LEN                        4

#define R0_AVAILABLE_DP_TRANS_P0_FLDMASK                                  0x1000
#define R0_AVAILABLE_DP_TRANS_P0_FLDMASK_POS                              12
#define R0_AVAILABLE_DP_TRANS_P0_FLDMASK_LEN                              1

#define DPES_TX_HDCP22_DP_TRANS_P0_FLDMASK                                0x2000
#define DPES_TX_HDCP22_DP_TRANS_P0_FLDMASK_POS                            13
#define DPES_TX_HDCP22_DP_TRANS_P0_FLDMASK_LEN                            1

#define DP_AES_OUT_RDY_L_DP_TRANS_P0_FLDMASK                              0x4000
#define DP_AES_OUT_RDY_L_DP_TRANS_P0_FLDMASK_POS                          14
#define DP_AES_OUT_RDY_L_DP_TRANS_P0_FLDMASK_LEN                          1

#define REPEATER_I_DP_TRANS_P0_FLDMASK                                    0x8000
#define REPEATER_I_DP_TRANS_P0_FLDMASK_POS                                15
#define REPEATER_I_DP_TRANS_P0_FLDMASK_LEN                                1

#define REG_34A8_DP_TRANS_P0                                              (0x34A8)
#define TEST_CONFIG_HDCP13_DP_TRANS_P0_FLDMASK                            0xff00
#define TEST_CONFIG_HDCP13_DP_TRANS_P0_FLDMASK_POS                        8
#define TEST_CONFIG_HDCP13_DP_TRANS_P0_FLDMASK_LEN                        8

#define REG_34D0_DP_TRANS_P0                                              (0x34D0)
#define TX_HDCP22_TYPE_DP_TRANS_P0_FLDMASK                                0xff
#define TX_HDCP22_TYPE_DP_TRANS_P0_FLDMASK_POS                            0
#define TX_HDCP22_TYPE_DP_TRANS_P0_FLDMASK_LEN                            8

#define PIPE_DELAY_EN_CNT_DP_TRANS_P0_FLDMASK                             0xf00
#define PIPE_DELAY_EN_CNT_DP_TRANS_P0_FLDMASK_POS                         8
#define PIPE_DELAY_EN_CNT_DP_TRANS_P0_FLDMASK_LEN                         4

#define PIPE_DELAY_DP_TRANS_P0_FLDMASK                                    0xf000
#define PIPE_DELAY_DP_TRANS_P0_FLDMASK_POS                                12
#define PIPE_DELAY_DP_TRANS_P0_FLDMASK_LEN                                4

#define REG_34D4_DP_TRANS_P0                                              (0x34D4)
#define DP_AES_INCTR_L_0_DP_TRANS_P0_FLDMASK                              0xffff
#define DP_AES_INCTR_L_0_DP_TRANS_P0_FLDMASK_POS                          0
#define DP_AES_INCTR_L_0_DP_TRANS_P0_FLDMASK_LEN                          16

#define REG_34D8_DP_TRANS_P0                                              (0x34D8)
#define DP_AES_INCTR_L_1_DP_TRANS_P0_FLDMASK                              0xffff
#define DP_AES_INCTR_L_1_DP_TRANS_P0_FLDMASK_POS                          0
#define DP_AES_INCTR_L_1_DP_TRANS_P0_FLDMASK_LEN                          16

#define REG_34DC_DP_TRANS_P0                                              (0x34DC)
#define DP_AES_INCTR_L_2_DP_TRANS_P0_FLDMASK                              0xffff
#define DP_AES_INCTR_L_2_DP_TRANS_P0_FLDMASK_POS                          0
#define DP_AES_INCTR_L_2_DP_TRANS_P0_FLDMASK_LEN                          16

#define REG_34E0_DP_TRANS_P0                                              (0x34E0)
#define DP_AES_INCTR_L_3_DP_TRANS_P0_FLDMASK                              0xffff
#define DP_AES_INCTR_L_3_DP_TRANS_P0_FLDMASK_POS                          0
#define DP_AES_INCTR_L_3_DP_TRANS_P0_FLDMASK_LEN                          16

#define REG_34E4_DP_TRANS_P0                                              (0x34E4)
#define HDCP_TYPE_TX_0_DP_TRANS_P0_FLDMASK                                0xffff
#define HDCP_TYPE_TX_0_DP_TRANS_P0_FLDMASK_POS                            0
#define HDCP_TYPE_TX_0_DP_TRANS_P0_FLDMASK_LEN                            16

#define REG_34E8_DP_TRANS_P0                                              (0x34E8)
#define HDCP_TYPE_TX_1_DP_TRANS_P0_FLDMASK                                0xffff
#define HDCP_TYPE_TX_1_DP_TRANS_P0_FLDMASK_POS                            0
#define HDCP_TYPE_TX_1_DP_TRANS_P0_FLDMASK_LEN                            16

#define REG_34EC_DP_TRANS_P0                                              (0x34EC)
#define HDCP_TYPE_TX_2_DP_TRANS_P0_FLDMASK                                0xffff
#define HDCP_TYPE_TX_2_DP_TRANS_P0_FLDMASK_POS                            0
#define HDCP_TYPE_TX_2_DP_TRANS_P0_FLDMASK_LEN                            16

#define REG_34F0_DP_TRANS_P0                                              (0x34F0)
#define HDCP_TYPE_TX_3_DP_TRANS_P0_FLDMASK                                0xffff
#define HDCP_TYPE_TX_3_DP_TRANS_P0_FLDMASK_POS                            0
#define HDCP_TYPE_TX_3_DP_TRANS_P0_FLDMASK_LEN                            16

#define REG_34F4_DP_TRANS_P0                                              (0x34F4)
#define SST_HDCP_TYPE_TX_DP_TRANS_P0_FLDMASK                              0xff
#define SST_HDCP_TYPE_TX_DP_TRANS_P0_FLDMASK_POS                          0
#define SST_HDCP_TYPE_TX_DP_TRANS_P0_FLDMASK_LEN                          8

#define PIPE_OV_VALUE_DP_TRANS_P0_FLDMASK                                 0xf00
#define PIPE_OV_VALUE_DP_TRANS_P0_FLDMASK_POS                             8
#define PIPE_OV_VALUE_DP_TRANS_P0_FLDMASK_LEN                             4

#define PIPE_OV_ENABLE_DP_TRANS_P0_FLDMASK                                0x1000
#define PIPE_OV_ENABLE_DP_TRANS_P0_FLDMASK_POS                            12
#define PIPE_OV_ENABLE_DP_TRANS_P0_FLDMASK_LEN                            1

#define REG_34F8_DP_TRANS_P0                                              (0x34F8)
#define DP_AES_OUT_RDY_H_DP_TRANS_P0_FLDMASK                              0x4000
#define DP_AES_OUT_RDY_H_DP_TRANS_P0_FLDMASK_POS                          14
#define DP_AES_OUT_RDY_H_DP_TRANS_P0_FLDMASK_LEN                          1

#define REG_34FC_DP_TRANS_P0                                              (0x34FC)
#define HDCP_4P_TO_2P_FIFO_RST_CHK_DP_TRANS_P0_FLDMASK                    0xff
#define HDCP_4P_TO_2P_FIFO_RST_CHK_DP_TRANS_P0_FLDMASK_POS                0
#define HDCP_4P_TO_2P_FIFO_RST_CHK_DP_TRANS_P0_FLDMASK_LEN                8

#define HDCP_2P_TO_4P_FIFO_RST_CHK_DP_TRANS_P0_FLDMASK                    0xff00
#define HDCP_2P_TO_4P_FIFO_RST_CHK_DP_TRANS_P0_FLDMASK_POS                8
#define HDCP_2P_TO_4P_FIFO_RST_CHK_DP_TRANS_P0_FLDMASK_LEN                8

#define REG_3500_DP_TRANS_P0                                              (0x3500)
#define DP_AES_INCTR_H_0_DP_TRANS_P0_FLDMASK                              0xffff
#define DP_AES_INCTR_H_0_DP_TRANS_P0_FLDMASK_POS                          0
#define DP_AES_INCTR_H_0_DP_TRANS_P0_FLDMASK_LEN                          16

#define REG_3504_DP_TRANS_P0                                              (0x3504)
#define DP_AES_INCTR_H_1_DP_TRANS_P0_FLDMASK                              0xffff
#define DP_AES_INCTR_H_1_DP_TRANS_P0_FLDMASK_POS                          0
#define DP_AES_INCTR_H_1_DP_TRANS_P0_FLDMASK_LEN                          16

#define REG_3508_DP_TRANS_P0                                              (0x3508)
#define DP_AES_INCTR_H_2_DP_TRANS_P0_FLDMASK                              0xffff
#define DP_AES_INCTR_H_2_DP_TRANS_P0_FLDMASK_POS                          0
#define DP_AES_INCTR_H_2_DP_TRANS_P0_FLDMASK_LEN                          16

#define REG_350C_DP_TRANS_P0                                              (0x350C)
#define DP_AES_INCTR_H_3_DP_TRANS_P0_FLDMASK                              0xffff
#define DP_AES_INCTR_H_3_DP_TRANS_P0_FLDMASK_POS                          0
#define DP_AES_INCTR_H_3_DP_TRANS_P0_FLDMASK_LEN                          16

#define REG_3510_DP_TRANS_P0                                              (0x3510)
#define HDCP22_TYPE_DP_TRANS_P0_FLDMASK                                   0xff
#define HDCP22_TYPE_DP_TRANS_P0_FLDMASK_POS                               0
#define HDCP22_TYPE_DP_TRANS_P0_FLDMASK_LEN                               8

#define REG_3514_DP_TRANS_P0 (0x3514)
#define PSR1_TIME_DP_TRANS_P0_FLDMASK                                     0xf
#define PSR1_TIME_DP_TRANS_P0_FLDMASK_POS                                 0
#define PSR1_TIME_DP_TRANS_P0_FLDMASK_LEN                                 4

#define PSR2_TIME_DP_TRANS_P0_FLDMASK                                     0xf0
#define PSR2_TIME_DP_TRANS_P0_FLDMASK_POS                                 4
#define PSR2_TIME_DP_TRANS_P0_FLDMASK_LEN                                 4

#define PR_TIME_DP_TRANS_P0_FLDMASK                                       0xf00
#define PR_TIME_DP_TRANS_P0_FLDMASK_POS                                   8
#define PR_TIME_DP_TRANS_P0_FLDMASK_LEN                                   4

#define PSR1_TIME_FEC_DP_TRANS_P0_FLDMASK                                 0xf000
#define PSR1_TIME_FEC_DP_TRANS_P0_FLDMASK_POS                             12
#define PSR1_TIME_FEC_DP_TRANS_P0_FLDMASK_LEN                             4

#define REG_3518_DP_TRANS_P0 (0x3518)
#define PSR2_TIME_FEC_DP_TRANS_P0_FLDMASK                                 0xf
#define PSR2_TIME_FEC_DP_TRANS_P0_FLDMASK_POS                             0
#define PSR2_TIME_FEC_DP_TRANS_P0_FLDMASK_LEN                             4

#define PR_TIME_FEC_DP_TRANS_P0_FLDMASK                                   0xf0
#define PR_TIME_FEC_DP_TRANS_P0_FLDMASK_POS                               4
#define PR_TIME_FEC_DP_TRANS_P0_FLDMASK_LEN                               4

#define PSR1_SCRB_TIME_DP_TRANS_P0_FLDMASK                                0xf00
#define PSR1_SCRB_TIME_DP_TRANS_P0_FLDMASK_POS                            8
#define PSR1_SCRB_TIME_DP_TRANS_P0_FLDMASK_LEN                            4

#define PSR2_SCRB_TIME_DP_TRANS_P0_FLDMASK                                0xf000
#define PSR2_SCRB_TIME_DP_TRANS_P0_FLDMASK_POS                            12
#define PSR2_SCRB_TIME_DP_TRANS_P0_FLDMASK_LEN                            4

#define REG_351C_DP_TRANS_P0 (0x351C)
#define PR_SCRB_TIME_DP_TRANS_P0_FLDMASK                                  0xf
#define PR_SCRB_TIME_DP_TRANS_P0_FLDMASK_POS                              0
#define PR_SCRB_TIME_DP_TRANS_P0_FLDMASK_LEN                              4

#define REG_3520_DP_TRANS_P0 (0x3520)
#define SLEEP_KCODE_1_DP_TRANS_P0_FLDMASK                                 0xff
#define SLEEP_KCODE_1_DP_TRANS_P0_FLDMASK_POS                             0
#define SLEEP_KCODE_1_DP_TRANS_P0_FLDMASK_LEN                             8

#define SLEEP_KCODE_2_DP_TRANS_P0_FLDMASK                                 0xff00
#define SLEEP_KCODE_2_DP_TRANS_P0_FLDMASK_POS                             8
#define SLEEP_KCODE_2_DP_TRANS_P0_FLDMASK_LEN                             8

#define REG_3524_DP_TRANS_P0 (0x3524)
#define SLEEP_KCODE_3_DP_TRANS_P0_FLDMASK                                 0xff
#define SLEEP_KCODE_3_DP_TRANS_P0_FLDMASK_POS                             0
#define SLEEP_KCODE_3_DP_TRANS_P0_FLDMASK_LEN                             8

#define SLEEP_KCODE_4_DP_TRANS_P0_FLDMASK                                 0xff00
#define SLEEP_KCODE_4_DP_TRANS_P0_FLDMASK_POS                             8
#define SLEEP_KCODE_4_DP_TRANS_P0_FLDMASK_LEN                             8

#define REG_3528_DP_TRANS_P0 (0x3528)
#define SLEEP_KCODE_5_DP_TRANS_P0_FLDMASK                                 0xff
#define SLEEP_KCODE_5_DP_TRANS_P0_FLDMASK_POS                             0
#define SLEEP_KCODE_5_DP_TRANS_P0_FLDMASK_LEN                             8

#define SLEEP_KCODE_6_DP_TRANS_P0_FLDMASK                                 0xff00
#define SLEEP_KCODE_6_DP_TRANS_P0_FLDMASK_POS                             8
#define SLEEP_KCODE_6_DP_TRANS_P0_FLDMASK_LEN                             8

#define REG_352C_DP_TRANS_P0 (0x352C)
#define SLEEP_KCODE_7_DP_TRANS_P0_FLDMASK                                 0xff
#define SLEEP_KCODE_7_DP_TRANS_P0_FLDMASK_POS                             0
#define SLEEP_KCODE_7_DP_TRANS_P0_FLDMASK_LEN                             8

#define SLEEP_KCODE_8_DP_TRANS_P0_FLDMASK                                 0xff00
#define SLEEP_KCODE_8_DP_TRANS_P0_FLDMASK_POS                             8
#define SLEEP_KCODE_8_DP_TRANS_P0_FLDMASK_LEN                             8

#define REG_3530_DP_TRANS_P0 (0x3530)
#define STANDBY_KCODE_1_DP_TRANS_P0_FLDMASK                               0xff
#define STANDBY_KCODE_1_DP_TRANS_P0_FLDMASK_POS                           0
#define STANDBY_KCODE_1_DP_TRANS_P0_FLDMASK_LEN                           8

#define STANDBY_KCODE_2_DP_TRANS_P0_FLDMASK                               0xff00
#define STANDBY_KCODE_2_DP_TRANS_P0_FLDMASK_POS                           8
#define STANDBY_KCODE_2_DP_TRANS_P0_FLDMASK_LEN                           8

#define REG_3534_DP_TRANS_P0 (0x3534)
#define STANDBY_KCODE_3_DP_TRANS_P0_FLDMASK                               0xff
#define STANDBY_KCODE_3_DP_TRANS_P0_FLDMASK_POS                           0
#define STANDBY_KCODE_3_DP_TRANS_P0_FLDMASK_LEN                           8

#define STANDBY_KCODE_4_DP_TRANS_P0_FLDMASK                               0xff00
#define STANDBY_KCODE_4_DP_TRANS_P0_FLDMASK_POS                           8
#define STANDBY_KCODE_4_DP_TRANS_P0_FLDMASK_LEN                           8

#define REG_3538_DP_TRANS_P0 (0x3538)
#define STANDBY_KCODE_5_DP_TRANS_P0_FLDMASK                               0xff
#define STANDBY_KCODE_5_DP_TRANS_P0_FLDMASK_POS                           0
#define STANDBY_KCODE_5_DP_TRANS_P0_FLDMASK_LEN                           8

#define STANDBY_KCODE_6_DP_TRANS_P0_FLDMASK                               0xff00
#define STANDBY_KCODE_6_DP_TRANS_P0_FLDMASK_POS                           8
#define STANDBY_KCODE_6_DP_TRANS_P0_FLDMASK_LEN                           8

#define REG_353C_DP_TRANS_P0 (0x353C)
#define STANDBY_KCODE_7_DP_TRANS_P0_FLDMASK                               0xff
#define STANDBY_KCODE_7_DP_TRANS_P0_FLDMASK_POS                           0
#define STANDBY_KCODE_7_DP_TRANS_P0_FLDMASK_LEN                           8

#define STANDBY_KCODE_8_DP_TRANS_P0_FLDMASK                               0xff00
#define STANDBY_KCODE_8_DP_TRANS_P0_FLDMASK_POS                           8
#define STANDBY_KCODE_8_DP_TRANS_P0_FLDMASK_LEN                           8

#define REG_3540_DP_TRANS_P0 (0x3540)
#define FEC_EN_DP_TRANS_P0_FLDMASK                                        0x1
#define FEC_EN_DP_TRANS_P0_FLDMASK_POS                                    0
#define FEC_EN_DP_TRANS_P0_FLDMASK_LEN                                    1

#define FEC_END_MODE_DP_TRANS_P0_FLDMASK                                  0x6
#define FEC_END_MODE_DP_TRANS_P0_FLDMASK_POS                              1
#define FEC_END_MODE_DP_TRANS_P0_FLDMASK_LEN                              2

#define FEC_CLOCK_EN_MODE_DP_TRANS_P0_FLDMASK                             0x8
#define FEC_CLOCK_EN_MODE_DP_TRANS_P0_FLDMASK_POS                         3
#define FEC_CLOCK_EN_MODE_DP_TRANS_P0_FLDMASK_LEN                         1

#define FEC_FIFO_READ_START_DP_TRANS_P0_FLDMASK                           0xf0
#define FEC_FIFO_READ_START_DP_TRANS_P0_FLDMASK_POS                       4
#define FEC_FIFO_READ_START_DP_TRANS_P0_FLDMASK_LEN                       4

#define FEC_FIFO_UNDER_POINT_DP_TRANS_P0_FLDMASK                          0xf00
#define FEC_FIFO_UNDER_POINT_DP_TRANS_P0_FLDMASK_POS                      8
#define FEC_FIFO_UNDER_POINT_DP_TRANS_P0_FLDMASK_LEN                      4

#define FEC_FIFO_OVER_POINT_DP_TRANS_P0_FLDMASK                           0xf000
#define FEC_FIFO_OVER_POINT_DP_TRANS_P0_FLDMASK_POS                       12
#define FEC_FIFO_OVER_POINT_DP_TRANS_P0_FLDMASK_LEN                       4

#define REG_3544_DP_TRANS_P0                                              (0x3544)
#define FEC_FIFO_RST_DP_TRANS_P0_FLDMASK                                  0x1
#define FEC_FIFO_RST_DP_TRANS_P0_FLDMASK_POS                              0
#define FEC_FIFO_RST_DP_TRANS_P0_FLDMASK_LEN                              1

#define FEC_SUPPORT_DP_TRANS_P0_FLDMASK                                   0x2
#define FEC_SUPPORT_DP_TRANS_P0_FLDMASK_POS                               1
#define FEC_SUPPORT_DP_TRANS_P0_FLDMASK_LEN                               1

#define FEC_PATTERN_NEW_DP_TRANS_P0_FLDMASK                               0x4
#define FEC_PATTERN_NEW_DP_TRANS_P0_FLDMASK_POS                           2
#define FEC_PATTERN_NEW_DP_TRANS_P0_FLDMASK_LEN                           1

#define FEC_INSERT_FIFO_EMPTY_DP_TRANS_P0_FLDMASK                         0x10
#define FEC_INSERT_FIFO_EMPTY_DP_TRANS_P0_FLDMASK_POS                     4
#define FEC_INSERT_FIFO_EMPTY_DP_TRANS_P0_FLDMASK_LEN                     1

#define FEC_INSERT_FIFO_EMPTY_CLR_DP_TRANS_P0_FLDMASK                     0x20
#define FEC_INSERT_FIFO_EMPTY_CLR_DP_TRANS_P0_FLDMASK_POS                 5
#define FEC_INSERT_FIFO_EMPTY_CLR_DP_TRANS_P0_FLDMASK_LEN                 1

#define FEC_INSERT_FIFO_FULL_DP_TRANS_P0_FLDMASK                          0x40
#define FEC_INSERT_FIFO_FULL_DP_TRANS_P0_FLDMASK_POS                      6
#define FEC_INSERT_FIFO_FULL_DP_TRANS_P0_FLDMASK_LEN                      1

#define FEC_INSERT_FIFO_FULL_CLR_DP_TRANS_P0_FLDMASK                      0x80
#define FEC_INSERT_FIFO_FULL_CLR_DP_TRANS_P0_FLDMASK_POS                  7
#define FEC_INSERT_FIFO_FULL_CLR_DP_TRANS_P0_FLDMASK_LEN                  1

#define PARITY_INTERLEAVER_DATA_INVERT_PIPE_SEL_DP_TRANS_P0_FLDMASK       0x700
#define PARITY_INTERLEAVER_DATA_INVERT_PIPE_SEL_DP_TRANS_P0_FLDMASK_POS   8
#define PARITY_INTERLEAVER_DATA_INVERT_PIPE_SEL_DP_TRANS_P0_FLDMASK_LEN   3

#define PAT_INIT_DISPARITY_FEC_DP_TRANS_P0_FLDMASK                        0x800
#define PAT_INIT_DISPARITY_FEC_DP_TRANS_P0_FLDMASK_POS                    11
#define PAT_INIT_DISPARITY_FEC_DP_TRANS_P0_FLDMASK_LEN                    1

#define FEC_PARITY_DATA_LANE_SWAP_DP_TRANS_P0_FLDMASK                     0x1000
#define FEC_PARITY_DATA_LANE_SWAP_DP_TRANS_P0_FLDMASK_POS                 12
#define FEC_PARITY_DATA_LANE_SWAP_DP_TRANS_P0_FLDMASK_LEN                 1

#define FEC_CLOCK_UNDER_MASK_DP_TRANS_P0_FLDMASK                          0x2000
#define FEC_CLOCK_UNDER_MASK_DP_TRANS_P0_FLDMASK_POS                      13
#define FEC_CLOCK_UNDER_MASK_DP_TRANS_P0_FLDMASK_LEN                      1

#define REG_3548_DP_TRANS_P0 (0x3548)
#define FEC_INSERT_SYMBOL_ERROR_CNT_LANE0_DP_TRANS_P0_FLDMASK             0x7
#define FEC_INSERT_SYMBOL_ERROR_CNT_LANE0_DP_TRANS_P0_FLDMASK_POS         0
#define FEC_INSERT_SYMBOL_ERROR_CNT_LANE0_DP_TRANS_P0_FLDMASK_LEN         3

#define FEC_INSERT_SYMBOL_ERROR_LANE0_DP_TRANS_P0_FLDMASK                 0x8
#define FEC_INSERT_SYMBOL_ERROR_LANE0_DP_TRANS_P0_FLDMASK_POS             3
#define FEC_INSERT_SYMBOL_ERROR_LANE0_DP_TRANS_P0_FLDMASK_LEN             1

#define FEC_INSERT_SYMBOL_ERROR_CNT_LANE1_DP_TRANS_P0_FLDMASK             0x70
#define FEC_INSERT_SYMBOL_ERROR_CNT_LANE1_DP_TRANS_P0_FLDMASK_POS         4
#define FEC_INSERT_SYMBOL_ERROR_CNT_LANE1_DP_TRANS_P0_FLDMASK_LEN         3

#define FEC_INSERT_SYMBOL_ERROR_LANE1_DP_TRANS_P0_FLDMASK                 0x80
#define FEC_INSERT_SYMBOL_ERROR_LANE1_DP_TRANS_P0_FLDMASK_POS             7
#define FEC_INSERT_SYMBOL_ERROR_LANE1_DP_TRANS_P0_FLDMASK_LEN             1

#define FEC_INSERT_SYMBOL_ERROR_CNT_LANE2_DP_TRANS_P0_FLDMASK             0x700
#define FEC_INSERT_SYMBOL_ERROR_CNT_LANE2_DP_TRANS_P0_FLDMASK_POS         8
#define FEC_INSERT_SYMBOL_ERROR_CNT_LANE2_DP_TRANS_P0_FLDMASK_LEN         3

#define FEC_INSERT_SYMBOL_ERROR_LANE2_DP_TRANS_P0_FLDMASK                 0x800
#define FEC_INSERT_SYMBOL_ERROR_LANE2_DP_TRANS_P0_FLDMASK_POS             11
#define FEC_INSERT_SYMBOL_ERROR_LANE2_DP_TRANS_P0_FLDMASK_LEN             1

#define FEC_INSERT_SYMBOL_ERROR_CNT_LANE3_DP_TRANS_P0_FLDMASK             0x7000
#define FEC_INSERT_SYMBOL_ERROR_CNT_LANE3_DP_TRANS_P0_FLDMASK_POS         12
#define FEC_INSERT_SYMBOL_ERROR_CNT_LANE3_DP_TRANS_P0_FLDMASK_LEN         3

#define FEC_INSERT_SYMBOL_ERROR_LANE3_DP_TRANS_P0_FLDMASK                 0x8000
#define FEC_INSERT_SYMBOL_ERROR_LANE3_DP_TRANS_P0_FLDMASK_POS             15
#define FEC_INSERT_SYMBOL_ERROR_LANE3_DP_TRANS_P0_FLDMASK_LEN             1

#define REG_354C_DP_TRANS_P0                                              (0x354C)
#define FEC_CP_HIT_LANE0_DP_TRANS_P0_FLDMASK                              0x1
#define FEC_CP_HIT_LANE0_DP_TRANS_P0_FLDMASK_POS                          0
#define FEC_CP_HIT_LANE0_DP_TRANS_P0_FLDMASK_LEN                          1

#define FEC_CP_HIT_LANE1_DP_TRANS_P0_FLDMASK                              0x2
#define FEC_CP_HIT_LANE1_DP_TRANS_P0_FLDMASK_POS                          1
#define FEC_CP_HIT_LANE1_DP_TRANS_P0_FLDMASK_LEN                          1

#define FEC_CP_HIT_LANE2_DP_TRANS_P0_FLDMASK                              0x4
#define FEC_CP_HIT_LANE2_DP_TRANS_P0_FLDMASK_POS                          2
#define FEC_CP_HIT_LANE2_DP_TRANS_P0_FLDMASK_LEN                          1

#define FEC_CP_HIT_LANE3_DP_TRANS_P0_FLDMASK                              0x8
#define FEC_CP_HIT_LANE3_DP_TRANS_P0_FLDMASK_POS                          3
#define FEC_CP_HIT_LANE3_DP_TRANS_P0_FLDMASK_LEN                          1

#define FEC_CP_HIT_CLR_DP_TRANS_P0_FLDMASK                                0x10
#define FEC_CP_HIT_CLR_DP_TRANS_P0_FLDMASK_POS                            4
#define FEC_CP_HIT_CLR_DP_TRANS_P0_FLDMASK_LEN                            1

#define FEC_FIFO_READ_START_BIT4_DP_TRANS_P0_FLDMASK                      0x20
#define FEC_FIFO_READ_START_BIT4_DP_TRANS_P0_FLDMASK_POS                  5
#define FEC_FIFO_READ_START_BIT4_DP_TRANS_P0_FLDMASK_LEN                  1

#define FEC_FIFO_UNDER_POINT_BIT4_DP_TRANS_P0_FLDMASK                     0x40
#define FEC_FIFO_UNDER_POINT_BIT4_DP_TRANS_P0_FLDMASK_POS                 6
#define FEC_FIFO_UNDER_POINT_BIT4_DP_TRANS_P0_FLDMASK_LEN                 1

#define FEC_FIFO_OVER_POINT_BIT4_DP_TRANS_P0_FLDMASK                      0x80
#define FEC_FIFO_OVER_POINT_BIT4_DP_TRANS_P0_FLDMASK_POS                  7
#define FEC_FIFO_OVER_POINT_BIT4_DP_TRANS_P0_FLDMASK_LEN                  1

#define FEC_ENCODE_TOP_TESTBUS_SEL_DP_TRANS_P0_FLDMASK                    0x300
#define FEC_ENCODE_TOP_TESTBUS_SEL_DP_TRANS_P0_FLDMASK_POS                8
#define FEC_ENCODE_TOP_TESTBUS_SEL_DP_TRANS_P0_FLDMASK_LEN                2

#define FEC_INSERT_TOP_TESTBUS_SEL_DP_TRANS_P0_FLDMASK                    0xc00
#define FEC_INSERT_TOP_TESTBUS_SEL_DP_TRANS_P0_FLDMASK_POS                10
#define FEC_INSERT_TOP_TESTBUS_SEL_DP_TRANS_P0_FLDMASK_LEN                2

#define REG_3550_DP_TRANS_P0                                              (0x3550)
#define FEC_INSERT_FIFO_WCNT_DP_TRANS_P0_FLDMASK                          0x1f
#define FEC_INSERT_FIFO_WCNT_DP_TRANS_P0_FLDMASK_POS                      0
#define FEC_INSERT_FIFO_WCNT_DP_TRANS_P0_FLDMASK_LEN                      5

#define FEC_INSERT_FIFO_RCNT_DP_TRANS_P0_FLDMASK                          0x1f00
#define FEC_INSERT_FIFO_RCNT_DP_TRANS_P0_FLDMASK_POS                      8
#define FEC_INSERT_FIFO_RCNT_DP_TRANS_P0_FLDMASK_LEN                      5

#define REG_3554_DP_TRANS_P0                                              (0x3554)
#define FEC_CLK_GATE_DATA_CNT_0_DP_TRANS_P0_FLDMASK                       0x7f
#define FEC_CLK_GATE_DATA_CNT_0_DP_TRANS_P0_FLDMASK_POS                   0
#define FEC_CLK_GATE_DATA_CNT_0_DP_TRANS_P0_FLDMASK_LEN                   7

#define REG_3558_DP_TRANS_P0                                              (0x3558)
#define FEC_CLK_GATE_DATA_CNT_1_0_DP_TRANS_P0_FLDMASK                     0xffff
#define FEC_CLK_GATE_DATA_CNT_1_0_DP_TRANS_P0_FLDMASK_POS                 0
#define FEC_CLK_GATE_DATA_CNT_1_0_DP_TRANS_P0_FLDMASK_LEN                 16

#define REG_355C_DP_TRANS_P0                                              (0x355C)
#define FEC_CLK_GATE_DATA_CNT_1_1_DP_TRANS_P0_FLDMASK                     0x3
#define FEC_CLK_GATE_DATA_CNT_1_1_DP_TRANS_P0_FLDMASK_POS                 0
#define FEC_CLK_GATE_DATA_CNT_1_1_DP_TRANS_P0_FLDMASK_LEN                 2

#define REG_3560_DP_TRANS_P0 (0x3560)
#define FEC_EN_SW_MODE_DP_TRANS_P0_FLDMASK                                0x1
#define FEC_EN_SW_MODE_DP_TRANS_P0_FLDMASK_POS                            0
#define FEC_EN_SW_MODE_DP_TRANS_P0_FLDMASK_LEN                            1

#define FEC_STATE_RST_DP_TRANS_P0_FLDMASK                                 0x2
#define FEC_STATE_RST_DP_TRANS_P0_FLDMASK_POS                             1
#define FEC_STATE_RST_DP_TRANS_P0_FLDMASK_LEN                             1

#define POST_CNT_TIME_DP_TRANS_P0_FLDMASK                                 0x3fc
#define POST_CNT_TIME_DP_TRANS_P0_FLDMASK_POS                             2
#define POST_CNT_TIME_DP_TRANS_P0_FLDMASK_LEN                             8

#define PSR_TPS_OFF_DP_TRANS_P0_FLDMASK                                   0x400
#define PSR_TPS_OFF_DP_TRANS_P0_FLDMASK_POS                               10
#define PSR_TPS_OFF_DP_TRANS_P0_FLDMASK_LEN                               1

#define PSR1_TPS234_SEL_DP_TRANS_P0_FLDMASK                               0x1800
#define PSR1_TPS234_SEL_DP_TRANS_P0_FLDMASK_POS                           11
#define PSR1_TPS234_SEL_DP_TRANS_P0_FLDMASK_LEN                           2

#define REG_3564_DP_TRANS_P0 (0x3564)
#define VBID_DATA_DP_TRANS_P0_FLDMASK                                     0xff
#define VBID_DATA_DP_TRANS_P0_FLDMASK_POS                                 0
#define VBID_DATA_DP_TRANS_P0_FLDMASK_LEN                                 8

#define DUMMY_DATA_DP_TRANS_P0_FLDMASK                                    0xff00
#define DUMMY_DATA_DP_TRANS_P0_FLDMASK_POS                                8
#define DUMMY_DATA_DP_TRANS_P0_FLDMASK_LEN                                8

#define REG_3568_DP_TRANS_P0 (0x3568)
#define AUDIO_M_CODE_DP_TRANS_P0_FLDMASK                                  0xff
#define AUDIO_M_CODE_DP_TRANS_P0_FLDMASK_POS                              0
#define AUDIO_M_CODE_DP_TRANS_P0_FLDMASK_LEN                              8

#define VIDEO_M_CODE_DP_TRANS_P0_FLDMASK                                  0xff00
#define VIDEO_M_CODE_DP_TRANS_P0_FLDMASK_POS                              8
#define VIDEO_M_CODE_DP_TRANS_P0_FLDMASK_LEN                              8

#define REG_356C_DP_TRANS_P0 (0x356C)
#define SR_GEN_THRD_DP_TRANS_P0_FLDMASK                                   0x1ff
#define SR_GEN_THRD_DP_TRANS_P0_FLDMASK_POS                               0
#define SR_GEN_THRD_DP_TRANS_P0_FLDMASK_LEN                               9

#define SR_GEN_CNT_RST_DP_TRANS_P0_FLDMASK                                0x200
#define SR_GEN_CNT_RST_DP_TRANS_P0_FLDMASK_POS                            9
#define SR_GEN_CNT_RST_DP_TRANS_P0_FLDMASK_LEN                            1

#define VIDEO_MUTE_CNT_RST_DP_TRANS_P0_FLDMASK                            0x400
#define VIDEO_MUTE_CNT_RST_DP_TRANS_P0_FLDMASK_POS                        10
#define VIDEO_MUTE_CNT_RST_DP_TRANS_P0_FLDMASK_LEN                        1

#define REG_3570_DP_TRANS_P0 (0x3570)
#define SST_VIDEO_MUTE_CNT_THRD_DP_TRANS_P0_FLDMASK                       0x3fff
#define SST_VIDEO_MUTE_CNT_THRD_DP_TRANS_P0_FLDMASK_POS                   0
#define SST_VIDEO_MUTE_CNT_THRD_DP_TRANS_P0_FLDMASK_LEN                   14

#define REG_3574_DP_TRANS_P0 (0x3574)
#define PSR2_SLEEP_TIMEOUT_VALUE_DP_TRANS_P0_FLDMASK                      0xffff
#define PSR2_SLEEP_TIMEOUT_VALUE_DP_TRANS_P0_FLDMASK_POS                  0
#define PSR2_SLEEP_TIMEOUT_VALUE_DP_TRANS_P0_FLDMASK_LEN                  16

#define REG_3578_DP_TRANS_P0 (0x3578)
#define ALPM_PAT_OW_EN_DP_TRANS_P0_FLDMASK                                0x1
#define ALPM_PAT_OW_EN_DP_TRANS_P0_FLDMASK_POS                            0
#define ALPM_PAT_OW_EN_DP_TRANS_P0_FLDMASK_LEN                            1

#define ALPM_PAT_OW_VALUE_DP_TRANS_P0_FLDMASK                             0x2
#define ALPM_PAT_OW_VALUE_DP_TRANS_P0_FLDMASK_POS                         1
#define ALPM_PAT_OW_VALUE_DP_TRANS_P0_FLDMASK_LEN                         1

#define IDLE_PAT_OW_EN_DP_TRANS_P0_FLDMASK                                0x4
#define IDLE_PAT_OW_EN_DP_TRANS_P0_FLDMASK_POS                            2
#define IDLE_PAT_OW_EN_DP_TRANS_P0_FLDMASK_LEN                            1

#define IDLE_PAT_OW_VALUE_DP_TRANS_P0_FLDMASK                             0x8
#define IDLE_PAT_OW_VALUE_DP_TRANS_P0_FLDMASK_POS                         3
#define IDLE_PAT_OW_VALUE_DP_TRANS_P0_FLDMASK_LEN                         1

#define DUMMY_TIME_DP_TRANS_P0_FLDMASK                                    0xff0
#define DUMMY_TIME_DP_TRANS_P0_FLDMASK_POS                                4
#define DUMMY_TIME_DP_TRANS_P0_FLDMASK_LEN                                8

#define REG_357C_DP_TRANS_P0 (0x357C)
#define PSR_FEC_DELAY_DP_TRANS_P0_FLDMASK                                 0xff
#define PSR_FEC_DELAY_DP_TRANS_P0_FLDMASK_POS                             0
#define PSR_FEC_DELAY_DP_TRANS_P0_FLDMASK_LEN                             8

#define PSR2_ALPM_TIMEOUT_MODE_DP_TRANS_P0_FLDMASK                        0x100
#define PSR2_ALPM_TIMEOUT_MODE_DP_TRANS_P0_FLDMASK_POS                    8
#define PSR2_ALPM_TIMEOUT_MODE_DP_TRANS_P0_FLDMASK_LEN                    1

#define REG_3580_DP_TRANS_P0 (0x3580)
#define DP_TX_TRANS_TESTBUS_SEL_DP_TRANS_P0_FLDMASK                       0x1f
#define DP_TX_TRANS_TESTBUS_SEL_DP_TRANS_P0_FLDMASK_POS                   0
#define DP_TX_TRANS_TESTBUS_SEL_DP_TRANS_P0_FLDMASK_LEN                   5

#define POST_MISC_DATA_LANE0_OV_DP_TRANS_P0_FLDMASK                       0x100
#define POST_MISC_DATA_LANE0_OV_DP_TRANS_P0_FLDMASK_POS                   8
#define POST_MISC_DATA_LANE0_OV_DP_TRANS_P0_FLDMASK_LEN                   1

#define POST_MISC_DATA_LANE1_OV_DP_TRANS_P0_FLDMASK                       0x200
#define POST_MISC_DATA_LANE1_OV_DP_TRANS_P0_FLDMASK_POS                   9
#define POST_MISC_DATA_LANE1_OV_DP_TRANS_P0_FLDMASK_LEN                   1

#define POST_MISC_DATA_LANE2_OV_DP_TRANS_P0_FLDMASK                       0x400
#define POST_MISC_DATA_LANE2_OV_DP_TRANS_P0_FLDMASK_POS                   10
#define POST_MISC_DATA_LANE2_OV_DP_TRANS_P0_FLDMASK_LEN                   1

#define POST_MISC_DATA_LANE3_OV_DP_TRANS_P0_FLDMASK                       0x800
#define POST_MISC_DATA_LANE3_OV_DP_TRANS_P0_FLDMASK_POS                   11
#define POST_MISC_DATA_LANE3_OV_DP_TRANS_P0_FLDMASK_LEN                   1

#define REG_3584_DP_TRANS_P0                                              (0x3584)
#define POST_MISC_DATA_LANE0_0_DP_TRANS_P0_FLDMASK                        0xffff
#define POST_MISC_DATA_LANE0_0_DP_TRANS_P0_FLDMASK_POS                    0
#define POST_MISC_DATA_LANE0_0_DP_TRANS_P0_FLDMASK_LEN                    16

#define REG_3588_DP_TRANS_P0                                              (0x3588)
#define POST_MISC_DATA_LANE0_1_DP_TRANS_P0_FLDMASK                        0xffff
#define POST_MISC_DATA_LANE0_1_DP_TRANS_P0_FLDMASK_POS                    0
#define POST_MISC_DATA_LANE0_1_DP_TRANS_P0_FLDMASK_LEN                    16

#define REG_358C_DP_TRANS_P0                                              (0x358C)
#define POST_MISC_DATA_LANE0_2_DP_TRANS_P0_FLDMASK                        0xff
#define POST_MISC_DATA_LANE0_2_DP_TRANS_P0_FLDMASK_POS                    0
#define POST_MISC_DATA_LANE0_2_DP_TRANS_P0_FLDMASK_LEN                    8

#define REG_3590_DP_TRANS_P0                                              (0x3590)
#define POST_MISC_DATA_LANE1_0_DP_TRANS_P0_FLDMASK                        0xffff
#define POST_MISC_DATA_LANE1_0_DP_TRANS_P0_FLDMASK_POS                    0
#define POST_MISC_DATA_LANE1_0_DP_TRANS_P0_FLDMASK_LEN                    16

#define REG_3594_DP_TRANS_P0                                              (0x3594)
#define POST_MISC_DATA_LANE1_1_DP_TRANS_P0_FLDMASK                        0xffff
#define POST_MISC_DATA_LANE1_1_DP_TRANS_P0_FLDMASK_POS                    0
#define POST_MISC_DATA_LANE1_1_DP_TRANS_P0_FLDMASK_LEN                    16

#define REG_3598_DP_TRANS_P0                                              (0x3598)
#define POST_MISC_DATA_LANE1_2_DP_TRANS_P0_FLDMASK                        0xff
#define POST_MISC_DATA_LANE1_2_DP_TRANS_P0_FLDMASK_POS                    0
#define POST_MISC_DATA_LANE1_2_DP_TRANS_P0_FLDMASK_LEN                    8

#define REG_359C_DP_TRANS_P0                                              (0x359C)
#define POST_MISC_DATA_LANE2_0_DP_TRANS_P0_FLDMASK                        0xffff
#define POST_MISC_DATA_LANE2_0_DP_TRANS_P0_FLDMASK_POS                    0
#define POST_MISC_DATA_LANE2_0_DP_TRANS_P0_FLDMASK_LEN                    16

#define REG_35A0_DP_TRANS_P0                                              (0x35A0)
#define POST_MISC_DATA_LANE2_1_DP_TRANS_P0_FLDMASK                        0xffff
#define POST_MISC_DATA_LANE2_1_DP_TRANS_P0_FLDMASK_POS                    0
#define POST_MISC_DATA_LANE2_1_DP_TRANS_P0_FLDMASK_LEN                    16

#define REG_35A4_DP_TRANS_P0                                              (0x35A4)
#define POST_MISC_DATA_LANE2_2_DP_TRANS_P0_FLDMASK                        0xff
#define POST_MISC_DATA_LANE2_2_DP_TRANS_P0_FLDMASK_POS                    0
#define POST_MISC_DATA_LANE2_2_DP_TRANS_P0_FLDMASK_LEN                    8

#define REG_35A8_DP_TRANS_P0                                              (0x35A8)
#define POST_MISC_DATA_LANE3_0_DP_TRANS_P0_FLDMASK                        0xffff
#define POST_MISC_DATA_LANE3_0_DP_TRANS_P0_FLDMASK_POS                    0
#define POST_MISC_DATA_LANE3_0_DP_TRANS_P0_FLDMASK_LEN                    16

#define REG_35AC_DP_TRANS_P0                                              (0x35AC)
#define POST_MISC_DATA_LANE3_1_DP_TRANS_P0_FLDMASK                        0xffff
#define POST_MISC_DATA_LANE3_1_DP_TRANS_P0_FLDMASK_POS                    0
#define POST_MISC_DATA_LANE3_1_DP_TRANS_P0_FLDMASK_LEN                    16

#define REG_35B0_DP_TRANS_P0                                              (0x35B0)
#define POST_MISC_DATA_LANE3_2_DP_TRANS_P0_FLDMASK                        0xff
#define POST_MISC_DATA_LANE3_2_DP_TRANS_P0_FLDMASK_POS                    0
#define POST_MISC_DATA_LANE3_2_DP_TRANS_P0_FLDMASK_LEN                    8

#define REG_35B4_DP_TRANS_P0 (0x35B4)
#define FEC_OUT_ADAPTER_TESTBUS_MUX_DP_TRANS_P0_FLDMASK                   0xf
#define FEC_OUT_ADAPTER_TESTBUS_MUX_DP_TRANS_P0_FLDMASK_POS               0
#define FEC_OUT_ADAPTER_TESTBUS_MUX_DP_TRANS_P0_FLDMASK_LEN               4

#define REG_35C0_DP_TRANS_P0 (0x35C0)
#define SW_IRQ_SRC_DP_TRANS_P0_FLDMASK                                    0xffff
#define SW_IRQ_SRC_DP_TRANS_P0_FLDMASK_POS                                0
#define SW_IRQ_SRC_DP_TRANS_P0_FLDMASK_LEN                                16

#define REG_35C4_DP_TRANS_P0                                              (0x35C4)
#define SW_IRQ_MASK_DP_TRANS_P0_FLDMASK                                   0xffff
#define SW_IRQ_MASK_DP_TRANS_P0_FLDMASK_POS                               0
#define SW_IRQ_MASK_DP_TRANS_P0_FLDMASK_LEN                               16

#define REG_35C8_DP_TRANS_P0                                              (0x35C8)
#define SW_IRQ_CLR_DP_TRANS_P0_FLDMASK                                    0xffff
#define SW_IRQ_CLR_DP_TRANS_P0_FLDMASK_POS                                0
#define SW_IRQ_CLR_DP_TRANS_P0_FLDMASK_LEN                                16

#define REG_35CC_DP_TRANS_P0                                              (0x35CC)
#define SW_IRQ_STATUS_DP_TRANS_P0_FLDMASK                                 0xffff
#define SW_IRQ_STATUS_DP_TRANS_P0_FLDMASK_POS                             0
#define SW_IRQ_STATUS_DP_TRANS_P0_FLDMASK_LEN                             16

#define REG_35D0_DP_TRANS_P0                                              (0x35D0)
#define SW_IRQ_FINAL_STATUS_DP_TRANS_P0_FLDMASK                           0xffff
#define SW_IRQ_FINAL_STATUS_DP_TRANS_P0_FLDMASK_POS                       0
#define SW_IRQ_FINAL_STATUS_DP_TRANS_P0_FLDMASK_LEN                       16

#define REG_35D4_DP_TRANS_P0                                              (0x35D4)
#define SW_IRQ_RAW_STATUS_DP_TRANS_P0_FLDMASK                             0xffff
#define SW_IRQ_RAW_STATUS_DP_TRANS_P0_FLDMASK_POS                         0
#define SW_IRQ_RAW_STATUS_DP_TRANS_P0_FLDMASK_LEN                         16

#define REG_35D8_DP_TRANS_P0                                              (0x35D8)
#define SW_IRQ_FORCE_DP_TRANS_P0_FLDMASK                                  0xffff
#define SW_IRQ_FORCE_DP_TRANS_P0_FLDMASK_POS                              0
#define SW_IRQ_FORCE_DP_TRANS_P0_FLDMASK_LEN                              16

#define REG_35F0_DP_TRANS_P0                                              (0x35F0)
#define DP_TRANSMITTER_DUMMY_RW_0_DP_TRANS_P0_FLDMASK                     0xffff
#define DP_TRANSMITTER_DUMMY_RW_0_DP_TRANS_P0_FLDMASK_POS                 0
#define DP_TRANSMITTER_DUMMY_RW_0_DP_TRANS_P0_FLDMASK_LEN                 16

#define REG_35F4_DP_TRANS_P0                                              (0x35F4)
#define DP_TRANSMITTER_DUMMY_RW_1_DP_TRANS_P0_FLDMASK                     0xffff
#define DP_TRANSMITTER_DUMMY_RW_1_DP_TRANS_P0_FLDMASK_POS                 0
#define DP_TRANSMITTER_DUMMY_RW_1_DP_TRANS_P0_FLDMASK_LEN                 16

#define REG_35F8_DP_TRANS_P0                                              (0x35F8)
#define DP_TRANSMITTER_DUMMY_R_0_DP_TRANS_P0_FLDMASK                      0xffff
#define DP_TRANSMITTER_DUMMY_R_0_DP_TRANS_P0_FLDMASK_POS                  0
#define DP_TRANSMITTER_DUMMY_R_0_DP_TRANS_P0_FLDMASK_LEN                  16

#define REG_35FC_DP_TRANS_P0                                              (0x35FC)
#define DP_TRANSMITTER_DUMMY_R_1_DP_TRANS_P0_FLDMASK                      0xffff
#define DP_TRANSMITTER_DUMMY_R_1_DP_TRANS_P0_FLDMASK_POS                  0
#define DP_TRANSMITTER_DUMMY_R_1_DP_TRANS_P0_FLDMASK_LEN                  16

#define REG_3600_AUX_TX_P0                                                (0x3600)
#define DP_TX_SW_RESET_AUX_TX_P0_FLDMASK                                  0x1
#define DP_TX_SW_RESET_AUX_TX_P0_FLDMASK_POS                              0
#define DP_TX_SW_RESET_AUX_TX_P0_FLDMASK_LEN                              1

#define AUX_TOP_RESET_AUX_TX_P0_FLDMASK                                   0x2
#define AUX_TOP_RESET_AUX_TX_P0_FLDMASK_POS                               1
#define AUX_TOP_RESET_AUX_TX_P0_FLDMASK_LEN                               1

#define SOFTWARE_RESET_RESERVED_AUX_TX_P0_FLDMASK                         0x1c
#define SOFTWARE_RESET_RESERVED_AUX_TX_P0_FLDMASK_POS                     2
#define SOFTWARE_RESET_RESERVED_AUX_TX_P0_FLDMASK_LEN                     3

#define HPD_INT_EVENT_EN_BYPASS_AUX_TX_P0_FLDMASK                         0x20
#define HPD_INT_EVENT_EN_BYPASS_AUX_TX_P0_FLDMASK_POS                     5
#define HPD_INT_EVENT_EN_BYPASS_AUX_TX_P0_FLDMASK_LEN                     1

#define AUX_CLK_EN_AUX_TX_P0_FLDMASK                                      0x100
#define AUX_CLK_EN_AUX_TX_P0_FLDMASK_POS                                  8
#define AUX_CLK_EN_AUX_TX_P0_FLDMASK_LEN                                  1

#define AUX_CLK_INV_AUX_TX_P0_FLDMASK                                     0x200
#define AUX_CLK_INV_AUX_TX_P0_FLDMASK_POS                                 9
#define AUX_CLK_INV_AUX_TX_P0_FLDMASK_LEN                                 1

#define AUX_CLK_SEL_AUX_TX_P0_FLDMASK                                     0xc00
#define AUX_CLK_SEL_AUX_TX_P0_FLDMASK_POS                                 10
#define AUX_CLK_SEL_AUX_TX_P0_FLDMASK_LEN                                 2

#define GPIO_AUXN_I_AUX_TX_P0_FLDMASK                                     0x1000
#define GPIO_AUXN_I_AUX_TX_P0_FLDMASK_POS                                 12
#define GPIO_AUXN_I_AUX_TX_P0_FLDMASK_LEN                                 1

#define GPIO_AUXP_I_AUX_TX_P0_FLDMASK                                     0x2000
#define GPIO_AUXP_I_AUX_TX_P0_FLDMASK_POS                                 13
#define GPIO_AUXP_I_AUX_TX_P0_FLDMASK_LEN                                 1

#define GPIO_AUXN_OEN_AUX_TX_P0_FLDMASK                                   0x4000
#define GPIO_AUXN_OEN_AUX_TX_P0_FLDMASK_POS                               14
#define GPIO_AUXN_OEN_AUX_TX_P0_FLDMASK_LEN                               1

#define GPIO_AUXP_OEN_AUX_TX_P0_FLDMASK                                   0x8000
#define GPIO_AUXP_OEN_AUX_TX_P0_FLDMASK_POS                               15
#define GPIO_AUXP_OEN_AUX_TX_P0_FLDMASK_LEN                               1

#define REG_3604_AUX_TX_P0 (0x3604)
#define AUX_TX_FSM_SOFTWARE_RESET_AUX_TX_P0_FLDMASK                       0x8000
#define AUX_TX_FSM_SOFTWARE_RESET_AUX_TX_P0_FLDMASK_POS                   15
#define AUX_TX_FSM_SOFTWARE_RESET_AUX_TX_P0_FLDMASK_LEN                   1

#define AUX_TX_PHY_SOFTWARE_RESET_AUX_TX_P0_FLDMASK                       0x4000
#define AUX_TX_PHY_SOFTWARE_RESET_AUX_TX_P0_FLDMASK_POS                   14
#define AUX_TX_PHY_SOFTWARE_RESET_AUX_TX_P0_FLDMASK_LEN                   1

#define AUX_RX_FSM_SOFTWARE_RESET_AUX_TX_P0_FLDMASK                       0x2000
#define AUX_RX_FSM_SOFTWARE_RESET_AUX_TX_P0_FLDMASK_POS                   13
#define AUX_RX_FSM_SOFTWARE_RESET_AUX_TX_P0_FLDMASK_LEN                   1

#define AUX_RX_PHY_SOFTWARE_RESET_AUX_TX_P0_FLDMASK                       0x1000
#define AUX_RX_PHY_SOFTWARE_RESET_AUX_TX_P0_FLDMASK_POS                   12
#define AUX_RX_PHY_SOFTWARE_RESET_AUX_TX_P0_FLDMASK_LEN                   1

#define DP_TX_TESTBUS_SEL_AUX_TX_P0_FLDMASK                               0xff
#define DP_TX_TESTBUS_SEL_AUX_TX_P0_FLDMASK_POS                           0
#define DP_TX_TESTBUS_SEL_AUX_TX_P0_FLDMASK_LEN                           8

#define REG_3608_AUX_TX_P0                                                (0x3608)
#define DP_TX_INT_STATUS_AUX_TX_P0_FLDMASK                                0xffff
#define DP_TX_INT_STATUS_AUX_TX_P0_FLDMASK_POS                            0
#define DP_TX_INT_STATUS_AUX_TX_P0_FLDMASK_LEN                            16

#define REG_360C_AUX_TX_P0                                                (0x360C)
#define AUX_SWAP_AUX_TX_P0_FLDMASK                                        0x8000
#define AUX_SWAP_AUX_TX_P0_FLDMASK_POS                                    15
#define AUX_SWAP_AUX_TX_P0_FLDMASK_LEN                                    1

#define AUX_AUX_REPLY_MCU_AUX_TX_P0_FLDMASK                               0x4000
#define AUX_AUX_REPLY_MCU_AUX_TX_P0_FLDMASK_POS                           14
#define AUX_AUX_REPLY_MCU_AUX_TX_P0_FLDMASK_LEN                           1

#define AUX_TIMEOUT_CMP_MASK_AUX_TX_P0_FLDMASK                            0x2000
#define AUX_TIMEOUT_CMP_MASK_AUX_TX_P0_FLDMASK_POS                        13
#define AUX_TIMEOUT_CMP_MASK_AUX_TX_P0_FLDMASK_LEN                        1

#define AUX_TIMEOUT_THR_AUX_TX_P0_FLDMASK                                 0x1fff
#define AUX_TIMEOUT_THR_AUX_TX_P0_FLDMASK_POS                             0
#define AUX_TIMEOUT_THR_AUX_TX_P0_FLDMASK_LEN                             13

#define REG_3610_AUX_TX_P0                                                (0x3610)
#define AUX_EDID_REPLY_MCU_AUX_TX_P0_FLDMASK                              0x8000
#define AUX_EDID_REPLY_MCU_AUX_TX_P0_FLDMASK_POS                          15
#define AUX_EDID_REPLY_MCU_AUX_TX_P0_FLDMASK_LEN                          1

#define AUX_EDID_ADDR_AUX_TX_P0_FLDMASK                                   0x7f00
#define AUX_EDID_ADDR_AUX_TX_P0_FLDMASK_POS                               8
#define AUX_EDID_ADDR_AUX_TX_P0_FLDMASK_LEN                               7

#define AUX_MCCS_REPLY_MCU_AUX_TX_P0_FLDMASK                              0x80
#define AUX_MCCS_REPLY_MCU_AUX_TX_P0_FLDMASK_POS                          7
#define AUX_MCCS_REPLY_MCU_AUX_TX_P0_FLDMASK_LEN                          1

#define AUX_MCCS_ADDR_AUX_TX_P0_FLDMASK                                   0x7f
#define AUX_MCCS_ADDR_AUX_TX_P0_FLDMASK_POS                               0
#define AUX_MCCS_ADDR_AUX_TX_P0_FLDMASK_LEN                               7

#define REG_3614_AUX_TX_P0 (0x3614)
#define TXREP_HW_EN_AUX_TX_P0_FLDMASK                                     0x8000
#define TXREP_HW_EN_AUX_TX_P0_FLDMASK_POS                                 15
#define TXREP_HW_EN_AUX_TX_P0_FLDMASK_LEN                                 1

#define AUX_TIMEOUT_THR_EXTEN_AUX_TX_P0_FLDMASK                           0x4000
#define AUX_TIMEOUT_THR_EXTEN_AUX_TX_P0_FLDMASK_POS                       14
#define AUX_TIMEOUT_THR_EXTEN_AUX_TX_P0_FLDMASK_LEN                       1

#define AUX_RX_AVERAGE_SEL_AUX_TX_P0_FLDMASK                              0x3000
#define AUX_RX_AVERAGE_SEL_AUX_TX_P0_FLDMASK_POS                          12
#define AUX_RX_AVERAGE_SEL_AUX_TX_P0_FLDMASK_LEN                          2

#define AUX_RX_SYNC_PATTERN_THR_AUX_TX_P0_FLDMASK                         0xf00
#define AUX_RX_SYNC_PATTERN_THR_AUX_TX_P0_FLDMASK_POS                     8
#define AUX_RX_SYNC_PATTERN_THR_AUX_TX_P0_FLDMASK_LEN                     4

#define AUX_RX_DECODE_SEL_AUX_TX_P0_FLDMASK                               0x80
#define AUX_RX_DECODE_SEL_AUX_TX_P0_FLDMASK_POS                           7
#define AUX_RX_DECODE_SEL_AUX_TX_P0_FLDMASK_LEN                           1

#define AUX_RX_UI_CNT_THR_AUX_TX_P0_FLDMASK                               0x7f
#define AUX_RX_UI_CNT_THR_AUX_TX_P0_FLDMASK_POS                           0
#define AUX_RX_UI_CNT_THR_AUX_TX_P0_FLDMASK_LEN                           7

#define REG_3618_AUX_TX_P0                                                (0x3618)
#define AUX_RX_DP_REV_AUX_TX_P0_FLDMASK                                   0x400
#define AUX_RX_DP_REV_AUX_TX_P0_FLDMASK_POS                               10
#define AUX_RX_DP_REV_AUX_TX_P0_FLDMASK_LEN                               1

#define AUX_RX_FIFO_FULL_AUX_TX_P0_FLDMASK                                0x200
#define AUX_RX_FIFO_FULL_AUX_TX_P0_FLDMASK_POS                            9
#define AUX_RX_FIFO_FULL_AUX_TX_P0_FLDMASK_LEN                            1

#define AUX_RX_FIFO_EMPTY_AUX_TX_P0_FLDMASK                               0x100
#define AUX_RX_FIFO_EMPTY_AUX_TX_P0_FLDMASK_POS                           8
#define AUX_RX_FIFO_EMPTY_AUX_TX_P0_FLDMASK_LEN                           1

#define AUX_RX_FIFO_READ_POINTER_AUX_TX_P0_FLDMASK                        0xf0
#define AUX_RX_FIFO_READ_POINTER_AUX_TX_P0_FLDMASK_POS                    4
#define AUX_RX_FIFO_READ_POINTER_AUX_TX_P0_FLDMASK_LEN                    4

#define AUX_RX_FIFO_WRITE_POINTER_AUX_TX_P0_FLDMASK                       0xf
#define AUX_RX_FIFO_WRITE_POINTER_AUX_TX_P0_FLDMASK_POS                   0
#define AUX_RX_FIFO_WRITE_POINTER_AUX_TX_P0_FLDMASK_LEN                   4

#define REG_361C_AUX_TX_P0                                                (0x361C)
#define AUX_RX_DATA_BYTE_CNT_AUX_TX_P0_FLDMASK                            0xff00
#define AUX_RX_DATA_BYTE_CNT_AUX_TX_P0_FLDMASK_POS                        8
#define AUX_RX_DATA_BYTE_CNT_AUX_TX_P0_FLDMASK_LEN                        8

#define AUX_RESERVED_RO_0_AUX_TX_P0_FLDMASK                               0xff
#define AUX_RESERVED_RO_0_AUX_TX_P0_FLDMASK_POS                           0
#define AUX_RESERVED_RO_0_AUX_TX_P0_FLDMASK_LEN                           8

#define REG_3620_AUX_TX_P0                                                (0x3620)
#define AUX_RD_MODE_AUX_TX_P0_FLDMASK                                     0x200
#define AUX_RD_MODE_AUX_TX_P0_FLDMASK_POS                                 9
#define AUX_RD_MODE_AUX_TX_P0_FLDMASK_LEN                                 1

#define AUX_RX_FIFO_READ_PULSE_AUX_TX_P0_FLDMASK                          0x100
#define AUX_RX_FIFO_READ_PULSE_AUX_TX_P0_FLDMASK_POS                      8
#define AUX_RX_FIFO_READ_PULSE_AUX_TX_P0_FLDMASK_LEN                      1

#define AUX_RX_FIFO_READ_DATA_AUX_TX_P0_FLDMASK                           0xff
#define AUX_RX_FIFO_READ_DATA_AUX_TX_P0_FLDMASK_POS                       0
#define AUX_RX_FIFO_READ_DATA_AUX_TX_P0_FLDMASK_LEN                       8

#define REG_3624_AUX_TX_P0                                                (0x3624)
#define AUX_RX_REPLY_COMMAND_AUX_TX_P0_FLDMASK                            0xf
#define AUX_RX_REPLY_COMMAND_AUX_TX_P0_FLDMASK_POS                        0
#define AUX_RX_REPLY_COMMAND_AUX_TX_P0_FLDMASK_LEN                        4

#define AUX_RX_REPLY_ADDRESS_NONE_AUX_TX_P0_FLDMASK                       0xf00
#define AUX_RX_REPLY_ADDRESS_NONE_AUX_TX_P0_FLDMASK_POS                   8
#define AUX_RX_REPLY_ADDRESS_NONE_AUX_TX_P0_FLDMASK_LEN                   4

#define REG_3628_AUX_TX_P0                                                (0x3628)
#define AUX_RESERVED_RO_1_AUX_TX_P0_FLDMASK                               0xfc00
#define AUX_RESERVED_RO_1_AUX_TX_P0_FLDMASK_POS                           10
#define AUX_RESERVED_RO_1_AUX_TX_P0_FLDMASK_LEN                           6

#define AUX_RX_PHY_STATE_AUX_TX_P0_FLDMASK                                0x3ff
#define AUX_RX_PHY_STATE_AUX_TX_P0_FLDMASK_POS                            0
#define AUX_RX_PHY_STATE_AUX_TX_P0_FLDMASK_LEN                            10

#define REG_362C_AUX_TX_P0                                                (0x362C)
#define AUX_NO_LENGTH_AUX_TX_P0_FLDMASK                                   0x1
#define AUX_NO_LENGTH_AUX_TX_P0_FLDMASK_POS                               0
#define AUX_NO_LENGTH_AUX_TX_P0_FLDMASK_LEN                               1

#define AUX_TX_AUXTX_OV_EN_AUX_TX_P0_FLDMASK                              0x2
#define AUX_TX_AUXTX_OV_EN_AUX_TX_P0_FLDMASK_POS                          1
#define AUX_TX_AUXTX_OV_EN_AUX_TX_P0_FLDMASK_LEN                          1

#define AUX_RESERVED_RW_0_AUX_TX_P0_FLDMASK                               0xfffc
#define AUX_RESERVED_RW_0_AUX_TX_P0_FLDMASK_POS                           2
#define AUX_RESERVED_RW_0_AUX_TX_P0_FLDMASK_LEN                           14

#define REG_3630_AUX_TX_P0                                                (0x3630)
#define AUX_TX_REQUEST_READY_AUX_TX_P0_FLDMASK                            0x8
#define AUX_TX_REQUEST_READY_AUX_TX_P0_FLDMASK_POS                        3
#define AUX_TX_REQUEST_READY_AUX_TX_P0_FLDMASK_LEN                        1

#define UFP2DFP_REQ_PRECHARGE_NUM_BYPASS_EN_AUX_TX_P0_FLDMASK             0x20
#define UFP2DFP_REQ_PRECHARGE_NUM_BYPASS_EN_AUX_TX_P0_FLDMASK_POS         5
#define UFP2DFP_REQ_PRECHARGE_NUM_BYPASS_EN_AUX_TX_P0_FLDMASK_LEN         1

#define AUX_TX_PRE_NUM_AUX_TX_P0_FLDMASK                                  0xff00
#define AUX_TX_PRE_NUM_AUX_TX_P0_FLDMASK_POS                              8
#define AUX_TX_PRE_NUM_AUX_TX_P0_FLDMASK_LEN                              8

#define REG_3634_AUX_TX_P0                                                (0x3634)
#define AUX_TX_OVER_SAMPLE_RATE_AUX_TX_P0_FLDMASK                         0xff00
#define AUX_TX_OVER_SAMPLE_RATE_AUX_TX_P0_FLDMASK_POS                     8
#define AUX_TX_OVER_SAMPLE_RATE_AUX_TX_P0_FLDMASK_LEN                     8

#define AUX_TX_FIFO_WRITE_DATA_AUX_TX_P0_FLDMASK                          0xff
#define AUX_TX_FIFO_WRITE_DATA_AUX_TX_P0_FLDMASK_POS                      0
#define AUX_TX_FIFO_WRITE_DATA_AUX_TX_P0_FLDMASK_LEN                      8

#define REG_3638_AUX_TX_P0                                                (0x3638)
#define AUX_TX_FIFO_READ_POINTER_AUX_TX_P0_FLDMASK                        0xf0
#define AUX_TX_FIFO_READ_POINTER_AUX_TX_P0_FLDMASK_POS                    4
#define AUX_TX_FIFO_READ_POINTER_AUX_TX_P0_FLDMASK_LEN                    4

#define AUX_TX_FIFO_WRITE_POINTER_AUX_TX_P0_FLDMASK                       0xf
#define AUX_TX_FIFO_WRITE_POINTER_AUX_TX_P0_FLDMASK_POS                   0
#define AUX_TX_FIFO_WRITE_POINTER_AUX_TX_P0_FLDMASK_LEN                   4

#define UFP2DFP_REQ_PRECHARGE_NUM_AUX_TX_P0_FLDMASK                       0x1f00
#define UFP2DFP_REQ_PRECHARGE_NUM_AUX_TX_P0_FLDMASK_POS                   8
#define UFP2DFP_REQ_PRECHARGE_NUM_AUX_TX_P0_FLDMASK_LEN                   5

#define REG_363C_AUX_TX_P0 (0x363C)
#define TUNNEL_TIMER_MODE_OV_AUX_TX_P0_FLDMASK                            0x8000
#define TUNNEL_TIMER_MODE_OV_AUX_TX_P0_FLDMASK_POS                        15
#define TUNNEL_TIMER_MODE_OV_AUX_TX_P0_FLDMASK_LEN                        1

#define TUNNEL_TIMER_MODE_AUX_TX_P0_FLDMASK                               0x6000
#define TUNNEL_TIMER_MODE_AUX_TX_P0_FLDMASK_POS                           13
#define TUNNEL_TIMER_MODE_AUX_TX_P0_FLDMASK_LEN                           2

#define AUX_TX_FIFO_FULL_AUX_TX_P0_FLDMASK                                0x1000
#define AUX_TX_FIFO_FULL_AUX_TX_P0_FLDMASK_POS                            12
#define AUX_TX_FIFO_FULL_AUX_TX_P0_FLDMASK_LEN                            1

#define AUX_TX_FIFO_EMPTY_AUX_TX_P0_FLDMASK                               0x800
#define AUX_TX_FIFO_EMPTY_AUX_TX_P0_FLDMASK_POS                           11
#define AUX_TX_FIFO_EMPTY_AUX_TX_P0_FLDMASK_LEN                           1

#define AUX_TX_PHY_STATE_AUX_TX_P0_FLDMASK                                0x7ff
#define AUX_TX_PHY_STATE_AUX_TX_P0_FLDMASK_POS                            0
#define AUX_TX_PHY_STATE_AUX_TX_P0_FLDMASK_LEN                            11

#define REG_3640_AUX_TX_P0                                                (0x3640)
#define AUX_RX_AUX_RECV_COMPLETE_IRQ_AUX_TX_P0_FLDMASK                    0x40
#define AUX_RX_AUX_RECV_COMPLETE_IRQ_AUX_TX_P0_FLDMASK_POS                6
#define AUX_RX_AUX_RECV_COMPLETE_IRQ_AUX_TX_P0_FLDMASK_LEN                1

#define AUX_RX_EDID_RECV_COMPLETE_IRQ_AUX_TX_P0_FLDMASK                   0x20
#define AUX_RX_EDID_RECV_COMPLETE_IRQ_AUX_TX_P0_FLDMASK_POS               5
#define AUX_RX_EDID_RECV_COMPLETE_IRQ_AUX_TX_P0_FLDMASK_LEN               1

#define AUX_RX_MCCS_RECV_COMPLETE_IRQ_AUX_TX_P0_FLDMASK                   0x10
#define AUX_RX_MCCS_RECV_COMPLETE_IRQ_AUX_TX_P0_FLDMASK_POS               4
#define AUX_RX_MCCS_RECV_COMPLETE_IRQ_AUX_TX_P0_FLDMASK_LEN               1

#define AUX_RX_CMD_RECV_IRQ_AUX_TX_P0_FLDMASK                             0x8
#define AUX_RX_CMD_RECV_IRQ_AUX_TX_P0_FLDMASK_POS                         3
#define AUX_RX_CMD_RECV_IRQ_AUX_TX_P0_FLDMASK_LEN                         1

#define AUX_RX_ADDR_RECV_IRQ_AUX_TX_P0_FLDMASK                            0x4
#define AUX_RX_ADDR_RECV_IRQ_AUX_TX_P0_FLDMASK_POS                        2
#define AUX_RX_ADDR_RECV_IRQ_AUX_TX_P0_FLDMASK_LEN                        1

#define AUX_RX_DATA_RECV_IRQ_AUX_TX_P0_FLDMASK                            0x2
#define AUX_RX_DATA_RECV_IRQ_AUX_TX_P0_FLDMASK_POS                        1
#define AUX_RX_DATA_RECV_IRQ_AUX_TX_P0_FLDMASK_LEN                        1

#define AUX_400US_TIMEOUT_IRQ_AUX_TX_P0_FLDMASK                           0x1
#define AUX_400US_TIMEOUT_IRQ_AUX_TX_P0_FLDMASK_POS                       0
#define AUX_400US_TIMEOUT_IRQ_AUX_TX_P0_FLDMASK_LEN                       1

#define REG_3644_AUX_TX_P0                                                (0x3644)
#define MCU_REQUEST_COMMAND_AUX_TX_P0_FLDMASK                             0xf
#define MCU_REQUEST_COMMAND_AUX_TX_P0_FLDMASK_POS                         0
#define MCU_REQUEST_COMMAND_AUX_TX_P0_FLDMASK_LEN                         4

#define AUX_STATE_AUX_TX_P0_FLDMASK                                       0xf00
#define AUX_STATE_AUX_TX_P0_FLDMASK_POS                                   8
#define AUX_STATE_AUX_TX_P0_FLDMASK_LEN                                   4

#define REG_3648_AUX_TX_P0                                                (0x3648)
#define MCU_REQUEST_ADDRESS_LSB_AUX_TX_P0_FLDMASK                         0xffff
#define MCU_REQUEST_ADDRESS_LSB_AUX_TX_P0_FLDMASK_POS                     0
#define MCU_REQUEST_ADDRESS_LSB_AUX_TX_P0_FLDMASK_LEN                     16

#define REG_364C_AUX_TX_P0                                                (0x364C)
#define MCU_REQUEST_ADDRESS_MSB_AUX_TX_P0_FLDMASK                         0xf
#define MCU_REQUEST_ADDRESS_MSB_AUX_TX_P0_FLDMASK_POS                     0
#define MCU_REQUEST_ADDRESS_MSB_AUX_TX_P0_FLDMASK_LEN                     4

#define HPD_INT_THD_AUX_TX_P0_FLDMASK                                     0x3f0
#define HPD_INT_THD_AUX_TX_P0_FLDMASK_POS                                 4
#define HPD_INT_THD_AUX_TX_P0_FLDMASK_LEN                                 6

#define HPD_OVER_THD_AUX_TX_P0_FLDMASK                                    0x400
#define HPD_OVER_THD_AUX_TX_P0_FLDMASK_POS                                10
#define HPD_OVER_THD_AUX_TX_P0_FLDMASK_LEN                                1

#define HPD_SET_AUX_TX_P0_FLDMASK                                         0x800
#define HPD_SET_AUX_TX_P0_FLDMASK_POS                                     11
#define HPD_SET_AUX_TX_P0_FLDMASK_LEN                                     1

#define HPD_INT_STATUS_AUX_TX_P0_FLDMASK                                  0x1000
#define HPD_INT_STATUS_AUX_TX_P0_FLDMASK_POS                              12
#define HPD_INT_STATUS_AUX_TX_P0_FLDMASK_LEN                              1

#define HPD_DISC_STATUS_AUX_TX_P0_FLDMASK                                 0x2000
#define HPD_DISC_STATUS_AUX_TX_P0_FLDMASK_POS                             13
#define HPD_DISC_STATUS_AUX_TX_P0_FLDMASK_LEN                             1

#define HPD_CONN_STATUS_AUX_TX_P0_FLDMASK                                 0x4000
#define HPD_CONN_STATUS_AUX_TX_P0_FLDMASK_POS                             14
#define HPD_CONN_STATUS_AUX_TX_P0_FLDMASK_LEN                             1

#define HPD_STATUS_AUX_TX_P0_FLDMASK                                      0x8000
#define HPD_STATUS_AUX_TX_P0_FLDMASK_POS                                  15
#define HPD_STATUS_AUX_TX_P0_FLDMASK_LEN                                  1

#define REG_3650_AUX_TX_P0 (0x3650)
#define MCU_REQUEST_DATA_NUM_AUX_TX_P0_FLDMASK                            0xf000
#define MCU_REQUEST_DATA_NUM_AUX_TX_P0_FLDMASK_POS                        12
#define MCU_REQUEST_DATA_NUM_AUX_TX_P0_FLDMASK_LEN                        4

#define PHY_FIFO_RST_AUX_TX_P0_FLDMASK                                    0x200
#define PHY_FIFO_RST_AUX_TX_P0_FLDMASK_POS                                9
#define PHY_FIFO_RST_AUX_TX_P0_FLDMASK_LEN                                1

#define MCU_ACK_TRANSACTION_COMPLETE_AUX_TX_P0_FLDMASK                    0x100
#define MCU_ACK_TRANSACTION_COMPLETE_AUX_TX_P0_FLDMASK_POS                8
#define MCU_ACK_TRANSACTION_COMPLETE_AUX_TX_P0_FLDMASK_LEN                1

#define AUX_TEST_CONFIG_AUX_TX_P0_FLDMASK                                 0xff
#define AUX_TEST_CONFIG_AUX_TX_P0_FLDMASK_POS                             0
#define AUX_TEST_CONFIG_AUX_TX_P0_FLDMASK_LEN                             8

#define REG_3654_AUX_TX_P0                                                (0x3654)
#define TST_AUXRX_AUX_TX_P0_FLDMASK                                       0xff
#define TST_AUXRX_AUX_TX_P0_FLDMASK_POS                                   0
#define TST_AUXRX_AUX_TX_P0_FLDMASK_LEN                                   8

#define REG_3658_AUX_TX_P0                                                (0x3658)
#define AUX_TX_OV_EN_AUX_TX_P0_FLDMASK                                    0x1
#define AUX_TX_OV_EN_AUX_TX_P0_FLDMASK_POS                                0
#define AUX_TX_OV_EN_AUX_TX_P0_FLDMASK_LEN                                1

#define AUX_TX_VALUE_SET_AUX_TX_P0_FLDMASK                                0x2
#define AUX_TX_VALUE_SET_AUX_TX_P0_FLDMASK_POS                            1
#define AUX_TX_VALUE_SET_AUX_TX_P0_FLDMASK_LEN                            1

#define AUX_TX_OEN_SET_AUX_TX_P0_FLDMASK                                  0x4
#define AUX_TX_OEN_SET_AUX_TX_P0_FLDMASK_POS                              2
#define AUX_TX_OEN_SET_AUX_TX_P0_FLDMASK_LEN                              1

#define AUX_TX_OV_MODE_AUX_TX_P0_FLDMASK                                  0x8
#define AUX_TX_OV_MODE_AUX_TX_P0_FLDMASK_POS                              3
#define AUX_TX_OV_MODE_AUX_TX_P0_FLDMASK_LEN                              1

#define AUX_TX_OFF_AUX_TX_P0_FLDMASK                                      0x10
#define AUX_TX_OFF_AUX_TX_P0_FLDMASK_POS                                  4
#define AUX_TX_OFF_AUX_TX_P0_FLDMASK_LEN                                  1

#define EXT_AUX_PHY_MODE_AUX_TX_P0_FLDMASK                                0x20
#define EXT_AUX_PHY_MODE_AUX_TX_P0_FLDMASK_POS                            5
#define EXT_AUX_PHY_MODE_AUX_TX_P0_FLDMASK_LEN                            1

#define EXT_TX_OEN_POLARITY_AUX_TX_P0_FLDMASK                             0x40
#define EXT_TX_OEN_POLARITY_AUX_TX_P0_FLDMASK_POS                         6
#define EXT_TX_OEN_POLARITY_AUX_TX_P0_FLDMASK_LEN                         1

#define AUX_RX_OEN_SET_AUX_TX_P0_FLDMASK                                  0x80
#define AUX_RX_OEN_SET_AUX_TX_P0_FLDMASK_POS                              7
#define AUX_RX_OEN_SET_AUX_TX_P0_FLDMASK_LEN                              1

#define REG_365C_AUX_TX_P0                                                (0x365C)
#define AUX_RCTRL_AUX_TX_P0_FLDMASK                                       0x1f
#define AUX_RCTRL_AUX_TX_P0_FLDMASK_POS                                   0
#define AUX_RCTRL_AUX_TX_P0_FLDMASK_LEN                                   5

#define AUX_RPD_AUX_TX_P0_FLDMASK                                         0x20
#define AUX_RPD_AUX_TX_P0_FLDMASK_POS                                     5
#define AUX_RPD_AUX_TX_P0_FLDMASK_LEN                                     1

#define AUX_RX_SEL_AUX_TX_P0_FLDMASK                                      0x40
#define AUX_RX_SEL_AUX_TX_P0_FLDMASK_POS                                  6
#define AUX_RX_SEL_AUX_TX_P0_FLDMASK_LEN                                  1

#define AUXRX_DEBOUNCE_SEL_AUX_TX_P0_FLDMASK                              0x80
#define AUXRX_DEBOUNCE_SEL_AUX_TX_P0_FLDMASK_POS                          7
#define AUXRX_DEBOUNCE_SEL_AUX_TX_P0_FLDMASK_LEN                          1

#define AUXRXVALID_DEBOUNCE_SEL_AUX_TX_P0_FLDMASK                         0x100
#define AUXRXVALID_DEBOUNCE_SEL_AUX_TX_P0_FLDMASK_POS                     8
#define AUXRXVALID_DEBOUNCE_SEL_AUX_TX_P0_FLDMASK_LEN                     1

#define AUX_DEBOUNCE_CLKSEL_AUX_TX_P0_FLDMASK                             0xe00
#define AUX_DEBOUNCE_CLKSEL_AUX_TX_P0_FLDMASK_POS                         9
#define AUX_DEBOUNCE_CLKSEL_AUX_TX_P0_FLDMASK_LEN                         3

#define DATA_VALID_DEBOUNCE_SEL_AUX_TX_P0_FLDMASK                         0x1000
#define DATA_VALID_DEBOUNCE_SEL_AUX_TX_P0_FLDMASK_POS                     12
#define DATA_VALID_DEBOUNCE_SEL_AUX_TX_P0_FLDMASK_LEN                     1

#define REG_3660_AUX_TX_P0                                                (0x3660)
#define DP_TX_INT_MASK_AUX_TX_P0_FLDMASK                                  0xffff
#define DP_TX_INT_MASK_AUX_TX_P0_FLDMASK_POS                              0
#define DP_TX_INT_MASK_AUX_TX_P0_FLDMASK_LEN                              16

#define REG_3664_AUX_TX_P0                                                (0x3664)
#define DP_TX_INT_FORCE_AUX_TX_P0_FLDMASK                                 0xffff
#define DP_TX_INT_FORCE_AUX_TX_P0_FLDMASK_POS                             0
#define DP_TX_INT_FORCE_AUX_TX_P0_FLDMASK_LEN                             16

#define REG_3668_AUX_TX_P0                                                (0x3668)
#define DP_TX_INT_CLR_AUX_TX_P0_FLDMASK                                   0xffff
#define DP_TX_INT_CLR_AUX_TX_P0_FLDMASK_POS                               0
#define DP_TX_INT_CLR_AUX_TX_P0_FLDMASK_LEN                               16

#define REG_366C_AUX_TX_P0                                                (0x366C)
#define XTAL_FREQ_AUX_TX_P0_FLDMASK                                       0xff00
#define XTAL_FREQ_AUX_TX_P0_FLDMASK_POS                                   8
#define XTAL_FREQ_AUX_TX_P0_FLDMASK_LEN                                   8

#define REG_3670_AUX_TX_P0                                                (0x3670)
#define DPTX_GPIO_OEN_AUX_TX_P0_FLDMASK                                   0x7
#define DPTX_GPIO_OEN_AUX_TX_P0_FLDMASK_POS                               0
#define DPTX_GPIO_OEN_AUX_TX_P0_FLDMASK_LEN                               3

#define DPTX_GPIO_OUT_AUX_TX_P0_FLDMASK                                   0x38
#define DPTX_GPIO_OUT_AUX_TX_P0_FLDMASK_POS                               3
#define DPTX_GPIO_OUT_AUX_TX_P0_FLDMASK_LEN                               3

#define DPTX_GPIO_IN_AUX_TX_P0_FLDMASK                                    0x1c0
#define DPTX_GPIO_IN_AUX_TX_P0_FLDMASK_POS                                6
#define DPTX_GPIO_IN_AUX_TX_P0_FLDMASK_LEN                                3

#define AUX_IN_AUX_TX_P0_FLDMASK                                          0x200
#define AUX_IN_AUX_TX_P0_FLDMASK_POS                                      9
#define AUX_IN_AUX_TX_P0_FLDMASK_LEN                                      1

#define PD_AUX_RTERM_AUX_TX_P0_FLDMASK                                    0x400
#define PD_AUX_RTERM_AUX_TX_P0_FLDMASK_POS                                10
#define PD_AUX_RTERM_AUX_TX_P0_FLDMASK_LEN                                1

#define TXREQ_IN_ADP_EN_AUX_TX_P0_FLDMASK                                 0x800
#define TXREQ_IN_ADP_EN_AUX_TX_P0_FLDMASK_POS                             11
#define TXREQ_IN_ADP_EN_AUX_TX_P0_FLDMASK_LEN                             1

#define DPTX_GPIO_EN_AUX_TX_P0_FLDMASK                                    0x7000
#define DPTX_GPIO_EN_AUX_TX_P0_FLDMASK_POS                                12
#define DPTX_GPIO_EN_AUX_TX_P0_FLDMASK_LEN                                3

#define TX_AUX_TIMER_RST_AUX_TX_P0_FLDMASK                                0x8000
#define TX_AUX_TIMER_RST_AUX_TX_P0_FLDMASK_POS                            15
#define TX_AUX_TIMER_RST_AUX_TX_P0_FLDMASK_LEN                            1

#define REG_3674_AUX_TX_P0 (0x3674)
#define AUXTX_ISEL_AUX_TX_P0_FLDMASK                                      0x1f
#define AUXTX_ISEL_AUX_TX_P0_FLDMASK_POS                                  0
#define AUXTX_ISEL_AUX_TX_P0_FLDMASK_LEN                                  5

#define AUXRX_VTH_AUX_TX_P0_FLDMASK                                       0x60
#define AUXRX_VTH_AUX_TX_P0_FLDMASK_POS                                   5
#define AUXRX_VTH_AUX_TX_P0_FLDMASK_LEN                                   2

#define EN_RXCM_BOOST_AUX_TX_P0_FLDMASK                                   0x80
#define EN_RXCM_BOOST_AUX_TX_P0_FLDMASK_POS                               7
#define EN_RXCM_BOOST_AUX_TX_P0_FLDMASK_LEN                               1

#define DPTX_AUX_R_CTRL_AUX_TX_P0_FLDMASK                                 0x1f00
#define DPTX_AUX_R_CTRL_AUX_TX_P0_FLDMASK_POS                             8
#define DPTX_AUX_R_CTRL_AUX_TX_P0_FLDMASK_LEN                             5

#define I2C_EN_AUXN_AUX_TX_P0_FLDMASK                                     0x2000
#define I2C_EN_AUXN_AUX_TX_P0_FLDMASK_POS                                 13
#define I2C_EN_AUXN_AUX_TX_P0_FLDMASK_LEN                                 1

#define I2C_EN_AUXP_AUX_TX_P0_FLDMASK                                     0x4000
#define I2C_EN_AUXP_AUX_TX_P0_FLDMASK_POS                                 14
#define I2C_EN_AUXP_AUX_TX_P0_FLDMASK_LEN                                 1

#define REG_3678_AUX_TX_P0                                                (0x3678)
#define TEST_AUXTX_AUX_TX_P0_FLDMASK                                      0xff00
#define TEST_AUXTX_AUX_TX_P0_FLDMASK_POS                                  8
#define TEST_AUXTX_AUX_TX_P0_FLDMASK_LEN                                  8

#define REG_367C_AUX_TX_P0                                                (0x367C)
#define DPTX_AUXRX_AUX_TX_P0_FLDMASK                                      0x4
#define DPTX_AUXRX_AUX_TX_P0_FLDMASK_POS                                  2
#define DPTX_AUXRX_AUX_TX_P0_FLDMASK_LEN                                  1

#define DPTX_AUXRX_VALID_AUX_TX_P0_FLDMASK                                0x8
#define DPTX_AUXRX_VALID_AUX_TX_P0_FLDMASK_POS                            3
#define DPTX_AUXRX_VALID_AUX_TX_P0_FLDMASK_LEN                            1

#define DPTX_AUXRX_WO_TH_AUX_TX_P0_FLDMASK                                0x10
#define DPTX_AUXRX_WO_TH_AUX_TX_P0_FLDMASK_POS                            4
#define DPTX_AUXRX_WO_TH_AUX_TX_P0_FLDMASK_LEN                            1

#define DPTX_AUXRX_L_TEST_AUX_TX_P0_FLDMASK                               0x20
#define DPTX_AUXRX_L_TEST_AUX_TX_P0_FLDMASK_POS                           5
#define DPTX_AUXRX_L_TEST_AUX_TX_P0_FLDMASK_LEN                           1

#define HPD_CONN_THD_AUX_TX_P0_FLDMASK                                    0x3c0
#define HPD_CONN_THD_AUX_TX_P0_FLDMASK_POS                                6
#define HPD_CONN_THD_AUX_TX_P0_FLDMASK_LEN                                4

#define EN_AUXRX_AUX_TX_P0_FLDMASK                                        0x400
#define EN_AUXRX_AUX_TX_P0_FLDMASK_POS                                    10
#define EN_AUXRX_AUX_TX_P0_FLDMASK_LEN                                    1

#define EN_AUXTX_AUX_TX_P0_FLDMASK                                        0x800
#define EN_AUXTX_AUX_TX_P0_FLDMASK_POS                                    11
#define EN_AUXTX_AUX_TX_P0_FLDMASK_LEN                                    1

#define EN_AUX_AUX_TX_P0_FLDMASK                                          0x1000
#define EN_AUX_AUX_TX_P0_FLDMASK_POS                                      12
#define EN_AUX_AUX_TX_P0_FLDMASK_LEN                                      1

#define EN_5V_TOL_AUX_TX_P0_FLDMASK                                       0x2000
#define EN_5V_TOL_AUX_TX_P0_FLDMASK_POS                                   13
#define EN_5V_TOL_AUX_TX_P0_FLDMASK_LEN                                   1

#define AUXP_I_AUX_TX_P0_FLDMASK                                          0x4000
#define AUXP_I_AUX_TX_P0_FLDMASK_POS                                      14
#define AUXP_I_AUX_TX_P0_FLDMASK_LEN                                      1

#define AUXN_I_AUX_TX_P0_FLDMASK                                          0x8000
#define AUXN_I_AUX_TX_P0_FLDMASK_POS                                      15
#define AUXN_I_AUX_TX_P0_FLDMASK_LEN                                      1

#define REG_3680_AUX_TX_P0                                                (0x3680)
#define AUX_SWAP_TX_AUX_TX_P0_FLDMASK                                     0x1
#define AUX_SWAP_TX_AUX_TX_P0_FLDMASK_POS                                 0
#define AUX_SWAP_TX_AUX_TX_P0_FLDMASK_LEN                                 1

#define REG_3684_AUX_TX_P0                                                (0x3684)
#define TEST_IO_LOOPBK_AUX_TX_P0_FLDMASK                                  0x1f
#define TEST_IO_LOOPBK_AUX_TX_P0_FLDMASK_POS                              0
#define TEST_IO_LOOPBK_AUX_TX_P0_FLDMASK_LEN                              5

#define RO_IO_LOOPBKT_AUX_TX_P0_FLDMASK                                   0x300
#define RO_IO_LOOPBKT_AUX_TX_P0_FLDMASK_POS                               8
#define RO_IO_LOOPBKT_AUX_TX_P0_FLDMASK_LEN                               2

#define SEL_TCLK_AUX_TX_P0_FLDMASK                                        0x3000
#define SEL_TCLK_AUX_TX_P0_FLDMASK_POS                                    12
#define SEL_TCLK_AUX_TX_P0_FLDMASK_LEN                                    2

#define TESTEN_ASIO_AUX_TX_P0_FLDMASK                                     0x4000
#define TESTEN_ASIO_AUX_TX_P0_FLDMASK_POS                                 14
#define TESTEN_ASIO_AUX_TX_P0_FLDMASK_LEN                                 1

#define REG_3688_AUX_TX_P0                                                (0x3688)
#define TEST_AUXRX_VTH_AUX_TX_P0_FLDMASK                                  0x7
#define TEST_AUXRX_VTH_AUX_TX_P0_FLDMASK_POS                              0
#define TEST_AUXRX_VTH_AUX_TX_P0_FLDMASK_LEN                              3

#define REG_368C_AUX_TX_P0                                                (0x368C)
#define RX_FIFO_DONE_AUX_TX_P0_FLDMASK                                    0x1
#define RX_FIFO_DONE_AUX_TX_P0_FLDMASK_POS                                0
#define RX_FIFO_DONE_AUX_TX_P0_FLDMASK_LEN                                1

#define RX_FIFO_DONE_CLR_AUX_TX_P0_FLDMASK                                0x2
#define RX_FIFO_DONE_CLR_AUX_TX_P0_FLDMASK_POS                            1
#define RX_FIFO_DONE_CLR_AUX_TX_P0_FLDMASK_LEN                            1

#define TX_FIFO_DONE_AUX_TX_P0_FLDMASK                                    0x4
#define TX_FIFO_DONE_AUX_TX_P0_FLDMASK_POS                                2
#define TX_FIFO_DONE_AUX_TX_P0_FLDMASK_LEN                                1

#define TX_FIFO_DONE_CLR_AUX_TX_P0_FLDMASK                                0x8
#define TX_FIFO_DONE_CLR_AUX_TX_P0_FLDMASK_POS                            3
#define TX_FIFO_DONE_CLR_AUX_TX_P0_FLDMASK_LEN                            1

#define REG_3690_AUX_TX_P0                                                (0x3690)
#define DATA_LOW_CNT_THRD_AUX_TX_P0_FLDMASK                               0x7f
#define DATA_LOW_CNT_THRD_AUX_TX_P0_FLDMASK_POS                           0
#define DATA_LOW_CNT_THRD_AUX_TX_P0_FLDMASK_LEN                           7

#define AUX_LTTPR_TIMEOUT_DISABLE_AUX_TX_P0_FLDMASK                       0x80
#define AUX_LTTPR_TIMEOUT_DISABLE_AUX_TX_P0_FLDMASK_POS                   7
#define AUX_LTTPR_TIMEOUT_DISABLE_AUX_TX_P0_FLDMASK_LEN                   1

#define RX_REPLY_COMPLETE_MODE_AUX_TX_P0_FLDMASK                          0x100
#define RX_REPLY_COMPLETE_MODE_AUX_TX_P0_FLDMASK_POS                      8
#define RX_REPLY_COMPLETE_MODE_AUX_TX_P0_FLDMASK_LEN                      1

#define REG_3694_AUX_TX_P0 (0x3694)
#define AUX_LTTPR_TIMEOUT_THRD_AUX_TX_P0_FLDMASK                          0xffff
#define AUX_LTTPR_TIMEOUT_THRD_AUX_TX_P0_FLDMASK_POS                      0
#define AUX_LTTPR_TIMEOUT_THRD_AUX_TX_P0_FLDMASK_LEN                      16

#define REG_3698_AUX_TX_P0 (0x3698)
#define TIMER_RECORD_AUX_TX_P0_FLDMASK                                    0xffff
#define TIMER_RECORD_AUX_TX_P0_FLDMASK_POS                                0
#define TIMER_RECORD_AUX_TX_P0_FLDMASK_LEN                                16

#define REG_369C_AUX_TX_P0 (0x369C)
#define DP_TX_INT_STATUS_31_TO_16_AUX_TX_P0_FLDMASK                       0xffff
#define DP_TX_INT_STATUS_31_TO_16_AUX_TX_P0_FLDMASK_POS                   0
#define DP_TX_INT_STATUS_31_TO_16_AUX_TX_P0_FLDMASK_LEN                   16

#define REG_36A0_AUX_TX_P0 (0x36A0)
#define DP_TX_INT_MASK_31_TO_16_AUX_TX_P0_FLDMASK                         0xffff
#define DP_TX_INT_MASK_31_TO_16_AUX_TX_P0_FLDMASK_POS                     0
#define DP_TX_INT_MASK_31_TO_16_AUX_TX_P0_FLDMASK_LEN                     16

#define REG_36A4_AUX_TX_P0 (0x36A4)
#define DP_TX_INT_FORCE_31_TO_16_AUX_TX_P0_FLDMASK                        0xffff
#define DP_TX_INT_FORCE_31_TO_16_AUX_TX_P0_FLDMASK_POS                    0
#define DP_TX_INT_FORCE_31_TO_16_AUX_TX_P0_FLDMASK_LEN                    16

#define REG_36A8_AUX_TX_P0 (0x36A8)
#define DP_TX_INT_CLR_31_TO_16_AUX_TX_P0_FLDMASK                          0xffff
#define DP_TX_INT_CLR_31_TO_16_AUX_TX_P0_FLDMASK_POS                      0
#define DP_TX_INT_CLR_31_TO_16_AUX_TX_P0_FLDMASK_LEN                      16

#define REG_36C0_AUX_TX_P0 (0x36C0)
#define RX_GTC_VALUE_0_AUX_TX_P0_FLDMASK                                  0xffff
#define RX_GTC_VALUE_0_AUX_TX_P0_FLDMASK_POS                              0
#define RX_GTC_VALUE_0_AUX_TX_P0_FLDMASK_LEN                              16

#define REG_36C4_AUX_TX_P0                                                (0x36C4)
#define RX_GTC_VALUE_1_AUX_TX_P0_FLDMASK                                  0xffff
#define RX_GTC_VALUE_1_AUX_TX_P0_FLDMASK_POS                              0
#define RX_GTC_VALUE_1_AUX_TX_P0_FLDMASK_LEN                              16

#define REG_36C8_AUX_TX_P0                                                (0x36C8)
#define RX_GTC_MASTER_REQ_AUX_TX_P0_FLDMASK                               0x1
#define RX_GTC_MASTER_REQ_AUX_TX_P0_FLDMASK_POS                           0
#define RX_GTC_MASTER_REQ_AUX_TX_P0_FLDMASK_LEN                           1

#define TX_GTC_VALUE_PHASE_SKEW_EN_AUX_TX_P0_FLDMASK                      0x2
#define TX_GTC_VALUE_PHASE_SKEW_EN_AUX_TX_P0_FLDMASK_POS                  1
#define TX_GTC_VALUE_PHASE_SKEW_EN_AUX_TX_P0_FLDMASK_LEN                  1

#define RX_GTC_FREQ_LOCK_DONE_AUX_TX_P0_FLDMASK                           0x4
#define RX_GTC_FREQ_LOCK_DONE_AUX_TX_P0_FLDMASK_POS                       2
#define RX_GTC_FREQ_LOCK_DONE_AUX_TX_P0_FLDMASK_LEN                       1

#define REG_36CC_AUX_TX_P0                                                (0x36CC)
#define RX_GTC_PHASE_SKEW_OFFSET_AUX_TX_P0_FLDMASK                        0xffff
#define RX_GTC_PHASE_SKEW_OFFSET_AUX_TX_P0_FLDMASK_POS                    0
#define RX_GTC_PHASE_SKEW_OFFSET_AUX_TX_P0_FLDMASK_LEN                    16

#define REG_36D0_AUX_TX_P0                                                (0x36D0)
#define TX_GTC_VALUE_0_AUX_TX_P0_FLDMASK                                  0xffff
#define TX_GTC_VALUE_0_AUX_TX_P0_FLDMASK_POS                              0
#define TX_GTC_VALUE_0_AUX_TX_P0_FLDMASK_LEN                              16

#define REG_36D4_AUX_TX_P0                                                (0x36D4)
#define TX_GTC_VALUE_1_AUX_TX_P0_FLDMASK                                  0xffff
#define TX_GTC_VALUE_1_AUX_TX_P0_FLDMASK_POS                              0
#define TX_GTC_VALUE_1_AUX_TX_P0_FLDMASK_LEN                              16

#define REG_36D8_AUX_TX_P0                                                (0x36D8)
#define RX_GTC_VALUE_PHASE_SKEW_EN_AUX_TX_P0_FLDMASK                      0x1
#define RX_GTC_VALUE_PHASE_SKEW_EN_AUX_TX_P0_FLDMASK_POS                  0
#define RX_GTC_VALUE_PHASE_SKEW_EN_AUX_TX_P0_FLDMASK_LEN                  1

#define TX_GTC_FREQ_LOCK_DONE_AUX_TX_P0_FLDMASK                           0x2
#define TX_GTC_FREQ_LOCK_DONE_AUX_TX_P0_FLDMASK_POS                       1
#define TX_GTC_FREQ_LOCK_DONE_AUX_TX_P0_FLDMASK_LEN                       1

#define TX_GTC_VALUE_PHASE_ADJUST_EN_AUX_TX_P0_FLDMASK                    0x4
#define TX_GTC_VALUE_PHASE_ADJUST_EN_AUX_TX_P0_FLDMASK_POS                2
#define TX_GTC_VALUE_PHASE_ADJUST_EN_AUX_TX_P0_FLDMASK_LEN                1

#define REG_36DC_AUX_TX_P0                                                (0x36DC)
#define TX_GTC_PHASE_SKEW_OFFSET_AUX_TX_P0_FLDMASK                        0xffff
#define TX_GTC_PHASE_SKEW_OFFSET_AUX_TX_P0_FLDMASK_POS                    0
#define TX_GTC_PHASE_SKEW_OFFSET_AUX_TX_P0_FLDMASK_LEN                    16

#define REG_36E0_AUX_TX_P0                                                (0x36E0)
#define GTC_STATE_AUX_TX_P0_FLDMASK                                       0xf
#define GTC_STATE_AUX_TX_P0_FLDMASK_POS                                   0
#define GTC_STATE_AUX_TX_P0_FLDMASK_LEN                                   4

#define RX_MASTER_LOCK_ACCQUI_CHKTIME_AUX_TX_P0_FLDMASK                   0xf0
#define RX_MASTER_LOCK_ACCQUI_CHKTIME_AUX_TX_P0_FLDMASK_POS               4
#define RX_MASTER_LOCK_ACCQUI_CHKTIME_AUX_TX_P0_FLDMASK_LEN               4

#define FREQ_AUX_TX_P0_FLDMASK                                            0xff00
#define FREQ_AUX_TX_P0_FLDMASK_POS                                        8
#define FREQ_AUX_TX_P0_FLDMASK_LEN                                        8

#define REG_36E4_AUX_TX_P0                                                (0x36E4)
#define GTC_TX_1M_ADD_VAL_AUX_TX_P0_FLDMASK                               0x3ff
#define GTC_TX_1M_ADD_VAL_AUX_TX_P0_FLDMASK_POS                           0
#define GTC_TX_1M_ADD_VAL_AUX_TX_P0_FLDMASK_LEN                           10

#define GTC_TX_10M_ADD_VAL_AUX_TX_P0_FLDMASK                              0xf000
#define GTC_TX_10M_ADD_VAL_AUX_TX_P0_FLDMASK_POS                          12
#define GTC_TX_10M_ADD_VAL_AUX_TX_P0_FLDMASK_LEN                          4

#define REG_36E8_AUX_TX_P0                                                (0x36E8)
#define CHK_TX_PH_ADJUST_CHK_EN_AUX_TX_P0_FLDMASK                         0x1
#define CHK_TX_PH_ADJUST_CHK_EN_AUX_TX_P0_FLDMASK_POS                     0
#define CHK_TX_PH_ADJUST_CHK_EN_AUX_TX_P0_FLDMASK_LEN                     1

#define TX_SLAVE_WAIT_SKEW_EN_AUX_TX_P0_FLDMASK                           0x2
#define TX_SLAVE_WAIT_SKEW_EN_AUX_TX_P0_FLDMASK_POS                       1
#define TX_SLAVE_WAIT_SKEW_EN_AUX_TX_P0_FLDMASK_LEN                       1

#define GTC_SEND_RCV_EN_AUX_TX_P0_FLDMASK                                 0x4
#define GTC_SEND_RCV_EN_AUX_TX_P0_FLDMASK_POS                             2
#define GTC_SEND_RCV_EN_AUX_TX_P0_FLDMASK_LEN                             1

#define AUXTX_HW_ACCS_EN_AUX_TX_P0_FLDMASK                                0x8
#define AUXTX_HW_ACCS_EN_AUX_TX_P0_FLDMASK_POS                            3
#define AUXTX_HW_ACCS_EN_AUX_TX_P0_FLDMASK_LEN                            1

#define GTC_TX_MASTER_EN_AUX_TX_P0_FLDMASK                                0x10
#define GTC_TX_MASTER_EN_AUX_TX_P0_FLDMASK_POS                            4
#define GTC_TX_MASTER_EN_AUX_TX_P0_FLDMASK_LEN                            1

#define GTC_TX_SLAVE_EN_AUX_TX_P0_FLDMASK                                 0x20
#define GTC_TX_SLAVE_EN_AUX_TX_P0_FLDMASK_POS                             5
#define GTC_TX_SLAVE_EN_AUX_TX_P0_FLDMASK_LEN                             1

#define OFFSET_TRY_NUM_AUX_TX_P0_FLDMASK                                  0xf00
#define OFFSET_TRY_NUM_AUX_TX_P0_FLDMASK_POS                              8
#define OFFSET_TRY_NUM_AUX_TX_P0_FLDMASK_LEN                              4

#define HW_SW_ARBIT_AUX_TX_P0_FLDMASK                                     0xc000
#define HW_SW_ARBIT_AUX_TX_P0_FLDMASK_POS                                 14
#define HW_SW_ARBIT_AUX_TX_P0_FLDMASK_LEN                                 2

#define REG_36EC_AUX_TX_P0                                                (0x36EC)
#define GTC_DB_OPTION_AUX_TX_P0_FLDMASK                                   0x7
#define GTC_DB_OPTION_AUX_TX_P0_FLDMASK_POS                               0
#define GTC_DB_OPTION_AUX_TX_P0_FLDMASK_LEN                               3

#define TX_SLAVE_CHK_RX_LCK_EN_AUX_TX_P0_FLDMASK                          0x8
#define TX_SLAVE_CHK_RX_LCK_EN_AUX_TX_P0_FLDMASK_POS                      3
#define TX_SLAVE_CHK_RX_LCK_EN_AUX_TX_P0_FLDMASK_LEN                      1

#define GTC_PUL_DELAY_AUX_TX_P0_FLDMASK                                   0xff00
#define GTC_PUL_DELAY_AUX_TX_P0_FLDMASK_POS                               8
#define GTC_PUL_DELAY_AUX_TX_P0_FLDMASK_LEN                               8

#define REG_36F0_AUX_TX_P0                                                (0x36F0)
#define GTC_TX_LCK_ACQ_SEND_NUM_AUX_TX_P0_FLDMASK                         0x1f
#define GTC_TX_LCK_ACQ_SEND_NUM_AUX_TX_P0_FLDMASK_POS                     0
#define GTC_TX_LCK_ACQ_SEND_NUM_AUX_TX_P0_FLDMASK_LEN                     5

#define REG_36F4_AUX_TX_P0                                                (0x36F4)
#define IDLE_TO_PRECHARGE_DATA_ONE_EN_AUX_TX_P0_FLDMASK                         0x1
#define IDLE_TO_PRECHARGE_DATA_ONE_EN_AUX_TX_P0_FLDMASK_POS                     0
#define IDLE_TO_PRECHARGE_DATA_ONE_EN_AUX_TX_P0_FLDMASK_LEN                     1

#define AUX_TIMEOUT_THR_EXTEN2_AUX_TX_P0_FLDMASK                         0x30
#define AUX_TIMEOUT_THR_EXTEN2_AUX_TX_P0_FLDMASK_POS                     4
#define AUX_TIMEOUT_THR_EXTEN2_AUX_TX_P0_FLDMASK_LEN                     2

#define REG_3700_AUX_TX_P0                                                (0x3700)
#define AUX_PHYWAKE_MODE_AUX_TX_P0_FLDMASK                                0x1
#define AUX_PHYWAKE_MODE_AUX_TX_P0_FLDMASK_POS                            0
#define AUX_PHYWAKE_MODE_AUX_TX_P0_FLDMASK_LEN                            1

#define AUX_PHYWAKE_ONLY_AUX_TX_P0_FLDMASK                                0x2
#define AUX_PHYWAKE_ONLY_AUX_TX_P0_FLDMASK_POS                            1
#define AUX_PHYWAKE_ONLY_AUX_TX_P0_FLDMASK_LEN                            1

#define PHYWAKE_PRE_NUM_AUX_TX_P0_FLDMASK                                 0x70
#define PHYWAKE_PRE_NUM_AUX_TX_P0_FLDMASK_POS                             4
#define PHYWAKE_PRE_NUM_AUX_TX_P0_FLDMASK_LEN                             3

#define REG_3704_AUX_TX_P0                                                (0x3704)
#define AUX_PHYWAKE_ACK_RECV_COMPLETE_IRQ_AUX_TX_P0_FLDMASK               0x1
#define AUX_PHYWAKE_ACK_RECV_COMPLETE_IRQ_AUX_TX_P0_FLDMASK_POS           0
#define AUX_PHYWAKE_ACK_RECV_COMPLETE_IRQ_AUX_TX_P0_FLDMASK_LEN           1

#define AUX_TX_FIFO_WRITE_DATA_NEW_MODE_TOGGLE_AUX_TX_P0_FLDMASK          0x2
#define AUX_TX_FIFO_WRITE_DATA_NEW_MODE_TOGGLE_AUX_TX_P0_FLDMASK_POS      1
#define AUX_TX_FIFO_WRITE_DATA_NEW_MODE_TOGGLE_AUX_TX_P0_FLDMASK_LEN      1

#define AUX_TX_FIFO_NEW_MODE_EN_AUX_TX_P0_FLDMASK                         0x4
#define AUX_TX_FIFO_NEW_MODE_EN_AUX_TX_P0_FLDMASK_POS                     2
#define AUX_TX_FIFO_NEW_MODE_EN_AUX_TX_P0_FLDMASK_LEN                     1

#define REG_3708_AUX_TX_P0                                                (0x3708)
#define AUX_TX_FIFO_WRITE_DATA_BYTE0_AUX_TX_P0_FLDMASK                    0xff
#define AUX_TX_FIFO_WRITE_DATA_BYTE0_AUX_TX_P0_FLDMASK_POS                0
#define AUX_TX_FIFO_WRITE_DATA_BYTE0_AUX_TX_P0_FLDMASK_LEN                8

#define AUX_TX_FIFO_WRITE_DATA_BYTE1_AUX_TX_P0_FLDMASK                    0xff00
#define AUX_TX_FIFO_WRITE_DATA_BYTE1_AUX_TX_P0_FLDMASK_POS                8
#define AUX_TX_FIFO_WRITE_DATA_BYTE1_AUX_TX_P0_FLDMASK_LEN                8

#define REG_370C_AUX_TX_P0                                                (0x370C)
#define AUX_TX_FIFO_WRITE_DATA_BYTE2_AUX_TX_P0_FLDMASK                    0xff
#define AUX_TX_FIFO_WRITE_DATA_BYTE2_AUX_TX_P0_FLDMASK_POS                0
#define AUX_TX_FIFO_WRITE_DATA_BYTE2_AUX_TX_P0_FLDMASK_LEN                8

#define AUX_TX_FIFO_WRITE_DATA_BYTE3_AUX_TX_P0_FLDMASK                    0xff00
#define AUX_TX_FIFO_WRITE_DATA_BYTE3_AUX_TX_P0_FLDMASK_POS                8
#define AUX_TX_FIFO_WRITE_DATA_BYTE3_AUX_TX_P0_FLDMASK_LEN                8

#define REG_3710_AUX_TX_P0                                                (0x3710)
#define AUX_TX_FIFO_WRITE_DATA_BYTE4_AUX_TX_P0_FLDMASK                    0xff
#define AUX_TX_FIFO_WRITE_DATA_BYTE4_AUX_TX_P0_FLDMASK_POS                0
#define AUX_TX_FIFO_WRITE_DATA_BYTE4_AUX_TX_P0_FLDMASK_LEN                8

#define AUX_TX_FIFO_WRITE_DATA_BYTE5_AUX_TX_P0_FLDMASK                    0xff00
#define AUX_TX_FIFO_WRITE_DATA_BYTE5_AUX_TX_P0_FLDMASK_POS                8
#define AUX_TX_FIFO_WRITE_DATA_BYTE5_AUX_TX_P0_FLDMASK_LEN                8

#define REG_3714_AUX_TX_P0                                                (0x3714)
#define AUX_TX_FIFO_WRITE_DATA_BYTE6_AUX_TX_P0_FLDMASK                    0xff
#define AUX_TX_FIFO_WRITE_DATA_BYTE6_AUX_TX_P0_FLDMASK_POS                0
#define AUX_TX_FIFO_WRITE_DATA_BYTE6_AUX_TX_P0_FLDMASK_LEN                8

#define AUX_TX_FIFO_WRITE_DATA_BYTE7_AUX_TX_P0_FLDMASK                    0xff00
#define AUX_TX_FIFO_WRITE_DATA_BYTE7_AUX_TX_P0_FLDMASK_POS                8
#define AUX_TX_FIFO_WRITE_DATA_BYTE7_AUX_TX_P0_FLDMASK_LEN                8

#define REG_3718_AUX_TX_P0                                                (0x3718)
#define AUX_TX_FIFO_WRITE_DATA_BYTE8_AUX_TX_P0_FLDMASK                    0xff
#define AUX_TX_FIFO_WRITE_DATA_BYTE8_AUX_TX_P0_FLDMASK_POS                0
#define AUX_TX_FIFO_WRITE_DATA_BYTE8_AUX_TX_P0_FLDMASK_LEN                8

#define AUX_TX_FIFO_WRITE_DATA_BYTE9_AUX_TX_P0_FLDMASK                    0xff00
#define AUX_TX_FIFO_WRITE_DATA_BYTE9_AUX_TX_P0_FLDMASK_POS                8
#define AUX_TX_FIFO_WRITE_DATA_BYTE9_AUX_TX_P0_FLDMASK_LEN                8

#define REG_371C_AUX_TX_P0                                                (0x371C)
#define AUX_TX_FIFO_WRITE_DATA_BYTE10_AUX_TX_P0_FLDMASK                   0xff
#define AUX_TX_FIFO_WRITE_DATA_BYTE10_AUX_TX_P0_FLDMASK_POS               0
#define AUX_TX_FIFO_WRITE_DATA_BYTE10_AUX_TX_P0_FLDMASK_LEN               8

#define AUX_TX_FIFO_WRITE_DATA_BYTE11_AUX_TX_P0_FLDMASK                   0xff00
#define AUX_TX_FIFO_WRITE_DATA_BYTE11_AUX_TX_P0_FLDMASK_POS               8
#define AUX_TX_FIFO_WRITE_DATA_BYTE11_AUX_TX_P0_FLDMASK_LEN               8

#define REG_3720_AUX_TX_P0                                                (0x3720)
#define AUX_TX_FIFO_WRITE_DATA_BYTE12_AUX_TX_P0_FLDMASK                   0xff
#define AUX_TX_FIFO_WRITE_DATA_BYTE12_AUX_TX_P0_FLDMASK_POS               0
#define AUX_TX_FIFO_WRITE_DATA_BYTE12_AUX_TX_P0_FLDMASK_LEN               8

#define AUX_TX_FIFO_WRITE_DATA_BYTE13_AUX_TX_P0_FLDMASK                   0xff00
#define AUX_TX_FIFO_WRITE_DATA_BYTE13_AUX_TX_P0_FLDMASK_POS               8
#define AUX_TX_FIFO_WRITE_DATA_BYTE13_AUX_TX_P0_FLDMASK_LEN               8

#define REG_3724_AUX_TX_P0                                                (0x3724)
#define AUX_TX_FIFO_WRITE_DATA_BYTE14_AUX_TX_P0_FLDMASK                   0xff
#define AUX_TX_FIFO_WRITE_DATA_BYTE14_AUX_TX_P0_FLDMASK_POS               0
#define AUX_TX_FIFO_WRITE_DATA_BYTE14_AUX_TX_P0_FLDMASK_LEN               8

#define AUX_TX_FIFO_WRITE_DATA_BYTE15_AUX_TX_P0_FLDMASK                   0xff00
#define AUX_TX_FIFO_WRITE_DATA_BYTE15_AUX_TX_P0_FLDMASK_POS               8
#define AUX_TX_FIFO_WRITE_DATA_BYTE15_AUX_TX_P0_FLDMASK_LEN               8

#define REG_3740_AUX_TX_P0                                                (0x3740)
#define HPD_OEN_AUX_TX_P0_FLDMASK                                         0x1
#define HPD_OEN_AUX_TX_P0_FLDMASK_POS                                     0
#define HPD_OEN_AUX_TX_P0_FLDMASK_LEN                                     1

#define HPD_I_AUX_TX_P0_FLDMASK                                           0x2
#define HPD_I_AUX_TX_P0_FLDMASK_POS                                       1
#define HPD_I_AUX_TX_P0_FLDMASK_LEN                                       1

#define AUX_TX_CAL_AUX_TX_P0_FLDMASK                                      0x7f00
#define AUX_TX_CAL_AUX_TX_P0_FLDMASK_POS                                  8
#define AUX_TX_CAL_AUX_TX_P0_FLDMASK_LEN                                  7

#define REG_3744_AUX_TX_P0 (0x3744)
#define TEST_AUXRX_AUX_TX_P0_FLDMASK                                      0xffff
#define TEST_AUXRX_AUX_TX_P0_FLDMASK_POS                                  0
#define TEST_AUXRX_AUX_TX_P0_FLDMASK_LEN                                  16

#define REG_3748_AUX_TX_P0                                                (0x3748)
#define CK_XTAL_AUX_TX_P0_FLDMASK                                         0x1
#define CK_XTAL_AUX_TX_P0_FLDMASK_POS                                     0
#define CK_XTAL_AUX_TX_P0_FLDMASK_LEN                                     1

#define EN_FT_MUX_AUX_TX_P0_FLDMASK                                       0x2
#define EN_FT_MUX_AUX_TX_P0_FLDMASK_POS                                   1
#define EN_FT_MUX_AUX_TX_P0_FLDMASK_LEN                                   1

#define EN_GPIO_AUX_TX_P0_FLDMASK                                         0x4
#define EN_GPIO_AUX_TX_P0_FLDMASK_POS                                     2
#define EN_GPIO_AUX_TX_P0_FLDMASK_LEN                                     1

#define EN_HBR3_AUX_TX_P0_FLDMASK                                         0x8
#define EN_HBR3_AUX_TX_P0_FLDMASK_POS                                     3
#define EN_HBR3_AUX_TX_P0_FLDMASK_LEN                                     1

#define PD_NGATE_OV_AUX_TX_P0_FLDMASK                                     0x10
#define PD_NGATE_OV_AUX_TX_P0_FLDMASK_POS                                 4
#define PD_NGATE_OV_AUX_TX_P0_FLDMASK_LEN                                 1

#define PD_NGATE_OVEN_AUX_TX_P0_FLDMASK                                   0x20
#define PD_NGATE_OVEN_AUX_TX_P0_FLDMASK_POS                               5
#define PD_NGATE_OVEN_AUX_TX_P0_FLDMASK_LEN                               1

#define PD_VCM_OP_AUX_TX_P0_FLDMASK                                       0x40
#define PD_VCM_OP_AUX_TX_P0_FLDMASK_POS                                   6
#define PD_VCM_OP_AUX_TX_P0_FLDMASK_LEN                                   1

#define CK_XTAL_SW_AUX_TX_P0_FLDMASK                                      0x80
#define CK_XTAL_SW_AUX_TX_P0_FLDMASK_POS                                  7
#define CK_XTAL_SW_AUX_TX_P0_FLDMASK_LEN                                  1

#define SEL_FTMUX_AUX_TX_P0_FLDMASK                                       0x300
#define SEL_FTMUX_AUX_TX_P0_FLDMASK_POS                                   8
#define SEL_FTMUX_AUX_TX_P0_FLDMASK_LEN                                   2

#define GTC_EN_AUX_TX_P0_FLDMASK                                          0x400
#define GTC_EN_AUX_TX_P0_FLDMASK_POS                                      10
#define GTC_EN_AUX_TX_P0_FLDMASK_LEN                                      1

#define GTC_DATA_IN_MODE_AUX_TX_P0_FLDMASK                                0x800
#define GTC_DATA_IN_MODE_AUX_TX_P0_FLDMASK_POS                            11
#define GTC_DATA_IN_MODE_AUX_TX_P0_FLDMASK_LEN                            1

#define REG_374C_AUX_TX_P0                                                (0x374C)
#define AUX_VALID_DB_TH_AUX_TX_P0_FLDMASK                                 0xf
#define AUX_VALID_DB_TH_AUX_TX_P0_FLDMASK_POS                             0
#define AUX_VALID_DB_TH_AUX_TX_P0_FLDMASK_LEN                             4

#define CLK_AUX_MUX_VALID_EN_AUX_TX_P0_FLDMASK                            0x100
#define CLK_AUX_MUX_VALID_EN_AUX_TX_P0_FLDMASK_POS                        8
#define CLK_AUX_MUX_VALID_EN_AUX_TX_P0_FLDMASK_LEN                        1

#define CLK_AUX_MUX_VALID_INV_AUX_TX_P0_FLDMASK                           0x200
#define CLK_AUX_MUX_VALID_INV_AUX_TX_P0_FLDMASK_POS                       9
#define CLK_AUX_MUX_VALID_INV_AUX_TX_P0_FLDMASK_LEN                       1

#define CLK_AUX_MUX_VALID_SEL_AUX_TX_P0_FLDMASK                           0xc00
#define CLK_AUX_MUX_VALID_SEL_AUX_TX_P0_FLDMASK_POS                       10
#define CLK_AUX_MUX_VALID_SEL_AUX_TX_P0_FLDMASK_LEN                       2

#define CLK_AUX_MUX_DATA_EN_AUX_TX_P0_FLDMASK                             0x1000
#define CLK_AUX_MUX_DATA_EN_AUX_TX_P0_FLDMASK_POS                         12
#define CLK_AUX_MUX_DATA_EN_AUX_TX_P0_FLDMASK_LEN                         1

#define CLK_AUX_MUX_DATA_INV_AUX_TX_P0_FLDMASK                            0x2000
#define CLK_AUX_MUX_DATA_INV_AUX_TX_P0_FLDMASK_POS                        13
#define CLK_AUX_MUX_DATA_INV_AUX_TX_P0_FLDMASK_LEN                        1

#define CLK_AUX_MUX_DATA_SEL_AUX_TX_P0_FLDMASK                            0xc000
#define CLK_AUX_MUX_DATA_SEL_AUX_TX_P0_FLDMASK_POS                        14
#define CLK_AUX_MUX_DATA_SEL_AUX_TX_P0_FLDMASK_LEN                        2

#define REG_3750_AUX_TX_P0 (0x3750)
#define DFP_REPLY_LEN_RST_AUX_TX_P0_FLDMASK                               0x1
#define DFP_REPLY_LEN_RST_AUX_TX_P0_FLDMASK_POS                           0
#define DFP_REPLY_LEN_RST_AUX_TX_P0_FLDMASK_LEN                           1

#define LTTPR_CTRL_UFP2DFP_REQ_ANA_EN_AUX_TX_P0_FLDMASK                   0x2
#define LTTPR_CTRL_UFP2DFP_REQ_ANA_EN_AUX_TX_P0_FLDMASK_POS               1
#define LTTPR_CTRL_UFP2DFP_REQ_ANA_EN_AUX_TX_P0_FLDMASK_LEN               1

#define LTTPR_CTRL_DFP_REQ_HW_AUX_TX_P0_FLDMASK                           0x4
#define LTTPR_CTRL_DFP_REQ_HW_AUX_TX_P0_FLDMASK_POS                       2
#define LTTPR_CTRL_DFP_REQ_HW_AUX_TX_P0_FLDMASK_LEN                       1

#define TUNNEL_DFP_REQ_HW_AUX_TX_P0_FLDMASK                               0x8
#define TUNNEL_DFP_REQ_HW_AUX_TX_P0_FLDMASK_POS                           3
#define TUNNEL_DFP_REQ_HW_AUX_TX_P0_FLDMASK_LEN                           1

#define DFP_REPLY_IN_ADP_AUX_TX_P0_FLDMASK                                0x10
#define DFP_REPLY_IN_ADP_AUX_TX_P0_FLDMASK_POS                            4
#define DFP_REPLY_IN_ADP_AUX_TX_P0_FLDMASK_LEN                            1

#define DFP_REPLY_OUT_ADP_AUX_TX_P0_FLDMASK                               0x20
#define DFP_REPLY_OUT_ADP_AUX_TX_P0_FLDMASK_POS                           5
#define DFP_REPLY_OUT_ADP_AUX_TX_P0_FLDMASK_LEN                           1

#define LTTPR_SW2HW_REQ_CLR_DIS_AUX_TX_P0_FLDMASK                         0x40
#define LTTPR_SW2HW_REQ_CLR_DIS_AUX_TX_P0_FLDMASK_POS                     6
#define LTTPR_SW2HW_REQ_CLR_DIS_AUX_TX_P0_FLDMASK_LEN                     1

#define SAVED_REQ_CLR_AUX_TX_P0_FLDMASK                                   0x100
#define SAVED_REQ_CLR_AUX_TX_P0_FLDMASK_POS                               8
#define SAVED_REQ_CLR_AUX_TX_P0_FLDMASK_LEN                               1

#define REG_3754_AUX_TX_P0 (0x3754)
#define TRAIN_LOOP_EN_AUX_TX_P0_FLDMASK                                   0x1
#define TRAIN_LOOP_EN_AUX_TX_P0_FLDMASK_POS                               0
#define TRAIN_LOOP_EN_AUX_TX_P0_FLDMASK_LEN                               1

#define TRAIN_LOOP_02216H_EN_AUX_TX_P0_FLDMASK                            0x2
#define TRAIN_LOOP_02216H_EN_AUX_TX_P0_FLDMASK_POS                        1
#define TRAIN_LOOP_02216H_EN_AUX_TX_P0_FLDMASK_LEN                        1

#define TRAIN_LOOP_00103H_LENGTH_AUX_TX_P0_FLDMASK                        0xc
#define TRAIN_LOOP_00103H_LENGTH_AUX_TX_P0_FLDMASK_POS                    2
#define TRAIN_LOOP_00103H_LENGTH_AUX_TX_P0_FLDMASK_LEN                    2

#define TRAIN_LOOP_DEFER_CNT_THRD_AUX_TX_P0_FLDMASK                       0xf0
#define TRAIN_LOOP_DEFER_CNT_THRD_AUX_TX_P0_FLDMASK_POS                   4
#define TRAIN_LOOP_DEFER_CNT_THRD_AUX_TX_P0_FLDMASK_LEN                   4

#define TRAIN_LOOP_START_AUX_TX_P0_FLDMASK                                0x100
#define TRAIN_LOOP_START_AUX_TX_P0_FLDMASK_POS                            8
#define TRAIN_LOOP_START_AUX_TX_P0_FLDMASK_LEN                            1

#define TRAIN_LOOP_RST_AUX_TX_P0_FLDMASK                                  0x200
#define TRAIN_LOOP_RST_AUX_TX_P0_FLDMASK_POS                              9
#define TRAIN_LOOP_RST_AUX_TX_P0_FLDMASK_LEN                              1

#define REG_3758_AUX_TX_P0 (0x3758)
#define TRAIN_LOOP_00103H_AUX_TX_P0_FLDMASK                               0xff
#define TRAIN_LOOP_00103H_AUX_TX_P0_FLDMASK_POS                           0
#define TRAIN_LOOP_00103H_AUX_TX_P0_FLDMASK_LEN                           8

#define TRAIN_LOOP_00104H_AUX_TX_P0_FLDMASK                               0xff00
#define TRAIN_LOOP_00104H_AUX_TX_P0_FLDMASK_POS                           8
#define TRAIN_LOOP_00104H_AUX_TX_P0_FLDMASK_LEN                           8

#define REG_375C_AUX_TX_P0 (0x375C)
#define TRAIN_LOOP_00105H_AUX_TX_P0_FLDMASK                               0xff
#define TRAIN_LOOP_00105H_AUX_TX_P0_FLDMASK_POS                           0
#define TRAIN_LOOP_00105H_AUX_TX_P0_FLDMASK_LEN                           8

#define TRAIN_LOOP_00106H_AUX_TX_P0_FLDMASK                               0xff00
#define TRAIN_LOOP_00106H_AUX_TX_P0_FLDMASK_POS                           8
#define TRAIN_LOOP_00106H_AUX_TX_P0_FLDMASK_LEN                           8

#define REG_3760_AUX_TX_P0 (0x3760)
#define TRAIN_LOOP_RD_INTERVAL_100US_AUX_TX_P0_FLDMASK                    0x1fff
#define TRAIN_LOOP_RD_INTERVAL_100US_AUX_TX_P0_FLDMASK_POS                0
#define TRAIN_LOOP_RD_INTERVAL_100US_AUX_TX_P0_FLDMASK_LEN                13

#define REG_3764_AUX_TX_P0 (0x3764)
#define TRAIN_LOOP_00103H_REPLY_CMD_AUX_TX_P0_FLDMASK                     0xf
#define TRAIN_LOOP_00103H_REPLY_CMD_AUX_TX_P0_FLDMASK_POS                 0
#define TRAIN_LOOP_00103H_REPLY_CMD_AUX_TX_P0_FLDMASK_LEN                 4

#define TRAIN_LOOP_00202H_REPLY_CMD_AUX_TX_P0_FLDMASK                     0xf0
#define TRAIN_LOOP_00202H_REPLY_CMD_AUX_TX_P0_FLDMASK_POS                 4
#define TRAIN_LOOP_00202H_REPLY_CMD_AUX_TX_P0_FLDMASK_LEN                 4

#define TRAIN_LOOP_00202H_AUX_TX_P0_FLDMASK                               0xff00
#define TRAIN_LOOP_00202H_AUX_TX_P0_FLDMASK_POS                           8
#define TRAIN_LOOP_00202H_AUX_TX_P0_FLDMASK_LEN                           8

#define REG_3768_AUX_TX_P0 (0x3768)
#define TRAIN_LOOP_00203H_AUX_TX_P0_FLDMASK                               0xff
#define TRAIN_LOOP_00203H_AUX_TX_P0_FLDMASK_POS                           0
#define TRAIN_LOOP_00203H_AUX_TX_P0_FLDMASK_LEN                           8

#define TRAIN_LOOP_00204H_AUX_TX_P0_FLDMASK                               0xff00
#define TRAIN_LOOP_00204H_AUX_TX_P0_FLDMASK_POS                           8
#define TRAIN_LOOP_00204H_AUX_TX_P0_FLDMASK_LEN                           8

#define REG_376C_AUX_TX_P0 (0x376C)
#define TRAIN_LOOP_00205H_AUX_TX_P0_FLDMASK                               0xff
#define TRAIN_LOOP_00205H_AUX_TX_P0_FLDMASK_POS                           0
#define TRAIN_LOOP_00205H_AUX_TX_P0_FLDMASK_LEN                           8

#define TRAIN_LOOP_00206H_AUX_TX_P0_FLDMASK                               0xff00
#define TRAIN_LOOP_00206H_AUX_TX_P0_FLDMASK_POS                           8
#define TRAIN_LOOP_00206H_AUX_TX_P0_FLDMASK_LEN                           8

#define REG_3770_AUX_TX_P0 (0x3770)
#define TRAIN_LOOP_00207H_AUX_TX_P0_FLDMASK                               0xff
#define TRAIN_LOOP_00207H_AUX_TX_P0_FLDMASK_POS                           0
#define TRAIN_LOOP_00207H_AUX_TX_P0_FLDMASK_LEN                           8

#define TRAIN_LOOP_02216H_AUX_TX_P0_FLDMASK                               0xff00
#define TRAIN_LOOP_02216H_AUX_TX_P0_FLDMASK_POS                           8
#define TRAIN_LOOP_02216H_AUX_TX_P0_FLDMASK_LEN                           8

#define REG_3774_AUX_TX_P0 (0x3774)
#define TRAIN_LOOP_02216H_REPLY_CMD_AUX_TX_P0_FLDMASK                     0xf
#define TRAIN_LOOP_02216H_REPLY_CMD_AUX_TX_P0_FLDMASK_POS                 0
#define TRAIN_LOOP_02216H_REPLY_CMD_AUX_TX_P0_FLDMASK_LEN                 4

#define TRAIN_LOOP_BREAK_STATE_AUX_TX_P0_FLDMASK                          0x70
#define TRAIN_LOOP_BREAK_STATE_AUX_TX_P0_FLDMASK_POS                      4
#define TRAIN_LOOP_BREAK_STATE_AUX_TX_P0_FLDMASK_LEN                      3

#define TRAIN_LOOP_FSM_STATE_AUX_TX_P0_FLDMASK                            0x700
#define TRAIN_LOOP_FSM_STATE_AUX_TX_P0_FLDMASK_POS                        8
#define TRAIN_LOOP_FSM_STATE_AUX_TX_P0_FLDMASK_LEN                        3

#define REG_3778_AUX_TX_P0 (0x3778)
#define TRAIN_LOOP_WAIT_MODE_EN_AUX_TX_P0_FLDMASK                         0x1
#define TRAIN_LOOP_WAIT_MODE_EN_AUX_TX_P0_FLDMASK_POS                     0
#define TRAIN_LOOP_WAIT_MODE_EN_AUX_TX_P0_FLDMASK_LEN                     1

#define TRAIN_LOOP_WAIT_MODE_READ_EN_AUX_TX_P0_FLDMASK                    0x2
#define TRAIN_LOOP_WAIT_MODE_READ_EN_AUX_TX_P0_FLDMASK_POS                1
#define TRAIN_LOOP_WAIT_MODE_READ_EN_AUX_TX_P0_FLDMASK_LEN                1

#define REG_3780_AUX_TX_P0 (0x3780)
#define AUX_RX_FIFO_DATA0_AUX_TX_P0_FLDMASK                               0xff
#define AUX_RX_FIFO_DATA0_AUX_TX_P0_FLDMASK_POS                           0
#define AUX_RX_FIFO_DATA0_AUX_TX_P0_FLDMASK_LEN                           8

#define AUX_RX_FIFO_DATA1_AUX_TX_P0_FLDMASK                               0xff00
#define AUX_RX_FIFO_DATA1_AUX_TX_P0_FLDMASK_POS                           8
#define AUX_RX_FIFO_DATA1_AUX_TX_P0_FLDMASK_LEN                           8

#define REG_3784_AUX_TX_P0 (0x3784)
#define AUX_RX_FIFO_DATA2_AUX_TX_P0_FLDMASK                               0xff
#define AUX_RX_FIFO_DATA2_AUX_TX_P0_FLDMASK_POS                           0
#define AUX_RX_FIFO_DATA2_AUX_TX_P0_FLDMASK_LEN                           8

#define AUX_RX_FIFO_DATA3_AUX_TX_P0_FLDMASK                               0xff00
#define AUX_RX_FIFO_DATA3_AUX_TX_P0_FLDMASK_POS                           8
#define AUX_RX_FIFO_DATA3_AUX_TX_P0_FLDMASK_LEN                           8

#define REG_3788_AUX_TX_P0 (0x3788)
#define AUX_RX_FIFO_DATA4_AUX_TX_P0_FLDMASK                               0xff
#define AUX_RX_FIFO_DATA4_AUX_TX_P0_FLDMASK_POS                           0
#define AUX_RX_FIFO_DATA4_AUX_TX_P0_FLDMASK_LEN                           8

#define AUX_RX_FIFO_DATA5_AUX_TX_P0_FLDMASK                               0xff00
#define AUX_RX_FIFO_DATA5_AUX_TX_P0_FLDMASK_POS                           8
#define AUX_RX_FIFO_DATA5_AUX_TX_P0_FLDMASK_LEN                           8

#define REG_378C_AUX_TX_P0 (0x378C)
#define AUX_RX_FIFO_DATA6_AUX_TX_P0_FLDMASK                               0xff
#define AUX_RX_FIFO_DATA6_AUX_TX_P0_FLDMASK_POS                           0
#define AUX_RX_FIFO_DATA6_AUX_TX_P0_FLDMASK_LEN                           8

#define AUX_RX_FIFO_DATA7_AUX_TX_P0_FLDMASK                               0xff00
#define AUX_RX_FIFO_DATA7_AUX_TX_P0_FLDMASK_POS                           8
#define AUX_RX_FIFO_DATA7_AUX_TX_P0_FLDMASK_LEN                           8

#define REG_3790_AUX_TX_P0 (0x3790)
#define AUX_RX_FIFO_DATA8_AUX_TX_P0_FLDMASK                               0xff
#define AUX_RX_FIFO_DATA8_AUX_TX_P0_FLDMASK_POS                           0
#define AUX_RX_FIFO_DATA8_AUX_TX_P0_FLDMASK_LEN                           8

#define AUX_RX_FIFO_DATA9_AUX_TX_P0_FLDMASK                               0xff00
#define AUX_RX_FIFO_DATA9_AUX_TX_P0_FLDMASK_POS                           8
#define AUX_RX_FIFO_DATA9_AUX_TX_P0_FLDMASK_LEN                           8

#define REG_3794_AUX_TX_P0 (0x3794)
#define AUX_RX_FIFO_DATA10_AUX_TX_P0_FLDMASK                              0xff
#define AUX_RX_FIFO_DATA10_AUX_TX_P0_FLDMASK_POS                          0
#define AUX_RX_FIFO_DATA10_AUX_TX_P0_FLDMASK_LEN                          8

#define AUX_RX_FIFO_DATA11_AUX_TX_P0_FLDMASK                              0xff00
#define AUX_RX_FIFO_DATA11_AUX_TX_P0_FLDMASK_POS                          8
#define AUX_RX_FIFO_DATA11_AUX_TX_P0_FLDMASK_LEN                          8

#define REG_3798_AUX_TX_P0 (0x3798)
#define AUX_RX_FIFO_DATA12_AUX_TX_P0_FLDMASK                              0xff
#define AUX_RX_FIFO_DATA12_AUX_TX_P0_FLDMASK_POS                          0
#define AUX_RX_FIFO_DATA12_AUX_TX_P0_FLDMASK_LEN                          8

#define AUX_RX_FIFO_DATA13_AUX_TX_P0_FLDMASK                              0xff00
#define AUX_RX_FIFO_DATA13_AUX_TX_P0_FLDMASK_POS                          8
#define AUX_RX_FIFO_DATA13_AUX_TX_P0_FLDMASK_LEN                          8

#define REG_379C_AUX_TX_P0 (0x379C)
#define AUX_RX_FIFO_DATA14_AUX_TX_P0_FLDMASK                              0xff
#define AUX_RX_FIFO_DATA14_AUX_TX_P0_FLDMASK_POS                          0
#define AUX_RX_FIFO_DATA14_AUX_TX_P0_FLDMASK_LEN                          8

#define AUX_RX_FIFO_DATA15_AUX_TX_P0_FLDMASK                              0xff00
#define AUX_RX_FIFO_DATA15_AUX_TX_P0_FLDMASK_POS                          8
#define AUX_RX_FIFO_DATA15_AUX_TX_P0_FLDMASK_LEN                          8

#define REG_37A0_AUX_TX_P0 (0x37A0)
#define HPD_DEB_THD_AUX_TX_P0_FLDMASK                                     0xf
#define HPD_DEB_THD_AUX_TX_P0_FLDMASK_POS                                 0
#define HPD_DEB_THD_AUX_TX_P0_FLDMASK_LEN                                 4

#define HPD_DISC_THD_AUX_TX_P0_FLDMASK                                    0xf0
#define HPD_DISC_THD_AUX_TX_P0_FLDMASK_POS                                4
#define HPD_DISC_THD_AUX_TX_P0_FLDMASK_LEN                                4

#define HPD_DISC_THD_OFFSET_AUX_TX_P0_FLDMASK                             0xf00
#define HPD_DISC_THD_OFFSET_AUX_TX_P0_FLDMASK_POS                         8
#define HPD_DISC_THD_OFFSET_AUX_TX_P0_FLDMASK_LEN                         4

#define HPD_CONN_THD_OFFSET_AUX_TX_P0_FLDMASK                             0xf000
#define HPD_CONN_THD_OFFSET_AUX_TX_P0_FLDMASK_POS                         12
#define HPD_CONN_THD_OFFSET_AUX_TX_P0_FLDMASK_LEN                         4

#define REG_37A4_AUX_TX_P0 (0x37A4)
#define IO_HPD_C_OV_EN_AUX_TX_P0_FLDMASK                                  0x1
#define IO_HPD_C_OV_EN_AUX_TX_P0_FLDMASK_POS                              0
#define IO_HPD_C_OV_EN_AUX_TX_P0_FLDMASK_LEN                              1

#define IO_HPD_C_OV_AUX_TX_P0_FLDMASK                                     0x2
#define IO_HPD_C_OV_AUX_TX_P0_FLDMASK_POS                                 1
#define IO_HPD_C_OV_AUX_TX_P0_FLDMASK_LEN                                 1

#define REG_37A8_AUX_TX_P0 (0x37A8)
#define TX_PWR_DN_SLOW_T1_AUX_TX_P0_FLDMASK                               0xf
#define TX_PWR_DN_SLOW_T1_AUX_TX_P0_FLDMASK_POS                           0
#define TX_PWR_DN_SLOW_T1_AUX_TX_P0_FLDMASK_LEN                           4

#define TX_PWR_DN_SLOW_T2_AUX_TX_P0_FLDMASK                               0xf0
#define TX_PWR_DN_SLOW_T2_AUX_TX_P0_FLDMASK_POS                           4
#define TX_PWR_DN_SLOW_T2_AUX_TX_P0_FLDMASK_LEN                           4

#define TX_PWR_DN_SLOW_EN_AUX_TX_P0_FLDMASK                               0x100
#define TX_PWR_DN_SLOW_EN_AUX_TX_P0_FLDMASK_POS                           8
#define TX_PWR_DN_SLOW_EN_AUX_TX_P0_FLDMASK_LEN                           1

#define REG_37C0_AUX_TX_P0 (0x37C0)
#define AUX_DRV_EN_TIME_THRD_AUX_TX_P0_FLDMASK                            0x1f
#define AUX_DRV_EN_TIME_THRD_AUX_TX_P0_FLDMASK_POS                        0
#define AUX_DRV_EN_TIME_THRD_AUX_TX_P0_FLDMASK_LEN                        5

#define AUX_DRV_DIS_TIME_THRD_AUX_TX_P0_FLDMASK                           0x1f00
#define AUX_DRV_DIS_TIME_THRD_AUX_TX_P0_FLDMASK_POS                       8
#define AUX_DRV_DIS_TIME_THRD_AUX_TX_P0_FLDMASK_LEN                       5

#define REG_37C4_AUX_TX_P0 (0x37C4)
#define AUX_WAIT_TRANSFER_TIME_THRD_AUX_TX_P0_FLDMASK                     0xff
#define AUX_WAIT_TRANSFER_TIME_THRD_AUX_TX_P0_FLDMASK_POS                 0
#define AUX_WAIT_TRANSFER_TIME_THRD_AUX_TX_P0_FLDMASK_LEN                 8

#define AUX_WAIT_RECEIVE_TIME_THRD_AUX_TX_P0_FLDMASK                      0xff00
#define AUX_WAIT_RECEIVE_TIME_THRD_AUX_TX_P0_FLDMASK_POS                  8
#define AUX_WAIT_RECEIVE_TIME_THRD_AUX_TX_P0_FLDMASK_LEN                  8

#define REG_37C8_AUX_TX_P0 (0x37C8)
#define MTK_ATOP_EN_AUX_TX_P0_FLDMASK                                     0x1
#define MTK_ATOP_EN_AUX_TX_P0_FLDMASK_POS                                 0
#define MTK_ATOP_EN_AUX_TX_P0_FLDMASK_LEN                                 1

#define REG_37CC_AUX_TX_P0 (0x37CC)
#define AUX_RX_UI_CNT_SYNC_LOW_THR_AUX_TX_P0_FLDMASK                      0x7f
#define AUX_RX_UI_CNT_SYNC_LOW_THR_AUX_TX_P0_FLDMASK_POS                  0
#define AUX_RX_UI_CNT_SYNC_LOW_THR_AUX_TX_P0_FLDMASK_LEN                  7

#define REG_37D0_AUX_TX_P0 (0x37D0)
#define LTTPR_EN_AUX_TX_P0_FLDMASK                                        0x1
#define LTTPR_EN_AUX_TX_P0_FLDMASK_POS                                    0
#define LTTPR_EN_AUX_TX_P0_FLDMASK_LEN                                    1

#define TUNNEL_EN_AUX_TX_P0_FLDMASK                                       0x2
#define TUNNEL_EN_AUX_TX_P0_FLDMASK_POS                                   1
#define TUNNEL_EN_AUX_TX_P0_FLDMASK_LEN                                   1

#define ENGINE_EN_PLUG_SEL_AUX_TX_P0_FLDMASK                              0x4
#define ENGINE_EN_PLUG_SEL_AUX_TX_P0_FLDMASK_POS                          2
#define ENGINE_EN_PLUG_SEL_AUX_TX_P0_FLDMASK_LEN                          1

#define HPD_PLUG_AUX_TX_P0_FLDMASK                                        0x8
#define HPD_PLUG_AUX_TX_P0_FLDMASK_POS                                    3
#define HPD_PLUG_AUX_TX_P0_FLDMASK_LEN                                    1

#define TUNNEL_NONTRANS_TIMEOUT_SEL_AUX_TX_P0_FLDMASK                     0x10
#define TUNNEL_NONTRANS_TIMEOUT_SEL_AUX_TX_P0_FLDMASK_POS                 4
#define TUNNEL_NONTRANS_TIMEOUT_SEL_AUX_TX_P0_FLDMASK_LEN                 1

#define HPD_TO_GLI_UFP_EN_AUX_TX_P0_FLDMASK                               0x20
#define HPD_TO_GLI_UFP_EN_AUX_TX_P0_FLDMASK_POS                           5
#define HPD_TO_GLI_UFP_EN_AUX_TX_P0_FLDMASK_LEN                           1

#define HPD_TYPEC_GLI_EN_AUX_TX_P0_FLDMASK                                0x40
#define HPD_TYPEC_GLI_EN_AUX_TX_P0_FLDMASK_POS                            6
#define HPD_TYPEC_GLI_EN_AUX_TX_P0_FLDMASK_LEN                            1

#define HPD_IRQ_CC_CLR_AUX_TX_P0_FLDMASK                                  0x80
#define HPD_IRQ_CC_CLR_AUX_TX_P0_FLDMASK_POS                              7
#define HPD_IRQ_CC_CLR_AUX_TX_P0_FLDMASK_LEN                              1

#define HPD_PLUG_CC_CLR_AUX_TX_P0_FLDMASK                                 0x100
#define HPD_PLUG_CC_CLR_AUX_TX_P0_FLDMASK_POS                             8
#define HPD_PLUG_CC_CLR_AUX_TX_P0_FLDMASK_LEN                             1

#define HPD_UNPLUG_CC_CLR_AUX_TX_P0_FLDMASK                               0x200
#define HPD_UNPLUG_CC_CLR_AUX_TX_P0_FLDMASK_POS                           9
#define HPD_UNPLUG_CC_CLR_AUX_TX_P0_FLDMASK_LEN                           1

#define HPD_IRQ_CC_EVENT_AUX_TX_P0_FLDMASK                                0x400
#define HPD_IRQ_CC_EVENT_AUX_TX_P0_FLDMASK_POS                            10
#define HPD_IRQ_CC_EVENT_AUX_TX_P0_FLDMASK_LEN                            1

#define HPD_PLUG_CC_EVENT_AUX_TX_P0_FLDMASK                               0x800
#define HPD_PLUG_CC_EVENT_AUX_TX_P0_FLDMASK_POS                           11
#define HPD_PLUG_CC_EVENT_AUX_TX_P0_FLDMASK_LEN                           1

#define HPD_UNPLUG_CC_EVENT_AUX_TX_P0_FLDMASK                             0x1000
#define HPD_UNPLUG_CC_EVENT_AUX_TX_P0_FLDMASK_POS                         12
#define HPD_UNPLUG_CC_EVENT_AUX_TX_P0_FLDMASK_LEN                         1

#define HPD_PLUG_STATUS_TYPEC_OV_EN_AUX_TX_P0_FLDMASK                     0x2000
#define HPD_PLUG_STATUS_TYPEC_OV_EN_AUX_TX_P0_FLDMASK_POS                 13
#define HPD_PLUG_STATUS_TYPEC_OV_EN_AUX_TX_P0_FLDMASK_LEN                 1

#define HPD_PLUG_STATUS_TYPEC_OV_AUX_TX_P0_FLDMASK                        0x4000
#define HPD_PLUG_STATUS_TYPEC_OV_AUX_TX_P0_FLDMASK_POS                    14
#define HPD_PLUG_STATUS_TYPEC_OV_AUX_TX_P0_FLDMASK_LEN                    1

#define REG_37E4_AUX_TX_P0 (0x37E4)
#define ARP_HIT_CNT_EN_AUX_TX_P0_FLDMASK                                  0x1
#define ARP_HIT_CNT_EN_AUX_TX_P0_FLDMASK_POS                              0
#define ARP_HIT_CNT_EN_AUX_TX_P0_FLDMASK_LEN                              1

#define EN_ARP_POLLING_HW_MODE_AUX_TX_P0_FLDMASK                          0x2
#define EN_ARP_POLLING_HW_MODE_AUX_TX_P0_FLDMASK_POS                      1
#define EN_ARP_POLLING_HW_MODE_AUX_TX_P0_FLDMASK_LEN                      1

#define RST_ARP_POLLING_HW_MODE_AUX_TX_P0_FLDMASK                         0x4
#define RST_ARP_POLLING_HW_MODE_AUX_TX_P0_FLDMASK_POS                     2
#define RST_ARP_POLLING_HW_MODE_AUX_TX_P0_FLDMASK_LEN                     1

#define PSR12_WAKEUP_HW_EN_AUX_TX_P0_FLDMASK                              0x8
#define PSR12_WAKEUP_HW_EN_AUX_TX_P0_FLDMASK_POS                          3
#define PSR12_WAKEUP_HW_EN_AUX_TX_P0_FLDMASK_LEN                          1

#define ARP_HW_POLLING_EN_AUX_TX_P0_FLDMASK                               0x10
#define ARP_HW_POLLING_EN_AUX_TX_P0_FLDMASK_POS                           4
#define ARP_HW_POLLING_EN_AUX_TX_P0_FLDMASK_LEN                           1

#define WAKEUP_EVENT_TO_SPM_EN_AUX_TX_P0_FLDMASK                          0x20
#define WAKEUP_EVENT_TO_SPM_EN_AUX_TX_P0_FLDMASK_POS                      5
#define WAKEUP_EVENT_TO_SPM_EN_AUX_TX_P0_FLDMASK_LEN                      1

#define PSR_AUTO_POLLING_EN_AUX_TX_P0_FLDMASK                             0x40
#define PSR_AUTO_POLLING_EN_AUX_TX_P0_FLDMASK_POS                         6
#define PSR_AUTO_POLLING_EN_AUX_TX_P0_FLDMASK_LEN                         1

#define REG_37E8_AUX_TX_P0 (0x37E8)
#define ARP_HIT_CNT_US_0_AUX_TX_P0_FLDMASK                                0xffff
#define ARP_HIT_CNT_US_0_AUX_TX_P0_FLDMASK_POS                            0
#define ARP_HIT_CNT_US_0_AUX_TX_P0_FLDMASK_LEN                            16

#define REG_37EC_AUX_TX_P0 (0x37EC)
#define ARP_HIT_CNT_US_1_AUX_TX_P0_FLDMASK                                0xf
#define ARP_HIT_CNT_US_1_AUX_TX_P0_FLDMASK_POS                            0
#define ARP_HIT_CNT_US_1_AUX_TX_P0_FLDMASK_LEN                            4

#define REG_37F0_AUX_TX_P0 (0x37F0)
#define ARP_HIT_CNT_US_TO_SPM_0_AUX_TX_P0_FLDMASK                         0xffff
#define ARP_HIT_CNT_US_TO_SPM_0_AUX_TX_P0_FLDMASK_POS                     0
#define ARP_HIT_CNT_US_TO_SPM_0_AUX_TX_P0_FLDMASK_LEN                     16

#define REG_37F4_AUX_TX_P0 (0x37F4)
#define ARP_HIT_CNT_US_TO_SPM_1_AUX_TX_P0_FLDMASK                         0xf
#define ARP_HIT_CNT_US_TO_SPM_1_AUX_TX_P0_FLDMASK_POS                     0
#define ARP_HIT_CNT_US_TO_SPM_1_AUX_TX_P0_FLDMASK_LEN                     4

#define REG_37F8_AUX_TX_P0 (0x37F8)
#define PSR_AUTO_POLLING_DPCD_0_AUX_TX_P0_FLDMASK                         0xffff
#define PSR_AUTO_POLLING_DPCD_0_AUX_TX_P0_FLDMASK_POS                     0
#define PSR_AUTO_POLLING_DPCD_0_AUX_TX_P0_FLDMASK_LEN                     16

#define REG_37FC_AUX_TX_P0 (0x37FC)
#define PSR_AUTO_POLLING_DPCD_1_AUX_TX_P0_FLDMASK                         0xf
#define PSR_AUTO_POLLING_DPCD_1_AUX_TX_P0_FLDMASK_POS                     0
#define PSR_AUTO_POLLING_DPCD_1_AUX_TX_P0_FLDMASK_LEN                     4

#define REG_3800_DP_MST_DPTX (0x3800)
#define MST_SW_RESET_DP_MST_DPTX_FLDMASK                                  0xffff
#define MST_SW_RESET_DP_MST_DPTX_FLDMASK_POS                              0
#define MST_SW_RESET_DP_MST_DPTX_FLDMASK_LEN                              16

#define REG_3804_DP_MST_DPTX (0x3804)
#define MST_FIFO_BIST_FAIL_1_DP_MST_DPTX_FLDMASK                          0x1
#define MST_FIFO_BIST_FAIL_1_DP_MST_DPTX_FLDMASK_POS                      0
#define MST_FIFO_BIST_FAIL_1_DP_MST_DPTX_FLDMASK_LEN                      1

#define MST_FIFO_BIST_FAIL_2_DP_MST_DPTX_FLDMASK                          0x2
#define MST_FIFO_BIST_FAIL_2_DP_MST_DPTX_FLDMASK_POS                      1
#define MST_FIFO_BIST_FAIL_2_DP_MST_DPTX_FLDMASK_LEN                      1

#define MST_FIFO_BIST_FAIL_3_DP_MST_DPTX_FLDMASK                          0x4
#define MST_FIFO_BIST_FAIL_3_DP_MST_DPTX_FLDMASK_POS                      2
#define MST_FIFO_BIST_FAIL_3_DP_MST_DPTX_FLDMASK_LEN                      1

#define MST_FIFO_BIST_FAIL_4_DP_MST_DPTX_FLDMASK                          0x8
#define MST_FIFO_BIST_FAIL_4_DP_MST_DPTX_FLDMASK_POS                      3
#define MST_FIFO_BIST_FAIL_4_DP_MST_DPTX_FLDMASK_LEN                      1

#define MST_FIFO_BIST_FAIL_5_DP_MST_DPTX_FLDMASK                          0x10
#define MST_FIFO_BIST_FAIL_5_DP_MST_DPTX_FLDMASK_POS                      4
#define MST_FIFO_BIST_FAIL_5_DP_MST_DPTX_FLDMASK_LEN                      1

#define MST_FIFO_BIST_FAIL_6_DP_MST_DPTX_FLDMASK                          0x20
#define MST_FIFO_BIST_FAIL_6_DP_MST_DPTX_FLDMASK_POS                      5
#define MST_FIFO_BIST_FAIL_6_DP_MST_DPTX_FLDMASK_LEN                      1

#define MST_FIFO_BIST_FAIL_7_DP_MST_DPTX_FLDMASK                          0x40
#define MST_FIFO_BIST_FAIL_7_DP_MST_DPTX_FLDMASK_POS                      6
#define MST_FIFO_BIST_FAIL_7_DP_MST_DPTX_FLDMASK_LEN                      1

#define MST_FIFO_BIST_FAIL_8_DP_MST_DPTX_FLDMASK                          0x80
#define MST_FIFO_BIST_FAIL_8_DP_MST_DPTX_FLDMASK_POS                      7
#define MST_FIFO_BIST_FAIL_8_DP_MST_DPTX_FLDMASK_LEN                      1

#define REG_3808_DP_MST_DPTX (0x3808)
#define MST_EN_TX_DP_MST_DPTX_FLDMASK                                     0x1
#define MST_EN_TX_DP_MST_DPTX_FLDMASK_POS                                 0
#define MST_EN_TX_DP_MST_DPTX_FLDMASK_LEN                                 1

#define LANE_NUM_TX_DP_MST_DPTX_FLDMASK                                   0xc
#define LANE_NUM_TX_DP_MST_DPTX_FLDMASK_POS                               2
#define LANE_NUM_TX_DP_MST_DPTX_FLDMASK_LEN                               2

#define REG_380C_DP_MST_DPTX (0x380C)
#define MST_TESTBUS_SEL_DP_MST_DPTX_FLDMASK                               0xff
#define MST_TESTBUS_SEL_DP_MST_DPTX_FLDMASK_POS                           0
#define MST_TESTBUS_SEL_DP_MST_DPTX_FLDMASK_LEN                           8

#define REG_3818_DP_MST_DPTX (0x3818)
#define ID_BUF_1_DP_MST_DPTX_FLDMASK                                      0x7f
#define ID_BUF_1_DP_MST_DPTX_FLDMASK_POS                                  0
#define ID_BUF_1_DP_MST_DPTX_FLDMASK_LEN                                  7

#define ID_BUF_2_DP_MST_DPTX_FLDMASK                                      0x7f00
#define ID_BUF_2_DP_MST_DPTX_FLDMASK_POS                                  8
#define ID_BUF_2_DP_MST_DPTX_FLDMASK_LEN                                  7

#define REG_381C_DP_MST_DPTX (0x381C)
#define ID_BUF_3_DP_MST_DPTX_FLDMASK                                      0x7f
#define ID_BUF_3_DP_MST_DPTX_FLDMASK_POS                                  0
#define ID_BUF_3_DP_MST_DPTX_FLDMASK_LEN                                  7

#define ID_BUF_4_DP_MST_DPTX_FLDMASK                                      0x7f00
#define ID_BUF_4_DP_MST_DPTX_FLDMASK_POS                                  8
#define ID_BUF_4_DP_MST_DPTX_FLDMASK_LEN                                  7

#define REG_3820_DP_MST_DPTX (0x3820)
#define ID_BUF_5_DP_MST_DPTX_FLDMASK                                      0x7f
#define ID_BUF_5_DP_MST_DPTX_FLDMASK_POS                                  0
#define ID_BUF_5_DP_MST_DPTX_FLDMASK_LEN                                  7

#define ID_BUF_6_DP_MST_DPTX_FLDMASK                                      0x7f00
#define ID_BUF_6_DP_MST_DPTX_FLDMASK_POS                                  8
#define ID_BUF_6_DP_MST_DPTX_FLDMASK_LEN                                  7

#define REG_3824_DP_MST_DPTX (0x3824)
#define ID_BUF_7_DP_MST_DPTX_FLDMASK                                      0x7f
#define ID_BUF_7_DP_MST_DPTX_FLDMASK_POS                                  0
#define ID_BUF_7_DP_MST_DPTX_FLDMASK_LEN                                  7

#define ID_BUF_8_DP_MST_DPTX_FLDMASK                                      0x7f00
#define ID_BUF_8_DP_MST_DPTX_FLDMASK_POS                                  8
#define ID_BUF_8_DP_MST_DPTX_FLDMASK_LEN                                  7

#define REG_3844_DP_MST_DPTX (0x3844)
#define MST_TX_FEC_EN_DP_MST_DPTX_FLDMASK                                 0x1
#define MST_TX_FEC_EN_DP_MST_DPTX_FLDMASK_POS                             0
#define MST_TX_FEC_EN_DP_MST_DPTX_FLDMASK_LEN                             1

#define FEC_EN_PATTERN_TRIG_DP_MST_DPTX_FLDMASK                           0x2
#define FEC_EN_PATTERN_TRIG_DP_MST_DPTX_FLDMASK_POS                       1
#define FEC_EN_PATTERN_TRIG_DP_MST_DPTX_FLDMASK_LEN                       1

#define FEC_DIS_PATTERN_TRIG_DP_MST_DPTX_FLDMASK                          0x4
#define FEC_DIS_PATTERN_TRIG_DP_MST_DPTX_FLDMASK_POS                      2
#define FEC_DIS_PATTERN_TRIG_DP_MST_DPTX_FLDMASK_LEN                      1

#define FEC_DIS_PATTERN_MODE_DP_MST_DPTX_FLDMASK                          0x30
#define FEC_DIS_PATTERN_MODE_DP_MST_DPTX_FLDMASK_POS                      4
#define FEC_DIS_PATTERN_MODE_DP_MST_DPTX_FLDMASK_LEN                      2

#define REG_3854_DP_MST_DPTX (0x3854)
#define ID_BUF_1_OV_DP_MST_DPTX_FLDMASK                                   0xff
#define ID_BUF_1_OV_DP_MST_DPTX_FLDMASK_POS                               0
#define ID_BUF_1_OV_DP_MST_DPTX_FLDMASK_LEN                               8

#define ID_BUF_2_OV_DP_MST_DPTX_FLDMASK                                   0xff00
#define ID_BUF_2_OV_DP_MST_DPTX_FLDMASK_POS                               8
#define ID_BUF_2_OV_DP_MST_DPTX_FLDMASK_LEN                               8

#define REG_3858_DP_MST_DPTX (0x3858)
#define ID_BUF_3_OV_DP_MST_DPTX_FLDMASK                                   0xff
#define ID_BUF_3_OV_DP_MST_DPTX_FLDMASK_POS                               0
#define ID_BUF_3_OV_DP_MST_DPTX_FLDMASK_LEN                               8

#define ID_BUF_4_OV_DP_MST_DPTX_FLDMASK                                   0xff00
#define ID_BUF_4_OV_DP_MST_DPTX_FLDMASK_POS                               8
#define ID_BUF_4_OV_DP_MST_DPTX_FLDMASK_LEN                               8

#define REG_385C_DP_MST_DPTX (0x385C)
#define ID_BUF_5_OV_DP_MST_DPTX_FLDMASK                                   0xff
#define ID_BUF_5_OV_DP_MST_DPTX_FLDMASK_POS                               0
#define ID_BUF_5_OV_DP_MST_DPTX_FLDMASK_LEN                               8

#define ID_BUF_6_OV_DP_MST_DPTX_FLDMASK                                   0xff00
#define ID_BUF_6_OV_DP_MST_DPTX_FLDMASK_POS                               8
#define ID_BUF_6_OV_DP_MST_DPTX_FLDMASK_LEN                               8

#define REG_3860_DP_MST_DPTX (0x3860)
#define ID_BUF_7_OV_DP_MST_DPTX_FLDMASK                                   0xff
#define ID_BUF_7_OV_DP_MST_DPTX_FLDMASK_POS                               0
#define ID_BUF_7_OV_DP_MST_DPTX_FLDMASK_LEN                               8

#define ID_BUF_8_OV_DP_MST_DPTX_FLDMASK                                   0xff00
#define ID_BUF_8_OV_DP_MST_DPTX_FLDMASK_POS                               8
#define ID_BUF_8_OV_DP_MST_DPTX_FLDMASK_LEN                               8

#define REG_3864_DP_MST_DPTX (0x3864)
#define MST_RX_FIFO1_EN_DP_MST_DPTX_FLDMASK                               0x1
#define MST_RX_FIFO1_EN_DP_MST_DPTX_FLDMASK_POS                           0
#define MST_RX_FIFO1_EN_DP_MST_DPTX_FLDMASK_LEN                           1

#define MST_RX_FIFO2_EN_DP_MST_DPTX_FLDMASK                               0x2
#define MST_RX_FIFO2_EN_DP_MST_DPTX_FLDMASK_POS                           1
#define MST_RX_FIFO2_EN_DP_MST_DPTX_FLDMASK_LEN                           1

#define MST_RX_FIFO3_EN_DP_MST_DPTX_FLDMASK                               0x4
#define MST_RX_FIFO3_EN_DP_MST_DPTX_FLDMASK_POS                           2
#define MST_RX_FIFO3_EN_DP_MST_DPTX_FLDMASK_LEN                           1

#define MST_RX_FIFO4_EN_DP_MST_DPTX_FLDMASK                               0x8
#define MST_RX_FIFO4_EN_DP_MST_DPTX_FLDMASK_POS                           3
#define MST_RX_FIFO4_EN_DP_MST_DPTX_FLDMASK_LEN                           1

#define MST_RX_FIFO5_EN_DP_MST_DPTX_FLDMASK                               0x10
#define MST_RX_FIFO5_EN_DP_MST_DPTX_FLDMASK_POS                           4
#define MST_RX_FIFO5_EN_DP_MST_DPTX_FLDMASK_LEN                           1

#define MST_RX_FIFO6_EN_DP_MST_DPTX_FLDMASK                               0x20
#define MST_RX_FIFO6_EN_DP_MST_DPTX_FLDMASK_POS                           5
#define MST_RX_FIFO6_EN_DP_MST_DPTX_FLDMASK_LEN                           1

#define MST_RX_FIFO7_EN_DP_MST_DPTX_FLDMASK                               0x40
#define MST_RX_FIFO7_EN_DP_MST_DPTX_FLDMASK_POS                           6
#define MST_RX_FIFO7_EN_DP_MST_DPTX_FLDMASK_LEN                           1

#define MST_RX_FIFO8_EN_DP_MST_DPTX_FLDMASK                               0x80
#define MST_RX_FIFO8_EN_DP_MST_DPTX_FLDMASK_POS                           7
#define MST_RX_FIFO8_EN_DP_MST_DPTX_FLDMASK_LEN                           1

#define MST_FIFO_PTR_MODE_DP_MST_DPTX_FLDMASK                             0x100
#define MST_FIFO_PTR_MODE_DP_MST_DPTX_FLDMASK_POS                         8
#define MST_FIFO_PTR_MODE_DP_MST_DPTX_FLDMASK_LEN                         1

#define REG_3868_DP_MST_DPTX (0x3868)
#define UPDATE_ID_BUF_TX_TRIG_DP_MST_DPTX_FLDMASK                         0x200
#define UPDATE_ID_BUF_TX_TRIG_DP_MST_DPTX_FLDMASK_POS                     9
#define UPDATE_ID_BUF_TX_TRIG_DP_MST_DPTX_FLDMASK_LEN                     1

#define HDCP_TIMESLOT_MODE_DP_MST_DPTX_FLDMASK                            0x1000
#define HDCP_TIMESLOT_MODE_DP_MST_DPTX_FLDMASK_POS                        12
#define HDCP_TIMESLOT_MODE_DP_MST_DPTX_FLDMASK_LEN                        1

#define REG_3880_DP_MST_DPTX (0x3880)
#define C2_CONTROL_SYMBOL_MASK_DP_MST_DPTX_FLDMASK                        0x1
#define C2_CONTROL_SYMBOL_MASK_DP_MST_DPTX_FLDMASK_POS                    0
#define C2_CONTROL_SYMBOL_MASK_DP_MST_DPTX_FLDMASK_LEN                    1

#define C5_CONTROL_SYMBOL_MASK_DP_MST_DPTX_FLDMASK                        0x2
#define C5_CONTROL_SYMBOL_MASK_DP_MST_DPTX_FLDMASK_POS                    1
#define C5_CONTROL_SYMBOL_MASK_DP_MST_DPTX_FLDMASK_LEN                    1

#define C7_CONTROL_SYMBOL_MASK_DP_MST_DPTX_FLDMASK                        0x4
#define C7_CONTROL_SYMBOL_MASK_DP_MST_DPTX_FLDMASK_POS                    2
#define C7_CONTROL_SYMBOL_MASK_DP_MST_DPTX_FLDMASK_LEN                    1

#define REG_3884_DP_MST_DPTX (0x3884)
#define HDCP_ECF_FIFO_OV_DP_MST_DPTX_FLDMASK                              0xff00
#define HDCP_ECF_FIFO_OV_DP_MST_DPTX_FLDMASK_POS                          8
#define HDCP_ECF_FIFO_OV_DP_MST_DPTX_FLDMASK_LEN                          8

#define REG_3888_DP_MST_DPTX (0x3888)
#define HDCP_ECF_FIFO_OV_VALID_DP_MST_DPTX_FLDMASK                        0x1
#define HDCP_ECF_FIFO_OV_VALID_DP_MST_DPTX_FLDMASK_POS                    0
#define HDCP_ECF_FIFO_OV_VALID_DP_MST_DPTX_FLDMASK_LEN                    1

#define HDCP_ECF_BYPASS_DP_MST_DPTX_FLDMASK                               0x2
#define HDCP_ECF_BYPASS_DP_MST_DPTX_FLDMASK_POS                           1
#define HDCP_ECF_BYPASS_DP_MST_DPTX_FLDMASK_LEN                           1

#define REG_3894_DP_MST_DPTX (0x3894)
#define MST2SST_SEL_DP_MST_DPTX_FLDMASK                                   0x7
#define MST2SST_SEL_DP_MST_DPTX_FLDMASK_POS                               0
#define MST2SST_SEL_DP_MST_DPTX_FLDMASK_LEN                               3

#define RST_MST_FIFO_WHEN_ID_CHG_DP_MST_DPTX_FLDMASK                      0x8
#define RST_MST_FIFO_WHEN_ID_CHG_DP_MST_DPTX_FLDMASK_POS                  3
#define RST_MST_FIFO_WHEN_ID_CHG_DP_MST_DPTX_FLDMASK_LEN                  1

#define RST_MST_FIFO_WPTR_DP_MST_DPTX_FLDMASK                             0x10
#define RST_MST_FIFO_WPTR_DP_MST_DPTX_FLDMASK_POS                         4
#define RST_MST_FIFO_WPTR_DP_MST_DPTX_FLDMASK_LEN                         1

#define RST_MST_FIFO_RPTR_DP_MST_DPTX_FLDMASK                             0x20
#define RST_MST_FIFO_RPTR_DP_MST_DPTX_FLDMASK_POS                         5
#define RST_MST_FIFO_RPTR_DP_MST_DPTX_FLDMASK_LEN                         1

#define REG_3898_DP_MST_DPTX (0x3898)
#define MST_SOURCE_SEL_1_DP_MST_DPTX_FLDMASK                              0x7
#define MST_SOURCE_SEL_1_DP_MST_DPTX_FLDMASK_POS                          0
#define MST_SOURCE_SEL_1_DP_MST_DPTX_FLDMASK_LEN                          3

#define MST_SOURCE_SEL_2_DP_MST_DPTX_FLDMASK                              0x70
#define MST_SOURCE_SEL_2_DP_MST_DPTX_FLDMASK_POS                          4
#define MST_SOURCE_SEL_2_DP_MST_DPTX_FLDMASK_LEN                          3

#define MST_SOURCE_SEL_3_DP_MST_DPTX_FLDMASK                              0x700
#define MST_SOURCE_SEL_3_DP_MST_DPTX_FLDMASK_POS                          8
#define MST_SOURCE_SEL_3_DP_MST_DPTX_FLDMASK_LEN                          3

#define MST_SOURCE_SEL_4_DP_MST_DPTX_FLDMASK                              0x7000
#define MST_SOURCE_SEL_4_DP_MST_DPTX_FLDMASK_POS                          12
#define MST_SOURCE_SEL_4_DP_MST_DPTX_FLDMASK_LEN                          3

#define REG_389C_DP_MST_DPTX (0x389C)
#define MST_SOURCE_SEL_5_DP_MST_DPTX_FLDMASK                              0x7
#define MST_SOURCE_SEL_5_DP_MST_DPTX_FLDMASK_POS                          0
#define MST_SOURCE_SEL_5_DP_MST_DPTX_FLDMASK_LEN                          3

#define MST_SOURCE_SEL_6_DP_MST_DPTX_FLDMASK                              0x70
#define MST_SOURCE_SEL_6_DP_MST_DPTX_FLDMASK_POS                          4
#define MST_SOURCE_SEL_6_DP_MST_DPTX_FLDMASK_LEN                          3

#define MST_SOURCE_SEL_7_DP_MST_DPTX_FLDMASK                              0x700
#define MST_SOURCE_SEL_7_DP_MST_DPTX_FLDMASK_POS                          8
#define MST_SOURCE_SEL_7_DP_MST_DPTX_FLDMASK_LEN                          3

#define MST_SOURCE_SEL_8_DP_MST_DPTX_FLDMASK                              0x7000
#define MST_SOURCE_SEL_8_DP_MST_DPTX_FLDMASK_POS                          12
#define MST_SOURCE_SEL_8_DP_MST_DPTX_FLDMASK_LEN                          3

#define REG_38A0_DP_MST_DPTX (0x38A0)
#define MST_FIFO_EMPTY_IRQ_1_DP_MST_DPTX_FLDMASK                          0x1
#define MST_FIFO_EMPTY_IRQ_1_DP_MST_DPTX_FLDMASK_POS                      0
#define MST_FIFO_EMPTY_IRQ_1_DP_MST_DPTX_FLDMASK_LEN                      1

#define MST_FIFO_EMPTY_IRQ_2_DP_MST_DPTX_FLDMASK                          0x2
#define MST_FIFO_EMPTY_IRQ_2_DP_MST_DPTX_FLDMASK_POS                      1
#define MST_FIFO_EMPTY_IRQ_2_DP_MST_DPTX_FLDMASK_LEN                      1

#define MST_FIFO_EMPTY_IRQ_3_DP_MST_DPTX_FLDMASK                          0x4
#define MST_FIFO_EMPTY_IRQ_3_DP_MST_DPTX_FLDMASK_POS                      2
#define MST_FIFO_EMPTY_IRQ_3_DP_MST_DPTX_FLDMASK_LEN                      1

#define MST_FIFO_EMPTY_IRQ_4_DP_MST_DPTX_FLDMASK                          0x8
#define MST_FIFO_EMPTY_IRQ_4_DP_MST_DPTX_FLDMASK_POS                      3
#define MST_FIFO_EMPTY_IRQ_4_DP_MST_DPTX_FLDMASK_LEN                      1

#define MST_FIFO_EMPTY_IRQ_5_DP_MST_DPTX_FLDMASK                          0x10
#define MST_FIFO_EMPTY_IRQ_5_DP_MST_DPTX_FLDMASK_POS                      4
#define MST_FIFO_EMPTY_IRQ_5_DP_MST_DPTX_FLDMASK_LEN                      1

#define MST_FIFO_EMPTY_IRQ_6_DP_MST_DPTX_FLDMASK                          0x20
#define MST_FIFO_EMPTY_IRQ_6_DP_MST_DPTX_FLDMASK_POS                      5
#define MST_FIFO_EMPTY_IRQ_6_DP_MST_DPTX_FLDMASK_LEN                      1

#define MST_FIFO_EMPTY_IRQ_7_DP_MST_DPTX_FLDMASK                          0x40
#define MST_FIFO_EMPTY_IRQ_7_DP_MST_DPTX_FLDMASK_POS                      6
#define MST_FIFO_EMPTY_IRQ_7_DP_MST_DPTX_FLDMASK_LEN                      1

#define MST_FIFO_EMPTY_IRQ_8_DP_MST_DPTX_FLDMASK                          0x80
#define MST_FIFO_EMPTY_IRQ_8_DP_MST_DPTX_FLDMASK_POS                      7
#define MST_FIFO_EMPTY_IRQ_8_DP_MST_DPTX_FLDMASK_LEN                      1

#define MST_FIFO_EMPTY_IRQ_CLR_1_DP_MST_DPTX_FLDMASK                      0x100
#define MST_FIFO_EMPTY_IRQ_CLR_1_DP_MST_DPTX_FLDMASK_POS                  8
#define MST_FIFO_EMPTY_IRQ_CLR_1_DP_MST_DPTX_FLDMASK_LEN                  1

#define MST_FIFO_EMPTY_IRQ_CLR_2_DP_MST_DPTX_FLDMASK                      0x200
#define MST_FIFO_EMPTY_IRQ_CLR_2_DP_MST_DPTX_FLDMASK_POS                  9
#define MST_FIFO_EMPTY_IRQ_CLR_2_DP_MST_DPTX_FLDMASK_LEN                  1

#define MST_FIFO_EMPTY_IRQ_CLR_3_DP_MST_DPTX_FLDMASK                      0x400
#define MST_FIFO_EMPTY_IRQ_CLR_3_DP_MST_DPTX_FLDMASK_POS                  10
#define MST_FIFO_EMPTY_IRQ_CLR_3_DP_MST_DPTX_FLDMASK_LEN                  1

#define MST_FIFO_EMPTY_IRQ_CLR_4_DP_MST_DPTX_FLDMASK                      0x800
#define MST_FIFO_EMPTY_IRQ_CLR_4_DP_MST_DPTX_FLDMASK_POS                  11
#define MST_FIFO_EMPTY_IRQ_CLR_4_DP_MST_DPTX_FLDMASK_LEN                  1

#define MST_FIFO_EMPTY_IRQ_CLR_5_DP_MST_DPTX_FLDMASK                      0x1000
#define MST_FIFO_EMPTY_IRQ_CLR_5_DP_MST_DPTX_FLDMASK_POS                  12
#define MST_FIFO_EMPTY_IRQ_CLR_5_DP_MST_DPTX_FLDMASK_LEN                  1

#define MST_FIFO_EMPTY_IRQ_CLR_6_DP_MST_DPTX_FLDMASK                      0x2000
#define MST_FIFO_EMPTY_IRQ_CLR_6_DP_MST_DPTX_FLDMASK_POS                  13
#define MST_FIFO_EMPTY_IRQ_CLR_6_DP_MST_DPTX_FLDMASK_LEN                  1

#define MST_FIFO_EMPTY_IRQ_CLR_7_DP_MST_DPTX_FLDMASK                      0x4000
#define MST_FIFO_EMPTY_IRQ_CLR_7_DP_MST_DPTX_FLDMASK_POS                  14
#define MST_FIFO_EMPTY_IRQ_CLR_7_DP_MST_DPTX_FLDMASK_LEN                  1

#define MST_FIFO_EMPTY_IRQ_CLR_8_DP_MST_DPTX_FLDMASK                      0x8000
#define MST_FIFO_EMPTY_IRQ_CLR_8_DP_MST_DPTX_FLDMASK_POS                  15
#define MST_FIFO_EMPTY_IRQ_CLR_8_DP_MST_DPTX_FLDMASK_LEN                  1

#define REG_38A4_DP_MST_DPTX (0x38A4)
#define MST_FIFO_FULL_IRQ_1_DP_MST_DPTX_FLDMASK                           0x1
#define MST_FIFO_FULL_IRQ_1_DP_MST_DPTX_FLDMASK_POS                       0
#define MST_FIFO_FULL_IRQ_1_DP_MST_DPTX_FLDMASK_LEN                       1

#define MST_FIFO_FULL_IRQ_2_DP_MST_DPTX_FLDMASK                           0x2
#define MST_FIFO_FULL_IRQ_2_DP_MST_DPTX_FLDMASK_POS                       1
#define MST_FIFO_FULL_IRQ_2_DP_MST_DPTX_FLDMASK_LEN                       1

#define MST_FIFO_FULL_IRQ_3_DP_MST_DPTX_FLDMASK                           0x4
#define MST_FIFO_FULL_IRQ_3_DP_MST_DPTX_FLDMASK_POS                       2
#define MST_FIFO_FULL_IRQ_3_DP_MST_DPTX_FLDMASK_LEN                       1

#define MST_FIFO_FULL_IRQ_4_DP_MST_DPTX_FLDMASK                           0x8
#define MST_FIFO_FULL_IRQ_4_DP_MST_DPTX_FLDMASK_POS                       3
#define MST_FIFO_FULL_IRQ_4_DP_MST_DPTX_FLDMASK_LEN                       1

#define MST_FIFO_FULL_IRQ_5_DP_MST_DPTX_FLDMASK                           0x10
#define MST_FIFO_FULL_IRQ_5_DP_MST_DPTX_FLDMASK_POS                       4
#define MST_FIFO_FULL_IRQ_5_DP_MST_DPTX_FLDMASK_LEN                       1

#define MST_FIFO_FULL_IRQ_6_DP_MST_DPTX_FLDMASK                           0x20
#define MST_FIFO_FULL_IRQ_6_DP_MST_DPTX_FLDMASK_POS                       5
#define MST_FIFO_FULL_IRQ_6_DP_MST_DPTX_FLDMASK_LEN                       1

#define MST_FIFO_FULL_IRQ_7_DP_MST_DPTX_FLDMASK                           0x40
#define MST_FIFO_FULL_IRQ_7_DP_MST_DPTX_FLDMASK_POS                       6
#define MST_FIFO_FULL_IRQ_7_DP_MST_DPTX_FLDMASK_LEN                       1

#define MST_FIFO_FULL_IRQ_8_DP_MST_DPTX_FLDMASK                           0x80
#define MST_FIFO_FULL_IRQ_8_DP_MST_DPTX_FLDMASK_POS                       7
#define MST_FIFO_FULL_IRQ_8_DP_MST_DPTX_FLDMASK_LEN                       1

#define MST_FIFO_FULL_IRQ_CLR_1_DP_MST_DPTX_FLDMASK                       0x100
#define MST_FIFO_FULL_IRQ_CLR_1_DP_MST_DPTX_FLDMASK_POS                   8
#define MST_FIFO_FULL_IRQ_CLR_1_DP_MST_DPTX_FLDMASK_LEN                   1

#define MST_FIFO_FULL_IRQ_CLR_2_DP_MST_DPTX_FLDMASK                       0x200
#define MST_FIFO_FULL_IRQ_CLR_2_DP_MST_DPTX_FLDMASK_POS                   9
#define MST_FIFO_FULL_IRQ_CLR_2_DP_MST_DPTX_FLDMASK_LEN                   1

#define MST_FIFO_FULL_IRQ_CLR_3_DP_MST_DPTX_FLDMASK                       0x400
#define MST_FIFO_FULL_IRQ_CLR_3_DP_MST_DPTX_FLDMASK_POS                   10
#define MST_FIFO_FULL_IRQ_CLR_3_DP_MST_DPTX_FLDMASK_LEN                   1

#define MST_FIFO_FULL_IRQ_CLR_4_DP_MST_DPTX_FLDMASK                       0x800
#define MST_FIFO_FULL_IRQ_CLR_4_DP_MST_DPTX_FLDMASK_POS                   11
#define MST_FIFO_FULL_IRQ_CLR_4_DP_MST_DPTX_FLDMASK_LEN                   1

#define MST_FIFO_FULL_IRQ_CLR_5_DP_MST_DPTX_FLDMASK                       0x1000
#define MST_FIFO_FULL_IRQ_CLR_5_DP_MST_DPTX_FLDMASK_POS                   12
#define MST_FIFO_FULL_IRQ_CLR_5_DP_MST_DPTX_FLDMASK_LEN                   1

#define MST_FIFO_FULL_IRQ_CLR_6_DP_MST_DPTX_FLDMASK                       0x2000
#define MST_FIFO_FULL_IRQ_CLR_6_DP_MST_DPTX_FLDMASK_POS                   13
#define MST_FIFO_FULL_IRQ_CLR_6_DP_MST_DPTX_FLDMASK_LEN                   1

#define MST_FIFO_FULL_IRQ_CLR_7_DP_MST_DPTX_FLDMASK                       0x4000
#define MST_FIFO_FULL_IRQ_CLR_7_DP_MST_DPTX_FLDMASK_POS                   14
#define MST_FIFO_FULL_IRQ_CLR_7_DP_MST_DPTX_FLDMASK_LEN                   1

#define MST_FIFO_FULL_IRQ_CLR_8_DP_MST_DPTX_FLDMASK                       0x8000
#define MST_FIFO_FULL_IRQ_CLR_8_DP_MST_DPTX_FLDMASK_POS                   15
#define MST_FIFO_FULL_IRQ_CLR_8_DP_MST_DPTX_FLDMASK_LEN                   1

#define REG_38A8_DP_MST_DPTX (0x38A8)
#define VC_PAYLOAD_TIMESLOT_0_DP_MST_DPTX_FLDMASK                         0x7f
#define VC_PAYLOAD_TIMESLOT_0_DP_MST_DPTX_FLDMASK_POS                     0
#define VC_PAYLOAD_TIMESLOT_0_DP_MST_DPTX_FLDMASK_LEN                     7

#define VC_PAYLOAD_TIMESLOT_1_DP_MST_DPTX_FLDMASK                         0x7f00
#define VC_PAYLOAD_TIMESLOT_1_DP_MST_DPTX_FLDMASK_POS                     8
#define VC_PAYLOAD_TIMESLOT_1_DP_MST_DPTX_FLDMASK_LEN                     7

#define REG_38AC_DP_MST_DPTX (0x38AC)
#define VC_PAYLOAD_TIMESLOT_2_DP_MST_DPTX_FLDMASK                         0x7f
#define VC_PAYLOAD_TIMESLOT_2_DP_MST_DPTX_FLDMASK_POS                     0
#define VC_PAYLOAD_TIMESLOT_2_DP_MST_DPTX_FLDMASK_LEN                     7

#define VC_PAYLOAD_TIMESLOT_3_DP_MST_DPTX_FLDMASK                         0x7f00
#define VC_PAYLOAD_TIMESLOT_3_DP_MST_DPTX_FLDMASK_POS                     8
#define VC_PAYLOAD_TIMESLOT_3_DP_MST_DPTX_FLDMASK_LEN                     7

#define REG_38B0_DP_MST_DPTX (0x38B0)
#define VC_PAYLOAD_TIMESLOT_4_DP_MST_DPTX_FLDMASK                         0x7f
#define VC_PAYLOAD_TIMESLOT_4_DP_MST_DPTX_FLDMASK_POS                     0
#define VC_PAYLOAD_TIMESLOT_4_DP_MST_DPTX_FLDMASK_LEN                     7

#define VC_PAYLOAD_TIMESLOT_5_DP_MST_DPTX_FLDMASK                         0x7f00
#define VC_PAYLOAD_TIMESLOT_5_DP_MST_DPTX_FLDMASK_POS                     8
#define VC_PAYLOAD_TIMESLOT_5_DP_MST_DPTX_FLDMASK_LEN                     7

#define REG_38B4_DP_MST_DPTX (0x38B4)
#define VC_PAYLOAD_TIMESLOT_6_DP_MST_DPTX_FLDMASK                         0x7f
#define VC_PAYLOAD_TIMESLOT_6_DP_MST_DPTX_FLDMASK_POS                     0
#define VC_PAYLOAD_TIMESLOT_6_DP_MST_DPTX_FLDMASK_LEN                     7

#define VC_PAYLOAD_TIMESLOT_7_DP_MST_DPTX_FLDMASK                         0x7f00
#define VC_PAYLOAD_TIMESLOT_7_DP_MST_DPTX_FLDMASK_POS                     8
#define VC_PAYLOAD_TIMESLOT_7_DP_MST_DPTX_FLDMASK_LEN                     7

#define REG_38B8_DP_MST_DPTX (0x38B8)
#define VC_PAYLOAD_TIMESLOT_8_DP_MST_DPTX_FLDMASK                         0x7f
#define VC_PAYLOAD_TIMESLOT_8_DP_MST_DPTX_FLDMASK_POS                     0
#define VC_PAYLOAD_TIMESLOT_8_DP_MST_DPTX_FLDMASK_LEN                     7

#define VC_PAYLOAD_TIMESLOT_9_DP_MST_DPTX_FLDMASK                         0x7f00
#define VC_PAYLOAD_TIMESLOT_9_DP_MST_DPTX_FLDMASK_POS                     8
#define VC_PAYLOAD_TIMESLOT_9_DP_MST_DPTX_FLDMASK_LEN                     7

#define REG_38BC_DP_MST_DPTX (0x38BC)
#define VC_PAYLOAD_TIMESLOT_10_DP_MST_DPTX_FLDMASK                        0x7f
#define VC_PAYLOAD_TIMESLOT_10_DP_MST_DPTX_FLDMASK_POS                    0
#define VC_PAYLOAD_TIMESLOT_10_DP_MST_DPTX_FLDMASK_LEN                    7

#define VC_PAYLOAD_TIMESLOT_11_DP_MST_DPTX_FLDMASK                        0x7f00
#define VC_PAYLOAD_TIMESLOT_11_DP_MST_DPTX_FLDMASK_POS                    8
#define VC_PAYLOAD_TIMESLOT_11_DP_MST_DPTX_FLDMASK_LEN                    7

#define REG_38C0_DP_MST_DPTX (0x38C0)
#define VC_PAYLOAD_TIMESLOT_12_DP_MST_DPTX_FLDMASK                        0x7f
#define VC_PAYLOAD_TIMESLOT_12_DP_MST_DPTX_FLDMASK_POS                    0
#define VC_PAYLOAD_TIMESLOT_12_DP_MST_DPTX_FLDMASK_LEN                    7

#define VC_PAYLOAD_TIMESLOT_13_DP_MST_DPTX_FLDMASK                        0x7f00
#define VC_PAYLOAD_TIMESLOT_13_DP_MST_DPTX_FLDMASK_POS                    8
#define VC_PAYLOAD_TIMESLOT_13_DP_MST_DPTX_FLDMASK_LEN                    7

#define REG_38C4_DP_MST_DPTX (0x38C4)
#define VC_PAYLOAD_TIMESLOT_14_DP_MST_DPTX_FLDMASK                        0x7f
#define VC_PAYLOAD_TIMESLOT_14_DP_MST_DPTX_FLDMASK_POS                    0
#define VC_PAYLOAD_TIMESLOT_14_DP_MST_DPTX_FLDMASK_LEN                    7

#define VC_PAYLOAD_TIMESLOT_15_DP_MST_DPTX_FLDMASK                        0x7f00
#define VC_PAYLOAD_TIMESLOT_15_DP_MST_DPTX_FLDMASK_POS                    8
#define VC_PAYLOAD_TIMESLOT_15_DP_MST_DPTX_FLDMASK_LEN                    7

#define REG_38C8_DP_MST_DPTX (0x38C8)
#define VC_PAYLOAD_TIMESLOT_16_DP_MST_DPTX_FLDMASK                        0x7f
#define VC_PAYLOAD_TIMESLOT_16_DP_MST_DPTX_FLDMASK_POS                    0
#define VC_PAYLOAD_TIMESLOT_16_DP_MST_DPTX_FLDMASK_LEN                    7

#define VC_PAYLOAD_TIMESLOT_17_DP_MST_DPTX_FLDMASK                        0x7f00
#define VC_PAYLOAD_TIMESLOT_17_DP_MST_DPTX_FLDMASK_POS                    8
#define VC_PAYLOAD_TIMESLOT_17_DP_MST_DPTX_FLDMASK_LEN                    7

#define REG_38CC_DP_MST_DPTX (0x38CC)
#define VC_PAYLOAD_TIMESLOT_18_DP_MST_DPTX_FLDMASK                        0x7f
#define VC_PAYLOAD_TIMESLOT_18_DP_MST_DPTX_FLDMASK_POS                    0
#define VC_PAYLOAD_TIMESLOT_18_DP_MST_DPTX_FLDMASK_LEN                    7

#define VC_PAYLOAD_TIMESLOT_19_DP_MST_DPTX_FLDMASK                        0x7f00
#define VC_PAYLOAD_TIMESLOT_19_DP_MST_DPTX_FLDMASK_POS                    8
#define VC_PAYLOAD_TIMESLOT_19_DP_MST_DPTX_FLDMASK_LEN                    7

#define REG_38D0_DP_MST_DPTX (0x38D0)
#define VC_PAYLOAD_TIMESLOT_20_DP_MST_DPTX_FLDMASK                        0x7f
#define VC_PAYLOAD_TIMESLOT_20_DP_MST_DPTX_FLDMASK_POS                    0
#define VC_PAYLOAD_TIMESLOT_20_DP_MST_DPTX_FLDMASK_LEN                    7

#define VC_PAYLOAD_TIMESLOT_21_DP_MST_DPTX_FLDMASK                        0x7f00
#define VC_PAYLOAD_TIMESLOT_21_DP_MST_DPTX_FLDMASK_POS                    8
#define VC_PAYLOAD_TIMESLOT_21_DP_MST_DPTX_FLDMASK_LEN                    7

#define REG_38D4_DP_MST_DPTX (0x38D4)
#define VC_PAYLOAD_TIMESLOT_22_DP_MST_DPTX_FLDMASK                        0x7f
#define VC_PAYLOAD_TIMESLOT_22_DP_MST_DPTX_FLDMASK_POS                    0
#define VC_PAYLOAD_TIMESLOT_22_DP_MST_DPTX_FLDMASK_LEN                    7

#define VC_PAYLOAD_TIMESLOT_23_DP_MST_DPTX_FLDMASK                        0x7f00
#define VC_PAYLOAD_TIMESLOT_23_DP_MST_DPTX_FLDMASK_POS                    8
#define VC_PAYLOAD_TIMESLOT_23_DP_MST_DPTX_FLDMASK_LEN                    7

#define REG_38D8_DP_MST_DPTX (0x38D8)
#define VC_PAYLOAD_TIMESLOT_24_DP_MST_DPTX_FLDMASK                        0x7f
#define VC_PAYLOAD_TIMESLOT_24_DP_MST_DPTX_FLDMASK_POS                    0
#define VC_PAYLOAD_TIMESLOT_24_DP_MST_DPTX_FLDMASK_LEN                    7

#define VC_PAYLOAD_TIMESLOT_25_DP_MST_DPTX_FLDMASK                        0x7f00
#define VC_PAYLOAD_TIMESLOT_25_DP_MST_DPTX_FLDMASK_POS                    8
#define VC_PAYLOAD_TIMESLOT_25_DP_MST_DPTX_FLDMASK_LEN                    7

#define REG_38DC_DP_MST_DPTX (0x38DC)
#define VC_PAYLOAD_TIMESLOT_26_DP_MST_DPTX_FLDMASK                        0x7f
#define VC_PAYLOAD_TIMESLOT_26_DP_MST_DPTX_FLDMASK_POS                    0
#define VC_PAYLOAD_TIMESLOT_26_DP_MST_DPTX_FLDMASK_LEN                    7

#define VC_PAYLOAD_TIMESLOT_27_DP_MST_DPTX_FLDMASK                        0x7f00
#define VC_PAYLOAD_TIMESLOT_27_DP_MST_DPTX_FLDMASK_POS                    8
#define VC_PAYLOAD_TIMESLOT_27_DP_MST_DPTX_FLDMASK_LEN                    7

#define REG_38E0_DP_MST_DPTX (0x38E0)
#define VC_PAYLOAD_TIMESLOT_28_DP_MST_DPTX_FLDMASK                        0x7f
#define VC_PAYLOAD_TIMESLOT_28_DP_MST_DPTX_FLDMASK_POS                    0
#define VC_PAYLOAD_TIMESLOT_28_DP_MST_DPTX_FLDMASK_LEN                    7

#define VC_PAYLOAD_TIMESLOT_29_DP_MST_DPTX_FLDMASK                        0x7f00
#define VC_PAYLOAD_TIMESLOT_29_DP_MST_DPTX_FLDMASK_POS                    8
#define VC_PAYLOAD_TIMESLOT_29_DP_MST_DPTX_FLDMASK_LEN                    7

#define REG_38E4_DP_MST_DPTX (0x38E4)
#define VC_PAYLOAD_TIMESLOT_30_DP_MST_DPTX_FLDMASK                        0x7f
#define VC_PAYLOAD_TIMESLOT_30_DP_MST_DPTX_FLDMASK_POS                    0
#define VC_PAYLOAD_TIMESLOT_30_DP_MST_DPTX_FLDMASK_LEN                    7

#define VC_PAYLOAD_TIMESLOT_31_DP_MST_DPTX_FLDMASK                        0x7f00
#define VC_PAYLOAD_TIMESLOT_31_DP_MST_DPTX_FLDMASK_POS                    8
#define VC_PAYLOAD_TIMESLOT_31_DP_MST_DPTX_FLDMASK_LEN                    7

#define REG_38E8_DP_MST_DPTX (0x38E8)
#define VC_PAYLOAD_TIMESLOT_32_DP_MST_DPTX_FLDMASK                        0x7f
#define VC_PAYLOAD_TIMESLOT_32_DP_MST_DPTX_FLDMASK_POS                    0
#define VC_PAYLOAD_TIMESLOT_32_DP_MST_DPTX_FLDMASK_LEN                    7

#define VC_PAYLOAD_TIMESLOT_33_DP_MST_DPTX_FLDMASK                        0x7f00
#define VC_PAYLOAD_TIMESLOT_33_DP_MST_DPTX_FLDMASK_POS                    8
#define VC_PAYLOAD_TIMESLOT_33_DP_MST_DPTX_FLDMASK_LEN                    7

#define REG_38EC_DP_MST_DPTX (0x38EC)
#define VC_PAYLOAD_TIMESLOT_34_DP_MST_DPTX_FLDMASK                        0x7f
#define VC_PAYLOAD_TIMESLOT_34_DP_MST_DPTX_FLDMASK_POS                    0
#define VC_PAYLOAD_TIMESLOT_34_DP_MST_DPTX_FLDMASK_LEN                    7

#define VC_PAYLOAD_TIMESLOT_35_DP_MST_DPTX_FLDMASK                        0x7f00
#define VC_PAYLOAD_TIMESLOT_35_DP_MST_DPTX_FLDMASK_POS                    8
#define VC_PAYLOAD_TIMESLOT_35_DP_MST_DPTX_FLDMASK_LEN                    7

#define REG_38F0_DP_MST_DPTX (0x38F0)
#define VC_PAYLOAD_TIMESLOT_36_DP_MST_DPTX_FLDMASK                        0x7f
#define VC_PAYLOAD_TIMESLOT_36_DP_MST_DPTX_FLDMASK_POS                    0
#define VC_PAYLOAD_TIMESLOT_36_DP_MST_DPTX_FLDMASK_LEN                    7

#define VC_PAYLOAD_TIMESLOT_37_DP_MST_DPTX_FLDMASK                        0x7f00
#define VC_PAYLOAD_TIMESLOT_37_DP_MST_DPTX_FLDMASK_POS                    8
#define VC_PAYLOAD_TIMESLOT_37_DP_MST_DPTX_FLDMASK_LEN                    7

#define REG_38F4_DP_MST_DPTX (0x38F4)
#define VC_PAYLOAD_TIMESLOT_38_DP_MST_DPTX_FLDMASK                        0x7f
#define VC_PAYLOAD_TIMESLOT_38_DP_MST_DPTX_FLDMASK_POS                    0
#define VC_PAYLOAD_TIMESLOT_38_DP_MST_DPTX_FLDMASK_LEN                    7

#define VC_PAYLOAD_TIMESLOT_39_DP_MST_DPTX_FLDMASK                        0x7f00
#define VC_PAYLOAD_TIMESLOT_39_DP_MST_DPTX_FLDMASK_POS                    8
#define VC_PAYLOAD_TIMESLOT_39_DP_MST_DPTX_FLDMASK_LEN                    7

#define REG_38F8_DP_MST_DPTX (0x38F8)
#define VC_PAYLOAD_TIMESLOT_40_DP_MST_DPTX_FLDMASK                        0x7f
#define VC_PAYLOAD_TIMESLOT_40_DP_MST_DPTX_FLDMASK_POS                    0
#define VC_PAYLOAD_TIMESLOT_40_DP_MST_DPTX_FLDMASK_LEN                    7

#define VC_PAYLOAD_TIMESLOT_41_DP_MST_DPTX_FLDMASK                        0x7f00
#define VC_PAYLOAD_TIMESLOT_41_DP_MST_DPTX_FLDMASK_POS                    8
#define VC_PAYLOAD_TIMESLOT_41_DP_MST_DPTX_FLDMASK_LEN                    7

#define REG_38FC_DP_MST_DPTX (0x38FC)
#define VC_PAYLOAD_TIMESLOT_42_DP_MST_DPTX_FLDMASK                        0x7f
#define VC_PAYLOAD_TIMESLOT_42_DP_MST_DPTX_FLDMASK_POS                    0
#define VC_PAYLOAD_TIMESLOT_42_DP_MST_DPTX_FLDMASK_LEN                    7

#define VC_PAYLOAD_TIMESLOT_43_DP_MST_DPTX_FLDMASK                        0x7f00
#define VC_PAYLOAD_TIMESLOT_43_DP_MST_DPTX_FLDMASK_POS                    8
#define VC_PAYLOAD_TIMESLOT_43_DP_MST_DPTX_FLDMASK_LEN                    7

#define REG_3900_DP_MST_DPTX (0x3900)
#define VC_PAYLOAD_TIMESLOT_44_DP_MST_DPTX_FLDMASK                        0x7f
#define VC_PAYLOAD_TIMESLOT_44_DP_MST_DPTX_FLDMASK_POS                    0
#define VC_PAYLOAD_TIMESLOT_44_DP_MST_DPTX_FLDMASK_LEN                    7

#define VC_PAYLOAD_TIMESLOT_45_DP_MST_DPTX_FLDMASK                        0x7f00
#define VC_PAYLOAD_TIMESLOT_45_DP_MST_DPTX_FLDMASK_POS                    8
#define VC_PAYLOAD_TIMESLOT_45_DP_MST_DPTX_FLDMASK_LEN                    7

#define REG_3904_DP_MST_DPTX (0x3904)
#define VC_PAYLOAD_TIMESLOT_46_DP_MST_DPTX_FLDMASK                        0x7f
#define VC_PAYLOAD_TIMESLOT_46_DP_MST_DPTX_FLDMASK_POS                    0
#define VC_PAYLOAD_TIMESLOT_46_DP_MST_DPTX_FLDMASK_LEN                    7

#define VC_PAYLOAD_TIMESLOT_47_DP_MST_DPTX_FLDMASK                        0x7f00
#define VC_PAYLOAD_TIMESLOT_47_DP_MST_DPTX_FLDMASK_POS                    8
#define VC_PAYLOAD_TIMESLOT_47_DP_MST_DPTX_FLDMASK_LEN                    7

#define REG_3908_DP_MST_DPTX (0x3908)
#define VC_PAYLOAD_TIMESLOT_48_DP_MST_DPTX_FLDMASK                        0x7f
#define VC_PAYLOAD_TIMESLOT_48_DP_MST_DPTX_FLDMASK_POS                    0
#define VC_PAYLOAD_TIMESLOT_48_DP_MST_DPTX_FLDMASK_LEN                    7

#define VC_PAYLOAD_TIMESLOT_49_DP_MST_DPTX_FLDMASK                        0x7f00
#define VC_PAYLOAD_TIMESLOT_49_DP_MST_DPTX_FLDMASK_POS                    8
#define VC_PAYLOAD_TIMESLOT_49_DP_MST_DPTX_FLDMASK_LEN                    7

#define REG_390C_DP_MST_DPTX (0x390C)
#define VC_PAYLOAD_TIMESLOT_50_DP_MST_DPTX_FLDMASK                        0x7f
#define VC_PAYLOAD_TIMESLOT_50_DP_MST_DPTX_FLDMASK_POS                    0
#define VC_PAYLOAD_TIMESLOT_50_DP_MST_DPTX_FLDMASK_LEN                    7

#define VC_PAYLOAD_TIMESLOT_51_DP_MST_DPTX_FLDMASK                        0x7f00
#define VC_PAYLOAD_TIMESLOT_51_DP_MST_DPTX_FLDMASK_POS                    8
#define VC_PAYLOAD_TIMESLOT_51_DP_MST_DPTX_FLDMASK_LEN                    7

#define REG_3910_DP_MST_DPTX (0x3910)
#define VC_PAYLOAD_TIMESLOT_52_DP_MST_DPTX_FLDMASK                        0x7f
#define VC_PAYLOAD_TIMESLOT_52_DP_MST_DPTX_FLDMASK_POS                    0
#define VC_PAYLOAD_TIMESLOT_52_DP_MST_DPTX_FLDMASK_LEN                    7

#define VC_PAYLOAD_TIMESLOT_53_DP_MST_DPTX_FLDMASK                        0x7f00
#define VC_PAYLOAD_TIMESLOT_53_DP_MST_DPTX_FLDMASK_POS                    8
#define VC_PAYLOAD_TIMESLOT_53_DP_MST_DPTX_FLDMASK_LEN                    7

#define REG_3914_DP_MST_DPTX (0x3914)
#define VC_PAYLOAD_TIMESLOT_54_DP_MST_DPTX_FLDMASK                        0x7f
#define VC_PAYLOAD_TIMESLOT_54_DP_MST_DPTX_FLDMASK_POS                    0
#define VC_PAYLOAD_TIMESLOT_54_DP_MST_DPTX_FLDMASK_LEN                    7

#define VC_PAYLOAD_TIMESLOT_55_DP_MST_DPTX_FLDMASK                        0x7f00
#define VC_PAYLOAD_TIMESLOT_55_DP_MST_DPTX_FLDMASK_POS                    8
#define VC_PAYLOAD_TIMESLOT_55_DP_MST_DPTX_FLDMASK_LEN                    7

#define REG_3918_DP_MST_DPTX (0x3918)
#define VC_PAYLOAD_TIMESLOT_56_DP_MST_DPTX_FLDMASK                        0x7f
#define VC_PAYLOAD_TIMESLOT_56_DP_MST_DPTX_FLDMASK_POS                    0
#define VC_PAYLOAD_TIMESLOT_56_DP_MST_DPTX_FLDMASK_LEN                    7

#define VC_PAYLOAD_TIMESLOT_57_DP_MST_DPTX_FLDMASK                        0x7f00
#define VC_PAYLOAD_TIMESLOT_57_DP_MST_DPTX_FLDMASK_POS                    8
#define VC_PAYLOAD_TIMESLOT_57_DP_MST_DPTX_FLDMASK_LEN                    7

#define REG_391C_DP_MST_DPTX (0x391C)
#define VC_PAYLOAD_TIMESLOT_58_DP_MST_DPTX_FLDMASK                        0x7f
#define VC_PAYLOAD_TIMESLOT_58_DP_MST_DPTX_FLDMASK_POS                    0
#define VC_PAYLOAD_TIMESLOT_58_DP_MST_DPTX_FLDMASK_LEN                    7

#define VC_PAYLOAD_TIMESLOT_59_DP_MST_DPTX_FLDMASK                        0x7f00
#define VC_PAYLOAD_TIMESLOT_59_DP_MST_DPTX_FLDMASK_POS                    8
#define VC_PAYLOAD_TIMESLOT_59_DP_MST_DPTX_FLDMASK_LEN                    7

#define REG_3920_DP_MST_DPTX (0x3920)
#define VC_PAYLOAD_TIMESLOT_60_DP_MST_DPTX_FLDMASK                        0x7f
#define VC_PAYLOAD_TIMESLOT_60_DP_MST_DPTX_FLDMASK_POS                    0
#define VC_PAYLOAD_TIMESLOT_60_DP_MST_DPTX_FLDMASK_LEN                    7

#define VC_PAYLOAD_TIMESLOT_61_DP_MST_DPTX_FLDMASK                        0x7f00
#define VC_PAYLOAD_TIMESLOT_61_DP_MST_DPTX_FLDMASK_POS                    8
#define VC_PAYLOAD_TIMESLOT_61_DP_MST_DPTX_FLDMASK_LEN                    7

#define REG_3924_DP_MST_DPTX (0x3924)
#define VC_PAYLOAD_TIMESLOT_62_DP_MST_DPTX_FLDMASK                        0x7f
#define VC_PAYLOAD_TIMESLOT_62_DP_MST_DPTX_FLDMASK_POS                    0
#define VC_PAYLOAD_TIMESLOT_62_DP_MST_DPTX_FLDMASK_LEN                    7

#define VC_PAYLOAD_TIMESLOT_63_DP_MST_DPTX_FLDMASK                        0x7f00
#define VC_PAYLOAD_TIMESLOT_63_DP_MST_DPTX_FLDMASK_POS                    8
#define VC_PAYLOAD_TIMESLOT_63_DP_MST_DPTX_FLDMASK_LEN                    7

#define REG_3930_DP_MST_DPTX (0x3930)
#define MST_STREAM_EN_1_DP_MST_DPTX_FLDMASK                               0x1
#define MST_STREAM_EN_1_DP_MST_DPTX_FLDMASK_POS                           0
#define MST_STREAM_EN_1_DP_MST_DPTX_FLDMASK_LEN                           1

#define MST_STREAM_EN_2_DP_MST_DPTX_FLDMASK                               0x2
#define MST_STREAM_EN_2_DP_MST_DPTX_FLDMASK_POS                           1
#define MST_STREAM_EN_2_DP_MST_DPTX_FLDMASK_LEN                           1

#define MST_STREAM_EN_3_DP_MST_DPTX_FLDMASK                               0x4
#define MST_STREAM_EN_3_DP_MST_DPTX_FLDMASK_POS                           2
#define MST_STREAM_EN_3_DP_MST_DPTX_FLDMASK_LEN                           1

#define MST_STREAM_EN_4_DP_MST_DPTX_FLDMASK                               0x8
#define MST_STREAM_EN_4_DP_MST_DPTX_FLDMASK_POS                           3
#define MST_STREAM_EN_4_DP_MST_DPTX_FLDMASK_LEN                           1

#define MST_STREAM_EN_5_DP_MST_DPTX_FLDMASK                               0x10
#define MST_STREAM_EN_5_DP_MST_DPTX_FLDMASK_POS                           4
#define MST_STREAM_EN_5_DP_MST_DPTX_FLDMASK_LEN                           1

#define MST_STREAM_EN_6_DP_MST_DPTX_FLDMASK                               0x20
#define MST_STREAM_EN_6_DP_MST_DPTX_FLDMASK_POS                           5
#define MST_STREAM_EN_6_DP_MST_DPTX_FLDMASK_LEN                           1

#define MST_STREAM_EN_7_DP_MST_DPTX_FLDMASK                               0x40
#define MST_STREAM_EN_7_DP_MST_DPTX_FLDMASK_POS                           6
#define MST_STREAM_EN_7_DP_MST_DPTX_FLDMASK_LEN                           1

#define MST_STREAM_EN_8_DP_MST_DPTX_FLDMASK                               0x80
#define MST_STREAM_EN_8_DP_MST_DPTX_FLDMASK_POS                           7
#define MST_STREAM_EN_8_DP_MST_DPTX_FLDMASK_LEN                           1

#define REG_3934_DP_MST_DPTX (0x3934)
#define TS_FRAC_DENOM_1_DP_MST_DPTX_FLDMASK                               0xff
#define TS_FRAC_DENOM_1_DP_MST_DPTX_FLDMASK_POS                           0
#define TS_FRAC_DENOM_1_DP_MST_DPTX_FLDMASK_LEN                           8

#define TS_FRAC_DENOM_2_DP_MST_DPTX_FLDMASK                               0xff00
#define TS_FRAC_DENOM_2_DP_MST_DPTX_FLDMASK_POS                           8
#define TS_FRAC_DENOM_2_DP_MST_DPTX_FLDMASK_LEN                           8

#define REG_3938_DP_MST_DPTX (0x3938)
#define TS_FRAC_DENOM_3_DP_MST_DPTX_FLDMASK                               0xff
#define TS_FRAC_DENOM_3_DP_MST_DPTX_FLDMASK_POS                           0
#define TS_FRAC_DENOM_3_DP_MST_DPTX_FLDMASK_LEN                           8

#define TS_FRAC_DENOM_4_DP_MST_DPTX_FLDMASK                               0xff00
#define TS_FRAC_DENOM_4_DP_MST_DPTX_FLDMASK_POS                           8
#define TS_FRAC_DENOM_4_DP_MST_DPTX_FLDMASK_LEN                           8

#define REG_393C_DP_MST_DPTX (0x393C)
#define TS_FRAC_DENOM_5_DP_MST_DPTX_FLDMASK                               0xff
#define TS_FRAC_DENOM_5_DP_MST_DPTX_FLDMASK_POS                           0
#define TS_FRAC_DENOM_5_DP_MST_DPTX_FLDMASK_LEN                           8

#define TS_FRAC_DENOM_6_DP_MST_DPTX_FLDMASK                               0xff00
#define TS_FRAC_DENOM_6_DP_MST_DPTX_FLDMASK_POS                           8
#define TS_FRAC_DENOM_6_DP_MST_DPTX_FLDMASK_LEN                           8

#define REG_3940_DP_MST_DPTX (0x3940)
#define TS_FRAC_DENOM_7_DP_MST_DPTX_FLDMASK                               0xff
#define TS_FRAC_DENOM_7_DP_MST_DPTX_FLDMASK_POS                           0
#define TS_FRAC_DENOM_7_DP_MST_DPTX_FLDMASK_LEN                           8

#define TS_FRAC_DENOM_8_DP_MST_DPTX_FLDMASK                               0xff00
#define TS_FRAC_DENOM_8_DP_MST_DPTX_FLDMASK_POS                           8
#define TS_FRAC_DENOM_8_DP_MST_DPTX_FLDMASK_LEN                           8

#define REG_3944_DP_MST_DPTX (0x3944)
#define TS_FRAC_ENUM_1_DP_MST_DPTX_FLDMASK                                0xff
#define TS_FRAC_ENUM_1_DP_MST_DPTX_FLDMASK_POS                            0
#define TS_FRAC_ENUM_1_DP_MST_DPTX_FLDMASK_LEN                            8

#define TS_FRAC_ENUM_2_DP_MST_DPTX_FLDMASK                                0xff00
#define TS_FRAC_ENUM_2_DP_MST_DPTX_FLDMASK_POS                            8
#define TS_FRAC_ENUM_2_DP_MST_DPTX_FLDMASK_LEN                            8

#define REG_3948_DP_MST_DPTX (0x3948)
#define TS_FRAC_ENUM_3_DP_MST_DPTX_FLDMASK                                0xff
#define TS_FRAC_ENUM_3_DP_MST_DPTX_FLDMASK_POS                            0
#define TS_FRAC_ENUM_3_DP_MST_DPTX_FLDMASK_LEN                            8

#define TS_FRAC_ENUM_4_DP_MST_DPTX_FLDMASK                                0xff00
#define TS_FRAC_ENUM_4_DP_MST_DPTX_FLDMASK_POS                            8
#define TS_FRAC_ENUM_4_DP_MST_DPTX_FLDMASK_LEN                            8

#define REG_394C_DP_MST_DPTX (0x394C)
#define TS_FRAC_ENUM_5_DP_MST_DPTX_FLDMASK                                0xff
#define TS_FRAC_ENUM_5_DP_MST_DPTX_FLDMASK_POS                            0
#define TS_FRAC_ENUM_5_DP_MST_DPTX_FLDMASK_LEN                            8

#define TS_FRAC_ENUM_6_DP_MST_DPTX_FLDMASK                                0xff00
#define TS_FRAC_ENUM_6_DP_MST_DPTX_FLDMASK_POS                            8
#define TS_FRAC_ENUM_6_DP_MST_DPTX_FLDMASK_LEN                            8

#define REG_3950_DP_MST_DPTX (0x3950)
#define TS_FRAC_ENUM_7_DP_MST_DPTX_FLDMASK                                0xff
#define TS_FRAC_ENUM_7_DP_MST_DPTX_FLDMASK_POS                            0
#define TS_FRAC_ENUM_7_DP_MST_DPTX_FLDMASK_LEN                            8

#define TS_FRAC_ENUM_8_DP_MST_DPTX_FLDMASK                                0xff00
#define TS_FRAC_ENUM_8_DP_MST_DPTX_FLDMASK_POS                            8
#define TS_FRAC_ENUM_8_DP_MST_DPTX_FLDMASK_LEN                            8

#define REG_3954_DP_MST_DPTX (0x3954)
#define TS_INT_1_DP_MST_DPTX_FLDMASK                                      0x3f
#define TS_INT_1_DP_MST_DPTX_FLDMASK_POS                                  0
#define TS_INT_1_DP_MST_DPTX_FLDMASK_LEN                                  6

#define TS_INT_2_DP_MST_DPTX_FLDMASK                                      0xff00
#define TS_INT_2_DP_MST_DPTX_FLDMASK_POS                                  8
#define TS_INT_2_DP_MST_DPTX_FLDMASK_LEN                                  8

#define REG_3958_DP_MST_DPTX (0x3958)
#define TS_INT_3_DP_MST_DPTX_FLDMASK                                      0x3f
#define TS_INT_3_DP_MST_DPTX_FLDMASK_POS                                  0
#define TS_INT_3_DP_MST_DPTX_FLDMASK_LEN                                  6

#define TS_INT_4_DP_MST_DPTX_FLDMASK                                      0xff00
#define TS_INT_4_DP_MST_DPTX_FLDMASK_POS                                  8
#define TS_INT_4_DP_MST_DPTX_FLDMASK_LEN                                  8

#define REG_395C_DP_MST_DPTX (0x395C)
#define TS_INT_5_DP_MST_DPTX_FLDMASK                                      0x3f
#define TS_INT_5_DP_MST_DPTX_FLDMASK_POS                                  0
#define TS_INT_5_DP_MST_DPTX_FLDMASK_LEN                                  6

#define TS_INT_6_DP_MST_DPTX_FLDMASK                                      0xff00
#define TS_INT_6_DP_MST_DPTX_FLDMASK_POS                                  8
#define TS_INT_6_DP_MST_DPTX_FLDMASK_LEN                                  8

#define REG_3960_DP_MST_DPTX (0x3960)
#define TS_INT_7_DP_MST_DPTX_FLDMASK                                      0x3f
#define TS_INT_7_DP_MST_DPTX_FLDMASK_POS                                  0
#define TS_INT_7_DP_MST_DPTX_FLDMASK_LEN                                  6

#define TS_INT_8_DP_MST_DPTX_FLDMASK                                      0xff00
#define TS_INT_8_DP_MST_DPTX_FLDMASK_POS                                  8
#define TS_INT_8_DP_MST_DPTX_FLDMASK_LEN                                  8

#define REG_3964_DP_MST_DPTX (0x3964)
#define RATE_GOVERNER_MODE_1_DP_MST_DPTX_FLDMASK                          0x3
#define RATE_GOVERNER_MODE_1_DP_MST_DPTX_FLDMASK_POS                      0
#define RATE_GOVERNER_MODE_1_DP_MST_DPTX_FLDMASK_LEN                      2

#define RATE_GOVERNER_MODE_2_DP_MST_DPTX_FLDMASK                          0xc
#define RATE_GOVERNER_MODE_2_DP_MST_DPTX_FLDMASK_POS                      2
#define RATE_GOVERNER_MODE_2_DP_MST_DPTX_FLDMASK_LEN                      2

#define RATE_GOVERNER_MODE_3_DP_MST_DPTX_FLDMASK                          0x30
#define RATE_GOVERNER_MODE_3_DP_MST_DPTX_FLDMASK_POS                      4
#define RATE_GOVERNER_MODE_3_DP_MST_DPTX_FLDMASK_LEN                      2

#define RATE_GOVERNER_MODE_4_DP_MST_DPTX_FLDMASK                          0xc0
#define RATE_GOVERNER_MODE_4_DP_MST_DPTX_FLDMASK_POS                      6
#define RATE_GOVERNER_MODE_4_DP_MST_DPTX_FLDMASK_LEN                      2

#define RATE_GOVERNER_MODE_5_DP_MST_DPTX_FLDMASK                          0x300
#define RATE_GOVERNER_MODE_5_DP_MST_DPTX_FLDMASK_POS                      8
#define RATE_GOVERNER_MODE_5_DP_MST_DPTX_FLDMASK_LEN                      2

#define RATE_GOVERNER_MODE_6_DP_MST_DPTX_FLDMASK                          0xc00
#define RATE_GOVERNER_MODE_6_DP_MST_DPTX_FLDMASK_POS                      10
#define RATE_GOVERNER_MODE_6_DP_MST_DPTX_FLDMASK_LEN                      2

#define RATE_GOVERNER_MODE_7_DP_MST_DPTX_FLDMASK                          0x3000
#define RATE_GOVERNER_MODE_7_DP_MST_DPTX_FLDMASK_POS                      12
#define RATE_GOVERNER_MODE_7_DP_MST_DPTX_FLDMASK_LEN                      2

#define RATE_GOVERNER_MODE_8_DP_MST_DPTX_FLDMASK                          0xc000
#define RATE_GOVERNER_MODE_8_DP_MST_DPTX_FLDMASK_POS                      14
#define RATE_GOVERNER_MODE_8_DP_MST_DPTX_FLDMASK_LEN                      2

#define REG_3968_DP_MST_DPTX (0x3968)
#define RATE_GOVERNER_READ_FIFO_MODE_1_DP_MST_DPTX_FLDMASK                0x1
#define RATE_GOVERNER_READ_FIFO_MODE_1_DP_MST_DPTX_FLDMASK_POS            0
#define RATE_GOVERNER_READ_FIFO_MODE_1_DP_MST_DPTX_FLDMASK_LEN            1

#define RATE_GOVERNER_READ_FIFO_MODE_2_DP_MST_DPTX_FLDMASK                0x2
#define RATE_GOVERNER_READ_FIFO_MODE_2_DP_MST_DPTX_FLDMASK_POS            1
#define RATE_GOVERNER_READ_FIFO_MODE_2_DP_MST_DPTX_FLDMASK_LEN            1

#define RATE_GOVERNER_READ_FIFO_MODE_3_DP_MST_DPTX_FLDMASK                0x4
#define RATE_GOVERNER_READ_FIFO_MODE_3_DP_MST_DPTX_FLDMASK_POS            2
#define RATE_GOVERNER_READ_FIFO_MODE_3_DP_MST_DPTX_FLDMASK_LEN            1

#define RATE_GOVERNER_READ_FIFO_MODE_4_DP_MST_DPTX_FLDMASK                0x8
#define RATE_GOVERNER_READ_FIFO_MODE_4_DP_MST_DPTX_FLDMASK_POS            3
#define RATE_GOVERNER_READ_FIFO_MODE_4_DP_MST_DPTX_FLDMASK_LEN            1

#define RATE_GOVERNER_READ_FIFO_MODE_5_DP_MST_DPTX_FLDMASK                0x10
#define RATE_GOVERNER_READ_FIFO_MODE_5_DP_MST_DPTX_FLDMASK_POS            4
#define RATE_GOVERNER_READ_FIFO_MODE_5_DP_MST_DPTX_FLDMASK_LEN            1

#define RATE_GOVERNER_READ_FIFO_MODE_6_DP_MST_DPTX_FLDMASK                0x20
#define RATE_GOVERNER_READ_FIFO_MODE_6_DP_MST_DPTX_FLDMASK_POS            5
#define RATE_GOVERNER_READ_FIFO_MODE_6_DP_MST_DPTX_FLDMASK_LEN            1

#define RATE_GOVERNER_READ_FIFO_MODE_7_DP_MST_DPTX_FLDMASK                0x40
#define RATE_GOVERNER_READ_FIFO_MODE_7_DP_MST_DPTX_FLDMASK_POS            6
#define RATE_GOVERNER_READ_FIFO_MODE_7_DP_MST_DPTX_FLDMASK_LEN            1

#define RATE_GOVERNER_READ_FIFO_MODE_8_DP_MST_DPTX_FLDMASK                0x80
#define RATE_GOVERNER_READ_FIFO_MODE_8_DP_MST_DPTX_FLDMASK_POS            7
#define RATE_GOVERNER_READ_FIFO_MODE_8_DP_MST_DPTX_FLDMASK_LEN            1

#define REG_396C_DP_MST_DPTX (0x396C)
#define RATE_GOVERNER_TO_ENCODE0_DP_MST_DPTX_FLDMASK                      0xf
#define RATE_GOVERNER_TO_ENCODE0_DP_MST_DPTX_FLDMASK_POS                  0
#define RATE_GOVERNER_TO_ENCODE0_DP_MST_DPTX_FLDMASK_LEN                  4

#define RATE_GOVERNER_TO_ENCODE1_DP_MST_DPTX_FLDMASK                      0xf0
#define RATE_GOVERNER_TO_ENCODE1_DP_MST_DPTX_FLDMASK_POS                  4
#define RATE_GOVERNER_TO_ENCODE1_DP_MST_DPTX_FLDMASK_LEN                  4

#define RATE_GOVERNER_TO_ENCODE2_DP_MST_DPTX_FLDMASK                      0xf00
#define RATE_GOVERNER_TO_ENCODE2_DP_MST_DPTX_FLDMASK_POS                  8
#define RATE_GOVERNER_TO_ENCODE2_DP_MST_DPTX_FLDMASK_LEN                  4

#define RATE_GOVERNER_TO_ENCODE3_DP_MST_DPTX_FLDMASK                      0xf000
#define RATE_GOVERNER_TO_ENCODE3_DP_MST_DPTX_FLDMASK_POS                  12
#define RATE_GOVERNER_TO_ENCODE3_DP_MST_DPTX_FLDMASK_LEN                  4

#define REG_3970_DP_MST_DPTX (0x3970)
#define VOTING_EN_DP_MST_DPTX_FLDMASK                                     0x1
#define VOTING_EN_DP_MST_DPTX_FLDMASK_POS                                 0
#define VOTING_EN_DP_MST_DPTX_FLDMASK_LEN                                 1

#define VOTING_KCODE_EXTEND_EN_DP_MST_DPTX_FLDMASK                        0x2
#define VOTING_KCODE_EXTEND_EN_DP_MST_DPTX_FLDMASK_POS                    1
#define VOTING_KCODE_EXTEND_EN_DP_MST_DPTX_FLDMASK_LEN                    1

#define VOTING_LANE_DECISION_DP_MST_DPTX_FLDMASK                          0xc
#define VOTING_LANE_DECISION_DP_MST_DPTX_FLDMASK_POS                      2
#define VOTING_LANE_DECISION_DP_MST_DPTX_FLDMASK_LEN                      2

#define VOTING_LANE_SEL_DP_MST_DPTX_FLDMASK                               0x70
#define VOTING_LANE_SEL_DP_MST_DPTX_FLDMASK_POS                           4
#define VOTING_LANE_SEL_DP_MST_DPTX_FLDMASK_LEN                           3

#define VOTING_LANE0_KCODE_ERROR_IRQ_CLR_DP_MST_DPTX_FLDMASK              0x80
#define VOTING_LANE0_KCODE_ERROR_IRQ_CLR_DP_MST_DPTX_FLDMASK_POS          7
#define VOTING_LANE0_KCODE_ERROR_IRQ_CLR_DP_MST_DPTX_FLDMASK_LEN          1

#define VOTING_LANE1_KCODE_ERROR_IRQ_CLR_DP_MST_DPTX_FLDMASK              0x100
#define VOTING_LANE1_KCODE_ERROR_IRQ_CLR_DP_MST_DPTX_FLDMASK_POS          8
#define VOTING_LANE1_KCODE_ERROR_IRQ_CLR_DP_MST_DPTX_FLDMASK_LEN          1

#define VOTING_LANE2_KCODE_ERROR_IRQ_CLR_DP_MST_DPTX_FLDMASK              0x200
#define VOTING_LANE2_KCODE_ERROR_IRQ_CLR_DP_MST_DPTX_FLDMASK_POS          9
#define VOTING_LANE2_KCODE_ERROR_IRQ_CLR_DP_MST_DPTX_FLDMASK_LEN          1

#define VOTING_LANE3_KCODE_ERROR_IRQ_CLR_DP_MST_DPTX_FLDMASK              0x400
#define VOTING_LANE3_KCODE_ERROR_IRQ_CLR_DP_MST_DPTX_FLDMASK_POS          10
#define VOTING_LANE3_KCODE_ERROR_IRQ_CLR_DP_MST_DPTX_FLDMASK_LEN          1

#define VOTING_LANE0_KCODE_ERROR_IRQ_DP_MST_DPTX_FLDMASK                  0x800
#define VOTING_LANE0_KCODE_ERROR_IRQ_DP_MST_DPTX_FLDMASK_POS              11
#define VOTING_LANE0_KCODE_ERROR_IRQ_DP_MST_DPTX_FLDMASK_LEN              1

#define VOTING_LANE1_KCODE_ERROR_IRQ_DP_MST_DPTX_FLDMASK                  0x1000
#define VOTING_LANE1_KCODE_ERROR_IRQ_DP_MST_DPTX_FLDMASK_POS              12
#define VOTING_LANE1_KCODE_ERROR_IRQ_DP_MST_DPTX_FLDMASK_LEN              1

#define VOTING_LANE2_KCODE_ERROR_IRQ_DP_MST_DPTX_FLDMASK                  0x2000
#define VOTING_LANE2_KCODE_ERROR_IRQ_DP_MST_DPTX_FLDMASK_POS              13
#define VOTING_LANE2_KCODE_ERROR_IRQ_DP_MST_DPTX_FLDMASK_LEN              1

#define VOTING_LANE3_KCODE_ERROR_IRQ_DP_MST_DPTX_FLDMASK                  0x4000
#define VOTING_LANE3_KCODE_ERROR_IRQ_DP_MST_DPTX_FLDMASK_POS              14
#define VOTING_LANE3_KCODE_ERROR_IRQ_DP_MST_DPTX_FLDMASK_LEN              1

#define VOTING_EN_EQ2_DP_MST_DPTX_FLDMASK                                 0x8000
#define VOTING_EN_EQ2_DP_MST_DPTX_FLDMASK_POS                             15
#define VOTING_EN_EQ2_DP_MST_DPTX_FLDMASK_LEN                             1

#define REG_3974_DP_MST_DPTX (0x3974)
#define VCPF_REPLACE_C1_DP_MST_DPTX_FLDMASK                               0x1
#define VCPF_REPLACE_C1_DP_MST_DPTX_FLDMASK_POS                           0
#define VCPF_REPLACE_C1_DP_MST_DPTX_FLDMASK_LEN                           1

#define VCPF_DETECT_CLR_DP_MST_DPTX_FLDMASK                               0x2
#define VCPF_DETECT_CLR_DP_MST_DPTX_FLDMASK_POS                           1
#define VCPF_DETECT_CLR_DP_MST_DPTX_FLDMASK_LEN                           1

#define REG_3978_DP_MST_DPTX (0x3978)
#define VCPF_DETECT_1LANE_DP_MST_DPTX_FLDMASK                             0xff
#define VCPF_DETECT_1LANE_DP_MST_DPTX_FLDMASK_POS                         0
#define VCPF_DETECT_1LANE_DP_MST_DPTX_FLDMASK_LEN                         8

#define VCPF_DETECT_2LANE_DP_MST_DPTX_FLDMASK                             0xff00
#define VCPF_DETECT_2LANE_DP_MST_DPTX_FLDMASK_POS                         8
#define VCPF_DETECT_2LANE_DP_MST_DPTX_FLDMASK_LEN                         8

#define REG_3980_DP_MST_DPTX (0x3980)
#define ACT_TRIGGER_MST_TX_DP_MST_DPTX_FLDMASK                            0x1
#define ACT_TRIGGER_MST_TX_DP_MST_DPTX_FLDMASK_POS                        0
#define ACT_TRIGGER_MST_TX_DP_MST_DPTX_FLDMASK_LEN                        1

#define VC_PAYLOAD_TABLE_TX_UPDATE_DP_MST_DPTX_FLDMASK                    0x2
#define VC_PAYLOAD_TABLE_TX_UPDATE_DP_MST_DPTX_FLDMASK_POS                1
#define VC_PAYLOAD_TABLE_TX_UPDATE_DP_MST_DPTX_FLDMASK_LEN                1

#define ENCRYPTION_EN_MST_TX_DP_MST_DPTX_FLDMASK                          0x4
#define ENCRYPTION_EN_MST_TX_DP_MST_DPTX_FLDMASK_POS                      2
#define ENCRYPTION_EN_MST_TX_DP_MST_DPTX_FLDMASK_LEN                      1

#define LINK_VERIFY_PATTERN_MODE_DP_MST_DPTX_FLDMASK                      0x8
#define LINK_VERIFY_PATTERN_MODE_DP_MST_DPTX_FLDMASK_POS                  3
#define LINK_VERIFY_PATTERN_MODE_DP_MST_DPTX_FLDMASK_LEN                  1

#define TRIG_HDCP_TIMESLOT_MST_TX_DP_MST_DPTX_FLDMASK                     0x10
#define TRIG_HDCP_TIMESLOT_MST_TX_DP_MST_DPTX_FLDMASK_POS                 4
#define TRIG_HDCP_TIMESLOT_MST_TX_DP_MST_DPTX_FLDMASK_LEN                 1

#define REG_3984_DP_MST_DPTX (0x3984)
#define HDCP_TIMESLOT_MST_TX_0_DP_MST_DPTX_FLDMASK                        0xffff
#define HDCP_TIMESLOT_MST_TX_0_DP_MST_DPTX_FLDMASK_POS                    0
#define HDCP_TIMESLOT_MST_TX_0_DP_MST_DPTX_FLDMASK_LEN                    16

#define REG_3988_DP_MST_DPTX (0x3988)
#define HDCP_TIMESLOT_MST_TX_1_DP_MST_DPTX_FLDMASK                        0xffff
#define HDCP_TIMESLOT_MST_TX_1_DP_MST_DPTX_FLDMASK_POS                    0
#define HDCP_TIMESLOT_MST_TX_1_DP_MST_DPTX_FLDMASK_LEN                    16

#define REG_398C_DP_MST_DPTX (0x398C)
#define HDCP_TIMESLOT_MST_TX_2_DP_MST_DPTX_FLDMASK                        0xffff
#define HDCP_TIMESLOT_MST_TX_2_DP_MST_DPTX_FLDMASK_POS                    0
#define HDCP_TIMESLOT_MST_TX_2_DP_MST_DPTX_FLDMASK_LEN                    16

#define REG_3990_DP_MST_DPTX (0x3990)
#define HDCP_TIMESLOT_MST_TX_3_DP_MST_DPTX_FLDMASK                        0xffff
#define HDCP_TIMESLOT_MST_TX_3_DP_MST_DPTX_FLDMASK_POS                    0
#define HDCP_TIMESLOT_MST_TX_3_DP_MST_DPTX_FLDMASK_LEN                    16

#define REG_3994_DP_MST_DPTX (0x3994)
#define HDCP_TIMESLOT_TYPE_TX_0_DP_MST_DPTX_FLDMASK                       0xffff
#define HDCP_TIMESLOT_TYPE_TX_0_DP_MST_DPTX_FLDMASK_POS                   0
#define HDCP_TIMESLOT_TYPE_TX_0_DP_MST_DPTX_FLDMASK_LEN                   16

#define REG_3998_DP_MST_DPTX (0x3998)
#define HDCP_TIMESLOT_TYPE_TX_1_DP_MST_DPTX_FLDMASK                       0xffff
#define HDCP_TIMESLOT_TYPE_TX_1_DP_MST_DPTX_FLDMASK_POS                   0
#define HDCP_TIMESLOT_TYPE_TX_1_DP_MST_DPTX_FLDMASK_LEN                   16

#define REG_399C_DP_MST_DPTX (0x399C)
#define HDCP_TIMESLOT_TYPE_TX_2_DP_MST_DPTX_FLDMASK                       0xffff
#define HDCP_TIMESLOT_TYPE_TX_2_DP_MST_DPTX_FLDMASK_POS                   0
#define HDCP_TIMESLOT_TYPE_TX_2_DP_MST_DPTX_FLDMASK_LEN                   16

#define REG_39A0_DP_MST_DPTX (0x39A0)
#define HDCP_TIMESLOT_TYPE_TX_3_DP_MST_DPTX_FLDMASK                       0xffff
#define HDCP_TIMESLOT_TYPE_TX_3_DP_MST_DPTX_FLDMASK_POS                   0
#define HDCP_TIMESLOT_TYPE_TX_3_DP_MST_DPTX_FLDMASK_LEN                   16

#define REG_39BC_DP_MST_DPTX (0x39BC)
#define ERROR_MST_SYMBOL_HAPPEN_IRQ_CLR_1_DP_MST_DPTX_FLDMASK             0x1
#define ERROR_MST_SYMBOL_HAPPEN_IRQ_CLR_1_DP_MST_DPTX_FLDMASK_POS         0
#define ERROR_MST_SYMBOL_HAPPEN_IRQ_CLR_1_DP_MST_DPTX_FLDMASK_LEN         1

#define ERROR_MST_SYMBOL_HAPPEN_IRQ_CLR_2_DP_MST_DPTX_FLDMASK             0x2
#define ERROR_MST_SYMBOL_HAPPEN_IRQ_CLR_2_DP_MST_DPTX_FLDMASK_POS         1
#define ERROR_MST_SYMBOL_HAPPEN_IRQ_CLR_2_DP_MST_DPTX_FLDMASK_LEN         1

#define ERROR_MST_SYMBOL_HAPPEN_IRQ_CLR_3_DP_MST_DPTX_FLDMASK             0x4
#define ERROR_MST_SYMBOL_HAPPEN_IRQ_CLR_3_DP_MST_DPTX_FLDMASK_POS         2
#define ERROR_MST_SYMBOL_HAPPEN_IRQ_CLR_3_DP_MST_DPTX_FLDMASK_LEN         1

#define ERROR_MST_SYMBOL_HAPPEN_IRQ_CLR_4_DP_MST_DPTX_FLDMASK             0x8
#define ERROR_MST_SYMBOL_HAPPEN_IRQ_CLR_4_DP_MST_DPTX_FLDMASK_POS         3
#define ERROR_MST_SYMBOL_HAPPEN_IRQ_CLR_4_DP_MST_DPTX_FLDMASK_LEN         1

#define ERROR_MST_SYMBOL_HAPPEN_IRQ_CLR_5_DP_MST_DPTX_FLDMASK             0x10
#define ERROR_MST_SYMBOL_HAPPEN_IRQ_CLR_5_DP_MST_DPTX_FLDMASK_POS         4
#define ERROR_MST_SYMBOL_HAPPEN_IRQ_CLR_5_DP_MST_DPTX_FLDMASK_LEN         1

#define ERROR_MST_SYMBOL_HAPPEN_IRQ_CLR_6_DP_MST_DPTX_FLDMASK             0x20
#define ERROR_MST_SYMBOL_HAPPEN_IRQ_CLR_6_DP_MST_DPTX_FLDMASK_POS         5
#define ERROR_MST_SYMBOL_HAPPEN_IRQ_CLR_6_DP_MST_DPTX_FLDMASK_LEN         1

#define ERROR_MST_SYMBOL_HAPPEN_IRQ_CLR_7_DP_MST_DPTX_FLDMASK             0x40
#define ERROR_MST_SYMBOL_HAPPEN_IRQ_CLR_7_DP_MST_DPTX_FLDMASK_POS         6
#define ERROR_MST_SYMBOL_HAPPEN_IRQ_CLR_7_DP_MST_DPTX_FLDMASK_LEN         1

#define ERROR_MST_SYMBOL_HAPPEN_IRQ_CLR_8_DP_MST_DPTX_FLDMASK             0x80
#define ERROR_MST_SYMBOL_HAPPEN_IRQ_CLR_8_DP_MST_DPTX_FLDMASK_POS         7
#define ERROR_MST_SYMBOL_HAPPEN_IRQ_CLR_8_DP_MST_DPTX_FLDMASK_LEN         1

#define ERROR_MST_SYMBOL_HAPPEN_IRQ_1_DP_MST_DPTX_FLDMASK                 0x100
#define ERROR_MST_SYMBOL_HAPPEN_IRQ_1_DP_MST_DPTX_FLDMASK_POS             8
#define ERROR_MST_SYMBOL_HAPPEN_IRQ_1_DP_MST_DPTX_FLDMASK_LEN             1

#define ERROR_MST_SYMBOL_HAPPEN_IRQ_2_DP_MST_DPTX_FLDMASK                 0x200
#define ERROR_MST_SYMBOL_HAPPEN_IRQ_2_DP_MST_DPTX_FLDMASK_POS             9
#define ERROR_MST_SYMBOL_HAPPEN_IRQ_2_DP_MST_DPTX_FLDMASK_LEN             1

#define ERROR_MST_SYMBOL_HAPPEN_IRQ_3_DP_MST_DPTX_FLDMASK                 0x400
#define ERROR_MST_SYMBOL_HAPPEN_IRQ_3_DP_MST_DPTX_FLDMASK_POS             10
#define ERROR_MST_SYMBOL_HAPPEN_IRQ_3_DP_MST_DPTX_FLDMASK_LEN             1

#define ERROR_MST_SYMBOL_HAPPEN_IRQ_4_DP_MST_DPTX_FLDMASK                 0x800
#define ERROR_MST_SYMBOL_HAPPEN_IRQ_4_DP_MST_DPTX_FLDMASK_POS             11
#define ERROR_MST_SYMBOL_HAPPEN_IRQ_4_DP_MST_DPTX_FLDMASK_LEN             1

#define ERROR_MST_SYMBOL_HAPPEN_IRQ_5_DP_MST_DPTX_FLDMASK                 0x1000
#define ERROR_MST_SYMBOL_HAPPEN_IRQ_5_DP_MST_DPTX_FLDMASK_POS             12
#define ERROR_MST_SYMBOL_HAPPEN_IRQ_5_DP_MST_DPTX_FLDMASK_LEN             1

#define ERROR_MST_SYMBOL_HAPPEN_IRQ_6_DP_MST_DPTX_FLDMASK                 0x2000
#define ERROR_MST_SYMBOL_HAPPEN_IRQ_6_DP_MST_DPTX_FLDMASK_POS             13
#define ERROR_MST_SYMBOL_HAPPEN_IRQ_6_DP_MST_DPTX_FLDMASK_LEN             1

#define ERROR_MST_SYMBOL_HAPPEN_IRQ_7_DP_MST_DPTX_FLDMASK                 0x4000
#define ERROR_MST_SYMBOL_HAPPEN_IRQ_7_DP_MST_DPTX_FLDMASK_POS             14
#define ERROR_MST_SYMBOL_HAPPEN_IRQ_7_DP_MST_DPTX_FLDMASK_LEN             1

#define ERROR_MST_SYMBOL_HAPPEN_IRQ_8_DP_MST_DPTX_FLDMASK                 0x8000
#define ERROR_MST_SYMBOL_HAPPEN_IRQ_8_DP_MST_DPTX_FLDMASK_POS             15
#define ERROR_MST_SYMBOL_HAPPEN_IRQ_8_DP_MST_DPTX_FLDMASK_LEN             1

#define REG_39C4_DP_MST_DPTX (0x39C4)
#define EN_CLK_COMP_DP_MST_DPTX_FLDMASK                                   0x1
#define EN_CLK_COMP_DP_MST_DPTX_FLDMASK_POS                               0
#define EN_CLK_COMP_DP_MST_DPTX_FLDMASK_LEN                               1

#define REG_39C8_DP_MST_DPTX (0x39C8)
#define MST_XTAL_CNT_DP_MST_DPTX_FLDMASK                                  0xffff
#define MST_XTAL_CNT_DP_MST_DPTX_FLDMASK_POS                              0
#define MST_XTAL_CNT_DP_MST_DPTX_FLDMASK_LEN                              16

#define REG_39CC_DP_MST_DPTX (0x39CC)
#define MST_RX_ALL_CNT_0_DP_MST_DPTX_FLDMASK                              0xffff
#define MST_RX_ALL_CNT_0_DP_MST_DPTX_FLDMASK_POS                          0
#define MST_RX_ALL_CNT_0_DP_MST_DPTX_FLDMASK_LEN                          16

#define REG_39D0_DP_MST_DPTX (0x39D0)
#define MST_RX_ALL_CNT_1_DP_MST_DPTX_FLDMASK                              0xffff
#define MST_RX_ALL_CNT_1_DP_MST_DPTX_FLDMASK_POS                          0
#define MST_RX_ALL_CNT_1_DP_MST_DPTX_FLDMASK_LEN                          16

#define REG_39D4_DP_MST_DPTX (0x39D4)
#define MST_TX_CNT_0_DP_MST_DPTX_FLDMASK                                  0xffff
#define MST_TX_CNT_0_DP_MST_DPTX_FLDMASK_POS                              0
#define MST_TX_CNT_0_DP_MST_DPTX_FLDMASK_LEN                              16

#define REG_39D8_DP_MST_DPTX (0x39D8)
#define MST_TX_CNT_1_DP_MST_DPTX_FLDMASK                                  0xffff
#define MST_TX_CNT_1_DP_MST_DPTX_FLDMASK_POS                              0
#define MST_TX_CNT_1_DP_MST_DPTX_FLDMASK_LEN                              16

#define REG_39E8_DP_MST_DPTX (0x39E8)
#define MST_RESERVED0_DP_MST_DPTX_FLDMASK                                 0xffff
#define MST_RESERVED0_DP_MST_DPTX_FLDMASK_POS                             0
#define MST_RESERVED0_DP_MST_DPTX_FLDMASK_LEN                             16

#define REG_39EC_DP_MST_DPTX (0x39EC)
#define MST_RESERVED1_DP_MST_DPTX_FLDMASK                                 0xffff
#define MST_RESERVED1_DP_MST_DPTX_FLDMASK_POS                             0
#define MST_RESERVED1_DP_MST_DPTX_FLDMASK_LEN                             16

#define REG_39F0_DP_MST_DPTX (0x39F0)
#define MST_RESERVED2_DP_MST_DPTX_FLDMASK                                 0xffff
#define MST_RESERVED2_DP_MST_DPTX_FLDMASK_POS                             0
#define MST_RESERVED2_DP_MST_DPTX_FLDMASK_LEN                             16

#define REG_39F4_DP_MST_DPTX (0x39F4)
#define MST_RESERVED3_DP_MST_DPTX_FLDMASK                                 0xffff
#define MST_RESERVED3_DP_MST_DPTX_FLDMASK_POS                             0
#define MST_RESERVED3_DP_MST_DPTX_FLDMASK_LEN                             16

#define REG_39F8_DP_MST_DPTX (0x39F8)
#define MST_RESERVED4_DP_MST_DPTX_FLDMASK                                 0xffff
#define MST_RESERVED4_DP_MST_DPTX_FLDMASK_POS                             0
#define MST_RESERVED4_DP_MST_DPTX_FLDMASK_LEN                             16

#define REG_39FC_DP_MST_DPTX (0x39FC)
#define MST_RESERVED5_DP_MST_DPTX_FLDMASK                                 0xffff
#define MST_RESERVED5_DP_MST_DPTX_FLDMASK_POS                             0
#define MST_RESERVED5_DP_MST_DPTX_FLDMASK_LEN                             16

#define REG_3A00_DP_ENCODER0_P1 (0x3A00)
#define LANE_NUM_DP_ENCODER0_P1_FLDMASK                                   0x3
#define LANE_NUM_DP_ENCODER0_P1_FLDMASK_POS                               0
#define LANE_NUM_DP_ENCODER0_P1_FLDMASK_LEN                               2

#define VIDEO_MUTE_SW_DP_ENCODER0_P1_FLDMASK                              0x4
#define VIDEO_MUTE_SW_DP_ENCODER0_P1_FLDMASK_POS                          2
#define VIDEO_MUTE_SW_DP_ENCODER0_P1_FLDMASK_LEN                          1

#define VIDEO_MUTE_SEL_DP_ENCODER0_P1_FLDMASK                             0x8
#define VIDEO_MUTE_SEL_DP_ENCODER0_P1_FLDMASK_POS                         3
#define VIDEO_MUTE_SEL_DP_ENCODER0_P1_FLDMASK_LEN                         1

#define ENHANCED_FRAME_EN_DP_ENCODER0_P1_FLDMASK                          0x10
#define ENHANCED_FRAME_EN_DP_ENCODER0_P1_FLDMASK_POS                      4
#define ENHANCED_FRAME_EN_DP_ENCODER0_P1_FLDMASK_LEN                      1

#define HDCP_FRAME_EN_DP_ENCODER0_P1_FLDMASK                              0x20
#define HDCP_FRAME_EN_DP_ENCODER0_P1_FLDMASK_POS                          5
#define HDCP_FRAME_EN_DP_ENCODER0_P1_FLDMASK_LEN                          1

#define IDP_EN_DP_ENCODER0_P1_FLDMASK                                     0x40
#define IDP_EN_DP_ENCODER0_P1_FLDMASK_POS                                 6
#define IDP_EN_DP_ENCODER0_P1_FLDMASK_LEN                                 1

#define BS_SYMBOL_CNT_RESET_DP_ENCODER0_P1_FLDMASK                        0x80
#define BS_SYMBOL_CNT_RESET_DP_ENCODER0_P1_FLDMASK_POS                    7
#define BS_SYMBOL_CNT_RESET_DP_ENCODER0_P1_FLDMASK_LEN                    1

#define MIXER_DUMMY_DATA_DP_ENCODER0_P1_FLDMASK                           0xff00
#define MIXER_DUMMY_DATA_DP_ENCODER0_P1_FLDMASK_POS                       8
#define MIXER_DUMMY_DATA_DP_ENCODER0_P1_FLDMASK_LEN                       8

#define REG_3A04_DP_ENCODER0_P1 (0x3A04)
#define MIXER_STUFF_DUMMY_DATA_DP_ENCODER0_P1_FLDMASK                     0xff
#define MIXER_STUFF_DUMMY_DATA_DP_ENCODER0_P1_FLDMASK_POS                 0
#define MIXER_STUFF_DUMMY_DATA_DP_ENCODER0_P1_FLDMASK_LEN                 8

#define VIDEO_M_CODE_SEL_DP_ENCODER0_P1_FLDMASK                           0x100
#define VIDEO_M_CODE_SEL_DP_ENCODER0_P1_FLDMASK_POS                       8
#define VIDEO_M_CODE_SEL_DP_ENCODER0_P1_FLDMASK_LEN                       1

#define DP_TX_ENCODER_4P_RESET_SW_DP_ENCODER0_P1_FLDMASK                  0x200
#define DP_TX_ENCODER_4P_RESET_SW_DP_ENCODER0_P1_FLDMASK_POS              9
#define DP_TX_ENCODER_4P_RESET_SW_DP_ENCODER0_P1_FLDMASK_LEN              1

#define MIXER_RESET_SW_DP_ENCODER0_P1_FLDMASK                             0x400
#define MIXER_RESET_SW_DP_ENCODER0_P1_FLDMASK_POS                         10
#define MIXER_RESET_SW_DP_ENCODER0_P1_FLDMASK_LEN                         1

#define VIDEO_RESET_SW_DP_ENCODER0_P1_FLDMASK                             0x800
#define VIDEO_RESET_SW_DP_ENCODER0_P1_FLDMASK_POS                         11
#define VIDEO_RESET_SW_DP_ENCODER0_P1_FLDMASK_LEN                         1

#define VIDEO_PATTERN_GEN_RESET_SW_DP_ENCODER0_P1_FLDMASK                 0x1000
#define VIDEO_PATTERN_GEN_RESET_SW_DP_ENCODER0_P1_FLDMASK_POS             12
#define VIDEO_PATTERN_GEN_RESET_SW_DP_ENCODER0_P1_FLDMASK_LEN             1

#define SDP_RESET_SW_DP_ENCODER0_P1_FLDMASK                               0x2000
#define SDP_RESET_SW_DP_ENCODER0_P1_FLDMASK_POS                           13
#define SDP_RESET_SW_DP_ENCODER0_P1_FLDMASK_LEN                           1

#define DP_TX_MUX_DP_ENCODER0_P1_FLDMASK                                  0x4000
#define DP_TX_MUX_DP_ENCODER0_P1_FLDMASK_POS                              14
#define DP_TX_MUX_DP_ENCODER0_P1_FLDMASK_LEN                              1

#define MIXER_FSM_RESET_DP_ENCODER0_P1_FLDMASK                            0x8000
#define MIXER_FSM_RESET_DP_ENCODER0_P1_FLDMASK_POS                        15
#define MIXER_FSM_RESET_DP_ENCODER0_P1_FLDMASK_LEN                        1

#define REG_3A08_DP_ENCODER0_P1 (0x3A08)
#define VIDEO_M_CODE_SW_0_DP_ENCODER0_P1_FLDMASK                          0xffff
#define VIDEO_M_CODE_SW_0_DP_ENCODER0_P1_FLDMASK_POS                      0
#define VIDEO_M_CODE_SW_0_DP_ENCODER0_P1_FLDMASK_LEN                      16

#define REG_3A0C_DP_ENCODER0_P1 (0x3A0C)
#define VIDEO_M_CODE_SW_1_DP_ENCODER0_P1_FLDMASK                          0xff
#define VIDEO_M_CODE_SW_1_DP_ENCODER0_P1_FLDMASK_POS                      0
#define VIDEO_M_CODE_SW_1_DP_ENCODER0_P1_FLDMASK_LEN                      8

#define VIDEO_M_CODE_PULSE_DP_ENCODER0_P1_FLDMASK                         0x100
#define VIDEO_M_CODE_PULSE_DP_ENCODER0_P1_FLDMASK_POS                     8
#define VIDEO_M_CODE_PULSE_DP_ENCODER0_P1_FLDMASK_LEN                     1

#define COMPRESSEDSTREAM_FLAG_DP_ENCODER0_P1_FLDMASK                      0x200
#define COMPRESSEDSTREAM_FLAG_DP_ENCODER0_P1_FLDMASK_POS                  9
#define COMPRESSEDSTREAM_FLAG_DP_ENCODER0_P1_FLDMASK_LEN                  1

#define SDP_SPLIT_EN_DP_ENCODER0_P1_FLDMASK                               0x400
#define SDP_SPLIT_EN_DP_ENCODER0_P1_FLDMASK_POS                           10
#define SDP_SPLIT_EN_DP_ENCODER0_P1_FLDMASK_LEN                           1

#define SDP_SPLIT_FIFO_RST_DP_ENCODER0_P1_FLDMASK                         0x800
#define SDP_SPLIT_FIFO_RST_DP_ENCODER0_P1_FLDMASK_POS                     11
#define SDP_SPLIT_FIFO_RST_DP_ENCODER0_P1_FLDMASK_LEN                     1

#define VIDEO_M_CODE_MULT_DIV_SEL_DP_ENCODER0_P1_FLDMASK                  0x7000
#define VIDEO_M_CODE_MULT_DIV_SEL_DP_ENCODER0_P1_FLDMASK_POS              12
#define VIDEO_M_CODE_MULT_DIV_SEL_DP_ENCODER0_P1_FLDMASK_LEN              3

#define SDP_AUDIO_ONE_SAMPLE_MODE_DP_ENCODER0_P1_FLDMASK                  0x8000
#define SDP_AUDIO_ONE_SAMPLE_MODE_DP_ENCODER0_P1_FLDMASK_POS              15
#define SDP_AUDIO_ONE_SAMPLE_MODE_DP_ENCODER0_P1_FLDMASK_LEN              1

#define REG_3A10_DP_ENCODER0_P1 (0x3A10)
#define HTOTAL_SW_DP_ENCODER0_P1_FLDMASK                                  0xffff
#define HTOTAL_SW_DP_ENCODER0_P1_FLDMASK_POS                              0
#define HTOTAL_SW_DP_ENCODER0_P1_FLDMASK_LEN                              16

#define REG_3A14_DP_ENCODER0_P1 (0x3A14)
#define VTOTAL_SW_DP_ENCODER0_P1_FLDMASK                                  0xffff
#define VTOTAL_SW_DP_ENCODER0_P1_FLDMASK_POS                              0
#define VTOTAL_SW_DP_ENCODER0_P1_FLDMASK_LEN                              16

#define REG_3A18_DP_ENCODER0_P1 (0x3A18)
#define HSTART_SW_DP_ENCODER0_P1_FLDMASK                                  0xffff
#define HSTART_SW_DP_ENCODER0_P1_FLDMASK_POS                              0
#define HSTART_SW_DP_ENCODER0_P1_FLDMASK_LEN                              16

#define REG_3A1C_DP_ENCODER0_P1 (0x3A1C)
#define VSTART_SW_DP_ENCODER0_P1_FLDMASK                                  0xffff
#define VSTART_SW_DP_ENCODER0_P1_FLDMASK_POS                              0
#define VSTART_SW_DP_ENCODER0_P1_FLDMASK_LEN                              16

#define REG_3A20_DP_ENCODER0_P1 (0x3A20)
#define HWIDTH_SW_DP_ENCODER0_P1_FLDMASK                                  0xffff
#define HWIDTH_SW_DP_ENCODER0_P1_FLDMASK_POS                              0
#define HWIDTH_SW_DP_ENCODER0_P1_FLDMASK_LEN                              16

#define REG_3A24_DP_ENCODER0_P1 (0x3A24)
#define VHEIGHT_SW_DP_ENCODER0_P1_FLDMASK                                 0xffff
#define VHEIGHT_SW_DP_ENCODER0_P1_FLDMASK_POS                             0
#define VHEIGHT_SW_DP_ENCODER0_P1_FLDMASK_LEN                             16

#define REG_3A28_DP_ENCODER0_P1 (0x3A28)
#define HSW_SW_DP_ENCODER0_P1_FLDMASK                                     0x7fff
#define HSW_SW_DP_ENCODER0_P1_FLDMASK_POS                                 0
#define HSW_SW_DP_ENCODER0_P1_FLDMASK_LEN                                 15

#define HSP_SW_DP_ENCODER0_P1_FLDMASK                                     0x8000
#define HSP_SW_DP_ENCODER0_P1_FLDMASK_POS                                 15
#define HSP_SW_DP_ENCODER0_P1_FLDMASK_LEN                                 1

#define REG_3A2C_DP_ENCODER0_P1 (0x3A2C)
#define VSW_SW_DP_ENCODER0_P1_FLDMASK                                     0x7fff
#define VSW_SW_DP_ENCODER0_P1_FLDMASK_POS                                 0
#define VSW_SW_DP_ENCODER0_P1_FLDMASK_LEN                                 15

#define VSP_SW_DP_ENCODER0_P1_FLDMASK                                     0x8000
#define VSP_SW_DP_ENCODER0_P1_FLDMASK_POS                                 15
#define VSP_SW_DP_ENCODER0_P1_FLDMASK_LEN                                 1

#define REG_3A30_DP_ENCODER0_P1 (0x3A30)
#define HTOTAL_SEL_DP_ENCODER0_P1_FLDMASK                                 0x1
#define HTOTAL_SEL_DP_ENCODER0_P1_FLDMASK_POS                             0
#define HTOTAL_SEL_DP_ENCODER0_P1_FLDMASK_LEN                             1

#define VTOTAL_SEL_DP_ENCODER0_P1_FLDMASK                                 0x2
#define VTOTAL_SEL_DP_ENCODER0_P1_FLDMASK_POS                             1
#define VTOTAL_SEL_DP_ENCODER0_P1_FLDMASK_LEN                             1

#define HSTART_SEL_DP_ENCODER0_P1_FLDMASK                                 0x4
#define HSTART_SEL_DP_ENCODER0_P1_FLDMASK_POS                             2
#define HSTART_SEL_DP_ENCODER0_P1_FLDMASK_LEN                             1

#define VSTART_SEL_DP_ENCODER0_P1_FLDMASK                                 0x8
#define VSTART_SEL_DP_ENCODER0_P1_FLDMASK_POS                             3
#define VSTART_SEL_DP_ENCODER0_P1_FLDMASK_LEN                             1

#define HWIDTH_SEL_DP_ENCODER0_P1_FLDMASK                                 0x10
#define HWIDTH_SEL_DP_ENCODER0_P1_FLDMASK_POS                             4
#define HWIDTH_SEL_DP_ENCODER0_P1_FLDMASK_LEN                             1

#define VHEIGHT_SEL_DP_ENCODER0_P1_FLDMASK                                0x20
#define VHEIGHT_SEL_DP_ENCODER0_P1_FLDMASK_POS                            5
#define VHEIGHT_SEL_DP_ENCODER0_P1_FLDMASK_LEN                            1

#define HSP_SEL_DP_ENCODER0_P1_FLDMASK                                    0x40
#define HSP_SEL_DP_ENCODER0_P1_FLDMASK_POS                                6
#define HSP_SEL_DP_ENCODER0_P1_FLDMASK_LEN                                1

#define HSW_SEL_DP_ENCODER0_P1_FLDMASK                                    0x80
#define HSW_SEL_DP_ENCODER0_P1_FLDMASK_POS                                7
#define HSW_SEL_DP_ENCODER0_P1_FLDMASK_LEN                                1

#define VSP_SEL_DP_ENCODER0_P1_FLDMASK                                    0x100
#define VSP_SEL_DP_ENCODER0_P1_FLDMASK_POS                                8
#define VSP_SEL_DP_ENCODER0_P1_FLDMASK_LEN                                1

#define VSW_SEL_DP_ENCODER0_P1_FLDMASK                                    0x200
#define VSW_SEL_DP_ENCODER0_P1_FLDMASK_POS                                9
#define VSW_SEL_DP_ENCODER0_P1_FLDMASK_LEN                                1

#define TX_VBID_SW_EN_DP_ENCODER0_P1_FLDMASK                              0x400
#define TX_VBID_SW_EN_DP_ENCODER0_P1_FLDMASK_POS                          10
#define TX_VBID_SW_EN_DP_ENCODER0_P1_FLDMASK_LEN                          1

#define VBID_AUDIO_MUTE_FLAG_SW_DP_ENCODER0_P1_FLDMASK                    0x800
#define VBID_AUDIO_MUTE_FLAG_SW_DP_ENCODER0_P1_FLDMASK_POS                11
#define VBID_AUDIO_MUTE_FLAG_SW_DP_ENCODER0_P1_FLDMASK_LEN                1

#define VBID_AUDIO_MUTE_FLAG_SEL_DP_ENCODER0_P1_FLDMASK                   0x1000
#define VBID_AUDIO_MUTE_FLAG_SEL_DP_ENCODER0_P1_FLDMASK_POS               12
#define VBID_AUDIO_MUTE_FLAG_SEL_DP_ENCODER0_P1_FLDMASK_LEN               1

#define VBID_INTERLACE_FLAG_SW_DP_ENCODER0_P1_FLDMASK                     0x2000
#define VBID_INTERLACE_FLAG_SW_DP_ENCODER0_P1_FLDMASK_POS                 13
#define VBID_INTERLACE_FLAG_SW_DP_ENCODER0_P1_FLDMASK_LEN                 1

#define VBID_INTERLACE_FLAG_SEL_DP_ENCODER0_P1_FLDMASK                    0x4000
#define VBID_INTERLACE_FLAG_SEL_DP_ENCODER0_P1_FLDMASK_POS                14
#define VBID_INTERLACE_FLAG_SEL_DP_ENCODER0_P1_FLDMASK_LEN                1

#define MIXER_SDP_EN_DP_ENCODER0_P1_FLDMASK                               0x8000
#define MIXER_SDP_EN_DP_ENCODER0_P1_FLDMASK_POS                           15
#define MIXER_SDP_EN_DP_ENCODER0_P1_FLDMASK_LEN                           1

#define REG_3A34_DP_ENCODER0_P1 (0x3A34)
#define MISC0_DATA_DP_ENCODER0_P1_FLDMASK                                 0xff
#define MISC0_DATA_DP_ENCODER0_P1_FLDMASK_POS                             0
#define MISC0_DATA_DP_ENCODER0_P1_FLDMASK_LEN                             8

#define MISC1_DATA_DP_ENCODER0_P1_FLDMASK                                 0xff00
#define MISC1_DATA_DP_ENCODER0_P1_FLDMASK_POS                             8
#define MISC1_DATA_DP_ENCODER0_P1_FLDMASK_LEN                             8

#define REG_3A38_DP_ENCODER0_P1 (0x3A38)
#define TX_VBID_SW_DP_ENCODER0_P1_FLDMASK                                 0xff
#define TX_VBID_SW_DP_ENCODER0_P1_FLDMASK_POS                             0
#define TX_VBID_SW_DP_ENCODER0_P1_FLDMASK_LEN                             8

#define VIDEO_DATA_SWAP_DP_ENCODER0_P1_FLDMASK                            0x700
#define VIDEO_DATA_SWAP_DP_ENCODER0_P1_FLDMASK_POS                        8
#define VIDEO_DATA_SWAP_DP_ENCODER0_P1_FLDMASK_LEN                        3

#define VIDEO_SOURCE_SEL_DP_ENCODER0_P1_FLDMASK                           0x800
#define VIDEO_SOURCE_SEL_DP_ENCODER0_P1_FLDMASK_POS                       11
#define VIDEO_SOURCE_SEL_DP_ENCODER0_P1_FLDMASK_LEN                       1

#define FIELD_VBID_SW_EN_DP_ENCODER0_P1_FLDMASK                           0x1000
#define FIELD_VBID_SW_EN_DP_ENCODER0_P1_FLDMASK_POS                       12
#define FIELD_VBID_SW_EN_DP_ENCODER0_P1_FLDMASK_LEN                       1

#define FIELD_SW_DP_ENCODER0_P1_FLDMASK                                   0x2000
#define FIELD_SW_DP_ENCODER0_P1_FLDMASK_POS                               13
#define FIELD_SW_DP_ENCODER0_P1_FLDMASK_LEN                               1

//#define 3D_EN_SW_DP_ENCODER0_P1_FLDMASK                                   0x4000
//#define 3D_EN_SW_DP_ENCODER0_P1_FLDMASK_POS                               14
//#define 3D_EN_SW_DP_ENCODER0_P1_FLDMASK_LEN                               1

//#define 3D_LR_HW_SWAP_DP_ENCODER0_P1_FLDMASK                              0x8000
//#define 3D_LR_HW_SWAP_DP_ENCODER0_P1_FLDMASK_POS                          15
//#define 3D_LR_HW_SWAP_DP_ENCODER0_P1_FLDMASK_LEN                          1

#define REG_3A3C_DP_ENCODER0_P1 (0x3A3C)
#define SRAM_START_READ_THRD_DP_ENCODER0_P1_FLDMASK                       0x3f
#define SRAM_START_READ_THRD_DP_ENCODER0_P1_FLDMASK_POS                   0
#define SRAM_START_READ_THRD_DP_ENCODER0_P1_FLDMASK_LEN                   6

#define VIDEO_COLOR_DEPTH_DP_ENCODER0_P1_FLDMASK                          0x700
#define VIDEO_COLOR_DEPTH_DP_ENCODER0_P1_FLDMASK_POS                      8
#define VIDEO_COLOR_DEPTH_DP_ENCODER0_P1_FLDMASK_LEN                      3

#define PIXEL_ENCODE_FORMAT_DP_ENCODER0_P1_FLDMASK                        0x7000
#define PIXEL_ENCODE_FORMAT_DP_ENCODER0_P1_FLDMASK_POS                    12
#define PIXEL_ENCODE_FORMAT_DP_ENCODER0_P1_FLDMASK_LEN                    3

#define VIDEO_MN_GEN_EN_DP_ENCODER0_P1_FLDMASK                            0x8000
#define VIDEO_MN_GEN_EN_DP_ENCODER0_P1_FLDMASK_POS                        15
#define VIDEO_MN_GEN_EN_DP_ENCODER0_P1_FLDMASK_LEN                        1

#define REG_3A40_DP_ENCODER0_P1 (0x3A40)
#define SDP_DOWN_CNT_INIT_DP_ENCODER0_P1_FLDMASK                          0xfff
#define SDP_DOWN_CNT_INIT_DP_ENCODER0_P1_FLDMASK_POS                      0
#define SDP_DOWN_CNT_INIT_DP_ENCODER0_P1_FLDMASK_LEN                      12

#define AUDIO_32CH_EN_DP_ENCODER0_P1_FLDMASK                              0x1000
#define AUDIO_32CH_EN_DP_ENCODER0_P1_FLDMASK_POS                          12
#define AUDIO_32CH_EN_DP_ENCODER0_P1_FLDMASK_LEN                          1

#define AUDIO_32CH_SEL_DP_ENCODER0_P1_FLDMASK                             0x2000
#define AUDIO_32CH_SEL_DP_ENCODER0_P1_FLDMASK_POS                         13
#define AUDIO_32CH_SEL_DP_ENCODER0_P1_FLDMASK_LEN                         1

#define AUDIO_16CH_EN_DP_ENCODER0_P1_FLDMASK                              0x4000
#define AUDIO_16CH_EN_DP_ENCODER0_P1_FLDMASK_POS                          14
#define AUDIO_16CH_EN_DP_ENCODER0_P1_FLDMASK_LEN                          1

#define AUDIO_16CH_SEL_DP_ENCODER0_P1_FLDMASK                             0x8000
#define AUDIO_16CH_SEL_DP_ENCODER0_P1_FLDMASK_POS                         15
#define AUDIO_16CH_SEL_DP_ENCODER0_P1_FLDMASK_LEN                         1

#define REG_3A44_DP_ENCODER0_P1 (0x3A44)
#define VIDEO_N_CODE_0_DP_ENCODER0_P1_FLDMASK                             0xffff
#define VIDEO_N_CODE_0_DP_ENCODER0_P1_FLDMASK_POS                         0
#define VIDEO_N_CODE_0_DP_ENCODER0_P1_FLDMASK_LEN                         16

#define REG_3A48_DP_ENCODER0_P1 (0x3A48)
#define VIDEO_N_CODE_1_DP_ENCODER0_P1_FLDMASK                             0xff
#define VIDEO_N_CODE_1_DP_ENCODER0_P1_FLDMASK_POS                         0
#define VIDEO_N_CODE_1_DP_ENCODER0_P1_FLDMASK_LEN                         8

#define REG_3A4C_DP_ENCODER0_P1 (0x3A4C)
#define VIDEO_SRAM_MODE_DP_ENCODER0_P1_FLDMASK                            0x3
#define VIDEO_SRAM_MODE_DP_ENCODER0_P1_FLDMASK_POS                        0
#define VIDEO_SRAM_MODE_DP_ENCODER0_P1_FLDMASK_LEN                        2

#define VBID_VIDEO_MUTE_DP_ENCODER0_P1_FLDMASK                            0x4
#define VBID_VIDEO_MUTE_DP_ENCODER0_P1_FLDMASK_POS                        2
#define VBID_VIDEO_MUTE_DP_ENCODER0_P1_FLDMASK_LEN                        1

#define VBID_VIDEO_MUTE_IDLE_PATTERN_SYNC_EN_DP_ENCODER0_P1_FLDMASK       0x8
#define VBID_VIDEO_MUTE_IDLE_PATTERN_SYNC_EN_DP_ENCODER0_P1_FLDMASK_POS   3
#define VBID_VIDEO_MUTE_IDLE_PATTERN_SYNC_EN_DP_ENCODER0_P1_FLDMASK_LEN   1

#define HDCP_SYNC_SEL_DP_ENCODER0_P1_FLDMASK                              0x10
#define HDCP_SYNC_SEL_DP_ENCODER0_P1_FLDMASK_POS                          4
#define HDCP_SYNC_SEL_DP_ENCODER0_P1_FLDMASK_LEN                          1

#define HDCP_SYNC_SW_DP_ENCODER0_P1_FLDMASK                               0x20
#define HDCP_SYNC_SW_DP_ENCODER0_P1_FLDMASK_POS                           5
#define HDCP_SYNC_SW_DP_ENCODER0_P1_FLDMASK_LEN                           1

#define IDLE_PATTERN_MN_FORCE_DP_ENCODER0_P1_FLDMASK                      0x40
#define IDLE_PATTERN_MN_FORCE_DP_ENCODER0_P1_FLDMASK_POS                  6
#define IDLE_PATTERN_MN_FORCE_DP_ENCODER0_P1_FLDMASK_LEN                  1

#define SDP_DOWN_CNT_NEW_MODE_DP_ENCODER0_P1_FLDMASK                      0x80
#define SDP_DOWN_CNT_NEW_MODE_DP_ENCODER0_P1_FLDMASK_POS                  7
#define SDP_DOWN_CNT_NEW_MODE_DP_ENCODER0_P1_FLDMASK_LEN                  1

#define SDP_VSYNC_RISING_MASK_DP_ENCODER0_P1_FLDMASK                      0x100
#define SDP_VSYNC_RISING_MASK_DP_ENCODER0_P1_FLDMASK_POS                  8
#define SDP_VSYNC_RISING_MASK_DP_ENCODER0_P1_FLDMASK_LEN                  1

#define VIDEO_DATA_VALID_THRD_DP_ENCODER0_P1_FLDMASK                      0xf000
#define VIDEO_DATA_VALID_THRD_DP_ENCODER0_P1_FLDMASK_POS                  12
#define VIDEO_DATA_VALID_THRD_DP_ENCODER0_P1_FLDMASK_LEN                  4

#define REG_3A50_DP_ENCODER0_P1 (0x3A50)
#define VIDEO_N_CODE_MN_GEN_0_DP_ENCODER0_P1_FLDMASK                      0xffff
#define VIDEO_N_CODE_MN_GEN_0_DP_ENCODER0_P1_FLDMASK_POS                  0
#define VIDEO_N_CODE_MN_GEN_0_DP_ENCODER0_P1_FLDMASK_LEN                  16

#define REG_3A54_DP_ENCODER0_P1 (0x3A54)
#define VIDEO_N_CODE_MN_GEN_1_DP_ENCODER0_P1_FLDMASK                      0xff
#define VIDEO_N_CODE_MN_GEN_1_DP_ENCODER0_P1_FLDMASK_POS                  0
#define VIDEO_N_CODE_MN_GEN_1_DP_ENCODER0_P1_FLDMASK_LEN                  8

#define REG_3A58_DP_ENCODER0_P1 (0x3A58)
#define AUDIO_N_CODE_MN_GEN_0_DP_ENCODER0_P1_FLDMASK                      0xffff
#define AUDIO_N_CODE_MN_GEN_0_DP_ENCODER0_P1_FLDMASK_POS                  0
#define AUDIO_N_CODE_MN_GEN_0_DP_ENCODER0_P1_FLDMASK_LEN                  16

#define REG_3A5C_DP_ENCODER0_P1 (0x3A5C)
#define AUDIO_N_CODE_MN_GEN_1_DP_ENCODER0_P1_FLDMASK                      0xff
#define AUDIO_N_CODE_MN_GEN_1_DP_ENCODER0_P1_FLDMASK_POS                  0
#define AUDIO_N_CODE_MN_GEN_1_DP_ENCODER0_P1_FLDMASK_LEN                  8

#define REG_3A60_DP_ENCODER0_P1 (0x3A60)
#define NUM_INTERLACE_FRAME_DP_ENCODER0_P1_FLDMASK                        0x7
#define NUM_INTERLACE_FRAME_DP_ENCODER0_P1_FLDMASK_POS                    0
#define NUM_INTERLACE_FRAME_DP_ENCODER0_P1_FLDMASK_LEN                    3

#define INTERLACE_DET_EVEN_EN_DP_ENCODER0_P1_FLDMASK                      0x8
#define INTERLACE_DET_EVEN_EN_DP_ENCODER0_P1_FLDMASK_POS                  3
#define INTERLACE_DET_EVEN_EN_DP_ENCODER0_P1_FLDMASK_LEN                  1

#define FIELD_DETECT_EN_DP_ENCODER0_P1_FLDMASK                            0x10
#define FIELD_DETECT_EN_DP_ENCODER0_P1_FLDMASK_POS                        4
#define FIELD_DETECT_EN_DP_ENCODER0_P1_FLDMASK_LEN                        1

#define FIELD_DETECT_UPDATE_THRD_DP_ENCODER0_P1_FLDMASK                   0xff00
#define FIELD_DETECT_UPDATE_THRD_DP_ENCODER0_P1_FLDMASK_POS               8
#define FIELD_DETECT_UPDATE_THRD_DP_ENCODER0_P1_FLDMASK_LEN               8

#define REG_3A64_DP_ENCODER0_P1 (0x3A64)
#define HDE_NUM_LAST_DP_ENCODER0_P1_FLDMASK                               0xffff
#define HDE_NUM_LAST_DP_ENCODER0_P1_FLDMASK_POS                           0
#define HDE_NUM_LAST_DP_ENCODER0_P1_FLDMASK_LEN                           16

#define REG_3A68_DP_ENCODER0_P1 (0x3A68)
#define LANE_NUM_TU_DP_ENCODER0_P1_FLDMASK                                0x3
#define LANE_NUM_TU_DP_ENCODER0_P1_FLDMASK_POS                            0
#define LANE_NUM_TU_DP_ENCODER0_P1_FLDMASK_LEN                            2

#define DSC_CHUNK_DUMMY_NUM_THRD_OV_EN_DP_ENCODER0_P1_FLDMASK             0x4
#define DSC_CHUNK_DUMMY_NUM_THRD_OV_EN_DP_ENCODER0_P1_FLDMASK_POS         2
#define DSC_CHUNK_DUMMY_NUM_THRD_OV_EN_DP_ENCODER0_P1_FLDMASK_LEN         1

#define DSC_CHUNK_NUM_THRD_OV_EN_DP_ENCODER0_P1_FLDMASK                   0x8
#define DSC_CHUNK_NUM_THRD_OV_EN_DP_ENCODER0_P1_FLDMASK_POS               3
#define DSC_CHUNK_NUM_THRD_OV_EN_DP_ENCODER0_P1_FLDMASK_LEN               1

#define DSC_MODE_SEL_DP_ENCODER0_P1_FLDMASK                               0x10
#define DSC_MODE_SEL_DP_ENCODER0_P1_FLDMASK_POS                           4
#define DSC_MODE_SEL_DP_ENCODER0_P1_FLDMASK_LEN                           1

#define REG_3A6C_DP_ENCODER0_P1 (0x3A6C)
#define DSC_CHUNK_DUMMY_NUM_THRD_OV_DP_ENCODER0_P1_FLDMASK                0xffff
#define DSC_CHUNK_DUMMY_NUM_THRD_OV_DP_ENCODER0_P1_FLDMASK_POS            0
#define DSC_CHUNK_DUMMY_NUM_THRD_OV_DP_ENCODER0_P1_FLDMASK_LEN            16

#define REG_3A70_DP_ENCODER0_P1 (0x3A70)
#define DSC_CHUNK_NUM_THRD_OV_DP_ENCODER0_P1_FLDMASK                      0xffff
#define DSC_CHUNK_NUM_THRD_OV_DP_ENCODER0_P1_FLDMASK_POS                  0
#define DSC_CHUNK_NUM_THRD_OV_DP_ENCODER0_P1_FLDMASK_LEN                  16

#define REG_3A74_DP_ENCODER0_P1 (0x3A74)
#define DSC_CHUNK_DUMMY_NUM_THRD_DP_ENCODER0_P1_FLDMASK                   0xffff
#define DSC_CHUNK_DUMMY_NUM_THRD_DP_ENCODER0_P1_FLDMASK_POS               0
#define DSC_CHUNK_DUMMY_NUM_THRD_DP_ENCODER0_P1_FLDMASK_LEN               16

#define REG_3A78_DP_ENCODER0_P1 (0x3A78)
#define DSC_CHUNK_NUM_THRD_DP_ENCODER0_P1_FLDMASK                         0xffff
#define DSC_CHUNK_NUM_THRD_DP_ENCODER0_P1_FLDMASK_POS                     0
#define DSC_CHUNK_NUM_THRD_DP_ENCODER0_P1_FLDMASK_LEN                     16

#define REG_3A7C_DP_ENCODER0_P1 (0x3A7C)
#define HBLANK_SPACE_FOR_SDP_HW_EN_DP_ENCODER0_P1_FLDMASK                 0x1
#define HBLANK_SPACE_FOR_SDP_HW_EN_DP_ENCODER0_P1_FLDMASK_POS             0
#define HBLANK_SPACE_FOR_SDP_HW_EN_DP_ENCODER0_P1_FLDMASK_LEN             1

#define HBLANK_SPACE_FOR_SDP_READ_SEL_DP_ENCODER0_P1_FLDMASK              0x6
#define HBLANK_SPACE_FOR_SDP_READ_SEL_DP_ENCODER0_P1_FLDMASK_POS          1
#define HBLANK_SPACE_FOR_SDP_READ_SEL_DP_ENCODER0_P1_FLDMASK_LEN          2

#define HBLANK_SPACE_FOR_SDP_TOL_TIME_DP_ENCODER0_P1_FLDMASK              0xf0
#define HBLANK_SPACE_FOR_SDP_TOL_TIME_DP_ENCODER0_P1_FLDMASK_POS          4
#define HBLANK_SPACE_FOR_SDP_TOL_TIME_DP_ENCODER0_P1_FLDMASK_LEN          4

#define REG_3A80_DP_ENCODER0_P1 (0x3A80)
#define HBLANK_SPACE_FOR_SDP_TOL_CYCLE_DP_ENCODER0_P1_FLDMASK             0xff
#define HBLANK_SPACE_FOR_SDP_TOL_CYCLE_DP_ENCODER0_P1_FLDMASK_POS         0
#define HBLANK_SPACE_FOR_SDP_TOL_CYCLE_DP_ENCODER0_P1_FLDMASK_LEN         8

#define HBLANK_SPACE_FOR_SDP_JILTER_DP_ENCODER0_P1_FLDMASK                0xff00
#define HBLANK_SPACE_FOR_SDP_JILTER_DP_ENCODER0_P1_FLDMASK_POS            8
#define HBLANK_SPACE_FOR_SDP_JILTER_DP_ENCODER0_P1_FLDMASK_LEN            8

#define REG_3A84_DP_ENCODER0_P1 (0x3A84)
#define HBLANK_SPACE_FOR_SDP_DP_ENCODER0_P1_FLDMASK                       0xffff
#define HBLANK_SPACE_FOR_SDP_DP_ENCODER0_P1_FLDMASK_POS                   0
#define HBLANK_SPACE_FOR_SDP_DP_ENCODER0_P1_FLDMASK_LEN                   16

#define REG_3A88_DP_ENCODER0_P1 (0x3A88)
#define AUDIO_DETECT_EN_DP_ENCODER0_P1_FLDMASK                            0x20
#define AUDIO_DETECT_EN_DP_ENCODER0_P1_FLDMASK_POS                        5
#define AUDIO_DETECT_EN_DP_ENCODER0_P1_FLDMASK_LEN                        1

#define AU_EN_DP_ENCODER0_P1_FLDMASK                                      0x40
#define AU_EN_DP_ENCODER0_P1_FLDMASK_POS                                  6
#define AU_EN_DP_ENCODER0_P1_FLDMASK_LEN                                  1

#define AUDIO_8CH_EN_DP_ENCODER0_P1_FLDMASK                               0x80
#define AUDIO_8CH_EN_DP_ENCODER0_P1_FLDMASK_POS                           7
#define AUDIO_8CH_EN_DP_ENCODER0_P1_FLDMASK_LEN                           1

#define AUDIO_8CH_SEL_DP_ENCODER0_P1_FLDMASK                              0x100
#define AUDIO_8CH_SEL_DP_ENCODER0_P1_FLDMASK_POS                          8
#define AUDIO_8CH_SEL_DP_ENCODER0_P1_FLDMASK_LEN                          1

#define AU_GEN_EN_DP_ENCODER0_P1_FLDMASK                                  0x200
#define AU_GEN_EN_DP_ENCODER0_P1_FLDMASK_POS                              9
#define AU_GEN_EN_DP_ENCODER0_P1_FLDMASK_LEN                              1

#define AUDIO_MN_GEN_EN_DP_ENCODER0_P1_FLDMASK                            0x1000
#define AUDIO_MN_GEN_EN_DP_ENCODER0_P1_FLDMASK_POS                        12
#define AUDIO_MN_GEN_EN_DP_ENCODER0_P1_FLDMASK_LEN                        1

#define DIS_ASP_DP_ENCODER0_P1_FLDMASK                                    0x2000
#define DIS_ASP_DP_ENCODER0_P1_FLDMASK_POS                                13
#define DIS_ASP_DP_ENCODER0_P1_FLDMASK_LEN                                1

#define AUDIO_2CH_EN_DP_ENCODER0_P1_FLDMASK                               0x4000
#define AUDIO_2CH_EN_DP_ENCODER0_P1_FLDMASK_POS                           14
#define AUDIO_2CH_EN_DP_ENCODER0_P1_FLDMASK_LEN                           1

#define AUDIO_2CH_SEL_DP_ENCODER0_P1_FLDMASK                              0x8000
#define AUDIO_2CH_SEL_DP_ENCODER0_P1_FLDMASK_POS                          15
#define AUDIO_2CH_SEL_DP_ENCODER0_P1_FLDMASK_LEN                          1

#define REG_3A8C_DP_ENCODER0_P1 (0x3A8C)
#define CH_STATUS_0_DP_ENCODER0_P1_FLDMASK                                0xffff
#define CH_STATUS_0_DP_ENCODER0_P1_FLDMASK_POS                            0
#define CH_STATUS_0_DP_ENCODER0_P1_FLDMASK_LEN                            16

#define REG_3A90_DP_ENCODER0_P1 (0x3A90)
#define CH_STATUS_1_DP_ENCODER0_P1_FLDMASK                                0xffff
#define CH_STATUS_1_DP_ENCODER0_P1_FLDMASK_POS                            0
#define CH_STATUS_1_DP_ENCODER0_P1_FLDMASK_LEN                            16

#define REG_3A94_DP_ENCODER0_P1 (0x3A94)
#define CH_STATUS_2_DP_ENCODER0_P1_FLDMASK                                0xff
#define CH_STATUS_2_DP_ENCODER0_P1_FLDMASK_POS                            0
#define CH_STATUS_2_DP_ENCODER0_P1_FLDMASK_LEN                            8

#define REG_3A98_DP_ENCODER0_P1 (0x3A98)
#define USER_DATA_0_DP_ENCODER0_P1_FLDMASK                                0xffff
#define USER_DATA_0_DP_ENCODER0_P1_FLDMASK_POS                            0
#define USER_DATA_0_DP_ENCODER0_P1_FLDMASK_LEN                            16

#define REG_3A9C_DP_ENCODER0_P1 (0x3A9C)
#define USER_DATA_1_DP_ENCODER0_P1_FLDMASK                                0xffff
#define USER_DATA_1_DP_ENCODER0_P1_FLDMASK_POS                            0
#define USER_DATA_1_DP_ENCODER0_P1_FLDMASK_LEN                            16

#define REG_3AA0_DP_ENCODER0_P1 (0x3AA0)
#define USER_DATA_2_DP_ENCODER0_P1_FLDMASK                                0xff
#define USER_DATA_2_DP_ENCODER0_P1_FLDMASK_POS                            0
#define USER_DATA_2_DP_ENCODER0_P1_FLDMASK_LEN                            8

#define VSC_EXT_VESA_CFG_DP_ENCODER0_P1_FLDMASK                           0xf00
#define VSC_EXT_VESA_CFG_DP_ENCODER0_P1_FLDMASK_POS                       8
#define VSC_EXT_VESA_CFG_DP_ENCODER0_P1_FLDMASK_LEN                       4

#define VSC_EXT_CEA_CFG_DP_ENCODER0_P1_FLDMASK                            0xf000
#define VSC_EXT_CEA_CFG_DP_ENCODER0_P1_FLDMASK_POS                        12
#define VSC_EXT_CEA_CFG_DP_ENCODER0_P1_FLDMASK_LEN                        4

#define REG_3AA4_DP_ENCODER0_P1 (0x3AA4)
#define AU_TS_CFG_DP_ENCODER0_P1_FLDMASK                                  0xff
#define AU_TS_CFG_DP_ENCODER0_P1_FLDMASK_POS                              0
#define AU_TS_CFG_DP_ENCODER0_P1_FLDMASK_LEN                              8

#define AVI_CFG_DP_ENCODER0_P1_FLDMASK                                    0xff00
#define AVI_CFG_DP_ENCODER0_P1_FLDMASK_POS                                8
#define AVI_CFG_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define REG_3AA8_DP_ENCODER0_P1 (0x3AA8)
#define AUI_CFG_DP_ENCODER0_P1_FLDMASK                                    0xff
#define AUI_CFG_DP_ENCODER0_P1_FLDMASK_POS                                0
#define AUI_CFG_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define SPD_CFG_DP_ENCODER0_P1_FLDMASK                                    0xff00
#define SPD_CFG_DP_ENCODER0_P1_FLDMASK_POS                                8
#define SPD_CFG_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define REG_3AAC_DP_ENCODER0_P1 (0x3AAC)
#define MPEG_CFG_DP_ENCODER0_P1_FLDMASK                                   0xff
#define MPEG_CFG_DP_ENCODER0_P1_FLDMASK_POS                               0
#define MPEG_CFG_DP_ENCODER0_P1_FLDMASK_LEN                               8

#define NTSC_CFG_DP_ENCODER0_P1_FLDMASK                                   0xff00
#define NTSC_CFG_DP_ENCODER0_P1_FLDMASK_POS                               8
#define NTSC_CFG_DP_ENCODER0_P1_FLDMASK_LEN                               8

#define REG_3AB0_DP_ENCODER0_P1 (0x3AB0)
#define VSP_CFG_DP_ENCODER0_P1_FLDMASK                                    0xff
#define VSP_CFG_DP_ENCODER0_P1_FLDMASK_POS                                0
#define VSP_CFG_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define EXT_CFG_DP_ENCODER0_P1_FLDMASK                                    0xff00
#define EXT_CFG_DP_ENCODER0_P1_FLDMASK_POS                                8
#define EXT_CFG_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define REG_3AB4_DP_ENCODER0_P1 (0x3AB4)
#define ACM_CFG_DP_ENCODER0_P1_FLDMASK                                    0xff
#define ACM_CFG_DP_ENCODER0_P1_FLDMASK_POS                                0
#define ACM_CFG_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define ISRC_CFG_DP_ENCODER0_P1_FLDMASK                                   0xff00
#define ISRC_CFG_DP_ENCODER0_P1_FLDMASK_POS                               8
#define ISRC_CFG_DP_ENCODER0_P1_FLDMASK_LEN                               8

#define REG_3AB8_DP_ENCODER0_P1 (0x3AB8)
#define VSC_CFG_DP_ENCODER0_P1_FLDMASK                                    0xff
#define VSC_CFG_DP_ENCODER0_P1_FLDMASK_POS                                0
#define VSC_CFG_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define MSA_CFG_DP_ENCODER0_P1_FLDMASK                                    0xff00
#define MSA_CFG_DP_ENCODER0_P1_FLDMASK_POS                                8
#define MSA_CFG_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define REG_3ABC_DP_ENCODER0_P1 (0x3ABC)
#define ISRC_CONT_DP_ENCODER0_P1_FLDMASK                                  0x1
#define ISRC_CONT_DP_ENCODER0_P1_FLDMASK_POS                              0
#define ISRC_CONT_DP_ENCODER0_P1_FLDMASK_LEN                              1

#define MSA_BY_SDP_DP_ENCODER0_P1_FLDMASK                                 0x2
#define MSA_BY_SDP_DP_ENCODER0_P1_FLDMASK_POS                             1
#define MSA_BY_SDP_DP_ENCODER0_P1_FLDMASK_LEN                             1

#define SDP_EN_DP_ENCODER0_P1_FLDMASK                                     0x4
#define SDP_EN_DP_ENCODER0_P1_FLDMASK_POS                                 2
#define SDP_EN_DP_ENCODER0_P1_FLDMASK_LEN                                 1

#define NIBBLE_INTERLEAVER_EN_DP_ENCODER0_P1_FLDMASK                      0x8
#define NIBBLE_INTERLEAVER_EN_DP_ENCODER0_P1_FLDMASK_POS                  3
#define NIBBLE_INTERLEAVER_EN_DP_ENCODER0_P1_FLDMASK_LEN                  1

#define ECC_EN_DP_ENCODER0_P1_FLDMASK                                     0x10
#define ECC_EN_DP_ENCODER0_P1_FLDMASK_POS                                 4
#define ECC_EN_DP_ENCODER0_P1_FLDMASK_LEN                                 1

#define ASP_MIN_PL_SIZE_DP_ENCODER0_P1_FLDMASK                            0x60
#define ASP_MIN_PL_SIZE_DP_ENCODER0_P1_FLDMASK_POS                        5
#define ASP_MIN_PL_SIZE_DP_ENCODER0_P1_FLDMASK_LEN                        2

#define AUDIO_M_CODE_MULT_DIV_SEL_DP_ENCODER0_P1_FLDMASK                  0x700
#define AUDIO_M_CODE_MULT_DIV_SEL_DP_ENCODER0_P1_FLDMASK_POS              8
#define AUDIO_M_CODE_MULT_DIV_SEL_DP_ENCODER0_P1_FLDMASK_LEN              3

#define AUDIO_M_CODE_SEL_DP_ENCODER0_P1_FLDMASK                           0x4000
#define AUDIO_M_CODE_SEL_DP_ENCODER0_P1_FLDMASK_POS                       14
#define AUDIO_M_CODE_SEL_DP_ENCODER0_P1_FLDMASK_LEN                       1

#define ASP_HB23_SEL_DP_ENCODER0_P1_FLDMASK                               0x8000
#define ASP_HB23_SEL_DP_ENCODER0_P1_FLDMASK_POS                           15
#define ASP_HB23_SEL_DP_ENCODER0_P1_FLDMASK_LEN                           1

#define REG_3AC0_DP_ENCODER0_P1 (0x3AC0)
#define AU_TS_HB0_DP_ENCODER0_P1_FLDMASK                                  0xff
#define AU_TS_HB0_DP_ENCODER0_P1_FLDMASK_POS                              0
#define AU_TS_HB0_DP_ENCODER0_P1_FLDMASK_LEN                              8

#define AU_TS_HB1_DP_ENCODER0_P1_FLDMASK                                  0xff00
#define AU_TS_HB1_DP_ENCODER0_P1_FLDMASK_POS                              8
#define AU_TS_HB1_DP_ENCODER0_P1_FLDMASK_LEN                              8

#define REG_3AC4_DP_ENCODER0_P1 (0x3AC4)
#define AU_TS_HB2_DP_ENCODER0_P1_FLDMASK                                  0xff
#define AU_TS_HB2_DP_ENCODER0_P1_FLDMASK_POS                              0
#define AU_TS_HB2_DP_ENCODER0_P1_FLDMASK_LEN                              8

#define AU_TS_HB3_DP_ENCODER0_P1_FLDMASK                                  0xff00
#define AU_TS_HB3_DP_ENCODER0_P1_FLDMASK_POS                              8
#define AU_TS_HB3_DP_ENCODER0_P1_FLDMASK_LEN                              8

#define REG_3AC8_DP_ENCODER0_P1 (0x3AC8)
#define AUDIO_M_CODE_SW_0_DP_ENCODER0_P1_FLDMASK                          0xffff
#define AUDIO_M_CODE_SW_0_DP_ENCODER0_P1_FLDMASK_POS                      0
#define AUDIO_M_CODE_SW_0_DP_ENCODER0_P1_FLDMASK_LEN                      16

#define REG_3ACC_DP_ENCODER0_P1 (0x3ACC)
#define AUDIO_M_CODE_SW_1_DP_ENCODER0_P1_FLDMASK                          0xff
#define AUDIO_M_CODE_SW_1_DP_ENCODER0_P1_FLDMASK_POS                      0
#define AUDIO_M_CODE_SW_1_DP_ENCODER0_P1_FLDMASK_LEN                      8

#define REG_3AD0_DP_ENCODER0_P1 (0x3AD0)
#define AUDIO_N_CODE_0_DP_ENCODER0_P1_FLDMASK                             0xffff
#define AUDIO_N_CODE_0_DP_ENCODER0_P1_FLDMASK_POS                         0
#define AUDIO_N_CODE_0_DP_ENCODER0_P1_FLDMASK_LEN                         16

#define REG_3AD4_DP_ENCODER0_P1 (0x3AD4)
#define AUDIO_N_CODE_1_DP_ENCODER0_P1_FLDMASK                             0xff
#define AUDIO_N_CODE_1_DP_ENCODER0_P1_FLDMASK_POS                         0
#define AUDIO_N_CODE_1_DP_ENCODER0_P1_FLDMASK_LEN                         8

#define REG_3AD8_DP_ENCODER0_P1 (0x3AD8)
#define ACM_HB0_DP_ENCODER0_P1_FLDMASK                                    0xff
#define ACM_HB0_DP_ENCODER0_P1_FLDMASK_POS                                0
#define ACM_HB0_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define ACM_HB1_DP_ENCODER0_P1_FLDMASK                                    0xff00
#define ACM_HB1_DP_ENCODER0_P1_FLDMASK_POS                                8
#define ACM_HB1_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define REG_3ADC_DP_ENCODER0_P1 (0x3ADC)
#define ACM_HB2_DP_ENCODER0_P1_FLDMASK                                    0xff
#define ACM_HB2_DP_ENCODER0_P1_FLDMASK_POS                                0
#define ACM_HB2_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define ACM_HB3_DP_ENCODER0_P1_FLDMASK                                    0xff00
#define ACM_HB3_DP_ENCODER0_P1_FLDMASK_POS                                8
#define ACM_HB3_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define REG_3AE0_DP_ENCODER0_P1 (0x3AE0)
#define ISRC_HB0_DP_ENCODER0_P1_FLDMASK                                   0xff
#define ISRC_HB0_DP_ENCODER0_P1_FLDMASK_POS                               0
#define ISRC_HB0_DP_ENCODER0_P1_FLDMASK_LEN                               8

#define ISRC_HB1_DP_ENCODER0_P1_FLDMASK                                   0xff00
#define ISRC_HB1_DP_ENCODER0_P1_FLDMASK_POS                               8
#define ISRC_HB1_DP_ENCODER0_P1_FLDMASK_LEN                               8

#define REG_3AE4_DP_ENCODER0_P1 (0x3AE4)
#define ISRC_HB2_DP_ENCODER0_P1_FLDMASK                                   0xff
#define ISRC_HB2_DP_ENCODER0_P1_FLDMASK_POS                               0
#define ISRC_HB2_DP_ENCODER0_P1_FLDMASK_LEN                               8

#define ISRC0_HB3_DP_ENCODER0_P1_FLDMASK                                  0xff00
#define ISRC0_HB3_DP_ENCODER0_P1_FLDMASK_POS                              8
#define ISRC0_HB3_DP_ENCODER0_P1_FLDMASK_LEN                              8

#define REG_3AE8_DP_ENCODER0_P1 (0x3AE8)
#define AVI_HB0_DP_ENCODER0_P1_FLDMASK                                    0xff
#define AVI_HB0_DP_ENCODER0_P1_FLDMASK_POS                                0
#define AVI_HB0_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define AVI_HB1_DP_ENCODER0_P1_FLDMASK                                    0xff00
#define AVI_HB1_DP_ENCODER0_P1_FLDMASK_POS                                8
#define AVI_HB1_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define REG_3AEC_DP_ENCODER0_P1 (0x3AEC)
#define AVI_HB2_DP_ENCODER0_P1_FLDMASK                                    0xff
#define AVI_HB2_DP_ENCODER0_P1_FLDMASK_POS                                0
#define AVI_HB2_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define AVI_HB3_DP_ENCODER0_P1_FLDMASK                                    0xff00
#define AVI_HB3_DP_ENCODER0_P1_FLDMASK_POS                                8
#define AVI_HB3_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define REG_3AF0_DP_ENCODER0_P1 (0x3AF0)
#define AUI_HB0_DP_ENCODER0_P1_FLDMASK                                    0xff
#define AUI_HB0_DP_ENCODER0_P1_FLDMASK_POS                                0
#define AUI_HB0_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define AUI_HB1_DP_ENCODER0_P1_FLDMASK                                    0xff00
#define AUI_HB1_DP_ENCODER0_P1_FLDMASK_POS                                8
#define AUI_HB1_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define REG_3AF4_DP_ENCODER0_P1 (0x3AF4)
#define AUI_HB2_DP_ENCODER0_P1_FLDMASK                                    0xff
#define AUI_HB2_DP_ENCODER0_P1_FLDMASK_POS                                0
#define AUI_HB2_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define AUI_HB3_DP_ENCODER0_P1_FLDMASK                                    0xff00
#define AUI_HB3_DP_ENCODER0_P1_FLDMASK_POS                                8
#define AUI_HB3_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define REG_3AF8_DP_ENCODER0_P1 (0x3AF8)
#define SPD_HB0_DP_ENCODER0_P1_FLDMASK                                    0xff
#define SPD_HB0_DP_ENCODER0_P1_FLDMASK_POS                                0
#define SPD_HB0_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define SPD_HB1_DP_ENCODER0_P1_FLDMASK                                    0xff00
#define SPD_HB1_DP_ENCODER0_P1_FLDMASK_POS                                8
#define SPD_HB1_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define REG_3AFC_DP_ENCODER0_P1 (0x3AFC)
#define SPD_HB2_DP_ENCODER0_P1_FLDMASK                                    0xff
#define SPD_HB2_DP_ENCODER0_P1_FLDMASK_POS                                0
#define SPD_HB2_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define SPD_HB3_DP_ENCODER0_P1_FLDMASK                                    0xff00
#define SPD_HB3_DP_ENCODER0_P1_FLDMASK_POS                                8
#define SPD_HB3_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define REG_3B00_DP_ENCODER0_P1 (0x3B00)
#define MPEG_HB0_DP_ENCODER0_P1_FLDMASK                                   0xff
#define MPEG_HB0_DP_ENCODER0_P1_FLDMASK_POS                               0
#define MPEG_HB0_DP_ENCODER0_P1_FLDMASK_LEN                               8

#define MPEG_HB1_DP_ENCODER0_P1_FLDMASK                                   0xff00
#define MPEG_HB1_DP_ENCODER0_P1_FLDMASK_POS                               8
#define MPEG_HB1_DP_ENCODER0_P1_FLDMASK_LEN                               8

#define REG_3B04_DP_ENCODER0_P1 (0x3B04)
#define MPEG_HB2_DP_ENCODER0_P1_FLDMASK                                   0xff
#define MPEG_HB2_DP_ENCODER0_P1_FLDMASK_POS                               0
#define MPEG_HB2_DP_ENCODER0_P1_FLDMASK_LEN                               8

#define MPEG_HB3_DP_ENCODER0_P1_FLDMASK                                   0xff00
#define MPEG_HB3_DP_ENCODER0_P1_FLDMASK_POS                               8
#define MPEG_HB3_DP_ENCODER0_P1_FLDMASK_LEN                               8

#define REG_3B08_DP_ENCODER0_P1 (0x3B08)
#define NTSC_HB0_DP_ENCODER0_P1_FLDMASK                                   0xff
#define NTSC_HB0_DP_ENCODER0_P1_FLDMASK_POS                               0
#define NTSC_HB0_DP_ENCODER0_P1_FLDMASK_LEN                               8

#define NTSC_HB1_DP_ENCODER0_P1_FLDMASK                                   0xff00
#define NTSC_HB1_DP_ENCODER0_P1_FLDMASK_POS                               8
#define NTSC_HB1_DP_ENCODER0_P1_FLDMASK_LEN                               8

#define REG_3B0C_DP_ENCODER0_P1 (0x3B0C)
#define NTSC_HB2_DP_ENCODER0_P1_FLDMASK                                   0xff
#define NTSC_HB2_DP_ENCODER0_P1_FLDMASK_POS                               0
#define NTSC_HB2_DP_ENCODER0_P1_FLDMASK_LEN                               8

#define NTSC_HB3_DP_ENCODER0_P1_FLDMASK                                   0xff00
#define NTSC_HB3_DP_ENCODER0_P1_FLDMASK_POS                               8
#define NTSC_HB3_DP_ENCODER0_P1_FLDMASK_LEN                               8

#define REG_3B10_DP_ENCODER0_P1 (0x3B10)
#define VSP_HB0_DP_ENCODER0_P1_FLDMASK                                    0xff
#define VSP_HB0_DP_ENCODER0_P1_FLDMASK_POS                                0
#define VSP_HB0_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define VSP_HB1_DP_ENCODER0_P1_FLDMASK                                    0xff00
#define VSP_HB1_DP_ENCODER0_P1_FLDMASK_POS                                8
#define VSP_HB1_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define REG_3B14_DP_ENCODER0_P1 (0x3B14)
#define VSP_HB2_DP_ENCODER0_P1_FLDMASK                                    0xff
#define VSP_HB2_DP_ENCODER0_P1_FLDMASK_POS                                0
#define VSP_HB2_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define VSP_HB3_DP_ENCODER0_P1_FLDMASK                                    0xff00
#define VSP_HB3_DP_ENCODER0_P1_FLDMASK_POS                                8
#define VSP_HB3_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define REG_3B18_DP_ENCODER0_P1 (0x3B18)
#define VSC_HB0_DP_ENCODER0_P1_FLDMASK                                    0xff
#define VSC_HB0_DP_ENCODER0_P1_FLDMASK_POS                                0
#define VSC_HB0_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define VSC_HB1_DP_ENCODER0_P1_FLDMASK                                    0xff00
#define VSC_HB1_DP_ENCODER0_P1_FLDMASK_POS                                8
#define VSC_HB1_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define REG_3B1C_DP_ENCODER0_P1 (0x3B1C)
#define VSC_HB2_DP_ENCODER0_P1_FLDMASK                                    0xff
#define VSC_HB2_DP_ENCODER0_P1_FLDMASK_POS                                0
#define VSC_HB2_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define VSC_HB3_DP_ENCODER0_P1_FLDMASK                                    0xff00
#define VSC_HB3_DP_ENCODER0_P1_FLDMASK_POS                                8
#define VSC_HB3_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define REG_3B20_DP_ENCODER0_P1 (0x3B20)
#define EXT_HB0_DP_ENCODER0_P1_FLDMASK                                    0xff
#define EXT_HB0_DP_ENCODER0_P1_FLDMASK_POS                                0
#define EXT_HB0_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define EXT_HB1_DP_ENCODER0_P1_FLDMASK                                    0xff00
#define EXT_HB1_DP_ENCODER0_P1_FLDMASK_POS                                8
#define EXT_HB1_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define REG_3B24_DP_ENCODER0_P1 (0x3B24)
#define EXT_HB2_DP_ENCODER0_P1_FLDMASK                                    0xff
#define EXT_HB2_DP_ENCODER0_P1_FLDMASK_POS                                0
#define EXT_HB2_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define EXT_HB3_DP_ENCODER0_P1_FLDMASK                                    0xff00
#define EXT_HB3_DP_ENCODER0_P1_FLDMASK_POS                                8
#define EXT_HB3_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define REG_3B28_DP_ENCODER0_P1 (0x3B28)
#define ASP_HB0_DP_ENCODER0_P1_FLDMASK                                    0xff
#define ASP_HB0_DP_ENCODER0_P1_FLDMASK_POS                                0
#define ASP_HB0_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define ASP_HB1_DP_ENCODER0_P1_FLDMASK                                    0xff00
#define ASP_HB1_DP_ENCODER0_P1_FLDMASK_POS                                8
#define ASP_HB1_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define REG_3B2C_DP_ENCODER0_P1 (0x3B2C)
#define ASP_HB2_DP_ENCODER0_P1_FLDMASK                                    0xff
#define ASP_HB2_DP_ENCODER0_P1_FLDMASK_POS                                0
#define ASP_HB2_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define ASP_HB3_DP_ENCODER0_P1_FLDMASK                                    0xff00
#define ASP_HB3_DP_ENCODER0_P1_FLDMASK_POS                                8
#define ASP_HB3_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define REG_3B30_DP_ENCODER0_P1 (0x3B30)
#define PPS_HB0_DP_ENCODER0_P1_FLDMASK                                    0xff
#define PPS_HB0_DP_ENCODER0_P1_FLDMASK_POS                                0
#define PPS_HB0_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define PPS_HB1_DP_ENCODER0_P1_FLDMASK                                    0xff00
#define PPS_HB1_DP_ENCODER0_P1_FLDMASK_POS                                8
#define PPS_HB1_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define REG_3B34_DP_ENCODER0_P1 (0x3B34)
#define PPS_HB2_DP_ENCODER0_P1_FLDMASK                                    0xff
#define PPS_HB2_DP_ENCODER0_P1_FLDMASK_POS                                0
#define PPS_HB2_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define PPS_HB3_DP_ENCODER0_P1_FLDMASK                                    0xff00
#define PPS_HB3_DP_ENCODER0_P1_FLDMASK_POS                                8
#define PPS_HB3_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define REG_3B38_DP_ENCODER0_P1 (0x3B38)
#define HDR0_HB0_DP_ENCODER0_P1_FLDMASK                                   0xff
#define HDR0_HB0_DP_ENCODER0_P1_FLDMASK_POS                               0
#define HDR0_HB0_DP_ENCODER0_P1_FLDMASK_LEN                               8

#define HDR0_HB1_DP_ENCODER0_P1_FLDMASK                                   0xff00
#define HDR0_HB1_DP_ENCODER0_P1_FLDMASK_POS                               8
#define HDR0_HB1_DP_ENCODER0_P1_FLDMASK_LEN                               8

#define REG_3B3C_DP_ENCODER0_P1 (0x3B3C)
#define HDR0_HB2_DP_ENCODER0_P1_FLDMASK                                   0xff
#define HDR0_HB2_DP_ENCODER0_P1_FLDMASK_POS                               0
#define HDR0_HB2_DP_ENCODER0_P1_FLDMASK_LEN                               8

#define HDR0_HB3_DP_ENCODER0_P1_FLDMASK                                   0xff00
#define HDR0_HB3_DP_ENCODER0_P1_FLDMASK_POS                               8
#define HDR0_HB3_DP_ENCODER0_P1_FLDMASK_LEN                               8

#define REG_3B40_DP_ENCODER0_P1 (0x3B40)
#define PGEN_CURSOR_V_DP_ENCODER0_P1_FLDMASK                              0x1fff
#define PGEN_CURSOR_V_DP_ENCODER0_P1_FLDMASK_POS                          0
#define PGEN_CURSOR_V_DP_ENCODER0_P1_FLDMASK_LEN                          13

#define PGEN_TG_SEL_DP_ENCODER0_P1_FLDMASK                                0x2000
#define PGEN_TG_SEL_DP_ENCODER0_P1_FLDMASK_POS                            13
#define PGEN_TG_SEL_DP_ENCODER0_P1_FLDMASK_LEN                            1

#define PGEN_PG_SEL_DP_ENCODER0_P1_FLDMASK                                0x4000
#define PGEN_PG_SEL_DP_ENCODER0_P1_FLDMASK_POS                            14
#define PGEN_PG_SEL_DP_ENCODER0_P1_FLDMASK_LEN                            1

#define PGEN_CURSOR_EN_DP_ENCODER0_P1_FLDMASK                             0x8000
#define PGEN_CURSOR_EN_DP_ENCODER0_P1_FLDMASK_POS                         15
#define PGEN_CURSOR_EN_DP_ENCODER0_P1_FLDMASK_LEN                         1

#define REG_3B44_DP_ENCODER0_P1 (0x3B44)
#define PGEN_CURSOR_H_DP_ENCODER0_P1_FLDMASK                              0x3fff
#define PGEN_CURSOR_H_DP_ENCODER0_P1_FLDMASK_POS                          0
#define PGEN_CURSOR_H_DP_ENCODER0_P1_FLDMASK_LEN                          14

#define REG_3B48_DP_ENCODER0_P1 (0x3B48)
#define PGEN_CURSOR_RGB_COLOR_CODE_0_DP_ENCODER0_P1_FLDMASK               0xffff
#define PGEN_CURSOR_RGB_COLOR_CODE_0_DP_ENCODER0_P1_FLDMASK_POS           0
#define PGEN_CURSOR_RGB_COLOR_CODE_0_DP_ENCODER0_P1_FLDMASK_LEN           16

#define REG_3B4C_DP_ENCODER0_P1 (0x3B4C)
#define PGEN_CURSOR_RGB_COLOR_CODE_1_DP_ENCODER0_P1_FLDMASK               0xffff
#define PGEN_CURSOR_RGB_COLOR_CODE_1_DP_ENCODER0_P1_FLDMASK_POS           0
#define PGEN_CURSOR_RGB_COLOR_CODE_1_DP_ENCODER0_P1_FLDMASK_LEN           16

#define REG_3B50_DP_ENCODER0_P1 (0x3B50)
#define PGEN_CURSOR_RGB_COLOR_CODE_2_DP_ENCODER0_P1_FLDMASK               0xf
#define PGEN_CURSOR_RGB_COLOR_CODE_2_DP_ENCODER0_P1_FLDMASK_POS           0
#define PGEN_CURSOR_RGB_COLOR_CODE_2_DP_ENCODER0_P1_FLDMASK_LEN           4

#define REG_3B54_DP_ENCODER0_P1 (0x3B54)
#define PGEN_HTOTAL_DP_ENCODER0_P1_FLDMASK                                0x3fff
#define PGEN_HTOTAL_DP_ENCODER0_P1_FLDMASK_POS                            0
#define PGEN_HTOTAL_DP_ENCODER0_P1_FLDMASK_LEN                            14

#define REG_3B58_DP_ENCODER0_P1 (0x3B58)
#define PGEN_HSYNC_RISING_DP_ENCODER0_P1_FLDMASK                          0x3fff
#define PGEN_HSYNC_RISING_DP_ENCODER0_P1_FLDMASK_POS                      0
#define PGEN_HSYNC_RISING_DP_ENCODER0_P1_FLDMASK_LEN                      14

#define REG_3B5C_DP_ENCODER0_P1 (0x3B5C)
#define PGEN_HSYNC_PULSE_WIDTH_DP_ENCODER0_P1_FLDMASK                     0x3fff
#define PGEN_HSYNC_PULSE_WIDTH_DP_ENCODER0_P1_FLDMASK_POS                 0
#define PGEN_HSYNC_PULSE_WIDTH_DP_ENCODER0_P1_FLDMASK_LEN                 14

#define REG_3B60_DP_ENCODER0_P1 (0x3B60)
#define PGEN_HFDE_START_DP_ENCODER0_P1_FLDMASK                            0x3fff
#define PGEN_HFDE_START_DP_ENCODER0_P1_FLDMASK_POS                        0
#define PGEN_HFDE_START_DP_ENCODER0_P1_FLDMASK_LEN                        14

#define REG_3B64_DP_ENCODER0_P1 (0x3B64)
#define PGEN_HFDE_ACTIVE_WIDTH_DP_ENCODER0_P1_FLDMASK                     0x3fff
#define PGEN_HFDE_ACTIVE_WIDTH_DP_ENCODER0_P1_FLDMASK_POS                 0
#define PGEN_HFDE_ACTIVE_WIDTH_DP_ENCODER0_P1_FLDMASK_LEN                 14

#define REG_3B68_DP_ENCODER0_P1 (0x3B68)
#define PGEN_VTOTAL_DP_ENCODER0_P1_FLDMASK                                0x1fff
#define PGEN_VTOTAL_DP_ENCODER0_P1_FLDMASK_POS                            0
#define PGEN_VTOTAL_DP_ENCODER0_P1_FLDMASK_LEN                            13

#define REG_3B6C_DP_ENCODER0_P1 (0x3B6C)
#define PGEN_VSYNC_RISING_DP_ENCODER0_P1_FLDMASK                          0x1fff
#define PGEN_VSYNC_RISING_DP_ENCODER0_P1_FLDMASK_POS                      0
#define PGEN_VSYNC_RISING_DP_ENCODER0_P1_FLDMASK_LEN                      13

#define REG_3B70_DP_ENCODER0_P1 (0x3B70)
#define PGEN_VSYNC_PULSE_WIDTH_DP_ENCODER0_P1_FLDMASK                     0x1fff
#define PGEN_VSYNC_PULSE_WIDTH_DP_ENCODER0_P1_FLDMASK_POS                 0
#define PGEN_VSYNC_PULSE_WIDTH_DP_ENCODER0_P1_FLDMASK_LEN                 13

#define REG_3B74_DP_ENCODER0_P1 (0x3B74)
#define PGEN_VFDE_START_DP_ENCODER0_P1_FLDMASK                            0x1fff
#define PGEN_VFDE_START_DP_ENCODER0_P1_FLDMASK_POS                        0
#define PGEN_VFDE_START_DP_ENCODER0_P1_FLDMASK_LEN                        13

#define REG_3B78_DP_ENCODER0_P1 (0x3B78)
#define PGEN_VFDE_ACTIVE_WIDTH_DP_ENCODER0_P1_FLDMASK                     0x1fff
#define PGEN_VFDE_ACTIVE_WIDTH_DP_ENCODER0_P1_FLDMASK_POS                 0
#define PGEN_VFDE_ACTIVE_WIDTH_DP_ENCODER0_P1_FLDMASK_LEN                 13

#define REG_3B7C_DP_ENCODER0_P1 (0x3B7C)
#define PGEN_PAT_BASE_PIXEL_0_DP_ENCODER0_P1_FLDMASK                      0xfff
#define PGEN_PAT_BASE_PIXEL_0_DP_ENCODER0_P1_FLDMASK_POS                  0
#define PGEN_PAT_BASE_PIXEL_0_DP_ENCODER0_P1_FLDMASK_LEN                  12

#define REG_3B80_DP_ENCODER0_P1 (0x3B80)
#define PGEN_PAT_BASE_PIXEL_1_DP_ENCODER0_P1_FLDMASK                      0xfff
#define PGEN_PAT_BASE_PIXEL_1_DP_ENCODER0_P1_FLDMASK_POS                  0
#define PGEN_PAT_BASE_PIXEL_1_DP_ENCODER0_P1_FLDMASK_LEN                  12

#define REG_3B84_DP_ENCODER0_P1 (0x3B84)
#define PGEN_PAT_BASE_PIXEL_2_DP_ENCODER0_P1_FLDMASK                      0xfff
#define PGEN_PAT_BASE_PIXEL_2_DP_ENCODER0_P1_FLDMASK_POS                  0
#define PGEN_PAT_BASE_PIXEL_2_DP_ENCODER0_P1_FLDMASK_LEN                  12

#define REG_3B88_DP_ENCODER0_P1 (0x3B88)
#define PGEN_INITIAL_H_CNT_DP_ENCODER0_P1_FLDMASK                         0x3fff
#define PGEN_INITIAL_H_CNT_DP_ENCODER0_P1_FLDMASK_POS                     0
#define PGEN_INITIAL_H_CNT_DP_ENCODER0_P1_FLDMASK_LEN                     14

#define REG_3B8C_DP_ENCODER0_P1 (0x3B8C)
#define PGEN_INITIAL_V_CNT_DP_ENCODER0_P1_FLDMASK                         0x1fff
#define PGEN_INITIAL_V_CNT_DP_ENCODER0_P1_FLDMASK_POS                     0
#define PGEN_INITIAL_V_CNT_DP_ENCODER0_P1_FLDMASK_LEN                     13

#define REG_3B90_DP_ENCODER0_P1 (0x3B90)
#define PGEN_INITIAL_CB_SEL_DP_ENCODER0_P1_FLDMASK                        0x7
#define PGEN_INITIAL_CB_SEL_DP_ENCODER0_P1_FLDMASK_POS                    0
#define PGEN_INITIAL_CB_SEL_DP_ENCODER0_P1_FLDMASK_LEN                    3

#define PGEN_FRAME_8K4K_MODE_EN_DP_ENCODER0_P1_FLDMASK                    0x10
#define PGEN_FRAME_8K4K_MODE_EN_DP_ENCODER0_P1_FLDMASK_POS                4
#define PGEN_FRAME_8K4K_MODE_EN_DP_ENCODER0_P1_FLDMASK_LEN                1

#define PGEN_FRAME_8K4K_MODE_SET_DP_ENCODER0_P1_FLDMASK                   0x20
#define PGEN_FRAME_8K4K_MODE_SET_DP_ENCODER0_P1_FLDMASK_POS               5
#define PGEN_FRAME_8K4K_MODE_SET_DP_ENCODER0_P1_FLDMASK_LEN               1

#define PGEN_INITIAL_H_GRAD_FLAG_DP_ENCODER0_P1_FLDMASK                   0x40
#define PGEN_INITIAL_H_GRAD_FLAG_DP_ENCODER0_P1_FLDMASK_POS               6
#define PGEN_INITIAL_H_GRAD_FLAG_DP_ENCODER0_P1_FLDMASK_LEN               1

#define PGEN_INITIAL_V_GRAD_FLAG_DP_ENCODER0_P1_FLDMASK                   0x80
#define PGEN_INITIAL_V_GRAD_FLAG_DP_ENCODER0_P1_FLDMASK_POS               7
#define PGEN_INITIAL_V_GRAD_FLAG_DP_ENCODER0_P1_FLDMASK_LEN               1

#define PGEN_FRAME_END_H_EN_DP_ENCODER0_P1_FLDMASK                        0x100
#define PGEN_FRAME_END_H_EN_DP_ENCODER0_P1_FLDMASK_POS                    8
#define PGEN_FRAME_END_H_EN_DP_ENCODER0_P1_FLDMASK_LEN                    1

#define PGEN_FRAME_END_V_EN_DP_ENCODER0_P1_FLDMASK                        0x200
#define PGEN_FRAME_END_V_EN_DP_ENCODER0_P1_FLDMASK_POS                    9
#define PGEN_FRAME_END_V_EN_DP_ENCODER0_P1_FLDMASK_LEN                    1

#define REG_3B94_DP_ENCODER0_P1 (0x3B94)
#define PGEN_PAT_EXTRA_PIXEL_0_DP_ENCODER0_P1_FLDMASK                     0xfff
#define PGEN_PAT_EXTRA_PIXEL_0_DP_ENCODER0_P1_FLDMASK_POS                 0
#define PGEN_PAT_EXTRA_PIXEL_0_DP_ENCODER0_P1_FLDMASK_LEN                 12

#define REG_3B98_DP_ENCODER0_P1 (0x3B98)
#define PGEN_PAT_EXTRA_PIXEL_1_DP_ENCODER0_P1_FLDMASK                     0xfff
#define PGEN_PAT_EXTRA_PIXEL_1_DP_ENCODER0_P1_FLDMASK_POS                 0
#define PGEN_PAT_EXTRA_PIXEL_1_DP_ENCODER0_P1_FLDMASK_LEN                 12

#define REG_3B9C_DP_ENCODER0_P1 (0x3B9C)
#define PGEN_PAT_EXTRA_PIXEL_2_DP_ENCODER0_P1_FLDMASK                     0xfff
#define PGEN_PAT_EXTRA_PIXEL_2_DP_ENCODER0_P1_FLDMASK_POS                 0
#define PGEN_PAT_EXTRA_PIXEL_2_DP_ENCODER0_P1_FLDMASK_LEN                 12

#define REG_3BA0_DP_ENCODER0_P1 (0x3BA0)
#define PGEN_PAT_INCREMENT_0_DP_ENCODER0_P1_FLDMASK                       0xffff
#define PGEN_PAT_INCREMENT_0_DP_ENCODER0_P1_FLDMASK_POS                   0
#define PGEN_PAT_INCREMENT_0_DP_ENCODER0_P1_FLDMASK_LEN                   16

#define REG_3BA4_DP_ENCODER0_P1 (0x3BA4)
#define PGEN_PAT_INCREMENT_1_DP_ENCODER0_P1_FLDMASK                       0x1
#define PGEN_PAT_INCREMENT_1_DP_ENCODER0_P1_FLDMASK_POS                   0
#define PGEN_PAT_INCREMENT_1_DP_ENCODER0_P1_FLDMASK_LEN                   1

#define REG_3BA8_DP_ENCODER0_P1 (0x3BA8)
#define PGEN_PAT_HWIDTH_DP_ENCODER0_P1_FLDMASK                            0x3fff
#define PGEN_PAT_HWIDTH_DP_ENCODER0_P1_FLDMASK_POS                        0
#define PGEN_PAT_HWIDTH_DP_ENCODER0_P1_FLDMASK_LEN                        14

#define REG_3BAC_DP_ENCODER0_P1 (0x3BAC)
#define PGEN_PAT_VWIDTH_DP_ENCODER0_P1_FLDMASK                            0x1fff
#define PGEN_PAT_VWIDTH_DP_ENCODER0_P1_FLDMASK_POS                        0
#define PGEN_PAT_VWIDTH_DP_ENCODER0_P1_FLDMASK_LEN                        13

#define REG_3BB0_DP_ENCODER0_P1 (0x3BB0)
#define PGEN_PAT_RGB_ENABLE_DP_ENCODER0_P1_FLDMASK                        0x7
#define PGEN_PAT_RGB_ENABLE_DP_ENCODER0_P1_FLDMASK_POS                    0
#define PGEN_PAT_RGB_ENABLE_DP_ENCODER0_P1_FLDMASK_LEN                    3

#define PGEN_PATTERN_SEL_DP_ENCODER0_P1_FLDMASK                           0x70
#define PGEN_PATTERN_SEL_DP_ENCODER0_P1_FLDMASK_POS                       4
#define PGEN_PATTERN_SEL_DP_ENCODER0_P1_FLDMASK_LEN                       3

#define PGEN_PAT_DIRECTION_DP_ENCODER0_P1_FLDMASK                         0x80
#define PGEN_PAT_DIRECTION_DP_ENCODER0_P1_FLDMASK_POS                     7
#define PGEN_PAT_DIRECTION_DP_ENCODER0_P1_FLDMASK_LEN                     1

#define PGEN_PAT_GRADIENT_NORMAL_MODE_DP_ENCODER0_P1_FLDMASK              0x100
#define PGEN_PAT_GRADIENT_NORMAL_MODE_DP_ENCODER0_P1_FLDMASK_POS          8
#define PGEN_PAT_GRADIENT_NORMAL_MODE_DP_ENCODER0_P1_FLDMASK_LEN          1

#define PGEN_PAT_COLOR_BAR_GRADIENT_EN_DP_ENCODER0_P1_FLDMASK             0x200
#define PGEN_PAT_COLOR_BAR_GRADIENT_EN_DP_ENCODER0_P1_FLDMASK_POS         9
#define PGEN_PAT_COLOR_BAR_GRADIENT_EN_DP_ENCODER0_P1_FLDMASK_LEN         1

#define PGEN_PAT_CHESSBOARD_NORMAL_MODE_DP_ENCODER0_P1_FLDMASK            0x400
#define PGEN_PAT_CHESSBOARD_NORMAL_MODE_DP_ENCODER0_P1_FLDMASK_POS        10
#define PGEN_PAT_CHESSBOARD_NORMAL_MODE_DP_ENCODER0_P1_FLDMASK_LEN        1

#define PGEN_PAT_EXCHANGE_DP_ENCODER0_P1_FLDMASK                          0x800
#define PGEN_PAT_EXCHANGE_DP_ENCODER0_P1_FLDMASK_POS                      11
#define PGEN_PAT_EXCHANGE_DP_ENCODER0_P1_FLDMASK_LEN                      1

#define PGEN_PAT_RGB_SUB_PIXEL_MASK_DP_ENCODER0_P1_FLDMASK                0x1000
#define PGEN_PAT_RGB_SUB_PIXEL_MASK_DP_ENCODER0_P1_FLDMASK_POS            12
#define PGEN_PAT_RGB_SUB_PIXEL_MASK_DP_ENCODER0_P1_FLDMASK_LEN            1

#define REG_3BB4_DP_ENCODER0_P1 (0x3BB4)
#define PGEN_PAT_THICKNESS_DP_ENCODER0_P1_FLDMASK                         0xf
#define PGEN_PAT_THICKNESS_DP_ENCODER0_P1_FLDMASK_POS                     0
#define PGEN_PAT_THICKNESS_DP_ENCODER0_P1_FLDMASK_LEN                     4

#define REG_3BB8_DP_ENCODER0_P1 (0x3BB8)
#define ARVR_HB0_DP_ENCODER0_P1_FLDMASK                                   0xff
#define ARVR_HB0_DP_ENCODER0_P1_FLDMASK_POS                               0
#define ARVR_HB0_DP_ENCODER0_P1_FLDMASK_LEN                               8

#define ARVR_HB1_DP_ENCODER0_P1_FLDMASK                                   0xff00
#define ARVR_HB1_DP_ENCODER0_P1_FLDMASK_POS                               8
#define ARVR_HB1_DP_ENCODER0_P1_FLDMASK_LEN                               8

#define REG_3BBC_DP_ENCODER0_P1 (0x3BBC)
#define ARVR_HB2_DP_ENCODER0_P1_FLDMASK                                   0xff
#define ARVR_HB2_DP_ENCODER0_P1_FLDMASK_POS                               0
#define ARVR_HB2_DP_ENCODER0_P1_FLDMASK_LEN                               8

#define ARVR_HB3_DP_ENCODER0_P1_FLDMASK                                   0xff00
#define ARVR_HB3_DP_ENCODER0_P1_FLDMASK_POS                               8
#define ARVR_HB3_DP_ENCODER0_P1_FLDMASK_LEN                               8

#define REG_3BC0_DP_ENCODER0_P1 (0x3BC0)
#define VIDEO_MUTE_CNT_THRD_DP_ENCODER0_P1_FLDMASK                        0xfff
#define VIDEO_MUTE_CNT_THRD_DP_ENCODER0_P1_FLDMASK_POS                    0
#define VIDEO_MUTE_CNT_THRD_DP_ENCODER0_P1_FLDMASK_LEN                    12

#define REG_3BC4_DP_ENCODER0_P1 (0x3BC4)
#define SPD_HW_BYPASS_MASK_DP_ENCODER0_P1_FLDMASK                         0x400
#define SPD_HW_BYPASS_MASK_DP_ENCODER0_P1_FLDMASK_POS                     10
#define SPD_HW_BYPASS_MASK_DP_ENCODER0_P1_FLDMASK_LEN                     1

#define PPS_HW_BYPASS_MASK_DP_ENCODER0_P1_FLDMASK                         0x800
#define PPS_HW_BYPASS_MASK_DP_ENCODER0_P1_FLDMASK_POS                     11
#define PPS_HW_BYPASS_MASK_DP_ENCODER0_P1_FLDMASK_LEN                     1

#define MST_EN_DP_ENCODER0_P1_FLDMASK                                     0x1000
#define MST_EN_DP_ENCODER0_P1_FLDMASK_POS                                 12
#define MST_EN_DP_ENCODER0_P1_FLDMASK_LEN                                 1

#define DSC_BYPASS_EN_DP_ENCODER0_P1_FLDMASK                              0x2000
#define DSC_BYPASS_EN_DP_ENCODER0_P1_FLDMASK_POS                          13
#define DSC_BYPASS_EN_DP_ENCODER0_P1_FLDMASK_LEN                          1

#define VSC_HW_BYPASS_MASK_DP_ENCODER0_P1_FLDMASK                         0x4000
#define VSC_HW_BYPASS_MASK_DP_ENCODER0_P1_FLDMASK_POS                     14
#define VSC_HW_BYPASS_MASK_DP_ENCODER0_P1_FLDMASK_LEN                     1

#define HDR0_HW_BYPASS_MASK_DP_ENCODER0_P1_FLDMASK                        0x8000
#define HDR0_HW_BYPASS_MASK_DP_ENCODER0_P1_FLDMASK_POS                    15
#define HDR0_HW_BYPASS_MASK_DP_ENCODER0_P1_FLDMASK_LEN                    1

#define REG_3BC8_DP_ENCODER0_P1 (0x3BC8)
#define VSC_EXT_VESA_HB0_DP_ENCODER0_P1_FLDMASK                           0xff
#define VSC_EXT_VESA_HB0_DP_ENCODER0_P1_FLDMASK_POS                       0
#define VSC_EXT_VESA_HB0_DP_ENCODER0_P1_FLDMASK_LEN                       8

#define VSC_EXT_VESA_HB1_DP_ENCODER0_P1_FLDMASK                           0xff00
#define VSC_EXT_VESA_HB1_DP_ENCODER0_P1_FLDMASK_POS                       8
#define VSC_EXT_VESA_HB1_DP_ENCODER0_P1_FLDMASK_LEN                       8

#define REG_3BCC_DP_ENCODER0_P1 (0x3BCC)
#define VSC_EXT_VESA_HB2_DP_ENCODER0_P1_FLDMASK                           0xff
#define VSC_EXT_VESA_HB2_DP_ENCODER0_P1_FLDMASK_POS                       0
#define VSC_EXT_VESA_HB2_DP_ENCODER0_P1_FLDMASK_LEN                       8

#define VSC_EXT_VESA_HB3_DP_ENCODER0_P1_FLDMASK                           0xff00
#define VSC_EXT_VESA_HB3_DP_ENCODER0_P1_FLDMASK_POS                       8
#define VSC_EXT_VESA_HB3_DP_ENCODER0_P1_FLDMASK_LEN                       8

#define REG_3BD0_DP_ENCODER0_P1 (0x3BD0)
#define VSC_EXT_CEA_HB0_DP_ENCODER0_P1_FLDMASK                            0xff
#define VSC_EXT_CEA_HB0_DP_ENCODER0_P1_FLDMASK_POS                        0
#define VSC_EXT_CEA_HB0_DP_ENCODER0_P1_FLDMASK_LEN                        8

#define VSC_EXT_CEA_HB1_DP_ENCODER0_P1_FLDMASK                            0xff00
#define VSC_EXT_CEA_HB1_DP_ENCODER0_P1_FLDMASK_POS                        8
#define VSC_EXT_CEA_HB1_DP_ENCODER0_P1_FLDMASK_LEN                        8

#define REG_3BD4_DP_ENCODER0_P1 (0x3BD4)
#define VSC_EXT_CEA_HB2_DP_ENCODER0_P1_FLDMASK                            0xff
#define VSC_EXT_CEA_HB2_DP_ENCODER0_P1_FLDMASK_POS                        0
#define VSC_EXT_CEA_HB2_DP_ENCODER0_P1_FLDMASK_LEN                        8

#define VSC_EXT_CEA_HB3_DP_ENCODER0_P1_FLDMASK                            0xff00
#define VSC_EXT_CEA_HB3_DP_ENCODER0_P1_FLDMASK_POS                        8
#define VSC_EXT_CEA_HB3_DP_ENCODER0_P1_FLDMASK_LEN                        8

#define REG_3BD8_DP_ENCODER0_P1 (0x3BD8)
#define VSC_EXT_VESA_NUM_DP_ENCODER0_P1_FLDMASK                           0x3f
#define VSC_EXT_VESA_NUM_DP_ENCODER0_P1_FLDMASK_POS                       0
#define VSC_EXT_VESA_NUM_DP_ENCODER0_P1_FLDMASK_LEN                       6

#define VSC_EXT_CEA_NUM_DP_ENCODER0_P1_FLDMASK                            0x3f00
#define VSC_EXT_CEA_NUM_DP_ENCODER0_P1_FLDMASK_POS                        8
#define VSC_EXT_CEA_NUM_DP_ENCODER0_P1_FLDMASK_LEN                        6

#define REG_3BDC_DP_ENCODER0_P1 (0x3BDC)
#define HDR0_CFG_DP_ENCODER0_P1_FLDMASK                                   0xff
#define HDR0_CFG_DP_ENCODER0_P1_FLDMASK_POS                               0
#define HDR0_CFG_DP_ENCODER0_P1_FLDMASK_LEN                               8

#define RESERVED_CFG_DP_ENCODER0_P1_FLDMASK                               0xff00
#define RESERVED_CFG_DP_ENCODER0_P1_FLDMASK_POS                           8
#define RESERVED_CFG_DP_ENCODER0_P1_FLDMASK_LEN                           8

#define REG_3BE0_DP_ENCODER0_P1 (0x3BE0)
#define RESERVED_HB0_DP_ENCODER0_P1_FLDMASK                               0xff
#define RESERVED_HB0_DP_ENCODER0_P1_FLDMASK_POS                           0
#define RESERVED_HB0_DP_ENCODER0_P1_FLDMASK_LEN                           8

#define RESERVED_HB1_DP_ENCODER0_P1_FLDMASK                               0xff00
#define RESERVED_HB1_DP_ENCODER0_P1_FLDMASK_POS                           8
#define RESERVED_HB1_DP_ENCODER0_P1_FLDMASK_LEN                           8

#define REG_3BE4_DP_ENCODER0_P1 (0x3BE4)
#define RESERVED_HB2_DP_ENCODER0_P1_FLDMASK                               0xff
#define RESERVED_HB2_DP_ENCODER0_P1_FLDMASK_POS                           0
#define RESERVED_HB2_DP_ENCODER0_P1_FLDMASK_LEN                           8

#define RESERVED_HB3_DP_ENCODER0_P1_FLDMASK                               0xff00
#define RESERVED_HB3_DP_ENCODER0_P1_FLDMASK_POS                           8
#define RESERVED_HB3_DP_ENCODER0_P1_FLDMASK_LEN                           8

#define REG_3BE8_DP_ENCODER0_P1 (0x3BE8)
#define PPS_CFG_DP_ENCODER0_P1_FLDMASK                                    0xff
#define PPS_CFG_DP_ENCODER0_P1_FLDMASK_POS                                0
#define PPS_CFG_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define SDP_SPLIT_FIFO_READ_START_POINT_DP_ENCODER0_P1_FLDMASK            0xf000
#define SDP_SPLIT_FIFO_READ_START_POINT_DP_ENCODER0_P1_FLDMASK_POS        12
#define SDP_SPLIT_FIFO_READ_START_POINT_DP_ENCODER0_P1_FLDMASK_LEN        4

#define REG_3BEC_DP_ENCODER0_P1 (0x3BEC)
#define VIDEO_M_CODE_FROM_DPRX_DP_ENCODER0_P1_FLDMASK                     0x1
#define VIDEO_M_CODE_FROM_DPRX_DP_ENCODER0_P1_FLDMASK_POS                 0
#define VIDEO_M_CODE_FROM_DPRX_DP_ENCODER0_P1_FLDMASK_LEN                 1

#define MSA_MISC_FROM_DPRX_DP_ENCODER0_P1_FLDMASK                         0x2
#define MSA_MISC_FROM_DPRX_DP_ENCODER0_P1_FLDMASK_POS                     1
#define MSA_MISC_FROM_DPRX_DP_ENCODER0_P1_FLDMASK_LEN                     1

#define ADS_CFG_DP_ENCODER0_P1_FLDMASK                                    0x4
#define ADS_CFG_DP_ENCODER0_P1_FLDMASK_POS                                2
#define ADS_CFG_DP_ENCODER0_P1_FLDMASK_LEN                                1

#define ADS_MODE_DP_ENCODER0_P1_FLDMASK                                   0x8
#define ADS_MODE_DP_ENCODER0_P1_FLDMASK_POS                               3
#define ADS_MODE_DP_ENCODER0_P1_FLDMASK_LEN                               1

#define AUDIO_CH_SRC_SEL_DP_ENCODER0_P1_FLDMASK                           0x10
#define AUDIO_CH_SRC_SEL_DP_ENCODER0_P1_FLDMASK_POS                       4
#define AUDIO_CH_SRC_SEL_DP_ENCODER0_P1_FLDMASK_LEN                       1

#define AUDIO_M_CODE_FROM_DPRX_DP_ENCODER0_P1_FLDMASK                     0x20
#define AUDIO_M_CODE_FROM_DPRX_DP_ENCODER0_P1_FLDMASK_POS                 5
#define AUDIO_M_CODE_FROM_DPRX_DP_ENCODER0_P1_FLDMASK_LEN                 1

#define ISRC1_HB3_DP_ENCODER0_P1_FLDMASK                                  0xff00
#define ISRC1_HB3_DP_ENCODER0_P1_FLDMASK_POS                              8
#define ISRC1_HB3_DP_ENCODER0_P1_FLDMASK_LEN                              8

#define REG_3BF0_DP_ENCODER0_P1 (0x3BF0)
#define ADS_HB0_DP_ENCODER0_P1_FLDMASK                                    0xff
#define ADS_HB0_DP_ENCODER0_P1_FLDMASK_POS                                0
#define ADS_HB0_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define ADS_HB1_DP_ENCODER0_P1_FLDMASK                                    0xff00
#define ADS_HB1_DP_ENCODER0_P1_FLDMASK_POS                                8
#define ADS_HB1_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define REG_3BF8_DP_ENCODER0_P1 (0x3BF8)
#define ADS_HB2_DP_ENCODER0_P1_FLDMASK                                    0xff
#define ADS_HB2_DP_ENCODER0_P1_FLDMASK_POS                                0
#define ADS_HB2_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define ADS_HB3_DP_ENCODER0_P1_FLDMASK                                    0xff00
#define ADS_HB3_DP_ENCODER0_P1_FLDMASK_POS                                8
#define ADS_HB3_DP_ENCODER0_P1_FLDMASK_LEN                                8

#define REG_3BFC_DP_ENCODER0_P1 (0x3BFC)
#define VIDEO_ARBITER_DE_LAST_NUM0_SW_DP_ENCODER0_P1_FLDMASK              0x3
#define VIDEO_ARBITER_DE_LAST_NUM0_SW_DP_ENCODER0_P1_FLDMASK_POS          0
#define VIDEO_ARBITER_DE_LAST_NUM0_SW_DP_ENCODER0_P1_FLDMASK_LEN          2

#define VIDEO_ARBITER_DE_LAST_NUM1_SW_DP_ENCODER0_P1_FLDMASK              0xc
#define VIDEO_ARBITER_DE_LAST_NUM1_SW_DP_ENCODER0_P1_FLDMASK_POS          2
#define VIDEO_ARBITER_DE_LAST_NUM1_SW_DP_ENCODER0_P1_FLDMASK_LEN          2

#define VIDEO_ARBITER_DE_LAST_NUM2_SW_DP_ENCODER0_P1_FLDMASK              0x30
#define VIDEO_ARBITER_DE_LAST_NUM2_SW_DP_ENCODER0_P1_FLDMASK_POS          4
#define VIDEO_ARBITER_DE_LAST_NUM2_SW_DP_ENCODER0_P1_FLDMASK_LEN          2

#define VIDEO_ARBITER_DE_LAST_NUM3_SW_DP_ENCODER0_P1_FLDMASK              0xc0
#define VIDEO_ARBITER_DE_LAST_NUM3_SW_DP_ENCODER0_P1_FLDMASK_POS          6
#define VIDEO_ARBITER_DE_LAST_NUM3_SW_DP_ENCODER0_P1_FLDMASK_LEN          2

#define HDE_NUM_EVEN_EN_SW_LANE0_DP_ENCODER0_P1_FLDMASK                   0x100
#define HDE_NUM_EVEN_EN_SW_LANE0_DP_ENCODER0_P1_FLDMASK_POS               8
#define HDE_NUM_EVEN_EN_SW_LANE0_DP_ENCODER0_P1_FLDMASK_LEN               1

#define HDE_NUM_EVEN_EN_SW_LANE1_DP_ENCODER0_P1_FLDMASK                   0x200
#define HDE_NUM_EVEN_EN_SW_LANE1_DP_ENCODER0_P1_FLDMASK_POS               9
#define HDE_NUM_EVEN_EN_SW_LANE1_DP_ENCODER0_P1_FLDMASK_LEN               1

#define HDE_NUM_EVEN_EN_SW_LANE2_DP_ENCODER0_P1_FLDMASK                   0x400
#define HDE_NUM_EVEN_EN_SW_LANE2_DP_ENCODER0_P1_FLDMASK_POS               10
#define HDE_NUM_EVEN_EN_SW_LANE2_DP_ENCODER0_P1_FLDMASK_LEN               1

#define HDE_NUM_EVEN_EN_SW_LANE3_DP_ENCODER0_P1_FLDMASK                   0x800
#define HDE_NUM_EVEN_EN_SW_LANE3_DP_ENCODER0_P1_FLDMASK_POS               11
#define HDE_NUM_EVEN_EN_SW_LANE3_DP_ENCODER0_P1_FLDMASK_LEN               1

#define DE_LAST_NUM_SW_DP_ENCODER0_P1_FLDMASK                             0x3000
#define DE_LAST_NUM_SW_DP_ENCODER0_P1_FLDMASK_POS                         12
#define DE_LAST_NUM_SW_DP_ENCODER0_P1_FLDMASK_LEN                         2

#define REG_3C00_DP_ENCODER1_P1 (0x3C00)
#define SDP_DB0_DP_ENCODER1_P1_FLDMASK                                    0xff
#define SDP_DB0_DP_ENCODER1_P1_FLDMASK_POS                                0
#define SDP_DB0_DP_ENCODER1_P1_FLDMASK_LEN                                8

#define SDP_DB1_DP_ENCODER1_P1_FLDMASK                                    0xff00
#define SDP_DB1_DP_ENCODER1_P1_FLDMASK_POS                                8
#define SDP_DB1_DP_ENCODER1_P1_FLDMASK_LEN                                8

#define REG_3C04_DP_ENCODER1_P1 (0x3C04)
#define SDP_DB2_DP_ENCODER1_P1_FLDMASK                                    0xff
#define SDP_DB2_DP_ENCODER1_P1_FLDMASK_POS                                0
#define SDP_DB2_DP_ENCODER1_P1_FLDMASK_LEN                                8

#define SDP_DB3_DP_ENCODER1_P1_FLDMASK                                    0xff00
#define SDP_DB3_DP_ENCODER1_P1_FLDMASK_POS                                8
#define SDP_DB3_DP_ENCODER1_P1_FLDMASK_LEN                                8

#define REG_3C08_DP_ENCODER1_P1 (0x3C08)
#define SDP_DB4_DP_ENCODER1_P1_FLDMASK                                    0xff
#define SDP_DB4_DP_ENCODER1_P1_FLDMASK_POS                                0
#define SDP_DB4_DP_ENCODER1_P1_FLDMASK_LEN                                8

#define SDP_DB5_DP_ENCODER1_P1_FLDMASK                                    0xff00
#define SDP_DB5_DP_ENCODER1_P1_FLDMASK_POS                                8
#define SDP_DB5_DP_ENCODER1_P1_FLDMASK_LEN                                8

#define REG_3C0C_DP_ENCODER1_P1 (0x3C0C)
#define SDP_DB6_DP_ENCODER1_P1_FLDMASK                                    0xff
#define SDP_DB6_DP_ENCODER1_P1_FLDMASK_POS                                0
#define SDP_DB6_DP_ENCODER1_P1_FLDMASK_LEN                                8

#define SDP_DB7_DP_ENCODER1_P1_FLDMASK                                    0xff00
#define SDP_DB7_DP_ENCODER1_P1_FLDMASK_POS                                8
#define SDP_DB7_DP_ENCODER1_P1_FLDMASK_LEN                                8

#define REG_3C10_DP_ENCODER1_P1 (0x3C10)
#define SDP_DB8_DP_ENCODER1_P1_FLDMASK                                    0xff
#define SDP_DB8_DP_ENCODER1_P1_FLDMASK_POS                                0
#define SDP_DB8_DP_ENCODER1_P1_FLDMASK_LEN                                8

#define SDP_DB9_DP_ENCODER1_P1_FLDMASK                                    0xff00
#define SDP_DB9_DP_ENCODER1_P1_FLDMASK_POS                                8
#define SDP_DB9_DP_ENCODER1_P1_FLDMASK_LEN                                8

#define REG_3C14_DP_ENCODER1_P1 (0x3C14)
#define SDP_DB10_DP_ENCODER1_P1_FLDMASK                                   0xff
#define SDP_DB10_DP_ENCODER1_P1_FLDMASK_POS                               0
#define SDP_DB10_DP_ENCODER1_P1_FLDMASK_LEN                               8

#define SDP_DB11_DP_ENCODER1_P1_FLDMASK                                   0xff00
#define SDP_DB11_DP_ENCODER1_P1_FLDMASK_POS                               8
#define SDP_DB11_DP_ENCODER1_P1_FLDMASK_LEN                               8

#define REG_3C18_DP_ENCODER1_P1 (0x3C18)
#define SDP_DB12_DP_ENCODER1_P1_FLDMASK                                   0xff
#define SDP_DB12_DP_ENCODER1_P1_FLDMASK_POS                               0
#define SDP_DB12_DP_ENCODER1_P1_FLDMASK_LEN                               8

#define SDP_DB13_DP_ENCODER1_P1_FLDMASK                                   0xff00
#define SDP_DB13_DP_ENCODER1_P1_FLDMASK_POS                               8
#define SDP_DB13_DP_ENCODER1_P1_FLDMASK_LEN                               8

#define REG_3C1C_DP_ENCODER1_P1 (0x3C1C)
#define SDP_DB14_DP_ENCODER1_P1_FLDMASK                                   0xff
#define SDP_DB14_DP_ENCODER1_P1_FLDMASK_POS                               0
#define SDP_DB14_DP_ENCODER1_P1_FLDMASK_LEN                               8

#define SDP_DB15_DP_ENCODER1_P1_FLDMASK                                   0xff00
#define SDP_DB15_DP_ENCODER1_P1_FLDMASK_POS                               8
#define SDP_DB15_DP_ENCODER1_P1_FLDMASK_LEN                               8

#define REG_3C20_DP_ENCODER1_P1 (0x3C20)
#define SDP_DB16_DP_ENCODER1_P1_FLDMASK                                   0xff
#define SDP_DB16_DP_ENCODER1_P1_FLDMASK_POS                               0
#define SDP_DB16_DP_ENCODER1_P1_FLDMASK_LEN                               8

#define SDP_DB17_DP_ENCODER1_P1_FLDMASK                                   0xff00
#define SDP_DB17_DP_ENCODER1_P1_FLDMASK_POS                               8
#define SDP_DB17_DP_ENCODER1_P1_FLDMASK_LEN                               8

#define REG_3C24_DP_ENCODER1_P1 (0x3C24)
#define SDP_DB18_DP_ENCODER1_P1_FLDMASK                                   0xff
#define SDP_DB18_DP_ENCODER1_P1_FLDMASK_POS                               0
#define SDP_DB18_DP_ENCODER1_P1_FLDMASK_LEN                               8

#define SDP_DB19_DP_ENCODER1_P1_FLDMASK                                   0xff00
#define SDP_DB19_DP_ENCODER1_P1_FLDMASK_POS                               8
#define SDP_DB19_DP_ENCODER1_P1_FLDMASK_LEN                               8

#define REG_3C28_DP_ENCODER1_P1 (0x3C28)
#define SDP_DB20_DP_ENCODER1_P1_FLDMASK                                   0xff
#define SDP_DB20_DP_ENCODER1_P1_FLDMASK_POS                               0
#define SDP_DB20_DP_ENCODER1_P1_FLDMASK_LEN                               8

#define SDP_DB21_DP_ENCODER1_P1_FLDMASK                                   0xff00
#define SDP_DB21_DP_ENCODER1_P1_FLDMASK_POS                               8
#define SDP_DB21_DP_ENCODER1_P1_FLDMASK_LEN                               8

#define REG_3C2C_DP_ENCODER1_P1 (0x3C2C)
#define SDP_DB22_DP_ENCODER1_P1_FLDMASK                                   0xff
#define SDP_DB22_DP_ENCODER1_P1_FLDMASK_POS                               0
#define SDP_DB22_DP_ENCODER1_P1_FLDMASK_LEN                               8

#define SDP_DB23_DP_ENCODER1_P1_FLDMASK                                   0xff00
#define SDP_DB23_DP_ENCODER1_P1_FLDMASK_POS                               8
#define SDP_DB23_DP_ENCODER1_P1_FLDMASK_LEN                               8

#define REG_3C30_DP_ENCODER1_P1 (0x3C30)
#define SDP_DB24_DP_ENCODER1_P1_FLDMASK                                   0xff
#define SDP_DB24_DP_ENCODER1_P1_FLDMASK_POS                               0
#define SDP_DB24_DP_ENCODER1_P1_FLDMASK_LEN                               8

#define SDP_DB25_DP_ENCODER1_P1_FLDMASK                                   0xff00
#define SDP_DB25_DP_ENCODER1_P1_FLDMASK_POS                               8
#define SDP_DB25_DP_ENCODER1_P1_FLDMASK_LEN                               8

#define REG_3C34_DP_ENCODER1_P1 (0x3C34)
#define SDP_DB26_DP_ENCODER1_P1_FLDMASK                                   0xff
#define SDP_DB26_DP_ENCODER1_P1_FLDMASK_POS                               0
#define SDP_DB26_DP_ENCODER1_P1_FLDMASK_LEN                               8

#define SDP_DB27_DP_ENCODER1_P1_FLDMASK                                   0xff00
#define SDP_DB27_DP_ENCODER1_P1_FLDMASK_POS                               8
#define SDP_DB27_DP_ENCODER1_P1_FLDMASK_LEN                               8

#define REG_3C38_DP_ENCODER1_P1 (0x3C38)
#define SDP_DB28_DP_ENCODER1_P1_FLDMASK                                   0xff
#define SDP_DB28_DP_ENCODER1_P1_FLDMASK_POS                               0
#define SDP_DB28_DP_ENCODER1_P1_FLDMASK_LEN                               8

#define SDP_DB29_DP_ENCODER1_P1_FLDMASK                                   0xff00
#define SDP_DB29_DP_ENCODER1_P1_FLDMASK_POS                               8
#define SDP_DB29_DP_ENCODER1_P1_FLDMASK_LEN                               8

#define REG_3C3C_DP_ENCODER1_P1 (0x3C3C)
#define SDP_DB30_DP_ENCODER1_P1_FLDMASK                                   0xff
#define SDP_DB30_DP_ENCODER1_P1_FLDMASK_POS                               0
#define SDP_DB30_DP_ENCODER1_P1_FLDMASK_LEN                               8

#define SDP_DB31_DP_ENCODER1_P1_FLDMASK                                   0xff00
#define SDP_DB31_DP_ENCODER1_P1_FLDMASK_POS                               8
#define SDP_DB31_DP_ENCODER1_P1_FLDMASK_LEN                               8

#define REG_3C40_DP_ENCODER1_P1 (0x3C40)
#define SDP_DB0_R_DP_ENCODER1_P1_FLDMASK                                  0xff
#define SDP_DB0_R_DP_ENCODER1_P1_FLDMASK_POS                              0
#define SDP_DB0_R_DP_ENCODER1_P1_FLDMASK_LEN                              8

#define SDP_DB1_R_DP_ENCODER1_P1_FLDMASK                                  0xff00
#define SDP_DB1_R_DP_ENCODER1_P1_FLDMASK_POS                              8
#define SDP_DB1_R_DP_ENCODER1_P1_FLDMASK_LEN                              8

#define REG_3C44_DP_ENCODER1_P1 (0x3C44)
#define SDP_DB2_R_DP_ENCODER1_P1_FLDMASK                                  0xff
#define SDP_DB2_R_DP_ENCODER1_P1_FLDMASK_POS                              0
#define SDP_DB2_R_DP_ENCODER1_P1_FLDMASK_LEN                              8

#define SDP_DB3_R_DP_ENCODER1_P1_FLDMASK                                  0xff00
#define SDP_DB3_R_DP_ENCODER1_P1_FLDMASK_POS                              8
#define SDP_DB3_R_DP_ENCODER1_P1_FLDMASK_LEN                              8

#define REG_3C48_DP_ENCODER1_P1 (0x3C48)
#define SDP_DB4_R_DP_ENCODER1_P1_FLDMASK                                  0xff
#define SDP_DB4_R_DP_ENCODER1_P1_FLDMASK_POS                              0
#define SDP_DB4_R_DP_ENCODER1_P1_FLDMASK_LEN                              8

#define SDP_DB5_R_DP_ENCODER1_P1_FLDMASK                                  0xff00
#define SDP_DB5_R_DP_ENCODER1_P1_FLDMASK_POS                              8
#define SDP_DB5_R_DP_ENCODER1_P1_FLDMASK_LEN                              8

#define REG_3C4C_DP_ENCODER1_P1 (0x3C4C)
#define SDP_DB6_R_DP_ENCODER1_P1_FLDMASK                                  0xff
#define SDP_DB6_R_DP_ENCODER1_P1_FLDMASK_POS                              0
#define SDP_DB6_R_DP_ENCODER1_P1_FLDMASK_LEN                              8

#define SDP_DB7_R_DP_ENCODER1_P1_FLDMASK                                  0xff00
#define SDP_DB7_R_DP_ENCODER1_P1_FLDMASK_POS                              8
#define SDP_DB7_R_DP_ENCODER1_P1_FLDMASK_LEN                              8

#define REG_3C50_DP_ENCODER1_P1 (0x3C50)
#define SDP_DB8_R_DP_ENCODER1_P1_FLDMASK                                  0xff
#define SDP_DB8_R_DP_ENCODER1_P1_FLDMASK_POS                              0
#define SDP_DB8_R_DP_ENCODER1_P1_FLDMASK_LEN                              8

#define SDP_DB9_R_DP_ENCODER1_P1_FLDMASK                                  0xff00
#define SDP_DB9_R_DP_ENCODER1_P1_FLDMASK_POS                              8
#define SDP_DB9_R_DP_ENCODER1_P1_FLDMASK_LEN                              8

#define REG_3C54_DP_ENCODER1_P1 (0x3C54)
#define SDP_DB10_R_DP_ENCODER1_P1_FLDMASK                                 0xff
#define SDP_DB10_R_DP_ENCODER1_P1_FLDMASK_POS                             0
#define SDP_DB10_R_DP_ENCODER1_P1_FLDMASK_LEN                             8

#define SDP_DB11_R_DP_ENCODER1_P1_FLDMASK                                 0xff00
#define SDP_DB11_R_DP_ENCODER1_P1_FLDMASK_POS                             8
#define SDP_DB11_R_DP_ENCODER1_P1_FLDMASK_LEN                             8

#define REG_3C58_DP_ENCODER1_P1 (0x3C58)
#define SDP_DB12_R_DP_ENCODER1_P1_FLDMASK                                 0xff
#define SDP_DB12_R_DP_ENCODER1_P1_FLDMASK_POS                             0
#define SDP_DB12_R_DP_ENCODER1_P1_FLDMASK_LEN                             8

#define SDP_DB13_R_DP_ENCODER1_P1_FLDMASK                                 0xff00
#define SDP_DB13_R_DP_ENCODER1_P1_FLDMASK_POS                             8
#define SDP_DB13_R_DP_ENCODER1_P1_FLDMASK_LEN                             8

#define REG_3C5C_DP_ENCODER1_P1 (0x3C5C)
#define SDP_DB14_R_DP_ENCODER1_P1_FLDMASK                                 0xff
#define SDP_DB14_R_DP_ENCODER1_P1_FLDMASK_POS                             0
#define SDP_DB14_R_DP_ENCODER1_P1_FLDMASK_LEN                             8

#define SDP_DB15_R_DP_ENCODER1_P1_FLDMASK                                 0xff00
#define SDP_DB15_R_DP_ENCODER1_P1_FLDMASK_POS                             8
#define SDP_DB15_R_DP_ENCODER1_P1_FLDMASK_LEN                             8

#define REG_3C60_DP_ENCODER1_P1 (0x3C60)
#define SDP_DB16_R_DP_ENCODER1_P1_FLDMASK                                 0xff
#define SDP_DB16_R_DP_ENCODER1_P1_FLDMASK_POS                             0
#define SDP_DB16_R_DP_ENCODER1_P1_FLDMASK_LEN                             8

#define SDP_DB17_R_DP_ENCODER1_P1_FLDMASK                                 0xff00
#define SDP_DB17_R_DP_ENCODER1_P1_FLDMASK_POS                             8
#define SDP_DB17_R_DP_ENCODER1_P1_FLDMASK_LEN                             8

#define REG_3C64_DP_ENCODER1_P1 (0x3C64)
#define SDP_DB18_R_DP_ENCODER1_P1_FLDMASK                                 0xff
#define SDP_DB18_R_DP_ENCODER1_P1_FLDMASK_POS                             0
#define SDP_DB18_R_DP_ENCODER1_P1_FLDMASK_LEN                             8

#define SDP_DB19_R_DP_ENCODER1_P1_FLDMASK                                 0xff00
#define SDP_DB19_R_DP_ENCODER1_P1_FLDMASK_POS                             8
#define SDP_DB19_R_DP_ENCODER1_P1_FLDMASK_LEN                             8

#define REG_3C68_DP_ENCODER1_P1 (0x3C68)
#define SDP_DB20_R_DP_ENCODER1_P1_FLDMASK                                 0xff
#define SDP_DB20_R_DP_ENCODER1_P1_FLDMASK_POS                             0
#define SDP_DB20_R_DP_ENCODER1_P1_FLDMASK_LEN                             8

#define SDP_DB21_R_DP_ENCODER1_P1_FLDMASK                                 0xff00
#define SDP_DB21_R_DP_ENCODER1_P1_FLDMASK_POS                             8
#define SDP_DB21_R_DP_ENCODER1_P1_FLDMASK_LEN                             8

#define REG_3C6C_DP_ENCODER1_P1 (0x3C6C)
#define SDP_DB22_R_DP_ENCODER1_P1_FLDMASK                                 0xff
#define SDP_DB22_R_DP_ENCODER1_P1_FLDMASK_POS                             0
#define SDP_DB22_R_DP_ENCODER1_P1_FLDMASK_LEN                             8

#define SDP_DB23_R_DP_ENCODER1_P1_FLDMASK                                 0xff00
#define SDP_DB23_R_DP_ENCODER1_P1_FLDMASK_POS                             8
#define SDP_DB23_R_DP_ENCODER1_P1_FLDMASK_LEN                             8

#define REG_3C70_DP_ENCODER1_P1 (0x3C70)
#define SDP_DB24_R_DP_ENCODER1_P1_FLDMASK                                 0xff
#define SDP_DB24_R_DP_ENCODER1_P1_FLDMASK_POS                             0
#define SDP_DB24_R_DP_ENCODER1_P1_FLDMASK_LEN                             8

#define SDP_DB25_R_DP_ENCODER1_P1_FLDMASK                                 0xff00
#define SDP_DB25_R_DP_ENCODER1_P1_FLDMASK_POS                             8
#define SDP_DB25_R_DP_ENCODER1_P1_FLDMASK_LEN                             8

#define REG_3C74_DP_ENCODER1_P1 (0x3C74)
#define SDP_DB26_R_DP_ENCODER1_P1_FLDMASK                                 0xff
#define SDP_DB26_R_DP_ENCODER1_P1_FLDMASK_POS                             0
#define SDP_DB26_R_DP_ENCODER1_P1_FLDMASK_LEN                             8

#define SDP_DB27_R_DP_ENCODER1_P1_FLDMASK                                 0xff00
#define SDP_DB27_R_DP_ENCODER1_P1_FLDMASK_POS                             8
#define SDP_DB27_R_DP_ENCODER1_P1_FLDMASK_LEN                             8

#define REG_3C78_DP_ENCODER1_P1 (0x3C78)
#define SDP_DB28_R_DP_ENCODER1_P1_FLDMASK                                 0xff
#define SDP_DB28_R_DP_ENCODER1_P1_FLDMASK_POS                             0
#define SDP_DB28_R_DP_ENCODER1_P1_FLDMASK_LEN                             8

#define SDP_DB29_R_DP_ENCODER1_P1_FLDMASK                                 0xff00
#define SDP_DB29_R_DP_ENCODER1_P1_FLDMASK_POS                             8
#define SDP_DB29_R_DP_ENCODER1_P1_FLDMASK_LEN                             8

#define REG_3C7C_DP_ENCODER1_P1 (0x3C7C)
#define SDP_DB30_R_DP_ENCODER1_P1_FLDMASK                                 0xff
#define SDP_DB30_R_DP_ENCODER1_P1_FLDMASK_POS                             0
#define SDP_DB30_R_DP_ENCODER1_P1_FLDMASK_LEN                             8

#define SDP_DB31_R_DP_ENCODER1_P1_FLDMASK                                 0xff00
#define SDP_DB31_R_DP_ENCODER1_P1_FLDMASK_POS                             8
#define SDP_DB31_R_DP_ENCODER1_P1_FLDMASK_LEN                             8

#define REG_3C80_DP_ENCODER1_P1 (0x3C80)
#define SDP_PACKET_TYPE_DP_ENCODER1_P1_FLDMASK                            0x1f
#define SDP_PACKET_TYPE_DP_ENCODER1_P1_FLDMASK_POS                        0
#define SDP_PACKET_TYPE_DP_ENCODER1_P1_FLDMASK_LEN                        5

#define SDP_PACKET_W_DP_ENCODER1_P1_FLDMASK                               0x20
#define SDP_PACKET_W_DP_ENCODER1_P1_FLDMASK_POS                           5
#define SDP_PACKET_W_DP_ENCODER1_P1_FLDMASK_LEN                           1

#define SDP_PACKET_R_DP_ENCODER1_P1_FLDMASK                               0x40
#define SDP_PACKET_R_DP_ENCODER1_P1_FLDMASK_POS                           6
#define SDP_PACKET_R_DP_ENCODER1_P1_FLDMASK_LEN                           1

#define REG_3C84_DP_ENCODER1_P1 (0x3C84)
#define MN_COMPRESSED_RATIO_EN_DP_ENCODER1_P1_FLDMASK                     0x1
#define MN_COMPRESSED_RATIO_EN_DP_ENCODER1_P1_FLDMASK_POS                 0
#define MN_COMPRESSED_RATIO_EN_DP_ENCODER1_P1_FLDMASK_LEN                 1

#define MN_GATED_BY_PSR_ACTIVE_EN_DP_ENCODER1_P1_FLDMASK                  0x2
#define MN_GATED_BY_PSR_ACTIVE_EN_DP_ENCODER1_P1_FLDMASK_POS              1
#define MN_GATED_BY_PSR_ACTIVE_EN_DP_ENCODER1_P1_FLDMASK_LEN              1

#define MN_COMPRESSED_RATIO_INT_DP_ENCODER1_P1_FLDMASK                    0x70
#define MN_COMPRESSED_RATIO_INT_DP_ENCODER1_P1_FLDMASK_POS                4
#define MN_COMPRESSED_RATIO_INT_DP_ENCODER1_P1_FLDMASK_LEN                3

#define PSR_PWR_CTRL_RESET_SW_DP_ENCODER1_P1_FLDMASK                      0x80
#define PSR_PWR_CTRL_RESET_SW_DP_ENCODER1_P1_FLDMASK_POS                  7
#define PSR_PWR_CTRL_RESET_SW_DP_ENCODER1_P1_FLDMASK_LEN                  1

#define PSR_SDP_RESET_SW_DP_ENCODER1_P1_FLDMASK                           0x100
#define PSR_SDP_RESET_SW_DP_ENCODER1_P1_FLDMASK_POS                       8
#define PSR_SDP_RESET_SW_DP_ENCODER1_P1_FLDMASK_LEN                       1

#define TIMING_GEN_RESET_SW_DP_ENCODER1_P1_FLDMASK                        0x200
#define TIMING_GEN_RESET_SW_DP_ENCODER1_P1_FLDMASK_POS                    9
#define TIMING_GEN_RESET_SW_DP_ENCODER1_P1_FLDMASK_LEN                    1

#define TIMING_DETECT_RESET_SW_DP_ENCODER1_P1_FLDMASK                     0x400
#define TIMING_DETECT_RESET_SW_DP_ENCODER1_P1_FLDMASK_POS                 10
#define TIMING_DETECT_RESET_SW_DP_ENCODER1_P1_FLDMASK_LEN                 1

#define DSC_PACKER_RESET_SW_DP_ENCODER1_P1_FLDMASK                        0x800
#define DSC_PACKER_RESET_SW_DP_ENCODER1_P1_FLDMASK_POS                    11
#define DSC_PACKER_RESET_SW_DP_ENCODER1_P1_FLDMASK_LEN                    1

#define CRC_RESET_SW_DP_ENCODER1_P1_FLDMASK                               0x1000
#define CRC_RESET_SW_DP_ENCODER1_P1_FLDMASK_POS                           12
#define CRC_RESET_SW_DP_ENCODER1_P1_FLDMASK_LEN                           1

#define FRAME_SYNC_RESET_SW_DP_ENCODER1_P1_FLDMASK                        0x2000
#define FRAME_SYNC_RESET_SW_DP_ENCODER1_P1_FLDMASK_POS                    13
#define FRAME_SYNC_RESET_SW_DP_ENCODER1_P1_FLDMASK_LEN                    1

#define HBLANK_FOR_SDP_RESET_SW_DP_ENCODER1_P1_FLDMASK                    0x4000
#define HBLANK_FOR_SDP_RESET_SW_DP_ENCODER1_P1_FLDMASK_POS                14
#define HBLANK_FOR_SDP_RESET_SW_DP_ENCODER1_P1_FLDMASK_LEN                1

#define MN_GEN_FOR_MSA_RESET_SW_DP_ENCODER1_P1_FLDMASK                    0x8000
#define MN_GEN_FOR_MSA_RESET_SW_DP_ENCODER1_P1_FLDMASK_POS                15
#define MN_GEN_FOR_MSA_RESET_SW_DP_ENCODER1_P1_FLDMASK_LEN                1

#define REG_3C88_DP_ENCODER1_P1 (0x3C88)
#define MN_COMPRESSED_RATIO_DENOM_DP_ENCODER1_P1_FLDMASK                  0x7f
#define MN_COMPRESSED_RATIO_DENOM_DP_ENCODER1_P1_FLDMASK_POS              0
#define MN_COMPRESSED_RATIO_DENOM_DP_ENCODER1_P1_FLDMASK_LEN              7

#define MN_COMPRESSED_RATIO_NUMER_DP_ENCODER1_P1_FLDMASK                  0x7f00
#define MN_COMPRESSED_RATIO_NUMER_DP_ENCODER1_P1_FLDMASK_POS              8
#define MN_COMPRESSED_RATIO_NUMER_DP_ENCODER1_P1_FLDMASK_LEN              7

#define REG_3C8C_DP_ENCODER1_P1 (0x3C8C)
#define VSC_SW_HW_SEL_VESA_DP_ENCODER1_P1_FLDMASK                         0x1
#define VSC_SW_HW_SEL_VESA_DP_ENCODER1_P1_FLDMASK_POS                     0
#define VSC_SW_HW_SEL_VESA_DP_ENCODER1_P1_FLDMASK_LEN                     1

#define VSC_SRAM_HW_RST_VESA_DP_ENCODER1_P1_FLDMASK                       0x2
#define VSC_SRAM_HW_RST_VESA_DP_ENCODER1_P1_FLDMASK_POS                   1
#define VSC_SRAM_HW_RST_VESA_DP_ENCODER1_P1_FLDMASK_LEN                   1

#define VSC_SRAM_SW_RST_VESA_DP_ENCODER1_P1_FLDMASK                       0x4
#define VSC_SRAM_SW_RST_VESA_DP_ENCODER1_P1_FLDMASK_POS                   2
#define VSC_SRAM_SW_RST_VESA_DP_ENCODER1_P1_FLDMASK_LEN                   1

#define VSC_SRAM_HW_EMPTY_VESA_DP_ENCODER1_P1_FLDMASK                     0x8
#define VSC_SRAM_HW_EMPTY_VESA_DP_ENCODER1_P1_FLDMASK_POS                 3
#define VSC_SRAM_HW_EMPTY_VESA_DP_ENCODER1_P1_FLDMASK_LEN                 1

#define VSC_SRAM_HW_FULL_VESA_DP_ENCODER1_P1_FLDMASK                      0x10
#define VSC_SRAM_HW_FULL_VESA_DP_ENCODER1_P1_FLDMASK_POS                  4
#define VSC_SRAM_HW_FULL_VESA_DP_ENCODER1_P1_FLDMASK_LEN                  1

#define VSC_SRAM_HW_FULL_CLR_VESA_DP_ENCODER1_P1_FLDMASK                  0x20
#define VSC_SRAM_HW_FULL_CLR_VESA_DP_ENCODER1_P1_FLDMASK_POS              5
#define VSC_SRAM_HW_FULL_CLR_VESA_DP_ENCODER1_P1_FLDMASK_LEN              1

#define VSC_DATA_TOGGLE_VESA_DP_ENCODER1_P1_FLDMASK                       0x40
#define VSC_DATA_TOGGLE_VESA_DP_ENCODER1_P1_FLDMASK_POS                   6
#define VSC_DATA_TOGGLE_VESA_DP_ENCODER1_P1_FLDMASK_LEN                   1

#define VSC_DATA_RDY_VESA_DP_ENCODER1_P1_FLDMASK                          0x80
#define VSC_DATA_RDY_VESA_DP_ENCODER1_P1_FLDMASK_POS                      7
#define VSC_DATA_RDY_VESA_DP_ENCODER1_P1_FLDMASK_LEN                      1

#define VSC_SRAM_SW_EMPTY_VESA_DP_ENCODER1_P1_FLDMASK                     0x100
#define VSC_SRAM_SW_EMPTY_VESA_DP_ENCODER1_P1_FLDMASK_POS                 8
#define VSC_SRAM_SW_EMPTY_VESA_DP_ENCODER1_P1_FLDMASK_LEN                 1

#define REG_3C90_DP_ENCODER1_P1 (0x3C90)
#define VSC_DATA_BYTE0_VESA_DP_ENCODER1_P1_FLDMASK                        0xff
#define VSC_DATA_BYTE0_VESA_DP_ENCODER1_P1_FLDMASK_POS                    0
#define VSC_DATA_BYTE0_VESA_DP_ENCODER1_P1_FLDMASK_LEN                    8

#define VSC_DATA_BYTE1_VESA_DP_ENCODER1_P1_FLDMASK                        0xff00
#define VSC_DATA_BYTE1_VESA_DP_ENCODER1_P1_FLDMASK_POS                    8
#define VSC_DATA_BYTE1_VESA_DP_ENCODER1_P1_FLDMASK_LEN                    8

#define REG_3C94_DP_ENCODER1_P1 (0x3C94)
#define VSC_DATA_BYTE2_VESA_DP_ENCODER1_P1_FLDMASK                        0xff
#define VSC_DATA_BYTE2_VESA_DP_ENCODER1_P1_FLDMASK_POS                    0
#define VSC_DATA_BYTE2_VESA_DP_ENCODER1_P1_FLDMASK_LEN                    8

#define VSC_DATA_BYTE3_VESA_DP_ENCODER1_P1_FLDMASK                        0xff00
#define VSC_DATA_BYTE3_VESA_DP_ENCODER1_P1_FLDMASK_POS                    8
#define VSC_DATA_BYTE3_VESA_DP_ENCODER1_P1_FLDMASK_LEN                    8

#define REG_3C98_DP_ENCODER1_P1 (0x3C98)
#define VSC_DATA_BYTE4_VESA_DP_ENCODER1_P1_FLDMASK                        0xff
#define VSC_DATA_BYTE4_VESA_DP_ENCODER1_P1_FLDMASK_POS                    0
#define VSC_DATA_BYTE4_VESA_DP_ENCODER1_P1_FLDMASK_LEN                    8

#define VSC_DATA_BYTE5_VESA_DP_ENCODER1_P1_FLDMASK                        0xff00
#define VSC_DATA_BYTE5_VESA_DP_ENCODER1_P1_FLDMASK_POS                    8
#define VSC_DATA_BYTE5_VESA_DP_ENCODER1_P1_FLDMASK_LEN                    8

#define REG_3C9C_DP_ENCODER1_P1 (0x3C9C)
#define VSC_DATA_BYTE6_VESA_DP_ENCODER1_P1_FLDMASK                        0xff
#define VSC_DATA_BYTE6_VESA_DP_ENCODER1_P1_FLDMASK_POS                    0
#define VSC_DATA_BYTE6_VESA_DP_ENCODER1_P1_FLDMASK_LEN                    8

#define VSC_DATA_BYTE7_VESA_DP_ENCODER1_P1_FLDMASK                        0xff00
#define VSC_DATA_BYTE7_VESA_DP_ENCODER1_P1_FLDMASK_POS                    8
#define VSC_DATA_BYTE7_VESA_DP_ENCODER1_P1_FLDMASK_LEN                    8

#define REG_3CA0_DP_ENCODER1_P1 (0x3CA0)
#define VSC_SW_HW_SEL_CEA_DP_ENCODER1_P1_FLDMASK                          0x1
#define VSC_SW_HW_SEL_CEA_DP_ENCODER1_P1_FLDMASK_POS                      0
#define VSC_SW_HW_SEL_CEA_DP_ENCODER1_P1_FLDMASK_LEN                      1

#define VSC_SRAM_HW_RST_CEA_DP_ENCODER1_P1_FLDMASK                        0x2
#define VSC_SRAM_HW_RST_CEA_DP_ENCODER1_P1_FLDMASK_POS                    1
#define VSC_SRAM_HW_RST_CEA_DP_ENCODER1_P1_FLDMASK_LEN                    1

#define VSC_SRAM_SW_RST_CEA_DP_ENCODER1_P1_FLDMASK                        0x4
#define VSC_SRAM_SW_RST_CEA_DP_ENCODER1_P1_FLDMASK_POS                    2
#define VSC_SRAM_SW_RST_CEA_DP_ENCODER1_P1_FLDMASK_LEN                    1

#define VSC_SRAM_HW_EMPTY_CEA_DP_ENCODER1_P1_FLDMASK                      0x8
#define VSC_SRAM_HW_EMPTY_CEA_DP_ENCODER1_P1_FLDMASK_POS                  3
#define VSC_SRAM_HW_EMPTY_CEA_DP_ENCODER1_P1_FLDMASK_LEN                  1

#define VSC_SRAM_HW_FULL_CEA_DP_ENCODER1_P1_FLDMASK                       0x10
#define VSC_SRAM_HW_FULL_CEA_DP_ENCODER1_P1_FLDMASK_POS                   4
#define VSC_SRAM_HW_FULL_CEA_DP_ENCODER1_P1_FLDMASK_LEN                   1

#define VSC_SRAM_HW_FULL_CLR_CEA_DP_ENCODER1_P1_FLDMASK                   0x20
#define VSC_SRAM_HW_FULL_CLR_CEA_DP_ENCODER1_P1_FLDMASK_POS               5
#define VSC_SRAM_HW_FULL_CLR_CEA_DP_ENCODER1_P1_FLDMASK_LEN               1

#define VSC_DATA_TOGGLE_CEA_DP_ENCODER1_P1_FLDMASK                        0x40
#define VSC_DATA_TOGGLE_CEA_DP_ENCODER1_P1_FLDMASK_POS                    6
#define VSC_DATA_TOGGLE_CEA_DP_ENCODER1_P1_FLDMASK_LEN                    1

#define VSC_DATA_RDY_CEA_DP_ENCODER1_P1_FLDMASK                           0x80
#define VSC_DATA_RDY_CEA_DP_ENCODER1_P1_FLDMASK_POS                       7
#define VSC_DATA_RDY_CEA_DP_ENCODER1_P1_FLDMASK_LEN                       1

#define VSC_SRAM_SW_EMPTY_CEA_DP_ENCODER1_P1_FLDMASK                      0x100
#define VSC_SRAM_SW_EMPTY_CEA_DP_ENCODER1_P1_FLDMASK_POS                  8
#define VSC_SRAM_SW_EMPTY_CEA_DP_ENCODER1_P1_FLDMASK_LEN                  1

#define REG_3CA4_DP_ENCODER1_P1 (0x3CA4)
#define VSC_DATA_BYTE0_CEA_DP_ENCODER1_P1_FLDMASK                         0xff
#define VSC_DATA_BYTE0_CEA_DP_ENCODER1_P1_FLDMASK_POS                     0
#define VSC_DATA_BYTE0_CEA_DP_ENCODER1_P1_FLDMASK_LEN                     8

#define VSC_DATA_BYTE1_CEA_DP_ENCODER1_P1_FLDMASK                         0xff00
#define VSC_DATA_BYTE1_CEA_DP_ENCODER1_P1_FLDMASK_POS                     8
#define VSC_DATA_BYTE1_CEA_DP_ENCODER1_P1_FLDMASK_LEN                     8

#define REG_3CA8_DP_ENCODER1_P1 (0x3CA8)
#define VSC_DATA_BYTE2_CEA_DP_ENCODER1_P1_FLDMASK                         0xff
#define VSC_DATA_BYTE2_CEA_DP_ENCODER1_P1_FLDMASK_POS                     0
#define VSC_DATA_BYTE2_CEA_DP_ENCODER1_P1_FLDMASK_LEN                     8

#define VSC_DATA_BYTE3_CEA_DP_ENCODER1_P1_FLDMASK                         0xff00
#define VSC_DATA_BYTE3_CEA_DP_ENCODER1_P1_FLDMASK_POS                     8
#define VSC_DATA_BYTE3_CEA_DP_ENCODER1_P1_FLDMASK_LEN                     8

#define REG_3CAC_DP_ENCODER1_P1 (0x3CAC)
#define VSC_DATA_BYTE4_CEA_DP_ENCODER1_P1_FLDMASK                         0xff
#define VSC_DATA_BYTE4_CEA_DP_ENCODER1_P1_FLDMASK_POS                     0
#define VSC_DATA_BYTE4_CEA_DP_ENCODER1_P1_FLDMASK_LEN                     8

#define VSC_DATA_BYTE5_CEA_DP_ENCODER1_P1_FLDMASK                         0xff00
#define VSC_DATA_BYTE5_CEA_DP_ENCODER1_P1_FLDMASK_POS                     8
#define VSC_DATA_BYTE5_CEA_DP_ENCODER1_P1_FLDMASK_LEN                     8

#define REG_3CB0_DP_ENCODER1_P1 (0x3CB0)
#define VSC_DATA_BYTE6_CEA_DP_ENCODER1_P1_FLDMASK                         0xff
#define VSC_DATA_BYTE6_CEA_DP_ENCODER1_P1_FLDMASK_POS                     0
#define VSC_DATA_BYTE6_CEA_DP_ENCODER1_P1_FLDMASK_LEN                     8

#define VSC_DATA_BYTE7_CEA_DP_ENCODER1_P1_FLDMASK                         0xff00
#define VSC_DATA_BYTE7_CEA_DP_ENCODER1_P1_FLDMASK_POS                     8
#define VSC_DATA_BYTE7_CEA_DP_ENCODER1_P1_FLDMASK_LEN                     8

#define REG_3CB4_DP_ENCODER1_P1 (0x3CB4)
#define VSC_DATA_SW_CAN_WRITE_VESA_DP_ENCODER1_P1_FLDMASK                 0x1
#define VSC_DATA_SW_CAN_WRITE_VESA_DP_ENCODER1_P1_FLDMASK_POS             0
#define VSC_DATA_SW_CAN_WRITE_VESA_DP_ENCODER1_P1_FLDMASK_LEN             1

#define VSC_DATA_SW_CAN_WRITE_CEA_DP_ENCODER1_P1_FLDMASK                  0x2
#define VSC_DATA_SW_CAN_WRITE_CEA_DP_ENCODER1_P1_FLDMASK_POS              1
#define VSC_DATA_SW_CAN_WRITE_CEA_DP_ENCODER1_P1_FLDMASK_LEN              1

#define VSC_DATA_TRANSMIT_SEL_VESA_DP_ENCODER1_P1_FLDMASK                 0x4
#define VSC_DATA_TRANSMIT_SEL_VESA_DP_ENCODER1_P1_FLDMASK_POS             2
#define VSC_DATA_TRANSMIT_SEL_VESA_DP_ENCODER1_P1_FLDMASK_LEN             1

#define VSC_DATA_TRANSMIT_SEL_CEA_DP_ENCODER1_P1_FLDMASK                  0x8
#define VSC_DATA_TRANSMIT_SEL_CEA_DP_ENCODER1_P1_FLDMASK_POS              3
#define VSC_DATA_TRANSMIT_SEL_CEA_DP_ENCODER1_P1_FLDMASK_LEN              1

#define REG_3CB8_DP_ENCODER1_P1 (0x3CB8)
#define BS2BS_CNT_FEC_MERGE_0_DP_ENCODER1_P1_FLDMASK                      0xffff
#define BS2BS_CNT_FEC_MERGE_0_DP_ENCODER1_P1_FLDMASK_POS                  0
#define BS2BS_CNT_FEC_MERGE_0_DP_ENCODER1_P1_FLDMASK_LEN                  16

#define REG_3CBC_DP_ENCODER1_P1 (0x3CBC)
#define BS2BS_CNT_FEC_MERGE_1_DP_ENCODER1_P1_FLDMASK                      0xff
#define BS2BS_CNT_FEC_MERGE_1_DP_ENCODER1_P1_FLDMASK_POS                  0
#define BS2BS_CNT_FEC_MERGE_1_DP_ENCODER1_P1_FLDMASK_LEN                  8

#define REG_3CC0_DP_ENCODER1_P1 (0x3CC0)
#define IRQ_MASK_DP_ENCODER1_P1_FLDMASK                                   0xffff
#define IRQ_MASK_DP_ENCODER1_P1_FLDMASK_POS                               0
#define IRQ_MASK_DP_ENCODER1_P1_FLDMASK_LEN                               16

#define REG_3CC4_DP_ENCODER1_P1 (0x3CC4)
#define IRQ_CLR_DP_ENCODER1_P1_FLDMASK                                    0xffff
#define IRQ_CLR_DP_ENCODER1_P1_FLDMASK_POS                                0
#define IRQ_CLR_DP_ENCODER1_P1_FLDMASK_LEN                                16

#define REG_3CC8_DP_ENCODER1_P1 (0x3CC8)
#define IRQ_FORCE_DP_ENCODER1_P1_FLDMASK                                  0xffff
#define IRQ_FORCE_DP_ENCODER1_P1_FLDMASK_POS                              0
#define IRQ_FORCE_DP_ENCODER1_P1_FLDMASK_LEN                              16

#define REG_3CCC_DP_ENCODER1_P1 (0x3CCC)
#define IRQ_STATUS_DP_ENCODER1_P1_FLDMASK                                 0xffff
#define IRQ_STATUS_DP_ENCODER1_P1_FLDMASK_POS                             0
#define IRQ_STATUS_DP_ENCODER1_P1_FLDMASK_LEN                             16

#define REG_3CD0_DP_ENCODER1_P1 (0x3CD0)
#define IRQ_FINAL_STATUS_DP_ENCODER1_P1_FLDMASK                           0xffff
#define IRQ_FINAL_STATUS_DP_ENCODER1_P1_FLDMASK_POS                       0
#define IRQ_FINAL_STATUS_DP_ENCODER1_P1_FLDMASK_LEN                       16

#define REG_3CD4_DP_ENCODER1_P1 (0x3CD4)
#define IRQ_MASK_51_DP_ENCODER1_P1_FLDMASK                                0xffff
#define IRQ_MASK_51_DP_ENCODER1_P1_FLDMASK_POS                            0
#define IRQ_MASK_51_DP_ENCODER1_P1_FLDMASK_LEN                            16

#define REG_3CD8_DP_ENCODER1_P1 (0x3CD8)
#define IRQ_CLR_51_DP_ENCODER1_P1_FLDMASK                                 0xffff
#define IRQ_CLR_51_DP_ENCODER1_P1_FLDMASK_POS                             0
#define IRQ_CLR_51_DP_ENCODER1_P1_FLDMASK_LEN                             16

#define REG_3CDC_DP_ENCODER1_P1 (0x3CDC)
#define IRQ_FORCE_51_DP_ENCODER1_P1_FLDMASK                               0xffff
#define IRQ_FORCE_51_DP_ENCODER1_P1_FLDMASK_POS                           0
#define IRQ_FORCE_51_DP_ENCODER1_P1_FLDMASK_LEN                           16

#define REG_3CE0_DP_ENCODER1_P1 (0x3CE0)
#define IRQ_STATUS_51_DP_ENCODER1_P1_FLDMASK                              0xffff
#define IRQ_STATUS_51_DP_ENCODER1_P1_FLDMASK_POS                          0
#define IRQ_STATUS_51_DP_ENCODER1_P1_FLDMASK_LEN                          16

#define REG_3CE4_DP_ENCODER1_P1 (0x3CE4)
#define IRQ_FINAL_STATUS_51_DP_ENCODER1_P1_FLDMASK                        0xffff
#define IRQ_FINAL_STATUS_51_DP_ENCODER1_P1_FLDMASK_POS                    0
#define IRQ_FINAL_STATUS_51_DP_ENCODER1_P1_FLDMASK_LEN                    16

#define REG_3CE8_DP_ENCODER1_P1 (0x3CE8)
#define AUDIO_SRAM_WRITE_ADDR_0_DP_ENCODER1_P1_FLDMASK                    0x7f
#define AUDIO_SRAM_WRITE_ADDR_0_DP_ENCODER1_P1_FLDMASK_POS                0
#define AUDIO_SRAM_WRITE_ADDR_0_DP_ENCODER1_P1_FLDMASK_LEN                7

#define AUDIO_SRAM_WRITE_ADDR_1_DP_ENCODER1_P1_FLDMASK                    0x7f00
#define AUDIO_SRAM_WRITE_ADDR_1_DP_ENCODER1_P1_FLDMASK_POS                8
#define AUDIO_SRAM_WRITE_ADDR_1_DP_ENCODER1_P1_FLDMASK_LEN                7

#define REG_3CEC_DP_ENCODER1_P1 (0x3CEC)
#define AUDIO_SRAM_WRITE_ADDR_2_DP_ENCODER1_P1_FLDMASK                    0x7f
#define AUDIO_SRAM_WRITE_ADDR_2_DP_ENCODER1_P1_FLDMASK_POS                0
#define AUDIO_SRAM_WRITE_ADDR_2_DP_ENCODER1_P1_FLDMASK_LEN                7

#define AUDIO_SRAM_WRITE_ADDR_3_DP_ENCODER1_P1_FLDMASK                    0x7f00
#define AUDIO_SRAM_WRITE_ADDR_3_DP_ENCODER1_P1_FLDMASK_POS                8
#define AUDIO_SRAM_WRITE_ADDR_3_DP_ENCODER1_P1_FLDMASK_LEN                7

#define REG_3CF0_DP_ENCODER1_P1 (0x3CF0)
#define M_CODE_FEC_MERGE_0_DP_ENCODER1_P1_FLDMASK                         0xffff
#define M_CODE_FEC_MERGE_0_DP_ENCODER1_P1_FLDMASK_POS                     0
#define M_CODE_FEC_MERGE_0_DP_ENCODER1_P1_FLDMASK_LEN                     16

#define REG_3CF4_DP_ENCODER1_P1 (0x3CF4)
#define M_CODE_FEC_MERGE_1_DP_ENCODER1_P1_FLDMASK                         0xff
#define M_CODE_FEC_MERGE_1_DP_ENCODER1_P1_FLDMASK_POS                     0
#define M_CODE_FEC_MERGE_1_DP_ENCODER1_P1_FLDMASK_LEN                     8

#define REG_3CF8_DP_ENCODER1_P1 (0x3CF8)
#define MSA_UPDATE_LINE_CNT_THRD_DP_ENCODER1_P1_FLDMASK                   0xff
#define MSA_UPDATE_LINE_CNT_THRD_DP_ENCODER1_P1_FLDMASK_POS               0
#define MSA_UPDATE_LINE_CNT_THRD_DP_ENCODER1_P1_FLDMASK_LEN               8

#define BS2BS_FEC_MODE_DP_ENCODER1_P1_FLDMASK                             0x100
#define BS2BS_FEC_MODE_DP_ENCODER1_P1_FLDMASK_POS                         8
#define BS2BS_FEC_MODE_DP_ENCODER1_P1_FLDMASK_LEN                         1

#define SDP_SPLIT_BUG_FIX_DP_ENCODER1_P1_FLDMASK                          0x200
#define SDP_SPLIT_BUG_FIX_DP_ENCODER1_P1_FLDMASK_POS                      9
#define SDP_SPLIT_BUG_FIX_DP_ENCODER1_P1_FLDMASK_LEN                      1

#define MSA_MUTE_MASK_DP_ENCODER1_P1_FLDMASK                              0x400
#define MSA_MUTE_MASK_DP_ENCODER1_P1_FLDMASK_POS                          10
#define MSA_MUTE_MASK_DP_ENCODER1_P1_FLDMASK_LEN                          1

#define MSA_UPDATE_SEL_DP_ENCODER1_P1_FLDMASK                             0x3000
#define MSA_UPDATE_SEL_DP_ENCODER1_P1_FLDMASK_POS                         12
#define MSA_UPDATE_SEL_DP_ENCODER1_P1_FLDMASK_LEN                         2

#define VIDEO_MUTE_TOGGLE_SEL_DP_ENCODER1_P1_FLDMASK                      0xc000
#define VIDEO_MUTE_TOGGLE_SEL_DP_ENCODER1_P1_FLDMASK_POS                  14
#define VIDEO_MUTE_TOGGLE_SEL_DP_ENCODER1_P1_FLDMASK_LEN                  2

#define REG_3CFC_DP_ENCODER1_P1 (0x3CFC)
#define AUDIO_SAMPLE_PRESENT_CHANNEL_DP_ENCODER1_P1_FLDMASK               0xff
#define AUDIO_SAMPLE_PRESENT_CHANNEL_DP_ENCODER1_P1_FLDMASK_POS           0
#define AUDIO_SAMPLE_PRESENT_CHANNEL_DP_ENCODER1_P1_FLDMASK_LEN           8

#define REG_3D00_DP_ENCODER1_P1 (0x3D00)
#define AUDIO_AFIFO_CNT_SEL_DP_ENCODER1_P1_FLDMASK                        0x1
#define AUDIO_AFIFO_CNT_SEL_DP_ENCODER1_P1_FLDMASK_POS                    0
#define AUDIO_AFIFO_CNT_SEL_DP_ENCODER1_P1_FLDMASK_LEN                    1

#define AUDIO_SRAM_CNT_SEL_DP_ENCODER1_P1_FLDMASK                         0x2
#define AUDIO_SRAM_CNT_SEL_DP_ENCODER1_P1_FLDMASK_POS                     1
#define AUDIO_SRAM_CNT_SEL_DP_ENCODER1_P1_FLDMASK_LEN                     1

#define AUDIO_AFIFO_CNT_DP_ENCODER1_P1_FLDMASK                            0xf0
#define AUDIO_AFIFO_CNT_DP_ENCODER1_P1_FLDMASK_POS                        4
#define AUDIO_AFIFO_CNT_DP_ENCODER1_P1_FLDMASK_LEN                        4

#define VIDEO_AFIFO_RDY_SEL_DP_ENCODER1_P1_FLDMASK                        0x300
#define VIDEO_AFIFO_RDY_SEL_DP_ENCODER1_P1_FLDMASK_POS                    8
#define VIDEO_AFIFO_RDY_SEL_DP_ENCODER1_P1_FLDMASK_LEN                    2

#define REG_3D04_DP_ENCODER1_P1 (0x3D04)
#define AUDIO_SRAM_CNT_DP_ENCODER1_P1_FLDMASK                             0x7f
#define AUDIO_SRAM_CNT_DP_ENCODER1_P1_FLDMASK_POS                         0
#define AUDIO_SRAM_CNT_DP_ENCODER1_P1_FLDMASK_LEN                         7

#define AU_PRTY_REGEN_DP_ENCODER1_P1_FLDMASK                              0x100
#define AU_PRTY_REGEN_DP_ENCODER1_P1_FLDMASK_POS                          8
#define AU_PRTY_REGEN_DP_ENCODER1_P1_FLDMASK_LEN                          1

#define AU_CH_STS_REGEN_DP_ENCODER1_P1_FLDMASK                            0x200
#define AU_CH_STS_REGEN_DP_ENCODER1_P1_FLDMASK_POS                        9
#define AU_CH_STS_REGEN_DP_ENCODER1_P1_FLDMASK_LEN                        1

#define AUDIO_VALIDITY_REGEN_DP_ENCODER1_P1_FLDMASK                       0x400
#define AUDIO_VALIDITY_REGEN_DP_ENCODER1_P1_FLDMASK_POS                   10
#define AUDIO_VALIDITY_REGEN_DP_ENCODER1_P1_FLDMASK_LEN                   1

#define AUDIO_RESERVED_REGEN_DP_ENCODER1_P1_FLDMASK                       0x800
#define AUDIO_RESERVED_REGEN_DP_ENCODER1_P1_FLDMASK_POS                   11
#define AUDIO_RESERVED_REGEN_DP_ENCODER1_P1_FLDMASK_LEN                   1

#define AUDIO_SAMPLE_PRESENT_REGEN_DP_ENCODER1_P1_FLDMASK                 0x1000
#define AUDIO_SAMPLE_PRESENT_REGEN_DP_ENCODER1_P1_FLDMASK_POS             12
#define AUDIO_SAMPLE_PRESENT_REGEN_DP_ENCODER1_P1_FLDMASK_LEN             1

#define REG_3D08_DP_ENCODER1_P1 (0x3D08)
#define MST_RESET_SW_DP_ENCODER1_P1_FLDMASK                               0x1
#define MST_RESET_SW_DP_ENCODER1_P1_FLDMASK_POS                           0
#define MST_RESET_SW_DP_ENCODER1_P1_FLDMASK_LEN                           1

#define DP2P0_ENCODER_EN_DP_ENCODER1_P1_FLDMASK                           0x2
#define DP2P0_ENCODER_EN_DP_ENCODER1_P1_FLDMASK_POS                       1
#define DP2P0_ENCODER_EN_DP_ENCODER1_P1_FLDMASK_LEN                       1

#define DP_MST_EN_DP_ENCODER1_P1_FLDMASK                                  0x4
#define DP_MST_EN_DP_ENCODER1_P1_FLDMASK_POS                              2
#define DP_MST_EN_DP_ENCODER1_P1_FLDMASK_LEN                              1

#define DP2P0_SDP_CRC_EN_DP_ENCODER1_P1_FLDMASK                           0x8
#define DP2P0_SDP_CRC_EN_DP_ENCODER1_P1_FLDMASK_POS                       3
#define DP2P0_SDP_CRC_EN_DP_ENCODER1_P1_FLDMASK_LEN                       1

#define MST_SDP_FIFO_RST_DP_ENCODER1_P1_FLDMASK                           0x10
#define MST_SDP_FIFO_RST_DP_ENCODER1_P1_FLDMASK_POS                       4
#define MST_SDP_FIFO_RST_DP_ENCODER1_P1_FLDMASK_LEN                       1

#define MST_SDP_FIFO_FULL_CLR_DP_ENCODER1_P1_FLDMASK                      0x20
#define MST_SDP_FIFO_FULL_CLR_DP_ENCODER1_P1_FLDMASK_POS                  5
#define MST_SDP_FIFO_FULL_CLR_DP_ENCODER1_P1_FLDMASK_LEN                  1

#define MST_SDP_FIFO_FULL_DP_ENCODER1_P1_FLDMASK                          0x40
#define MST_SDP_FIFO_FULL_DP_ENCODER1_P1_FLDMASK_POS                      6
#define MST_SDP_FIFO_FULL_DP_ENCODER1_P1_FLDMASK_LEN                      1

#define VIDEO_PIXEL0_MUX_DP_ENCODER1_P1_FLDMASK                           0x300
#define VIDEO_PIXEL0_MUX_DP_ENCODER1_P1_FLDMASK_POS                       8
#define VIDEO_PIXEL0_MUX_DP_ENCODER1_P1_FLDMASK_LEN                       2

#define VIDEO_PIXEL1_MUX_DP_ENCODER1_P1_FLDMASK                           0xc00
#define VIDEO_PIXEL1_MUX_DP_ENCODER1_P1_FLDMASK_POS                       10
#define VIDEO_PIXEL1_MUX_DP_ENCODER1_P1_FLDMASK_LEN                       2

#define VIDEO_PIXEL2_MUX_DP_ENCODER1_P1_FLDMASK                           0x3000
#define VIDEO_PIXEL2_MUX_DP_ENCODER1_P1_FLDMASK_POS                       12
#define VIDEO_PIXEL2_MUX_DP_ENCODER1_P1_FLDMASK_LEN                       2

#define VIDEO_PIXEL3_MUX_DP_ENCODER1_P1_FLDMASK                           0xc000
#define VIDEO_PIXEL3_MUX_DP_ENCODER1_P1_FLDMASK_POS                       14
#define VIDEO_PIXEL3_MUX_DP_ENCODER1_P1_FLDMASK_LEN                       2

#define REG_3D0C_DP_ENCODER1_P1 (0x3D0C)
#define SDP_MST_INSERT_CNT_DP_ENCODER1_P1_FLDMASK                         0xfff
#define SDP_MST_INSERT_CNT_DP_ENCODER1_P1_FLDMASK_POS                     0
#define SDP_MST_INSERT_CNT_DP_ENCODER1_P1_FLDMASK_LEN                     12

#define MST_MTP_CNT_VIDEO_MASK_DP_ENCODER1_P1_FLDMASK                     0x1000
#define MST_MTP_CNT_VIDEO_MASK_DP_ENCODER1_P1_FLDMASK_POS                 12
#define MST_MTP_CNT_VIDEO_MASK_DP_ENCODER1_P1_FLDMASK_LEN                 1

#define REG_3D10_DP_ENCODER1_P1 (0x3D10)
#define MST_MTP_SIZE_DP_ENCODER1_P1_FLDMASK                               0x7f
#define MST_MTP_SIZE_DP_ENCODER1_P1_FLDMASK_POS                           0
#define MST_MTP_SIZE_DP_ENCODER1_P1_FLDMASK_LEN                           7

#define MST_TIME_SLOT_DP_ENCODER1_P1_FLDMASK                              0x7f00
#define MST_TIME_SLOT_DP_ENCODER1_P1_FLDMASK_POS                          8
#define MST_TIME_SLOT_DP_ENCODER1_P1_FLDMASK_LEN                          7

#define REG_3D14_DP_ENCODER1_P1 (0x3D14)
#define VIDEO_M_CODE_ADJUST_VALUE_0_DP_ENCODER1_P1_FLDMASK                0xffff
#define VIDEO_M_CODE_ADJUST_VALUE_0_DP_ENCODER1_P1_FLDMASK_POS            0
#define VIDEO_M_CODE_ADJUST_VALUE_0_DP_ENCODER1_P1_FLDMASK_LEN            16

#define REG_3D18_DP_ENCODER1_P1 (0x3D18)
#define VIDEO_M_CODE_ADJUST_VALUE_1_DP_ENCODER1_P1_FLDMASK                0xff
#define VIDEO_M_CODE_ADJUST_VALUE_1_DP_ENCODER1_P1_FLDMASK_POS            0
#define VIDEO_M_CODE_ADJUST_VALUE_1_DP_ENCODER1_P1_FLDMASK_LEN            8

#define VIDEO_M_CODE_ADJUST_DP_ENCODER1_P1_FLDMASK                        0x300
#define VIDEO_M_CODE_ADJUST_DP_ENCODER1_P1_FLDMASK_POS                    8
#define VIDEO_M_CODE_ADJUST_DP_ENCODER1_P1_FLDMASK_LEN                    2

#define REG_3D1C_DP_ENCODER1_P1 (0x3D1C)
#define TDM_AUDIO_DATA_EN_DP_ENCODER1_P1_FLDMASK                          0x1
#define TDM_AUDIO_DATA_EN_DP_ENCODER1_P1_FLDMASK_POS                      0
#define TDM_AUDIO_DATA_EN_DP_ENCODER1_P1_FLDMASK_LEN                      1

#define TDM_AUDIO_RST_DP_ENCODER1_P1_FLDMASK                              0x2
#define TDM_AUDIO_RST_DP_ENCODER1_P1_FLDMASK_POS                          1
#define TDM_AUDIO_RST_DP_ENCODER1_P1_FLDMASK_LEN                          1

#define TDM_AUDIO_DATA_CH_NUM_DP_ENCODER1_P1_FLDMASK                      0x70
#define TDM_AUDIO_DATA_CH_NUM_DP_ENCODER1_P1_FLDMASK_POS                  4
#define TDM_AUDIO_DATA_CH_NUM_DP_ENCODER1_P1_FLDMASK_LEN                  3

#define TDM_AUDIO_DATA_BIT_DP_ENCODER1_P1_FLDMASK                         0x1f00
#define TDM_AUDIO_DATA_BIT_DP_ENCODER1_P1_FLDMASK_POS                     8
#define TDM_AUDIO_DATA_BIT_DP_ENCODER1_P1_FLDMASK_LEN                     5

#define TDM_AUDIO_DATA_SHIFT_DP_ENCODER1_P1_FLDMASK                       0x2000
#define TDM_AUDIO_DATA_SHIFT_DP_ENCODER1_P1_FLDMASK_POS                   13
#define TDM_AUDIO_DATA_SHIFT_DP_ENCODER1_P1_FLDMASK_LEN                   1

#define REG_3D20_DP_ENCODER1_P1 (0x3D20)
#define AUDIO_PATTERN_GEN_DSTB_CNT_THRD_DP_ENCODER1_P1_FLDMASK            0x1ff
#define AUDIO_PATTERN_GEN_DSTB_CNT_THRD_DP_ENCODER1_P1_FLDMASK_POS        0
#define AUDIO_PATTERN_GEN_DSTB_CNT_THRD_DP_ENCODER1_P1_FLDMASK_LEN        9

#define REG_3D24_DP_ENCODER1_P1 (0x3D24)
#define AUDIO_SOURCE_MUX_DP_ENCODER1_P1_FLDMASK                           0x700
#define AUDIO_SOURCE_MUX_DP_ENCODER1_P1_FLDMASK_POS                       8
#define AUDIO_SOURCE_MUX_DP_ENCODER1_P1_FLDMASK_LEN                       3

#define AUDIO_PATTERN_GEN_CH_NUM_DP_ENCODER1_P1_FLDMASK                   0x3000
#define AUDIO_PATTERN_GEN_CH_NUM_DP_ENCODER1_P1_FLDMASK_POS               12
#define AUDIO_PATTERN_GEN_CH_NUM_DP_ENCODER1_P1_FLDMASK_LEN               2

#define AUDIO_PATTERN_GEN_FS_SEL_DP_ENCODER1_P1_FLDMASK                   0xc000
#define AUDIO_PATTERN_GEN_FS_SEL_DP_ENCODER1_P1_FLDMASK_POS               14
#define AUDIO_PATTERN_GEN_FS_SEL_DP_ENCODER1_P1_FLDMASK_LEN               2

#define REG_3D28_DP_ENCODER1_P1 (0x3D28)
#define VSYNC_DETECT_POL_DP_ENCODER1_P1_FLDMASK                           0x1
#define VSYNC_DETECT_POL_DP_ENCODER1_P1_FLDMASK_POS                       0
#define VSYNC_DETECT_POL_DP_ENCODER1_P1_FLDMASK_LEN                       1

#define HSYNC_DETECT_POL_DP_ENCODER1_P1_FLDMASK                           0x2
#define HSYNC_DETECT_POL_DP_ENCODER1_P1_FLDMASK_POS                       1
#define HSYNC_DETECT_POL_DP_ENCODER1_P1_FLDMASK_LEN                       1

#define HTOTAL_DETECT_STABLE_DP_ENCODER1_P1_FLDMASK                       0x4
#define HTOTAL_DETECT_STABLE_DP_ENCODER1_P1_FLDMASK_POS                   2
#define HTOTAL_DETECT_STABLE_DP_ENCODER1_P1_FLDMASK_LEN                   1

#define HDE_DETECT_STABLE_DP_ENCODER1_P1_FLDMASK                          0x8
#define HDE_DETECT_STABLE_DP_ENCODER1_P1_FLDMASK_POS                      3
#define HDE_DETECT_STABLE_DP_ENCODER1_P1_FLDMASK_LEN                      1

#define VIDEO_PIXEL_CLK_CHG_THRD_DP_ENCODER1_P1_FLDMASK                   0xff00
#define VIDEO_PIXEL_CLK_CHG_THRD_DP_ENCODER1_P1_FLDMASK_POS               8
#define VIDEO_PIXEL_CLK_CHG_THRD_DP_ENCODER1_P1_FLDMASK_LEN               8

#define REG_3D2C_DP_ENCODER1_P1 (0x3D2C)
#define VTOTAL_DETECT_DP_ENCODER1_P1_FLDMASK                              0xffff
#define VTOTAL_DETECT_DP_ENCODER1_P1_FLDMASK_POS                          0
#define VTOTAL_DETECT_DP_ENCODER1_P1_FLDMASK_LEN                          16

#define REG_3D30_DP_ENCODER1_P1 (0x3D30)
#define VDE_DETECT_DP_ENCODER1_P1_FLDMASK                                 0xffff
#define VDE_DETECT_DP_ENCODER1_P1_FLDMASK_POS                             0
#define VDE_DETECT_DP_ENCODER1_P1_FLDMASK_LEN                             16

#define REG_3D34_DP_ENCODER1_P1 (0x3D34)
#define HTOTAL_DETECT_DP_ENCODER1_P1_FLDMASK                              0xffff
#define HTOTAL_DETECT_DP_ENCODER1_P1_FLDMASK_POS                          0
#define HTOTAL_DETECT_DP_ENCODER1_P1_FLDMASK_LEN                          16

#define REG_3D38_DP_ENCODER1_P1 (0x3D38)
#define HDE_DETECT_DP_ENCODER1_P1_FLDMASK                                 0xffff
#define HDE_DETECT_DP_ENCODER1_P1_FLDMASK_POS                             0
#define HDE_DETECT_DP_ENCODER1_P1_FLDMASK_LEN                             16

#define REG_3D3C_DP_ENCODER1_P1 (0x3D3C)
#define VIDEO_PIXEL_CLK_CHG_DP_ENCODER1_P1_FLDMASK                        0x1
#define VIDEO_PIXEL_CLK_CHG_DP_ENCODER1_P1_FLDMASK_POS                    0
#define VIDEO_PIXEL_CLK_CHG_DP_ENCODER1_P1_FLDMASK_LEN                    1

#define VIDEO_PIXEL_CLK_CHG_CLR_DP_ENCODER1_P1_FLDMASK                    0x2
#define VIDEO_PIXEL_CLK_CHG_CLR_DP_ENCODER1_P1_FLDMASK_POS                1
#define VIDEO_PIXEL_CLK_CHG_CLR_DP_ENCODER1_P1_FLDMASK_LEN                1

#define VIDEO_HDE_CHG_DP_ENCODER1_P1_FLDMASK                              0x4
#define VIDEO_HDE_CHG_DP_ENCODER1_P1_FLDMASK_POS                          2
#define VIDEO_HDE_CHG_DP_ENCODER1_P1_FLDMASK_LEN                          1

#define VIDEO_HDE_CHG_CLR_DP_ENCODER1_P1_FLDMASK                          0x8
#define VIDEO_HDE_CHG_CLR_DP_ENCODER1_P1_FLDMASK_POS                      3
#define VIDEO_HDE_CHG_CLR_DP_ENCODER1_P1_FLDMASK_LEN                      1

#define VIDEO_HTT_CHG_DP_ENCODER1_P1_FLDMASK                              0x10
#define VIDEO_HTT_CHG_DP_ENCODER1_P1_FLDMASK_POS                          4
#define VIDEO_HTT_CHG_DP_ENCODER1_P1_FLDMASK_LEN                          1

#define VIDEO_HTT_CHG_CLR_DP_ENCODER1_P1_FLDMASK                          0x20
#define VIDEO_HTT_CHG_CLR_DP_ENCODER1_P1_FLDMASK_POS                      5
#define VIDEO_HTT_CHG_CLR_DP_ENCODER1_P1_FLDMASK_LEN                      1

#define VIDEO_VDE_CHG_DP_ENCODER1_P1_FLDMASK                              0x40
#define VIDEO_VDE_CHG_DP_ENCODER1_P1_FLDMASK_POS                          6
#define VIDEO_VDE_CHG_DP_ENCODER1_P1_FLDMASK_LEN                          1

#define VIDEO_VDE_CHG_CLR_DP_ENCODER1_P1_FLDMASK                          0x80
#define VIDEO_VDE_CHG_CLR_DP_ENCODER1_P1_FLDMASK_POS                      7
#define VIDEO_VDE_CHG_CLR_DP_ENCODER1_P1_FLDMASK_LEN                      1

#define VIDEO_VTT_CHG_DP_ENCODER1_P1_FLDMASK                              0x100
#define VIDEO_VTT_CHG_DP_ENCODER1_P1_FLDMASK_POS                          8
#define VIDEO_VTT_CHG_DP_ENCODER1_P1_FLDMASK_LEN                          1

#define VIDEO_VTT_CHG_CLR_DP_ENCODER1_P1_FLDMASK                          0x200
#define VIDEO_VTT_CHG_CLR_DP_ENCODER1_P1_FLDMASK_POS                      9
#define VIDEO_VTT_CHG_CLR_DP_ENCODER1_P1_FLDMASK_LEN                      1

#define REG_3D40_DP_ENCODER1_P1 (0x3D40)
#define BIST_FAIL_VIDEO_L0_DP_ENCODER1_P1_FLDMASK                         0x1
#define BIST_FAIL_VIDEO_L0_DP_ENCODER1_P1_FLDMASK_POS                     0
#define BIST_FAIL_VIDEO_L0_DP_ENCODER1_P1_FLDMASK_LEN                     1

#define BIST_FAIL_VIDEO_L1_DP_ENCODER1_P1_FLDMASK                         0x2
#define BIST_FAIL_VIDEO_L1_DP_ENCODER1_P1_FLDMASK_POS                     1
#define BIST_FAIL_VIDEO_L1_DP_ENCODER1_P1_FLDMASK_LEN                     1

#define BIST_FAIL_VIDEO_L2_DP_ENCODER1_P1_FLDMASK                         0x4
#define BIST_FAIL_VIDEO_L2_DP_ENCODER1_P1_FLDMASK_POS                     2
#define BIST_FAIL_VIDEO_L2_DP_ENCODER1_P1_FLDMASK_LEN                     1

#define BIST_FAIL_VIDEO_L3_DP_ENCODER1_P1_FLDMASK                         0x8
#define BIST_FAIL_VIDEO_L3_DP_ENCODER1_P1_FLDMASK_POS                     3
#define BIST_FAIL_VIDEO_L3_DP_ENCODER1_P1_FLDMASK_LEN                     1

#define BIST_FAIL_AUDIO_L0_DP_ENCODER1_P1_FLDMASK                         0x10
#define BIST_FAIL_AUDIO_L0_DP_ENCODER1_P1_FLDMASK_POS                     4
#define BIST_FAIL_AUDIO_L0_DP_ENCODER1_P1_FLDMASK_LEN                     1

#define BIST_FAIL_AUDIO_L1_DP_ENCODER1_P1_FLDMASK                         0x20
#define BIST_FAIL_AUDIO_L1_DP_ENCODER1_P1_FLDMASK_POS                     5
#define BIST_FAIL_AUDIO_L1_DP_ENCODER1_P1_FLDMASK_LEN                     1

#define BIST_FAIL_AUDIO_L2_DP_ENCODER1_P1_FLDMASK                         0x40
#define BIST_FAIL_AUDIO_L2_DP_ENCODER1_P1_FLDMASK_POS                     6
#define BIST_FAIL_AUDIO_L2_DP_ENCODER1_P1_FLDMASK_LEN                     1

#define BIST_FAIL_AUDIO_L3_DP_ENCODER1_P1_FLDMASK                         0x80
#define BIST_FAIL_AUDIO_L3_DP_ENCODER1_P1_FLDMASK_POS                     7
#define BIST_FAIL_AUDIO_L3_DP_ENCODER1_P1_FLDMASK_LEN                     1

#define BIST_FAIL_VSC_VESA_HW_DP_ENCODER1_P1_FLDMASK                      0x100
#define BIST_FAIL_VSC_VESA_HW_DP_ENCODER1_P1_FLDMASK_POS                  8
#define BIST_FAIL_VSC_VESA_HW_DP_ENCODER1_P1_FLDMASK_LEN                  1

#define BIST_FAIL_VSC_CEA_HW_DP_ENCODER1_P1_FLDMASK                       0x200
#define BIST_FAIL_VSC_CEA_HW_DP_ENCODER1_P1_FLDMASK_POS                   9
#define BIST_FAIL_VSC_CEA_HW_DP_ENCODER1_P1_FLDMASK_LEN                   1

#define BIST_FAIL_VSC_VESA_SW_DP_ENCODER1_P1_FLDMASK                      0x400
#define BIST_FAIL_VSC_VESA_SW_DP_ENCODER1_P1_FLDMASK_POS                  10
#define BIST_FAIL_VSC_VESA_SW_DP_ENCODER1_P1_FLDMASK_LEN                  1

#define BIST_FAIL_VSC_CEA_SW_DP_ENCODER1_P1_FLDMASK                       0x800
#define BIST_FAIL_VSC_CEA_SW_DP_ENCODER1_P1_FLDMASK_POS                   11
#define BIST_FAIL_VSC_CEA_SW_DP_ENCODER1_P1_FLDMASK_LEN                   1

#define LR_FIELD_SYNC_SEL_DP_ENCODER1_P1_FLDMASK                          0x7000
#define LR_FIELD_SYNC_SEL_DP_ENCODER1_P1_FLDMASK_POS                      12
#define LR_FIELD_SYNC_SEL_DP_ENCODER1_P1_FLDMASK_LEN                      3

#define REG_3D44_DP_ENCODER1_P1 (0x3D44)
#define ADS_HW_BYPASS_MASK_DP_ENCODER1_P1_FLDMASK                         0x1
#define ADS_HW_BYPASS_MASK_DP_ENCODER1_P1_FLDMASK_POS                     0
#define ADS_HW_BYPASS_MASK_DP_ENCODER1_P1_FLDMASK_LEN                     1

#define EXT_HW_BYPASS_MASK_DP_ENCODER1_P1_FLDMASK                         0x2
#define EXT_HW_BYPASS_MASK_DP_ENCODER1_P1_FLDMASK_POS                     1
#define EXT_HW_BYPASS_MASK_DP_ENCODER1_P1_FLDMASK_LEN                     1

#define ISRC_HW_BYPASS_MASK_DP_ENCODER1_P1_FLDMASK                        0x4
#define ISRC_HW_BYPASS_MASK_DP_ENCODER1_P1_FLDMASK_POS                    2
#define ISRC_HW_BYPASS_MASK_DP_ENCODER1_P1_FLDMASK_LEN                    1

#define VSP_HW_BYPASS_MASK_DP_ENCODER1_P1_FLDMASK                         0x8
#define VSP_HW_BYPASS_MASK_DP_ENCODER1_P1_FLDMASK_POS                     3
#define VSP_HW_BYPASS_MASK_DP_ENCODER1_P1_FLDMASK_LEN                     1

#define AVI_HW_BYPASS_MASK_DP_ENCODER1_P1_FLDMASK                         0x10
#define AVI_HW_BYPASS_MASK_DP_ENCODER1_P1_FLDMASK_POS                     4
#define AVI_HW_BYPASS_MASK_DP_ENCODER1_P1_FLDMASK_LEN                     1

#define AUI_HW_BYPASS_MASK_DP_ENCODER1_P1_FLDMASK                         0x20
#define AUI_HW_BYPASS_MASK_DP_ENCODER1_P1_FLDMASK_POS                     5
#define AUI_HW_BYPASS_MASK_DP_ENCODER1_P1_FLDMASK_LEN                     1

#define MPEG_HW_BYPASS_MASK_DP_ENCODER1_P1_FLDMASK                        0x40
#define MPEG_HW_BYPASS_MASK_DP_ENCODER1_P1_FLDMASK_POS                    6
#define MPEG_HW_BYPASS_MASK_DP_ENCODER1_P1_FLDMASK_LEN                    1

#define NTSC_HW_BYPASS_MASK_DP_ENCODER1_P1_FLDMASK                        0x80
#define NTSC_HW_BYPASS_MASK_DP_ENCODER1_P1_FLDMASK_POS                    7
#define NTSC_HW_BYPASS_MASK_DP_ENCODER1_P1_FLDMASK_LEN                    1

#define ARVR_HW_BYPASS_MASK_DP_ENCODER1_P1_FLDMASK                        0x100
#define ARVR_HW_BYPASS_MASK_DP_ENCODER1_P1_FLDMASK_POS                    8
#define ARVR_HW_BYPASS_MASK_DP_ENCODER1_P1_FLDMASK_LEN                    1

#define REG_3D54_DP_ENCODER1_P1 (0x3D54)
#define DP_S2P_LAUNCH_CFG_DP_ENCODER1_P1_FLDMASK                          0x7f
#define DP_S2P_LAUNCH_CFG_DP_ENCODER1_P1_FLDMASK_POS                      0
#define DP_S2P_LAUNCH_CFG_DP_ENCODER1_P1_FLDMASK_LEN                      7

#define AUDIO_HAYDN_EN_FORCE_DP_ENCODER1_P1_FLDMASK                       0x1000
#define AUDIO_HAYDN_EN_FORCE_DP_ENCODER1_P1_FLDMASK_POS                   12
#define AUDIO_HAYDN_EN_FORCE_DP_ENCODER1_P1_FLDMASK_LEN                   1

#define AUDIO_HAYDN_FORMAT_DP_ENCODER1_P1_FLDMASK                         0xf00
#define AUDIO_HAYDN_FORMAT_DP_ENCODER1_P1_FLDMASK_POS                     8
#define AUDIO_HAYDN_FORMAT_DP_ENCODER1_P1_FLDMASK_LEN                     4

#define REG_3D58_DP_ENCODER1_P1 (0x3D58)
#define TU_SIZE_DP_ENCODER1_P1_FLDMASK                                    0x7f
#define TU_SIZE_DP_ENCODER1_P1_FLDMASK_POS                                0
#define TU_SIZE_DP_ENCODER1_P1_FLDMASK_LEN                                7

#define TU_CALC_SW_DP_ENCODER1_P1_FLDMASK                                 0x80
#define TU_CALC_SW_DP_ENCODER1_P1_FLDMASK_POS                             7
#define TU_CALC_SW_DP_ENCODER1_P1_FLDMASK_LEN                             1

#define REG_3D5C_DP_ENCODER1_P1 (0x3D5C)
#define SYMBOL_DATA_PER_TU_SW_0_DP_ENCODER1_P1_FLDMASK                    0xffff
#define SYMBOL_DATA_PER_TU_SW_0_DP_ENCODER1_P1_FLDMASK_POS                0
#define SYMBOL_DATA_PER_TU_SW_0_DP_ENCODER1_P1_FLDMASK_LEN                16

#define REG_3D60_DP_ENCODER1_P1 (0x3D60)
#define SYMBOL_DATA_PER_TU_SW_1_DP_ENCODER1_P1_FLDMASK                    0x7fff
#define SYMBOL_DATA_PER_TU_SW_1_DP_ENCODER1_P1_FLDMASK_POS                0
#define SYMBOL_DATA_PER_TU_SW_1_DP_ENCODER1_P1_FLDMASK_LEN                15

#define REG_3D64_DP_ENCODER1_P1 (0x3D64)
#define SDP_DOWN_CNT_INIT_IN_HBLANK_DP_ENCODER1_P1_FLDMASK                0xfff
#define SDP_DOWN_CNT_INIT_IN_HBLANK_DP_ENCODER1_P1_FLDMASK_POS            0
#define SDP_DOWN_CNT_INIT_IN_HBLANK_DP_ENCODER1_P1_FLDMASK_LEN            12

#define FIFO_READ_START_POINT_DP_ENCODER1_P1_FLDMASK                      0xf000
#define FIFO_READ_START_POINT_DP_ENCODER1_P1_FLDMASK_POS                  12
#define FIFO_READ_START_POINT_DP_ENCODER1_P1_FLDMASK_LEN                  4

#define REG_3D68_DP_ENCODER1_P1 (0x3D68)
#define VIDEO_SRAM_FIFO_CNT_RESET_SEL_DP_ENCODER1_P1_FLDMASK              0x3
#define VIDEO_SRAM_FIFO_CNT_RESET_SEL_DP_ENCODER1_P1_FLDMASK_POS          0
#define VIDEO_SRAM_FIFO_CNT_RESET_SEL_DP_ENCODER1_P1_FLDMASK_LEN          2

#define VIDEO_STABLE_EN_DP_ENCODER1_P1_FLDMASK                            0x4
#define VIDEO_STABLE_EN_DP_ENCODER1_P1_FLDMASK_POS                        2
#define VIDEO_STABLE_EN_DP_ENCODER1_P1_FLDMASK_LEN                        1

#define VIDEO_STABLE_CNT_THRD_DP_ENCODER1_P1_FLDMASK                      0xf0
#define VIDEO_STABLE_CNT_THRD_DP_ENCODER1_P1_FLDMASK_POS                  4
#define VIDEO_STABLE_CNT_THRD_DP_ENCODER1_P1_FLDMASK_LEN                  4

#define SDP_DP13_EN_DP_ENCODER1_P1_FLDMASK                                0x100
#define SDP_DP13_EN_DP_ENCODER1_P1_FLDMASK_POS                            8
#define SDP_DP13_EN_DP_ENCODER1_P1_FLDMASK_LEN                            1

#define BS2BS_MODE_DP_ENCODER1_P1_FLDMASK                                 0x7000
#define BS2BS_MODE_DP_ENCODER1_P1_FLDMASK_POS                             12
#define BS2BS_MODE_DP_ENCODER1_P1_FLDMASK_LEN                             3

#define BS_FOLLOW_SEL_DP_ENCODER1_P1_FLDMASK                              0x8000
#define BS_FOLLOW_SEL_DP_ENCODER1_P1_FLDMASK_POS                          15
#define BS_FOLLOW_SEL_DP_ENCODER1_P1_FLDMASK_LEN                          1

#define REG_3D6C_DP_ENCODER1_P1 (0x3D6C)
#define DSC_EN_DP_ENCODER1_P1_FLDMASK                                     0x1
#define DSC_EN_DP_ENCODER1_P1_FLDMASK_POS                                 0
#define DSC_EN_DP_ENCODER1_P1_FLDMASK_LEN                                 1

#define DSC_BYTE_SWAP_DP_ENCODER1_P1_FLDMASK                              0x2
#define DSC_BYTE_SWAP_DP_ENCODER1_P1_FLDMASK_POS                          1
#define DSC_BYTE_SWAP_DP_ENCODER1_P1_FLDMASK_LEN                          1

#define DSC_SLICE_NUM_DP_ENCODER1_P1_FLDMASK                              0xf0
#define DSC_SLICE_NUM_DP_ENCODER1_P1_FLDMASK_POS                          4
#define DSC_SLICE_NUM_DP_ENCODER1_P1_FLDMASK_LEN                          4

#define DSC_CHUNK_REMAINDER_DP_ENCODER1_P1_FLDMASK                        0xf00
#define DSC_CHUNK_REMAINDER_DP_ENCODER1_P1_FLDMASK_POS                    8
#define DSC_CHUNK_REMAINDER_DP_ENCODER1_P1_FLDMASK_LEN                    4

#define REG_3D70_DP_ENCODER1_P1 (0x3D70)
#define DSC_CHUNK_NUM_DP_ENCODER1_P1_FLDMASK                              0xffff
#define DSC_CHUNK_NUM_DP_ENCODER1_P1_FLDMASK_POS                          0
#define DSC_CHUNK_NUM_DP_ENCODER1_P1_FLDMASK_LEN                          16

#define REG_3D74_DP_ENCODER1_P1 (0x3D74)
#define SDP_DOWN_ASP_CNT_INIT_DP_ENCODER1_P1_FLDMASK                      0xfff
#define SDP_DOWN_ASP_CNT_INIT_DP_ENCODER1_P1_FLDMASK_POS                  0
#define SDP_DOWN_ASP_CNT_INIT_DP_ENCODER1_P1_FLDMASK_LEN                  12

#define SDP_ASP_INSERT_IN_HBLANK_DP_ENCODER1_P1_FLDMASK                   0x1000
#define SDP_ASP_INSERT_IN_HBLANK_DP_ENCODER1_P1_FLDMASK_POS               12
#define SDP_ASP_INSERT_IN_HBLANK_DP_ENCODER1_P1_FLDMASK_LEN               1

#define REG_3D78_DP_ENCODER1_P1 (0x3D78)
#define AUDIO_M_CODE_ADJUST_VALUE_0_DP_ENCODER1_P1_FLDMASK                0xffff
#define AUDIO_M_CODE_ADJUST_VALUE_0_DP_ENCODER1_P1_FLDMASK_POS            0
#define AUDIO_M_CODE_ADJUST_VALUE_0_DP_ENCODER1_P1_FLDMASK_LEN            16

#define REG_3D7C_DP_ENCODER1_P1 (0x3D7C)
#define AUDIO_M_CODE_ADJUST_VALUE_1_DP_ENCODER1_P1_FLDMASK                0xff
#define AUDIO_M_CODE_ADJUST_VALUE_1_DP_ENCODER1_P1_FLDMASK_POS            0
#define AUDIO_M_CODE_ADJUST_VALUE_1_DP_ENCODER1_P1_FLDMASK_LEN            8

#define AUDIO_M_CODE_ADJUST_DP_ENCODER1_P1_FLDMASK                        0x300
#define AUDIO_M_CODE_ADJUST_DP_ENCODER1_P1_FLDMASK_POS                    8
#define AUDIO_M_CODE_ADJUST_DP_ENCODER1_P1_FLDMASK_LEN                    2

#define REG_3D80_DP_ENCODER1_P1 (0x3D80)
#define AUDIO_SAMPLE_RATE_DETECT_MAX_DP_ENCODER1_P1_FLDMASK               0x3ff
#define AUDIO_SAMPLE_RATE_DETECT_MAX_DP_ENCODER1_P1_FLDMASK_POS           0
#define AUDIO_SAMPLE_RATE_DETECT_MAX_DP_ENCODER1_P1_FLDMASK_LEN           10

#define REG_3D84_DP_ENCODER1_P1 (0x3D84)
#define AUDIO_SAMPLE_RATE_DETECT_MIN_DP_ENCODER1_P1_FLDMASK               0x3ff
#define AUDIO_SAMPLE_RATE_DETECT_MIN_DP_ENCODER1_P1_FLDMASK_POS           0
#define AUDIO_SAMPLE_RATE_DETECT_MIN_DP_ENCODER1_P1_FLDMASK_LEN           10

#define REG_3D88_DP_ENCODER1_P1 (0x3D88)
#define XTAL_FREQ_DP_ENCODER1_P1_FLDMASK                                  0xff
#define XTAL_FREQ_DP_ENCODER1_P1_FLDMASK_POS                              0
#define XTAL_FREQ_DP_ENCODER1_P1_FLDMASK_LEN                              8

#define VIDEO_M_CODE_TU_UPDATE_THRD_DP_ENCODER1_P1_FLDMASK                0xff00
#define VIDEO_M_CODE_TU_UPDATE_THRD_DP_ENCODER1_P1_FLDMASK_POS            8
#define VIDEO_M_CODE_TU_UPDATE_THRD_DP_ENCODER1_P1_FLDMASK_LEN            8

#define REG_3D8C_DP_ENCODER1_P1 (0x3D8C)
#define AVI_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK                           0x1
#define AVI_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK_POS                       0
#define AVI_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK_LEN                       1

#define AUI_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK                           0x2
#define AUI_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK_POS                       1
#define AUI_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK_LEN                       1

#define SPD_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK                           0x4
#define SPD_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK_POS                       2
#define SPD_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK_LEN                       1

#define MPEG_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK                          0x8
#define MPEG_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK_POS                      3
#define MPEG_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK_LEN                      1

#define NTSC_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK                          0x10
#define NTSC_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK_POS                      4
#define NTSC_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK_LEN                      1

#define VSP_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK                           0x20
#define VSP_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK_POS                       5
#define VSP_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK_LEN                       1

#define EXT_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK                           0x40
#define EXT_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK_POS                       6
#define EXT_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK_LEN                       1

#define ACM_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK                           0x80
#define ACM_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK_POS                       7
#define ACM_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK_LEN                       1

#define ISRC_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK                          0x100
#define ISRC_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK_POS                      8
#define ISRC_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK_LEN                      1

#define VSC_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK                           0x200
#define VSC_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK_POS                       9
#define VSC_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK_LEN                       1

#define HDR0_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK                          0x400
#define HDR0_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK_POS                      10
#define HDR0_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK_LEN                      1

#define RESERVED_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK                      0x800
#define RESERVED_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK_POS                  11
#define RESERVED_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK_LEN                  1

#define PPS_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK                           0x1000
#define PPS_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK_POS                       12
#define PPS_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK_LEN                       1

#define VSC_EXT_VESA_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK                  0x2000
#define VSC_EXT_VESA_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK_POS              13
#define VSC_EXT_VESA_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK_LEN              1

#define VSC_EXT_CEA_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK                   0x4000
#define VSC_EXT_CEA_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK_POS               14
#define VSC_EXT_CEA_CFG_ONE_TIME_DP_ENCODER1_P1_FLDMASK_LEN               1

#define REG_3D90_DP_ENCODER1_P1 (0x3D90)
#define AVI_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK                       0x1
#define AVI_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK_POS                   0
#define AVI_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK_LEN                   1

#define AUI_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK                       0x2
#define AUI_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK_POS                   1
#define AUI_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK_LEN                   1

#define SPD_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK                       0x4
#define SPD_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK_POS                   2
#define SPD_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK_LEN                   1

#define MPEG_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK                      0x8
#define MPEG_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK_POS                  3
#define MPEG_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK_LEN                  1

#define NTSC_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK                      0x10
#define NTSC_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK_POS                  4
#define NTSC_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK_LEN                  1

#define VSP_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK                       0x20
#define VSP_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK_POS                   5
#define VSP_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK_LEN                   1

#define EXT_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK                       0x40
#define EXT_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK_POS                   6
#define EXT_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK_LEN                   1

#define ACM_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK                       0x80
#define ACM_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK_POS                   7
#define ACM_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK_LEN                   1

#define ISRC_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK                      0x100
#define ISRC_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK_POS                  8
#define ISRC_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK_LEN                  1

#define VSC_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK                       0x200
#define VSC_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK_POS                   9
#define VSC_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK_LEN                   1

#define HDR0_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK                      0x400
#define HDR0_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK_POS                  10
#define HDR0_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK_LEN                  1

#define RESERVED_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK                  0x800
#define RESERVED_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK_POS              11
#define RESERVED_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK_LEN              1

#define PPS_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK                       0x1000
#define PPS_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK_POS                   12
#define PPS_CFG_ONE_TIME_SEL_DP_ENCODER1_P1_FLDMASK_LEN                   1

#define REG_3D94_DP_ENCODER1_P1 (0x3D94)
#define DSC_CONVERT_SRAM_READ_DELAY_DP_ENCODER1_P1_FLDMASK                0x1f
#define DSC_CONVERT_SRAM_READ_DELAY_DP_ENCODER1_P1_FLDMASK_POS            0
#define DSC_CONVERT_SRAM_READ_DELAY_DP_ENCODER1_P1_FLDMASK_LEN            5

#define FORCE_DSC_CONVERT_DP_ENCODER1_P1_FLDMASK                          0x20
#define FORCE_DSC_CONVERT_DP_ENCODER1_P1_FLDMASK_POS                      5
#define FORCE_DSC_CONVERT_DP_ENCODER1_P1_FLDMASK_LEN                      1

#define DSC_PKT_3D_EN_DP_ENCODER1_P1_FLDMASK                              0x40
#define DSC_PKT_3D_EN_DP_ENCODER1_P1_FLDMASK_POS                          6
#define DSC_PKT_3D_EN_DP_ENCODER1_P1_FLDMASK_LEN                          1

#define DSC_INV_PKT_LR_DP_ENCODER1_P1_FLDMASK                             0x80
#define DSC_INV_PKT_LR_DP_ENCODER1_P1_FLDMASK_POS                         7
#define DSC_INV_PKT_LR_DP_ENCODER1_P1_FLDMASK_LEN                         1

#define DSC_DUMMY_SYMBOL_DP_ENCODER1_P1_FLDMASK                           0xff00
#define DSC_DUMMY_SYMBOL_DP_ENCODER1_P1_FLDMASK_POS                       8
#define DSC_DUMMY_SYMBOL_DP_ENCODER1_P1_FLDMASK_LEN                       8

#define REG_3D98_DP_ENCODER1_P1 (0x3D98)
#define DSC_BUFFER_FULL_ERR_DP_ENCODER1_P1_FLDMASK                        0x1
#define DSC_BUFFER_FULL_ERR_DP_ENCODER1_P1_FLDMASK_POS                    0
#define DSC_BUFFER_FULL_ERR_DP_ENCODER1_P1_FLDMASK_LEN                    1

#define CLEAR_DSC_BUFFER_FULL_ERR_DP_ENCODER1_P1_FLDMASK                  0x2
#define CLEAR_DSC_BUFFER_FULL_ERR_DP_ENCODER1_P1_FLDMASK_POS              1
#define CLEAR_DSC_BUFFER_FULL_ERR_DP_ENCODER1_P1_FLDMASK_LEN              1

#define DSC_BUFFER_EMPTY_READ_ERR_DP_ENCODER1_P1_FLDMASK                  0x4
#define DSC_BUFFER_EMPTY_READ_ERR_DP_ENCODER1_P1_FLDMASK_POS              2
#define DSC_BUFFER_EMPTY_READ_ERR_DP_ENCODER1_P1_FLDMASK_LEN              1

#define CLEAR_DSC_BUFFER_EMPTY_READ_ERR_DP_ENCODER1_P1_FLDMASK            0x8
#define CLEAR_DSC_BUFFER_EMPTY_READ_ERR_DP_ENCODER1_P1_FLDMASK_POS        3
#define CLEAR_DSC_BUFFER_EMPTY_READ_ERR_DP_ENCODER1_P1_FLDMASK_LEN        1

#define DSC_CONVERT_REMOVE_DUMMY_EN_DP_ENCODER1_P1_FLDMASK                0x10
#define DSC_CONVERT_REMOVE_DUMMY_EN_DP_ENCODER1_P1_FLDMASK_POS            4
#define DSC_CONVERT_REMOVE_DUMMY_EN_DP_ENCODER1_P1_FLDMASK_LEN            1

#define REG_3D9C_DP_ENCODER1_P1 (0x3D9C)
#define DSC_SRAM_WPTR_DP_ENCODER1_P1_FLDMASK                              0x3f
#define DSC_SRAM_WPTR_DP_ENCODER1_P1_FLDMASK_POS                          0
#define DSC_SRAM_WPTR_DP_ENCODER1_P1_FLDMASK_LEN                          6

#define DSC_SRAM_W_DP_ENCODER1_P1_FLDMASK                                 0x40
#define DSC_SRAM_W_DP_ENCODER1_P1_FLDMASK_POS                             6
#define DSC_SRAM_W_DP_ENCODER1_P1_FLDMASK_LEN                             1

#define DSC_SRAM_FULL_DP_ENCODER1_P1_FLDMASK                              0x80
#define DSC_SRAM_FULL_DP_ENCODER1_P1_FLDMASK_POS                          7
#define DSC_SRAM_FULL_DP_ENCODER1_P1_FLDMASK_LEN                          1

#define DSC_SRAM_RPTR_DP_ENCODER1_P1_FLDMASK                              0x3f00
#define DSC_SRAM_RPTR_DP_ENCODER1_P1_FLDMASK_POS                          8
#define DSC_SRAM_RPTR_DP_ENCODER1_P1_FLDMASK_LEN                          6

#define DSC_SRAM_R_DP_ENCODER1_P1_FLDMASK                                 0x4000
#define DSC_SRAM_R_DP_ENCODER1_P1_FLDMASK_POS                             14
#define DSC_SRAM_R_DP_ENCODER1_P1_FLDMASK_LEN                             1

#define DSC_SRAM_EMPTY_DP_ENCODER1_P1_FLDMASK                             0x8000
#define DSC_SRAM_EMPTY_DP_ENCODER1_P1_FLDMASK_POS                         15
#define DSC_SRAM_EMPTY_DP_ENCODER1_P1_FLDMASK_LEN                         1

#define REG_3DAC_DP_ENCODER1_P1 (0x3DAC)
#define TEST_CRC_R_CR_DP_ENCODER1_P1_FLDMASK                              0xffff
#define TEST_CRC_R_CR_DP_ENCODER1_P1_FLDMASK_POS                          0
#define TEST_CRC_R_CR_DP_ENCODER1_P1_FLDMASK_LEN                          16

#define REG_3DB0_DP_ENCODER1_P1 (0x3DB0)
#define TEST_CRC_G_Y_DP_ENCODER1_P1_FLDMASK                               0xffff
#define TEST_CRC_G_Y_DP_ENCODER1_P1_FLDMASK_POS                           0
#define TEST_CRC_G_Y_DP_ENCODER1_P1_FLDMASK_LEN                           16

#define REG_3DB4_DP_ENCODER1_P1 (0x3DB4)
#define TEST_CRC_B_CB_DP_ENCODER1_P1_FLDMASK                              0xffff
#define TEST_CRC_B_CB_DP_ENCODER1_P1_FLDMASK_POS                          0
#define TEST_CRC_B_CB_DP_ENCODER1_P1_FLDMASK_LEN                          16

#define REG_3DB8_DP_ENCODER1_P1 (0x3DB8)
#define TEST_CRC_WRAP_CNT_DP_ENCODER1_P1_FLDMASK                          0xf
#define TEST_CRC_WRAP_CNT_DP_ENCODER1_P1_FLDMASK_POS                      0
#define TEST_CRC_WRAP_CNT_DP_ENCODER1_P1_FLDMASK_LEN                      4

#define CRC_COLOR_FORMAT_DP_ENCODER1_P1_FLDMASK                           0x1f0
#define CRC_COLOR_FORMAT_DP_ENCODER1_P1_FLDMASK_POS                       4
#define CRC_COLOR_FORMAT_DP_ENCODER1_P1_FLDMASK_LEN                       5

#define CRC_TEST_SINK_START_DP_ENCODER1_P1_FLDMASK                        0x200
#define CRC_TEST_SINK_START_DP_ENCODER1_P1_FLDMASK_POS                    9
#define CRC_TEST_SINK_START_DP_ENCODER1_P1_FLDMASK_LEN                    1

#define REG_3DBC_DP_ENCODER1_P1 (0x3DBC)
#define CRC_TEST_CONFIG_DP_ENCODER1_P1_FLDMASK                            0x1fff
#define CRC_TEST_CONFIG_DP_ENCODER1_P1_FLDMASK_POS                        0
#define CRC_TEST_CONFIG_DP_ENCODER1_P1_FLDMASK_LEN                        13

#define REG_3DC0_DP_ENCODER1_P1 (0x3DC0)
#define VIDEO_TU_VALUE_DP_ENCODER1_P1_FLDMASK                             0x7f
#define VIDEO_TU_VALUE_DP_ENCODER1_P1_FLDMASK_POS                         0
#define VIDEO_TU_VALUE_DP_ENCODER1_P1_FLDMASK_LEN                         7

#define DP_TX_SDP_TESTBUS_SEL_BIT4_DP_ENCODER1_P1_FLDMASK                 0x80
#define DP_TX_SDP_TESTBUS_SEL_BIT4_DP_ENCODER1_P1_FLDMASK_POS             7
#define DP_TX_SDP_TESTBUS_SEL_BIT4_DP_ENCODER1_P1_FLDMASK_LEN             1

#define DP_TX_MIXER_TESTBUS_SEL_DP_ENCODER1_P1_FLDMASK                    0xf00
#define DP_TX_MIXER_TESTBUS_SEL_DP_ENCODER1_P1_FLDMASK_POS                8
#define DP_TX_MIXER_TESTBUS_SEL_DP_ENCODER1_P1_FLDMASK_LEN                4

#define DP_TX_SDP_TESTBUS_SEL_DP_ENCODER1_P1_FLDMASK                      0xf000
#define DP_TX_SDP_TESTBUS_SEL_DP_ENCODER1_P1_FLDMASK_POS                  12
#define DP_TX_SDP_TESTBUS_SEL_DP_ENCODER1_P1_FLDMASK_LEN                  4

#define REG_3DC4_DP_ENCODER1_P1 (0x3DC4)
#define DP_TX_VIDEO_TESTBUS_SEL_DP_ENCODER1_P1_FLDMASK                    0x1f
#define DP_TX_VIDEO_TESTBUS_SEL_DP_ENCODER1_P1_FLDMASK_POS                0
#define DP_TX_VIDEO_TESTBUS_SEL_DP_ENCODER1_P1_FLDMASK_LEN                5

#define DP_TX_ENCODER_TESTBUS_SEL_DP_ENCODER1_P1_FLDMASK                  0x60
#define DP_TX_ENCODER_TESTBUS_SEL_DP_ENCODER1_P1_FLDMASK_POS              5
#define DP_TX_ENCODER_TESTBUS_SEL_DP_ENCODER1_P1_FLDMASK_LEN              2

#define REG_3DC8_DP_ENCODER1_P1 (0x3DC8)
#define VIDEO_M_CODE_READ_0_DP_ENCODER1_P1_FLDMASK                        0xffff
#define VIDEO_M_CODE_READ_0_DP_ENCODER1_P1_FLDMASK_POS                    0
#define VIDEO_M_CODE_READ_0_DP_ENCODER1_P1_FLDMASK_LEN                    16

#define REG_3DCC_DP_ENCODER1_P1 (0x3DCC)
#define VIDEO_M_CODE_READ_1_DP_ENCODER1_P1_FLDMASK                        0xff
#define VIDEO_M_CODE_READ_1_DP_ENCODER1_P1_FLDMASK_POS                    0
#define VIDEO_M_CODE_READ_1_DP_ENCODER1_P1_FLDMASK_LEN                    8

#define REG_3DD0_DP_ENCODER1_P1 (0x3DD0)
#define AUDIO_M_CODE_READ_0_DP_ENCODER1_P1_FLDMASK                        0xffff
#define AUDIO_M_CODE_READ_0_DP_ENCODER1_P1_FLDMASK_POS                    0
#define AUDIO_M_CODE_READ_0_DP_ENCODER1_P1_FLDMASK_LEN                    16

#define REG_3DD4_DP_ENCODER1_P1 (0x3DD4)
#define AUDIO_M_CODE_READ_1_DP_ENCODER1_P1_FLDMASK                        0xff
#define AUDIO_M_CODE_READ_1_DP_ENCODER1_P1_FLDMASK_POS                    0
#define AUDIO_M_CODE_READ_1_DP_ENCODER1_P1_FLDMASK_LEN                    8

#define REG_3DD8_DP_ENCODER1_P1 (0x3DD8)
#define VSC_EXT_CFG_DP_ENCODER1_P1_FLDMASK                                0xff
#define VSC_EXT_CFG_DP_ENCODER1_P1_FLDMASK_POS                            0
#define VSC_EXT_CFG_DP_ENCODER1_P1_FLDMASK_LEN                            8

#define SDP_SPLIT_FIFO_EMPTY_DP_ENCODER1_P1_FLDMASK                       0x100
#define SDP_SPLIT_FIFO_EMPTY_DP_ENCODER1_P1_FLDMASK_POS                   8
#define SDP_SPLIT_FIFO_EMPTY_DP_ENCODER1_P1_FLDMASK_LEN                   1

#define SDP_SPLIT_FIFO_FULL_DP_ENCODER1_P1_FLDMASK                        0x200
#define SDP_SPLIT_FIFO_FULL_DP_ENCODER1_P1_FLDMASK_POS                    9
#define SDP_SPLIT_FIFO_FULL_DP_ENCODER1_P1_FLDMASK_LEN                    1

#define SDP_SPLIT_FIFO_FULL_CLR_DP_ENCODER1_P1_FLDMASK                    0x400
#define SDP_SPLIT_FIFO_FULL_CLR_DP_ENCODER1_P1_FLDMASK_POS                10
#define SDP_SPLIT_FIFO_FULL_CLR_DP_ENCODER1_P1_FLDMASK_LEN                1

#define SDP_SPLIT_INSERT_INVALID_CNT_THRD_DP_ENCODER1_P1_FLDMASK          0xf000
#define SDP_SPLIT_INSERT_INVALID_CNT_THRD_DP_ENCODER1_P1_FLDMASK_POS      12
#define SDP_SPLIT_INSERT_INVALID_CNT_THRD_DP_ENCODER1_P1_FLDMASK_LEN      4

#define REG_3DDC_DP_ENCODER1_P1 (0x3DDC)
#define VIDEO_SRAM0_FULL_DP_ENCODER1_P1_FLDMASK                           0x1
#define VIDEO_SRAM0_FULL_DP_ENCODER1_P1_FLDMASK_POS                       0
#define VIDEO_SRAM0_FULL_DP_ENCODER1_P1_FLDMASK_LEN                       1

#define VIDEO_SRAM0_FULL_CLR_DP_ENCODER1_P1_FLDMASK                       0x2
#define VIDEO_SRAM0_FULL_CLR_DP_ENCODER1_P1_FLDMASK_POS                   1
#define VIDEO_SRAM0_FULL_CLR_DP_ENCODER1_P1_FLDMASK_LEN                   1

#define VIDEO_SRAM1_FULL_DP_ENCODER1_P1_FLDMASK                           0x4
#define VIDEO_SRAM1_FULL_DP_ENCODER1_P1_FLDMASK_POS                       2
#define VIDEO_SRAM1_FULL_DP_ENCODER1_P1_FLDMASK_LEN                       1

#define VIDEO_SRAM1_FULL_CLR_DP_ENCODER1_P1_FLDMASK                       0x8
#define VIDEO_SRAM1_FULL_CLR_DP_ENCODER1_P1_FLDMASK_POS                   3
#define VIDEO_SRAM1_FULL_CLR_DP_ENCODER1_P1_FLDMASK_LEN                   1

#define VIDEO_SRAM2_FULL_DP_ENCODER1_P1_FLDMASK                           0x10
#define VIDEO_SRAM2_FULL_DP_ENCODER1_P1_FLDMASK_POS                       4
#define VIDEO_SRAM2_FULL_DP_ENCODER1_P1_FLDMASK_LEN                       1

#define VIDEO_SRAM2_FULL_CLR_DP_ENCODER1_P1_FLDMASK                       0x20
#define VIDEO_SRAM2_FULL_CLR_DP_ENCODER1_P1_FLDMASK_POS                   5
#define VIDEO_SRAM2_FULL_CLR_DP_ENCODER1_P1_FLDMASK_LEN                   1

#define VIDEO_SRAM3_FULL_DP_ENCODER1_P1_FLDMASK                           0x40
#define VIDEO_SRAM3_FULL_DP_ENCODER1_P1_FLDMASK_POS                       6
#define VIDEO_SRAM3_FULL_DP_ENCODER1_P1_FLDMASK_LEN                       1

#define VIDEO_SRAM3_FULL_CLR_DP_ENCODER1_P1_FLDMASK                       0x80
#define VIDEO_SRAM3_FULL_CLR_DP_ENCODER1_P1_FLDMASK_POS                   7
#define VIDEO_SRAM3_FULL_CLR_DP_ENCODER1_P1_FLDMASK_LEN                   1

#define VIDEO_SRAM0_EMPTY_DP_ENCODER1_P1_FLDMASK                          0x100
#define VIDEO_SRAM0_EMPTY_DP_ENCODER1_P1_FLDMASK_POS                      8
#define VIDEO_SRAM0_EMPTY_DP_ENCODER1_P1_FLDMASK_LEN                      1

#define VIDEO_SRAM0_EMPTY_CLR_DP_ENCODER1_P1_FLDMASK                      0x200
#define VIDEO_SRAM0_EMPTY_CLR_DP_ENCODER1_P1_FLDMASK_POS                  9
#define VIDEO_SRAM0_EMPTY_CLR_DP_ENCODER1_P1_FLDMASK_LEN                  1

#define VIDEO_SRAM1_EMPTY_DP_ENCODER1_P1_FLDMASK                          0x400
#define VIDEO_SRAM1_EMPTY_DP_ENCODER1_P1_FLDMASK_POS                      10
#define VIDEO_SRAM1_EMPTY_DP_ENCODER1_P1_FLDMASK_LEN                      1

#define VIDEO_SRAM1_EMPTY_CLR_DP_ENCODER1_P1_FLDMASK                      0x800
#define VIDEO_SRAM1_EMPTY_CLR_DP_ENCODER1_P1_FLDMASK_POS                  11
#define VIDEO_SRAM1_EMPTY_CLR_DP_ENCODER1_P1_FLDMASK_LEN                  1

#define VIDEO_SRAM2_EMPTY_DP_ENCODER1_P1_FLDMASK                          0x1000
#define VIDEO_SRAM2_EMPTY_DP_ENCODER1_P1_FLDMASK_POS                      12
#define VIDEO_SRAM2_EMPTY_DP_ENCODER1_P1_FLDMASK_LEN                      1

#define VIDEO_SRAM2_EMPTY_CLR_DP_ENCODER1_P1_FLDMASK                      0x2000
#define VIDEO_SRAM2_EMPTY_CLR_DP_ENCODER1_P1_FLDMASK_POS                  13
#define VIDEO_SRAM2_EMPTY_CLR_DP_ENCODER1_P1_FLDMASK_LEN                  1

#define VIDEO_SRAM3_EMPTY_DP_ENCODER1_P1_FLDMASK                          0x4000
#define VIDEO_SRAM3_EMPTY_DP_ENCODER1_P1_FLDMASK_POS                      14
#define VIDEO_SRAM3_EMPTY_DP_ENCODER1_P1_FLDMASK_LEN                      1

#define VIDEO_SRAM3_EMPTY_CLR_DP_ENCODER1_P1_FLDMASK                      0x8000
#define VIDEO_SRAM3_EMPTY_CLR_DP_ENCODER1_P1_FLDMASK_POS                  15
#define VIDEO_SRAM3_EMPTY_CLR_DP_ENCODER1_P1_FLDMASK_LEN                  1

#define REG_3DE0_DP_ENCODER1_P1 (0x3DE0)
#define BS2BS_CNT_SW_DP_ENCODER1_P1_FLDMASK                               0xffff
#define BS2BS_CNT_SW_DP_ENCODER1_P1_FLDMASK_POS                           0
#define BS2BS_CNT_SW_DP_ENCODER1_P1_FLDMASK_LEN                           16

#define REG_3DE4_DP_ENCODER1_P1 (0x3DE4)
#define MIXER_STATE_0_DP_ENCODER1_P1_FLDMASK                              0xffff
#define MIXER_STATE_0_DP_ENCODER1_P1_FLDMASK_POS                          0
#define MIXER_STATE_0_DP_ENCODER1_P1_FLDMASK_LEN                          16

#define REG_3DE8_DP_ENCODER1_P1 (0x3DE8)
#define MIXER_STATE_1_DP_ENCODER1_P1_FLDMASK                              0xffff
#define MIXER_STATE_1_DP_ENCODER1_P1_FLDMASK_POS                          0
#define MIXER_STATE_1_DP_ENCODER1_P1_FLDMASK_LEN                          16

#define REG_3DEC_DP_ENCODER1_P1 (0x3DEC)
#define MIXER_STATE_2_DP_ENCODER1_P1_FLDMASK                              0xff
#define MIXER_STATE_2_DP_ENCODER1_P1_FLDMASK_POS                          0
#define MIXER_STATE_2_DP_ENCODER1_P1_FLDMASK_LEN                          8

#define VIDEO_PERIOD_ENABLE_DP_ENCODER1_P1_FLDMASK                        0x200
#define VIDEO_PERIOD_ENABLE_DP_ENCODER1_P1_FLDMASK_POS                    9
#define VIDEO_PERIOD_ENABLE_DP_ENCODER1_P1_FLDMASK_LEN                    1

#define BS2BS_CNT_SW_SEL_DP_ENCODER1_P1_FLDMASK                           0x400
#define BS2BS_CNT_SW_SEL_DP_ENCODER1_P1_FLDMASK_POS                       10
#define BS2BS_CNT_SW_SEL_DP_ENCODER1_P1_FLDMASK_LEN                       1

#define AUDIO_SRAM_FULL_DP_ENCODER1_P1_FLDMASK                            0x800
#define AUDIO_SRAM_FULL_DP_ENCODER1_P1_FLDMASK_POS                        11
#define AUDIO_SRAM_FULL_DP_ENCODER1_P1_FLDMASK_LEN                        1

#define AUDIO_SRAM_FULL_CLR_DP_ENCODER1_P1_FLDMASK                        0x1000
#define AUDIO_SRAM_FULL_CLR_DP_ENCODER1_P1_FLDMASK_POS                    12
#define AUDIO_SRAM_FULL_CLR_DP_ENCODER1_P1_FLDMASK_LEN                    1

#define AUDIO_SRAM_EMPTY_DP_ENCODER1_P1_FLDMASK                           0x2000
#define AUDIO_SRAM_EMPTY_DP_ENCODER1_P1_FLDMASK_POS                       13
#define AUDIO_SRAM_EMPTY_DP_ENCODER1_P1_FLDMASK_LEN                       1

#define REG_3DF0_DP_ENCODER1_P1 (0x3DF0)
#define DP_ENCODER_DUMMY_RW_0_DP_ENCODER1_P1_FLDMASK                      0xffff
#define DP_ENCODER_DUMMY_RW_0_DP_ENCODER1_P1_FLDMASK_POS                  0
#define DP_ENCODER_DUMMY_RW_0_DP_ENCODER1_P1_FLDMASK_LEN                  16

#define REG_3DF4_DP_ENCODER1_P1 (0x3DF4)
#define DP_ENCODER_DUMMY_RW_1_DP_ENCODER1_P1_FLDMASK                      0xffff
#define DP_ENCODER_DUMMY_RW_1_DP_ENCODER1_P1_FLDMASK_POS                  0
#define DP_ENCODER_DUMMY_RW_1_DP_ENCODER1_P1_FLDMASK_LEN                  16

#define REG_3DF8_DP_ENCODER1_P1 (0x3DF8)
#define VIDEO_M_CODE_ADJUST_VALUE_FOR_MSA_0_DP_ENCODER1_P1_FLDMASK        0xffff
#define VIDEO_M_CODE_ADJUST_VALUE_FOR_MSA_0_DP_ENCODER1_P1_FLDMASK_POS    0
#define VIDEO_M_CODE_ADJUST_VALUE_FOR_MSA_0_DP_ENCODER1_P1_FLDMASK_LEN    16

#define REG_3DFC_DP_ENCODER1_P1 (0x3DFC)
#define VIDEO_M_CODE_ADJUST_VALUE_FOR_MSA_1_DP_ENCODER1_P1_FLDMASK        0xff
#define VIDEO_M_CODE_ADJUST_VALUE_FOR_MSA_1_DP_ENCODER1_P1_FLDMASK_POS    0
#define VIDEO_M_CODE_ADJUST_VALUE_FOR_MSA_1_DP_ENCODER1_P1_FLDMASK_LEN    8
/*-----------------------------------------------------*/

#define DP_TX_SECURE_REG0 (0x00)

#define HDCP22_KS_XOR_LC128_KEY_0_FLDMASK                                 0xffffffff
#define HDCP22_KS_XOR_LC128_KEY_0_FLDMASK_POS                             0
#define HDCP22_KS_XOR_LC128_KEY_0_FLDMASK_LEN                             32

#define DP_TX_SECURE_REG1 (0x04)

#define HDCP22_KS_XOR_LC128_KEY_1_FLDMASK                                 0xffffffff
#define HDCP22_KS_XOR_LC128_KEY_1_FLDMASK_POS                             0
#define HDCP22_KS_XOR_LC128_KEY_1_FLDMASK_LEN                             32

#define DP_TX_SECURE_REG2 (0x08)

#define HDCP22_KS_XOR_LC128_KEY_2_FLDMASK                                 0xffffffff
#define HDCP22_KS_XOR_LC128_KEY_2_FLDMASK_POS                             0
#define HDCP22_KS_XOR_LC128_KEY_2_FLDMASK_LEN                             32

#define DP_TX_SECURE_REG3 (0x0c)

#define HDCP22_KS_XOR_LC128_KEY_3_FLDMASK                                 0xffffffff
#define HDCP22_KS_XOR_LC128_KEY_3_FLDMASK_POS                             0
#define HDCP22_KS_XOR_LC128_KEY_3_FLDMASK_LEN                             32

#define DP_TX_SECURE_REG4 (0x10)

#define HDCP22_RIV_0_FLDMASK                                              0xffffffff
#define HDCP22_RIV_0_FLDMASK_POS                                          0
#define HDCP22_RIV_0_FLDMASK_LEN                                          32

#define DP_TX_SECURE_REG5 (0x14)

#define HDCP22_RIV_1_FLDMASK                                              0xffffffff
#define HDCP22_RIV_1_FLDMASK_POS                                          0
#define HDCP22_RIV_1_FLDMASK_LEN                                          32

#define DP_TX_SECURE_REG6 (0x18)

#define HDCP13_LN_SEED_FLDMASK                                            0xff
#define HDCP13_LN_SEED_FLDMASK_POS                                        0
#define HDCP13_LN_SEED_FLDMASK_LEN                                        8

#define DP_TX_SECURE_REG7 (0x1c)

#define HDCP13_LN_CODE_0_FLDMASK                                          0xffffffff
#define HDCP13_LN_CODE_0_FLDMASK_POS                                      0
#define HDCP13_LN_CODE_0_FLDMASK_LEN                                      32

#define DP_TX_SECURE_REG8 (0x20)

#define HDCP13_LN_CODE_1_FLDMASK                                          0xffffff
#define HDCP13_LN_CODE_1_FLDMASK_POS                                      0
#define HDCP13_LN_CODE_1_FLDMASK_LEN                                      24

#define DP_TX_SECURE_REG9 (0x24)

#define HDCP13_AN_CODE_0_FLDMASK                                          0xffffffff
#define HDCP13_AN_CODE_0_FLDMASK_POS                                      0
#define HDCP13_AN_CODE_0_FLDMASK_LEN                                      32

#define DP_TX_SECURE_REG10 (0x28)

#define HDCP13_AN_CODE_1_FLDMASK                                          0xffffffff
#define HDCP13_AN_CODE_1_FLDMASK_POS                                      0
#define HDCP13_AN_CODE_1_FLDMASK_LEN                                      32

#define DP_TX_SECURE_REG11 (0x2c)

#define DP_TX_TRANSMITTER_4P_RESET_SW_SECURE_FLDMASK                      0x1
#define DP_TX_TRANSMITTER_4P_RESET_SW_SECURE_FLDMASK_POS                  0
#define DP_TX_TRANSMITTER_4P_RESET_SW_SECURE_FLDMASK_LEN                  1

#define HDCP22_RST_SW_SECURE_FLDMASK                                      0x2
#define HDCP22_RST_SW_SECURE_FLDMASK_POS                                  1
#define HDCP22_RST_SW_SECURE_FLDMASK_LEN                                  1

#define HDCP13_RST_SW_SECURE_FLDMASK                                      0x4
#define HDCP13_RST_SW_SECURE_FLDMASK_POS                                  2
#define HDCP13_RST_SW_SECURE_FLDMASK_LEN                                  1

#define VIDEO_MUTE_SW_SECURE_FLDMASK                                      0x8
#define VIDEO_MUTE_SW_SECURE_FLDMASK_POS                                  3
#define VIDEO_MUTE_SW_SECURE_FLDMASK_LEN                                  1

#define VIDEO_MUTE_SEL_SECURE_FLDMASK                                     0x10
#define VIDEO_MUTE_SEL_SECURE_FLDMASK_POS                                 4
#define VIDEO_MUTE_SEL_SECURE_FLDMASK_LEN                                 1

#define HDCP_FRAME_EN_SECURE_FLDMASK                                      0x20
#define HDCP_FRAME_EN_SECURE_FLDMASK_POS                                  5
#define HDCP_FRAME_EN_SECURE_FLDMASK_LEN                                  1

#define HDCP_FRAME_EN_SEL_SECURE_FLDMASK                                  0x40
#define HDCP_FRAME_EN_SEL_SECURE_FLDMASK_POS                              6
#define HDCP_FRAME_EN_SEL_SECURE_FLDMASK_LEN                              1

#define VSC_SEL_SECURE_FLDMASK                                            0x80
#define VSC_SEL_SECURE_FLDMASK_POS                                        7
#define VSC_SEL_SECURE_FLDMASK_LEN                                        1

#define VSC_DATA_TOGGLE_VESA_SECURE_FLDMASK                               0x100
#define VSC_DATA_TOGGLE_VESA_SECURE_FLDMASK_POS                           8
#define VSC_DATA_TOGGLE_VESA_SECURE_FLDMASK_LEN                           1

#define VSC_DATA_RDY_VESA_SECURE_FLDMASK                                  0x200
#define VSC_DATA_RDY_VESA_SECURE_FLDMASK_POS                              9
#define VSC_DATA_RDY_VESA_SECURE_FLDMASK_LEN                              1

#define VSC_DATA_TOGGLE_CEA_SECURE_FLDMASK                                0x400
#define VSC_DATA_TOGGLE_CEA_SECURE_FLDMASK_POS                            10
#define VSC_DATA_TOGGLE_CEA_SECURE_FLDMASK_LEN                            1

#define VSC_DATA_RDY_CEA_SECURE_FLDMASK                                   0x800
#define VSC_DATA_RDY_CEA_SECURE_FLDMASK_POS                               11
#define VSC_DATA_RDY_CEA_SECURE_FLDMASK_LEN                               1

#define DP_TX_SECURE_REG12 (0x30)

#define VSC_DATA_BYTE7_CEA_SECURE_FLDMASK                                 0xff000000
#define VSC_DATA_BYTE7_CEA_SECURE_FLDMASK_POS                             24
#define VSC_DATA_BYTE7_CEA_SECURE_FLDMASK_LEN                             8

#define VSC_DATA_BYTE6_CEA_SECURE_FLDMASK                                 0xff0000
#define VSC_DATA_BYTE6_CEA_SECURE_FLDMASK_POS                             16
#define VSC_DATA_BYTE6_CEA_SECURE_FLDMASK_LEN                             8

#define VSC_DATA_BYTE5_CEA_SECURE_FLDMASK                                 0xff00
#define VSC_DATA_BYTE5_CEA_SECURE_FLDMASK_POS                             8
#define VSC_DATA_BYTE5_CEA_SECURE_FLDMASK_LEN                             8

#define VSC_DATA_BYTE4_CEA_SECURE_FLDMASK                                 0xff
#define VSC_DATA_BYTE4_CEA_SECURE_FLDMASK_POS                             0
#define VSC_DATA_BYTE4_CEA_SECURE_FLDMASK_LEN                             8

#define DP_TX_SECURE_REG13 (0x34)

#define VSC_DATA_BYTE3_CEA_SECURE_FLDMASK                                 0xff000000
#define VSC_DATA_BYTE3_CEA_SECURE_FLDMASK_POS                             24
#define VSC_DATA_BYTE3_CEA_SECURE_FLDMASK_LEN                             8

#define VSC_DATA_BYTE2_CEA_SECURE_FLDMASK                                 0xff0000
#define VSC_DATA_BYTE2_CEA_SECURE_FLDMASK_POS                             16
#define VSC_DATA_BYTE2_CEA_SECURE_FLDMASK_LEN                             8

#define VSC_DATA_BYTE1_CEA_SECURE_FLDMASK                                 0xff00
#define VSC_DATA_BYTE1_CEA_SECURE_FLDMASK_POS                             8
#define VSC_DATA_BYTE1_CEA_SECURE_FLDMASK_LEN                             8

#define VSC_DATA_BYTE0_CEA_SECURE_FLDMASK                                 0xff
#define VSC_DATA_BYTE0_CEA_SECURE_FLDMASK_POS                             0
#define VSC_DATA_BYTE0_CEA_SECURE_FLDMASK_LEN                             8

#define DP_TX_SECURE_REG14 (0x38)

#define VSC_DATA_BYTE7_VESA_SECURE_FLDMASK                                0xff000000
#define VSC_DATA_BYTE7_VESA_SECURE_FLDMASK_POS                            24
#define VSC_DATA_BYTE7_VESA_SECURE_FLDMASK_LEN                            8

#define VSC_DATA_BYTE6_VESA_SECURE_FLDMASK                                0xff0000
#define VSC_DATA_BYTE6_VESA_SECURE_FLDMASK_POS                            16
#define VSC_DATA_BYTE6_VESA_SECURE_FLDMASK_LEN                            8

#define VSC_DATA_BYTE5_VESA_SECURE_FLDMASK                                0xff00
#define VSC_DATA_BYTE5_VESA_SECURE_FLDMASK_POS                            8
#define VSC_DATA_BYTE5_VESA_SECURE_FLDMASK_LEN                            8

#define VSC_DATA_BYTE4_VESA_SECURE_FLDMASK                                0xff
#define VSC_DATA_BYTE4_VESA_SECURE_FLDMASK_POS                            0
#define VSC_DATA_BYTE4_VESA_SECURE_FLDMASK_LEN                            8

#define DP_TX_SECURE_REG15 (0x3c)

#define VSC_DATA_BYTE3_VESA_SECURE_FLDMASK                                0xff000000
#define VSC_DATA_BYTE3_VESA_SECURE_FLDMASK_POS                            24
#define VSC_DATA_BYTE3_VESA_SECURE_FLDMASK_LEN                            8

#define VSC_DATA_BYTE2_VESA_SECURE_FLDMASK                                0xff0000
#define VSC_DATA_BYTE2_VESA_SECURE_FLDMASK_POS                            16
#define VSC_DATA_BYTE2_VESA_SECURE_FLDMASK_LEN                            8

#define VSC_DATA_BYTE1_VESA_SECURE_FLDMASK                                0xff00
#define VSC_DATA_BYTE1_VESA_SECURE_FLDMASK_POS                            8
#define VSC_DATA_BYTE1_VESA_SECURE_FLDMASK_LEN                            8

#define VSC_DATA_BYTE0_VESA_SECURE_FLDMASK                                0xff
#define VSC_DATA_BYTE0_VESA_SECURE_FLDMASK_POS                            0
#define VSC_DATA_BYTE0_VESA_SECURE_FLDMASK_LEN                            8

#define DP_TX_SECURE_STATUS_0 (0x80)

#define RGS_DP_TX_HDCP13_HDCP_AN_0_FLDMASK                                0xffffffff
#define RGS_DP_TX_HDCP13_HDCP_AN_0_FLDMASK_POS                            0
#define RGS_DP_TX_HDCP13_HDCP_AN_0_FLDMASK_LEN                            32

#define DP_TX_SECURE_STATUS_1 (0x84)

#define RGS_DP_TX_HDCP13_HDCP_AN_1_FLDMASK                                0xffffffff
#define RGS_DP_TX_HDCP13_HDCP_AN_1_FLDMASK_POS                            0
#define RGS_DP_TX_HDCP13_HDCP_AN_1_FLDMASK_LEN                            32

#define DP_TX_SECURE_STATUS_2 (0x88)

#define RGS_DP_TX_HDCP13_HDCP_R0_FLDMASK                                  0xffff
#define RGS_DP_TX_HDCP13_HDCP_R0_FLDMASK_POS                              0
#define RGS_DP_TX_HDCP13_HDCP_R0_FLDMASK_LEN                              16

#define DP_TX_SECURE_STATUS_3 (0x8c)

#define RGS_DP_TX_HDCP13_HDCP_M0_0_FLDMASK                                0xffffffff
#define RGS_DP_TX_HDCP13_HDCP_M0_0_FLDMASK_POS                            0
#define RGS_DP_TX_HDCP13_HDCP_M0_0_FLDMASK_LEN                            32

#define DP_TX_SECURE_STATUS_4 (0x90)

#define RGS_DP_TX_HDCP13_HDCP_M0_1_FLDMASK                                0xffffffff
#define RGS_DP_TX_HDCP13_HDCP_M0_1_FLDMASK_POS                            0
#define RGS_DP_TX_HDCP13_HDCP_M0_1_FLDMASK_LEN                            32

#define DP_TX_SECURE_ACC_FAIL (0xf0)

#define NO_AUTH_READ_VALUE_FLDMASK                                        0xffffffff
#define NO_AUTH_READ_VALUE_FLDMASK_POS                                    0
#define NO_AUTH_READ_VALUE_FLDMASK_LEN                                    32
///////////////////////////////////////////////////////////////////////////////

#define DP_TX_SECURE1_REG0 (0x100)

#define HDCP22_KS_XOR_LC128_KEY_0_FLDMASK                                 0xffffffff
#define HDCP22_KS_XOR_LC128_KEY_0_FLDMASK_POS                             0
#define HDCP22_KS_XOR_LC128_KEY_0_FLDMASK_LEN                             32

#define DP_TX_SECURE1_REG1 (0x104)

#define HDCP22_KS_XOR_LC128_KEY_1_FLDMASK                                 0xffffffff
#define HDCP22_KS_XOR_LC128_KEY_1_FLDMASK_POS                             0
#define HDCP22_KS_XOR_LC128_KEY_1_FLDMASK_LEN                             32

#define DP_TX_SECURE1_REG2 (0x108)

#define HDCP22_KS_XOR_LC128_KEY_2_FLDMASK                                 0xffffffff
#define HDCP22_KS_XOR_LC128_KEY_2_FLDMASK_POS                             0
#define HDCP22_KS_XOR_LC128_KEY_2_FLDMASK_LEN                             32

#define DP_TX_SECURE1_REG3 (0x10c)

#define HDCP22_KS_XOR_LC128_KEY_3_FLDMASK                                 0xffffffff
#define HDCP22_KS_XOR_LC128_KEY_3_FLDMASK_POS                             0
#define HDCP22_KS_XOR_LC128_KEY_3_FLDMASK_LEN                             32

#define DP_TX_SECURE1_REG4 (0x110)

#define HDCP22_RIV_0_FLDMASK                                              0xffffffff
#define HDCP22_RIV_0_FLDMASK_POS                                          0
#define HDCP22_RIV_0_FLDMASK_LEN                                          32

#define DP_TX_SECURE1_REG5 (0x114)

#define HDCP22_RIV_1_FLDMASK                                              0xffffffff
#define HDCP22_RIV_1_FLDMASK_POS                                          0
#define HDCP22_RIV_1_FLDMASK_LEN                                          32

#define DP_TX_SECURE1_REG6 (0x118)

#define HDCP13_LN_SEED_FLDMASK                                            0xff
#define HDCP13_LN_SEED_FLDMASK_POS                                        0
#define HDCP13_LN_SEED_FLDMASK_LEN                                        8

#define DP_TX_SECURE1_REG7 (0x11c)

#define HDCP13_LN_CODE_0_FLDMASK                                          0xffffffff
#define HDCP13_LN_CODE_0_FLDMASK_POS                                      0
#define HDCP13_LN_CODE_0_FLDMASK_LEN                                      32

#define DP_TX_SECURE1_REG8 (0x120)

#define HDCP13_LN_CODE_1_FLDMASK                                          0xffffff
#define HDCP13_LN_CODE_1_FLDMASK_POS                                      0
#define HDCP13_LN_CODE_1_FLDMASK_LEN                                      24

#define DP_TX_SECURE1_REG9 (0x124)

#define HDCP13_AN_CODE_0_FLDMASK                                          0xffffffff
#define HDCP13_AN_CODE_0_FLDMASK_POS                                      0
#define HDCP13_AN_CODE_0_FLDMASK_LEN                                      32

#define DP_TX_SECURE1_REG10 (0x128)

#define HDCP13_AN_CODE_1_FLDMASK                                          0xffffffff
#define HDCP13_AN_CODE_1_FLDMASK_POS                                      0
#define HDCP13_AN_CODE_1_FLDMASK_LEN                                      32

#define DP_TX_SECURE1_REG11 (0x12c)

#define DP_TX_TRANSMITTER_4P_RESET_SW_SECURE_FLDMASK                      0x1
#define DP_TX_TRANSMITTER_4P_RESET_SW_SECURE_FLDMASK_POS                  0
#define DP_TX_TRANSMITTER_4P_RESET_SW_SECURE_FLDMASK_LEN                  1

#define HDCP22_RST_SW_SECURE_FLDMASK                                      0x2
#define HDCP22_RST_SW_SECURE_FLDMASK_POS                                  1
#define HDCP22_RST_SW_SECURE_FLDMASK_LEN                                  1

#define HDCP13_RST_SW_SECURE_FLDMASK                                      0x4
#define HDCP13_RST_SW_SECURE_FLDMASK_POS                                  2
#define HDCP13_RST_SW_SECURE_FLDMASK_LEN                                  1

#define VIDEO_MUTE_SW_SECURE_FLDMASK                                      0x8
#define VIDEO_MUTE_SW_SECURE_FLDMASK_POS                                  3
#define VIDEO_MUTE_SW_SECURE_FLDMASK_LEN                                  1

#define VIDEO_MUTE_SEL_SECURE_FLDMASK                                     0x10
#define VIDEO_MUTE_SEL_SECURE_FLDMASK_POS                                 4
#define VIDEO_MUTE_SEL_SECURE_FLDMASK_LEN                                 1

#define HDCP_FRAME_EN_SECURE_FLDMASK                                      0x20
#define HDCP_FRAME_EN_SECURE_FLDMASK_POS                                  5
#define HDCP_FRAME_EN_SECURE_FLDMASK_LEN                                  1

#define HDCP_FRAME_EN_SEL_SECURE_FLDMASK                                  0x40
#define HDCP_FRAME_EN_SEL_SECURE_FLDMASK_POS                              6
#define HDCP_FRAME_EN_SEL_SECURE_FLDMASK_LEN                              1

#define VSC_SEL_SECURE_FLDMASK                                            0x80
#define VSC_SEL_SECURE_FLDMASK_POS                                        7
#define VSC_SEL_SECURE_FLDMASK_LEN                                        1

#define VSC_DATA_TOGGLE_VESA_SECURE_FLDMASK                               0x100
#define VSC_DATA_TOGGLE_VESA_SECURE_FLDMASK_POS                           8
#define VSC_DATA_TOGGLE_VESA_SECURE_FLDMASK_LEN                           1

#define VSC_DATA_RDY_VESA_SECURE_FLDMASK                                  0x200
#define VSC_DATA_RDY_VESA_SECURE_FLDMASK_POS                              9
#define VSC_DATA_RDY_VESA_SECURE_FLDMASK_LEN                              1

#define VSC_DATA_TOGGLE_CEA_SECURE_FLDMASK                                0x400
#define VSC_DATA_TOGGLE_CEA_SECURE_FLDMASK_POS                            10
#define VSC_DATA_TOGGLE_CEA_SECURE_FLDMASK_LEN                            1

#define VSC_DATA_RDY_CEA_SECURE_FLDMASK                                   0x800
#define VSC_DATA_RDY_CEA_SECURE_FLDMASK_POS                               11
#define VSC_DATA_RDY_CEA_SECURE_FLDMASK_LEN                               1

#define DP_TX_SECURE1_REG12 (0x130)

#define VSC_DATA_BYTE7_CEA_SECURE_FLDMASK                                 0xff000000
#define VSC_DATA_BYTE7_CEA_SECURE_FLDMASK_POS                             24
#define VSC_DATA_BYTE7_CEA_SECURE_FLDMASK_LEN                             8

#define VSC_DATA_BYTE6_CEA_SECURE_FLDMASK                                 0xff0000
#define VSC_DATA_BYTE6_CEA_SECURE_FLDMASK_POS                             16
#define VSC_DATA_BYTE6_CEA_SECURE_FLDMASK_LEN                             8

#define VSC_DATA_BYTE5_CEA_SECURE_FLDMASK                                 0xff00
#define VSC_DATA_BYTE5_CEA_SECURE_FLDMASK_POS                             8
#define VSC_DATA_BYTE5_CEA_SECURE_FLDMASK_LEN                             8

#define VSC_DATA_BYTE4_CEA_SECURE_FLDMASK                                 0xff
#define VSC_DATA_BYTE4_CEA_SECURE_FLDMASK_POS                             0
#define VSC_DATA_BYTE4_CEA_SECURE_FLDMASK_LEN                             8

#define DP_TX_SECURE1_REG13 (0x134)

#define VSC_DATA_BYTE3_CEA_SECURE_FLDMASK                                 0xff000000
#define VSC_DATA_BYTE3_CEA_SECURE_FLDMASK_POS                             24
#define VSC_DATA_BYTE3_CEA_SECURE_FLDMASK_LEN                             8

#define VSC_DATA_BYTE2_CEA_SECURE_FLDMASK                                 0xff0000
#define VSC_DATA_BYTE2_CEA_SECURE_FLDMASK_POS                             16
#define VSC_DATA_BYTE2_CEA_SECURE_FLDMASK_LEN                             8

#define VSC_DATA_BYTE1_CEA_SECURE_FLDMASK                                 0xff00
#define VSC_DATA_BYTE1_CEA_SECURE_FLDMASK_POS                             8
#define VSC_DATA_BYTE1_CEA_SECURE_FLDMASK_LEN                             8

#define VSC_DATA_BYTE0_CEA_SECURE_FLDMASK                                 0xff
#define VSC_DATA_BYTE0_CEA_SECURE_FLDMASK_POS                             0
#define VSC_DATA_BYTE0_CEA_SECURE_FLDMASK_LEN                             8

#define DP_TX_SECURE1_REG14 (0x138)

#define VSC_DATA_BYTE7_VESA_SECURE_FLDMASK                                0xff000000
#define VSC_DATA_BYTE7_VESA_SECURE_FLDMASK_POS                            24
#define VSC_DATA_BYTE7_VESA_SECURE_FLDMASK_LEN                            8

#define VSC_DATA_BYTE6_VESA_SECURE_FLDMASK                                0xff0000
#define VSC_DATA_BYTE6_VESA_SECURE_FLDMASK_POS                            16
#define VSC_DATA_BYTE6_VESA_SECURE_FLDMASK_LEN                            8

#define VSC_DATA_BYTE5_VESA_SECURE_FLDMASK                                0xff00
#define VSC_DATA_BYTE5_VESA_SECURE_FLDMASK_POS                            8
#define VSC_DATA_BYTE5_VESA_SECURE_FLDMASK_LEN                            8

#define VSC_DATA_BYTE4_VESA_SECURE_FLDMASK                                0xff
#define VSC_DATA_BYTE4_VESA_SECURE_FLDMASK_POS                            0
#define VSC_DATA_BYTE4_VESA_SECURE_FLDMASK_LEN                            8

#define DP_TX_SECURE1_REG15 (0x13c)

#define VSC_DATA_BYTE3_VESA_SECURE_FLDMASK                                0xff000000
#define VSC_DATA_BYTE3_VESA_SECURE_FLDMASK_POS                            24
#define VSC_DATA_BYTE3_VESA_SECURE_FLDMASK_LEN                            8

#define VSC_DATA_BYTE2_VESA_SECURE_FLDMASK                                0xff0000
#define VSC_DATA_BYTE2_VESA_SECURE_FLDMASK_POS                            16
#define VSC_DATA_BYTE2_VESA_SECURE_FLDMASK_LEN                            8

#define VSC_DATA_BYTE1_VESA_SECURE_FLDMASK                                0xff00
#define VSC_DATA_BYTE1_VESA_SECURE_FLDMASK_POS                            8
#define VSC_DATA_BYTE1_VESA_SECURE_FLDMASK_LEN                            8

#define VSC_DATA_BYTE0_VESA_SECURE_FLDMASK                                0xff
#define VSC_DATA_BYTE0_VESA_SECURE_FLDMASK_POS                            0
#define VSC_DATA_BYTE0_VESA_SECURE_FLDMASK_LEN                            8

#define DP_TX_SECURE1_STATUS_0 (0x180)

#define RGS_DP_TX_HDCP13_HDCP_AN_0_FLDMASK                                0xffffffff
#define RGS_DP_TX_HDCP13_HDCP_AN_0_FLDMASK_POS                            0
#define RGS_DP_TX_HDCP13_HDCP_AN_0_FLDMASK_LEN                            32

#define DP_TX_SECURE1_STATUS_1 (0x184)

#define RGS_DP_TX_HDCP13_HDCP_AN_1_FLDMASK                                0xffffffff
#define RGS_DP_TX_HDCP13_HDCP_AN_1_FLDMASK_POS                            0
#define RGS_DP_TX_HDCP13_HDCP_AN_1_FLDMASK_LEN                            32

#define DP_TX_SECURE1_STATUS_2 (0x188)

#define RGS_DP_TX_HDCP13_HDCP_R0_FLDMASK                                  0xffff
#define RGS_DP_TX_HDCP13_HDCP_R0_FLDMASK_POS                              0
#define RGS_DP_TX_HDCP13_HDCP_R0_FLDMASK_LEN                              16

#define DP_TX_SECURE1_STATUS_3 (0x18c)

#define RGS_DP_TX_HDCP13_HDCP_M0_0_FLDMASK                                0xffffffff
#define RGS_DP_TX_HDCP13_HDCP_M0_0_FLDMASK_POS                            0
#define RGS_DP_TX_HDCP13_HDCP_M0_0_FLDMASK_LEN                            32

#define DP_TX_SECURE1_STATUS_4 (0x190)

#define RGS_DP_TX_HDCP13_HDCP_M0_1_FLDMASK                                0xffffffff
#define RGS_DP_TX_HDCP13_HDCP_M0_1_FLDMASK_POS                            0
#define RGS_DP_TX_HDCP13_HDCP_M0_1_FLDMASK_LEN                            32

#define DP_TX_SECURE1_ACC_FAIL (0x1f0)

#define NO_AUTH_READ_VALUE_FLDMASK                                        0xffffffff
#define NO_AUTH_READ_VALUE_FLDMASK_POS                                    0
#define NO_AUTH_READ_VALUE_FLDMASK_LEN                                    32
/*-----------------------------------------------------*/

#ifdef __cplusplus
}
#endif
#endif /*__MTK_DP_REG_H__*/

