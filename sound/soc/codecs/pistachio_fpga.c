/*
 * IMG Pistachio fpga codec driver
 *
 * Copyright (C) 2014 Imagination Technologies Ltd.
 *
 * Author: Damien Horsley <Damien.Horsley@imgtec.com>
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 */

#include <linux/module.h>
#include <linux/moduleparam.h>
#include <sound/initval.h>
#include <linux/of.h>
#include <sound/pcm.h>
#include <sound/soc.h>

#define DRV_NAME "pistachio-fpga"

static const struct snd_soc_dapm_widget pistachio_fpga_widgets[] = {
	SND_SOC_DAPM_OUTPUT("spdif-out"),
	SND_SOC_DAPM_OUTPUT("i2s-out"),
	SND_SOC_DAPM_INPUT("spdif-in"),
	SND_SOC_DAPM_INPUT("i2s-in"),
	SND_SOC_DAPM_OUTPUT("parallel-out")
};

static const struct snd_soc_dapm_route pistachio_fpga_routes[] = {
	{ "spdif-out", NULL, "Playback-spdif" },
	{ "i2s-out", NULL, "Playback-i2s" },
	{ "spdif-in", NULL, "Caputre-spdif" },
	{ "i2s-in", NULL, "Caputre-i2s" },
	{ "parallel-out", NULL, "Playback-parallel" }
};

static int pistachio_fpga_set_fmt(struct snd_soc_dai *dai, unsigned int fmt)
{
	return 0;
}

static int pistachio_fpga_set_sysclk(struct snd_soc_dai *dai,
		int clk_id, unsigned int freq, int dir)
{
	return 0;
}

static const struct snd_soc_dai_ops pistachio_fpga_ops = {
	.set_fmt = pistachio_fpga_set_fmt,
	.set_sysclk = pistachio_fpga_set_sysclk
};

static struct snd_soc_codec_driver soc_codec_pistachio_fpga = {
	.dapm_widgets = pistachio_fpga_widgets,
	.num_dapm_widgets = ARRAY_SIZE(pistachio_fpga_widgets),
	.dapm_routes = pistachio_fpga_routes,
	.num_dapm_routes = ARRAY_SIZE(pistachio_fpga_routes)
};

static struct snd_soc_dai_driver pistachio_fpga_dai[] = {
	{
		.name		= "fpga_codec_spdif_out",
		.playback	= {
			.stream_name	= "Playback-spdif",
			.channels_min	= 2,
			.channels_max	= 2,
			.rates		= SNDRV_PCM_RATE_8000_192000,
			.formats	= SNDRV_PCM_FMTBIT_S32_LE
		},
		.ops = &pistachio_fpga_ops
	},
	{
		.name		= "fpga_codec_i2s_out",
		.playback	= {
			.stream_name	= "Playback-i2s",
			.channels_min	= 2,
			.channels_max	= 12,
			.rates		= SNDRV_PCM_RATE_8000_192000,
			.formats	= SNDRV_PCM_FMTBIT_S32_LE
		},
		.ops = &pistachio_fpga_ops
	},
	{
		.name		= "fpga_codec_spdif_in",
		.capture	= {
			.stream_name	= "Caputre-spdif",
			.channels_min	= 2,
			.channels_max	= 2,
			.rates		= SNDRV_PCM_RATE_8000_192000,
			.formats	= SNDRV_PCM_FMTBIT_S32_LE
		},
		.ops = &pistachio_fpga_ops
	},
	{
		.name		= "fpga_codec_i2s_in",
		.capture	= {
			.stream_name	= "Caputre-i2s",
			.channels_min	= 2,
			.channels_max	= 12,
			.rates		= SNDRV_PCM_RATE_8000_192000,
			.formats	= SNDRV_PCM_FMTBIT_S24_LE |
						SNDRV_PCM_FMTBIT_S16_LE
		},
		.ops = &pistachio_fpga_ops
	},
	{
		.name		= "fpga_codec_parallel_out",
		.playback	= {
			.stream_name	= "Playback-parallel",
			.channels_min	= 2,
			.channels_max	= 2,
			.rates		= SNDRV_PCM_RATE_8000_192000,
			.formats	= SNDRV_PCM_FMTBIT_S32_LE |
						SNDRV_PCM_FMTBIT_S24_LE
		},
		.ops = &pistachio_fpga_ops
	}
};

static int pistachio_fpga_probe(struct platform_device *pdev)
{
	int ret;

	ret = snd_soc_register_codec(&pdev->dev, &soc_codec_pistachio_fpga,
			pistachio_fpga_dai, ARRAY_SIZE(pistachio_fpga_dai));

	if (!ret)
		dev_dbg(&pdev->dev, "Probe successful\n");

	return ret;
}

static int pistachio_fpga_remove(struct platform_device *pdev)
{
	snd_soc_unregister_codec(&pdev->dev);

	return 0;
}

static const struct of_device_id pistachio_fpga_dt_ids[] = {
	{ .compatible = "img,pistachio-fpga-codec", },
	{ }
};
MODULE_DEVICE_TABLE(of, pistachio_fpga_dt_ids);

static struct platform_driver pistachio_fpga_codec_driver = {
	.probe		= pistachio_fpga_probe,
	.remove		= pistachio_fpga_remove,
	.driver		= {
		.name	= DRV_NAME,
		.owner	= THIS_MODULE,
		.of_match_table = of_match_ptr(pistachio_fpga_dt_ids)
	}
};

module_platform_driver(pistachio_fpga_codec_driver);

MODULE_AUTHOR("Damien Horsley <Damien.Horsley@imgtec.com>");
MODULE_DESCRIPTION("Pistachio FPGA Codec Driver");
MODULE_LICENSE("GPL v2");
