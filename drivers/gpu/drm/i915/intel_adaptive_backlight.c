/*
 * Copyright 2012 The Chromium OS Authors.
 * All Rights Reserved.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the
 * "Software"), to deal in the Software without restriction, including
 * without limitation the rights to use, copy, modify, merge, publish,
 * distribute, sub license, and/or sell copies of the Software, and to
 * permit persons to whom the Software is furnished to do so, subject to
 * the following conditions:
 *
 * The above copyright notice and this permission notice (including the
 * next paragraph) shall be included in all copies or substantial portions
 * of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
 * OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT.
 * IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR
 * ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,
 * TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
 * SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 *
 */


#include "drmP.h"
#include "drm.h"
#include "i915_drm.h"
#include "i915_drv.h"
#include "i915_reg.h"
#include "intel_drv.h"

/*
 * This function takes a histogram of buckets as input and determines an
 * acceptable target backlight level.
 */
static int histogram_find_correction_level(int *levels)
{
	int i, sum = 0;
	int ratio, distortion, prev_distortion = 0, off, final_ratio, target;

	for (i = 0; i < ENH_NUM_BINS; i++)
		sum += levels[i];

	/* Allow 0.33/256 distortion per pixel, on average */
	target = sum / 3;

	/* Special case where we only have less than 100 pixels
	 * outside of the darkest bin.
	 */
	if (sum - levels[0] <= 100)
		return 70;

	for (ratio = ENH_NUM_BINS - 1; ratio >= 0 ; ratio--) {
		distortion = 0;
		for (i = ratio; i < ENH_NUM_BINS; i++) {
			int pixel_distortion = (i - ratio)*8;
			int num_pixels = levels[i];
			distortion += num_pixels * pixel_distortion;
		}
		if (distortion > target)
			break;
		else
			prev_distortion = distortion;
	}

	ratio++;

	/* If we're not exactly at the border between two buckets, extrapolate
	 * to get 3 extra bits of accuracy.
	 */
	if (distortion - prev_distortion)
		off = 8 * (target - prev_distortion) /
		      (distortion - prev_distortion);
	else
		off = 0;

	final_ratio = ratio * 255 / 31 + off;

	if (final_ratio > 255)
		final_ratio = 255;

	/* Never aim for less than 50% of the total backlight */
	if (final_ratio < 128)
		final_ratio = 128;

	return final_ratio;
}

static void histogram_get_levels(struct drm_device *dev, int pipe, int *levels)
{
	drm_i915_private_t *dev_priv = dev->dev_private;
	int i;

	for (i = 0; i < ENH_NUM_BINS; i++) {
		I915_WRITE(BLM_HIST_CTL, ENH_HIST_ENABLE |
					 ENH_MODIF_TBL_ENABLE |
					 ENH_PIPE(pipe) |
					 HIST_MODE_YUV |
					 ENH_MODE_ADDITIVE |
					 i);
		levels[i] = I915_READ(BLM_HIST_ENH);
	}
}

static void histogram_set_levels(struct drm_device *dev, int pipe, int *levels)
{
	drm_i915_private_t *dev_priv = dev->dev_private;
	int i;

	for (i = 0; i < ENH_NUM_BINS; i++) {
		I915_WRITE(BLM_HIST_CTL, ENH_HIST_ENABLE |
					 ENH_MODIF_TBL_ENABLE |
					 ENH_PIPE(pipe) |
					 HIST_MODE_YUV |
					 ENH_MODE_ADDITIVE |
					 BIN_REGISTER_SET |
					 i);
		I915_WRITE(BLM_HIST_ENH, levels[i]);
	}
}

/*
 * The backlight is corrected in linear space. However the LCD correction is
 * corrected in gama space. So to be able to compute the correction value for
 * the LCD, we have to compute the inverse gamma. To do so, we carry this
 * small fixed point module which allows us to use pow() to compute inverse
 * gamma.
 *
 * The fixed point format used here is 16.16.
 */

