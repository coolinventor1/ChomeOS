// SPDX-License-Identifier: (GPL-2.0-only OR BSD-3-Clause)
//
// This file is provided under a dual BSD/GPLv2 license.  When using or
// redistributing this file, you may do so under either license.
//
// Copyright(c) 2021 Advanced Micro Devices, Inc. All rights reserved.
//
// Authors: Ajit Pandey <AjitKumar.Pandey@amd.com>
//

/*
 * Machine driver for Renoir audio endpoints with SOF and NODSP usecase
 */

#include <sound/core.h>
#include <sound/soc.h>
#include <sound/pcm.h>
#include <sound/pcm_params.h>
#include <sound/soc-dapm.h>
#include <sound/jack.h>
#include <linux/clk.h>
#include <linux/dmi.h>
#include <linux/gpio.h>
#include <linux/gpio/consumer.h>
#include <linux/module.h>
#include <linux/i2c.h>
#include <linux/input.h>
#include <linux/io.h>
#include <linux/acpi.h>
#include <sound/soc-acpi.h>

#include "../codecs/rt5682.h"
#include "../codecs/rt1019.h"
#include "mach-config.h"

#define PCO_PLAT_CLK 48000000
#define RT5682_PLL_FREQ (48000 * 512)
#define DUAL_CHANNEL	    2
#define FOUR_CHANNEL	    4

static struct snd_soc_jack pco_jack;
static struct clk *rt5682_dai_wclk;
static struct clk *rt5682_dai_bclk;
static int sof_links;
static int acp_links;

enum be_id {
	HEADSET_BE_ID = 0,
	AMP_BE_ID,
	DMIC_BE_ID,
};
enum end_points {
	NONE = 0,
	SOF_DSP,
	NO_DSP,
};

static struct snd_soc_codec_conf rt1019_conf[] = {
	{
		 .dlc = COMP_CODEC_CONF("i2c-10EC1019:00"),
		 .name_prefix = "Left",
	},
	{
		 .dlc = COMP_CODEC_CONF("i2c-10EC1019:01"),
		 .name_prefix = "Right",
	},
};

static const struct snd_soc_dapm_route rt5682_map[] = {
	/* HP jack connectors - unknown if we have jack detection */
	{ "Headphone Jack", NULL, "HPOL" },
	{ "Headphone Jack", NULL, "HPOR" },

	/* other jacks */
	{ "IN1P", NULL, "Headset Mic" },
};

static const struct snd_soc_dapm_route rt1019_map_lr[] = {
	{ "Left Spk", NULL, "Left SPO" },
	{ "Right Spk", NULL, "Right SPO" },
};

