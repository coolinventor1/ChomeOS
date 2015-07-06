/*
 * Copyright (c) 2015 MediaTek Inc.
 * Author: CK Hu <ck.hu@mediatek.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include <drm/drmP.h>
#include <drm/drm_atomic.h>
#include <drm/drm_atomic_helper.h>
#include <drm/drm_plane_helper.h>
#include <linux/dma-buf.h>
#include <linux/reservation.h>

#include "mediatek_drm_crtc.h"
#include "mediatek_drm_ddp_comp.h"
#include "mediatek_drm_drv.h"
#include "mediatek_drm_fb.h"
#include "mediatek_drm_gem.h"
#include "mediatek_drm_plane.h"

static const uint32_t formats[] = {
	DRM_FORMAT_XRGB8888,
	DRM_FORMAT_ARGB8888,
};

void mtk_plane_finish_page_flip(struct mtk_drm_crtc *mtk_crtc)
{
	struct drm_device *dev = mtk_crtc->base.dev;

	drm_send_vblank_event(dev, mtk_crtc->event->pipe, mtk_crtc->event);
	drm_crtc_vblank_put(&mtk_crtc->base);
	mtk_crtc->event = NULL;
}

static const struct drm_plane_funcs mtk_plane_funcs = {
	.update_plane = drm_atomic_helper_update_plane,
	.disable_plane = drm_atomic_helper_disable_plane,
	.destroy = drm_plane_cleanup,
	.reset = drm_atomic_helper_plane_reset,
	.atomic_duplicate_state = drm_atomic_helper_plane_duplicate_state,
	.atomic_destroy_state = drm_atomic_helper_plane_destroy_state,
};

static int mtk_plane_atomic_check(struct drm_plane *plane,
		struct drm_plane_state *state)
{
	struct drm_framebuffer *fb = state->fb;
	struct mtk_drm_plane *mtk_plane = to_mtk_plane(plane);
	struct drm_crtc_state *crtc_state;
	bool visible;
	int ret;
	struct drm_rect dest = {
		.x1 = state->crtc_x,
		.y1 = state->crtc_y,
		.x2 = state->crtc_x + state->crtc_w,
		.y2 = state->crtc_y + state->crtc_h,
	};
	struct drm_rect src = {
		/* 16.16 fixed point */
		.x1 = state->src_x,
		.y1 = state->src_y,
		.x2 = state->src_x + state->src_w,
		.y2 = state->src_y + state->src_h,
	};
	struct drm_rect clip = { 0, };

	if (!fb)
		return 0;

	if (!mtk_fb_get_gem_obj(fb, 0)) {
		DRM_DEBUG_KMS("buffer is null\n");
		return -EFAULT;
	}

	if (state->crtc) {
		crtc_state = drm_atomic_get_crtc_state(state->state,
						       state->crtc);
		if (IS_ERR(crtc_state))
			return PTR_ERR(crtc_state);

		clip.x2 = crtc_state->mode.hdisplay;
		clip.y2 = crtc_state->mode.vdisplay;

		ret = drm_plane_helper_check_update(plane, state->crtc, fb,
						    &src, &dest, &clip,
						    DRM_PLANE_HELPER_NO_SCALING,
						    DRM_PLANE_HELPER_NO_SCALING,
						    true, true, &visible);
		if (ret)
			return ret;
	}

	if (!visible)
		return 0;

	mtk_plane->disp_size = (dest.y2 - dest.y1) << 16 | (dest.x2 - dest.x1);

	return 0;
}

static void mtk_plane_atomic_update(struct drm_plane *plane,
		struct drm_plane_state *old_state)
{
	struct drm_plane_state *state = plane->state;
	struct drm_gem_object *gem_obj;
	struct mtk_drm_crtc *mtk_crtc;
	struct mtk_drm_plane *mtk_plane = to_mtk_plane(plane);

	if (!state->crtc)
		return;

	mtk_crtc = to_mtk_crtc(state->crtc);

	if (plane->fb)
		drm_framebuffer_unreference(plane->fb);
	if (state->fb)
		drm_framebuffer_reference(state->fb);
	plane->fb = state->fb;

	gem_obj = mtk_fb_get_gem_obj(state->fb, 0);
	mtk_crtc->flip_obj = to_mtk_gem_obj(gem_obj);
	mtk_crtc->plane_idx = mtk_plane->idx;

	if (mtk_crtc->flip_obj && mtk_crtc->ops && mtk_crtc->ops->plane_config)
		mtk_crtc->ops->plane_config(mtk_crtc, true,
				mtk_crtc->flip_obj->dma_addr);
}

static void mtk_plane_atomic_disable(struct drm_plane *plane,
		struct drm_plane_state *old_state)
{
	struct mtk_drm_crtc *mtk_crtc = to_mtk_crtc(old_state->crtc);
	unsigned int i;

	if (!old_state->crtc)
		return;

	if (mtk_crtc && mtk_crtc->ops->plane_config)
		for (i= 0; i < OVL_LAYER_NR; i++)
			mtk_crtc->ops->plane_config(mtk_crtc, i, false, 0);
}

static const struct drm_plane_helper_funcs mtk_plane_helper_funcs = {
	.atomic_check = mtk_plane_atomic_check,
	.atomic_update = mtk_plane_atomic_update,
	.atomic_disable = mtk_plane_atomic_disable,
};

static void mtk_plane_attach_zpos_property(struct drm_plane *plane,
		unsigned int zpos, unsigned int max_plane)
{
	struct drm_device *dev = plane->dev;
	struct mtk_drm_private *dev_priv = dev->dev_private;
	struct drm_property *prop;

	prop = dev_priv->plane_zpos_property;
	if (!prop) {
		prop = drm_property_create_range(dev, DRM_MODE_PROP_IMMUTABLE,
						 "zpos", 0, max_plane - 1);
		if (!prop)
			return;

		dev_priv->plane_zpos_property = prop;
	}

	drm_object_attach_property(&plane->base, prop, zpos);
}

int mtk_plane_init(struct drm_device *dev, struct mtk_drm_plane *mtk_plane,
		   unsigned long possible_crtcs, enum drm_plane_type type,
		   unsigned int zpos, unsigned int max_plane)
{
	int err;

	err = drm_universal_plane_init(dev, &mtk_plane->base, possible_crtcs,
			&mtk_plane_funcs, formats, ARRAY_SIZE(formats), type);

	if (err) {
		DRM_ERROR("failed to initialize plane\n");
		return err;
	}

	drm_plane_helper_add(&mtk_plane->base, &mtk_plane_helper_funcs);
	mtk_plane->idx = zpos;

	if (type == DRM_PLANE_TYPE_OVERLAY)
		mtk_plane_attach_zpos_property(&mtk_plane->base,
				zpos, max_plane);

	return 0;
}

