// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2021 MediaTek Inc.
 * Author: Ping-Hsun Wu <ping-hsun.wu@mediatek.com>
 */

#include <linux/minmax.h>
#include <linux/bits.h>
#include <linux/string.h>
#include "mtk-mdp3-filmgrain.h"

#define SCALING_LUT_SIZE	256

static const int gauss_bits = 11;

static int luma_subblock_size_y = 32;
static int luma_subblock_size_x = 32;

static int chroma_subblock_size_y = 16;
static int chroma_subblock_size_x = 16;

//static const int min_luma_legal_range = 16;
//static const int max_luma_legal_range = 235;

//static const int min_chroma_legal_range = 16;
//static const int max_chroma_legal_range = 240;

//static int scaling_lut_y[SCALING_LUT_SIZE];
//static int scaling_lut_cb[SCALING_LUT_SIZE];
//static int scaling_lut_cr[SCALING_LUT_SIZE];

static int grain_min;
static int grain_max;

// random number generator register
static uint16_t random_register = 0;

void param_init(struct film_grain_params *p)
{
    p->apply_grain = 1;
    p->grain_seed = 7391;
    p->update_grain = 1;
    p->num_y_points = 4;

    p->point_y_value[0] = 0;
    p->point_y_scaling[0] = 112;
    p->point_y_value[1] = 27;
    p->point_y_scaling[1] = 112;
    p->point_y_value[2] = 67;
    p->point_y_scaling[2] = 72;
    p->point_y_value[3] = 255;
    p->point_y_scaling[3] = 49;

    p->chroma_scaling_from_luma = 0;

    p->num_cb_points = 4;
    p->point_cb_value[0] = 0;
    p->point_cb_scaling[0] = 41;
    p->point_cb_value[1] = 27;
    p->point_cb_scaling[1] = 41;
    p->point_cb_value[2] = 94;
    p->point_cb_scaling[2] = 15;
    p->point_cb_value[3] = 255;
    p->point_cb_scaling[3] = 11;

    p->num_cr_points = 3;
    p->point_cr_value[0] = 0;
    p->point_cr_scaling[0] = 18;
    p->point_cr_value[1] = 54;
    p->point_cr_scaling[1] = 17;
    p->point_cr_value[2] = 255;
    p->point_cr_scaling[2] = 7;

    p->grain_scaling = 11;
    p->ar_coeff_lag = 3;

    p->ar_coeffs_y[0] = -1;
    p->ar_coeffs_y[1] = 0;
    p->ar_coeffs_y[2] = -3;
    p->ar_coeffs_y[3] = 14;
    p->ar_coeffs_y[4] = 1;
    p->ar_coeffs_y[5] = -1;
    p->ar_coeffs_y[6] = 0;
    p->ar_coeffs_y[7] = 0;
    p->ar_coeffs_y[8] = 3;
    p->ar_coeffs_y[9] = 2;
    p->ar_coeffs_y[10] = -12;
    p->ar_coeffs_y[11] = -2;
    p->ar_coeffs_y[12] = 4;
    p->ar_coeffs_y[13] = -1;
    p->ar_coeffs_y[14] = -2;
    p->ar_coeffs_y[15] = 1;
    p->ar_coeffs_y[16] = 2;
    p->ar_coeffs_y[17] = 31;
    p->ar_coeffs_y[18] = 10;
    p->ar_coeffs_y[19] = 1;
    p->ar_coeffs_y[20] = 2;
    p->ar_coeffs_y[21] = 15;
    p->ar_coeffs_y[22] = -11;
    p->ar_coeffs_y[23] = 33;

    p->ar_coeffs_cb[0] = 0;
    p->ar_coeffs_cb[1] = 0;
    p->ar_coeffs_cb[2] = -4;
    p->ar_coeffs_cb[3] = 11;
    p->ar_coeffs_cb[4] = 4;
    p->ar_coeffs_cb[5] = 0;
    p->ar_coeffs_cb[6] = 0;
    p->ar_coeffs_cb[7] = 0;
    p->ar_coeffs_cb[8] = 1;
    p->ar_coeffs_cb[9] = 12;
    p->ar_coeffs_cb[10] = -31;
    p->ar_coeffs_cb[11] = -11;
    p->ar_coeffs_cb[12] = 2;
    p->ar_coeffs_cb[13] = 0;
    p->ar_coeffs_cb[14] = 0;
    p->ar_coeffs_cb[15] = 5;
    p->ar_coeffs_cb[16] = -42;
    p->ar_coeffs_cb[17] = 77;
    p->ar_coeffs_cb[18] = 14;
    p->ar_coeffs_cb[19] = -4;
    p->ar_coeffs_cb[20] = 1;
    p->ar_coeffs_cb[21] = 6;
    p->ar_coeffs_cb[22] = -25;
    p->ar_coeffs_cb[23] = 83;
    p->ar_coeffs_cb[24] = 9;

    p->ar_coeffs_cr[0] = 0;
    p->ar_coeffs_cr[1] = -1;
    p->ar_coeffs_cr[2] = -2;
    p->ar_coeffs_cr[3] = 11;
    p->ar_coeffs_cr[4] = 4;
    p->ar_coeffs_cr[5] = 0;
    p->ar_coeffs_cr[6] = 0;
    p->ar_coeffs_cr[7] = 0;
    p->ar_coeffs_cr[8] = 2;
    p->ar_coeffs_cr[9] = 9;
    p->ar_coeffs_cr[10] = -29;
    p->ar_coeffs_cr[11] = -8;
    p->ar_coeffs_cr[12] = 1;
    p->ar_coeffs_cr[13] = 0;
    p->ar_coeffs_cr[14] = 0;
    p->ar_coeffs_cr[15] = 4;
    p->ar_coeffs_cr[16] = -32;
    p->ar_coeffs_cr[17] = 75;
    p->ar_coeffs_cr[18] = 9;
    p->ar_coeffs_cr[19] = -2;
    p->ar_coeffs_cr[20] = 2;
    p->ar_coeffs_cr[21] = 6;
    p->ar_coeffs_cr[22] = -17;
    p->ar_coeffs_cr[23] = 68;
    p->ar_coeffs_cr[24] = -10;

    p->ar_coeff_shift = 7;
    p->grain_scale_shift = 0;
    p->cb_mult = 128;
    p->cb_luma_mult = 192;
    p->cb_offset = 256;
    p->cr_mult = 128;
    p->cr_luma_mult = 192;
    p->cr_offset = 256;
    p->overlap_flag = 1;
    p->clip_to_restricted_range = 0;
}

