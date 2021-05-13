// SPDX-License-Identifier: (GPL-2.0-only OR BSD-3-Clause)
//
// Copyright(c) 2021 Mediatek Inc. All rights reserved.
//
// Authors: Allen-KH Cheng <allen-kh.cheng@mediatek.com>
//

#ifndef __MT8192_H
#define __MT8192_H

#define DSP_DRAM_SIZE     0x1000000 /*16M*/
void __iomem *get_adsp_reg_base(void);
void __iomem *get_mbox_reg_base(u32 id);

#define DSP_REG_BASE                (get_adsp_reg_base())
#define DSP_MBOX_REG_BASE(x)        (get_mbox_reg_base(x))

#define DSP_HIFI3_ALTVEC_C0         (DSP_REG_BASE + 0xB004)
#define DSP_HIFI3_ALTVEC_C1         (DSP_REG_BASE + 0xB008)
#define DSP_ALTVECSEL               (DSP_REG_BASE + 0xB00C)

/*#define DSP_REG_BASE in use file */
#define DSP_CFGREG_SW_RSTN          (DSP_REG_BASE + 0x0000)
#define DSP_A_SW_RSTN               (0x11)
#define DSP_B_SW_RSTN               (0x22)
#define DSP_SW_RSTN                 (0x33)

#define DSP_HIFI3_IO_CONFIG         (DSP_REG_BASE + 0x000C)
#define DSP_A_RUNSTALL              (1 << 31)
#define DSP_B_RUNSTALL              (1 << 30)
#define DSP_RUNSTALL                (ADSP_A_RUNSTALL | ADSP_B_RUNSTALL)

#define DSP_A_INTR_STATUS           (DSP_REG_BASE + 0x0010)
#define ADSP_B_INTR_STATUS          (DSP_REG_BASE + 0x0014)

#define DSP_SW_INT_SET              (DSP_REG_BASE + 0x0018)
#define DSP_SW_INT_CLR              (DSP_REG_BASE + 0x001C)
#define DSP_A_SW_INT                (1 << 0)
#define DSP_B_SW_INT                (1 << 1)
#define DSP_AB_SW_INT               (1 << 2)

#define DSP_GENERAL_IRQ_SET         (DSP_REG_BASE + 0x0034)
#define DSP_GENERAL_IRQ_CLR         (DSP_REG_BASE + 0x0038)
#define DSP_A_2HOST_IRQ_BIT         (1 << 0)
#define DSP_B_2HOST_IRQ_BIT         (1 << 1)
#define DSP_A_AFE2HOST_IRQ_BIT      (1 << 2)
#define DSP_B_AFE2HOST_IRQ_BIT      (1 << 3)
#define DSP_GENERAL_IRQ_INUSED      \
	(DSP_A_2HOST_IRQ_BIT | DSP_B_2HOST_IRQ_BIT \
	| DSP_A_AFE2HOST_IRQ_BIT | DSP_B_AFE2HOST_IRQ_BIT)

/*********************************************************************/
#define DSP_A_DVFSRC_STATE         (DSP_REG_BASE + 0x003C) //mt6789:no use
#define DSP_A_DVFSRC_REQ           (DSP_REG_BASE + 0x0040) //mt6789:no use
#define DSP_A_DDREN_REQ            (DSP_REG_BASE + 0x0044)
#define DSP_B_DDREN_REQ            (DSP_REG_BASE + 0x0048)
#define DSP_SPM_ACK                (DSP_REG_BASE + 0x004C)
#define DSP_DDR_REQ_SEL            (0x3 << 6)
#define DSP_DDR_EN                 (0x1 << 4)
#define DSP_SRCLKENA               (0x1 << 3)
#define DSP_APSRC_EN               (0x1 << 2)
#define DSP_VREF18_REQ             (0x1 << 1)
#define DSP_INFRA_REQ              (0x1 << 0)
#define DSP_SPM_SRC_BITS           (DSP_DDR_EN | DSP_SRCLKENA \
	| DSP_APSRC_EN | DSP_VREF18_REQ \
	| DSP_INFRA_REQ)

