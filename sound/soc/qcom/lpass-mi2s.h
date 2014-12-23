/*
 * Copyright (c) 2010-2011,2013-2014 The Linux Foundation. All rights reserved.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 and
 * only version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#ifndef _LPASS_MI2S_H
#define _LPASS_MI2S_H

/*
 * Device data for the multi-channel I2S port in the low-power audio
 * interface (LPAIF) within the low-power audio subsystem (LPASS).
 * Both the CPU DAI driver and platform driver will access this.
 */
struct lpass_mi2s_data {
	void __iomem *base;
	struct clk *ahbix_clk;
	struct clk *mi2s_bit_clk;
	struct clk *mi2s_osr_clk;
	int irqnum;
	uint8_t prepare_start;
	uint32_t period_index;
};

int lpass_pcm_mi2s_platform_register(struct device *dev);

#endif /* _LPASS_MI2S_H */