static void init_arrays(struct film_grain_params *param,
		 	int ***pred_pos_luma_p, int ***pred_pos_chroma_p)
{
	int row, col;
	int num_pos_luma, num_pos_chroma, pos_ar_index = 0;
	int **pred_pos_luma;
	int **pred_pos_chroma;

	num_pos_luma = 2 * param->ar_coeff_lag * (param->ar_coeff_lag + 1);
	num_pos_chroma = num_pos_luma;

	if (param->num_y_points > 0)
		num_pos_chroma++;

	pred_pos_luma = (int **)kzalloc(sizeof(*pred_pos_luma) * num_pos_luma, GFP_KERNEL);

	for (row = 0; row < num_pos_luma; row++)
		pred_pos_luma[row] = (int *)kzalloc(sizeof(**pred_pos_luma) * 3, GFP_KERNEL);

	pred_pos_chroma = (int **)kzalloc(sizeof(*pred_pos_chroma) * num_pos_chroma, GFP_KERNEL);

	for (row = 0; row < num_pos_chroma; row++)
		pred_pos_chroma[row] = (int *)kzalloc(sizeof(**pred_pos_chroma) * 3, GFP_KERNEL);

	for (row = -param->ar_coeff_lag; row < 0; row++) {
		for (col = -param->ar_coeff_lag; col < param->ar_coeff_lag + 1; col++) {
			pred_pos_luma[pos_ar_index][0] = row;
			pred_pos_luma[pos_ar_index][1] = col;
			pred_pos_luma[pos_ar_index][2] = 0;

			pred_pos_chroma[pos_ar_index][0] = row;
			pred_pos_chroma[pos_ar_index][1] = col;
			pred_pos_chroma[pos_ar_index][2] = 0;
			pos_ar_index++;
		}
	}

	for (col = -param->ar_coeff_lag; col < 0; col++) {
		pred_pos_luma[pos_ar_index][0] = 0;
		pred_pos_luma[pos_ar_index][1] = col;
		pred_pos_luma[pos_ar_index][2] = 0;

		pred_pos_chroma[pos_ar_index][0] = 0;
		pred_pos_chroma[pos_ar_index][1] = col;
		pred_pos_chroma[pos_ar_index][2] = 0;

		pos_ar_index++;
	}

	if (param->num_y_points > 0) {
		pred_pos_chroma[pos_ar_index][0] = 0;
		pred_pos_chroma[pos_ar_index][1] = 0;
		pred_pos_chroma[pos_ar_index][2] = 1;
	}

	*pred_pos_luma_p = pred_pos_luma;
	*pred_pos_chroma_p = pred_pos_chroma;
}

