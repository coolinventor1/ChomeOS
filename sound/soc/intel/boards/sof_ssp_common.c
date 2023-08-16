// SPDX-License-Identifier: GPL-2.0-only
//
// Copyright(c) 2023 Intel Corporation. All rights reserved.

#include <sound/jack.h>
#include <sound/soc.h>
#include <sound/soc-acpi.h>
#include "../../codecs/hdac_hdmi.h"
#include "hda_dsp_common.h"
#include "sof_cirrus_common.h"
#include "sof_maxim_common.h"
#include "sof_realtek_common.h"
#include "sof_ssp_common.h"

/*
 * Codec probe
 */
struct codec_map {
	const char *acpi_hid;
	enum sof_ssp_codec codec_type;
};

static const struct codec_map codecs[] = {
	/* Realtek */
	{
		.acpi_hid = RT5650_ACPI_HID,
		.codec_type = CODEC_RT5650,
	},
	{
		.acpi_hid = RT5682_ACPI_HID,
		.codec_type = CODEC_RT5682,
	},
	{
		.acpi_hid = RT5682S_ACPI_HID,
		.codec_type = CODEC_RT5682S,
	},
};

static const struct codec_map amps[] = {
	/* Cirrus Logic */
	{
		.acpi_hid = CS35L41_ACPI_HID,
		.codec_type = CODEC_CS35L41,
	},

	/* Maxim */
	{
		.acpi_hid = MAX_98357A_ACPI_HID,
		.codec_type = CODEC_MAX98357A,
	},
	{
		.acpi_hid = MAX_98360A_ACPI_HID,
		.codec_type = CODEC_MAX98360A,
	},
	{
		.acpi_hid = MAX_98373_ACPI_HID,
		.codec_type = CODEC_MAX98373,
	},
	{
		.acpi_hid = MAX_98390_ACPI_HID,
		.codec_type = CODEC_MAX98390,
	},

	/* Realtek */
	{
		.acpi_hid = RT1011_ACPI_HID,
		.codec_type = CODEC_RT1011,
	},
	{
		.acpi_hid = RT1015_ACPI_HID,
		.codec_type = CODEC_RT1015,
	},
	{
		.acpi_hid = RT1015P_ACPI_HID,
		.codec_type = CODEC_RT1015P,
	},
	{
		.acpi_hid = RT1019P_ACPI_HID,
		.codec_type = CODEC_RT1019P,
	},
	{
		.acpi_hid = RT1308_ACPI_HID,
		.codec_type = CODEC_RT1308,
	},
};

enum sof_ssp_codec sof_ssp_codec_probe(struct device *dev)
{
	int i;

	for (i = 0; i < ARRAY_SIZE(codecs); i++) {
		if (!acpi_dev_present(codecs[i].acpi_hid, NULL, -1))
			continue;
		return codecs[i].codec_type;
	}

	return CODEC_NONE;
}
EXPORT_SYMBOL_NS(sof_ssp_codec_probe, SND_SOC_INTEL_SOF_SSP_COMMON);

enum sof_ssp_codec sof_ssp_amp_probe(struct device *dev)
{
	int i;

	for (i = 0; i < ARRAY_SIZE(amps); i++) {
		if (!acpi_dev_present(amps[i].acpi_hid, NULL, -1))
			continue;
		return amps[i].codec_type;
	}

	return CODEC_NONE;
}
EXPORT_SYMBOL_NS(sof_ssp_amp_probe, SND_SOC_INTEL_SOF_SSP_COMMON);

/*
 * HDMI
 */
#define NAME_SIZE 32

struct sof_hdmi_pcm {
	struct list_head head;
	struct snd_soc_dai *codec_dai;
	struct snd_soc_jack hdmi_jack;
	int device;
};

static int sof_hdmi_init(struct snd_soc_pcm_runtime *rtd)
{
	struct sof_ssp_common *ctx = snd_soc_card_get_drvdata(rtd->card);
	struct snd_soc_dai *dai = asoc_rtd_to_codec(rtd, 0);
	struct sof_hdmi_pcm *pcm;

	pcm = devm_kzalloc(rtd->card->dev, sizeof(*pcm), GFP_KERNEL);
	if (!pcm)
		return -ENOMEM;

	/* dai_link id is 1:1 mapped to the PCM device */
	pcm->device = rtd->dai_link->id;
	pcm->codec_dai = dai;

	list_add_tail(&pcm->head, &ctx->hdmi_pcm_list);

	return 0;
}

