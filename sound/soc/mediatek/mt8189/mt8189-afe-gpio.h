/* SPDX-License-Identifier: GPL-2.0 */
/*
 * mt8189-afe-gpio.h  --  Mediatek 8189 afe gpio ctrl definition
 *
 *  Copyright (c) 2024 MediaTek Inc.
 *  Author: Darren Ye <darren.ye@mediatek.com>
 */

#ifndef _MT8189_AFE_GPIO_H_
#define _MT8189_AFE_GPIO_H_

enum mt8189_afe_gpio {
	MT8189_AFE_GPIO_I2SOUT0_OFF,
	MT8189_AFE_GPIO_I2SOUT0_ON,
	MT8189_AFE_GPIO_I2SIN0_OFF,
	MT8189_AFE_GPIO_I2SIN0_ON,
	MT8189_AFE_GPIO_I2SOUT1_OFF,
	MT8189_AFE_GPIO_I2SOUT1_ON,
	MT8189_AFE_GPIO_I2SIN1_OFF,
	MT8189_AFE_GPIO_I2SIN1_ON,
	MT8189_AFE_GPIO_AP_DMIC_OFF,
	MT8189_AFE_GPIO_AP_DMIC_ON,
	MT8189_AFE_GPIO_AP_DMIC1_OFF,
	MT8189_AFE_GPIO_AP_DMIC1_ON,
	MT8189_AFE_GPIO_PCM_OFF,
	MT8189_AFE_GPIO_PCM_ON,
	MT8189_AFE_GPIO_GPIO_NUM
};

struct mtk_base_afe;

int mt8189_afe_gpio_init(struct mtk_base_afe *afe);
int mt8189_afe_gpio_request(struct mtk_base_afe *afe, bool enable,
			    int dai, int uplink);
bool mt8189_afe_gpio_is_prepared(enum mt8189_afe_gpio type);

#endif
