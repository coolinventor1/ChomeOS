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

enum sof_ssp_codec sof_ssp_codec_probe(struct device *dev);
enum sof_ssp_codec sof_ssp_amp_probe(struct device *dev);

#endif /* __SOF_SSP_COMMON_H */
