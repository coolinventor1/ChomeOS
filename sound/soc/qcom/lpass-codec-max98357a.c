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
#include <sound/soc.h>

#define DRV_NAME "lpass-codec-max98357a"

static struct snd_soc_dai_driver max_codec_dai = {
		.name = "lpass-codec-max98357a-dai",
		.playback = {
			.stream_name = "lpass-mi2s-playback",
			.channels_min = 2,
			.channels_max = 2,
			.rates = SNDRV_PCM_RATE_8000_192000,
			.formats = SNDRV_PCM_FMTBIT_S16 |
				SNDRV_PCM_FMTBIT_S24 |
				SNDRV_PCM_FMTBIT_S32,
		},
		.capture = {
			.stream_name = "lpass-mi2s-capture",
			.channels_min = 2,
			.channels_max = 2,
			.rates = SNDRV_PCM_RATE_8000_192000,
			.formats = SNDRV_PCM_FMTBIT_S16 |
				SNDRV_PCM_FMTBIT_S24,
		},
};

static int max_codec_probe(struct snd_soc_codec *codec)
{
	return 0;
}

static int max_codec_remove(struct snd_soc_codec *codec)
{
	return 0;
}

static const struct snd_soc_codec_driver max_codec = {
	.num_controls = 0,
	.probe = max_codec_probe,
	.remove = max_codec_remove,
};

static int max_codec_platform_probe(struct platform_device *pdev)
{
	int ret;

	dev_set_name(&pdev->dev, "%s", DRV_NAME);

	ret = snd_soc_register_codec(&pdev->dev, &max_codec,
			&max_codec_dai, 1);
	if (ret)
		dev_err(&pdev->dev, "%s: error registering codec dais\n",
				__func__);

	return ret;
}

static int max_codec_platform_remove(struct platform_device *pdev)
{
	snd_soc_unregister_codec(&pdev->dev);
	return 0;
}

static const struct of_device_id max_codec_dt_match[] = {
	{ .compatible = "qcom,lpass-codec-max98357a", },
	{}
};

static struct platform_driver max_codec_driver = {
	.probe	= max_codec_platform_probe,
	.remove = max_codec_platform_remove,
	.driver = {
		.name = DRV_NAME,
		.owner = THIS_MODULE,
		.of_match_table = max_codec_dt_match,
	},
};
module_platform_driver(max_codec_driver);

MODULE_DESCRIPTION("QCOM LPASS MAX98357A Codec Driver");
MODULE_LICENSE("GPL v2");
MODULE_ALIAS("platform:" DRV_NAME);
MODULE_DEVICE_TABLE(of, max_codec_dt_match);
