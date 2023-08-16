/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright(c) 2023 Intel Corporation.
 */

#ifndef __SOF_SSP_COMMON_H
#define __SOF_SSP_COMMON_H

#define RT5650_ACPI_HID		"10EC5650"
#define RT5682_ACPI_HID		"10EC5682"
#define RT5682S_ACPI_HID	"RTL5682"

enum sof_ssp_codec {
	CODEC_NONE = 0,

	/* headset codec */
	CODEC_RT5650,
	CODEC_RT5682,
	CODEC_RT5682S,

	/* speaker amplifier */
	CODEC_CS35L41,
	CODEC_MAX98357A,
	CODEC_MAX98360A,
	CODEC_MAX98373,
	CODEC_MAX98390,
	CODEC_RT1011,
	CODEC_RT1015,
	CODEC_RT1015P,
	CODEC_RT1019P,
	CODEC_RT1308
};

struct sof_ssp_dai_links_init {
	int num_links;
	int dmic_be_num;
	int hdmi_num;

	enum sof_ssp_codec codec_type;
	enum sof_ssp_codec amp_type;

	int ssp_codec;
	int ssp_amp;
	int ssp_bt;

	int codec_idx;
	int amp_idx;

	u32 is_legacy_cpu:1;
	u32 idisp_codec:1;
	u32 bt_offload_present:1;
};

struct sof_ssp_common {
	struct list_head hdmi_pcm_list;
	void *private_data;

	u32 common_hdmi_codec_drv:1;
	u32 idisp_codec:1;
	u32 is_legacy_cpu:1;
};

enum sof_ssp_codec sof_ssp_codec_probe(struct device *dev);
enum sof_ssp_codec sof_ssp_amp_probe(struct device *dev);

int sof_ssp_create_dai_links(struct device *dev, struct sof_ssp_dai_links_init *init);
int sof_ssp_set_codec_conf(struct device *dev, struct snd_soc_card *card,
			   enum sof_ssp_codec amp_type);

int sof_ssp_late_probe(struct snd_soc_card *card);

#endif /* __SOF_SSP_COMMON_H */
