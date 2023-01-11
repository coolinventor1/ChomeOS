/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright(c) 2019 Intel Corporation.
 */

/*
 * This file defines helper functions used by multiple
 * Intel HDA based machine drivers.
 */

#ifndef __HDA_DSP_COMMON_H
#define __HDA_DSP_COMMON_H

#include <sound/hda_codec.h>
#include <sound/hda_i915.h>
#include <sound/soc.h>
#include "../../codecs/hdac_hda.h"

#define IDISP_CODEC_MASK	0x4

struct sof_hdmi_pcm {
	struct list_head head;
	struct snd_soc_dai *codec_dai;
	struct snd_soc_jack hdmi_jack;
	int device;
};

struct sof_card_private {
	struct clk *mclk;
	struct snd_soc_jack headset_jack;
	struct list_head hdmi_pcm_list;

	/* True if using hda hdmi driver */
	bool common_hdmi_codec_drv;

	/* True if iDisp codec is enabled */
	bool idisp_codec;
};

int hda_dsp_hdmi_dai_link(struct device *dev, struct snd_soc_dai_link *link,
			  int hdmi_num, bool idisp_codec);
int hda_dsp_hdmi_late_probe(struct snd_soc_card *card);

#if IS_ENABLED(CONFIG_SND_SOC_SOF_HDA_AUDIO_CODEC)
int hda_dsp_hdmi_build_controls(struct snd_soc_card *card,
				struct snd_soc_component *comp);
#else
static inline int hda_dsp_hdmi_build_controls(struct snd_soc_card *card,
					      struct snd_soc_component *comp)
{
	return -EINVAL;
}
#endif

#endif /* __HDA_DSP_COMMON_H */