int sof_ssp_late_probe(struct snd_soc_card *card)
{
	struct sof_ssp_common *common = snd_soc_card_get_drvdata(card);
	struct snd_soc_component *component = NULL;
	char jack_name[NAME_SIZE];
	struct sof_hdmi_pcm *pcm;
	int ret;

	/* HDMI is not supported by SOF on Baytrail/CherryTrail */
	if (common->is_legacy_cpu || !common->idisp_codec)
		return 0;

	if (list_empty(&common->hdmi_pcm_list))
		return -EINVAL;

	if (common->common_hdmi_codec_drv) {
		pcm = list_first_entry(&common->hdmi_pcm_list, struct sof_hdmi_pcm,
				       head);
		component = pcm->codec_dai->component;
		return hda_dsp_hdmi_build_controls(card, component);
	}

	list_for_each_entry(pcm, &common->hdmi_pcm_list, head) {
		component = pcm->codec_dai->component;
		snprintf(jack_name, sizeof(jack_name),
			 "HDMI/DP, pcm=%d Jack", pcm->device);

		ret = snd_soc_card_jack_new(card, jack_name,
					    SND_JACK_AVOUT, &pcm->hdmi_jack);
		if (ret)
			return ret;

		ret = hdac_hdmi_jack_init(pcm->codec_dai, pcm->device,
					  &pcm->hdmi_jack);
		if (ret < 0)
			return ret;
	}

	return hdac_hdmi_jack_port_init(component, &card->dapm);
}
EXPORT_SYMBOL_NS(sof_ssp_late_probe, SND_SOC_INTEL_SOF_SSP_COMMON);

/*
 * DMIC
 */
static const struct snd_soc_dapm_widget dmic_widgets[] = {
	SND_SOC_DAPM_MIC("SoC DMIC", NULL),
};

static const struct snd_soc_dapm_route dmic_map[] = {
	/* digital mics */
	{"DMic", NULL, "SoC DMIC"},
};

static int dmic_init(struct snd_soc_pcm_runtime *rtd)
{
	struct snd_soc_card *card = rtd->card;
	int ret;

	ret = snd_soc_dapm_new_controls(&card->dapm, dmic_widgets,
					ARRAY_SIZE(dmic_widgets));
	if (ret) {
		dev_err(rtd->dev, "DMic widget addition failed: %d\n", ret);
		/* Don't need to add routes if widget addition failed */
		return ret;
	}

	ret = snd_soc_dapm_add_routes(&card->dapm, dmic_map,
				      ARRAY_SIZE(dmic_map));

	if (ret)
		dev_err(rtd->dev, "DMic map addition failed: %d\n", ret);

	return ret;
}

static struct snd_soc_dai_link_component dmic_component[] = {
	{
		.name = "dmic-codec",
		.dai_name = "dmic-hifi",
	}
};

static struct snd_soc_dai_link_component dummy_component[] = {
	{
		.name = "snd-soc-dummy",
		.dai_name = "snd-soc-dummy-dai",
	}
};

static struct snd_soc_dai_link_component platform_component[] = {
	{
		/* name might be overridden during probe */
		.name = "0000:00:1f.3"
	}
};

