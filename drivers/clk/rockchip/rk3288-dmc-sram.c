/*
* Copyright (C) Fuzhou Rockchip Electronics Co.Ltd
*
* This program is free software; you can redistribute it and/or modify it
* under the terms of the GNU General Public License as published by the
* Free Software Foundation; either version 2 of the License, or (at your
* option) any later version.
*/

#include <linux/err.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/ratelimit.h>
#include <linux/platform_device.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/of.h>
#include <linux/mfd/syscon.h>

#include <asm/cacheflush.h>
#include <asm/tlbflush.h>
#include <linux/cpu.h>

#include <linux/delay.h>
#include <linux/err.h>

#include <linux/clk-provider.h>
#include <linux/clk.h>
#include <linux/of_address.h>
#include <linux/string.h>
#include <linux/debugfs.h>
#include <linux/clkdev.h>

#include <drm/drm_notifier.h>
#include "rk3288-dmc-sram.h"

#define CH_MAX	(2)

#define DDR3_DLL_RESET		(1<<8)
#define DDR3_DLL_DISABLE	(1)
#define LPDDR2_BL4		(0x2)
#define LPDDR2_BL8		(0x3)
#define DDR3_BL8		(0)

/*
 * PMU
 */
/*PMU_PWRDN_ST*/
#define PD_SCU_PWR_ST		(1<<11)
#define PD_HEVC_PWR_ST		(1<<10)
#define PD_GPU_PWR_ST		(1<<9)
#define PD_VIDEO_PWR_ST		(1<<8)
#define PD_VIO_PWR_ST		(1<<7)
#define PD_PERI_PWR_ST		(1<<6)
#define PD_BUS_PWR_ST		(1<<5)
/*PMU_IDLE_REQ*/
#define IDLE_REQ_HEVE_CFG	(1<<9)
#define IDLE_REQ_CPUP_CFG	(1<<8)
#define IDLE_REQ_DMA_CFG	(1<<7)
#define IDLE_REQ_ALIVE_CFG	(1<<6)
#define IDLE_REQ_CORE_CFG	(1<<5)
#define IDLE_REQ_VIO_CFG	(1<<4)
#define IDLE_REQ_VIDEO_CFG	(1<<3)
#define IDLE_REQ_GPU_CFG	(1<<2)
#define IDLE_REQ_PERI_CFG	(1<<1)
#define IDLE_REQ_BUS_CFG	(1<<0)

/*PMU_IDLE_ST*/
#define IDLE_ACK_HEVC		(1<<25)
#define IDLE_ACK_CPUP		(1<<24)
#define IDLE_ACK_DMA		(1<<23)
#define IDLE_ACK_ALIVE		(1<<22)
#define IDLE_ACK_CORE		(1<<21)
#define IDLE_ACK_VIO		(1<<20)
#define IDLE_ACK_VIDEO		(1<<19)
#define IDLE_ACK_GPU		(1<<18)
#define IDLE_ACK_PEIR		(1<<17)
#define IDLE_ACK_BUS		(1<<16)

#define IDLE_HEVC		(1<<9)
#define IDLE_CPUP		(1<<8)
#define IDLE_DMA		(1<<7)
#define IDLE_ALIVE		(1<<6)
#define IDLE_CORE		(1<<5)
#define IDLE_VIO		(1<<4)
#define IDLE_VIDEO		(1<<3)
#define IDLE_GPU		(1<<2)
#define IDLE_PERI		(1<<1)
#define IDLE_BUS		(1<<0)

/*PMU_PWRMODE_CON*/
/* ch=0, channel a
 *ch=1, channel b
 */
#define ddrio_ret_de_req(ch)	(1<<(21+(ch)))
#define ddrc_gating_en(ch)	(1<<(19+(ch)))
#define ddrio_ret_en(ch)	(1<<(17+(ch)))
#define sref_enter_en(ch)	(1<<(15+(ch)))

/*PMU_PWR_STATE*/
#define SREF_EXIT	(1<<26)
#define DDR_IO_PWRUP	(1<<25)

/*PMU registers*/
struct pmu_file_tag {
	u32 PMU_WAKEUP_CFG[2];
	u32 PMU_PWRDN_CON;
	u32 PMU_PWRDN_ST;
	u32 PMU_IDLE_REQ;
	u32 PMU_IDLE_ST;
	u32 PMU_PWRMODE_CON;
	u32 PMU_PWR_STATE;
	u32 PMU_OSC_CNT;
	u32 PMU_PLL_CNT;
	u32 PMU_STABL_CNT;
	u32 PMU_DDR0IO_PWRON_CNT;
	u32 PMU_DDR1IO_PWRON_CNT;
	u32 PMU_CORE_PWRDN_CNT;
	u32 PMU_CORE_PWRUP_CNT;
	u32 PMU_GPU_PWRDWN_CNT;
	u32 PMU_GPU_PWRUP_CNT;
	u32 PMU_WAKEUP_RST_CLR_CNT;
	u32 PMU_SFT_CON;
	u32 PMU_DDR_SREF_ST;
	u32 PMU_INT_CON;
	u32 PMU_INT_ST;
	u32 PMU_BOOT_ADDR_SEL;
	u32 PMU_GRF_CON;
	u32 PMU_GPIO_SR;
	u32 PMU_GPIO0_A_PULL;
	u32 PMU_GPIO0_B_PULL;
	u32 PMU_GPIO0_C_PULL;
	u32 PMU_GPIO0_A_DRV;
	u32 PMU_GPIO0_B_DRV;
	u32 PMU_GPIO0_C_DRV;
	u32 PMU_GPIO_OP;
	u32 PMU_GPIO0_SEL18;
	u32 PMU_GPIO0_A_IOMUX;
	u32 PMU_GPIO0_B_IOMUX;
	u32 PMU_GPIO0_C_IOMUX;
	u32 PMU_GPIO0_D_IOMUX;
	u32 PMU_PMU_SYS_REG[4];
};

/*
 * CRU
 */
enum PLL_ID_TAG {
	APLL = 0,
	DPLL,
	CPLL,
	GPLL,
	PLL_MAX
};

#define PLL_RESET	(((0x1<<5)<<16) | (0x1<<5))
#define PLL_DE_RESET	(((0x1<<5)<<16) | (0x0<<5))
#define NR(n)	((0x3F<<(8+16)) | (((n)-1)<<8))
#define NO(n)	((0xF<<16) | ((n)-1))
#define NF(n)	((0x1FFF<<16) | ((n)-1))
#define NB(n)	((0xFFF<<16) | ((n)-1))

/*CRU Registers*/
struct cru_struct_tag {
	u32 CRU_PLL_CON[5][4];
	u32 CRU_MODE_CON;
	u32 RESERVED_1[(0x60 - 0x54) / 4];
	u32 CRU_CLKSEL_CON[43];
	u32 RESERVED_2[(0x160 - 0x10c) / 4];
	u32 CRU_CLKGATE_CON[19];
	u32 RESERVED_3[(0x1b0 - 0x1ac) / 4];
	u32 CRU_GLB_SRST_FST_VALUE;
	u32 CRU_GLB_SRST_SND_VALUE;
	u32 CRU_SOFTRST_CON[12];
	u32 CRU_MISC_CON;
	u32 CRU_GLB_CNT_TH;
	u32 CRU_TSADC_RST_CON;
	u32 RESERVED_4[(0x200 - 0x1f4) / 4];
	u32 CRU_SDMMC_CON[2];
	u32 CRU_SDIO0_CON[2];
	u32 CRU_SDIO1_CON[2];
	u32 CRU_EMMC_CON[2];
	/*other regigster unused in boot*/
};

/*
 * GRF
 */
