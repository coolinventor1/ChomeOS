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

#define DDR3_DLL_RESET	(1<<8)
#define DDR3_DLL_DISABLE	(1)
#define LPDDR2_BL4	(0x2)
#define LPDDR2_BL8	(0x3)
#define DDR3_BL8	(0)

/*
 * PMU
 */
/*PMU_PWRDN_ST*/
#define pd_scu_pwr_st	(1<<11)
#define pd_hevc_pwr_st	(1<<10)
#define pd_gpu_pwr_st	(1<<9)
#define pd_video_pwr_st	(1<<8)
#define pd_vio_pwr_st	(1<<7)
#define pd_peri_pwr_st	(1<<6)
#define pd_bus_pwr_st	(1<<5)
/*PMU_IDLE_REQ*/
#define idle_req_hevc_cfg	(1<<9)
#define idle_req_cpup_cfg	(1<<8)
#define idle_req_dma_cfg	(1<<7)
#define idle_req_alive_cfg	(1<<6)
#define idle_req_core_cfg	(1<<5)
#define idle_req_vio_cfg	(1<<4)
#define idle_req_video_cfg	(1<<3)
#define idle_req_gpu_cfg	(1<<2)
#define idle_req_peri_cfg	(1<<1)
#define idle_req_bus_cfg	(1<<0)

/*PMU_IDLE_ST*/
#define idle_ack_hevc	(1<<25)
#define idle_ack_cpup	(1<<24)
#define idle_ack_dma	(1<<23)
#define idle_ack_alive	(1<<22)
#define idle_ack_core	(1<<21)
#define idle_ack_vio	(1<<20)
#define idle_ack_video	(1<<19)
#define idle_ack_gpu	(1<<18)
#define idle_ack_peir	(1<<17)
#define idle_ack_bus	(1<<16)