/* exp_tbl[x*128] = exp(x) * 65536 */
static const int exp_tbl[128] = {
0x00010000, 0x00010202, 0x00010408, 0x00010612, 0x00010820, 0x00010a33,
0x00010c49, 0x00010e64, 0x00011083, 0x000112a6, 0x000114cd, 0x000116f9,
0x00011929, 0x00011b5e, 0x00011d97, 0x00011fd4, 0x00012216, 0x0001245c,
0x000126a7, 0x000128f7, 0x00012b4b, 0x00012da4, 0x00013002, 0x00013264,
0x000134cc, 0x00013738, 0x000139a8, 0x00013c1e, 0x00013e99, 0x00014119,
0x0001439d, 0x00014627, 0x000148b6, 0x00014b4a, 0x00014de3, 0x00015081,
0x00015325, 0x000155ce, 0x0001587c, 0x00015b30, 0x00015de9, 0x000160a8,
0x0001636c, 0x00016635, 0x00016905, 0x00016bd9, 0x00016eb4, 0x00017194,
0x0001747a, 0x00017766, 0x00017a58, 0x00017d50, 0x0001804d, 0x00018351,
0x0001865a, 0x0001896a, 0x00018c80, 0x00018f9c, 0x000192bf, 0x000195e7,
0x00019916, 0x00019c4c, 0x00019f87, 0x0001a2ca, 0x0001a613, 0x0001a962,
0x0001acb8, 0x0001b015, 0x0001b378, 0x0001b6e3, 0x0001ba54, 0x0001bdcc,
0x0001c14b, 0x0001c4d1, 0x0001c85f, 0x0001cbf3, 0x0001cf8e, 0x0001d331,
0x0001d6db, 0x0001da8d, 0x0001de45, 0x0001e206, 0x0001e5cd, 0x0001e99d,
0x0001ed74, 0x0001f153, 0x0001f539, 0x0001f928, 0x0001fd1e, 0x0002011c,
0x00020522, 0x00020931, 0x00020d47, 0x00021166, 0x0002158d, 0x000219bc,
0x00021df4, 0x00022234, 0x0002267d, 0x00022ace, 0x00022f28, 0x0002338a,
0x000237f6, 0x00023c6a, 0x000240e8, 0x0002456e, 0x000249fd, 0x00024e96,
0x00025338, 0x000257e3, 0x00025c97, 0x00026155, 0x0002661d, 0x00026aee,
0x00026fc8, 0x000274ad, 0x0002799b, 0x00027e93, 0x00028395, 0x000288a2,
0x00028db8, 0x000292d9, 0x00029803, 0x00029d39, 0x0002a278, 0x0002a7c3,
0x0002ad17, 0x0002b277
};

