// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2020, The Linux Foundation. All rights reserved.
 *
 * lpass-cpu-v2.c -- ALSA SoC cpu driver for QTi LPASS
 */

#include <linux/clk.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_device.h>
#include <linux/platform_device.h>
#include <linux/regmap.h>
#include <sound/pcm.h>
#include <sound/pcm_params.h>
#include <sound/soc.h>
#include <sound/soc-dai.h>

#include "lpass-v2.h"
#include "lpass-sc7180.h"

#define LPAIF_MAX_REG 0x29000
#define LPASS_CC_MAX_REG 0x50000

static int lpass_cpu_daiops_set_sysclk(struct snd_soc_dai *dai, int clk_id,
		unsigned int freq, int dir)
{
	struct lpass_drvdata *drvdata = snd_soc_dai_get_drvdata(dai);

	dev_info(dai->dev, "%s set sysclk to %lu\n", __func__, freq);

	if (freq != 19200000 && freq != 0) {
		dev_err(dai->dev, "invalid mclk freq = %d\n",freq);
		return -1;
	}

	/* Need to set divider for requested freq */
	switch (clk_id) {
	case LPASS_MCLK0:
		regmap_write(drvdata->lpass_cc_map, LPASS_EXT_MCLK0, 0x1);
		break;
	default:
		dev_err(dai->dev, "invalid mclk id = %x\n",dai->id);
	}
	return 0;

}

static int lpass_cpu_daiops_startup(struct snd_pcm_substream *substream,
		struct snd_soc_dai *dai)
{

	struct lpass_drvdata *drvdata = snd_soc_dai_get_drvdata(dai);

	/* Enable PLL clock source for I2S clocking */
	regmap_write(drvdata->lpass_cc_map, DIG_PLL_OPMODE, 0x00000001);
	regmap_write(drvdata->lpass_cc_map, DIG_PLL_MODE, 0x0000007D);

	/* Enable MCLK for External codec */
	regmap_write(drvdata->lpass_cc_map, LPASS_EXT_MCLK0, 0x1);
	return 0;
}

static void lpass_cpu_daiops_shutdown(struct snd_pcm_substream *substream,
		struct snd_soc_dai *dai)
{
	struct lpass_drvdata *drvdata = snd_soc_dai_get_drvdata(dai);

	/* Disable PLL clock source for I2S clocking */
	regmap_write(drvdata->lpass_cc_map, DIG_PLL_OPMODE, 0x00000000);
	regmap_write(drvdata->lpass_cc_map, DIG_PLL_MODE, 0x0000007C);

	/* Disable MCLK for External codec */
	regmap_write(drvdata->lpass_cc_map, LPASS_EXT_MCLK0, 0x0);
}

static int lpass_cpu_daiops_hw_params(struct snd_pcm_substream *substream,
		struct snd_pcm_hw_params *params, struct snd_soc_dai *dai)
{
	struct lpass_drvdata *drvdata = snd_soc_dai_get_drvdata(dai);