#define idle_hevc	(1<<9)
#define idle_cpup	(1<<8)
#define idle_dma	(1<<7)
#define idle_alive	(1<<6)
#define idle_core	(1<<5)
#define idle_vio	(1<<4)
#define idle_video	(1<<3)
#define idle_gpu	(1<<2)
#define idle_peri	(1<<1)
#define idle_bus	(1<<0)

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
struct tagPMU_FILE {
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
enum PLL_ID_Tag {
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
struct tagCRU_STRUCT {
	u32 CRU_PLL_CON[5][4];
	u32 CRU_MODE_CON;
	u32 reserved1[(0x60 - 0x54) / 4];
	u32 CRU_CLKSEL_CON[43];
	u32 reserved2[(0x160 - 0x10c) / 4];
	u32 CRU_CLKGATE_CON[19];
	u32 reserved3[(0x1b0 - 0x1ac) / 4];
	u32 CRU_GLB_SRST_FST_VALUE;
	u32 CRU_GLB_SRST_SND_VALUE;
	u32 CRU_SOFTRST_CON[12];
	u32 CRU_MISC_CON;
	u32 CRU_GLB_CNT_TH;
	u32 CRU_TSADC_RST_CON;
	u32 reserved4[(0x200 - 0x1f4) / 4];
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
struct tagREG_FILE {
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
	u32 reserved1[(0x100 - 0x90) / 4];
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
	u32 reserved2[(0x2e0 - 0x2dc) / 4];
	u32 GRF_DMAC2_CON[4];
	u32 GRF_DDRC0_CON0;
	u32 GRF_DDRC1_CON0;
	u32 GRF_CPU_CON[5];
	u32 reserved3[(0x318 - 0x30c) / 4];
	u32 GRF_CPU_STATUS0;
	u32 reserved4[(0x320 - 0x31c) / 4];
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
#define Init_mem	(0)
#define Config	(1)
#define Config_req	(2)
#define Access	(3)
#define Access_req	(4)
#define Low_power	(5)
#define Low_power_entry_req	(6)
#define Low_power_exit_req	(7)

/*MCFG*/
#define mddr_lpddr2_clk_stop_idle(n)	((n)<<24)
#define pd_idle(n)	((n)<<8)
#define mddr_en	(2<<22)
#define lpddr2_en	(3<<22)
#define ddr2_en	(0<<5)
#define ddr3_en	(1<<5)
#define lpddr2_s2	(0<<6)
#define lpddr2_s4	(1<<6)
#define mddr_lpddr2_bl_2	(0<<20)
#define mddr_lpddr2_bl_4	(1<<20)
#define mddr_lpddr2_bl_8	(2<<20)
#define mddr_lpddr2_bl_16	(3<<20)
#define ddr2_ddr3_bl_4	(0)
#define ddr2_ddr3_bl_8	(1)
#define tfaw_cfg(n)	(((n)-4)<<18)
#define pd_exit_slow	(0<<17)
#define pd_exit_fast	(1<<17)
#define pd_type(n)	((n)<<16)
#define two_t_en(n)	((n)<<3)
#define bl8int_en(n)	((n)<<2)
#define cke_or_en(n)	((n)<<1)

/*POWCTL*/
#define power_up_start	(1<<0)

/*POWSTAT*/
#define power_up_done	(1<<0)

/*DFISTSTAT0*/
#define dfi_init_complete	(1<<0)

/*CMDTSTAT*/
#define cmd_tstat	(1<<0)

/*CMDTSTATEN*/
#define cmd_tstat_en	(1<<1)

/*MCMD*/
#define Deselect_cmd	(0)
#define PREA_cmd	(1)
#define REF_cmd	(2)
#define MRS_cmd	(3)
#define ZQCS_cmd	(4)
#define ZQCL_cmd	(5)
#define RSTL_cmd	(6)
#define MRR_cmd	(8)
#define DPDE_cmd	(9)

#define lpddr2_op(n)	((n)<<12)
#define lpddr2_ma(n)	((n)<<4)

#define bank_addr(n)	((n)<<17)
#define cmd_addr(n)	((n)<<4)

#define start_cmd	(1u<<31)

union STAT_Tag {
	u32 d32;
	struct {
		unsigned ctl_stat:3;
		unsigned reserved3:1;
		unsigned lp_trig:3;
		unsigned reserved7_31:25;
	} b;
};

union SCFG_Tag {
	u32 d32;
	struct {
		unsigned hw_low_power_en:1;
		unsigned reserved1_5:5;
		unsigned nfifo_nif1_dis:1;
		unsigned reserved7:1;
		unsigned bbflags_timing:4;
		unsigned reserved12_31:20;
	} b;
};

/* DDR Controller register struct */
struct DDR_REG_Tag {
	/*Operational State, Control, and Status Registers*/
	union SCFG_Tag SCFG;
	volatile u32 SCTL;
	union STAT_Tag STAT;
	volatile u32 INTRSTAT;
	u32 reserved0[(0x40 - 0x10) / 4];
	/*Initailization Control and Status Registers*/
	volatile u32 MCMD;
	volatile u32 POWCTL;
	volatile u32 POWSTAT;
	volatile u32 CMDTSTAT;
	volatile u32 CMDTSTATEN;
	u32 reserved1[(0x60 - 0x54) / 4];
	volatile u32 MRRCFG0;
	volatile u32 MRRSTAT0;
	volatile u32 MRRSTAT1;
	u32 reserved2[(0x7c - 0x6c) / 4];
	/*Memory Control and Status Registers*/
	volatile u32 MCFG1;
	volatile u32 MCFG;
	volatile u32 PPCFG;
	volatile u32 MSTAT;
	volatile u32 LPDDR2ZQCFG;
	u32 reserved3;
	/*DTU Control and Status Registers*/
	volatile u32 DTUPDES;
	volatile u32 DTUNA;
	volatile u32 DTUNE;
	volatile u32 DTUPRD0;
	volatile u32 DTUPRD1;
	volatile u32 DTUPRD2;
	volatile u32 DTUPRD3;
	volatile u32 DTUAWDT;
	u32 reserved4[(0xc0 - 0xb4) / 4];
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
	u32 reserved5[(0x180 - 0x148) / 4];
	/*ECC Configuration, Control, and Status Registers*/
	volatile u32 ECCCFG;
	volatile u32 ECCTST;
	volatile u32 ECCCLR;
	volatile u32 ECCLOG;
	u32 reserved6[(0x200 - 0x190) / 4];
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
	u32 reserved7[(0x260 - 0x258) / 4];
	volatile u32 DFITRDDATAEN;
	volatile u32 DFITPHYRDLAT;
	u32 reserved8[(0x270 - 0x268) / 4];
	/*DFI Update Registers*/
	volatile u32 DFITPHYUPDTYPE0;
	volatile u32 DFITPHYUPDTYPE1;
	volatile u32 DFITPHYUPDTYPE2;
	volatile u32 DFITPHYUPDTYPE3;
	volatile u32 DFITCTRLUPDMIN;
	volatile u32 DFITCTRLUPDMAX;
	volatile u32 DFITCTRLUPDDLY;
	u32 reserved9;
	volatile u32 DFIUPDCFG;
	volatile u32 DFITREFMSKI;
	volatile u32 DFITCTRLUPDI;
	u32 reserved10[(0x2ac - 0x29c) / 4];
	volatile u32 DFITRCFG0;
	volatile u32 DFITRSTAT0;
	volatile u32 DFITRWRLVLEN;
	volatile u32 DFITRRDLVLEN;
	volatile u32 DFITRRDLVLGATEEN;
	/*DFI Status Registers*/
	volatile u32 DFISTSTAT0;
	volatile u32 DFISTCFG0;
	volatile u32 DFISTCFG1;
	u32 reserved11;
	volatile u32 DFITDRAMCLKEN;
	volatile u32 DFITDRAMCLKDIS;
	volatile u32 DFISTCFG2;
	volatile u32 DFISTPARCLR;
	volatile u32 DFISTPARLOG;
	u32 reserved12[(0x2f0 - 0x2e4) / 4];
	/*DFI Low Power Registers*/
	volatile u32 DFILPCFG0;
	u32 reserved13[(0x300 - 0x2f4) / 4];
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
	u32 reserved14[(0x3f8 - 0x340) / 4];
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
#define tITMSRST(n)	((n)<<18)
#define tDLLLOCK(n)	((n)<<6)
#define tDLLSRST(n)	((n)<<0)

/*PTR1*/
#define tDINIT1(n)	((n)<<19)
#define tDINIT0(n)	((n)<<0)

/*PTR2*/
#define tDINIT3(n)	((n)<<17)
#define tDINIT2(n)	((n)<<0)

/*DSGCR*/
#define DQSGE(n)	((n)<<8)
#define DQSGX(n)	((n)<<5)

union DCR_Tag {
	u32 d32;
	struct {
		unsigned DDRMD:3;
		unsigned DDR8BNK:1;
		unsigned PDQ:3;
		unsigned MPRDQ:1;
		unsigned DDRTYPE:2;
		unsigned reserved10_26:17;
		unsigned NOSRA:1;
		unsigned DDR2T:1;
		unsigned UDIMM:1;
		unsigned RDIMM:1;
		unsigned TPD:1;
	} b;
};

struct DATX8_REG_Tag {
	/*DATX8 General Configuration Register*/
	volatile u32 DXGCR;
	/*DATX8 General Status Register*/
	volatile u32 DXGSR[2];
	/*DATX8 DLL Control Register*/
	volatile u32 DXDLLCR;
	/*DATX8 DQ Timing Register*/
	volatile u32 DXDQTR;
	/*DATX8 DQS Timing Register*/
	volatile u32 DXDQSTR;
	u32 reserved[0x80 - 0x76];
};

/* DDR PHY register struct */
struct DDRPHY_REG_Tag {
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
	union DCR_Tag DCR;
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

	u32 reserved1[0x30 - 0x18];
	u32 DCU[0x38 - 0x30];
	u32 reserved2[0x40 - 0x38];
	u32 BIST[0x51 - 0x40];
	u32 reserved3[0x60 - 0x51];

	/*ZQ 0-3 Impedance Control Register 0-1*/
	volatile u32 ZQ0CR[2];
	volatile u32 ZQ0SR[2];
	volatile u32 ZQ1CR[2];
	volatile u32 ZQ1SR[2];
	volatile u32 ZQ2CR[2];
	volatile u32 ZQ2SR[2];
	volatile u32 ZQ3CR[2];
	volatile u32 ZQ3SR[2];