/* log_tbl[x*128] = log(x) * 65536 */
static const int log_tbl[128] = {
0x80000000, 0xfffb25e1, 0xfffbd753, 0xfffc3f20, 0xfffc88c6, 0xfffcc1e5,
0xfffcf092, 0xfffd1809, 0xfffd3a38, 0xfffd585f, 0xfffd7358, 0xfffd8bbe,
0xfffda204, 0xfffdb682, 0xfffdc97b, 0xfffddb24, 0xfffdebaa, 0xfffdfb2f,
0xfffe09d1, 0xfffe17a8, 0xfffe24ca, 0xfffe3147, 0xfffe3d30, 0xfffe4891,
0xfffe5376, 0xfffe5dea, 0xfffe67f4, 0xfffe719d, 0xfffe7aed, 0xfffe83e8,
0xfffe8c96, 0xfffe94fb, 0xfffe9d1c, 0xfffea4fc, 0xfffeaca1, 0xfffeb40d,
0xfffebb43, 0xfffec246, 0xfffec91a, 0xfffecfc1, 0xfffed63c, 0xfffedc8e,
0xfffee2b9, 0xfffee8bf, 0xfffeeea2, 0xfffef463, 0xfffefa03, 0xfffeff85,
0xffff04e8, 0xffff0a30, 0xffff0f5c, 0xffff146d, 0xffff1966, 0xffff1e46,
0xffff230f, 0xffff27c2, 0xffff2c5f, 0xffff30e7, 0xffff355b, 0xffff39bb,
0xffff3e08, 0xffff4244, 0xffff466d, 0xffff4a86, 0xffff4e8e, 0xffff5286,
0xffff566f, 0xffff5a48, 0xffff5e13, 0xffff61d0, 0xffff657f, 0xffff6920,
0xffff6cb5, 0xffff703d, 0xffff73b9, 0xffff7728, 0xffff7a8c, 0xffff7de5,
0xffff8133, 0xffff8475, 0xffff87ae, 0xffff8adc, 0xffff8e00, 0xffff911a,
0xffff942b, 0xffff9733, 0xffff9a31, 0xffff9d27, 0xffffa014, 0xffffa2f9,
0xffffa5d5, 0xffffa8a9, 0xffffab75, 0xffffae3a, 0xffffb0f7, 0xffffb3ac,
0xffffb65a, 0xffffb902, 0xffffbba2, 0xffffbe3b, 0xffffc0ce, 0xffffc35a,
0xffffc5e0, 0xffffc85f, 0xffffcad8, 0xffffcd4b, 0xffffcfb8, 0xffffd220,
0xffffd481, 0xffffd6de, 0xffffd934, 0xffffdb85, 0xffffddd1, 0xffffe017,
0xffffe259, 0xffffe495, 0xffffe6cd, 0xffffe8ff, 0xffffeb2d, 0xffffed56,
0xffffef7a, 0xfffff19a, 0xfffff3b6, 0xfffff5cd, 0xfffff7df, 0xfffff9ee,
0xfffffbf8, 0xfffffdfe
};

/* e * 65536 */
#define INT_E 178145

static int mul_fixed(int a, int b)
{
	return (int) ((int64_t)a * (int64_t)b / 65536LL);
}

static int div_fixed(int a, int b)
{
	return (int) ((int64_t)a * 65536LL / (int64_t)b);
}

/*
 * Approximate fixed point log function.
 * Only works for inputs in [0,1[
 */
static int log_fixed(int val)
{
	int index = val * 128 / 65536;
	return log_tbl[index];
}

/*
 * Approximate fixed point exp function.
 */
static int exp_fixed(int val)
{
	int count = 0;
	int index;
	int int_part = 65536, frac_part;
	int i, v;

	while (val < 0) {
		val += 65536;
		count--;
	}

	while (val > 65536) {
		val -= 65536;
		count++;
	}

	index = val * 128 / 65536;
	frac_part = exp_tbl[index];
	if (count < 0) {
		for (i = 0; i < -count; i++)
			int_part = mul_fixed(int_part, INT_E);

		v = div_fixed(frac_part, int_part);
	} else {
		for (i = 0; i < count; i++)
			int_part = mul_fixed(int_part, INT_E);

		v = mul_fixed(frac_part, int_part);
	}
	return (v >= 0) ? v : 0;
}

/*
 * Approximate fixed point pow function.
 * Only works for x in [0,1[
 */
static int pow_fixed(int x, int y)
{
	int e, p, r;
	e = log_fixed(x);
	p = mul_fixed(e, y);
	r = exp_fixed(p);
	return r;
}

/*
 * This function computes the backlight correction level for an acceptable
 * distortion and fills up the correction bins adequately.
 */
