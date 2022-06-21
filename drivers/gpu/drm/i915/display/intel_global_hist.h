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

#ifndef __INTEL_GLOBAL_HIST_H__
#define __INTEL_GLOBAL_HIST_H__

#include <drm/drm_device.h>
#include <drm/drm_file.h>
#include "intel_display.h"
#include "../i915_reg.h"

#define INTEL_GLOBAL_HISTOGRAM_PIPEA	0x90000000
#define INTEL_GLOBAL_HISTOGRAM_PIPEB	0x90000002
#define INTEL_GLOBAL_HISTOGRAM_PIPEC	0x90000004
#define INTEL_GLOBAL_HISTOGRAM_PIPED	0x90000006
#define INTEL_GLOBAL_HISTOGRAM_EVENT(pipe)	_PIPE(pipe, \
						INTEL_GLOBAL_HISTOGRAM_PIPEA, \
						INTEL_GLOBAL_HISTOGRAM_PIPEB)

#define GLOBAL_HIST_BIN_COUNT			32
#define GLOBAL_HIST_IET_LENGTH			33

#define GLOBAL_HIST_GUARDBAND_THRESHOLD_DEFAULT 300    // 3.0% of the pipe's current pixel count.
#define GLOBAL_HIST_GUARDBAND_PRECISION_FACTOR 10000   // Precision factor for threshold guardband.
#define GLOBAL_HIST_DEFAULT_GUARDBAND_DELAY 0x04

enum intel_global_hist_status {
	INTEL_GLOBAL_HIST_ENABLE,
	INTEL_GLOBAL_HIST_DISABLE,
};

enum intel_global_histogram {
	INTEL_GLOBAL_HISTOGRAM,
};

enum intel_global_hist_lut {
	INTEL_GLOBAL_HIST_PIXEL_FACTOR,
};

struct intel_global_hist {
	struct drm_i915_private *i915;
	struct workqueue_struct *wq;
	struct delayed_work handle_global_hist_int_work;
	bool enable;
	bool has_pwm;
	bool can_enable;
	enum pipe pipe;
	u32 bindata[GLOBAL_HIST_BIN_COUNT];
};

int intel_global_hist_compute_config(struct drm_i915_private *dev_priv, enum pipe pipe);
void intel_global_hist_irq_handler(struct drm_i915_private *dev_priv, enum pipe pipe);
int intel_global_hist_update(struct drm_i915_private *i915, enum pipe pipe, bool enable);
int intel_global_hist_set_iet_lut(struct drm_i915_private *dev_priv,
		enum pipe pipe, u32 *data);
int intel_global_hist_init(struct drm_i915_private *dev_priv);
void intel_global_hist_deinit(struct drm_i915_private *dev_priv);

#endif /* __INTEL_GLOBAL_HIST_H__ */