static int acp3x_asoc_rn_5682_init(struct snd_soc_pcm_runtime *rtd)
{
	int ret;
	struct snd_soc_card *card = rtd->card;
	struct snd_soc_dai *codec_dai = asoc_rtd_to_codec(rtd, 0);
	struct snd_soc_component *component = codec_dai->component;

	dev_info(rtd->dev, "codec dai name = %s\n", codec_dai->name);

	/* set rt5682 dai fmt */
	ret =  snd_soc_dai_set_fmt(codec_dai, SND_SOC_DAIFMT_I2S | SND_SOC_DAIFMT_NB_NF
				   | SND_SOC_DAIFMT_CBM_CFM);
	if (ret < 0) {
		dev_err(rtd->card->dev, "Failed to set rt5682 dai fmt: %d\n", ret);
		return ret;
	}
	/* set codec PLL */
	ret = snd_soc_dai_set_pll(codec_dai, RT5682_PLL2, RT5682_PLL2_S_MCLK,
				     PCO_PLAT_CLK, RT5682_PLL_FREQ);
	if (ret < 0) {
		dev_err(rtd->dev, "can't set rt5682 PLL: %d\n", ret);
		return ret;
	}

	/* Set codec sysclk */
	ret = snd_soc_dai_set_sysclk(codec_dai, RT5682_SCLK_S_PLL2,
					 RT5682_PLL_FREQ, SND_SOC_CLOCK_IN);
	if (ret < 0) {
		dev_err(rtd->dev, "Failed to set rt5682 SYSCLK: %d\n", ret);
		return ret;
	}
	/* Set tdm/i2s1 master bclk ratio */
	ret = snd_soc_dai_set_bclk_ratio(codec_dai, 64);
	if (ret < 0) {
		dev_err(rtd->dev, "Failed to set rt5682 tdm bclk ratio: %d\n", ret);
		return ret;
	}

	rt5682_dai_wclk = clk_get(component->dev, "rt5682-dai-wclk");
	rt5682_dai_bclk = clk_get(component->dev, "rt5682-dai-bclk");


	ret = snd_soc_card_jack_new(card, "Headset Jack",
					SND_JACK_HEADSET | SND_JACK_LINEOUT |
					SND_JACK_BTN_0 | SND_JACK_BTN_1 |
					SND_JACK_BTN_2 | SND_JACK_BTN_3,
					&pco_jack, NULL, 0);
	if (ret) {
		dev_err(card->dev, "HP jack creation failed %d\n", ret);
		return ret;
	}

	snd_jack_set_key(pco_jack.jack, SND_JACK_BTN_0, KEY_PLAYPAUSE);
	snd_jack_set_key(pco_jack.jack, SND_JACK_BTN_1, KEY_VOICECOMMAND);
	snd_jack_set_key(pco_jack.jack, SND_JACK_BTN_2, KEY_VOLUMEUP);
	snd_jack_set_key(pco_jack.jack, SND_JACK_BTN_3, KEY_VOLUMEDOWN);

	ret = snd_soc_component_set_jack(component, &pco_jack, NULL);
	if (ret) {
		dev_err(rtd->dev, "Headset Jack call-back failed: %d\n", ret);
		return ret;
	}

	snd_soc_dapm_add_routes(&rtd->card->dapm, rt5682_map,
					ARRAY_SIZE(rt5682_map));
	return ret;
}

static const unsigned int channels[] = {
	DUAL_CHANNEL,
};

static const unsigned int rates[] = {
	48000,
};

static const struct snd_pcm_hw_constraint_list constraints_rates = {
	.count = ARRAY_SIZE(rates),
	.list  = rates,
	.mask = 0,
};

static const struct snd_pcm_hw_constraint_list constraints_channels = {
	.count = ARRAY_SIZE(channels),
	.list = channels,
	.mask = 0,
};

static int rn_rt5682_clk_enable(struct snd_pcm_substream *substream)
{
	int ret = 0;
	struct snd_soc_pcm_runtime *rtd = asoc_substream_to_rtd(substream);

	/* RT5682 will support only 48K output with 48M mclk */
	clk_set_rate(rt5682_dai_wclk, 48000);
	clk_set_rate(rt5682_dai_bclk, 48000 * 64);
	ret = clk_prepare_enable(rt5682_dai_wclk);
	if (ret < 0) {
		dev_err(rtd->dev, "can't enable wclk %d\n", ret);
		return ret;
	}

	return ret;
}

static int acp3x_asoc_rn_5682_startup(struct snd_pcm_substream *substream)
{
	struct snd_pcm_runtime *runtime = substream->runtime;
	struct snd_soc_pcm_runtime *rtd = asoc_substream_to_rtd(substream);
	struct snd_soc_dai *codec_dai = asoc_rtd_to_codec(rtd, 0);
	unsigned int ret = 0;

	/* set rt5682 dai fmt */
	ret =  snd_soc_dai_set_fmt(codec_dai, SND_SOC_DAIFMT_I2S
			  | SND_SOC_DAIFMT_NB_NF
			  | SND_SOC_DAIFMT_CBM_CFM);
	if (ret < 0) {
		dev_err(rtd->card->dev, "Failed to set rt5682 dai fmt: %d\n", ret);
		return ret;
	}

	runtime->hw.channels_max = DUAL_CHANNEL;
	snd_pcm_hw_constraint_list(runtime, 0, SNDRV_PCM_HW_PARAM_CHANNELS,
				      &constraints_channels);
	snd_pcm_hw_constraint_list(runtime, 0, SNDRV_PCM_HW_PARAM_RATE,
				      &constraints_rates);
	return rn_rt5682_clk_enable(substream);
}

