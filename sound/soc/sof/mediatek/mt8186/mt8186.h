/* SPDX-License-Identifier: GPL-2.0 */

/*
 * Copyright (c) 2021 MediaTek Corporation. All rights reserved.
 *
 *  Header file for the mt8186 DSP register definition
 */

#ifndef __MT8186_H
#define __MT8186_H

struct mtk_adsp_chip_info;
struct snd_sof_dev;

#define DSP_REG_BASE    0x10680000
#define DSP_SYSAO_BASE  0x1068F000
#define DSP_SECURE_REG_BASE 0x1068b000
/*****************************************************************************
 *                  R E G I S T E R       TABLE
 *****************************************************************************/
#define ADSP_CFGREG_SW_RSTN  0x0000
#define SW_RSTN_C0        BIT(4)
#define SW_DBG_RSTN_C0    BIT(0)
#define ADSP_HIFI_IO_CONFIG  0x000c
#define RUNSTALL          BIT(31)
#define TRACEMEMREADY     BIT(15)
#define DSP_PDEBUGPC         0x013c
#define DSP_RESET_SW         0x0024
#define ADSP_IRQ_MASK        0x0030
#define ADSP_DVFSRC_REQ      0x0040
#define ADSP_DDREN_REQ_0     0x0044
#define ADSP_WDT_CON_C0      0x007c
#define DSP_SRAM_PD_SW1      0x00d8
#define DSP_SRAM_PD_SW2      0x00dc
#define DSP_RG_INT2CIRQ      GPR_RW_REG20
#define DSP_AUDIO_DSP_DEBUG_SEL          0x022C
#define DSP_AUDIO_DSP_SHARED_IRAM        0x02E4
#define DSP_AUDIO_DSP_CKCTRL_P2P_CK_CON  0x02F0
#define ADSP_SEMAPHORE       0x0064
#define DSP_RESERVED_1       0x03f4   // TBD
#define GPR_RW_REG20         0x0490

#define ADSP_CK_EN        0x1000
#define UART_EN           BIT(5)
#define DMA_EN            BIT(4)
#define TIMER_EN          BIT(3)
#define COREDBG_EN        BIT(1)
#define CORE_CLK_EN       BIT(0)
#define ADSP_UART_CTRL    0x1010
#define UART_BCLK_CG      BIT(0)
#define UART_TEST      BIT(3)

#define ADSP_HIFI5_PRID      0x0
#define ADSP_HIFI5_ALTVEC_C0 0x004
#define ADSP_ALTVECSEL       0x00c

#define ADSP_CFGREG_RSV_RW_REG4 0x009C
#define DSP_MBOX0_IRQ_MASK BIT(0)
#define DSP_MBOX1_IRQ_MASK BIT(1)
#define DSP_MBOX2_IRQ_MASK BIT(2)
#define DSP_MBOX3_IRQ_MASK BIT(3)
#define DSP_MBOX4_IRQ_MASK BIT(4)

/* dsp mbox */
#define DSP_MBOX_IN_CMD			0x00
#define DSP_MBOX_IN_CMD_CLR		0x04
#define DSP_MBOX_OUT_CMD		0x1c
#define DSP_MBOX_OUT_CMD_CLR		0x20
#define DSP_MBOX_IN_MSG0		0x08
#define DSP_MBOX_IN_MSG1		0x0C
#define DSP_MBOX_OUT_MSG0		0x24
#define DSP_MBOX_OUT_MSG1		0x28

/*dsp sys ao*/
#define ADSP_SRAM_POOL_CON		(DSP_SYSAO_BASE + 0x190)
#define DSP_SRAM_POOL_PD_MASK		0xf00f /*[0:3] and [12:15]*/
#define DSP_C0_EMI_MAP_ADDR		(DSP_SYSAO_BASE + 0xA00) /* ADSP Core0 To EMI Address Remap */
#define DSP_C0_DMAEMI_MAP_ADDR		(DSP_SYSAO_BASE + 0xA08) /* DMA0 To EMI Address Remap */

/* DSP memories */
#define MBOX_OFFSET	0x500000 /* DRAM */
#define MBOX_SIZE	0x1000 /* consistent with which in memory.h of sof fw */
#define DSP_DRAM_SIZE	0x1000000 /* 16M */

#define DSP_REG_BAR	4
#define DSP_MBOX0_BAR	5
#define DSP_MBOX1_BAR	6
#define DSP_MBOX2_BAR	7

#define TOTAL_SIZE_SHARED_SRAM_FROM_TAIL  0x0

#define SIZE_SHARED_DRAM_DL 0x40000 /*Shared buffer for Downlink*/
#define SIZE_SHARED_DRAM_UL 0x40000 /*Shared buffer for Uplink*/

#define TOTAL_SIZE_SHARED_DRAM_FROM_TAIL  \
	(SIZE_SHARED_DRAM_DL + SIZE_SHARED_DRAM_UL)

#define SRAM_PHYS_BASE_FROM_DSP_VIEW	0x4E100000 /* MT8186 DSP view */
#define DRAM_PHYS_BASE_FROM_DSP_VIEW	0x50000000 /* MT8186 DSP view */

/*remap dram between AP and DSP view, 4KB aligned*/
#define DRAM_REMAP_SHIFT	12
#define DRAM_REMAP_MASK		(BIT(DRAM_REMAP_SHIFT) - 1)

void sof_hifixdsp_boot_sequence(struct snd_sof_dev *sdev, u32 boot_addr);
void sof_hifixdsp_shutdown(struct snd_sof_dev *sdev);
#endif