int sof_ssp_create_dai_links(struct device *dev, struct sof_ssp_dai_links_init *init)
{
	struct snd_soc_dai_link_component *idisp_components;
	struct snd_soc_dai_link_component *cpus;
	struct snd_soc_dai_link *links;
	int i, id = 0;

	links = devm_kcalloc(dev, init->num_links, sizeof(struct snd_soc_dai_link),
			     GFP_KERNEL);
	cpus = devm_kcalloc(dev, init->num_links, sizeof(struct snd_soc_dai_link_component),
			    GFP_KERNEL);
	if (!links || !cpus)
		return NULL;

	/* codec SSP */
	links[id].name = devm_kasprintf(dev, GFP_KERNEL,
					"SSP%d-Codec", init->ssp_codec);
	if (!links[id].name)
		return NULL;

	links[id].id = id;
	links[id].platforms = platform_component;
	links[id].num_platforms = ARRAY_SIZE(platform_component);
	links[id].dpcm_playback = 1;
	links[id].dpcm_capture = 1;
	links[id].no_pcm = 1;
	links[id].cpus = &cpus[id];
	links[id].num_cpus = 1;
	if (init->is_legacy_cpu) {
		links[id].cpus->dai_name = devm_kasprintf(dev, GFP_KERNEL,
							  "ssp%d-port",
							  init->ssp_codec);
		if (!links[id].cpus->dai_name)
			return NULL;
	} else {
		/*
		 * Currently, On SKL+ platforms MCLK will be turned off in sof
		 * runtime suspended, and it will go into runtime suspended
		 * right after playback is stop. However, rt5682 will output
		 * static noise if sysclk turns off during playback. Set
		 * ignore_pmdown_time to power down rt5682 immediately and
		 * avoid the noise.
		 * It can be removed once we can control MCLK by driver.
		 */
		links[id].ignore_pmdown_time = 1;
		links[id].cpus->dai_name = devm_kasprintf(dev, GFP_KERNEL,
							  "SSP%d Pin",
							  init->ssp_codec);
		if (!links[id].cpus->dai_name)
			return NULL;
	}
	init->codec_idx = id;
	id++;

	/* dmic */
	if (init->dmic_be_num > 0) {
		/* at least we have dmic01 */
		links[id].name = "dmic01";
		links[id].cpus = &cpus[id];
		links[id].cpus->dai_name = "DMIC01 Pin";
		links[id].init = dmic_init;
		if (init->dmic_be_num > 1) {
			/* set up 2 BE links at most */
			links[id + 1].name = "dmic16k";
			links[id + 1].cpus = &cpus[id + 1];
			links[id + 1].cpus->dai_name = "DMIC16k Pin";
			init->dmic_be_num = 2;
		}
	}

	for (i = 0; i < init->dmic_be_num; i++) {
		links[id].id = id;
		links[id].num_cpus = 1;
		links[id].codecs = dmic_component;
		links[id].num_codecs = ARRAY_SIZE(dmic_component);
		links[id].platforms = platform_component;
		links[id].num_platforms = ARRAY_SIZE(platform_component);
		links[id].ignore_suspend = 1;
		links[id].dpcm_capture = 1;
		links[id].no_pcm = 1;
		id++;
	}

	/* HDMI */
	if (init->hdmi_num > 0) {
		idisp_components = devm_kcalloc(dev,
				   init->hdmi_num,
				   sizeof(struct snd_soc_dai_link_component),
				   GFP_KERNEL);
		if (!idisp_components)
			return NULL;
	}
	for (i = 1; i <= init->hdmi_num; i++) {
		links[id].name = devm_kasprintf(dev, GFP_KERNEL,
						"iDisp%d", i);
		if (!links[id].name)
			return NULL;

		links[id].id = id;
		links[id].cpus = &cpus[id];
		links[id].num_cpus = 1;
		links[id].cpus->dai_name = devm_kasprintf(dev, GFP_KERNEL,
							  "iDisp%d Pin", i);
		if (!links[id].cpus->dai_name)
			return NULL;

		if (init->idisp_codec) {
			idisp_components[i - 1].name = "ehdaudio0D2";
			idisp_components[i - 1].dai_name = devm_kasprintf(dev,
									  GFP_KERNEL,
									  "intel-hdmi-hifi%d",
									  i);
			if (!idisp_components[i - 1].dai_name)
				return NULL;
		} else {
			idisp_components[i - 1].name = "snd-soc-dummy";
			idisp_components[i - 1].dai_name = "snd-soc-dummy-dai";
		}

		links[id].codecs = &idisp_components[i - 1];
		links[id].num_codecs = 1;
		links[id].platforms = platform_component;
		links[id].num_platforms = ARRAY_SIZE(platform_component);
		links[id].init = sof_hdmi_init;
		links[id].dpcm_playback = 1;
		links[id].no_pcm = 1;
		id++;
	}

	/* speaker amp */
	if (init->amp_type != CODEC_NONE) {
		links[id].name = devm_kasprintf(dev, GFP_KERNEL,
						"SSP%d-Codec", init->ssp_amp);
		if (!links[id].name)
			return NULL;

		links[id].id = id;

		switch (init->amp_type) {
		case CODEC_CS35L41:
			break;
		case CODEC_MAX98357A:
			max_98357a_dai_link(&links[id]);
			break;
		case CODEC_MAX98360A:
			max_98360a_dai_link(&links[id]);
			break;
		case CODEC_MAX98373:
			links[id].codecs = max_98373_components;
			links[id].num_codecs = ARRAY_SIZE(max_98373_components);
			links[id].init = max_98373_spk_codec_init;
			links[id].ops = &max_98373_ops;
			break;
		case CODEC_MAX98390:
			max_98390_dai_link(dev, &links[id]);
			break;
		case CODEC_RT1011:
			sof_rt1011_dai_link(&links[id]);
			break;
		case CODEC_RT1015:
			sof_rt1015_dai_link(&links[id]);
			break;
		case CODEC_RT1015P:
			sof_rt1015p_dai_link(&links[id]);
			break;
		case CODEC_RT1019P:
			sof_rt1019p_dai_link(&links[id]);
			break;
		case CODEC_RT1308:
			break;
		default:
			dev_err(dev, "invalid amp type %d\n", init->amp_type);
			return NULL;
		}

		links[id].platforms = platform_component;
		links[id].num_platforms = ARRAY_SIZE(platform_component);
		links[id].dpcm_playback = 1;
		/* feedback stream or firmware-generated echo reference */
		links[id].dpcm_capture = 1;

		links[id].no_pcm = 1;
		links[id].cpus = &cpus[id];
		links[id].num_cpus = 1;
		if (init->is_legacy_cpu) {
			links[id].cpus->dai_name = devm_kasprintf(dev, GFP_KERNEL,
								  "ssp%d-port",
								  init->ssp_amp);
			if (!links[id].cpus->dai_name)
				return NULL;

		} else {
			links[id].cpus->dai_name = devm_kasprintf(dev, GFP_KERNEL,
								  "SSP%d Pin",
								  init->ssp_amp);
			if (!links[id].cpus->dai_name)
				return NULL;
		}
		init->codec_idx = id;
		id++;
	}

	/* BT audio offload */
	if (init->bt_offload_present) {
		links[id].id = id;
		links[id].cpus = &cpus[id];
		links[id].cpus->dai_name = devm_kasprintf(dev, GFP_KERNEL,
							  "SSP%d Pin", init->ssp_bt);
		if (!links[id].cpus->dai_name)
			return NULL;
		links[id].name = devm_kasprintf(dev, GFP_KERNEL, "SSP%d-BT", init->ssp_bt);
		if (!links[id].name)
			return NULL;
		links[id].codecs = dummy_component;
		links[id].num_codecs = ARRAY_SIZE(dummy_component);
		links[id].platforms = platform_component;
		links[id].num_platforms = ARRAY_SIZE(platform_component);
		links[id].dpcm_playback = 1;
		links[id].dpcm_capture = 1;
		links[id].no_pcm = 1;
		links[id].num_cpus = 1;
	}

	return links;
}
EXPORT_SYMBOL_NS(sof_ssp_create_dai_links, SND_SOC_INTEL_SOF_SSP_COMMON);