	switch (dai->id) {

	case MI2S_PRIMARY :
		/* Bit clock configuration for 16-bit 48Khz stereo playback */
		regmap_write(drvdata->lpass_cc_map, LPAIF_M_PRI, 0x1);
		regmap_write(drvdata->lpass_cc_map, LPAIF_N_PRI, 0xffb0);
		regmap_write(drvdata->lpass_cc_map, LPAIF_D_PRI, 0xffaf);
		regmap_write(drvdata->lpass_cc_map, LPAIF_CFG_RGCR_PRI, 0x2500);
		regmap_write(drvdata->lpass_cc_map, IBIT_CBCR_PRI, 0x1);
		regmap_write(drvdata->lpass_cc_map, LPAIF_CMD_RGCR_PRI, 0x1);

		if (substream->stream == SNDRV_PCM_STREAM_PLAYBACK) {
			/* Reset MI2S1 control & configure for 16 bit 48Khz stereo data */
			regmap_write(drvdata->lpaif_map, LPASS_PRI_I2S_CTL, 0x803c0800);
			regmap_write(drvdata->lpaif_map, LPASS_PRI_I2S_CTL, 0x3c0800);
		} else {
			/* Reset MI2S1 control & configure for 16 bit 48Khz stereo data */
			regmap_write(drvdata->lpaif_map, LPASS_PRI_I2S_CTL, 0x803C0010);
			regmap_write(drvdata->lpaif_map, LPASS_PRI_I2S_CTL, 0x3C0010);
		}

		break;

	case MI2S_SECONDARY :
		/* Bit clock configuration for 16-bit 48Khz stereo playback */
		regmap_write(drvdata->lpass_cc_map, LPAIF_M_SEC, 0x1);
		regmap_write(drvdata->lpass_cc_map, LPAIF_N_SEC, 0xffb0);
		regmap_write(drvdata->lpass_cc_map, LPAIF_D_SEC, 0xffaf);
		regmap_write(drvdata->lpass_cc_map, LPAIF_CFG_RGCR_SEC, 0x2500);
		regmap_write(drvdata->lpass_cc_map, IBIT_CBCR_SEC, 0x1);
		regmap_write(drvdata->lpass_cc_map, LPAIF_CMD_RGCR_SEC, 0x1);

		/* Reset MI2S1 control & configure for 16 bit 48Khz stereo data */
		regmap_write(drvdata->lpaif_map, LPASS_SEC_I2S_CTL, 0x803c0800);
		regmap_write(drvdata->lpaif_map, LPASS_SEC_I2S_CTL, 0x3c0800);

		break;
	default:
		dev_err(dai->dev, "invalid cpu dai id = %x\n",dai->id);
		break;
	}

	return 0;
}

static int lpass_cpu_daiops_hw_free(struct snd_pcm_substream *substream,
		struct snd_soc_dai *dai)
{
	struct lpass_drvdata *drvdata = snd_soc_dai_get_drvdata(dai);

	switch (dai->id) {

	case MI2S_PRIMARY :
		/* Reset I2S control to default configuration */
		regmap_write(drvdata->lpaif_map, LPASS_PRI_I2S_CTL, 0x003C0004);

	case MI2S_SECONDARY :
		/* Reset I2S control to default configuration */
		regmap_write(drvdata->lpaif_map, LPASS_SEC_I2S_CTL, 0x003C0004);
	}
	return 0;

}

static int lpass_cpu_daiops_prepare(struct snd_pcm_substream *substream,
		struct snd_soc_dai *dai)
{

	struct lpass_drvdata *drvdata = snd_soc_dai_get_drvdata(dai);
	switch (dai->id) {

	case MI2S_PRIMARY :
		/* Output Enable for MI2S0*/
		if (substream->stream == SNDRV_PCM_STREAM_PLAYBACK) {
			regmap_write(drvdata->lpaif_map, LPASS_PRI_I2S_CTL, 0x3d0800);
		} else {
			regmap_write(drvdata->lpaif_map, LPASS_PRI_I2S_CTL, 0x3C0210);
		}
	case MI2S_SECONDARY :
		/* Speaker enable for MI2S1 */
		regmap_write(drvdata->lpaif_map, LPASS_SEC_I2S_CTL, 0x3d0800);
	}
	return 0;

}

static int lpass_cpu_daiops_trigger(struct snd_pcm_substream *substream,
		int cmd, struct snd_soc_dai *dai)
{

	struct lpass_drvdata *drvdata = snd_soc_dai_get_drvdata(dai);

	switch (cmd) {
	case SNDRV_PCM_TRIGGER_START:
	case SNDRV_PCM_TRIGGER_RESUME:
	case SNDRV_PCM_TRIGGER_PAUSE_RELEASE:
		switch (dai->id) {
		case MI2S_PRIMARY :
		/* Output Enable for MI2S0*/
		if (substream->stream == SNDRV_PCM_STREAM_PLAYBACK) {
			regmap_write(drvdata->lpaif_map, LPASS_PRI_I2S_CTL, 0x3d0800);
		} else {
			regmap_write(drvdata->lpaif_map, LPASS_PRI_I2S_CTL, 0x3C0210);
		}
		case MI2S_SECONDARY :
			regmap_write(drvdata->lpaif_map, LPASS_SEC_I2S_CTL, 0x3D0800);
		}

		break;
	case SNDRV_PCM_TRIGGER_STOP:
	case SNDRV_PCM_TRIGGER_SUSPEND:
	case SNDRV_PCM_TRIGGER_PAUSE_PUSH:
		/* Speaker disable for MI2S1 */
		switch (dai->id) {
		case MI2S_PRIMARY :
		if (substream->stream == SNDRV_PCM_STREAM_PLAYBACK) {
			regmap_write(drvdata->lpaif_map, LPASS_PRI_I2S_CTL, 0x3C0800);
		} else {
			regmap_write(drvdata->lpaif_map, LPASS_PRI_I2S_CTL, 0x3C0010);
		}
		case MI2S_SECONDARY :
			regmap_write(drvdata->lpaif_map, LPASS_SEC_I2S_CTL, 0x3C0800);
		}

		break;
	}



	return 0;

}

