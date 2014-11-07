/*
 * Copyright (c) 2014 The Linux Foundation. All rights reserved.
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

#ifndef _LPASS_PCM_MI2S_H
#define _LPAS_PCM_MI2S_H

struct lpass_pcm_stream_t {
	uint8_t pcm_prepare_start;
	uint32_t period_index;
	struct snd_pcm_substream *substream;
	uint32_t bit_width;
};

struct lpass_lpaif_t {
	uint8_t lpa_if_dma_start;
	uint8_t dma_ch;
};

struct lpass_lpaif_clk_t {
	uint8_t is_bit_clk_enabled;
	uint8_t is_osr_clk_enabled;
};

struct lpass_runtime_data_t {
	struct lpass_pcm_stream_t pcm_stream_info;
	struct lpass_lpaif_t lpaif_info;
	struct lpass_lpaif_clk_t lpaif_clk;
};

#endif /* _LPASS_PCM_MI2S_H */
