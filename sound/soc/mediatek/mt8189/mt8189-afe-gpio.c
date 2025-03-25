// SPDX-License-Identifier: GPL-2.0
/*
 *  mt8189-afe-gpio.c  --  Mediatek 8189 afe gpio ctrl
 *
 *  Copyright (c) 2024 MediaTek Inc.
 *  Author: Darren Ye <darren.ye@mediatek.com>
 */

#include <linux/gpio.h>
#include <linux/pinctrl/consumer.h>

#include "mt8189-afe-common.h"
#include "mt8189-afe-gpio.h"

struct pinctrl *aud_pinctrl;
struct audio_gpio_attr {
	const char *name;
	bool gpio_prepare;
	struct pinctrl_state *gpioctrl;
};

static struct audio_gpio_attr aud_gpios[MT8189_AFE_GPIO_GPIO_NUM] = {
	[MT8189_AFE_GPIO_I2SOUT0_OFF] = {"aud-gpio-i2sout0-off", false, NULL},
	[MT8189_AFE_GPIO_I2SOUT0_ON] = {"aud-gpio-i2sout0-on", false, NULL},
	[MT8189_AFE_GPIO_I2SIN0_OFF] = {"aud-gpio-i2sin0-off", false, NULL},
	[MT8189_AFE_GPIO_I2SIN0_ON] = {"aud-gpio-i2sin0-on", false, NULL},
	[MT8189_AFE_GPIO_I2SOUT1_OFF] = {"aud-gpio-i2sout1-off", false, NULL},
	[MT8189_AFE_GPIO_I2SOUT1_ON] = {"aud-gpio-i2sout1-on", false, NULL},
	[MT8189_AFE_GPIO_I2SIN1_OFF] = {"aud-gpio-i2sin1-off", false, NULL},
	[MT8189_AFE_GPIO_I2SIN1_ON] = {"aud-gpio-i2sin1-on", false, NULL},
	[MT8189_AFE_GPIO_AP_DMIC_OFF] = {"aud-gpio-ap-dmic-off", false, NULL},
	[MT8189_AFE_GPIO_AP_DMIC_ON] = {"aud-gpio-ap-dmic-on", false, NULL},
	[MT8189_AFE_GPIO_AP_DMIC1_OFF] = {"aud-gpio-ap-dmic1-off", false, NULL},
	[MT8189_AFE_GPIO_AP_DMIC1_ON] = {"aud-gpio-ap-dmic1-on", false, NULL},
	[MT8189_AFE_GPIO_PCM_OFF] = {"aud-gpio-pcm-off", false, NULL},
	[MT8189_AFE_GPIO_PCM_ON] = {"aud-gpio-pcm-on", false, NULL},
};

static DEFINE_MUTEX(gpio_request_mutex);

int mt8189_afe_gpio_init(struct mtk_base_afe *afe)
{
	int ret;
	int i = 0;

	aud_pinctrl = devm_pinctrl_get(afe->dev);
	if (IS_ERR(aud_pinctrl)) {
		ret = PTR_ERR(aud_pinctrl);
		dev_info(afe->dev, "%s(), ret %d, cannot get aud_pinctrl!\n",
			__func__, ret);
		return -ENODEV;
	}

	for (i = 0; i < MT8189_AFE_GPIO_GPIO_NUM; i++) {
		if (aud_gpios[i].name == NULL) {
			dev_info(afe->dev, "%s(), gpio id %d not define!!!\n",
			 __func__, i);
		}
	}

	for (i = 0; i < ARRAY_SIZE(aud_gpios); i++) {
		aud_gpios[i].gpioctrl = pinctrl_lookup_state(aud_pinctrl,
					aud_gpios[i].name);
		if (IS_ERR(aud_gpios[i].gpioctrl)) {
			ret = PTR_ERR(aud_gpios[i].gpioctrl);
			dev_dbg(afe->dev, "%s(), pinctrl_lookup_state %s fail, ret %d\n",
				__func__, aud_gpios[i].name, ret);
		} else
			aud_gpios[i].gpio_prepare = true;
	}

	/* gpio status init */
	mt8189_afe_gpio_request(afe, false, MT8189_DAI_ADDA, 0);
	mt8189_afe_gpio_request(afe, false, MT8189_DAI_ADDA, 1);

	return 0;
}