/*REG FILE registers*/
struct reg_file_tag {
	u32 GRF_GPIO1A_IOMUX;
	u32 GRF_GPIO1B_IOMUX;
	u32 GRF_GPIO1C_IOMUX;
	u32 GRF_GPIO1D_IOMUX;
	u32 GRF_GPIO2A_IOMUX;
	u32 GRF_GPIO2B_IOMUX;
	u32 GRF_GPIO2C_IOMUX;
	u32 GRF_GPIO2D_IOMUX;
	u32 GRF_GPIO3A_IOMUX;
	u32 GRF_GPIO3B_IOMUX;
	u32 GRF_GPIO3C_IOMUX;
	u32 GRF_GPIO3DL_IOMUX;
	u32 GRF_GPIO3DH_IOMUX;
	u32 GRF_GPIO4AL_IOMUX;
	u32 GRF_GPIO4AH_IOMUX;
	u32 GRF_GPIO4BL_IOMUX;
	u32 GRF_GPIO4BH_IOMUX;
	u32 GRF_GPIO4C_IOMUX;
	u32 GRF_GPIO4D_IOMUX;
	u32 GRF_GPIO5A_IOMUX;
	u32 GRF_GPIO5B_IOMUX;
	u32 GRF_GPIO5C_IOMUX;
	u32 GRF_GPIO5D_IOMUX;
	u32 GRF_GPIO6A_IOMUX;
	u32 GRF_GPIO6B_IOMUX;
	u32 GRF_GPIO6C_IOMUX;
	u32 GRF_GPIO6D_IOMUX;
	u32 GRF_GPIO7A_IOMUX;
	u32 GRF_GPIO7B_IOMUX;
	u32 GRF_GPIO7CL_IOMUX;
	u32 GRF_GPIO7CH_IOMUX;
	u32 GRF_GPIO7D_IOMUX;
	u32 GRF_GPIO8A_IOMUX;
	u32 GRF_GPIO8B_IOMUX;
	u32 GRF_GPIO8C_IOMUX;
	u32 GRF_GPIO8D_IOMUX;
	u32 RESERVED_1[(0x100 - 0x90) / 4];
	u32 GRF_GPIO1L_SR;
	u32 GRF_GPIO1H_SR;
	u32 GRF_GPIO2L_SR;
	u32 GRF_GPIO2H_SR;
	u32 GRF_GPIO3L_SR;
	u32 GRF_GPIO3H_SR;
	u32 GRF_GPIO4L_SR;
	u32 GRF_GPIO4H_SR;
	u32 GRF_GPIO5L_SR;
	u32 GRF_GPIO5H_SR;
	u32 GRF_GPIO6L_SR;
	u32 GRF_GPIO6H_SR;
	u32 GRF_GPIO7L_SR;
	u32 GRF_GPIO7H_SR;
	u32 GRF_GPIO8L_SR;
	u32 GRF_GPIO8H_SR;
	u32 GRF_GPIO1A_P;
	u32 GRF_GPIO1B_P;
	u32 GRF_GPIO1C_P;
	u32 GRF_GPIO1D_P;
	u32 GRF_GPIO2A_P;
	u32 GRF_GPIO2B_P;
	u32 GRF_GPIO2C_P;
	u32 GRF_GPIO2D_P;
	u32 GRF_GPIO3A_P;
	u32 GRF_GPIO3B_P;
	u32 GRF_GPIO3C_P;
	u32 GRF_GPIO3D_P;
	u32 GRF_GPIO4A_P;
	u32 GRF_GPIO4B_P;
	u32 GRF_GPIO4C_P;
	u32 GRF_GPIO4D_P;
	u32 GRF_GPIO5A_P;
	u32 GRF_GPIO5B_P;
	u32 GRF_GPIO5C_P;
	u32 GRF_GPIO5D_P;
	u32 GRF_GPIO6A_P;
	u32 GRF_GPIO6B_P;
	u32 GRF_GPIO6C_P;
	u32 GRF_GPIO6D_P;
	u32 GRF_GPIO7A_P;
	u32 GRF_GPIO7B_P;
	u32 GRF_GPIO7C_P;
	u32 GRF_GPIO7D_P;
	u32 GRF_GPIO8A_P;
	u32 GRF_GPIO8B_P;
	u32 GRF_GPIO8C_P;
	u32 GRF_GPIO8D_P;
	u32 GRF_GPIO1A_E;
	u32 GRF_GPIO1B_E;
	u32 GRF_GPIO1C_E;
	u32 GRF_GPIO1D_E;
	u32 GRF_GPIO2A_E;
	u32 GRF_GPIO2B_E;
	u32 GRF_GPIO2C_E;
	u32 GRF_GPIO2D_E;
	u32 GRF_GPIO3A_E;
	u32 GRF_GPIO3B_E;
	u32 GRF_GPIO3C_E;
	u32 GRF_GPIO3D_E;
	u32 GRF_GPIO4A_E;
	u32 GRF_GPIO4B_E;
	u32 GRF_GPIO4C_E;
	u32 GRF_GPIO4D_E;
	u32 GRF_GPIO5A_E;
	u32 GRF_GPIO5B_E;
	u32 GRF_GPIO5C_E;
	u32 GRF_GPIO5D_E;
	u32 GRF_GPIO6A_E;
	u32 GRF_GPIO6B_E;
	u32 GRF_GPIO6C_E;
	u32 GRF_GPIO6D_E;
	u32 GRF_GPIO7A_E;
	u32 GRF_GPIO7B_E;
	u32 GRF_GPIO7C_E;
	u32 GRF_GPIO7D_E;
	u32 GRF_GPIO8A_E;
	u32 GRF_GPIO8B_E;
	u32 GRF_GPIO8C_E;
	u32 GRF_GPIO8D_E;
	u32 GRF_GPIO_SMT;
	u32 GRF_SOC_CON[15];
	u32 GRF_SOC_STATUS[23];
	u32 RESERVED_2[(0x2e0 - 0x2dc) / 4];
	u32 GRF_DMAC2_CON[4];
	u32 GRF_DDRC0_CON0;
	u32 GRF_DDRC1_CON0;
	u32 GRF_CPU_CON[5];
	u32 RESERVED_3[(0x318 - 0x30c) / 4];
	u32 GRF_CPU_STATUS0;
	u32 RESERVED_4[(0x320 - 0x31c) / 4];
	u32 GRF_UOC0_CON[5];
	u32 GRF_UOC1_CON[5];
	u32 GRF_UOC2_CON[4];
	u32 GRF_UOC3_CON[2];
	u32 GRF_UOC4_CON[2];
	u32 GRF_DLL_CON[3];
	u32 GRF_DLL_STATUS[3];
	u32 GRF_IO_VSEL;
	u32 GRF_SARADC_TESTBIT;
	u32 GRF_TSADC_TESTBIT_L;
	u32 GRF_TSADC_TESTBIT_H;
	u32 GRF_OS_REG[4];
	u32 GRF_FAST_BOOT_ADDR;
	u32 GRF_SOC_CON15;
	u32 GRF_SOC_CON16;
};

/*
 * PCTL
 */
/*SCTL*/
#define INIT_STATE	(0)
#define CFG_STATE	(1)
#define GO_STATE	(2)
#define SLEEP_STATE	(3)
#define WAKEUP_STATE	(4)

/*STAT*/
#define INIT_MEN	(0)
#define CONFIG	(1)
#define CONFIG_REG	(2)
#define ACCESS	(3)
#define ACCESS_REG	(4)
#define LOW_POWER	(5)
#define LOW_POWER_ENTRY_REQ	(6)
#define LOW_POWER_EXIT_REG	(7)

/*MCFG*/
#define MDDR_LPDDR2_CLK_STOP_IDLE(n)	((n)<<24)
#define PD_IDLE(n)	((n)<<8)
#define MDDR_EN	(2<<22)
#define LPDDR2_EN	(3<<22)
#define DDR2_EN	(0<<5)
#define DDR3_EN	(1<<5)
#define LPDDR2_S2	(0<<6)
#define LPDDR2_S4	(1<<6)
#define MDDR_LPDDR2_BL_2	(0<<20)
#define MDDR_LPDDR2_BL_4	(1<<20)
#define MDDR_LPDDR2_BL_8	(2<<20)
#define MDDR_LPDDR2_BL_16	(3<<20)
#define DDR2_DDR3_BL_4	(0)
#define DDR2_DDR3_BL_8	(1)
#define tfaw_cfg(n)	(((n)-4)<<18)
#define PD_EXIT_SLOW	(0<<17)
#define PD_EXIT_FAST	(1<<17)
#define pd_type(n)	((n)<<16)
#define two_t_en(n)	((n)<<3)
#define bl8int_en(n)	((n)<<2)
#define cke_or_en(n)	((n)<<1)

/*POWCTL*/
#define POWER_UP_START	(1<<0)

/*POWSTAT*/
#define POWER_UP_DONE	(1<<0)

/*DFISTSTAT0*/
#define DFI_INIT_COMPLETE	(1<<0)

/*CMDTSTAT*/
#define CMD_TSTAT	(1<<0)

/*CMDTSTATEN*/
#define CMD_TSTAT_EN	(1<<1)

/*MCMD*/
#define DESELECT_CMD	(0)
#define PREA_CMD	(1)
#define REF_CMD	(2)
#define MRS_CMD	(3)
#define ZQCS_CMD	(4)
#define ZQCL_CMD	(5)
#define RSTL_CMD	(6)
#define MRR_CMD	(8)
#define DPDE_CMD	(9)

#define lpddr2_op(n)	((n)<<12)
#define lpddr2_ma(n)	((n)<<4)

#define bank_addr(n)	((n)<<17)
#define cmd_addr(n)	((n)<<4)

#define START_CMD	(1u<<31)

union stat_tag {
	u32 d32;
	struct {
		unsigned ctl_stat:3;
		unsigned reserved_3:1;
		unsigned lp_trig:3;
		unsigned reserved_7_31:25;
	} b;
};

union scfg_tag {
	u32 d32;
	struct {
		unsigned hw_low_power_en:1;
		unsigned reserved_1_5:5;
		unsigned nfifo_nif1_dis:1;
		unsigned reserved_7:1;
		unsigned bbflags_timing:4;
		unsigned reserved_12_31:20;
	} b;
};

