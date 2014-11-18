/*
 * Copyright (C) 2011 Freescale Semiconductor, Inc.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#ifndef __DW_HDMI__
#define __DW_HDMI__

#include <drm/drmP.h>

enum {
	RES_8,
	RES_10,
	RES_12,
	RES_MAX,
};

enum hdmi_audio_status {
	AUDIO_ENABLE,
	AUDIO_DISABLE,
};

enum hdmi_audio_samplerate {
	AUDIO_SAMPLERATE_32K = 32000,
	AUDIO_SAMPLERATE_44K1 = 44100,
	AUDIO_SAMPLERATE_48K = 48000,
	AUDIO_SAMPLERATE_88K2 = 88200,
	AUDIO_SAMPLERATE_96K = 96000,
	AUDIO_SAMPLERATE_176K4 = 176400,
	AUDIO_SAMPLERATE_192K = 192000,
};

#define AUDIO_CONF1_DATAWIDTH_MSK		0x1F
enum hdmi_audio_wordlength {
	AUDIO_WORDLENGTH_16BIT = 16,
	AUDIO_WORDLENGTH_17BIT = 17,
	AUDIO_WORDLENGTH_18BIT = 18,
	AUDIO_WORDLENGTH_19BIT = 19,
	AUDIO_WORDLENGTH_20BIT = 20,
	AUDIO_WORDLENGTH_21BIT = 21,
	AUDIO_WORDLENGTH_22BIT = 22,
	AUDIO_WORDLENGTH_23BIT = 23,
	AUDIO_WORDLENGTH_24BIT = 24,
};

#define AUDIO_CONF1_DATAMODE_MSK		0xE0
enum hdmi_audio_daifmt {
	AUDIO_DAIFMT_IIS = 0x00,
	AUDIO_DAIFMT_RIGHT_J = 0x20,
	AUDIO_DAIFMT_LEFT_J = 0x40,
	AUDIO_DAIFMT_BURST_1 = 0x60,
	AUDIO_DAIFMT_BURST_2 = 0x80,
};

#define AUDIO_CONF0_INTERFACE_MSK		0x20
enum hdmi_audio_inputtype {
	AUDIO_INPUTTYPE_IIS = 0x20,
	AUDIO_INPUTTYPE_SPDIF = 0x00,
	AUDIO_INPUTTYPE_GPA = 0x00,
};

#define AUDIO_CONF0_I2SINEN_MSK			0x0F
enum hdmi_audio_channelnum {
	AUDIO_CHANNELNUM_2 = 0x01,
	AUDIO_CHANNELNUM_4 = 0x03,
	AUDIO_CHANNELNUM_6 = 0x07,
	AUDIO_CHANNELNUM_8 = 0x0F,
};

enum dw_hdmi_operation {
	DW_HDMI_SET,
	DW_HDMI_GET,
};

enum dw_hdmi_devtype {
	IMX6Q_HDMI,
	IMX6DL_HDMI,
	RK3288_HDMI,
};

struct mpll_config {
	unsigned long mpixelclock;
	struct {
		u16 cpce;
		u16 gmp;
	} res[RES_MAX];
};

struct curr_ctrl {
	unsigned long mpixelclock;
	u16 curr[RES_MAX];
};

struct sym_term {
	unsigned long mpixelclock;
	u16 sym_ctr;    /*clock symbol and transmitter control*/
	u16 term;       /*transmission termination value*/
};

struct hdmi_audio_fmt {
	enum hdmi_audio_inputtype input_type;
	enum hdmi_audio_channelnum chan_num;
	enum hdmi_audio_samplerate sample_rate;
	enum hdmi_audio_wordlength word_length;
	enum hdmi_audio_daifmt dai_fmt;
};

struct dw_hdmi_plat_data {
	enum drm_mode_status (*mode_valid)(struct drm_connector *connector,
			      struct drm_display_mode *mode);
	const struct mpll_config *mpll_cfg;
	const struct curr_ctrl *cur_ctr;
	const struct sym_term *sym_term;
	enum dw_hdmi_devtype dev_type;
};

void dw_hdmi_unbind(struct device *dev, struct device *master, void *data);
int dw_hdmi_bind(struct device *dev, struct device *master,
		 void *data, struct drm_encoder *encoder,
		 const struct dw_hdmi_plat_data *plat_data);

int set_hdmi_audio_format(const struct hdmi_audio_fmt * const fmt);
int set_hdmi_audio_status(enum hdmi_audio_status status);
#endif /* __IMX_HDMI_H__ */