static int mt8189_afe_gpio_select(struct mtk_base_afe *afe,
				  enum mt8189_afe_gpio type)
{
	int ret = 0;

	if (type >= MT8189_AFE_GPIO_GPIO_NUM) {
		dev_info(afe->dev, "%s(), error, invalid gpio type %d\n",
			__func__, type);
		return -EINVAL;
	}

	if (!aud_gpios[type].gpio_prepare) {
		dev_info(afe->dev, "%s(), error, gpio type %d not prepared\n",
			 __func__, type);
		return -EIO;
	}

	ret = pinctrl_select_state(aud_pinctrl,
				   aud_gpios[type].gpioctrl);
	if (ret)
		dev_info(afe->dev, "%s(), error, can not set gpio type %d\n",
			__func__, type);

	return ret;
}

int mt8189_afe_gpio_request(struct mtk_base_afe *afe, bool enable,
			    int dai, int uplink)
{
	dev_info(afe->dev, "%s(), enable: %d, dai: %d, uplink: %d.\n", __func__,
		enable, dai, uplink);

	mutex_lock(&gpio_request_mutex);
	switch (dai) {
	case MT8189_DAI_I2S_IN0:
	case MT8189_DAI_I2S_OUT0:
		dev_info(afe->dev, "%s(), set enable: %d, DAI_I2S_IN0, DAI_I2S_OUT0.\n",
			 __func__, enable);
		if (enable) {
			mt8189_afe_gpio_select(afe, MT8189_AFE_GPIO_I2SIN0_ON);
			mt8189_afe_gpio_select(afe, MT8189_AFE_GPIO_I2SOUT0_ON);
		} else {
			mt8189_afe_gpio_select(afe, MT8189_AFE_GPIO_I2SIN0_OFF);
			mt8189_afe_gpio_select(afe, MT8189_AFE_GPIO_I2SOUT0_OFF);
		}
		break;
	case MT8189_DAI_I2S_IN1:
	case MT8189_DAI_I2S_OUT1:
		dev_info(afe->dev, "%s(), set enable: %d, DAI_I2S_IN1,DAI_I2S_OUT1.\n",
			 __func__, enable);
		if (enable) {
			mt8189_afe_gpio_select(afe, MT8189_AFE_GPIO_I2SIN1_ON);
			mt8189_afe_gpio_select(afe, MT8189_AFE_GPIO_I2SOUT1_ON);
		} else {
			mt8189_afe_gpio_select(afe, MT8189_AFE_GPIO_I2SIN1_OFF);
			mt8189_afe_gpio_select(afe, MT8189_AFE_GPIO_I2SOUT1_OFF);
		}
		break;
	case MT8189_DAI_AP_DMIC:
		if (enable)
			mt8189_afe_gpio_select(afe, MT8189_AFE_GPIO_AP_DMIC_ON);
		else
			mt8189_afe_gpio_select(afe, MT8189_AFE_GPIO_AP_DMIC_OFF);
		break;
	case MT8189_DAI_AP_DMIC_CH34:
		if (enable)
			mt8189_afe_gpio_select(afe, MT8189_AFE_GPIO_AP_DMIC1_ON);
		else
			mt8189_afe_gpio_select(afe, MT8189_AFE_GPIO_AP_DMIC1_OFF);
		break;
	case MT8189_DAI_PCM_0:
		dev_info(afe->dev, "%s(), set enable: %d, PCM GPIO.\n",
			 __func__, enable);
		if (enable)
			mt8189_afe_gpio_select(afe, MT8189_AFE_GPIO_PCM_ON);
		else
			mt8189_afe_gpio_select(afe, MT8189_AFE_GPIO_PCM_OFF);
		break;	
	default:
		mutex_unlock(&gpio_request_mutex);
		dev_info(afe->dev, "%s(), invalid dai %d\n", __func__, dai);
		return -EINVAL;
	}
	mutex_unlock(&gpio_request_mutex);
	return 0;
}
EXPORT_SYMBOL_GPL(mt8189_afe_gpio_request);

bool mt8189_afe_gpio_is_prepared(enum mt8189_afe_gpio type)
{
	return aud_gpios[type].gpio_prepare;
}
EXPORT_SYMBOL_GPL(mt8189_afe_gpio_is_prepared);

