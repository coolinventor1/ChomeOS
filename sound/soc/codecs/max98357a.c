/* Copyright (c) 2010-2011,2013-2014 The Linux Foundation. All rights reserved.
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
#include <linux/gpio.h>
#include <sound/soc.h>

#define DRV_NAME "max98357a-codec"

static int max98357a_codec_daiops_startup(struct snd_pcm_substream *substream,
		struct snd_soc_dai *dai)
{
	struct gpio_desc *dac = snd_soc_dai_get_drvdata(dai);

	gpiod_set_value(dac, 1);
	return 0;
}

static void max98357a_codec_daiops_shutdown(
		struct snd_pcm_substream *substream, struct snd_soc_dai *dai)
{
	struct gpio_desc *dac = snd_soc_dai_get_drvdata(dai);

	gpiod_set_value(dac, 0);
}

static struct snd_soc_dai_ops max98357a_codec_dai_ops = {
	.startup	= max98357a_codec_daiops_startup,
	.shutdown	= max98357a_codec_daiops_shutdown,
};

static int max98357a_codec_dai_probe(struct snd_soc_dai *dai)
{
	struct gpio_desc *dac;

	dac = devm_gpiod_get(dai->dev, "dac");
	if (IS_ERR(dac)) {
		pr_err("unable to get dac-gpio\n");
		return PTR_ERR(dac);
	}
	gpiod_direction_output(dac, 0);
	snd_soc_dai_set_drvdata(dai, dac);

	return 0;
}

static struct snd_soc_dai_driver max98357a_codec_dai_driver = {
	.name = "max98357a-codec-dai",
	.playback = {
		.stream_name = "max98357a-codec-playback",
		.channels_min = 2,
		.channels_max = 2,
		.rates = SNDRV_PCM_RATE_8000 | SNDRV_PCM_RATE_16000 |
			SNDRV_PCM_RATE_48000 | SNDRV_PCM_RATE_96000,
		.formats = SNDRV_PCM_FMTBIT_S16 | SNDRV_PCM_FMTBIT_S24 |
			SNDRV_PCM_FMTBIT_S32,
	},
	.ops = &max98357a_codec_dai_ops,
	.probe = &max98357a_codec_dai_probe,
};

static int max98357a_codec_platform_probe(struct platform_device *pdev)
{
	int ret;
	struct snd_soc_codec_driver *codec_driver;

	codec_driver = devm_kzalloc(&pdev->dev,
			sizeof(struct snd_soc_codec_driver), GFP_KERNEL);
	if (!codec_driver)
		return -ENOMEM;

	ret = snd_soc_register_codec(&pdev->dev, codec_driver,
			&max98357a_codec_dai_driver, 1);
	if (ret)
		dev_err(&pdev->dev, "%s: error registering codec dais\n",
				__func__);

	return ret;
}

static int max98357a_codec_platform_remove(struct platform_device *pdev)
{
	snd_soc_unregister_codec(&pdev->dev);
	return 0;
}

static const struct of_device_id max98357a_codec_dt_match[] = {
	{ .compatible = "qcom,max98357a-codec", },
	{}
};

static struct platform_driver max98357a_codec_platform_driver = {
	.probe	= max98357a_codec_platform_probe,
	.remove = max98357a_codec_platform_remove,
	.driver = {
		.name = DRV_NAME,
		.owner = THIS_MODULE,
		.of_match_table = max98357a_codec_dt_match,
	},
};
module_platform_driver(max98357a_codec_platform_driver);

MODULE_DESCRIPTION("QCOM MAX98357A Codec Driver");
MODULE_LICENSE("GPL v2");
MODULE_ALIAS("platform:" DRV_NAME);
MODULE_DEVICE_TABLE(of, max98357a_codec_dt_match);
