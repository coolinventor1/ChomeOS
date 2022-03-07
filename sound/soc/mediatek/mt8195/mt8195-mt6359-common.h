/* SPDX-License-Identifier: GPL-2.0 */
/*
 * mt8195-mt6359-common.h  --  Mediatek 8195 and 6359 common audio driver definitions
 *
 * Copyright (c) 2022 MediaTek Inc.
 * Author: Trevor Wu <trevor.wu@mediatek.com>
 */

#ifndef _MT_8195_6359_COMMON_H_
#define _MT_8195_6359_COMMON_H_

struct mt8195_mt6359_priv {
	struct snd_soc_jack headset_jack;
	struct snd_soc_jack dp_jack;
	struct snd_soc_jack hdmi_jack;
	struct clk *i2so1_mclk;
};

extern const struct snd_soc_ops mt8195_hdmitx_dptx_playback_ops;
extern const struct snd_soc_ops mt8195_dptx_ops;
extern const struct snd_soc_ops mt8195_playback_ops;
extern const struct snd_soc_ops mt8195_capture_ops;
extern const struct dev_pm_ops mt8195_mt6359_pm_ops;


int mt8195_mt6359_init(struct snd_soc_pcm_runtime *rtd);
int mt8195_dptx_codec_init(struct snd_soc_pcm_runtime *rtd);
int mt8195_hdmi_codec_init(struct snd_soc_pcm_runtime *rtd);
int mt8195_dptx_hw_params_fixup(struct snd_soc_pcm_runtime *rtd,
				struct snd_pcm_hw_params *params);
#endif