static void dealloc_arrays(struct film_grain_params *param,
			   int ***pred_pos_luma, int ***pred_pos_chroma)
{
	int row;
	int num_pos_luma = 2 * param->ar_coeff_lag * (param->ar_coeff_lag + 1);
	int num_pos_chroma = num_pos_luma;

	if (param->num_y_points > 0)
		num_pos_chroma++;

	for (row = 0; row < num_pos_luma; row++)
		kfree((*pred_pos_luma)[row]);

	kfree(*pred_pos_luma);

	for (row = 0; row < num_pos_chroma; row++)
		kfree((*pred_pos_chroma)[row]);

	kfree((*pred_pos_chroma));
}

// get a number between 0 and 2^bits - 1
static int get_random_number(int bits)
{
	uint16_t bit;

	bit = ((random_register >> 0) ^
	       (random_register >> 1) ^
	       (random_register >> 3) ^
	       (random_register >> 12)) & 1;

	random_register = (random_register >> 1) | (bit << 15);
	return (random_register >> (16 - bits)) & ((1 << bits) - 1);
}

static void init_random_generator(int luma_line, uint16_t seed)
{
	int luma_num;
	uint16_t msb = (seed >> 8) & 255;
	uint16_t lsb = seed & 255;

	random_register = (msb << 8) + lsb;

	luma_num = luma_line >> 5;

	random_register ^= ((luma_num * 37 + 178) & 255) << 8;
	random_register ^= ((luma_num * 173 + 105) & 255);
}