/* DDR Controller register struct */
struct ddr_ctl_reg_tag {
	/*Operational State, Control, and Status Registers*/
	union scfg_tag SCFG;
	volatile u32 SCTL;
	union stat_tag STAT;
	volatile u32 INTRSTAT;
	u32 RESERVED_0[(0x40 - 0x10) / 4];
	/*Initailization Control and Status Registers*/
	volatile u32 MCMD;
	volatile u32 POWCTL;
	volatile u32 POWSTAT;
	volatile u32 CMDTSTAT;
	volatile u32 CMDTSTATEN;
	u32 RESERVED_1[(0x60 - 0x54) / 4];
	volatile u32 MRRCFG0;
	volatile u32 MRRSTAT0;
	volatile u32 MRRSTAT1;
	u32 RESERVED_2[(0x7c - 0x6c) / 4];
	/*Memory Control and Status Registers*/
	volatile u32 MCFG1;
	volatile u32 MCFG;
	volatile u32 PPCFG;
	volatile u32 MSTAT;
	volatile u32 LPDDR2ZQCFG;
	u32 RESERVED_3;
	/*DTU Control and Status Registers*/
	volatile u32 DTUPDES;
	volatile u32 DTUNA;
	volatile u32 DTUNE;
	volatile u32 DTUPRD0;
	volatile u32 DTUPRD1;
	volatile u32 DTUPRD2;
	volatile u32 DTUPRD3;
	volatile u32 DTUAWDT;
	u32 RESERVED_4[(0xc0 - 0xb4) / 4];
	/*Memory Timing Registers*/
	volatile u32 TOGCNT1U;
	volatile u32 TINIT;
	volatile u32 TRSTH;
	volatile u32 TOGCNT100N;
	volatile u32 TREFI;
	volatile u32 TMRD;
	volatile u32 TRFC;
	volatile u32 TRP;
	volatile u32 TRTW;
	volatile u32 TAL;
	volatile u32 TCL;
	volatile u32 TCWL;
	volatile u32 TRAS;
	volatile u32 TRC;
	volatile u32 TRCD;
	volatile u32 TRRD;
	volatile u32 TRTP;
	volatile u32 TWR;
	volatile u32 TWTR;
	volatile u32 TEXSR;
	volatile u32 TXP;
	volatile u32 TXPDLL;
	volatile u32 TZQCS;
	volatile u32 TZQCSI;
	volatile u32 TDQS;
	volatile u32 TCKSRE;
	volatile u32 TCKSRX;
	volatile u32 TCKE;
	volatile u32 TMOD;
	volatile u32 TRSTL;
	volatile u32 TZQCL;
	volatile u32 TMRR;
	volatile u32 TCKESR;
	volatile u32 TDPD;
	u32 RESERVED_5[(0x180 - 0x148) / 4];
	/*ECC Configuration, Control, and Status Registers*/
	volatile u32 ECCCFG;
	volatile u32 ECCTST;
	volatile u32 ECCCLR;
	volatile u32 ECCLOG;
	u32 RESERVED_6[(0x200 - 0x190) / 4];
	/*DTU Control and Status Registers*/
	volatile u32 DTUWACTL;
	volatile u32 DTURACTL;
	volatile u32 DTUCFG;
	volatile u32 DTUECTL;
	volatile u32 DTUWD0;
	volatile u32 DTUWD1;
	volatile u32 DTUWD2;
	volatile u32 DTUWD3;
	volatile u32 DTUWDM;
	volatile u32 DTURD0;
	volatile u32 DTURD1;
	volatile u32 DTURD2;
	volatile u32 DTURD3;
	volatile u32 DTULFSRWD;
	volatile u32 DTULFSRRD;
	volatile u32 DTUEAF;
	/*DFI Control Registers*/
	volatile u32 DFITCTRLDELAY;
	volatile u32 DFIODTCFG;
	volatile u32 DFIODTCFG1;
	volatile u32 DFIODTRANKMAP;
	/*DFI Write Data Registers*/
	volatile u32 DFITPHYWRDATA;
	volatile u32 DFITPHYWRLAT;
	u32 RESERVED_7[(0x260 - 0x258) / 4];
	volatile u32 DFITRDDATAEN;
	volatile u32 DFITPHYRDLAT;
	u32 RESERVED_8[(0x270 - 0x268) / 4];
	/*DFI Update Registers*/
	volatile u32 DFITPHYUPDTYPE0;
	volatile u32 DFITPHYUPDTYPE1;
	volatile u32 DFITPHYUPDTYPE2;
	volatile u32 DFITPHYUPDTYPE3;
	volatile u32 DFITCTRLUPDMIN;
	volatile u32 DFITCTRLUPDMAX;
	volatile u32 DFITCTRLUPDDLY;
	u32 RESERVED_9;
	volatile u32 DFIUPDCFG;
	volatile u32 DFITREFMSKI;
	volatile u32 DFITCTRLUPDI;
	u32 RESERVED_10[(0x2ac - 0x29c) / 4];
	volatile u32 DFITRCFG0;
	volatile u32 DFITRSTAT0;
	volatile u32 DFITRWRLVLEN;
	volatile u32 DFITRRDLVLEN;
	volatile u32 DFITRRDLVLGATEEN;
	/*DFI Status Registers*/
	volatile u32 DFISTSTAT0;
	volatile u32 DFISTCFG0;
	volatile u32 DFISTCFG1;
	u32 RESERVED_11;
	volatile u32 DFITDRAMCLKEN;
	volatile u32 DFITDRAMCLKDIS;
	volatile u32 DFISTCFG2;
	volatile u32 DFISTPARCLR;
	volatile u32 DFISTPARLOG;
	u32 RESERVED_12[(0x2f0 - 0x2e4) / 4];
	/*DFI Low Power Registers*/
	volatile u32 DFILPCFG0;
	u32 RESERVED_13[(0x300 - 0x2f4) / 4];
	/*DFI Training 2 Registers*/
	volatile u32 DFITRWRLVLRESP0;
	volatile u32 DFITRWRLVLRESP1;
	volatile u32 DFITRWRLVLRESP2;
	volatile u32 DFITRRDLVLRESP0;
	volatile u32 DFITRRDLVLRESP1;
	volatile u32 DFITRRDLVLRESP2;
	volatile u32 DFITRWRLVLDELAY0;
	volatile u32 DFITRWRLVLDELAY1;
	volatile u32 DFITRWRLVLDELAY2;
	volatile u32 DFITRRDLVLDELAY0;
	volatile u32 DFITRRDLVLDELAY1;
	volatile u32 DFITRRDLVLDELAY2;
	volatile u32 DFITRRDLVLGATEDELAY0;
	volatile u32 DFITRRDLVLGATEDELAY1;
	volatile u32 DFITRRDLVLGATEDELAY2;
	volatile u32 DFITRCMD;
	u32 RESERVED_14[(0x3f8 - 0x340) / 4];
	/*IP Status Registers*/
	volatile u32 IPVR;
	volatile u32 IPTR;
};

/*
 * PUBL
 */
/*PIR*/
#define INIT	(1<<0)
#define DLLSRST	(1<<1)
#define DLLLOCK	(1<<2)
#define ZCAL	(1<<3)
#define ITMSRST	(1<<4)
#define DRAMRST	(1<<5)
#define DRAMINIT	(1<<6)
#define QSTRN	(1<<7)
#define EYETRN	(1<<8)
#define ICPC	(1<<16)
#define DLLBYP	(1<<17)
#define CTLDINIT	(1<<18)
#define CLRSR	(1<<28)
#define LOCKBYP	(1<<29)
#define ZCALBYP	(1<<30)
#define INITBYP	(1u<<31)

/*PGCR*/
#define DFTLMT(n)	((n)<<3)
#define DFTCMP(n)	((n)<<2)
#define DQSCFG(n)	((n)<<1)
#define ITMDMD(n)	((n)<<0)
#define RANKEN(n)	((n)<<18)

/*PGSR*/
#define IDONE	(1<<0)
#define DLDONE	(1<<1)
#define ZCDONE	(1<<2)
#define DIDONE	(1<<3)
#define DTDONE	(1<<4)
#define DTERR	(1<<5)
#define DTIERR	(1<<6)
#define DFTERR	(1<<7)
#define TQ	(1u<<31)

/*PTR0*/
#define T_ITMSRST(n)	((n)<<18)
#define T_DLLLOCK(n)	((n)<<6)
#define T_DLLSRST(n)	((n)<<0)

/*PTR1*/
#define T_DINIT1(n)	((n)<<19)
#define T_DINIT0(n)	((n)<<0)

/*PTR2*/
#define T_DINIT3(n)	((n)<<17)
#define T_DINIT2(n)	((n)<<0)

/*DSGCR*/
#define DQSGE(n)	((n)<<8)
#define DQSGX(n)	((n)<<5)

union dcr_tag {
	u32 d32;
	struct {
		unsigned ddr_md:3;
		unsigned ddr_8_bnk:1;
		unsigned pdq:3;
		unsigned mprdq:1;
		unsigned ddrtype:2;
		unsigned reserved_10_26:17;
		unsigned nosra:1;
		unsigned ddr2t:1;
		unsigned udimm:1;
		unsigned rdimm:1;
		unsigned tpd:1;
	} b;
};

struct datx8_reg_tag {
	/*DATX8 General Configuration Register*/
	volatile u32 dxgcr;
	/*DATX8 General Status Register*/
	volatile u32 DXGSR[2];
	/*DATX8 DLL Control Register*/
	volatile u32 dxdllcr;
	/*DATX8 DQ Timing Register*/
	volatile u32 dxdqtr;
	/*DATX8 DQS Timing Register*/
	volatile u32 dxdqstr;
	u32 reserved[0x80 - 0x76];
};