static void rn_rt5682_clk_disable(void)
{
	clk_disable_unprepare(rt5682_dai_wclk);
}

static void rn_asoc_rt5682_shutdown(struct snd_pcm_substream *substream)
{
	rn_rt5682_clk_disable();
}

static const struct snd_soc_ops acp3x_asoc_rn_5682_ops = {
	.startup = acp3x_asoc_rn_5682_startup,
	.shutdown = rn_asoc_rt5682_shutdown,
};

static int acp3x_rt1019_init_lr(struct snd_soc_pcm_runtime *rtd)
{
	return snd_soc_dapm_add_routes(&rtd->card->dapm, rt1019_map_lr,
					ARRAY_SIZE(rt1019_map_lr));
}

static int acp3x_rn_1019_hw_params(struct snd_pcm_substream *substream,
					struct snd_pcm_hw_params *params)
{
	struct snd_soc_pcm_runtime *rtd = substream->private_data;
	struct snd_soc_dai *codec_dai;
	int srate, i, ret;

	ret = 0;
	srate = params_rate(params);

	for_each_rtd_codec_dais(rtd, i, codec_dai) {
		if (strcmp(codec_dai->name, "rt1019-aif"))
			continue;

		ret = snd_soc_dai_set_pll(codec_dai, 0, RT1019_PLL_S_BCLK,
					  64 * srate, 256 * srate);
		if (ret < 0)
			return ret;

		ret = snd_soc_dai_set_sysclk(codec_dai, RT1019_SCLK_S_PLL,
					     256 * srate, SND_SOC_CLOCK_IN);
		if (ret < 0)
			return ret;
	}
	return ret;
}

static int acp3x_rn_rt1019_startup(struct snd_pcm_substream *substream)
{
	struct snd_pcm_runtime *runtime = substream->runtime;

	runtime->hw.channels_max = DUAL_CHANNEL;
	snd_pcm_hw_constraint_list(runtime, 0, SNDRV_PCM_HW_PARAM_CHANNELS,
				      &constraints_channels);
	snd_pcm_hw_constraint_list(runtime, 0, SNDRV_PCM_HW_PARAM_RATE,
				      &constraints_rates);
	return rn_rt5682_clk_enable(substream);
}

static const struct snd_soc_ops acp3x_rn_rt1019_play_ops = {
	.startup = acp3x_rn_rt1019_startup,
	.shutdown = rn_asoc_rt5682_shutdown,
	.hw_params = acp3x_rn_1019_hw_params,
};


static const struct snd_kcontrol_new asoc_controls[] = {
	SOC_DAPM_PIN_SWITCH("Headphone Jack"),
	SOC_DAPM_PIN_SWITCH("Headset Mic"),
	SOC_DAPM_PIN_SWITCH("Spk"),
	SOC_DAPM_PIN_SWITCH("Left Spk"),
	SOC_DAPM_PIN_SWITCH("Right Spk"),

};

static const struct snd_soc_dapm_widget asoc_widgets[] = {
	SND_SOC_DAPM_HP("Headphone Jack", NULL),
	SND_SOC_DAPM_MIC("Headset Mic", NULL),
	SND_SOC_DAPM_SPK("Spk", NULL),
	SND_SOC_DAPM_SPK("Left Spk", NULL),
	SND_SOC_DAPM_SPK("Right Spk", NULL),
};


static struct snd_soc_dai_link_component platform_component[] = {
	{
		 .name = "acp_asoc_renoir.0",
	}
};

static struct snd_soc_dai_link_component sof_component[] = {
	{
		 .name = "0000:03:00.5",
	}
};

SND_SOC_DAILINK_DEF(i2s_sp,
	DAILINK_COMP_ARRAY(COMP_CPU("acp-i2s-sp")));
SND_SOC_DAILINK_DEF(sof_sp,
	DAILINK_COMP_ARRAY(COMP_CPU("acp-sof-sp")));
SND_SOC_DAILINK_DEF(sof_dmic,
	DAILINK_COMP_ARRAY(COMP_CPU("acp-sof-dmic")));
