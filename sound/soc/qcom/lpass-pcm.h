/* Copyright (c) 2010-2011,2013-2014 The Linux Foundation. All rights reserved.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 and
 * only version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#ifndef _LPASS_PCM_H
#define _LPASS_PCM_H

enum lpass_stream_bitwidth {
	LPASS_BITWIDTH_8	= 8,
	LPASS_BITWIDTH_16	= 16,
	LPASS_BITWIDTH_24	= 24,
	LPASS_BITWIDTH_32	= 32,
	LPASS_BITWIDTH_INVAL	= -1,
};

enum lpass_stream_channels {
	LPASS_CHANNELS_1	= 1,
	LPASS_CHANNELS_2	= 2,
	LPASS_CHANNELS_4	= 4,
	LPASS_CHANNELS_6	= 6,
	LPASS_CHANNELS_8	= 8,
};

enum lpass_frequencies {
	LPASS_FREQ_8000 = 8000,
	LPASS_FREQ_11025 = 11025,
	LPASS_FREQ_16000 = 16000,
	LPASS_FREQ_22050 = 22050,
	LPASS_FREQ_32000 = 32000,
	LPASS_FREQ_44100 = 44100,
	LPASS_FREQ_48000 = 48000,
	LPASS_FREQ_64000 = 64000,
	LPASS_FREQ_88200 = 88200,
	LPASS_FREQ_96000 = 96000,
	LPASS_FREQ_176400 = 176400,
	LPASS_FREQ_192000 = 192000,
};
#endif /* _LPASS_PCM_H */