	volatile struct DATX8_REG_Tag DATX8[9];
};

struct MSCH_REG_Tag {
	volatile u32 coreid;
	volatile u32 revisionid;
	volatile u32 ddrconf;
	volatile union NOC_TIMING_Tag ddrtiming;
	volatile u32 ddrmode;
	volatile u32 readlatency;
	u32 reserved1[(0x38 - 0x18) / 4];
	volatile union NOC_ACTIVATE_Tag activate;
	volatile u32 devtodev;
};

#define GET_DDR3_DS_ODT()	((0x1<<28) | (0x2<<15) | (0x2<<10) | \
		(0x19<<5) | 0x19)
#define GET_LPDDR2_DS_ODT()	((0x1<<28) | (0x2<<15) | (0x2<<10) | \
		(0x19<<5) | 0x19)
#define GET_LPDDR3_DS_ODT()	((0x1<<28) | (0x2<<15) | (0x2<<10) | \
		(0x19<<5) | 0x19)
#define READ_GRF_REG()	(pGRF_Reg->GRF_SOC_CON[0])
#define GET_DPLL_LOCK_STATUS()	(pGRF_Reg->GRF_SOC_STATUS[1] & (1<<5))

enum DRAM_TYPE_Tag {
	LPDDR = 0,
	DDR,
	DDR2,
	DDR3,
	LPDDR2,
	LPDDR3,

