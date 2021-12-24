// SPDX-License-Identifier: (GPL-2.0-only OR BSD-3-Clause)
//
// Copyright (c) 2021 Mediatek Corporation. All rights reserved.
//
// Author: Allen-KH Cheng <allen-kh.cheng@mediatek.com>
//
// Hardware interface for mt8186 DSP code loader

#include <sound/sof.h>
#include "mt8186.h"
#include "../../ops.h"

void sof_hifixdsp_boot_sequence(struct snd_sof_dev *sdev, u32 boot_addr)
{
	u32 val;
	void __iomem *sec_cfg_reg;

	sec_cfg_reg = devm_ioremap(sdev->dev, DSP_SECURE_REG_BASE, 0x40);

	printk("[%s][%d] JTAG disable \n",__FUNCTION__,__LINE__);
	/* JTAG   */
	//writel(0x272, sec_cfg_reg);

	// /* TraceMemReady  */
	snd_sof_dsp_update_bits(sdev, DSP_REG_BAR, ADSP_HIFI_IO_CONFIG,
	 			TRACEMEMREADY, TRACEMEMREADY);

	///////////////////////////////////////////////////////////////////

	/* set RUNSTALL (bit31) to 1) */
	snd_sof_dsp_update_bits(sdev, DSP_REG_BAR, ADSP_HIFI_IO_CONFIG,
	 			RUNSTALL, RUNSTALL);


	/* set mbox_irq0&mbox_irq1 mask for core_0 */
	snd_sof_dsp_update_bits(sdev, DSP_REG_BAR, ADSP_CFGREG_RSV_RW_REG4,
	 			DSP_MBOX0_IRQ_MASK | DSP_MBOX1_IRQ_MASK, DSP_MBOX0_IRQ_MASK | DSP_MBOX1_IRQ_MASK);

	/* ADSP bootup base */
	writel(boot_addr, sec_cfg_reg + ADSP_HIFI5_ALTVEC_C0); // 0x1068b004 -> boot_addr
	val = readl(sec_cfg_reg + ADSP_HIFI5_ALTVEC_C0);
	writel(0x3, sec_cfg_reg + ADSP_ALTVECSEL); // 0x1068b00C -> 0x3

	printk("[%s][%d] [ADSP] HIFIxDSP boot from base : 0x%08X\n \n",__FUNCTION__,__LINE__,val);

	/* (set SW_RSTN_C0 (bit4) & SW_DBG_RSTN_C0 (bit0) to 1) */
	snd_sof_dsp_update_bits(sdev, DSP_REG_BAR, ADSP_CFGREG_SW_RSTN,
				SW_RSTN_C0 | SW_DBG_RSTN_C0,
				SW_RSTN_C0 | SW_DBG_RSTN_C0);

	udelay(1);

	/* (set SW_RSTN_C0 (bit4) & SW_DBG_RSTN_C0 (bit0) to 0) */
	snd_sof_dsp_update_bits(sdev, DSP_REG_BAR, ADSP_CFGREG_SW_RSTN,
				SW_RSTN_C0 | SW_DBG_RSTN_C0,
				0);

	/* set RUNSTALL (bit31) to 0) */
	snd_sof_dsp_update_bits(sdev, DSP_REG_BAR, ADSP_HIFI_IO_CONFIG,
	 			RUNSTALL, 0);


	// /* ADSP bootup base */
	// snd_sof_dsp_write(sdev, DSP_REG_BAR, DSP_ALTRESETVEC, boot_addr);

	// /* pull high RunStall (set bit3 to 1) */
	// snd_sof_dsp_update_bits(sdev, DSP_REG_BAR, DSP_RESET_SW,
	// 			ADSP_RUNSTALL, ADSP_RUNSTALL);

	// /* pull high StatVectorSel to use AltResetVec (set bit4 to 1) */
	// snd_sof_dsp_update_bits(sdev, DSP_REG_BAR, DSP_RESET_SW,
	// 			DSP_RESET_SW, DSP_RESET_SW);

	// /* toggle  DReset & BReset */
	// /* pull high DReset & BReset */
	// snd_sof_dsp_update_bits(sdev, DSP_REG_BAR, DSP_RESET_SW,
	// 			ADSP_BRESET_SW | ADSP_DRESET_SW,
	// 			ADSP_BRESET_SW | ADSP_DRESET_SW);

	// /* pull low DReset & BReset */
	// snd_sof_dsp_update_bits(sdev, DSP_REG_BAR, DSP_RESET_SW,
	// 			ADSP_BRESET_SW | ADSP_DRESET_SW,
	// 			0);

	// /* Enable PDebug */
	// snd_sof_dsp_update_bits(sdev, DSP_REG_BAR, DSP_PDEBUGBUS0,
	// 			PDEBUG_ENABLE,
	// 			PDEBUG_ENABLE);

	// /* release RunStall (set bit3 to 0) */
	// snd_sof_dsp_update_bits(sdev, DSP_REG_BAR, DSP_RESET_SW,
	// 			ADSP_RUNSTALL, 0);
}

void sof_hifixdsp_shutdown(struct snd_sof_dev *sdev)
{
	/* set RUNSTALL (bit31) to 1) */
	snd_sof_dsp_update_bits(sdev, DSP_REG_BAR, ADSP_HIFI_IO_CONFIG,
	 			RUNSTALL, RUNSTALL);

	/* (set SW_RSTN_C0 (bit4) & SW_DBG_RSTN_C0 (bit0) to 1) */
	snd_sof_dsp_update_bits(sdev, DSP_REG_BAR, ADSP_CFGREG_SW_RSTN,
				SW_RSTN_C0 | SW_DBG_RSTN_C0,
				SW_RSTN_C0 | SW_DBG_RSTN_C0);

	/* (set SW_RSTN_C0 (bit4) & SW_DBG_RSTN_C0 (bit0) to 1) */

	// /* Clear to 0 firstly */
	// snd_sof_dsp_write(sdev, DSP_REG_BAR, DSP_RESET_SW, 0x0);

	// /* RUN_STALL pull high again to reset */
	// snd_sof_dsp_update_bits(sdev, DSP_REG_BAR, DSP_RESET_SW,
	// 			ADSP_RUNSTALL, ADSP_RUNSTALL);
}

