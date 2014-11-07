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

#include <linux/module.h>
#include <linux/clk.h>
#include <sound/soc.h>
#include <sound/pcm_params.h>
#include "lpass-lpaif.h"
#include "lpass-pcm-mi2s.h"

#define DRV_NAME	"lpass-cpu-dai"
#define DRV_VERSION	"1.0"

#define LPASS_OSR_TO_BIT_DIVIDER	4

struct lpass_cpu_dai_data {
	struct clk *mi2s_bit_clk;
	struct clk *mi2s_osr_clk;
	int clocks_enabled;
};

static int lpass_cpu_mi2s_hw_params(struct snd_pcm_substream *substream,
					struct snd_pcm_hw_params *params,
					struct snd_soc_dai *dai)
{
	uint32_t ret = 0;
	uint32_t bit_act;
	uint32_t bit_width = params_format(params);
	uint32_t channels = params_channels(params);
	uint32_t rate = params_rate(params);
	struct snd_pcm_runtime *runtime = substream->runtime;
	struct lpass_runtime_data_t *prtd = runtime->private_data;
	struct lpass_cpu_dai_data *pdata = snd_soc_dai_get_drvdata(dai);

	if (substream->stream != SNDRV_PCM_STREAM_PLAYBACK) {
		dev_err(dai->dev, "%s: Invalid stream direction\n", __func__);
		return -EINVAL;
	}

	bit_act = snd_pcm_format_width(bit_width);
	if (bit_act < 0) {
		dev_err(dai->dev, "%s: Invalid bit width given\n", __func__);
		return bit_act;
	}

	prtd->pcm_stream_info.bit_width = bit_act;

	/* disable SPKR to make sure it will start in sane state */
	lpaif_cfg_i2s_playback(0, 0, LPAIF_I2S_PORT_MI2S);

	/* Set channel info, it will take effect only if SPKR is enabled */
	ret = lpaif_cfg_mi2s_playback_hwparams_channels(channels,
			LPAIF_I2S_PORT_MI2S, bit_act);
	if (ret) {
		dev_err(dai->dev, "%s: Channel setting unsuccessful\n",
				__func__);
		return -EINVAL;
	}

	ret = lpaif_cfg_mi2s_hwparams_bit_width(bit_width, LPAIF_I2S_PORT_MI2S);
	if (ret) {
		dev_err(dai->dev, "%s: Could not set bit width in HW\n",
				__func__);
		return -EINVAL;
	}

	ret = clk_set_rate(pdata->mi2s_osr_clk,
		(rate * bit_act * channels * LPASS_OSR_TO_BIT_DIVIDER));
	if (ret) {
		dev_err(dai->dev, "%s: error in setting mi2s osr clk: %d\n",
				__func__, ret);
		return ret;
	}
	ret = clk_prepare_enable(pdata->mi2s_osr_clk);
	if (ret) {
		dev_err(dai->dev, "%s: error in enabling mi2s osr clk: %d\n",
				__func__, ret);
		return ret;
	}

	ret = clk_set_rate(pdata->mi2s_bit_clk, rate * bit_act * channels);
	if (ret) {
		dev_err(dai->dev, "%s: error in setting mi2s bit clk: %d\n",
				__func__, ret);
		goto err;
	}
	ret = clk_prepare_enable(pdata->mi2s_bit_clk);
	if (ret) {
		dev_err(dai->dev, "%s: error in enabling mi2s bit clk: %d\n",
				__func__, ret);
		goto err;
	}

	pdata->clocks_enabled = 1;

	return 0;

err:
	clk_disable_unprepare(pdata->mi2s_osr_clk);

	return ret;
}

static int lpass_cpu_mi2s_hw_free(struct snd_pcm_substream *substream,
					struct snd_soc_dai *dai)
{
	struct lpass_cpu_dai_data *pdata = snd_soc_dai_get_drvdata(dai);

	if (pdata->clocks_enabled) {
		clk_disable_unprepare(pdata->mi2s_osr_clk);
		clk_disable_unprepare(pdata->mi2s_bit_clk);
	}
	pdata->clocks_enabled = 0;

	return 0;
}

static int lpass_cpu_mi2s_startup(struct snd_pcm_substream *substream,
					struct snd_soc_dai *dai)
{
	struct lpass_cpu_dai_data *pdata = snd_soc_dai_get_drvdata(dai);