	DRAM_MAX
};

__sramdata struct dmc_regtiming g_ddr_timing;

struct CHANNEL_INFO_Tag {
	volatile struct DDR_REG_Tag *pDDR_Reg;
	volatile struct DDRPHY_REG_Tag *pPHY_Reg;
	volatile struct MSCH_REG_Tag *pMSCH_Reg;
	enum DRAM_TYPE_Tag mem_type;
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

__sramdata volatile struct tagCRU_STRUCT *pCRU_Reg;
__sramdata volatile struct tagREG_FILE *pGRF_Reg;
__sramdata volatile struct tagPMU_FILE *pPMU_Reg;
__sramdata struct CHANNEL_INFO_Tag ddr_ch[2];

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

void __sramfunc ddr_copy(uint64_t *pDest, uint64_t *pSrc, u32 wword)
{
	u32 i;

	for (i = 0; i < wword; i++)
		pDest[i] = pSrc[i];
}

u32 __sramfunc rk3288_dmc_get_pll_freq(u32 pll_id)
{
	uint32_t ret = 0;

	/* when DPLL Normal mode: freq = (Fin/NR)*NF/OD
	 * NF = 2*(CLKF+1)  NR = CLKR+1  OD = 2^CLKOD
	 */
	if (((pCRU_Reg->CRU_MODE_CON >> (0 * 4)) & 3) == 1)
		ret = 24 * ((pCRU_Reg->CRU_PLL_CON[0][1] & 0xffff) + 1) /
		      ((((pCRU_Reg->CRU_PLL_CON[0][0] >> 8) & 0x3f) + 1) *
		       ((pCRU_Reg->CRU_PLL_CON[0][0] & 0x3F) + 1));
	else
		ret = 24;

	return ret;
}

u32 __sramfunc rk3288_dmc_set_dpll(u32 nMHz, u32 set)
{
	u32 ret = 0;
	int delay;

	if (nMHz == 24) {
		ret = 24;
		goto out;
	}

	if (set == 0) {
		if (nMHz <= 150)
			clkod = 8;
		else if (nMHz <= 200)
			clkod = 6;
		else if (nMHz <= 300)
			clkod = 4;
		else if (nMHz <= 600)
			clkod = 2;
		else
			clkod = 1;

		clkr = 1;
		clkf = (nMHz * clkr * clkod) / 24;
		ret = (24 * clkf) / (clkr * clkod);
	} else {
		/*PLL slow-mode*/
		pCRU_Reg->CRU_MODE_CON = ((0 << ((1) * 4)) |
					  (0x3 << (16 + (1) * 4)));
		dsb();

		pCRU_Reg->CRU_PLL_CON[DPLL][3] = PLL_RESET;
		ddr_delayus(1);
		pCRU_Reg->CRU_PLL_CON[DPLL][0] = NR(clkr) | NO(clkod);
		pCRU_Reg->CRU_PLL_CON[DPLL][1] = NF(clkf);
		pCRU_Reg->CRU_PLL_CON[DPLL][2] = NB(clkf >> 1);
		ddr_delayus(1);
		pCRU_Reg->CRU_PLL_CON[DPLL][3] = PLL_DE_RESET;
		dsb();

		delay = 1000;
		while (delay > 0) {
			if (GET_DPLL_LOCK_STATUS())
				break;
			ddr_delayus(1);
			delay--;
		}

		/*clk_ddr_src = DDR PLL,clk_ddr_src:clk_ddrphy = 1:1*/
		pCRU_Reg->CRU_CLKSEL_CON[26] = ((0x3 | (0x1 << 2)) << 16) |
						(0 << 2) | 0;
		dsb();
		/*PLL normal*/
		pCRU_Reg->CRU_MODE_CON = ((1 << ((1) * 4)) |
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

	pPMU_Reg->PMU_IDLE_REQ |= idle_req_core_cfg;
	dsb();
	while ((pPMU_Reg->PMU_IDLE_ST & idle_core) == 0)
		;

	/*save clock gate status*/
	for (i = 0; i < 19; i++)
		clk_gate[i] = pCRU_Reg->CRU_CLKGATE_CON[i];

	/*enable all clock gate for request idle*/
	for (i = 0; i < 19; i++)
		pCRU_Reg->CRU_CLKGATE_CON[i] = 0xffff0000;

	i = pPMU_Reg->PMU_PWRDN_ST;
	j = idle_req_dma_cfg;

	if ((i & pd_peri_pwr_st) == 0)
		j |= idle_req_peri_cfg;

	if ((i & pd_video_pwr_st) == 0)
		j |= idle_req_video_cfg;

	if ((i & pd_gpu_pwr_st) == 0)
		j |= idle_req_gpu_cfg;

	if ((i & pd_hevc_pwr_st) == 0)
		j |= idle_req_hevc_cfg;

	if ((i & pd_vio_pwr_st) == 0)
		j |= idle_req_vio_cfg;

	pPMU_Reg->PMU_IDLE_REQ |= j;
	dsb();

	while ((pPMU_Reg->PMU_IDLE_ST & j) != j)
		;
	/*resume clock gate status*/
	for (i = 0; i < 19; i++)
		pCRU_Reg->CRU_CLKGATE_CON[i] = (clk_gate[i] | 0xffff0000);
}

static inline void deidle_port(void)
{
	register int i, j;
	u32 clk_gate[19];

	/*save clock gate status*/
	for (i = 0; i < 19; i++)
		clk_gate[i] = pCRU_Reg->CRU_CLKGATE_CON[i];

	/*enable all clock gate for request idle*/
	for (i = 0; i < 19; i++)
		pCRU_Reg->CRU_CLKGATE_CON[i] = 0xffff0000;

	i = pPMU_Reg->PMU_PWRDN_ST;
	j = idle_req_dma_cfg;

	if ((i & pd_peri_pwr_st) == 0)
		j |= idle_req_peri_cfg;

	if ((i & pd_video_pwr_st) == 0)
		j |= idle_req_video_cfg;

	if ((i & pd_gpu_pwr_st) == 0)
		j |= idle_req_gpu_cfg;

	if ((i & pd_hevc_pwr_st) == 0)
		j |= idle_req_hevc_cfg;

	if ((i & pd_vio_pwr_st) == 0)
		j |= idle_req_vio_cfg;

	pPMU_Reg->PMU_IDLE_REQ &= ~j;
	dsb();
	while ((pPMU_Reg->PMU_IDLE_ST & j) != 0)
		;

	pPMU_Reg->PMU_IDLE_REQ &= ~idle_req_core_cfg;
	dsb();
	while ((pPMU_Reg->PMU_IDLE_ST & idle_core) != 0)
		;

	/*resume clock gate status*/
	for (i = 0; i < 19; i++)
		pCRU_Reg->CRU_CLKGATE_CON[i] = (clk_gate[i] | 0xffff0000);
}

static void __sramfunc ddr_reset_dll(u32 ch)
{
	volatile struct DDR_REG_Tag *pDDR_Reg = ddr_ch[ch].pDDR_Reg;
	volatile struct DDRPHY_REG_Tag *pPHY_Reg = ddr_ch[ch].pPHY_Reg;

	pPHY_Reg->ACDLLCR &= ~0x40000000;
	pPHY_Reg->DATX8[0].DXDLLCR &= ~0x40000000;
	pPHY_Reg->DATX8[1].DXDLLCR &= ~0x40000000;
	if (!(pDDR_Reg->PPCFG & 1)) {
		pPHY_Reg->DATX8[2].DXDLLCR &= ~0x40000000;
		pPHY_Reg->DATX8[3].DXDLLCR &= ~0x40000000;
	}
	ddr_delayus(1);
	pPHY_Reg->ACDLLCR |= 0x40000000;
	pPHY_Reg->DATX8[0].DXDLLCR |= 0x40000000;
	pPHY_Reg->DATX8[1].DXDLLCR |= 0x40000000;
	if (!(pDDR_Reg->PPCFG & 1)) {
		pPHY_Reg->DATX8[2].DXDLLCR |= 0x40000000;
		pPHY_Reg->DATX8[3].DXDLLCR |= 0x40000000;
	}
	ddr_delayus(1);
}

static __sramfunc void ddr_move_to_Lowpower_state(u32 ch)
{
	register u32 value;
	register volatile struct DDR_REG_Tag *pDDR_Reg = ddr_ch[ch].pDDR_Reg;

	while (1) {
		value = pDDR_Reg->STAT.b.ctl_stat;
		if (value == Low_power)
			break;

		switch (value) {
		case Init_mem:
			/*Init_mem->Config->Access->Low_power*/
			pDDR_Reg->SCTL = CFG_STATE;
			dsb();
			while ((pDDR_Reg->STAT.b.ctl_stat) != Config)
				;
			pDDR_Reg->SCTL = GO_STATE;
			dsb();
			while ((pDDR_Reg->STAT.b.ctl_stat) != Access)
				;
			pDDR_Reg->SCTL = SLEEP_STATE;
			dsb();
			while ((pDDR_Reg->STAT.b.ctl_stat) != Low_power)
				;
			break;
		case Config:
			/*Config->Access->Low_power*/
			pDDR_Reg->SCTL = GO_STATE;
			dsb();
			while ((pDDR_Reg->STAT.b.ctl_stat) != Access)
				;
			pDDR_Reg->SCTL = SLEEP_STATE;
			dsb();
			while ((pDDR_Reg->STAT.b.ctl_stat) != Low_power)
				;
			break;
		case Access:
			pDDR_Reg->SCTL = SLEEP_STATE;
			dsb();
			while ((pDDR_Reg->STAT.b.ctl_stat) != Low_power)
				;
			break;
		default:
			break;
		}
	}
}

static __sramfunc void ddr_move_to_Access_state(u32 ch)
{
	register u32 value;
	register volatile struct DDR_REG_Tag *pDDR_Reg = ddr_ch[ch].pDDR_Reg;
	register volatile struct DDRPHY_REG_Tag *pPHY_Reg = ddr_ch[ch].pPHY_Reg;

	/*set auto self-refresh idle*/
	pDDR_Reg->MCFG1 =
		(pDDR_Reg->MCFG1 & 0xffffff00) | g_dmc_sram.sr_cnt | (1 << 31);
	dsb();

	while (1) {
		value = pDDR_Reg->STAT.b.ctl_stat;
		if ((value == Access) || ((pDDR_Reg->STAT.b.lp_trig == 1) &&
		    ((pDDR_Reg->STAT.b.ctl_stat) == Low_power))) {
			break;
		}
		switch (value) {
		case Low_power:
			pDDR_Reg->SCTL = WAKEUP_STATE;
			dsb();
			while ((pDDR_Reg->STAT.b.ctl_stat) != Access)
				;
			while ((pPHY_Reg->PGSR & DLDONE) != DLDONE)
				;
			break;
		case Init_mem:
			/*Init_mem->Config->Access*/
			pDDR_Reg->SCTL = CFG_STATE;
			dsb();
			while ((pDDR_Reg->STAT.b.ctl_stat) != Config)
				;
			pDDR_Reg->SCTL = GO_STATE;
			dsb();
			while (!(((pDDR_Reg->STAT.b.ctl_stat) == Access) ||
				 ((pDDR_Reg->STAT.b.lp_trig == 1) &&
				  ((pDDR_Reg->STAT.b.ctl_stat) == Low_power))))
				;
			break;
		case Config:
			pDDR_Reg->SCTL = GO_STATE;
			dsb();
			while (!(((pDDR_Reg->STAT.b.ctl_stat) == Access) ||
				 ((pDDR_Reg->STAT.b.lp_trig == 1) &&
				  ((pDDR_Reg->STAT.b.ctl_stat) == Low_power))))
				;
			break;
		default:
			break;
		}
	}
	/* de_hw_wakeup :enable auto sr if sr_idle != 0 */
	pGRF_Reg->GRF_SOC_CON[0] = (1 << (16 + 5 + ch)) |
				   (0 << (5 + ch));
	dsb();
}

static __sramfunc void ddr_move_to_Config_state(u32 ch)
{
	register u32 value;
	register volatile struct DDR_REG_Tag *pDDR_Reg = ddr_ch[ch].pDDR_Reg;
	register volatile struct DDRPHY_REG_Tag *pPHY_Reg = ddr_ch[ch].pPHY_Reg;

	/* hw_wakeup :disable auto sr */
	pGRF_Reg->GRF_SOC_CON[0] = (1 << (16 + 5 + ch)) |
				   (1 << (5 + ch));
	dsb();

	while (1) {
		value = pDDR_Reg->STAT.b.ctl_stat;
		if (value == Config)
			break;

		switch (value) {
		case Low_power:
			/*Low_power->Access->Config*/
			pDDR_Reg->SCTL = WAKEUP_STATE;
			dsb();
			while ((pDDR_Reg->STAT.b.ctl_stat) != Access)
				;
			while ((pPHY_Reg->PGSR & DLDONE) != DLDONE)
				;
			pDDR_Reg->SCTL = CFG_STATE;
			dsb();
			while ((pDDR_Reg->STAT.b.ctl_stat) != Config)
				;
			break;
		case Access:
		case Init_mem:
			pDDR_Reg->SCTL = CFG_STATE;
			dsb();
			while ((pDDR_Reg->STAT.b.ctl_stat) != Config)
				;
			break;
		default:
			break;
		}
	}
}

static void __sramfunc ddr_send_command(u32 ch, u32 rank, u32 cmd, u32 arg)
{
	volatile struct DDR_REG_Tag *pDDR_Reg = ddr_ch[ch].pDDR_Reg;

	pDDR_Reg->MCMD = (start_cmd | (rank << 20) | arg | cmd);
	dsb();
	while (pDDR_Reg->MCMD & start_cmd)
		;
}

/*ddr data training trigger
 *0  DTT succeed
 *!0 DTT fail
 */
static u32 __sramfunc ddr_data_training_trigger(u32 ch)
{
	u32 cs;
	volatile struct DDR_REG_Tag *pDDR_Reg = ddr_ch[ch].pDDR_Reg;
	volatile struct DDRPHY_REG_Tag *pPHY_Reg = ddr_ch[ch].pPHY_Reg;

	/* disable auto refresh*/
	pDDR_Reg->TREFI = 0;
	dsb();
	if ((ddr_ch[ch].mem_type != LPDDR2)
	    && (ddr_ch[ch].mem_type != LPDDR3)) {
		/* passive window*/
		pPHY_Reg->PGCR |= (1 << 1);
	}
	/* clear DTDONE status*/
	pPHY_Reg->PIR |= CLRSR;
	cs = ((pPHY_Reg->PGCR >> 18) & 0xF);
	/*use cs0 dtt*/
	pPHY_Reg->PGCR = (pPHY_Reg->PGCR & (~(0xF << 18))) | (1 << 18);
	/* trigger DTT*/
	pPHY_Reg->PIR |= INIT | QSTRN | LOCKBYP | ZCALBYP | CLRSR | ICPC;
	return cs;
}

/*ddr data training
 *0  DTT succeed
 *!0 DTT fail
 */
static u32 __sramfunc ddr_data_training(u32 ch, u32 cs)
{
	u32 i, byte;
	volatile struct DDR_REG_Tag *pDDR_Reg = ddr_ch[ch].pDDR_Reg;
	volatile struct DDRPHY_REG_Tag *pPHY_Reg = ddr_ch[ch].pPHY_Reg;

	/* wait echo byte DTDONE*/
	while ((pPHY_Reg->DATX8[0].DXGSR[0] & 1) != 1)
		;
	while ((pPHY_Reg->DATX8[1].DXGSR[0] & 1) != 1)
		;
	if (!(pDDR_Reg->PPCFG & 1)) {
		while ((pPHY_Reg->DATX8[2].DXGSR[0] & 1) != 1)
			;
		while ((pPHY_Reg->DATX8[3].DXGSR[0] & 1) != 1)
			;
		byte = 4;
	}

	/*restore cs*/
	pPHY_Reg->PGCR = (pPHY_Reg->PGCR & (~(0xF << 18))) | (cs << 18);

	for (i = 0; i < byte; i++) {
		pPHY_Reg->DATX8[i].DXDQSTR =
			(pPHY_Reg->DATX8[i].DXDQSTR & (~((0x7 << 3) |
				(0x3 << 14)))) |
			((pPHY_Reg->DATX8[i].DXDQSTR & 0x7) << 3) |
			(((pPHY_Reg->DATX8[i].DXDQSTR >> 12) & 0x3) << 14);
	}

	/* send some auto refresh to complement the lost while DTT*/
	if (cs > 1) {
		ddr_send_command(ch, cs, REF_cmd, 0);
		ddr_send_command(ch, cs, REF_cmd, 0);
		ddr_send_command(ch, cs, REF_cmd, 0);
		ddr_send_command(ch, cs, REF_cmd, 0);
	} else {
		ddr_send_command(ch, cs, REF_cmd, 0);
		ddr_send_command(ch, cs, REF_cmd, 0);
	}

	if ((ddr_ch[ch].mem_type != LPDDR2)
	    && (ddr_ch[ch].mem_type != LPDDR3)) {
		/* active window*/
		pPHY_Reg->PGCR &= ~(1 << 1);
	}

	/* resume auto refresh*/
	pDDR_Reg->TREFI = g_dmc_sram.regtiming->pctl_timing.trefi;

	if (pPHY_Reg->PGSR & DTERR)
		return -1;
	else
		return 0;
}

static void __sramfunc ddr_set_dll_bypass(u32 ch, u32 freq)
{
	volatile struct DDR_REG_Tag *pDDR_Reg = ddr_ch[ch].pDDR_Reg;
	volatile struct DDRPHY_REG_Tag *pPHY_Reg = ddr_ch[ch].pPHY_Reg;

	if (freq <= 150) {
		pPHY_Reg->DLLGCR &= ~(1 << 23);
		pPHY_Reg->ACDLLCR |= 0x80000000;
		pPHY_Reg->DATX8[0].DXDLLCR |= 0x80000000;
		pPHY_Reg->DATX8[1].DXDLLCR |= 0x80000000;
		pPHY_Reg->DATX8[2].DXDLLCR |= 0x80000000;
		pPHY_Reg->DATX8[3].DXDLLCR |= 0x80000000;
		pPHY_Reg->PIR |= DLLBYP;
	} else if (freq <= 250) {
		pPHY_Reg->DLLGCR |= (1 << 23);
		pPHY_Reg->ACDLLCR |= 0x80000000;
		pPHY_Reg->DATX8[0].DXDLLCR |= 0x80000000;
		pPHY_Reg->DATX8[1].DXDLLCR |= 0x80000000;
		pPHY_Reg->DATX8[2].DXDLLCR |= 0x80000000;
		pPHY_Reg->DATX8[3].DXDLLCR |= 0x80000000;
		pPHY_Reg->PIR |= DLLBYP;
	} else {
		pPHY_Reg->DLLGCR &= ~(1 << 23);
		pPHY_Reg->ACDLLCR &= ~0x80000000;
		pPHY_Reg->DATX8[0].DXDLLCR &= ~0x80000000;
		pPHY_Reg->DATX8[1].DXDLLCR &= ~0x80000000;
		if (!(pDDR_Reg->PPCFG & 1)) {
			pPHY_Reg->DATX8[2].DXDLLCR &= ~0x80000000;
			pPHY_Reg->DATX8[3].DXDLLCR &= ~0x80000000;
		}
		pPHY_Reg->PIR &= ~DLLBYP;
	}
}

static u32 __sramfunc ddr_update_timing(u32 ch)
{
	u32 i, bl_tmp = 0;
	struct PCTRL_TIMING_Tag *p_pctl_timing =
		&(g_dmc_sram.regtiming->pctl_timing);
	struct PHY_TIMING_Tag *p_publ_timing =
		&(g_dmc_sram.regtiming->phy_timing);
	volatile union NOC_TIMING_Tag *p_noc_timing =
	    &(g_dmc_sram.regtiming->noc_timing);
	volatile union NOC_ACTIVATE_Tag *p_noc_activate =
	    &(g_dmc_sram.regtiming->noc_activate);

	volatile struct DDR_REG_Tag *pDDR_Reg = ddr_ch[ch].pDDR_Reg;
	volatile struct DDRPHY_REG_Tag *pPHY_Reg = ddr_ch[ch].pPHY_Reg;
	volatile struct MSCH_REG_Tag *pMSCH_Reg = ddr_ch[ch].pMSCH_Reg;

	ddr_copy((uint64_t *)&(pDDR_Reg->TOGCNT1U),
		 (uint64_t *)&(p_pctl_timing->togcnt1u), 17);
	pPHY_Reg->DTPR[0] = p_publ_timing->dtpr0.d32;
	pPHY_Reg->DTPR[1] = p_publ_timing->dtpr1.d32;
	pPHY_Reg->DTPR[2] = p_publ_timing->dtpr2.d32;
	pMSCH_Reg->ddrtiming.d32 =
	    (pMSCH_Reg->ddrtiming.b.BwRatio) | p_noc_timing->d32;
	pMSCH_Reg->activate.d32 = p_noc_activate->d32;
	/* Update PCTL BL*/
	if (ddr_ch[ch].mem_type == DDR3) {
		bl_tmp =
		    ((p_publ_timing->mr[0] & 0x3) ==
		     DDR3_BL8) ? ddr2_ddr3_bl_8 : ddr2_ddr3_bl_4;
		pDDR_Reg->MCFG =
		    (pDDR_Reg->
		     MCFG & (~(0x1 | (0x3 << 18) | (0x1 << 17) | (0x1 << 16))))
		    | bl_tmp | tfaw_cfg(5) | pd_exit_slow | pd_type(1);

		if (g_dmc_sram.target_freq <= g_dmc_sram.dll_disable_freq)
			pDDR_Reg->DFITRDDATAEN = pDDR_Reg->TCL - 3;
		else
			pDDR_Reg->DFITRDDATAEN = pDDR_Reg->TCL - 2;

		pDDR_Reg->DFITPHYWRLAT = pDDR_Reg->TCWL - 1;
	} else if ((ddr_ch[ch].mem_type == LPDDR2) ||
		   (ddr_ch[ch].mem_type == LPDDR3)) {
		if (((p_publ_timing->mr[1]) & 0x7) == LPDDR2_BL8)
			bl_tmp = mddr_lpddr2_bl_8;
		else if (((p_publ_timing->mr[1]) & 0x7) == LPDDR2_BL4)
			bl_tmp = mddr_lpddr2_bl_4;
		else
			bl_tmp = mddr_lpddr2_bl_16;

		if ((g_dmc_sram.target_freq >= 200) ||
		    (ddr_ch[ch].mem_type == LPDDR3)) {
			pDDR_Reg->MCFG =
			    (pDDR_Reg->
			     MCFG &
			     (~
			      ((0x3 << 20) | (0x3 << 18) | (0x1 << 17) |
			       (0x1 << 16)))) | bl_tmp | tfaw_cfg(5) |
			    pd_exit_fast | pd_type(1);
		} else {
			pDDR_Reg->MCFG =
			    (pDDR_Reg->
			     MCFG &
			     (~
			      ((0x3 << 20) | (0x3 << 18) | (0x1 << 17) |
			       (0x1 << 16)))) | bl_tmp | tfaw_cfg(6) |
			    pd_exit_fast | pd_type(1);
		}

		i = ((pPHY_Reg->DTPR[1] >> 27) & 0x7) -
		    ((pPHY_Reg->DTPR[1] >> 24) & 0x7);
		/*tDQSCKmax-tDQSCK*/
		pPHY_Reg->DSGCR = (pPHY_Reg->DSGCR & (~(0x3F << 5))) |
				  (i << 5) | (i << 8);
		pDDR_Reg->DFITRDDATAEN = pDDR_Reg->TCL - 1;
		pDDR_Reg->DFITPHYWRLAT = pDDR_Reg->TCWL;
	}

	return 0;
}

static u32 __sramfunc ddr_update_mr(u32 ch)
{
	struct PHY_TIMING_Tag *p_publ_timing =
				&(g_dmc_sram.regtiming->phy_timing);
	u32 cs, dll_off;
	volatile struct DDRPHY_REG_Tag *pPHY_Reg = ddr_ch[ch].pPHY_Reg;

	cs = ((pPHY_Reg->PGCR >> 18) & 0xF);
	dll_off = (pPHY_Reg->MR[1] & DDR3_DLL_DISABLE) ? 1 : 0;
	ddr_copy((uint64_t *)&(pPHY_Reg->MR[0]),
		 (uint64_t *)&(p_publ_timing->mr[0]), 2);
	if (ddr_ch[ch].mem_type == DDR3) {
		ddr_send_command(ch, cs, MRS_cmd,
				 bank_addr(0x2) |
				 cmd_addr((p_publ_timing->mr[2])));
		if (g_dmc_sram.target_freq > g_dmc_sram.dll_disable_freq) {
			if (dll_off) {
				/* off -> on*/
				/*DLL enable*/
				ddr_send_command(ch, cs, MRS_cmd,
						 bank_addr(0x1) |
					cmd_addr((p_publ_timing->mr[1])));
				/*DLL reset*/
				ddr_send_command(ch, cs, MRS_cmd,
						 bank_addr(0x0) |
					cmd_addr(((p_publ_timing->mr[0])) |
					DDR3_DLL_RESET));
				/*at least 200 DDR cycle*/
				ddr_delayus(1);
				ddr_send_command(ch, cs, MRS_cmd,
						 bank_addr(0x0) |
					cmd_addr((p_publ_timing->mr[0])));
			} else {
				/*on -> on*/
				ddr_send_command(ch, cs, MRS_cmd,
						 bank_addr(0x1) |
						 cmd_addr((p_publ_timing->
							   mr[1])));
				ddr_send_command(ch, cs, MRS_cmd,
						 bank_addr(0x0) |
						 cmd_addr((p_publ_timing->
							   mr[0])));
			}
		} else {
			pPHY_Reg->MR[1] =
			    (((p_publ_timing->mr[1])) | DDR3_DLL_DISABLE);
			/*DLL disable*/
			ddr_send_command(ch, cs, MRS_cmd, bank_addr(0x1) |
					 cmd_addr(((p_publ_timing->mr[1])) |
					 DDR3_DLL_DISABLE));
			ddr_send_command(ch, cs, MRS_cmd,
					 bank_addr(0x0) |
					 cmd_addr((p_publ_timing->mr[0])));
		}
	} else if ((ddr_ch[ch].mem_type == LPDDR2) ||
		   (ddr_ch[ch].mem_type == LPDDR3)) {
		ddr_send_command(ch, cs, MRS_cmd,
				 lpddr2_ma(0x1) |
				 lpddr2_op((p_publ_timing->mr[1])));
		ddr_send_command(ch, cs, MRS_cmd,
				 lpddr2_ma(0x2) |
				 lpddr2_op((p_publ_timing->mr[2])));
		ddr_send_command(ch, cs, MRS_cmd,
				 lpddr2_ma(0x3) |
				 lpddr2_op((p_publ_timing->mr[3])));
		if (ddr_ch[ch].mem_type == LPDDR3) {
			ddr_send_command(ch, cs, MRS_cmd,
					 lpddr2_ma(11) |
					 lpddr2_op((p_publ_timing->mr11)));
		}
	} else {
		/*mDDR*/
		ddr_send_command(ch, cs, MRS_cmd,
				 bank_addr(0x0) |
				 cmd_addr((p_publ_timing->mr[0])));
		ddr_send_command(ch, cs, MRS_cmd, bank_addr(0x1) |
				 cmd_addr((p_publ_timing->mr[2])));
	}
	return 0;
}

static void __sramfunc ddr_update_odt(u32 ch)
{
	u32 cs, tmp;
	volatile struct DDR_REG_Tag *pDDR_Reg = ddr_ch[ch].pDDR_Reg;
	volatile struct DDRPHY_REG_Tag *pPHY_Reg = ddr_ch[ch].pPHY_Reg;

	/*adjust DRV and ODT*/
	if ((ddr_ch[ch].mem_type == DDR3) || (ddr_ch[ch].mem_type == LPDDR3)) {
		if (g_dmc_sram.target_freq <= g_dmc_sram.odt_disable_freq) {
			/*dynamic RTT disable*/
			pPHY_Reg->DATX8[0].DXGCR &= ~(0x3 << 9);
			pPHY_Reg->DATX8[1].DXGCR &= ~(0x3 << 9);
			if (!(pDDR_Reg->PPCFG & 1)) {
				pPHY_Reg->DATX8[2].DXGCR &= ~(0x3 << 9);
				pPHY_Reg->DATX8[3].DXGCR &= ~(0x3 << 9);
			}
		} else {
			/*dynamic RTT enable*/
			pPHY_Reg->DATX8[0].DXGCR |= (0x3 << 9);
			pPHY_Reg->DATX8[1].DXGCR |= (0x3 << 9);
			if (!(pDDR_Reg->PPCFG & 1)) {
				pPHY_Reg->DATX8[2].DXGCR |= (0x3 << 9);
				pPHY_Reg->DATX8[3].DXGCR |= (0x3 << 9);
			}
		}
	} else {
		/*dynamic RTT disable*/
		pPHY_Reg->DATX8[0].DXGCR &= ~(0x3 << 9);
		pPHY_Reg->DATX8[1].DXGCR &= ~(0x3 << 9);
		if (!(pDDR_Reg->PPCFG & 1)) {
			pPHY_Reg->DATX8[2].DXGCR &= ~(0x3 << 9);
			pPHY_Reg->DATX8[3].DXGCR &= ~(0x3 << 9);
		}
	}

	if (ddr_ch[ch].mem_type == LPDDR2)
		tmp = GET_LPDDR2_DS_ODT();
	else if (ddr_ch[ch].mem_type == LPDDR3)
		tmp = GET_LPDDR3_DS_ODT();
	else
		tmp = GET_DDR3_DS_ODT();

	cs = ((pPHY_Reg->PGCR >> 18) & 0xF);
	if (cs > 1) {
		pPHY_Reg->ZQ1CR[0] = tmp;
		dsb();
	}
	pPHY_Reg->ZQ0CR[0] = tmp;
	dsb();
}

static void __sramfunc ddr_selfrefresh_enter(u32 nMHz)
{
	u32 ch;
	volatile struct DDR_REG_Tag *pDDR_Reg;

	for (ch = 0; ch < CH_MAX; ch++) {
		pDDR_Reg = ddr_ch[ch].pDDR_Reg;

		if (ddr_ch[ch].mem_type != DRAM_MAX) {
			ddr_move_to_Lowpower_state(ch);
			pDDR_Reg->TZQCSI = 0;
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
	volatile struct DDR_REG_Tag *pDDR_Reg = ddr_ch[ch].pDDR_Reg;
	volatile struct DDRPHY_REG_Tag *pPHY_Reg = ddr_ch[ch].pPHY_Reg;

	/*set data training address*/
	pPHY_Reg->DTAR = g_dmc_sram.dtar[ch];

	/*set auto power down idle*/
	pDDR_Reg->MCFG =
	    (pDDR_Reg->MCFG & 0xffff00ff) | (g_dmc_sram.pd_cnt << 8);

	/*CKDV=00*/
	pPHY_Reg->PGCR &= ~(0x3 << 12);

	/*enable the hardware low-power interface*/
	pDDR_Reg->SCFG.b.hw_low_power_en = 1;

	if (pDDR_Reg->PPCFG & 1) {
		pPHY_Reg->DATX8[2].DXGCR &= ~(1);
		pPHY_Reg->DATX8[3].DXGCR &= ~(1);
		pPHY_Reg->DATX8[2].DXDLLCR |= 0x80000000;
		pPHY_Reg->DATX8[3].DXDLLCR |= 0x80000000;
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

	pr_info("pCRU_Reg=%x\n", (u32) pCRU_Reg);
	pr_info("pGRF_Reg=%x\n", (u32) pGRF_Reg);
	pr_info("pPMU_Reg=%x\n", (u32) pPMU_Reg);
	pr_info("ddr_ch[0].pDDR_Reg=%x\n", (u32) ddr_ch[0].pDDR_Reg);
	pr_info("ddr_ch[1].pDDR_Reg=%x\n", (u32) ddr_ch[1].pDDR_Reg);
	pr_info("ddr_ch[0].pPHY_Reg=%x\n", (u32) ddr_ch[0].pPHY_Reg);
	pr_info("ddr_ch[1].pPHY_Reg=%x\n", (u32) ddr_ch[1].pPHY_Reg);
	pr_info("ddr_ch[0].pMSCH_Reg=%x\n", (u32) ddr_ch[0].pMSCH_Reg);
	pr_info("ddr_ch[0].pMSCH_Reg=%x\n", (u32) ddr_ch[1].pMSCH_Reg);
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

	pCRU_Reg = (volatile struct tagCRU_STRUCT *) (dmc->cru);
	pGRF_Reg = (volatile struct tagREG_FILE *) (dmc->grf);
	pPMU_Reg = (volatile struct tagPMU_FILE *) (dmc->pmu);

	ddr_ch[0].pDDR_Reg = (volatile struct DDR_REG_Tag *) (dmc->ddr_regs[0]);
	ddr_ch[1].pDDR_Reg = (volatile struct DDR_REG_Tag *) (dmc->ddr_regs[1]);
	ddr_ch[0].pPHY_Reg =
		(volatile struct DDRPHY_REG_Tag *) (dmc->phy_regs[0]);
	ddr_ch[1].pPHY_Reg =
		(volatile struct DDRPHY_REG_Tag *) (dmc->phy_regs[1]);
	ddr_ch[0].pMSCH_Reg = (volatile struct MSCH_REG_Tag *) (dmc->noc);
	ddr_ch[1].pMSCH_Reg =
		(volatile struct MSCH_REG_Tag *) (dmc->noc + 0x80);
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
		tmp = ddr_ch[n].pDDR_Reg->SCFG.d32;
		tmp = ddr_ch[n].pPHY_Reg->RIDR;
		tmp = ddr_ch[n].pMSCH_Reg->ddrconf;
	}
	n = pCRU_Reg->CRU_PLL_CON[0][0];
	n = pPMU_Reg->PMU_WAKEUP_CFG[0];
	n = pGRF_Reg->GRF_SOC_CON[0];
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
			ddr_move_to_Config_state(ch);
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
			ddr_move_to_Access_state(ch);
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