/* DDR PHY register struct */
struct ddr_phy_reg_tag {
	/*Revision Identification Register*/
	volatile u32 RIDR;
	/*PHY Initialization Register*/
	volatile u32 PIR;
	/*PHY General Configuration Register*/
	volatile u32 PGCR;
	/*PHY General Status Register*/
	volatile u32 PGSR;
	/*DLL General Control Register*/
	volatile u32 DLLGCR;
	/*AC DLL Control Register*/
	volatile u32 ACDLLCR;
	/*PHY Timing Registers 0-2*/
	volatile u32 PTR[3];
	/*AC I/O Configuration Register*/
	volatile u32 ACIOCR;
	/*DATX8 Common Configuration Register*/
	volatile u32 DXCCR;
	/*DDR System General Configuration Register*/
	volatile u32 DSGCR;
	/*DRAM Configuration Register*/
	union dcr_tag DCR;
	/*DRAM Timing Parameters Register 0-2*/
	volatile u32 DTPR[3];
	/*Mode Register 0-3*/
	volatile u32 MR[4];
	/*ODT Configuration Register*/
	volatile u32 ODTCR;
	/*Data Training Address Register*/
	volatile u32 DTAR;
	/*Data Training Data Register 0-1*/
	volatile u32 DTDR[2];

	u32 RESERVED_1[0x30 - 0x18];
	u32 DCU[0x38 - 0x30];
	u32 RESERVED_2[0x40 - 0x38];
	u32 BIST[0x51 - 0x40];
	u32 RESERVED_3[0x60 - 0x51];

	/*ZQ 0-3 Impedance Control Register 0-1*/
	volatile u32 ZQ0CR[2];
	volatile u32 ZQ0SR[2];
	volatile u32 ZQ1CR[2];
	volatile u32 ZQ1SR[2];
	volatile u32 ZQ2CR[2];
	volatile u32 ZQ2SR[2];
	volatile u32 ZQ3CR[2];
	volatile u32 ZQ3SR[2];

	volatile struct datx8_reg_tag DATX8[9];
};

struct msch_reg_tag {
	volatile u32 coreid;
	volatile u32 revisionid;
	volatile u32 ddrconf;
	volatile union noc_timing_tag ddrtiming;
	volatile u32 ddrmode;
	volatile u32 readlatency;
	u32 reserved[(0x38 - 0x18) / 4];
	volatile union noc_activate_tag activate;
	volatile u32 devtodev;
};

#define GET_DDR3_DS_ODT()	((0x1<<28) | (0x2<<15) | (0x2<<10) | \
		(0x19<<5) | 0x19)
#define GET_LPDDR2_DS_ODT()	((0x1<<28) | (0x2<<15) | (0x2<<10) | \
		(0x19<<5) | 0x19)
#define GET_LPDDR3_DS_ODT()	((0x1<<28) | (0x2<<15) | (0x2<<10) | \
		(0x19<<5) | 0x19)
#define READ_GRF_REG()	(p_grf_reg->GRF_SOC_CON[0])
#define GET_DPLL_LOCK_STATUS()	(p_grf_reg->GRF_SOC_STATUS[1] & (1<<5))

__sramdata struct dmc_regtiming g_ddr_timing;

struct channel_info_tag {
	volatile struct ddr_ctl_reg_tag *p_ddr_reg;
	volatile struct ddr_phy_reg_tag *p_phy_reg;
	volatile struct msch_reg_tag *p_msch_reg;
	enum dram_type_tag mem_type;
};

struct dmc_sram {
	u32 cur_freq;
	u32 target_freq;
	u32 freq_slew;
	u32 dqstr_value;
	u32 arm_freq;

	u32 channel_num;
	u32 dtar[NUM_MC_CHANNEL_MAX];

	void __iomem *sram;

	u32 ddr_type;
	u32 odt_disable_freq;
	u32 dll_disable_freq;
	u32 sr_enable_freq;
	u32 pd_enable_freq;
	u32 sr_cnt;
	u32 pd_cnt;

	struct dmc_regtiming *regtiming;
};

__sramdata volatile struct cru_struct_tag *p_cru_reg;
__sramdata volatile struct reg_file_tag *p_grf_reg;
__sramdata volatile struct pmu_file_tag *p_pmu_reg;
__sramdata struct channel_info_tag ddr_ch[2];

__sramdata struct dmc_sram g_dmc_sram;
static __sramdata u32 clkr;
static __sramdata u32 clkf;
static __sramdata u32 clkod;

__sramdata volatile u32 loops_per_us;

#define LPJ_100MHZ  999456UL

void __sramfunc ddr_delayus(u32 us)
{
	do {
		volatile unsigned int i = (loops_per_us * us);
		if (i < 7)
			i = 7;
		barrier();
		asm volatile (".align 4; 1: subs %0, %0, #1; bne 1b;" :
			"+r" (i));
	} while (0);
}

void __sramfunc ddr_copy(uint64_t *p_dest, uint64_t *p_src, u32 w_word)
{
	u32 i;

	for (i = 0; i < w_word; i++)
		p_dest[i] = p_src[i];
}

u32 __sramfunc rk3288_dmc_get_pll_freq(u32 pll_id)
{
	uint32_t ret = 0;

	/* when DPLL Normal mode: freq = (Fin/NR)*NF/OD
	 * NF = 2*(CLKF+1)  NR = CLKR+1  OD = 2^CLKOD
	 */
	if (((p_cru_reg->CRU_MODE_CON >> (0 * 4)) & 3) == 1)
		ret = 24 * ((p_cru_reg->CRU_PLL_CON[0][1] & 0xffff) + 1) /
		      ((((p_cru_reg->CRU_PLL_CON[0][0] >> 8) & 0x3f) + 1) *
		       ((p_cru_reg->CRU_PLL_CON[0][0] & 0x3F) + 1));
	else
		ret = 24;

	return ret;
}

u32 __sramfunc rk3288_dmc_set_dpll(u32 nmhz, u32 set)
{
	u32 ret = 0;
	int delay;

	if (nmhz == 24) {
		ret = 24;
		goto out;
	}

	if (set == 0) {
		if (nmhz <= 150)
			clkod = 8;
		else if (nmhz <= 200)
			clkod = 6;
		else if (nmhz <= 300)
			clkod = 4;
		else if (nmhz <= 600)
			clkod = 2;
		else
			clkod = 1;

		clkr = 1;
		clkf = (nmhz * clkr * clkod) / 24;
		ret = (24 * clkf) / (clkr * clkod);
	} else {
		/*PLL slow-mode*/
		p_cru_reg->CRU_MODE_CON = ((0 << ((1) * 4)) |
					  (0x3 << (16 + (1) * 4)));
		dsb();

		p_cru_reg->CRU_PLL_CON[DPLL][3] = PLL_RESET;
		ddr_delayus(1);
		p_cru_reg->CRU_PLL_CON[DPLL][0] = NR(clkr) | NO(clkod);
		p_cru_reg->CRU_PLL_CON[DPLL][1] = NF(clkf);
		p_cru_reg->CRU_PLL_CON[DPLL][2] = NB(clkf >> 1);
		ddr_delayus(1);
		p_cru_reg->CRU_PLL_CON[DPLL][3] = PLL_DE_RESET;
		dsb();

		delay = 1000;
		while (delay > 0) {
			if (GET_DPLL_LOCK_STATUS())
				break;
			ddr_delayus(1);
			delay--;
		}

		/*clk_ddr_src = DDR PLL,clk_ddr_src:clk_ddrphy = 1:1*/
		p_cru_reg->CRU_CLKSEL_CON[26] = ((0x3 | (0x1 << 2)) << 16) |
						(0 << 2) | 0;
		dsb();
		/*PLL normal*/
		p_cru_reg->CRU_MODE_CON = ((1 << ((1) * 4)) |
					  (0x3 << (16 + (1) * 4)));
		dsb();
	}

out:
	return ret;
}

static void __sramfunc idle_port(void)
{
	register int i = 0, j = 0;
	u32 clk_gate[19];

	p_pmu_reg->PMU_IDLE_REQ |= IDLE_REQ_CORE_CFG;
	dsb();
	while ((p_pmu_reg->PMU_IDLE_ST & IDLE_CORE) == 0)
		;

	/*save clock gate status*/
	for (i = 0; i < 19; i++)
		clk_gate[i] = p_cru_reg->CRU_CLKGATE_CON[i];

	/*enable all clock gate for request idle*/
	for (i = 0; i < 19; i++)
		p_cru_reg->CRU_CLKGATE_CON[i] = 0xffff0000;

	i = p_pmu_reg->PMU_PWRDN_ST;
	j = IDLE_REQ_DMA_CFG;

	if ((i & PD_PERI_PWR_ST) == 0)
		j |= IDLE_REQ_PERI_CFG;

	if ((i & PD_VIDEO_PWR_ST) == 0)
		j |= IDLE_REQ_VIDEO_CFG;

	if ((i & PD_GPU_PWR_ST) == 0)
		j |= IDLE_REQ_GPU_CFG;

	if ((i & PD_HEVC_PWR_ST) == 0)
		j |= IDLE_REQ_HEVE_CFG;

	if ((i & PD_VIO_PWR_ST) == 0)
		j |= IDLE_REQ_VIO_CFG;

	p_pmu_reg->PMU_IDLE_REQ |= j;
	dsb();

	while ((p_pmu_reg->PMU_IDLE_ST & j) != j)
		;
	/*resume clock gate status*/
	for (i = 0; i < 19; i++)
		p_cru_reg->CRU_CLKGATE_CON[i] = (clk_gate[i] | 0xffff0000);
}

