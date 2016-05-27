/*
 * Copyright (C) 2016 Chris Zhong <zyw@rock-chips.com>
 * Copyright (C) 2016 ROCKCHIP, Inc.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#ifndef __CDN_DP_AUDIO_H__
#define __CDN_DP_AUDIO_H__

#include <linux/platform_device.h>

#define AUDIO_TYPE_I2S			0
#define AUDIO_TYPE_SPIDIF_INTERNAL	1
#define AUDIO_TYPE_SPIDIF_EXTERNAL	2

enum AUDIO_TYPE {
	TYPE_I2S = 0,
	TYPE_SPDIF = 1,
};

struct audio_info {
	enum AUDIO_TYPE type;
	int freq;
	int channels;
	int word_length;
};

struct cdn_dp_audio_ops {
	int (*audio_startup)(void *dp_dev, struct audio_info *audio);
	int (*audio_shutdown)(void *dp_dev, struct audio_info *audio);
	int (*audio_start)(void *dp_dev, struct audio_info *audio);
	int (*audio_stop)(void *dp_dev, struct audio_info *audio);
	int (*audio_config)(void *dp_dev, struct audio_info *audio);
};

/* DP audio initalization data */
struct cdn_dp_audio_pdata {
	struct device *dev;
	const struct cdn_dp_audio_ops *ops;
	void *data;
};

#endif /* __CDN_DP_AUDIO_H__ */