	if (substream->stream == SNDRV_PCM_STREAM_PLAYBACK) {
		lpaif_cfg_i2s_playback(0, 0, LPAIF_I2S_PORT_MI2S);
	} else {
		dev_err(dai->dev, "%s: Invalid stream direction\n", __func__);
		return -EINVAL;
	}

	pdata->mi2s_osr_clk = clk_get(dai->dev, "mi2s_osr_clk");
	if (IS_ERR(pdata->mi2s_osr_clk)) {
		dev_err(dai->dev, "%s: Error in getting mi2s_osr_clk\n",
				__func__);
		return PTR_ERR(pdata->mi2s_osr_clk);
	}

	pdata->mi2s_bit_clk = clk_get(dai->dev, "mi2s_bit_clk");
	if (IS_ERR(pdata->mi2s_bit_clk)) {
		dev_err(dai->dev, "%s: Error in getting mi2s_bit_clk\n",
				__func__);
		clk_put(pdata->mi2s_osr_clk);
		return PTR_ERR(pdata->mi2s_bit_clk);
	}

	return 0;
}

static void lpass_cpu_mi2s_shutdown(struct snd_pcm_substream *substream,
					struct snd_soc_dai *dai)
{
	struct lpass_cpu_dai_data *pdata = snd_soc_dai_get_drvdata(dai);

	clk_put(pdata->mi2s_osr_clk);
	clk_put(pdata->mi2s_bit_clk);
}

static struct snd_soc_dai_ops lpass_cpu_mi2s_ops = {
	.startup	= lpass_cpu_mi2s_startup,
	.shutdown	= lpass_cpu_mi2s_shutdown,
	.hw_params	= lpass_cpu_mi2s_hw_params,
	.hw_free	= lpass_cpu_mi2s_hw_free,
};

static int lpass_cpu_mi2s_probe(struct snd_soc_dai *dai)
{
	struct lpass_cpu_dai_data *pdata;

	pdata = kzalloc(sizeof(struct lpass_cpu_dai_data), GFP_KERNEL);
	if (!pdata)
		return -ENOMEM;

	snd_soc_dai_set_drvdata(dai, pdata);
	pdata->clocks_enabled = 0;

	return 0;
}

static int lpass_cpu_mi2s_remove(struct snd_soc_dai *dai)
{
	struct lpass_cpu_dai_data *pdata = snd_soc_dai_get_drvdata(dai);

	kfree(pdata);

	return 0;
}

static struct snd_soc_dai_driver lpass_cpu_dai = {
	.playback = {
		.rates		= SNDRV_PCM_RATE_8000_192000,
		.formats	= SNDRV_PCM_FMTBIT_S16 |
				SNDRV_PCM_FMTBIT_S24 |
				SNDRV_PCM_FMTBIT_S32,
		.channels_min	= 2,
		.channels_max	= 2,
		.rate_min	= 8000,
		.rate_max	= 192000,
	},
	.ops    = &lpass_cpu_mi2s_ops,
	.name = "lpass-mi2s-dai",
	.probe	= &lpass_cpu_mi2s_probe,
	.remove	= &lpass_cpu_mi2s_remove,
};

static const struct snd_soc_component_driver lpass_cpu_component = {
	.name           = DRV_NAME,
};

static int lpass_cpu_dai_probe(struct platform_device *pdev)
{
	int ret;

	ret = devm_snd_soc_register_component(&pdev->dev, &lpass_cpu_component,
			&lpass_cpu_dai, 1);
	if (ret)
		dev_err(&pdev->dev, "%s: error registering soc dai\n",
				__func__);

	return ret;
}

static const struct of_device_id lpass_cpu_dai_dt_match[] = {
	{.compatible = "qcom,lpass-cpu-dai"},
	{}
};

static struct platform_driver lpass_cpu_dai_driver = {
	.probe	= lpass_cpu_dai_probe,
	.driver	= {
		.name	= DRV_NAME,
		.owner	= THIS_MODULE,
		.of_match_table = lpass_cpu_dai_dt_match,
	},
};
module_platform_driver(lpass_cpu_dai_driver);

MODULE_DESCRIPTION("QCOM LPASS CPU DAI DRIVER");
MODULE_LICENSE("GPL v2");
MODULE_ALIAS("platform:" DRV_NAME);
MODULE_DEVICE_TABLE(of, lpass_cpu_dai_dt_match);
MODULE_VERSION(DRV_VERSION);