#define DSP_A_SPM_SRC_BITS         (0xF << 0)
#define DSP_A_IRQ_EN               (DSP_REG_BASE + 0x0050)
#define DSP_B_IRQ_EN               (DSP_REG_BASE + 0x0058)

#define DSP_IRQ_POL_FIX            (DSP_REG_BASE + 0x0054)


#define DSP_A_SPM_WAKEUPSRC        (DSP_REG_BASE + 0x005C)
#define DSP_B_SPM_WAKEUPSRC        (DSP_REG_BASE + 0x0060)
#define DSP_WAKEUP_SPM             (0x1 << 0)

#define DSP_SEMAPHORE              (DSP_REG_BASE + 0x0064)

#define DSP_B_WDT_REG              (DSP_REG_BASE + 0x0068)
#define DSP_B_WDT_INIT_VALUE       (DSP_REG_BASE + 0x006C)
#define DSP_B_WDT_CNT              (DSP_REG_BASE + 0x0070)

#define DSP_A_WDT_REG              (DSP_REG_BASE + 0x007C)
#define DSP_A_WDT_INIT_VALUE       (DSP_REG_BASE + 0x0080)
#define DSP_A_WDT_CNT              (DSP_REG_BASE + 0x0084)
#define DSP_WDT_TRIGGER            (DSP_A_WDT_INIT_VALUE)
#define WDT_EN_BIT  (1 << 31)
#define WDT_DIS_BIT (0 << 31)
#define WDT_KICK_BIT 0

#define DSP_CFGREG_RSV_RW_REG0     (DSP_REG_BASE + 0x008C)
#define DSP_CFGREG_RSV_RW_REG1     (DSP_REG_BASE + 0x0090)

/* Latch Debug info after WDT */
#define DSP_A_WDT_DEBUG_PC_REG     (DSP_REG_BASE + 0x0170)
#define DSP_A_WDT_DEBUG_SP_REG     (DSP_REG_BASE + 0x0174)
/* TODO : add in aee dump */
#define DSP_A_WDT_EXCVADDR_REG     (DSP_REG_BASE + 0x0178)
/* TODO : add in aee dump */
#define DSP_A_WDT_EXCCAUSE_REG     (DSP_REG_BASE + 0x017C)

/*latency monitor*/
#define DSP_LATMON_DVFS_MODE       (DSP_REG_BASE + 0x0100)
#define DSP_LATMON_CON1            (DSP_REG_BASE + 0x0104)
#define DSP_LATMON_CON2            (DSP_REG_BASE + 0x0108)
#define DSP_LATMON_MARGIN          (DSP_REG_BASE + 0x010C)
#define DSP_LATMON_THRESHOLD       (DSP_REG_BASE + 0x0110)
#define DSP_LATMON_STATE           (DSP_REG_BASE + 0x0114)
#define DSP_LATMON_ACCCNT          (DSP_REG_BASE + 0x0118)
/* latency threshold & budget for 0.8V. 0.7V. 0.625V */
#define DSP_LATMON_CONT0           (DSP_REG_BASE + 0x012C)
#define DSP_LATMON_CONT1           (DSP_REG_BASE + 0x0130)
#define DSP_LATMON_CONT2           (DSP_REG_BASE + 0x0134)


#define DSP_A_DEBUG_PC_REG         (DSP_REG_BASE + 0x013C)
#define DSP_DBG_PEND_CNT           (DSP_REG_BASE + 0x015C)
#define DSP_SLEEP_STATUS_REG       (DSP_REG_BASE + 0x0158)
#define DSP_BUS_MON_BASE           (DSP_REG_BASE + 0x5000)

/* adsp power state*/
#define DSP_A_IS_RESET             (0x00)
#define DSP_A_IS_ACTIVE            (0x10)
/* adsp current state */
#define DSP_A_CUR_RESET             (0x0)
#define DSP_A_CUR_STALL             (0x1)
#define DSP_A_CUR_ACTIVE            (0x3)
#define DSP_A_CUR_WFI               (0x4)
#define DSP_A_CUR_WAKEUP            (0x5) //Wakeup state (Receive irq)