static inline void deidle_port(void)
{
	register int i, j;
	u32 clk_gate[19];

	/*save clock gate status*/
	for (i = 0; i < 19; i++)
		clk_gate[i] = p_cru_reg->CRU_CLKGATE_CON[i];

	/*enable all clock gate for request idle*/
	for (i = 0; i < 19; i++)
		p_cru_reg->CRU_CLKGATE_CON[i] = 0xffff0000;

	i = p_pmu_reg->PMU_PWRDN_ST;
	j = IDLE_REQ_DMA_CFG;

	if ((i & PD_PERI_PWR_ST) == 0)
		j |= IDLE_REQ_PERI_CFG;

	if ((i & PD_VIDEO_PWR_ST) == 0)
		j |= IDLE_REQ_VIDEO_CFG;

	if ((i & PD_GPU_PWR_ST) == 0)
		j |= IDLE_REQ_GPU_CFG;

	if ((i & PD_HEVC_PWR_ST) == 0)
		j |= IDLE_REQ_HEVE_CFG;

	if ((i & PD_VIO_PWR_ST) == 0)
		j |= IDLE_REQ_VIO_CFG;

	p_pmu_reg->PMU_IDLE_REQ &= ~j;
	dsb();
	while ((p_pmu_reg->PMU_IDLE_ST & j) != 0)
		;

	p_pmu_reg->PMU_IDLE_REQ &= ~IDLE_REQ_CORE_CFG;
	dsb();
	while ((p_pmu_reg->PMU_IDLE_ST & IDLE_CORE) != 0)
		;

	/*resume clock gate status*/
	for (i = 0; i < 19; i++)
		p_cru_reg->CRU_CLKGATE_CON[i] = (clk_gate[i] | 0xffff0000);
}

static void __sramfunc ddr_reset_dll(u32 ch)
{
	volatile struct ddr_ctl_reg_tag *p_ddr_reg = ddr_ch[ch].p_ddr_reg;
	volatile struct ddr_phy_reg_tag *p_phy_reg = ddr_ch[ch].p_phy_reg;

	p_phy_reg->ACDLLCR &= ~0x40000000;
	p_phy_reg->DATX8[0].dxdllcr &= ~0x40000000;
	p_phy_reg->DATX8[1].dxdllcr &= ~0x40000000;
	if (!(p_ddr_reg->PPCFG & 1)) {
		p_phy_reg->DATX8[2].dxdllcr &= ~0x40000000;
		p_phy_reg->DATX8[3].dxdllcr &= ~0x40000000;
	}
	ddr_delayus(1);
	p_phy_reg->ACDLLCR |= 0x40000000;
	p_phy_reg->DATX8[0].dxdllcr |= 0x40000000;
	p_phy_reg->DATX8[1].dxdllcr |= 0x40000000;
	if (!(p_ddr_reg->PPCFG & 1)) {
		p_phy_reg->DATX8[2].dxdllcr |= 0x40000000;
		p_phy_reg->DATX8[3].dxdllcr |= 0x40000000;
	}
	ddr_delayus(1);
}

static __sramfunc void ddr_move_to_lowpower_state(u32 ch)
{
	register u32 value;
	register volatile struct ddr_ctl_reg_tag *p_ddr_reg =
		ddr_ch[ch].p_ddr_reg;

	while (1) {
		value = p_ddr_reg->STAT.b.ctl_stat;
		if (value == LOW_POWER)
			break;

		switch (value) {
		case INIT_MEN:
			/*INIT_MEN->Config->ACCESS->LOW_POWER*/
			p_ddr_reg->SCTL = CFG_STATE;
			dsb();
			while ((p_ddr_reg->STAT.b.ctl_stat) != CONFIG)
				;
			p_ddr_reg->SCTL = GO_STATE;
			dsb();
			while ((p_ddr_reg->STAT.b.ctl_stat) != ACCESS)
				;
			p_ddr_reg->SCTL = SLEEP_STATE;
			dsb();
			while ((p_ddr_reg->STAT.b.ctl_stat) != LOW_POWER)
				;
			break;
		case CONFIG:
			/*CONFIG->ACCESS->LOW_POWER*/
			p_ddr_reg->SCTL = GO_STATE;
			dsb();
			while ((p_ddr_reg->STAT.b.ctl_stat) != ACCESS)
				;
			p_ddr_reg->SCTL = SLEEP_STATE;
			dsb();
			while ((p_ddr_reg->STAT.b.ctl_stat) != LOW_POWER)
				;
			break;
		case ACCESS:
			p_ddr_reg->SCTL = SLEEP_STATE;
			dsb();
			while ((p_ddr_reg->STAT.b.ctl_stat) != LOW_POWER)
				;
			break;
		default:
			break;
		}
	}
}

static __sramfunc void ddr_move_to_access_state(u32 ch)
{
	register u32 value;
	register volatile struct ddr_ctl_reg_tag *p_ddr_reg =
		ddr_ch[ch].p_ddr_reg;
	register volatile struct ddr_phy_reg_tag *p_phy_reg =
		ddr_ch[ch].p_phy_reg;

	/*set auto self-refresh idle*/
	p_ddr_reg->MCFG1 =
		(p_ddr_reg->MCFG1 & 0xffffff00) | g_dmc_sram.sr_cnt | (1 << 31);
	dsb();

	while (1) {
		value = p_ddr_reg->STAT.b.ctl_stat;
		if ((value == ACCESS) ||
		    ((p_ddr_reg->STAT.b.lp_trig == 1) &&
		     ((p_ddr_reg->STAT.b.ctl_stat) == LOW_POWER))) {
			break;
		}
		switch (value) {
		case LOW_POWER:
			p_ddr_reg->SCTL = WAKEUP_STATE;
			dsb();
			while ((p_ddr_reg->STAT.b.ctl_stat) != ACCESS)
				;
			while ((p_phy_reg->PGSR & DLDONE) != DLDONE)
				;
			break;
		case INIT_MEN:
			/*INIT_MEN->CONFIG->ACCESS*/
			p_ddr_reg->SCTL = CFG_STATE;
			dsb();
			while ((p_ddr_reg->STAT.b.ctl_stat) != CONFIG)
				;
			p_ddr_reg->SCTL = GO_STATE;
			dsb();
			while (!(((p_ddr_reg->STAT.b.ctl_stat) == ACCESS) ||
				 ((p_ddr_reg->STAT.b.lp_trig == 1) &&
				  ((p_ddr_reg->STAT.b.ctl_stat) == LOW_POWER))))
				;
			break;
		case CONFIG:
			p_ddr_reg->SCTL = GO_STATE;
			dsb();
			while (!(((p_ddr_reg->STAT.b.ctl_stat) == ACCESS) ||
				 ((p_ddr_reg->STAT.b.lp_trig == 1) &&
				  ((p_ddr_reg->STAT.b.ctl_stat) == LOW_POWER))))
				;
			break;
		default:
			break;
		}
	}
	/* de_hw_wakeup :enable auto sr if sr_idle != 0 */
	p_grf_reg->GRF_SOC_CON[0] = (1 << (16 + 5 + ch)) |
				   (0 << (5 + ch));
	dsb();
}

static __sramfunc void ddr_move_to_config_state(u32 ch)
{
	register u32 value;
	register volatile struct ddr_ctl_reg_tag *p_ddr_reg =
		ddr_ch[ch].p_ddr_reg;
	register volatile struct ddr_phy_reg_tag *p_phy_reg =
		ddr_ch[ch].p_phy_reg;

	/* hw_wakeup :disable auto sr */
	p_grf_reg->GRF_SOC_CON[0] = (1 << (16 + 5 + ch)) |
				   (1 << (5 + ch));
	dsb();

	while (1) {
		value = p_ddr_reg->STAT.b.ctl_stat;
		if (value == CONFIG)
			break;

		switch (value) {
		case LOW_POWER:
			/*LOW_POWER->ACCESS->CONFIG*/
			p_ddr_reg->SCTL = WAKEUP_STATE;
			dsb();
			while ((p_ddr_reg->STAT.b.ctl_stat) != ACCESS)
				;
			while ((p_phy_reg->PGSR & DLDONE) != DLDONE)
				;
			p_ddr_reg->SCTL = CFG_STATE;
			dsb();
			while ((p_ddr_reg->STAT.b.ctl_stat) != CONFIG)
				;
			break;
		case ACCESS:
		case INIT_MEN:
			p_ddr_reg->SCTL = CFG_STATE;
			dsb();
			while ((p_ddr_reg->STAT.b.ctl_stat) != CONFIG)
				;
			break;
		default:
			break;
		}
	}
}

static void __sramfunc ddr_send_command(u32 ch, u32 rank, u32 cmd, u32 arg)
{
	volatile struct ddr_ctl_reg_tag *p_ddr_reg = ddr_ch[ch].p_ddr_reg;

	p_ddr_reg->MCMD = (START_CMD | (rank << 20) | arg | cmd);
	dsb();
	while (p_ddr_reg->MCMD & START_CMD)
		;
}

