/*
 * Copyright (c) 2015 MediaTek Inc.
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
#include <drm/drm_gem.h>
#include <drm/drm_crtc_helper.h>
#include <drm/drm_plane_helper.h>
#include <drm/drm_atomic.h>
#include <drm/drm_atomic_helper.h>
#include <linux/dma-buf.h>
#include <linux/reservation.h>

#include "mediatek_drm_drv.h"
#include "mediatek_drm_crtc.h"
#include "mediatek_drm_fb.h"
#include "mediatek_drm_gem.h"
#include "mediatek_drm_plane.h"


void mtk_crtc_finish_page_flip(struct mtk_drm_crtc *mtk_crtc)
{
	struct drm_device *dev = mtk_crtc->base.dev;

	drm_send_vblank_event(dev, mtk_crtc->event->pipe, mtk_crtc->event);
	drm_crtc_vblank_put(&mtk_crtc->base);
	mtk_crtc->event = NULL;
}

static void mediatek_drm_crtc_pending_ovl_config(struct mtk_drm_crtc *mtk_crtc,
		bool enable, dma_addr_t addr)
{
	if (mtk_crtc->ops && mtk_crtc->ops->ovl_layer_config)
		mtk_crtc->ops->ovl_layer_config(mtk_crtc, enable, addr);
}

static void mediatek_drm_crtc_pending_ovl_cursor_config(
		struct mtk_drm_crtc *mtk_crtc, bool enable, dma_addr_t addr)
{
	if (mtk_crtc->ops && mtk_crtc->ops->ovl_layer_config_cursor)
		mtk_crtc->ops->ovl_layer_config_cursor(mtk_crtc, enable, addr);
}

static void mtk_drm_crtc_destroy(struct drm_crtc *crtc)
{
	drm_crtc_cleanup(crtc);
}

static void mtk_drm_crtc_prepare(struct drm_crtc *crtc)
{
	/* drm framework doesn't check NULL. */
}

static void mtk_drm_crtc_commit(struct drm_crtc *crtc)
{
	/*
	 * when set_crtc is requested from user or at booting time,
	 * crtc->commit would be called without dpms call so if dpms is
	 * no power on then crtc->dpms should be called
	 * with DRM_MODE_DPMS_ON for the hardware power to be on.
	 */
}

static bool mtk_drm_crtc_mode_fixup(struct drm_crtc *crtc,
		const struct drm_display_mode *mode,
		struct drm_display_mode *adjusted_mode)
{
	/* drm framework doesn't check NULL */
	return true;
}

static void mtk_drm_crtc_mode_set_nofb(struct drm_crtc *crtc)
{
	struct mtk_drm_crtc *mtk_crtc = to_mtk_crtc(crtc);

	if (WARN_ON(!crtc->state))
		return;

	mediatek_drm_crtc_pending_ovl_config(mtk_crtc, false,
		0);
}

int mtk_drm_crtc_enable_vblank(struct drm_device *drm, int pipe)
{
	struct mtk_drm_private *priv =
		(struct mtk_drm_private *)drm->dev_private;
	struct mtk_drm_crtc *mtk_crtc;

	if (pipe >= MAX_CRTC || pipe < 0) {
		DRM_ERROR(" - %s: invalid crtc (%d)\n", __func__, pipe);
		return -EINVAL;
	}

	mtk_crtc = to_mtk_crtc(priv->crtc[pipe]);

	if (mtk_crtc->ops->enable_vblank)
		mtk_crtc->ops->enable_vblank(mtk_crtc);

	return 0;
}

void mtk_drm_crtc_disable_vblank(struct drm_device *drm, int pipe)
{
	struct mtk_drm_private *priv =
		(struct mtk_drm_private *)drm->dev_private;
	struct mtk_drm_crtc *mtk_crtc;

	if (pipe >= MAX_CRTC || pipe < 0) {
		DRM_ERROR(" - %s: invalid crtc (%d)\n", __func__, pipe);
		return;
	}

	mtk_crtc = to_mtk_crtc(priv->crtc[pipe]);
	if (mtk_crtc->ops->disable_vblank)
		mtk_crtc->ops->disable_vblank(mtk_crtc);
}

static void mtk_drm_crtc_disable(struct drm_crtc *crtc)
{
	struct mtk_drm_crtc *mtk_crtc = to_mtk_crtc(crtc);

	DRM_INFO("mtk_drm_crtc_disable %d\n", crtc->base.id);

	mediatek_drm_crtc_pending_ovl_config(mtk_crtc, false, 0);
	mediatek_drm_crtc_pending_ovl_cursor_config(mtk_crtc, false, 0);
}

static void mtk_crtc_atomic_begin(struct drm_crtc *crtc)
{
	struct drm_crtc_state *state = crtc->state;
	struct mtk_drm_crtc *mtk_crtc = to_mtk_crtc(crtc);

	if (state->event) {
		state->event->pipe = drm_crtc_index(crtc);
		WARN_ON(drm_crtc_vblank_get(crtc) != 0);
		mtk_crtc->event = state->event;
		state->event = NULL;
	}
}

static void mtk_crtc_atomic_flush(struct drm_crtc *crtc)
{
	struct mtk_drm_crtc *mtk_crtc = to_mtk_crtc(crtc);

	if (mtk_crtc->ops->crtc_commit)
		mtk_crtc->ops->crtc_commit(mtk_crtc);
}

static const struct drm_crtc_funcs mediatek_crtc_funcs = {
	.set_config		= drm_atomic_helper_set_config,
	.page_flip		= drm_atomic_helper_page_flip,
	.destroy		= mtk_drm_crtc_destroy,
	.reset			= drm_atomic_helper_crtc_reset,
	.atomic_duplicate_state = drm_atomic_helper_crtc_duplicate_state,
	.atomic_destroy_state = drm_atomic_helper_crtc_destroy_state,
};

static struct drm_crtc_helper_funcs mediatek_crtc_helper_funcs = {
	.prepare	= mtk_drm_crtc_prepare,
	.commit		= mtk_drm_crtc_commit,
	.mode_fixup	= mtk_drm_crtc_mode_fixup,
	.mode_set	= drm_helper_crtc_mode_set,
	.mode_set_nofb  = mtk_drm_crtc_mode_set_nofb,
	.disable	= mtk_drm_crtc_disable,
	.atomic_begin	= mtk_crtc_atomic_begin,
	.atomic_flush	= mtk_crtc_atomic_flush,
};

struct mtk_drm_crtc *mtk_drm_crtc_create(
	struct drm_device *drm_dev, struct drm_plane *primary, int pipe,
	const struct mediatek_drm_crtc_ops *ops,
	void *ctx)
{
	struct mtk_drm_private *priv = drm_dev->dev_private;
	struct mtk_drm_crtc *mtk_crtc;
	int ret;

	mtk_crtc = kzalloc(sizeof(*mtk_crtc), GFP_KERNEL);
	if (!mtk_crtc) {
		DRM_ERROR("failed to allocate mtk crtc\n");
		return ERR_PTR(-ENOMEM);
	}

	mtk_crtc->pipe = pipe;
	mtk_crtc->ops = ops;
	mtk_crtc->ctx = ctx;

	priv->crtc[pipe] = &mtk_crtc->base;

	ret = drm_crtc_init_with_planes(drm_dev, &mtk_crtc->base, primary, NULL,
		&mediatek_crtc_funcs);
	if (ret)
		goto err;

	drm_crtc_helper_add(&mtk_crtc->base, &mediatek_crtc_helper_funcs);

	return mtk_crtc;
err:
	kfree(mtk_crtc);
	return ERR_PTR(ret);
}

