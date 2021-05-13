// SPDX-License-Identifier: (GPL-2.0-only OR BSD-3-Clause)
//
// Copyright(c) 2021 Mediatek Inc. All rights reserved.
//
// Authors: Allen-KH Cheng <allen-kh.cheng@mediatek.com>
//

/*
 * SOF Hardware interface for MTK 8195 audio DSP IP
 */

#include <linux/device.h>       /* needed by device_* */
#include <linux/platform_device.h>
#include <linux/uaccess.h>      /* needed by copy_to_user */
#include <linux/mutex.h>
#include <linux/timer.h>
#include <linux/notifier.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/of_irq.h>
#include <linux/of_fdt.h>
#include "../adsp_helper.h"
#include "mt8192.h"
#include "mt8192-clk.h"

void hifixdsp_boot_sequence(u32 boot_addr)
{
	u32 val;

	/* ADSP bootup base */
	//set reset vector
	writel(boot_addr, DSP_HIFI3_ALTVEC_C0);
	val = readl(DSP_HIFI3_ALTVEC_C0);
	pr_info("HIFIxDSP DSP_HIFI3_ALTVEC_C0 : 0x%08X \n", val);

	writel(0x3, DSP_ALTVECSEL);
	val = readl(DSP_ALTVECSEL);
	pr_info("HIFIxDSP DSP_ALTVECSEL : 0x%08X \n", val);

	//Release SW reset
	writel(0x00, DSP_CFGREG_SW_RSTN);
	val = readl(DSP_CFGREG_SW_RSTN);
	pr_info("HIFIxDSP DSP_CFGREG_SW_RSTN : 0x%08X \n", val);

	//set HIFI IO &Deassert audiodsp runstall	
	writel(0x7FFFFFFF, DSP_HIFI3_IO_CONFIG);
	val = readl(DSP_HIFI3_IO_CONFIG);
	pr_info("HIFIxDSP DSP_HIFI3_IO_CONFIG : 0x%08X \n", val);
}

void hifixdsp_shutdown(void)
{
	writel(0x0, DSP_CFGREG_SW_RSTN);
	writel(0xC0001002, DSP_HIFI3_IO_CONFIG);
	writel(0xdf, DSP_CLK_CTRL_BASE);
	writel(0x0, DSP_A_IRQ_EN);
	writel(0x0, DSP_A_WDT_REG);
}
