/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright © 2021 Intel Corporation
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice (including the next
 * paragraph) shall be included in all copies or substantial portions of the
 * Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL
 * THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 *
 * Authors:
 *	Arun Murthy <arun.r.murthy@intel.com>
 */

#include <drm/drm_device.h>
#include <drm/drm_file.h>
#include "../i915_reg.h"
#include "../i915_drv.h"
#include "intel_display_types.h"
#include "intel_de.h"
#include "intel_global_hist.h"

struct drm_device;
struct drm_file;
struct drm_i915_private;

static int idx;

static int intel_global_hist_get_data(struct drm_i915_private *dev_priv, enum pipe pipe)
{
	struct intel_global_hist *global_hist = dev_priv->global_hist[pipe];
	uint32_t dpstctl;
	u32 dpstbin, dpstguard;
	int ret = 0, i = 0;
	struct intel_crtc *intel_crtc;

	intel_crtc = to_intel_crtc(drm_crtc_from_index(&dev_priv->drm, pipe));
	/* TODO: PSR to be exited while reading the Histogram data */
	dpstctl = intel_de_read(dev_priv, DPST_CTL(pipe));
	/* Set DPST_CTL Bin Reg function select to TC */
	dpstctl &= DPST_CTL_BIN_FUN_SEL_TC;
	/* Set DPST_CTL Bin Register Index to 0 */
	dpstctl &= DPST_CTL_BIN_REG_INDEX;
	intel_de_write(dev_priv, DPST_CTL(pipe), dpstctl);

	for (i = 0; i < GLOBAL_HIST_BIN_COUNT; i++) {
		dpstbin = intel_de_read(dev_priv, DPST_BIN(pipe));
		if (dpstbin & DPST_BIN_BUSY) {
			intel_de_write(dev_priv, DPST_CTL(pipe),
					intel_de_read(dev_priv, DPST_CTL(pipe))
					& ~DPST_CTL_BIN_REG_INDEX);
		}
		global_hist->bindata[i] = dpstbin & DPST_BIN_DATA;
		drm_dbg_atomic(&dev_priv->drm, "Hist[%d]=%x\n",
				i, global_hist->bindata[i]);
	}

	/* Clear the histogram interrupt */
	dpstguard = intel_de_read(dev_priv, DPST_GUARD(pipe));
	dpstguard |= DPST_GUARD_HIST_INT_STATUS_CLEAR;
	intel_de_write(dev_priv, DPST_GUARD(pipe), dpstguard);

	drm_property_replace_global_blob(&dev_priv->drm,
			&intel_crtc->config->global_hist,
			sizeof(global_hist->bindata),
			global_hist->bindata, &intel_crtc->base.base,
			intel_crtc->global_hist_property);

	return ret;
}

int intel_global_hist_compute_config(struct drm_i915_private *dev_priv, enum pipe pipe)
{
	struct intel_global_hist *global_hist;

	global_hist = dev_priv->global_hist[pipe];
	if (!global_hist) {
		DRM_ERROR("GLOBAL_HIST broken or not supported on pipe %d\n", pipe);
		return -EINVAL;
	}
	if (!global_hist->has_pwm) {
		DRM_ERROR("eDP doesn't have PWM based backlight, cannot enable GLOBAL_HIST\n");
		return -EINVAL;
	}
	/* Restrictions for enabling GLOBAL_HIST */
	global_hist->can_enable = true;
	return 0;
}

static void intel_global_hist_handle_int_work(struct work_struct *work)
{
	struct intel_global_hist *global_hist = container_of(work,
		struct intel_global_hist, handle_global_hist_int_work.work);
	struct drm_i915_private *dev_priv = global_hist->i915;
	char *global_hist_event[] = {"GLOBAL_HIST=1", NULL};

	/* Notify user for Histogram rediness */
	if (kobject_uevent_env(&dev_priv->drm.primary->kdev->kobj, KOBJ_CHANGE, global_hist_event))
		DRM_ERROR("sending GLOBAL_HIST event failed\n");
	intel_global_hist_get_data(dev_priv, global_hist->pipe);
}

void intel_global_hist_irq_handler(struct drm_i915_private *dev_priv, enum pipe pipe)
{
	struct intel_global_hist *global_hist;

	global_hist = dev_priv->global_hist[pipe];
	if (!global_hist) {
		DRM_ERROR("GLOBAL_HIST broken, maybe a spurious interrupt\n");
		return;
	}
	if (!global_hist->has_pwm) {
		DRM_ERROR("eDP doesn't have PWM based backlight, failure in GLOBAL_HIST\n");
		return;
	}
	queue_delayed_work(global_hist->wq, &global_hist->handle_global_hist_int_work, 0);
}

