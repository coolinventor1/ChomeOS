// SPDX-License-Identifier: (GPL-2.0-only OR BSD-3-Clause)
//
// Copyright(c) 2021 Mediatek Inc. All rights reserved.
//
// Authors: Allen-KH Cheng <allen-kh.cheng@mediatek.com>
//

#ifndef MT8192_CLK_H
#define MT8192_CLK_H

enum ADSP_CLK_ID {
	CLK_SCP_ADSP_AUDIODSP,
	CLK_TOP_ADSP_SEL,
	CLK_TOP_CLK26M,
	CLK_TOP_ADSPLL,
	CLK_TOP_SCP_SELL,
	ADSP_CLK_NUM
};

int platform_parse_clock(struct device *dev);
int adsp_enable_clock(struct device *dev);
void adsp_disable_clock(struct device *dev);
int adsp_default_clk_init(struct device *dev, int enable);
void adsp_pm_register_early(struct device *dev);
void adsp_pm_unregister_last(struct device *dev);
int adsp_power_enable(struct device *dev);
int adsp_power_disable(struct device *dev);

#endif /* MT8192_CLK_H */
