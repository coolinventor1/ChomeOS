/* sound/soc/samsung/i2s.h
 *
 * ALSA SoC Audio Layer - Samsung I2S Controller driver
 *
 * Copyright (c) 2010 Samsung Electronics Co. Ltd.
 *	Jaswinder Singh <jassisinghbrar@gmail.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#ifndef __SND_SOC_SAMSUNG_PLUGIN_H
#define __SND_SOC_SAMSUNG_PLUGIN_H

struct dai_plugin_ops {
	int (*digital_mute)(struct device *dev,
		struct snd_soc_dai *dai, int mute);

	int (*hw_params)(struct device *dev, struct snd_pcm_substream *,
		struct snd_pcm_hw_params *, struct snd_soc_dai *);

	int (*trigger)(struct device *dev, struct snd_pcm_substream *, int,
		struct snd_soc_dai *);
};

struct dai_plugin {
	struct device *dev;
	struct dai_plugin_ops ops;
};

#endif /* __SND_SOC_SAMSUNG_PLUGIN_H */
