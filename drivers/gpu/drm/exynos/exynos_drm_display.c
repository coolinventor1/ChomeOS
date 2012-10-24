/*
 * Copyright (C) 2012 Google, Inc.
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include "drmP.h"

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/pm_runtime.h>

#include <drm/exynos_drm.h>

#include "exynos_drm_drv.h"
#include "exynos_drm_display.h"

void exynos_display_mode_fixup(struct exynos_drm_display *display,
	struct drm_connector *connector,
	struct drm_display_mode *mode,
	struct drm_display_mode *adjusted_mode)
{
	if (display->panel_ops->mode_fixup)
		display->panel_ops->mode_fixup(display->panel_ctx,
				connector, mode, adjusted_mode);
}

void exynos_display_encoder_mode_set(struct exynos_drm_display *display,
		struct drm_display_mode *mode)
{
	if (display->panel_ops->mode_set)
		display->panel_ops->mode_set(display->panel_ctx, mode);
}

void exynos_display_crtc_mode_set(struct exynos_drm_display *display,
		struct exynos_drm_overlay *overlay)
{
	if (display->controller_ops->mode_set)
		display->controller_ops->mode_set(display->controller_ctx,
				overlay);
}

void exynos_display_commit(struct exynos_drm_display *display)
{
	if (display->panel_ops->commit)
		display->panel_ops->commit(display->panel_ctx);
}

void exynos_display_apply(struct exynos_drm_display *display)
{
	if (display->controller_ops->apply)
		display->controller_ops->apply(display->controller_ctx);

	if (display->panel_ops->apply)
		display->panel_ops->apply(display->panel_ctx);
}

void exynos_display_get_max_res(struct exynos_drm_display *display,
		unsigned int *width, unsigned int *height)
{
	if (display->panel_ops->get_max_res)
		display->panel_ops->get_max_res(display->panel_ctx, width,
				height);
}

void exynos_display_plane_commit(struct exynos_drm_display *display, int zpos)
{
	if (display->controller_ops->win_commit)
		display->controller_ops->win_commit(display->controller_ctx,
				zpos);
}

int exynos_display_enable_vblank(struct exynos_drm_display *display)
{
	/* TODO(seanpaul): Fix the pipe interaction here */
	if (display->controller_ops->enable_vblank)
		return display->controller_ops->enable_vblank(
				display->controller_ctx, display->pipe);

	return -ENOENT;
}

void exynos_display_disable_vblank(struct exynos_drm_display *display)
{
	if (display->controller_ops->disable_vblank)
		display->controller_ops->disable_vblank(
				display->controller_ctx);
}

void exynos_display_page_flip(struct exynos_drm_display *display,
	struct exynos_drm_overlay *overlay)
{
	if (display->controller_ops->page_flip)
		display->controller_ops->page_flip(display->controller_ctx,
				overlay);
}

void exynos_display_disable(struct exynos_drm_display *display, int zpos)
{
	if (display->controller_ops->win_disable)
		display->controller_ops->win_disable(display->controller_ctx,
				zpos);
}

bool exynos_display_is_connected(struct exynos_drm_display *display)
{
	if (display->panel_ops->is_connected)
		return display->panel_ops->is_connected(display->panel_ctx);

	return false;
}

int exynos_display_get_edid(struct exynos_drm_display *display,
		struct drm_connector *connector, u8 *edid, int len)
{
	if (display->panel_ops->get_edid)
		return display->panel_ops->get_edid(display->panel_ctx,
				connector, edid, len);

	return -ENOENT;
}

struct exynos_drm_panel_info *exynos_display_get_panel(
		struct exynos_drm_display *display)
{
	if (display->controller_ops->get_panel)
		return display->controller_ops->get_panel(
				display->controller_ctx);

	return NULL;
}

int exynos_display_check_timing(struct exynos_drm_display *display,
		void *timing)
{
	if (display->panel_ops->check_timing)
		return display->panel_ops->check_timing(display->panel_ctx,
				timing);

	return -ENOENT;
}

int exynos_display_power(struct exynos_drm_display *display, int mode)
{
	/* We want to make sure we order things correctly here. When turning on,
	 * start the controller, then the panel. When turning off, do the
	 * reverse.
	 */
	switch (mode) {
	case DRM_MODE_DPMS_ON:
		if (display->controller_ops->power)
			display->controller_ops->power(display->controller_ctx,
					mode);

		if (display->panel_ops->power)
			display->panel_ops->power(display->panel_ctx, mode);
		break;
	case DRM_MODE_DPMS_STANDBY:
	case DRM_MODE_DPMS_SUSPEND:
	case DRM_MODE_DPMS_OFF:
		if (display->panel_ops->power)
			display->panel_ops->power(display->panel_ctx, mode);

		if (display->controller_ops->power)
			display->controller_ops->power(display->controller_ctx,
					mode);
		break;
	default:
		DRM_ERROR("Unknown dpms mode: %d\n", mode);
		break;
	}

	return 0;
}

void exynos_display_dpms(struct exynos_drm_display *display, int mode)
{
	/* We want to make sure we order things correctly here. When turning on,
	 * start the controller, then the panel. When turning off, do the
	 * reverse.
	 */
	switch (mode) {
	case DRM_MODE_DPMS_ON:
		if (display->controller_ops->dpms)
			display->controller_ops->dpms(display->controller_ctx,
					mode);

		if (display->panel_ops->dpms)
			display->panel_ops->dpms(display->panel_ctx, mode);
		break;
	case DRM_MODE_DPMS_STANDBY:
	case DRM_MODE_DPMS_SUSPEND:
	case DRM_MODE_DPMS_OFF:
		if (display->panel_ops->dpms)
			display->panel_ops->dpms(display->panel_ctx, mode);

		if (display->controller_ops->dpms)
			display->controller_ops->dpms(display->controller_ctx,
					mode);
		break;
	default:
		DRM_ERROR("Unknown dpms mode: %d\n", mode);
		break;
	}
}

static int display_subdrv_probe(struct drm_device *drm_dev,
		struct exynos_drm_subdrv *subdrv)
{
	struct exynos_drm_display *display = subdrv->display;
	int ret;

	if (!display->controller_ops || !display->panel_ops) {
		DRM_ERROR("Display is missing ops, co=%p po=%p\n",
				display->controller_ops, display->panel_ops);
		return -ENOENT;
	}

	if (display->controller_ops->subdrv_probe) {
		ret = display->controller_ops->subdrv_probe(
				display->controller_ctx, drm_dev);
		if (ret)
			return ret;
	}

	if (display->panel_ops->subdrv_probe) {
		ret = display->panel_ops->subdrv_probe(display->panel_ctx,
				drm_dev);
		if (ret)
			return ret;
	}

	return 0;
}

int exynos_display_init(struct exynos_drm_display *display,
		enum exynos_drm_display_type type)
{
	struct exynos_drm_subdrv *subdrv;

	subdrv = kzalloc(sizeof(*subdrv), GFP_KERNEL);
	if (!subdrv) {
		DRM_ERROR("Failed to allocate display subdrv\n");
		return -ENOMEM;
	}

	display->display_type = type;
	display->pipe = -1;
	display->subdrv = subdrv;

	subdrv->probe = display_subdrv_probe;
	subdrv->display = display;
	exynos_drm_subdrv_register(subdrv);

	return 0;
}

void exynos_display_remove(struct exynos_drm_display *display)
{
	exynos_drm_subdrv_unregister(display->subdrv);
	kfree(display->subdrv);
}