/*ddr data training trigger
 *0  DTT succeed
 *!0 DTT fail
 */
static u32 __sramfunc ddr_data_training_trigger(u32 ch)
{
	u32 cs;
	volatile struct ddr_ctl_reg_tag *p_ddr_reg = ddr_ch[ch].p_ddr_reg;
	volatile struct ddr_phy_reg_tag *p_phy_reg = ddr_ch[ch].p_phy_reg;

	/* disable auto refresh*/
	p_ddr_reg->TREFI = 0;
	dsb();
	if ((ddr_ch[ch].mem_type != LPDDR2) &&
	    (ddr_ch[ch].mem_type != LPDDR3)) {
		/* passive window*/
		p_phy_reg->PGCR |= (1 << 1);
	}
	/* clear DTDONE status*/
	p_phy_reg->PIR |= CLRSR;
	cs = ((p_phy_reg->PGCR >> 18) & 0xF);
	/*use cs0 dtt*/
	p_phy_reg->PGCR = (p_phy_reg->PGCR & (~(0xF << 18))) | (1 << 18);
	/* trigger DTT*/
	p_phy_reg->PIR |= INIT | QSTRN | LOCKBYP | ZCALBYP | CLRSR | ICPC;
	return cs;
}

/*ddr data training
 *0  DTT succeed
 *!0 DTT fail
 */
static u32 __sramfunc ddr_data_training(u32 ch, u32 cs)
{
	u32 i, byte;
	volatile struct ddr_ctl_reg_tag *p_ddr_reg = ddr_ch[ch].p_ddr_reg;
	volatile struct ddr_phy_reg_tag *p_phy_reg = ddr_ch[ch].p_phy_reg;

	/* wait echo byte DTDONE*/
	while ((p_phy_reg->DATX8[0].DXGSR[0] & 1) != 1)
		;
	while ((p_phy_reg->DATX8[1].DXGSR[0] & 1) != 1)
		;
	if (!(p_ddr_reg->PPCFG & 1)) {
		while ((p_phy_reg->DATX8[2].DXGSR[0] & 1) != 1)
			;
		while ((p_phy_reg->DATX8[3].DXGSR[0] & 1) != 1)
			;
		byte = 4;
	}

	/*restore cs*/
	p_phy_reg->PGCR = (p_phy_reg->PGCR & (~(0xF << 18))) | (cs << 18);

	for (i = 0; i < byte; i++) {
		p_phy_reg->DATX8[i].dxdqstr =
			(p_phy_reg->DATX8[i].dxdqstr & (~((0x7 << 3) |
				(0x3 << 14)))) |
			((p_phy_reg->DATX8[i].dxdqstr & 0x7) << 3) |
			(((p_phy_reg->DATX8[i].dxdqstr >> 12) & 0x3) << 14);
	}

	/* send some auto refresh to complement the lost while DTT*/
	if (cs > 1) {
		ddr_send_command(ch, cs, REF_CMD, 0);
		ddr_send_command(ch, cs, REF_CMD, 0);
		ddr_send_command(ch, cs, REF_CMD, 0);
		ddr_send_command(ch, cs, REF_CMD, 0);
	} else {
		ddr_send_command(ch, cs, REF_CMD, 0);
		ddr_send_command(ch, cs, REF_CMD, 0);
	}

	if ((ddr_ch[ch].mem_type != LPDDR2) &&
	    (ddr_ch[ch].mem_type != LPDDR3)) {
		/* active window*/
		p_phy_reg->PGCR &= ~(1 << 1);
	}

	/* resume auto refresh*/
	p_ddr_reg->TREFI = g_dmc_sram.regtiming->ctl_timing.trefi;

	if (p_phy_reg->PGSR & DTERR)
		return -1;
	else
		return 0;
}

static void __sramfunc ddr_set_dll_bypass(u32 ch, u32 freq)
{
	volatile struct ddr_ctl_reg_tag *p_ddr_reg = ddr_ch[ch].p_ddr_reg;
	volatile struct ddr_phy_reg_tag *p_phy_reg = ddr_ch[ch].p_phy_reg;

	if (freq <= 150) {
		p_phy_reg->DLLGCR &= ~(1 << 23);
		p_phy_reg->ACDLLCR |= 0x80000000;
		p_phy_reg->DATX8[0].dxdllcr |= 0x80000000;
		p_phy_reg->DATX8[1].dxdllcr |= 0x80000000;
		p_phy_reg->DATX8[2].dxdllcr |= 0x80000000;
		p_phy_reg->DATX8[3].dxdllcr |= 0x80000000;
		p_phy_reg->PIR |= DLLBYP;
	} else if (freq <= 250) {
		p_phy_reg->DLLGCR |= (1 << 23);
		p_phy_reg->ACDLLCR |= 0x80000000;
		p_phy_reg->DATX8[0].dxdllcr |= 0x80000000;
		p_phy_reg->DATX8[1].dxdllcr |= 0x80000000;
		p_phy_reg->DATX8[2].dxdllcr |= 0x80000000;
		p_phy_reg->DATX8[3].dxdllcr |= 0x80000000;
		p_phy_reg->PIR |= DLLBYP;
	} else {
		p_phy_reg->DLLGCR &= ~(1 << 23);
		p_phy_reg->ACDLLCR &= ~0x80000000;
		p_phy_reg->DATX8[0].dxdllcr &= ~0x80000000;
		p_phy_reg->DATX8[1].dxdllcr &= ~0x80000000;
		if (!(p_ddr_reg->PPCFG & 1)) {
			p_phy_reg->DATX8[2].dxdllcr &= ~0x80000000;
			p_phy_reg->DATX8[3].dxdllcr &= ~0x80000000;
		}
		p_phy_reg->PIR &= ~DLLBYP;
	}
}

static u32 __sramfunc ddr_update_timing(u32 ch)
{
	u32 i, bl_tmp = 0;
	struct ctl_timing_tag *p_ctl_timing =
		&(g_dmc_sram.regtiming->ctl_timing);
	struct phy_timing_tag *p_phy_timing =
		&(g_dmc_sram.regtiming->phy_timing);
	volatile union noc_timing_tag *p_noc_timing =
	    &(g_dmc_sram.regtiming->noc_timing);
	volatile union noc_activate_tag *p_noc_activate =
	    &(g_dmc_sram.regtiming->noc_activate);

	volatile struct ddr_ctl_reg_tag *p_ddr_reg = ddr_ch[ch].p_ddr_reg;
	volatile struct ddr_phy_reg_tag *p_phy_reg = ddr_ch[ch].p_phy_reg;
	volatile struct msch_reg_tag *p_msch_reg = ddr_ch[ch].p_msch_reg;

	ddr_copy((uint64_t *)&(p_ddr_reg->TOGCNT1U),
		 (uint64_t *)&(p_ctl_timing->togcnt1u), 17);
	p_phy_reg->DTPR[0] = p_phy_timing->dtpr0.d32;
	p_phy_reg->DTPR[1] = p_phy_timing->dtpr1.d32;
	p_phy_reg->DTPR[2] = p_phy_timing->dtpr2.d32;
	p_msch_reg->ddrtiming.d32 =
	    (p_msch_reg->ddrtiming.b.bw_ratio) | p_noc_timing->d32;
	p_msch_reg->activate.d32 = p_noc_activate->d32;
	/* Update PCTL BL*/
	if (ddr_ch[ch].mem_type == DDR3) {
		bl_tmp =
		    ((p_phy_timing->mr[0] & 0x3) ==
		     DDR3_BL8) ? DDR2_DDR3_BL_8 : DDR2_DDR3_BL_4;
		p_ddr_reg->MCFG =
		    (p_ddr_reg->
		     MCFG & (~(0x1 | (0x3 << 18) | (0x1 << 17) | (0x1 << 16))))
		    | bl_tmp | tfaw_cfg(5) | PD_EXIT_SLOW | pd_type(1);

		if (g_dmc_sram.target_freq <= g_dmc_sram.dll_disable_freq)
			p_ddr_reg->DFITRDDATAEN = p_ddr_reg->TCL - 3;
		else
			p_ddr_reg->DFITRDDATAEN = p_ddr_reg->TCL - 2;

		p_ddr_reg->DFITPHYWRLAT = p_ddr_reg->TCWL - 1;
	} else if ((ddr_ch[ch].mem_type == LPDDR2) ||
		   (ddr_ch[ch].mem_type == LPDDR3)) {
		if (((p_phy_timing->mr[1]) & 0x7) == LPDDR2_BL8)
			bl_tmp = MDDR_LPDDR2_BL_8;
		else if (((p_phy_timing->mr[1]) & 0x7) == LPDDR2_BL4)
			bl_tmp = MDDR_LPDDR2_BL_4;
		else
			bl_tmp = MDDR_LPDDR2_BL_16;

		if ((g_dmc_sram.target_freq >= 200) ||
		    (ddr_ch[ch].mem_type == LPDDR3)) {
			p_ddr_reg->MCFG =
			    (p_ddr_reg->
			     MCFG &
			     (~
			      ((0x3 << 20) | (0x3 << 18) | (0x1 << 17) |
			       (0x1 << 16)))) | bl_tmp | tfaw_cfg(5) |
			    PD_EXIT_FAST | pd_type(1);
		} else {
			p_ddr_reg->MCFG =
			    (p_ddr_reg->
			     MCFG &
			     (~
			      ((0x3 << 20) | (0x3 << 18) | (0x1 << 17) |
			       (0x1 << 16)))) | bl_tmp | tfaw_cfg(6) |
			    PD_EXIT_FAST | pd_type(1);
		}

		i = ((p_phy_reg->DTPR[1] >> 27) & 0x7) -
		    ((p_phy_reg->DTPR[1] >> 24) & 0x7);
		/*tDQSCKmax-tDQSCK*/
		p_phy_reg->DSGCR = (p_phy_reg->DSGCR & (~(0x3F << 5))) |
				  (i << 5) | (i << 8);
		p_ddr_reg->DFITRDDATAEN = p_ddr_reg->TCL - 1;
		p_ddr_reg->DFITPHYWRLAT = p_ddr_reg->TCWL;
	}

	return 0;
}