static int generate_luma_grain_block(struct film_grain_params *param,
				     int **pred_pos_luma,
				     uint16_t *luma_grain_block, int luma_block_size_y,
				     int luma_block_size_x, int luma_grain_stride,
				     int left_pad, int top_pad,
				     int right_pad, int bottom_pad)
{
	int i, j, pos;
	int bit_depth, gauss_sec_shift, num_pos_luma, rounding_offset;

	if (param->num_y_points == 0) {
		memset(luma_grain_block, 0,
		       sizeof(*luma_grain_block) * luma_block_size_y * luma_grain_stride);
		return 0;
	}

	bit_depth = 10;//param->bit_depth;
	gauss_sec_shift = 12 - bit_depth + param->grain_scale_shift;

	num_pos_luma = 2 * param->ar_coeff_lag * (param->ar_coeff_lag + 1);
	rounding_offset = BIT(param->ar_coeff_shift - 1);

	for (i = 0; i < luma_block_size_y; i++)
		for (j = 0; j < luma_block_size_x; j++)
			luma_grain_block[i * luma_grain_stride + j] =
				(gaussian_sequence[get_random_number(gauss_bits)] +
				(BIT(gauss_sec_shift) >> 1)) >> gauss_sec_shift;

	for (i = top_pad; i < luma_block_size_y - bottom_pad; i++) {
		for (j = left_pad; j < luma_block_size_x - right_pad; j++) {
			int wsum = 0, idx, val;
			for (pos = 0; pos < num_pos_luma; pos++) {
				idx = (i + pred_pos_luma[pos][0]) * luma_grain_stride +
					j + pred_pos_luma[pos][1];

				wsum += param->ar_coeffs_y[pos] * luma_grain_block[idx];
			}
			idx = i * luma_grain_stride + j;
			val = clamp(luma_grain_block[idx] +
				    ((wsum + rounding_offset) >> param->ar_coeff_shift),
				    grain_min, grain_max);
			luma_grain_block[idx] = val;
		}
	}

	return 0;
}

// Return 0 for success, -1 for failure
static int generate_chroma_grain_blocks(struct film_grain_params *param,
					int **pred_pos_chroma, uint16_t *luma_grain_block,
					uint16_t *cb_grain_block, uint16_t *cr_grain_block,
					int luma_grain_stride, int chroma_block_size_y,
					int chroma_block_size_x, int chroma_grain_stride,
					int left_pad, int top_pad,
					int right_pad, int bottom_pad,
					int chroma_subsamp_y, int chroma_subsamp_x)
{
	int i, j, k, l, pos, val;
	int bit_depth, gauss_sec_shift, num_pos_chroma, rounding_offset;
	int chroma_grain_block_size;

	bit_depth = 10;
	gauss_sec_shift = 12 - bit_depth + param->grain_scale_shift;
	num_pos_chroma = 2 * param->ar_coeff_lag * (param->ar_coeff_lag + 1);

	if (param->num_y_points > 0)
		num_pos_chroma++;

	rounding_offset = BIT(param->ar_coeff_shift - 1);
	chroma_grain_block_size = chroma_block_size_y * chroma_grain_stride;

	if (param->num_cb_points || param->chroma_scaling_from_luma) {
		init_random_generator(7 << 5, param->grain_seed);

		for (i = 0; i < chroma_block_size_y; i++)
			for (j = 0; j < chroma_block_size_x; j++) {
				val = (gaussian_sequence[get_random_number(gauss_bits)] +
				       (BIT(gauss_sec_shift) >> 1)) >> gauss_sec_shift;
				cb_grain_block[i * chroma_grain_stride + j] = val;
			}
	} else {
		memset(cb_grain_block, 0,
		       sizeof(*cb_grain_block) * chroma_grain_block_size);
	}

	if (param->num_cr_points || param->chroma_scaling_from_luma) {
		init_random_generator(11 << 5, param->grain_seed);

		for (i = 0; i < chroma_block_size_y; i++)
			for (j = 0; j < chroma_block_size_x; j++) {
				val = (gaussian_sequence[get_random_number(gauss_bits)] +
				       (BIT(gauss_sec_shift) >> 1)) >> gauss_sec_shift;
				cr_grain_block[i * chroma_grain_stride + j] = val;
			}
	} else {
		memset(cr_grain_block, 0,
		       sizeof(*cr_grain_block) * chroma_grain_block_size);
	}

	for (i = top_pad; i < chroma_block_size_y - bottom_pad; i++)
		for (j = left_pad; j < chroma_block_size_x - right_pad; j++) {
			int wsum_cb = 0, wsum_cr = 0;
			int idx;
			for (pos = 0; pos < num_pos_chroma; pos++) {
				if (pred_pos_chroma[pos][2] == 0) {
					idx = (i + pred_pos_chroma[pos][0]) *
					      chroma_grain_stride + j +
					      pred_pos_chroma[pos][1];

					wsum_cb += param->ar_coeffs_cb[pos] *
						cb_grain_block[idx];

					idx = (i + pred_pos_chroma[pos][0]) *
					      chroma_grain_stride + j +
					      pred_pos_chroma[pos][1];

					wsum_cr += param->ar_coeffs_cr[pos] *
						cr_grain_block[idx];

				} else if (pred_pos_chroma[pos][2] == 1) {
					int av_luma = 0, sum;
					int luma_coord_y = ((i - top_pad) <<
							    chroma_subsamp_y) + top_pad;
					int luma_coord_x = ((j - left_pad) <<
							    chroma_subsamp_x) + left_pad;
					int y_end = luma_coord_y + chroma_subsamp_y + 1;
					int x_end = luma_coord_x + chroma_subsamp_x + 1;

					for (k = luma_coord_y; k < y_end; k++)
						for (l = luma_coord_x; l < x_end; l++) {

							idx = k * luma_grain_stride + l;
							av_luma += luma_grain_block[idx];
						}

					sum = chroma_subsamp_y + chroma_subsamp_x;
					av_luma = (av_luma + (BIT(sum) >> 1)) >> sum;

					wsum_cb += param->ar_coeffs_cb[pos] * av_luma;
					wsum_cr += param->ar_coeffs_cr[pos] * av_luma;
				} else {
					printk("prediction not supported!\n");
					return -1;
				}
			}
			if (param->num_cb_points ||
			    param->chroma_scaling_from_luma) {
			    	idx = i * chroma_grain_stride + j;
				cb_grain_block[idx] =
					clamp(cb_grain_block[idx] +
					      ((wsum_cb + rounding_offset) >>
					      param->ar_coeff_shift),
					      grain_min, grain_max);
			}
			if (param->num_cr_points ||
			    param->chroma_scaling_from_luma) {
			    	idx = i * chroma_grain_stride + j;
				cr_grain_block[idx] =
					clamp(cr_grain_block[idx] +
					      ((wsum_cr + rounding_offset) >>
					      param->ar_coeff_shift),
					      grain_min, grain_max);
			}
		}

	return 0;
}