SND_SOC_DAILINK_DEF(rt5682,
	DAILINK_COMP_ARRAY(COMP_CODEC("i2c-10EC5682:00", "rt5682-aif1")));

SND_SOC_DAILINK_DEF(rt1019,
	DAILINK_COMP_ARRAY(COMP_CODEC("i2c-10EC1019:00", "rt1019-aif"),
			  COMP_CODEC("i2c-10EC1019:01", "rt1019-aif")));

SND_SOC_DAILINK_DEF(dmic_codec,
		DAILINK_COMP_ARRAY(COMP_CODEC("dmic-codec", "dmic-hifi")));

void compute_num_links(int flags)
{
	if (flags == FLAG_AMD_SOF_ONLY_DMIC) {
		sof_links = 1;
		acp_links = 2;
	} else if (flags == FLAG_AMD_SOF) {
		sof_links = 3;
		acp_links = 0;
	} else {
		sof_links = 0;
		acp_links = 2;
	}
}

static int acp_dai_links_create(struct snd_soc_card *card, unsigned int flags)
{
	struct snd_soc_dai_link *links;
	struct device *dev = card->dev;
	int i = 0;

	links = devm_kzalloc(dev, sizeof(struct snd_soc_dai_link) * acp_links, GFP_KERNEL);

	if (flags == FLAG_AMD_SOF_ONLY_DMIC) {
		links[i].name = "acp-headset-codec";
		links[i].id = HEADSET_BE_ID;
		links[i].codecs = rt5682;
		links[i].num_codecs = ARRAY_SIZE(rt5682);
		links[i].cpus = i2s_sp;
		links[i].num_cpus = ARRAY_SIZE(i2s_sp);
		links[i].platforms = platform_component;
		links[i].num_platforms = ARRAY_SIZE(platform_component);
		links[i].ops = &acp3x_asoc_rn_5682_ops;
		links[i].init = acp3x_asoc_rn_5682_init;
		links[i].dpcm_playback = 1;
		links[i].dpcm_capture = 1;

		i++;

		/* Initialize Amp codec dai link if defined */
		links[i].name = "acp-amp-codec";
		links[i].id = AMP_BE_ID;
		links[i].codecs = rt1019;
		links[i].num_codecs = ARRAY_SIZE(rt1019);
		links[i].cpus = i2s_sp;
		links[i].num_cpus = ARRAY_SIZE(i2s_sp);
		links[i].platforms = platform_component;
		links[i].num_platforms = ARRAY_SIZE(platform_component);
		links[i].ops = &acp3x_rn_rt1019_play_ops;
		links[i].init = acp3x_rt1019_init_lr;
		links[i].dpcm_playback = 1;
		card->codec_conf = rt1019_conf;
		card->num_configs = ARRAY_SIZE(rt1019_conf);
	}

	card->dai_link = links;
	card->num_links = acp_links;

	return 0;
}