const struct snd_soc_dai_ops qcom_lpass_cpu_dai_ops = {
	.set_sysclk	= lpass_cpu_daiops_set_sysclk,
	.startup	= lpass_cpu_daiops_startup,
	.shutdown	= lpass_cpu_daiops_shutdown,
	.hw_params	= lpass_cpu_daiops_hw_params,
	.hw_free	= lpass_cpu_daiops_hw_free,
	.prepare	= lpass_cpu_daiops_prepare,
	.trigger	= lpass_cpu_daiops_trigger,
};
EXPORT_SYMBOL_GPL(qcom_lpass_cpu_dai_ops);

int qcom_lpass_cpu_dai_probe(struct snd_soc_dai *dai)
{
	/* Need to set core clocks here ?*/
	return 0;
}
EXPORT_SYMBOL_GPL(qcom_lpass_cpu_dai_probe);

static const struct snd_soc_component_driver lpass_cpu_comp_driver = {
	.name = "lpass-cpu",
};

static struct snd_soc_dai_driver qcom_lpass_cpu_dai_driver[] = {
	[MI2S_PRIMARY] = {
		.id = MI2S_PRIMARY,
		.name = "Primary MI2S",
		.playback = {
			.stream_name = "Primary Playback",
			.formats	= SNDRV_PCM_FMTBIT_S16,
			.rates = SNDRV_PCM_RATE_48000,
			.rate_min	= 48000,
			.rate_max	= 48000,
			.channels_min	= 2,
			.channels_max	= 2,
		},
		.capture = {
			.stream_name = "Primary Capture",
			.formats = SNDRV_PCM_FMTBIT_S16,
			.rates = SNDRV_PCM_RATE_48000,
			.rate_min	= 48000,
			.rate_max	= 48000,
			.channels_min	= 2,
			.channels_max	= 2,
		},
		.probe	= &qcom_lpass_cpu_dai_probe,
		.ops    = &qcom_lpass_cpu_dai_ops,
	},

	[MI2S_SECONDARY] = {
		.id = MI2S_SECONDARY,
		.name = "Secondary MI2S",
		.playback = {
			.stream_name = "Secondary Playback",
			.formats	= SNDRV_PCM_FMTBIT_S16,
			.rates = SNDRV_PCM_RATE_48000,
			.rate_min	= 48000,
			.rate_max	= 48000,
			.channels_min	= 2,
			.channels_max	= 2,
		},
		.probe	= &qcom_lpass_cpu_dai_probe,
		.ops    = &qcom_lpass_cpu_dai_ops,
	},
};

static const struct regmap_config lpaif_regmap_config = {
	.name = "lpaif-core-regmap",
	.reg_bits = 32,
	.reg_stride = 4,
	.val_bits = 32,
	.max_register = LPAIF_MAX_REG,
	.cache_type = REGCACHE_NONE,
};

static const struct regmap_config lpass_cc_regmap_config = {
	.name = "lpass-cc-regmap",
	.reg_bits = 32,
	.reg_stride = 4,
	.val_bits = 32,
	.max_register = LPASS_CC_MAX_REG,
	.cache_type = REGCACHE_NONE,
};

