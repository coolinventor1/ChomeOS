// SPDX-License-Identifier: GPL-2.0-only
//
// Copyright(c) 2023 Intel Corporation. All rights reserved.

#include <sound/soc-acpi.h>
#include "sof_cirrus_common.h"
#include "sof_maxim_common.h"
#include "sof_realtek_common.h"
#include "sof_ssp_common.h"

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

MODULE_DESCRIPTION("ASoC Intel SOF Common helpers");
MODULE_LICENSE("GPL");