static void
adaptive_backlight_compute_correction(struct drm_device *dev, int *levels)
{
	drm_i915_private_t *dev_priv = dev->dev_private;
	int direction;
	int delta;
	int correction_level;
	int i, multiplier;

	/* Find the correction level for an acceptable distortion */
	correction_level = histogram_find_correction_level(levels);

	/* If we're not yet at our correction target, we need to decide by how
	 * much to move.
	 */
	if (dev_priv->backlight_correction_level != correction_level) {
		direction = (correction_level >
			     dev_priv->backlight_correction_level);

		if (direction == dev_priv->backlight_correction_direction) {
			dev_priv->backlight_correction_count++;
		} else {
			dev_priv->backlight_correction_count = 0;
			dev_priv->backlight_correction_direction = direction;
		}

		delta = abs(correction_level -
			    dev_priv->backlight_correction_level)/4;

		if (delta < 1)
			delta = 1;

		/* For increasing the brightness, we do it instantly.
		 * For lowering the brightness, we require at least 15 frames
		 * below the current value. This avoids ping-ponging of the
		 * backlight level.
		 *
		 * We also never increase the backlight by more than 6% per
		 * frame, and never lower it by more than 3% per frame, because
		 * the backlight needs time to adjust and the LCD correction
		 * would be "ahead" otherwise.
		 */
		if (correction_level > dev_priv->backlight_correction_level) {
			if (delta > 15)
				delta = 15;
			dev_priv->backlight_correction_level += delta;
		} else if ((dev_priv->backlight_correction_count > 15) &&
		   (correction_level < dev_priv->backlight_correction_level)) {
			if (delta > 7)
				delta = 7;
			dev_priv->backlight_correction_level -= delta;
		}
	}

	/* We need to gamma correct the LCD values, but not the backlight */
	multiplier = pow_fixed(dev_priv->backlight_correction_level * 256,
			       dev_priv->adaptive_backlight_panel_gamma);

	for (i = 0; i < ENH_NUM_BINS; i++) {
		int base_value = i * 8 * 4;
		levels[i] = base_value - base_value * multiplier / 65536;
	}
}

/*
 * A quick note about the adaptive backlight implementation:
 * If we let it run as designed, it will generate a lot of interrupts which
 * tends to wake the CPU up and waste power. This is a bad idea for a power
 * saving feature. Instead, we couple it to the vblank interrupt since that
 * means we drew something. This means that we do not react to non-vsynced GL
 * updates, or updates to the front buffer, and also adds a little bit of
 * extra latency. But it is an acceptable tradeoff to make.
 */
void intel_adaptive_backlight(struct drm_device *dev, int pipe_vblank_event)
{
	drm_i915_private_t *dev_priv = dev->dev_private;
	int levels[ENH_NUM_BINS];
	int pipe;
	struct drm_connector *connector;
	struct intel_crtc *intel_crtc;

	if (!dev_priv->adaptive_backlight_enabled)
		return;

	/* Find the connector */
	if (dev_priv->int_lvds_connector)
		connector = dev_priv->int_lvds_connector;
	else if (dev_priv->int_edp_connector)
		connector = dev_priv->int_edp_connector;
	else
		return;

	if (!connector)
		return;

	if (!connector->encoder)
		return;

	if (!connector->encoder->crtc)
		return;

	/* Find the pipe for the panel. */
	intel_crtc = to_intel_crtc(connector->encoder->crtc);
	pipe = intel_crtc->pipe;

	/* The callback happens for both pipe A & B. Now that we know which
	 * pipe we're doing adaptive backlight on, check that it's the right
	 * one. Bail if it isn't.
	 */
	if (pipe != pipe_vblank_event)
		return;

	/* Make sure we ack the previous IRQ. Even though we do not get those
	 * IRQs (see above explanation), we must still ack them otherwise
	 * the histogram data doesn't get updated any more.
	 */
	I915_WRITE(BLM_HIST_GUARD_BAND, BLM_HIST_INTR_ENABLE |
					BLM_HIST_EVENT_STATUS |
					(4 << BLM_HIST_INTR_DELAY_SHIFT));

	histogram_get_levels(dev, pipe, levels);

	adaptive_backlight_compute_correction(dev, levels);

	histogram_set_levels(dev, pipe, levels);

	intel_panel_set_backlight(dev, dev_priv->backlight_level);
}

