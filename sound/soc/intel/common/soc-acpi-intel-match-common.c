// SPDX-License-Identifier: GPL-2.0-only
/*
 * soc-apci-intel-match-common.c - helper functions for ACPI enumeration.
 *
 * Copyright (c) 2023, Intel Corporation.
 */

#include <sound/soc-acpi.h>
#include <sound/soc-acpi-intel-match.h>

struct acpi_codec {
	const char *acpi_hid;
	const char *drv_name;
	const char *tplg_name;
	enum snd_soc_acpi_intel_codec type;
};

static const struct acpi_codec codec_list[] = {
	{
		.acpi_hid = "10EC5682",
		.drv_name = "rt5682",
		.tplg_name = "rt5682",
		.type = RT5682,
	},
	{
		.acpi_hid = "RTL5682",
		.drv_name = "rt5682",
		.tplg_name = "rt5682",
		.type = RT5682S,
	},
	{
		.acpi_hid = "10134242",
		.drv_name = "cs4242",
		.tplg_name = "cs42l42",
		.type = CS42L42,
	},
	{
		.acpi_hid = "10508825",
		.drv_name = "nau8825",
		.tplg_name = "nau8825",
		.type = NAU8825,
	},
};

static const struct acpi_codec amp_list[] = {
	{
		.acpi_hid = "RTL1015",
		.drv_name = "rt1015p",
		.tplg_name = "rt1015",
		.type = RT1015,
	},
	{
		.acpi_hid = "RTL1019",
		.drv_name = "rt1019p",
		.tplg_name = "rt1019",
		.type = RT1019P,
	},
	{
		.acpi_hid = "MX98357A",
		.drv_name = "mx98357",
		.tplg_name = "max98357a",
		.type = MAX98357A,
	},
	{
		.acpi_hid = "MX98360A",
		.drv_name = "mx98360",
		.tplg_name = "max98360a",
		.type = MAX98360A,
	},
	{
		.acpi_hid = "MX98373",
		.drv_name = "mx98373",
		.tplg_name = "max98373",
		.type = MAX98373,
	},
	{
		.acpi_hid = "MX98390",
		.drv_name = "mx98390",
		.tplg_name = "max98390",
		.type = MAX98390,
	},
	{
		.acpi_hid = "CSC3541",
		.drv_name = "cs35l41",
		.tplg_name = "cs35l41",
		.type = CS35L41,
	},
};

static const struct acpi_codec *snd_soc_acpi_find_device(const struct acpi_codec *codec,
							 int codec_len,
							 int *ssp_port)
{
	struct acpi_device *adev;
	struct device *dev;
	int i, ret;

	for (i = 0; i < codec_len; i++) {
		adev = acpi_dev_get_first_match_dev(codec->acpi_hid, NULL, -1);
		if (!adev) {
			codec++;
			continue;
		}

		dev = acpi_get_first_physical_node(adev);

		ret = device_property_read_u32(dev, "intel,ssp-port", ssp_port);
		if (ret)
			*ssp_port = -ENODATA;

		acpi_dev_put(adev);
		return codec;
	}

	return NULL;
}

struct snd_soc_acpi_mach *snd_soc_acpi_intel_codec_search(void *arg)
{
	struct snd_soc_acpi_mach *mach = arg;
	const struct acpi_codec *codec, *amp;
	int codec_ssp, amp_ssp;
	char *platform_name, *drv_name, *tplg_name;

	platform_name = (char *)mach->quirk_data;

	codec = snd_soc_acpi_find_device(codec_list, ARRAY_SIZE(codec_list),
					 &codec_ssp);
	amp = snd_soc_acpi_find_device(amp_list, ARRAY_SIZE(amp_list), &amp_ssp);

	if (codec)
		drv_name = kasprintf(GFP_KERNEL, "%s_acpi_%s", platform_name,
				     codec->drv_name);
	else if (amp)
		drv_name = kasprintf(GFP_KERNEL, "%s_acpi_ssp_amp", platform_name);
	else
		return NULL;

	if (!drv_name)
		return NULL;

	if (codec && amp)
		tplg_name = kasprintf(GFP_KERNEL, "sof-%s-%s-ssp%d-%s-ssp%d.tplg",
				      platform_name, amp->tplg_name, amp_ssp,
				      codec->tplg_name, codec_ssp);
	else if (codec)
		tplg_name = kasprintf(GFP_KERNEL, "sof-%s-%s-ssp%d.tplg",
				      platform_name, codec->tplg_name, codec_ssp);
	else if (amp)
		tplg_name = kasprintf(GFP_KERNEL, "sof-%s-%s-ssp%d.tplg",
				      platform_name, amp->tplg_name, amp_ssp);
	else
		return NULL;

	if (!tplg_name)
		return NULL;

	mach->drv_name = drv_name;
	mach->sof_tplg_filename = tplg_name;
	mach->mach_params.codec_type = codec ? codec->type : NONE;
	mach->mach_params.codec_ssp = codec ? codec_ssp : -ENODATA;
	mach->mach_params.amp_type = amp ? amp->type : NONE;
	mach->mach_params.amp_ssp = amp ? amp_ssp : -ENODATA;

	return mach;
}
EXPORT_SYMBOL_GPL(snd_soc_acpi_intel_codec_search);