int sof_ssp_set_codec_conf(struct device *dev, struct snd_soc_card *card,
			   enum sof_ssp_codec amp_type)
{
	switch (amp_type) {
	case CODEC_CS35L41:
		break;
	case CODEC_MAX98357A:
		break;
	case CODEC_MAX98360A:
		break;
	case CODEC_MAX98373:
		max_98373_set_codec_conf(card);
		break;
	case CODEC_MAX98390:
		max_98390_set_codec_conf(dev, card);
		break;
	case CODEC_RT1011:
		sof_rt1011_codec_conf(card);
		break;
	case CODEC_RT1015:
		sof_rt1015_codec_conf(card);
		break;
	case CODEC_RT1015P:
		sof_rt1015p_codec_conf(card);
		break;
	case CODEC_RT1019P:
		break;
	case CODEC_RT1308:
		break;
	case CODEC_RT5650:
		break;
	default:
		dev_err(dev, "invalid amp type %d\n", amp_type);
		return -EINVAL;
	}

	return 0;
}
EXPORT_SYMBOL_NS(sof_ssp_set_codec_conf, SND_SOC_INTEL_SOF_SSP_COMMON);

MODULE_DESCRIPTION("ASoC Intel SOF Common helpers");
MODULE_LICENSE("GPL");

MODULE_IMPORT_NS(SND_SOC_INTEL_HDA_DSP_COMMON);
MODULE_IMPORT_NS(SND_SOC_INTEL_SOF_MAXIM_COMMON);
MODULE_IMPORT_NS(SND_SOC_INTEL_SOF_REALTEK_COMMON);
