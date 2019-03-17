/*
 * ChromeOS Embedded Controller codec driver.
 *
 * Copyright 2019 Google, Inc.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#ifndef _CROS_EC_CODEC_H
#define _CROS_EC_CODEC_H

enum {
	EC_CODEC_DAI_WOV = 0,
	EC_CODEC_DAI_I2S_RX,
	EC_CODEC_DAI_I2S_TX,
};

#define EC_CODEC_FEATURE_DMIC		(1L << 0)
#define EC_CODEC_FEATURE_WOV		((1L << 1) | EC_CODEC_FEATURE_DMIC)
#define EC_CODEC_FEATURE_I2S_RX		((1L << 2) | EC_CODEC_FEATURE_DMIC)
#define EC_CODEC_FEATURE_I2S_TX		(1L << 3)

#endif