#define DSP_A_IS_WFI                (1 << 0)
#define DSP_B_IS_WFI                (1 << 1)
#define DSP_AXI_BUS_IS_IDLE         (1 << 2)

/* adsp secure */
#define DSP_SYSRAM_DSP_VIEW         0x56000000 //align adsp lsp: in adsp view
#define R_SYS_REMAP_ENABLE          (DSP_SECURE_BASE + 0x0020)
#define R_SYS_REMAP0                (DSP_SECURE_BASE + 0x0024)
#define R_SYS_REMAP0_ADDR           (DSP_SECURE_BASE + 0x0028)

/* clk reg */
#define DSP_CLK_CTRL_BASE           (DSP_REG_BASE + 0x1000)
#define DSP_CLK_UART_EN             (1 << 5)
#define DSP_CLK_DMA_EN              (1 << 4)
#define DSP_CLK_TIMER_EN            (1 << 3)
#define DSP_CLK_CORE_1_EN           (1 << 1)
#define DSP_CLK_CORE_0_EN           (1 << 0)
#define DSP_UART_CTRL               (DSP_REG_BASE + 0x1010)
#define DSP_UART_RST_N              (1 << 3)
#define DSP_UART_CLK_SEL            (1 << 1)
#define DSP_UART_BCLK_CG            (1 << 0)

/* INFRA_IRQ (always on register) */
#define AP_AWAKE_LOCK_BIT           (0)
#define AP_AWAKE_UNLOCK_BIT         (1)
#define CONNSYS_AWAKE_LOCK          (2)
#define CONNSYS_AWAKE_UNLOCK        (3)
#define AP_AWAKE_DUMP_BIT           (4)
#define AP_AWAKE_UPDATE_BIT         (5)
#define AP_AWAKE_STATE_BIT          (6)
#define DSPPLL_UNLOCK_BIT           (8)

#define ADSP_ADSP2SPM_VOL_LV        (DSP_REG_BASE + 0x0094)
#define PA_ADSP_CFGREG_RSV_RO_REG1  (0x1080009C)
#define PDEBUG_ENABLE               0

/*reset sw*/
#define BRESET_SW                   0
#define DRESET_SW                   1
#define RUNSTALL                    3
#define STATVECTOR_SEL              4

//INFRA REG
#define DSP_PROT_STEP1_0_MASK       ((0x1 << 3))
#define INFRACFG_AO_BASE            (0x10001000)
#define INFRACFG_REG(offset)		(INFRACFG_AO_BASE + offset)
#define INFRA_TOPAXI_PROTC_2_CLR    INFRACFG_REG(0x0718)

//SCP REG
#define SCP_AO_BASE                  (0x10700000)
#define SCP_REG(offset)		         (SCP_AO_BASE + offset)
#define L2TCM_SRAM_PD_0              SCP_REG(0x210C0)
#define L2TCM_SRAM_PD_1              SCP_REG(0x210C4)
#define L2TCM_SRAM_PD_2              SCP_REG(0x210C8)

#define MBOX_OFFSET 0x0 // DRAM
#define MBOX_SIZE	0x5000 // memory.h in sof fw

#define DSP_MBOX_NUM			     2
#define DSP_MBOX_IN_CMD(x)		    (DSP_MBOX_REG_BASE(x) + 0x100)
#define DSP_MBOX_IN_CMD_CLR(x)		(DSP_MBOX_REG_BASE(x) + 0x108)
#define DSP_MBOX_OUT_CMD(x)		    (DSP_MBOX_REG_BASE(x) + 0x104)
#define DSP_MBOX_OUT_CMD_CLR(x)		(DSP_MBOX_REG_BASE(x) + 0x10C)

#define SET_BITS(addr, mask) writel(readl(addr) | (mask), addr)
#define CLR_BITS(addr, mask) writel(readl(addr) & ~(mask), addr)


#endif /* __MT8192_H */