static u32 __sramfunc ddr_update_mr(u32 ch)
{
	struct phy_timing_tag *p_phy_timing =
				&(g_dmc_sram.regtiming->phy_timing);
	u32 cs, dll_off;
	volatile struct ddr_phy_reg_tag *p_phy_reg = ddr_ch[ch].p_phy_reg;

	cs = ((p_phy_reg->PGCR >> 18) & 0xF);
	dll_off = (p_phy_reg->MR[1] & DDR3_DLL_DISABLE) ? 1 : 0;
	ddr_copy((uint64_t *)&(p_phy_reg->MR[0]),
		 (uint64_t *)&(p_phy_timing->mr[0]), 2);
	if (ddr_ch[ch].mem_type == DDR3) {
		ddr_send_command(ch, cs, MRS_CMD,
				 bank_addr(0x2) |
				 cmd_addr((p_phy_timing->mr[2])));
		if (g_dmc_sram.target_freq > g_dmc_sram.dll_disable_freq) {
			if (dll_off) {
				/* off -> on*/
				/*DLL enable*/
				ddr_send_command(ch, cs, MRS_CMD,
						 bank_addr(0x1) |
					cmd_addr((p_phy_timing->mr[1])));
				/*DLL reset*/
				ddr_send_command(ch, cs, MRS_CMD,
						 bank_addr(0x0) |
					cmd_addr(((p_phy_timing->mr[0])) |
					DDR3_DLL_RESET));
				/*at least 200 DDR cycle*/
				ddr_delayus(1);
				ddr_send_command(ch, cs, MRS_CMD,
						 bank_addr(0x0) |
					cmd_addr((p_phy_timing->mr[0])));
			} else {
				/*on -> on*/
				ddr_send_command(ch, cs, MRS_CMD,
						 bank_addr(0x1) |
						 cmd_addr((p_phy_timing->
							   mr[1])));
				ddr_send_command(ch, cs, MRS_CMD,
						 bank_addr(0x0) |
						 cmd_addr((p_phy_timing->
							   mr[0])));
			}
		} else {
			p_phy_reg->MR[1] =
			    (((p_phy_timing->mr[1])) | DDR3_DLL_DISABLE);
			/*DLL disable*/
			ddr_send_command(ch, cs, MRS_CMD, bank_addr(0x1) |
					 cmd_addr(((p_phy_timing->mr[1])) |
					 DDR3_DLL_DISABLE));
			ddr_send_command(ch, cs, MRS_CMD,
					 bank_addr(0x0) |
					 cmd_addr((p_phy_timing->mr[0])));
		}
	} else if ((ddr_ch[ch].mem_type == LPDDR2) ||
		   (ddr_ch[ch].mem_type == LPDDR3)) {
		ddr_send_command(ch, cs, MRS_CMD,
				 lpddr2_ma(0x1) |
				 lpddr2_op((p_phy_timing->mr[1])));
		ddr_send_command(ch, cs, MRS_CMD,
				 lpddr2_ma(0x2) |
				 lpddr2_op((p_phy_timing->mr[2])));
		ddr_send_command(ch, cs, MRS_CMD,
				 lpddr2_ma(0x3) |
				 lpddr2_op((p_phy_timing->mr[3])));
		if (ddr_ch[ch].mem_type == LPDDR3) {
			ddr_send_command(ch, cs, MRS_CMD,
					 lpddr2_ma(11) |
					 lpddr2_op((p_phy_timing->mr11)));
		}
	} else {
		/*mDDR*/
		ddr_send_command(ch, cs, MRS_CMD,
				 bank_addr(0x0) |
				 cmd_addr((p_phy_timing->mr[0])));
		ddr_send_command(ch, cs, MRS_CMD, bank_addr(0x1) |
				 cmd_addr((p_phy_timing->mr[2])));
	}
	return 0;
}

static void __sramfunc ddr_update_odt(u32 ch)
{
	u32 cs, tmp;
	volatile struct ddr_ctl_reg_tag *p_ddr_reg = ddr_ch[ch].p_ddr_reg;
	volatile struct ddr_phy_reg_tag *p_phy_reg = ddr_ch[ch].p_phy_reg;

	/*adjust DRV and ODT*/
	if ((ddr_ch[ch].mem_type == DDR3) || (ddr_ch[ch].mem_type == LPDDR3)) {
		if (g_dmc_sram.target_freq <= g_dmc_sram.odt_disable_freq) {
			/*dynamic RTT disable*/
			p_phy_reg->DATX8[0].dxgcr &= ~(0x3 << 9);
			p_phy_reg->DATX8[1].dxgcr &= ~(0x3 << 9);
			if (!(p_ddr_reg->PPCFG & 1)) {
				p_phy_reg->DATX8[2].dxgcr &= ~(0x3 << 9);
				p_phy_reg->DATX8[3].dxgcr &= ~(0x3 << 9);
			}
		} else {
			/*dynamic RTT enable*/
			p_phy_reg->DATX8[0].dxgcr |= (0x3 << 9);
			p_phy_reg->DATX8[1].dxgcr |= (0x3 << 9);
			if (!(p_ddr_reg->PPCFG & 1)) {
				p_phy_reg->DATX8[2].dxgcr |= (0x3 << 9);
				p_phy_reg->DATX8[3].dxgcr |= (0x3 << 9);
			}
		}
	} else {
		/*dynamic RTT disable*/
		p_phy_reg->DATX8[0].dxgcr &= ~(0x3 << 9);
		p_phy_reg->DATX8[1].dxgcr &= ~(0x3 << 9);
		if (!(p_ddr_reg->PPCFG & 1)) {
			p_phy_reg->DATX8[2].dxgcr &= ~(0x3 << 9);
			p_phy_reg->DATX8[3].dxgcr &= ~(0x3 << 9);
		}
	}

	if (ddr_ch[ch].mem_type == LPDDR2)
		tmp = GET_LPDDR2_DS_ODT();
	else if (ddr_ch[ch].mem_type == LPDDR3)
		tmp = GET_LPDDR3_DS_ODT();
	else
		tmp = GET_DDR3_DS_ODT();

	cs = ((p_phy_reg->PGCR >> 18) & 0xF);
	if (cs > 1) {
		p_phy_reg->ZQ1CR[0] = tmp;
		dsb();
	}
	p_phy_reg->ZQ0CR[0] = tmp;
	dsb();
}

static void __sramfunc ddr_selfrefresh_enter(u32 nmhz)
{
	u32 ch;
	volatile struct ddr_ctl_reg_tag *p_ddr_reg;

	for (ch = 0; ch < CH_MAX; ch++) {
		p_ddr_reg = ddr_ch[ch].p_ddr_reg;

		if (ddr_ch[ch].mem_type != DRAM_MAX) {
			ddr_move_to_lowpower_state(ch);
			p_ddr_reg->TZQCSI = 0;
		}
	}
}

volatile bool __sramdata cpu_pause[NR_CPUS];
volatile u32 __sramdata major_cpu;
static inline bool is_cpu0_paused(unsigned int cpu)
{
	/*make sure cpu_pause[major_cpu]*/
	smp_rmb();
	return cpu_pause[major_cpu];
}

static inline void set_cpuX_paused(unsigned int cpu, bool pause)
{
	cpu_pause[cpu] = pause;
	/* Make sure cpu_pause[cpu] is written before next time use.*/
	smp_wmb();
}

bool __sramfunc is_cpuX_paused(unsigned int cpu)
{
	/*make sure cpu_pause[cpu]*/
	smp_rmb();
	return cpu_pause[cpu];
}

void __sramfunc set_major_cpu_paused(unsigned int cpu, bool pause)
{
	cpu_pause[cpu] = pause;
	major_cpu = cpu;
	/* Make sure major_cpu and cpu_pause[cpu] is written
	 *before next time use.
	 */
	smp_wmb();
}

void __sramfunc pause_cpu_in_sram(void *arg)
{
	unsigned int cpu = (unsigned int)arg;

	set_cpuX_paused(cpu, true);
	while (is_cpu0_paused(cpu))
		;
	set_cpuX_paused(cpu, false);
}