static void init_scaling_function(uint8_t scaling_values[],
                                  uint8_t scaling_points[],
                                  int num_points,
                                  int scaling_lut[])
{
	int i, point, x, j, val;
	int delta_x, delta_y;
	int64_t delta;

	if (num_points == 0)
		return;

	for (i = 0; i < scaling_values[0]; i++)
		scaling_lut[i] = scaling_points[0];

	for (point = 0; point < num_points - 1; point++) {
		delta_y = scaling_points[point + 1] - scaling_points[point];
		delta_x = scaling_values[point + 1] - scaling_values[point];
		delta = delta_y * ((65536 + (delta_x >> 1)) / delta_x);

		for (x = 0; x < delta_x; x++) {
			j = scaling_values[point] + x;
			val = scaling_points[point] + (int)((x * delta + 32768) >> 16);
			scaling_lut[j] = val;
		}
	}

	for (i = scaling_values[num_points - 1]; i < SCALING_LUT_SIZE; i++)
		scaling_lut[i] = scaling_points[num_points - 1];
}

int film_grain_run(struct film_grain_params *param,
		   uint16_t *luma_grain_block, uint16_t *cb_grain_block,
		   uint16_t *cr_grain_block, int *scaling_lut_y,
		   int *scaling_lut_cb, int *scaling_lut_cr,
		   int chroma_subsamp_y, int chroma_subsamp_x)
{
	int left_pad = 3;
	int right_pad = 3;  // padding to offset for AR coefficients
	int top_pad = 3;
	int bottom_pad = 0;
	int ar_padding = 3;  // maximum lag used for stabilization of AR coefficients
	int bit_depth = 10;
	int luma_block_size_x, luma_block_size_y;
	int chroma_block_size_x, chroma_block_size_y;
	int luma_grain_stride, chroma_grain_stride;
	const int grain_center = 128 << (bit_depth - 8);
	int **pred_pos_luma;
	int **pred_pos_chroma;

	if (!param ||
	    !luma_grain_block ||
	    !cb_grain_block ||
	    !cr_grain_block ||
	    !scaling_lut_y  ||
	    !scaling_lut_cb ||
	    !scaling_lut_cr)
	{
		printk("invalid argument!\n");
		return -1;
	}


	random_register = param->grain_seed;

	luma_subblock_size_y = 32;
	luma_subblock_size_x = 32;

	chroma_subblock_size_y = luma_subblock_size_y >> chroma_subsamp_y;
	chroma_subblock_size_x = luma_subblock_size_x >> chroma_subsamp_x;

	// Initial padding is only needed for generation of
	// film grain templates (to stabilize the AR process)
	// Only a 64x64 luma and 32x32 chroma part of a template
	// is used later for adding grain, padding can be discarded

	luma_block_size_y = top_pad + (2 * ar_padding) +
			luma_subblock_size_y * 2 + bottom_pad;
	luma_block_size_x = left_pad + (2 * ar_padding) +
			luma_subblock_size_x * 2 + 2 * ar_padding + right_pad;

	chroma_block_size_y = top_pad + (2 >> chroma_subsamp_y) * ar_padding +
			chroma_subblock_size_y * 2 + bottom_pad;
	chroma_block_size_x = left_pad + (2 >> chroma_subsamp_x) * ar_padding +
			chroma_subblock_size_x * 2 +
			(2 >> chroma_subsamp_x) * ar_padding + right_pad;

	luma_grain_stride = luma_block_size_x;
	chroma_grain_stride = chroma_block_size_x;

	grain_min = 0 - grain_center;
	grain_max = grain_center - 1;

	init_arrays(param, &pred_pos_luma, &pred_pos_chroma);

	if (generate_luma_grain_block(param,
				      pred_pos_luma,
				      luma_grain_block,
				      luma_block_size_y,
				      luma_block_size_x,
				      luma_grain_stride,
				      left_pad, top_pad,
				      right_pad,
				      bottom_pad))
    		return -1;

	if (generate_chroma_grain_blocks(param,
					 pred_pos_chroma,
					 luma_grain_block,
					 cb_grain_block,
					 cr_grain_block,
					 luma_grain_stride,
					 chroma_block_size_y,
					 chroma_block_size_x,
					 chroma_grain_stride,
					 left_pad,
					 top_pad,
					 right_pad,
					 bottom_pad,
					 chroma_subsamp_y,
					 chroma_subsamp_x))
		return -1;

	init_scaling_function((uint8_t *)param->point_y_value,
			      (uint8_t *)param->point_y_scaling,
			      param->num_y_points,
			      scaling_lut_y);

	if (param->chroma_scaling_from_luma) {
		memcpy(scaling_lut_cb, scaling_lut_y,
		       sizeof(*scaling_lut_y) * SCALING_LUT_SIZE);
		memcpy(scaling_lut_cr, scaling_lut_y,
		       sizeof(*scaling_lut_y) * SCALING_LUT_SIZE);
	} else {
		init_scaling_function((uint8_t *)param->point_cb_value,
				      (uint8_t *)param->point_cb_scaling,
				      param->num_cb_points,
				      scaling_lut_cb);
		init_scaling_function((uint8_t *)param->point_cr_value,
				      (uint8_t *)param->point_cr_scaling,
				      param->num_cr_points,
				      scaling_lut_cr);
	}

	dealloc_arrays(param, &pred_pos_luma, &pred_pos_chroma);

	return 0;
}