static int intel_global_hist_enable(struct drm_i915_private *dev_priv, enum pipe pipe)
{
	struct intel_global_hist *global_hist;
	struct intel_crtc *intel_crtc;
	uint32_t dpstctl;
	uint32_t dpstguard;
	uint32_t gbandthreshold;

	global_hist = dev_priv->global_hist[pipe];
	if (!global_hist) {
		DRM_ERROR("GLOBAL_HIST broken, cannot enable\n");
		return -EINVAL;
	}

	if (!global_hist->has_pwm) {
		DRM_ERROR("eDP doesn't have PWM based backlight, cannot enable GLOBAL_HIST\n");
		return -EINVAL;
	}

	intel_crtc = to_intel_crtc(drm_crtc_from_index(&dev_priv->drm, pipe));
	/* Pipe Dithering should be enabled with GLOBAL_HIST */
	intel_de_write(dev_priv, PIPEMISC(pipe),
			intel_de_read(dev_priv, PIPEMISC(pipe)) |
			PIPEMISC_DITHER_ENABLE);
	/* enable DPST_CTL Histogram mode */
	dpstctl = intel_de_read(dev_priv, DPST_CTL(pipe));
	dpstctl &= DPST_CTL_IE_TABLE_VALUE_FORMAT_1INT_9FRAC;
	dpstctl |= DPST_CTL_HIST_MODE_HSV;
	dpstctl |= DPST_CTL_IE_HIST_ENABLE;
	/* Clear DPST_CTL Bin Reg function select to TC */
	dpstctl &= DPST_CTL_BIN_FUN_SEL_TC;
	intel_de_write(dev_priv, DPST_CTL(pipe), dpstctl);
	/* check if wait for one vblank is required */
	drm_crtc_wait_one_vblank(&intel_crtc->base);

	/* TODO: one time programming: Program GuardBand Threshold */
	dpstguard = intel_de_read(dev_priv, DPST_GUARD(pipe));
	gbandthreshold = ((intel_crtc->config->hw.adjusted_mode.vtotal *
				intel_crtc->config->hw.adjusted_mode.htotal) *
				GLOBAL_HIST_GUARDBAND_THRESHOLD_DEFAULT) /
				GLOBAL_HIST_GUARDBAND_PRECISION_FACTOR;
	dpstguard |= gbandthreshold;
	dpstguard |= GLOBAL_HIST_DEFAULT_GUARDBAND_DELAY << DPST_GUARD_INTERRUPT_DELAY;
	/* Enable histogram interrupt mode */
	dpstguard |= DPST_GUARD_HIST_INT_EN;
	intel_de_write(dev_priv, DPST_GUARD(pipe), dpstguard);
	/* Clear pending interrupts has to be done on seperate write */
	dpstguard = intel_de_read(dev_priv, DPST_GUARD(pipe));
	dpstguard |= DPST_GUARD_HIST_INT_STATUS_CLEAR;
	intel_de_write(dev_priv, DPST_GUARD(pipe), dpstguard);

	global_hist->enable = true;

	return 0;
}

static int intel_global_hist_disable(struct drm_i915_private *dev_priv, enum pipe pipe)
{
	struct intel_global_hist *global_hist;
	struct intel_crtc *intel_crtc;
	uint32_t dpstctl;
	uint32_t dpstguard;

	global_hist = dev_priv->global_hist[pipe];
	if (!global_hist) {
		DRM_ERROR("GLOBAL_HIST broken, cannot disable\n");
		return -EINVAL;
	}
	intel_crtc = to_intel_crtc(drm_crtc_from_index(&dev_priv->drm, pipe));
	/* Pipe Dithering should be enabled with GLOBAL_HIST */
	intel_de_write(dev_priv, PIPEMISC(pipe),
			intel_de_read(dev_priv, PIPEMISC(pipe)) |
			PIPEMISC_DITHER_ENABLE);

	dpstguard = intel_de_read(dev_priv, DPST_GUARD(pipe));
	dpstguard &= ~DPST_GUARD_HIST_INT_EN;
	/* Clear pending interrupts */
	dpstguard &= ~DPST_GUARD_HIST_INT_STATUS_CLEAR;
	intel_de_write(dev_priv, DPST_GUARD(pipe), dpstguard);
	/* disable DPST_CTL Histogram mode */
	dpstctl = intel_de_read(dev_priv, DPST_CTL(pipe));
	dpstctl &= ~DPST_CTL_IE_HIST_ENABLE;
	intel_de_write(dev_priv, DPST_CTL(pipe), dpstctl);

	cancel_delayed_work(&global_hist->handle_global_hist_int_work);
	global_hist->enable = false;
	intel_crtc->config->global_hist_en = false;

	return 0;
}

