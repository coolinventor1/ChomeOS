/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright(c) 2020 Intel Corporation.
 */

/*
 * This file defines data structures used in Machine Driver for Intel
 * platforms with Maxim Codecs.
 */
#ifndef __SOF_MAXIM_COMMON_H
#define __SOF_MAXIM_COMMON_H

#include <sound/soc.h>
#include "sof_ssp_common.h"

/*
 * Maxim MAX98373
 */
#define MAX_98373_CODEC_DAI	"max98373-aif1"
#define MAX_98373_DEV0_NAME	"i2c-" MAX_98373_ACPI_HID ":00"
#define MAX_98373_DEV1_NAME	"i2c-" MAX_98373_ACPI_HID ":01"

extern struct snd_soc_dai_link_component max_98373_components[2];
extern struct snd_soc_ops max_98373_ops;
extern const struct snd_soc_dapm_route max_98373_dapm_routes[];

int max_98373_spk_codec_init(struct snd_soc_pcm_runtime *rtd);
void max_98373_set_codec_conf(struct snd_soc_card *card);
int max_98373_trigger(struct snd_pcm_substream *substream, int cmd);

/*
 * Maxim MAX98390
 */
<<<<<<< HEAD   (8dad5a Reland "UPSTREAM: drm/i915/dsi: fix MIPI_BKLT_EN_1 native GP)
#define MAX_98390_CODEC_DAI     "max98390-aif1"
#define MAX_98390_DEV0_NAME     "i2c-MX98390:00"
#define MAX_98390_DEV1_NAME     "i2c-MX98390:01"
#define MAX_98390_DEV2_NAME     "i2c-MX98390:02"
#define MAX_98390_DEV3_NAME     "i2c-MX98390:03"
=======
#define MAX_98390_CODEC_DAI	"max98390-aif1"
#define MAX_98390_DEV0_NAME	"i2c-" MAX_98390_ACPI_HID ":00"
#define MAX_98390_DEV1_NAME	"i2c-" MAX_98390_ACPI_HID ":01"
#define MAX_98390_DEV2_NAME	"i2c-" MAX_98390_ACPI_HID ":02"
#define MAX_98390_DEV3_NAME	"i2c-" MAX_98390_ACPI_HID ":03"
>>>>>>> CHANGE (07339e FROMGIT: ASoC: Intel: use ACPI HID definition in ssp-common)

extern struct snd_soc_dai_link_component max_98390_components[2];
extern struct snd_soc_dai_link_component max_98390_4spk_components[4];
extern const struct snd_soc_ops max_98390_ops;

void max_98390_set_codec_conf(struct snd_soc_card *card, int ch);
int max_98390_spk_codec_init(struct snd_soc_pcm_runtime *rtd);

/*
 * Maxim MAX98357A/MAX98360A
 */
#define MAX_98357A_CODEC_DAI	"HiFi"
#define MAX_98357A_DEV0_NAME	MAX_98357A_ACPI_HID ":00"
#define MAX_98360A_DEV0_NAME	MAX_98360A_ACPI_HID ":00"

void max_98357a_dai_link(struct snd_soc_dai_link *link);
void max_98360a_dai_link(struct snd_soc_dai_link *link);

#endif /* __SOF_MAXIM_COMMON_H */
