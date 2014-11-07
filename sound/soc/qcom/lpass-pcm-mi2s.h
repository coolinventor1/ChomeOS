/* Copyright (c) 2014 The Linux Foundation. All rights reserved.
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

/* MI2S Hw params */
/* The period size should be multiple of 5.1 (8 bit,
 * 16 bit, 24 bit, 32 bit) and 7.1 (8 bit, 16 bit,
 * 24 bit, 32bit). Taking the Least common multiple for the
 * above values gives 288. Choosing the period size in the range of
 * 8K will be 8064(multiple of 288). Choosing the buffer
 * size in the range of 1M will be 1048320(multiple of 288).*/

#define LPASS_MI2S_NO_OF_PERIODS	(65)
#define LPASS_MI2S_PERIOD_BYTES_MIN	(8064)

#define LPASS_MI2S_BUFF_SIZE		(LPASS_MI2S_PERIOD_BYTES_MIN * \
					LPASS_MI2S_NO_OF_PERIODS)
#define LPASS_MI2S_CAPTURE_BUFF_SIZE	(LPASS_MI2S_PERIOD_BYTES_MIN * \
					LPASS_MI2S_NO_OF_PERIODS * 2)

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