int qcom_lpass_init_clocks(struct lpass_drvdata *drvdata) {

	/* PLL Configuration for 24MHz output clock */
	regmap_write(drvdata->lpass_cc_map, DIG_PLL_MODE, 0x0);
	regmap_write(drvdata->lpass_cc_map, DIG_PLL_L_VAL, 0x00000020);
	regmap_write(drvdata->lpass_cc_map, DIG_PLL_CAL_L_VAL, 0x00000020);
	regmap_write(drvdata->lpass_cc_map, DIG_PLL_USER_CTL, 0x00005105);
	regmap_write(drvdata->lpass_cc_map, DIG_PLL_USER_CTL_U, 0x00004805);
	regmap_write(drvdata->lpass_cc_map, DIG_PLL_CONFIG_CTL_U, 0x00002067);
	regmap_write(drvdata->lpass_cc_map, DIG_PLL_MODE, 0x0000007C);

	return 0;
}

int qcom_lpass_cpu_probe(struct platform_device *pdev) {

	struct lpass_drvdata *drvdata;
	struct resource *res;
	struct device *dev = &pdev->dev;
	const struct of_device_id *match;
	int ret;

	drvdata = devm_kzalloc(&pdev->dev, sizeof(struct lpass_drvdata),
			       GFP_KERNEL);
	if (!drvdata) {
		dev_err(&pdev->dev, "Failed to allocate drvdata\n");
		return -ENOMEM;
	}
	platform_set_drvdata(pdev, drvdata);

	match = of_match_device(dev->driver->of_match_table, dev);
	if(!match)
		return -EINVAL;

	res = platform_get_resource_byname(pdev, IORESOURCE_MEM, "lpass-lpaif");

	drvdata->lpaif = devm_ioremap_resource(&pdev->dev, res);
	if (IS_ERR((void const __force *)drvdata->lpaif)) {
		dev_err(&pdev->dev, "error mapping lpaif reg resource: %ld\n",
				PTR_ERR((void const __force *)drvdata->lpaif));
		return PTR_ERR((void const __force *)drvdata->lpaif);
	}
	
	res = platform_get_resource_byname(pdev, IORESOURCE_MEM, "lpass-cc");

	drvdata->lpass_cc = devm_ioremap_resource(&pdev->dev, res);
	if (IS_ERR((void const __force *)drvdata->lpass_cc)) {
		dev_err(&pdev->dev, "error mapping lpass_cc reg resource: %ld\n",
				PTR_ERR((void const __force *)drvdata->lpass_cc));
		return PTR_ERR((void const __force *)drvdata->lpass_cc);
	}	

	drvdata->lpaif_map = devm_regmap_init_mmio(&pdev->dev, drvdata->lpaif,
						   &lpaif_regmap_config);
	if (IS_ERR(drvdata->lpaif_map)) {
		dev_err(&pdev->dev, "error initializing regmap: %ld\n",
			PTR_ERR(drvdata->lpaif_map));
		return PTR_ERR(drvdata->lpaif_map);
	}

	drvdata->lpass_cc_map = devm_regmap_init_mmio(&pdev->dev, drvdata->lpass_cc,
						      &lpass_cc_regmap_config);
	if (IS_ERR(drvdata->lpass_cc_map)) {
		dev_err(&pdev->dev, "error initializing regmap below: %ld\n",
			PTR_ERR(drvdata->lpass_cc_map));
		return PTR_ERR(drvdata->lpass_cc_map);
	}

	qcom_lpass_init_clocks(drvdata);

	ret  = devm_snd_soc_register_component(&pdev->dev,
					       &lpass_cpu_comp_driver,
					       qcom_lpass_cpu_dai_driver,
					       ARRAY_SIZE(qcom_lpass_cpu_dai_driver));

	ret = qcom_lpass_platform_register(pdev);
	if (ret) {
		dev_err(&pdev->dev, "error registering platform driver: %d\n",
			ret);
	}

	return 0;
}
EXPORT_SYMBOL(qcom_lpass_cpu_probe);

int qcom_lpass_cpu_remove(struct platform_device *pdev) {

	struct lpass_drvdata *drvdata = platform_get_drvdata(pdev);
	kfree(drvdata);

	return 0;
}
EXPORT_SYMBOL(qcom_lpass_cpu_remove);