void __sramfunc ddr_adjust_config(u32 ch)
{
	volatile struct ddr_ctl_reg_tag *p_ddr_reg = ddr_ch[ch].p_ddr_reg;
	volatile struct ddr_phy_reg_tag *p_phy_reg = ddr_ch[ch].p_phy_reg;

	/*set data training address*/
	p_phy_reg->DTAR = g_dmc_sram.dtar[ch];

	/*set auto power down idle*/
	p_ddr_reg->MCFG =
	    (p_ddr_reg->MCFG & 0xffff00ff) | (g_dmc_sram.pd_cnt << 8);

	/*CKDV=00*/
	p_phy_reg->PGCR &= ~(0x3 << 12);

	/*enable the hardware low-power interface*/
	p_ddr_reg->SCFG.b.hw_low_power_en = 1;

	if (p_ddr_reg->PPCFG & 1) {
		p_phy_reg->DATX8[2].dxgcr &= ~(1);
		p_phy_reg->DATX8[3].dxgcr &= ~(1);
		p_phy_reg->DATX8[2].dxdllcr |= 0x80000000;
		p_phy_reg->DATX8[3].dxdllcr |= 0x80000000;
	}
}

void dump_dmc_sram_var(struct dmc_sram *dmc)
{
	pr_info("cur_freq=%d\n", dmc->cur_freq);
	pr_info("target_freq=%d\n", dmc->target_freq);
	pr_info("freq_slew=%d\n", dmc->freq_slew);
	pr_info("dqstr_value=%x\n", dmc->dqstr_value);
	pr_info("arm_freq=%d\n", dmc->arm_freq);
	pr_info("channel_num=%d\n", dmc->channel_num);
	pr_info("dtar[0]=%x\n", dmc->dtar[0]);
	pr_info("dtar[1]=%x\n", dmc->dtar[1]);
	pr_info("sram=%x\n", (u32) dmc->sram);
	pr_info("ddr_type=%d\n", dmc->ddr_type);
	pr_info("odt_disable_freq=%d\n", dmc->odt_disable_freq);
	pr_info("dll_disable_freq=%d\n", dmc->dll_disable_freq);
	pr_info("sr_enable_freq=%d\n", dmc->sr_enable_freq);
	pr_info("pd_enable_freq=%d\n", dmc->pd_enable_freq);
	pr_info("sr_cnt=%d\n", dmc->sr_cnt);
	pr_info("pd_cnt=%d\n", dmc->pd_cnt);
	pr_info("regtiming=%x\n", (u32) dmc->regtiming);

	pr_info("p_cru_reg=%x\n", (u32) p_cru_reg);
	pr_info("p_grf_reg=%x\n", (u32) p_grf_reg);
	pr_info("p_pmu_reg=%x\n", (u32) p_pmu_reg);
	pr_info("ddr_ch[0].p_ddr_reg=%x\n", (u32) ddr_ch[0].p_ddr_reg);
	pr_info("ddr_ch[1].p_ddr_reg=%x\n", (u32) ddr_ch[1].p_ddr_reg);
	pr_info("ddr_ch[0].p_phy_reg=%x\n", (u32) ddr_ch[0].p_phy_reg);
	pr_info("ddr_ch[1].p_phy_reg=%x\n", (u32) ddr_ch[1].p_phy_reg);
	pr_info("ddr_ch[0].p_msch_reg=%x\n", (u32) ddr_ch[0].p_msch_reg);
	pr_info("ddr_ch[0].p_msch_reg=%x\n", (u32) ddr_ch[1].p_msch_reg);
	pr_info("ddr_ch[0].mem_type=%d\n", ddr_ch[0].mem_type);
	pr_info("ddr_ch[1].mem_type=%d\n", ddr_ch[1].mem_type);
}

void __sramfunc dmc_sram_init(struct rk3288_dmc *dmc)
{
	g_dmc_sram.cur_freq = dmc->cur_freq;
	g_dmc_sram.target_freq = dmc->target_freq;
	g_dmc_sram.freq_slew = dmc->freq_slew;
	g_dmc_sram.dqstr_value = dmc->dqstr_value;
	g_dmc_sram.arm_freq = dmc->arm_freq;

	g_dmc_sram.channel_num = dmc->channel_num;
	g_dmc_sram.dtar[0] = dmc->dtar[0];
	g_dmc_sram.dtar[1] = dmc->dtar[1];
	g_dmc_sram.sram = dmc->sram;
	g_dmc_sram.ddr_type = dmc->ddr_type;
	g_dmc_sram.odt_disable_freq = dmc->oftimings->odt_disable_freq;
	g_dmc_sram.dll_disable_freq = dmc->oftimings->dll_disable_freq;

	if (dmc->target_freq <= dmc->oftimings->sr_enable_freq)
		g_dmc_sram.sr_cnt = dmc->oftimings->sr_cnt;
	else
		g_dmc_sram.sr_cnt = 0;

	if (dmc->target_freq <= dmc->oftimings->pd_enable_freq)
		g_dmc_sram.pd_cnt = dmc->oftimings->pd_cnt;
	else
		g_dmc_sram.pd_cnt = 0;

	g_dmc_sram.regtiming = dmc->regtiming;

	p_cru_reg = (volatile struct cru_struct_tag *)(dmc->cru);
	p_grf_reg = (volatile struct reg_file_tag *)(dmc->grf);
	p_pmu_reg = (volatile struct pmu_file_tag *)(dmc->pmu);

	ddr_ch[0].p_ddr_reg =
		(volatile struct ddr_ctl_reg_tag *)(dmc->ddr_regs[0]);
	ddr_ch[1].p_ddr_reg =
		(volatile struct ddr_ctl_reg_tag *)(dmc->ddr_regs[1]);
	ddr_ch[0].p_phy_reg =
		(volatile struct ddr_phy_reg_tag *)(dmc->phy_regs[0]);
	ddr_ch[1].p_phy_reg =
		(volatile struct ddr_phy_reg_tag *)(dmc->phy_regs[1]);
	ddr_ch[0].p_msch_reg = (volatile struct msch_reg_tag *)(dmc->noc);
	ddr_ch[1].p_msch_reg =
		(volatile struct msch_reg_tag *)(dmc->noc + 0x80);
	if (dmc->channel_num > 1) {
		ddr_ch[0].mem_type = dmc->ddr_type;
		ddr_ch[1].mem_type = dmc->ddr_type;
	} else {
		ddr_ch[0].mem_type = dmc->ddr_type;
		ddr_ch[1].mem_type = DRAM_MAX;
	}

	/*dump_dmc_sram_var(&g_dmc_sram);*/
}

void __sramfunc dmc_set_rate_in_sram(void *arg)
{
	struct rk3288_dmc *dmc = (struct rk3288_dmc *)arg;
	u32 tmp;
	u32 n;
	u32 cs[2];
	u32 ch;

	dmc_sram_init(dmc);
	dmc->arm_freq = rk3288_dmc_get_pll_freq(0);
	loops_per_us = LPJ_100MHZ * dmc->arm_freq / 1000000;
	/*dump_dmc_sram_var(&g_dmc_sram);*/

	for (n = 0; n < (64 * 1024) / 4096; n++) {
		n = readl(g_dmc_sram.sram + n * 4096);
		barrier();
	}
	for (n = 0; n < g_dmc_sram.channel_num; n++) {
		tmp = ddr_ch[n].p_ddr_reg->SCFG.d32;
		tmp = ddr_ch[n].p_phy_reg->RIDR;
		tmp = ddr_ch[n].p_msch_reg->ddrconf;
	}
	n = p_cru_reg->CRU_PLL_CON[0][0];
	n = p_pmu_reg->PMU_WAKEUP_CFG[0];
	n = p_grf_reg->GRF_SOC_CON[0];
	dsb();

	/** 2. ddr enter self-refresh mode or precharge power-down mode */
	idle_port();
	ddr_selfrefresh_enter(g_dmc_sram.target_freq);

	/** 3. change frequence*/
	rk3288_dmc_set_dpll(g_dmc_sram.target_freq, 1);
	g_dmc_sram.cur_freq = g_dmc_sram.target_freq;

	/** 5. Issues a Mode Exit command*/
	for (ch = 0; ch < CH_MAX; ch++) {
		if (ddr_ch[ch].mem_type != DRAM_MAX) {
			ddr_set_dll_bypass(ch, g_dmc_sram.target_freq);
			ddr_reset_dll(ch);
			ddr_move_to_config_state(ch);
			ddr_update_timing(ch);
			ddr_update_mr(ch);
			ddr_update_odt(ch);
			ddr_adjust_config(ch);
			cs[ch] = ddr_data_training_trigger(ch);
		}
	}

	for (ch = 0; ch < CH_MAX; ch++) {
		if (ddr_ch[ch].mem_type != DRAM_MAX) {
			n = ddr_data_training(ch, cs[ch]);
			ddr_move_to_access_state(ch);
			if (n != 0)
				return;
		}
	}

	dmc->cur_freq = g_dmc_sram.cur_freq;
	deidle_port();
	dsb();
}

u32 __sramfunc dmc_get_regtiming_addr(void)
{
	return (u32) &g_ddr_timing;
}

MODULE_DESCRIPTION("rockchip rk3288 DMC driver");
MODULE_LICENSE("GPL v2");