static int acp_sof_dai_links_create(struct snd_soc_card *card,
				    unsigned int flags)
{
	struct snd_soc_dai_link *links;
	struct device *dev = card->dev;
	int i = 0;

	links = devm_kzalloc(dev, sizeof(struct snd_soc_dai_link) *
				sof_links, GFP_KERNEL);

	if (flags == FLAG_AMD_SOF) {
		links[i].name = "acp-headset-codec";
		links[i].id = HEADSET_BE_ID;
		links[i].codecs = rt5682;
		links[i].num_codecs = ARRAY_SIZE(rt5682);
		links[i].cpus = sof_sp;
		links[i].num_cpus = ARRAY_SIZE(sof_sp);
		links[i].platforms = platform_component;
		links[i].num_platforms = ARRAY_SIZE(platform_component);
		links[i].ops = &acp3x_asoc_rn_5682_ops;
		links[i].init = acp3x_asoc_rn_5682_init;
		links[i].dpcm_playback = 1;
		links[i].dpcm_capture = 1;
		links[i].nonatomic = true;
		links[i].no_pcm = 1;
		links[i].platforms = sof_component;
		links[i].num_platforms = ARRAY_SIZE(sof_component);

		i++;

		/* Initialize Amp codec dai link if defined */
		links[i].name = "acp-amp-codec";
		links[i].id = AMP_BE_ID;
		links[i].codecs = rt1019;
		links[i].num_codecs = ARRAY_SIZE(rt1019);
		links[i].cpus = sof_sp;
		links[i].num_cpus = ARRAY_SIZE(sof_sp);
		links[i].platforms = platform_component;
		links[i].num_platforms = ARRAY_SIZE(platform_component);
		links[i].ops = &acp3x_rn_rt1019_play_ops;
		links[i].init = acp3x_rt1019_init_lr;
		links[i].dpcm_playback = 1;
		links[i].nonatomic = true;
		links[i].no_pcm = 1;
		links[i].platforms = sof_component;
		links[i].num_platforms = ARRAY_SIZE(sof_component);
		i++;
		card->codec_conf = rt1019_conf;
		card->num_configs = ARRAY_SIZE(rt1019_conf);
	}

	/* Initialize Headset codec dai link if defined */
	if (flags == FLAG_AMD_SOF || flags == FLAG_AMD_SOF_ONLY_DMIC) {
		links[i].name = "acp-dmic-codec";
		links[i].id = DMIC_BE_ID;
		links[i].codecs = dmic_codec;
		links[i].num_codecs = ARRAY_SIZE(dmic_codec);
		links[i].cpus = sof_dmic;
		links[i].num_cpus = ARRAY_SIZE(sof_dmic);
		links[i].platforms = platform_component;
		links[i].num_platforms = ARRAY_SIZE(platform_component);
		links[i].dpcm_capture = 1;
		links[i].nonatomic = true;
		links[i].no_pcm = 1;
		links[i].platforms = sof_component;
		links[i].num_platforms = ARRAY_SIZE(sof_component);
		i++;
	}

	card->dai_link = links;
	card->num_links = sof_links;

	return 0;
}

static int renoir_asoc_probe(struct platform_device *pdev)
{
	int ret;
	unsigned int card_quirk = 0;
	struct snd_soc_card *card = NULL;
	struct snd_soc_acpi_mach *mach;
	struct device *dev = &pdev->dev;
	unsigned int mach_flag;
	unsigned int *pdata = NULL;

	mach = pdev->dev.platform_data;
	if (!mach)
		dev_err(dev, "No machine data\n");

	if (pdev->id_entry && pdev->id_entry->driver_data)
		card_quirk = pdev->id_entry->driver_data;
	else
		return -EINVAL;

	pdata = (unsigned int *)mach->pdata;
	mach_flag = *pdata;

	card = devm_kzalloc(dev, sizeof(*card), GFP_KERNEL);
	if (!card)
		return -ENOMEM;

	card->name = pdev->id_entry->name;
	card->dapm_widgets = asoc_widgets;
	card->num_dapm_widgets = ARRAY_SIZE(asoc_widgets);
	card->controls = asoc_controls;
	card->num_controls = ARRAY_SIZE(asoc_controls);
	card->dev = dev;
	card->owner = THIS_MODULE;

	compute_num_links(mach_flag);
	if (card_quirk == SOF_DSP)
		acp_sof_dai_links_create(card, mach_flag);
	if (card_quirk == NO_DSP)
		acp_dai_links_create(card, mach_flag);

	ret = devm_snd_soc_register_card(&pdev->dev, card);
	if (ret) {
		dev_err(&pdev->dev,
				"devm_snd_soc_register_card(%s) failed: %d\n",
				card->name, ret);
		return ret;
	}

	return 0;
}

static const struct platform_device_id board_ids[] = {
	{
		.name = "renoir-dsp",
		.driver_data = (unsigned long)SOF_DSP,
	},
	{
		 .name = "renoir-acp",
		.driver_data = (unsigned long)NO_DSP,
	},
	{ }
};
static struct platform_driver renoir_asoc_audio = {
	.driver = {
		.name = "renoir",
	},
	.probe = renoir_asoc_probe,
	.id_table = board_ids,
};

module_platform_driver(renoir_asoc_audio);

MODULE_DESCRIPTION("Renoir chrome audio support");
MODULE_ALIAS("platform:renoir-dsp");
MODULE_ALIAS("platform:renoir-acp");
MODULE_LICENSE("GPL v2");

