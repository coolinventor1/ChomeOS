/*
 * Copyright (c) 2015 MediaTek Inc.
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

#include <linux/clk.h>
#include <linux/clk-provider.h>
#include <linux/delay.h>
#include <linux/io.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/phy/phy.h>


#ifndef _MTK_MIPI_TX_H_
#define _MTK_MIPI_TX_H

struct mtk_mipi_tx {
	struct device *dev;
	void __iomem *regs;
	void __iomem *regs_tx1;
	u32 data_rate;
	struct clk_hw pll_hw;
	struct clk *pll;
};

#endif
