// SPDX-License-Identifier: GPL-2.0-only
/*
 * soc-apci-intel-match-common.c - helper functions for ACPI enumeration.
 *
 * Copyright (c) 2022, Intel Corporation.
 */

#include <sound/soc-acpi.h>
#include <sound/soc-acpi-intel-match.h>

#define MAX_TPLG_NAME_LEN	64

struct acpi_codec_list {
	const char *acpi_hid;
	const char *tplg_name;
};

static const struct acpi_codec_list codec_list[] = {
	{
		.acpi_hid = "10EC5682",
		.tplg_name = "rt5682",
	},
	{
		.acpi_hid = "RTL5682",
		.tplg_name = "rt5682",
	},
	{
		.acpi_hid = "10134242",
		.tplg_name = "cs42l42",
	},
	{
		.acpi_hid = "10508825",
		.tplg_name = "nau8825",
	},
};

static const struct acpi_codec_list amp_list[] = {
	{
		.acpi_hid = "RTL1015",
		.tplg_name = "rt1015",
	},
	{
		.acpi_hid = "RTL1019",
		.tplg_name = "rt1019",
	},
	{
		.acpi_hid = "MX98357A",
		.tplg_name = "max98357a",
	},
	{
		.acpi_hid = "MX98360A",
		.tplg_name = "max98360a",
	},
	{
		.acpi_hid = "MX98373",
		.tplg_name = "max98373",
	},
	{
		.acpi_hid = "MX98390",
		.tplg_name = "max98390",
	},
	{
		.acpi_hid = "CSC3541",
		.tplg_name = "cs35l41",
	},
};

static int find_codec_device_and_properties(const struct acpi_codec_list *list,
					    int list_len,
					    int *ssp_port)
{
	struct acpi_device *adev;
	struct device *dev;
	int i, ret;

	for (i = 0; i < list_len; i++) {
		adev = acpi_dev_get_first_match_dev(list[i].acpi_hid, NULL, -1);
		if (!adev)
			continue;

		dev = get_device(acpi_get_first_physical_node(adev));

		ret = device_property_read_u32(dev, "intel,ssp-port", ssp_port);
		if (ret)
			*ssp_port = -ENODATA;

		put_device(dev);
		acpi_dev_put(adev);
		return i;
	}

	return -EINVAL;
}

struct snd_soc_acpi_mach *snd_soc_acpi_intel_codec_list(void *arg)
{
	struct snd_soc_acpi_mach *mach;
	int idx_codec, idx_amp, ssp_codec, ssp_amp, len;
	char tplg_filename[MAX_TPLG_NAME_LEN];

	mach = snd_soc_acpi_codec_list(arg);

	if (!arg)
		return mach;

	idx_codec = find_codec_device_and_properties(codec_list, ARRAY_SIZE(codec_list), &ssp_codec);
	idx_amp = find_codec_device_and_properties(amp_list, ARRAY_SIZE(amp_list), &ssp_amp);

	pr_info("ssp_codec=%d, ssp_amp=%d", ssp_codec, ssp_amp);
	ssp_codec = ssp_amp = -ENODATA;

	mach->mach_params.ssp_codec = (idx_codec >= 0) ? ssp_codec : -ENODATA;
	mach->mach_params.ssp_amp = (idx_amp >= 0) ? ssp_amp : -ENODATA;
	mach->mach_params.ssp_valid = true;

	if (!strstr(mach->sof_tplg_filename, "tplg")) {
		len = sprintf(tplg_filename, "%s", mach->sof_tplg_filename);

		if (idx_amp >= 0)
			len += sprintf(tplg_filename + len, "-%s", amp_list[idx_amp].tplg_name);
		if (ssp_amp >= 0)
			len += sprintf(tplg_filename + len, "-ssp%d", ssp_amp);
		if (idx_codec >= 0)
			len += sprintf(tplg_filename + len, "-%s", codec_list[idx_codec].tplg_name);
		if (ssp_codec >= 0)
			len += sprintf(tplg_filename + len, "-ssp%d", ssp_codec);

		strcat(tplg_filename, ".tplg");

		mach->sof_tplg_filename = kstrdup(tplg_filename, GFP_KERNEL);

		pr_info("tplg_filename=%s", tplg_filename);
	}

	return mach;
}
EXPORT_SYMBOL_GPL(snd_soc_acpi_intel_codec_list);
