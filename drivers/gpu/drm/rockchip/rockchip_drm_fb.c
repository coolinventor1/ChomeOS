/*
 *
 * Copyright (C) Fuzhou Rockchip Electronics Co.Ltd
 * Author:mark yao <mark.yao@rock-chips.com>
 *
 * based on exynos_drm_fb.c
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

#include <drm/drmP.h>
#include <drm/drm_crtc.h>
#include <drm/drm_crtc_helper.h>
#include <drm/drm_fb_cma_helper.h>
#include <drm/drm_fb_helper.h>

#include <uapi/drm/rockchip_drm.h>

#include "rockchip_drm_drv.h"
#include "rockchip_drm_fb.h"
#include "rockchip_drm_fbdev.h"
#include "rockchip_drm_gem.h"

#define to_rockchip_fb(x) container_of(x, struct rockchip_drm_fb, fb)

/*
 * rockchip specific framebuffer structure.
 *
 * @fb: drm framebuffer obejct.
 * @buf_cnt: a buffer count to drm framebuffer.
 * @rockchip_gem_obj: array of rockchip specific
 *                    gem object containing a gem object.
 */
struct rockchip_drm_fb {
	struct drm_framebuffer fb;
	unsigned int buf_cnt;
	struct rockchip_drm_gem_obj *rockchip_gem_obj[MAX_FB_BUFFER];
};

static void rockchip_drm_fb_destroy(struct drm_framebuffer *fb)
{
	struct rockchip_drm_fb *rockchip_fb = to_rockchip_fb(fb);
	unsigned int i;

	drm_framebuffer_cleanup(fb);

	for (i = 0; i < ARRAY_SIZE(rockchip_fb->rockchip_gem_obj); i++) {
		struct drm_gem_object *obj;

		if (rockchip_fb->rockchip_gem_obj[i] == NULL)
			continue;

		obj = &rockchip_fb->rockchip_gem_obj[i]->base;
		drm_gem_object_unreference_unlocked(obj);
	}

	kfree(rockchip_fb);
}

static int rockchip_drm_fb_create_handle(struct drm_framebuffer *fb,
					 struct drm_file *file_priv,
					 unsigned int *handle)
{
	struct rockchip_drm_fb *rockchip_fb = to_rockchip_fb(fb);

	/* This fb should have only one gem object. */
	if (WARN_ON(rockchip_fb->buf_cnt != 1))
		return -EINVAL;

	return drm_gem_handle_create(file_priv,
				     &rockchip_fb->rockchip_gem_obj[0]->base,
				     handle);
}

static int rockchip_drm_fb_dirty(struct drm_framebuffer *fb,
				 struct drm_file *file_priv, unsigned flags,
				 unsigned color, struct drm_clip_rect *clips,
				 unsigned num_clips)
{
	/* TODO */

	return 0;
}

static struct drm_framebuffer_funcs rockchip_drm_fb_funcs = {
	.destroy = rockchip_drm_fb_destroy,
	.create_handle = rockchip_drm_fb_create_handle,
	.dirty = rockchip_drm_fb_dirty,
};

unsigned int rockchip_drm_fb_get_buf_cnt(struct drm_framebuffer *fb)
{
	struct rockchip_drm_fb *rockchip_fb = to_rockchip_fb(fb);

	return rockchip_fb->buf_cnt;
}

struct drm_framebuffer *
rockchip_drm_framebuffer_init(struct drm_device *dev,
			      struct drm_mode_fb_cmd2 *mode_cmd,
			      struct drm_gem_object *obj)
{
	struct rockchip_drm_fb *rockchip_fb;
	struct rockchip_drm_gem_obj *rockchip_gem_obj;
	int ret;

	rockchip_gem_obj = to_rockchip_gem_obj(obj);

	rockchip_fb = kzalloc(sizeof(*rockchip_fb), GFP_KERNEL);
	if (!rockchip_fb)
		return ERR_PTR(-ENOMEM);

	drm_helper_mode_fill_fb_struct(&rockchip_fb->fb, mode_cmd);
	rockchip_fb->rockchip_gem_obj[0] = rockchip_gem_obj;
	rockchip_fb->buf_cnt = 1;

	ret = drm_framebuffer_init(dev, &rockchip_fb->fb,
				   &rockchip_drm_fb_funcs);
	if (ret) {
		DRM_ERROR("failed to initialize framebuffer\n");
		return ERR_PTR(ret);
	}

	return &rockchip_fb->fb;
}

static struct drm_framebuffer *
rockchip_user_fb_create(struct drm_device *dev, struct drm_file *file_priv,
			struct drm_mode_fb_cmd2 *mode_cmd)
{
	return drm_fb_cma_create(dev, file_priv, mode_cmd);
}

static const struct drm_mode_config_funcs rockchip_drm_mode_config_funcs = {
	.fb_create = rockchip_user_fb_create,
};

void rockchip_drm_mode_config_init(struct drm_device *dev)
{
	dev->mode_config.min_width = 0;
	dev->mode_config.min_height = 0;

	/*
	 * set max width and height as default value(4096x4096).
	 * this value would be used to check framebuffer size limitation
	 * at drm_mode_addfb().
	 */
	dev->mode_config.max_width = 4096;
	dev->mode_config.max_height = 4096;

	dev->mode_config.funcs = &rockchip_drm_mode_config_funcs;
}