int intel_global_hist_update(struct drm_i915_private *dev_priv, enum pipe pipe, bool enable)
{
	struct intel_global_hist *global_hist;

	global_hist = dev_priv->global_hist[pipe];
	if (!global_hist) {
		DRM_ERROR("GLOBAL_HIST broken, returning\n");
		return 0;
	}

	if (!global_hist->can_enable) {
		DRM_ERROR("GLOBAL_HIST not supported, compute config failed\n");
		return 0;
	}

	if (enable)
		return intel_global_hist_enable(dev_priv, pipe);
	else
		return intel_global_hist_disable(dev_priv, pipe);
}

int intel_global_hist_set_iet_lut(struct drm_i915_private *dev_priv,
		enum pipe pipe, u32 *data)
{
	struct intel_global_hist *global_hist;
	uint32_t dpstctl;
	int ret = 0, i = 0;

	global_hist = dev_priv->global_hist[pipe];
	if (!global_hist) {
		DRM_ERROR("GLOBAL_HIST not supported\n");
		return -EINVAL;
	}
	dpstctl = intel_de_read(dev_priv, DPST_CTL(pipe));
	/* Set DPST_CTL Bin Reg function select to IE */
	dpstctl &= DPST_CTL_BIN_FUN_SEL_IE;
	/* Set DPST_CTL Bin Register Index to 0 */
	dpstctl &= DPST_CTL_BIN_REG_INDEX;
	intel_de_write(dev_priv, DPST_CTL(pipe), dpstctl);
	for (i = 0; i < GLOBAL_HIST_IET_LENGTH; i++) {
		intel_de_write(dev_priv, DPST_BIN(pipe), data[i] |
				intel_de_read(dev_priv, DPST_BIN(pipe)));
		drm_dbg_atomic(&dev_priv->drm, "iet_lut[%d]=%x\n", i, data[i]);
	}
	dpstctl = intel_de_read(dev_priv, DPST_CTL(pipe));
	dpstctl |= DPST_IE_MODE_MULTIPLICATIVE;
	dpstctl |= DPST_CTL_IE_MODI_TABLE_EN;
	intel_de_write(dev_priv, DPST_CTL(pipe), dpstctl);
	/* Once IE is applied, change DPST CTL to TC */
	dpstctl = intel_de_read(dev_priv, DPST_CTL(pipe));
	dpstctl &= DPST_CTL_BIN_FUN_SEL_TC;
	intel_de_write(dev_priv, DPST_CTL(pipe), dpstctl);

	return ret;
}

void intel_global_hist_deinit(struct drm_i915_private *dev_priv)
{
	struct intel_global_hist *global_hist = dev_priv->global_hist[idx--];

	cancel_delayed_work(&global_hist->handle_global_hist_int_work);
	destroy_workqueue(global_hist->wq);
	kfree(global_hist);
}

int intel_global_hist_init(struct drm_i915_private *dev_priv)
{
	struct intel_global_hist *global_hist;

	/* Allocate global_hist internal struct */
	global_hist = kzalloc(sizeof(*global_hist), GFP_KERNEL);
	if (unlikely(!global_hist)) {
		DRM_ERROR("Failed to allocate GLOBAL_HIST event\n");
		kfree(global_hist);
		return -ENOMEM;
	}
	global_hist->pipe = -1;
	global_hist->can_enable = false;
	dev_priv->global_hist[idx++] = global_hist;
	global_hist->wq = alloc_ordered_workqueue("global_hist_wq",
						 WQ_MEM_RECLAIM);
	if (global_hist->wq == NULL) {
		DRM_ERROR("failed to create work queue\n");
		kfree(global_hist);
		return -ENOMEM;
	}
	INIT_DEFERRABLE_WORK(&global_hist->handle_global_hist_int_work,
		intel_global_hist_handle_int_work);

	global_hist->i915 = dev_priv;

	return 0;
}
