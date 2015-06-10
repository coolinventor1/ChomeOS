/*
 * Copyright (C) Fuzhou Rockchip Electronics Co.Ltd
 * Author:Mark Yao <mark.yao@rock-chips.com>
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

#include <linux/kernel.h>
#include <linux/completion.h>
#include <linux/dma-buf.h>
#include <linux/fence.h>
#include <drm/drm.h>
#include <drm/drmP.h>
#include <drm/drm_atomic_helper.h>
#include <drm/drm_fb_helper.h>
#include <drm/drm_crtc_helper.h>
#include <drm/drm_sync_helper.h>

#include "rockchip_drm_drv.h"
#include "rockchip_drm_gem.h"

#define to_rockchip_fb(x) container_of(x, struct rockchip_drm_fb, fb)

struct rockchip_drm_fb {
	struct drm_framebuffer fb;
	struct drm_gem_object *obj[ROCKCHIP_MAX_FB_BUFFER];
};

struct rockchip_atomic_commit {
	struct drm_atomic_state *state;
#ifdef CONFIG_DRM_DMA_SYNC
	struct completion rcb_complete;
	atomic_t pending_resv;
#endif
};

struct drm_gem_object *rockchip_fb_get_gem_obj(struct drm_framebuffer *fb,
					       unsigned int plane)
{
	struct rockchip_drm_fb *rk_fb = to_rockchip_fb(fb);

	if (plane >= ROCKCHIP_MAX_FB_BUFFER)
		return NULL;

	return rk_fb->obj[plane];
}

static void rockchip_drm_fb_destroy(struct drm_framebuffer *fb)
{
	struct rockchip_drm_fb *rockchip_fb = to_rockchip_fb(fb);
	struct drm_gem_object *obj;
	int i;

	for (i = 0; i < ROCKCHIP_MAX_FB_BUFFER; i++) {
		obj = rockchip_fb->obj[i];
		if (obj)
			drm_gem_object_unreference_unlocked(obj);
	}

	drm_framebuffer_cleanup(fb);
	kfree(rockchip_fb);
}

static int rockchip_drm_fb_create_handle(struct drm_framebuffer *fb,
					 struct drm_file *file_priv,
					 unsigned int *handle)
{
	struct rockchip_drm_fb *rockchip_fb = to_rockchip_fb(fb);

	return drm_gem_handle_create(file_priv,
				     rockchip_fb->obj[0], handle);
}

static struct drm_framebuffer_funcs rockchip_drm_fb_funcs = {
	.destroy	= rockchip_drm_fb_destroy,
	.create_handle	= rockchip_drm_fb_create_handle,
};

static struct rockchip_drm_fb *
rockchip_fb_alloc(struct drm_device *dev, struct drm_mode_fb_cmd2 *mode_cmd,
		  struct drm_gem_object **obj, unsigned int num_planes)
{
	struct rockchip_drm_fb *rockchip_fb;
	int ret;
	int i;

	rockchip_fb = kzalloc(sizeof(*rockchip_fb), GFP_KERNEL);
	if (!rockchip_fb)
		return ERR_PTR(-ENOMEM);

	drm_helper_mode_fill_fb_struct(&rockchip_fb->fb, mode_cmd);

	for (i = 0; i < num_planes; i++)
		rockchip_fb->obj[i] = obj[i];

	ret = drm_framebuffer_init(dev, &rockchip_fb->fb,
				   &rockchip_drm_fb_funcs);
	if (ret) {
		dev_err(dev->dev, "Failed to initialize framebuffer: %d\n",
			ret);
		kfree(rockchip_fb);
		return ERR_PTR(ret);
	}

	return rockchip_fb;
}

static struct drm_framebuffer *
rockchip_user_fb_create(struct drm_device *dev, struct drm_file *file_priv,
			struct drm_mode_fb_cmd2 *mode_cmd)
{
	struct rockchip_drm_fb *rockchip_fb;
	struct drm_gem_object *objs[ROCKCHIP_MAX_FB_BUFFER];
	struct drm_gem_object *obj;
	unsigned int hsub;
	unsigned int vsub;
	int num_planes;
	int ret;
	int i;

	hsub = drm_format_horz_chroma_subsampling(mode_cmd->pixel_format);
	vsub = drm_format_vert_chroma_subsampling(mode_cmd->pixel_format);
	num_planes = min(drm_format_num_planes(mode_cmd->pixel_format),
			 ROCKCHIP_MAX_FB_BUFFER);

	for (i = 0; i < num_planes; i++) {
		unsigned int width = mode_cmd->width / (i ? hsub : 1);
		unsigned int height = mode_cmd->height / (i ? vsub : 1);
		unsigned int min_size;

		obj = drm_gem_object_lookup(dev, file_priv,
					    mode_cmd->handles[i]);
		if (!obj) {
			dev_err(dev->dev, "Failed to lookup GEM object\n");
			ret = -ENXIO;
			goto err_gem_object_unreference;
		}

		min_size = (height - 1) * mode_cmd->pitches[i] +
			mode_cmd->offsets[i] +
			width * drm_format_plane_cpp(mode_cmd->pixel_format, i);

		if (obj->size < min_size) {
			drm_gem_object_unreference_unlocked(obj);
			ret = -EINVAL;
			goto err_gem_object_unreference;
		}
		objs[i] = obj;
	}

	rockchip_fb = rockchip_fb_alloc(dev, mode_cmd, objs, i);
	if (IS_ERR(rockchip_fb)) {
		ret = PTR_ERR(rockchip_fb);
		goto err_gem_object_unreference;
	}

	return &rockchip_fb->fb;

err_gem_object_unreference:
	for (i--; i >= 0; i--)
		drm_gem_object_unreference_unlocked(objs[i]);
	return ERR_PTR(ret);
}

static void rockchip_drm_output_poll_changed(struct drm_device *dev)
{
	struct rockchip_drm_private *private = dev->dev_private;
	struct drm_fb_helper *fb_helper = &private->fbdev_helper;

	drm_fb_helper_hotplug_event(fb_helper);
}

#ifdef CONFIG_DRM_DMA_SYNC
static void wait_for_reservations(struct rockchip_atomic_commit *commit)
{
	wait_for_completion(&commit->rcb_complete);
}

static void signal_fences(struct rockchip_drm_private *private,
			  struct drm_atomic_state *old_state)
{
	struct drm_device *dev = private->drm;
	int nplanes = dev->mode_config.num_total_plane;
	int i;

	for (i = 0; i < nplanes; i++) {
		struct vop_plane_state *plane_state;

		if (!old_state->planes[i])
			continue;

		plane_state = to_vop_plane_state(old_state->plane_states[i]);
		if (!plane_state->fence)
			continue;

		fence_signal(plane_state->fence);
		fence_put(plane_state->fence);
		plane_state->fence = NULL;
	}
}
#else
static void wait_for_reservations(struct rockchip_atomic_commit *commit) {}
static void signal_fences(struct rockchip_drm_private *private,
			  struct drm_atomic_state *old_state) {}
#endif

static void rockchip_drm_atomic_complete(struct rockchip_drm_private *private,
					 struct rockchip_atomic_commit *commit)
{
	struct drm_atomic_state *state = commit->state;
	struct drm_device *drm = private->drm;

	/*
	 * Everything below can be run asynchronously without the need to grab
	 * any modeset locks at all under one condition: It must be guaranteed
	 * that the asynchronous work has either been cancelled (if the driver
	 * supports it, which at least requires that the framebuffers get
	 * cleaned up with drm_atomic_helper_cleanup_planes()) or completed
	 * before the new state gets committed on the software side with
	 * drm_atomic_helper_swap_state().
	 *
	 * This scheme allows new atomic state updates to be prepared and
	 * checked in parallel to the asynchronous completion of the previous
	 * update. Which is important since compositors need to figure out the
	 * composition of the next frame right after having submitted the
	 * current layout.
	 */
	wait_for_reservations(commit);

	drm_atomic_helper_commit_modeset_disables(drm, state);
	drm_atomic_helper_commit_planes(drm, state);
	drm_atomic_helper_commit_modeset_enables(drm, state);

	complete(&private->commit_complete);

	drm_atomic_helper_wait_for_vblanks(drm, state);

	signal_fences(private, state);

	drm_atomic_helper_cleanup_planes(drm, state);
	drm_atomic_state_free(state);

	kfree(commit);
}

void rockchip_drm_atomic_work(struct work_struct *work)
{
	struct rockchip_drm_private *private = container_of(work,
				struct rockchip_drm_private, commit_work);

	rockchip_drm_atomic_complete(private, private->commit);
}

static void rockchip_drm_atomic_schedule(struct rockchip_drm_private *private,
					 struct rockchip_atomic_commit *commit)
{
	private->commit = commit;
	schedule_work(&private->commit_work);
}

#ifdef CONFIG_DRM_DMA_SYNC
static void rockchip_drm_atomic_commit_cb(struct drm_reservation_cb *rcb, void *params)
{
	struct rockchip_atomic_commit *commit = params;

	if (!atomic_dec_return(&commit->pending_resv))
		complete(&commit->rcb_complete);
}

static int rockchip_drm_init_plane_fence(struct rockchip_atomic_commit *commit,
					 struct drm_plane *plane,
					 struct drm_plane_state *plane_state,
					 struct reservation_object *resv)
{
	struct vop_plane_state *vop_state = to_vop_plane_state(plane_state);
	struct vop_win *vop_win = to_vop_win(plane);
	int ret;

	ww_mutex_lock(&resv->lock, NULL);

	ret = reservation_object_reserve_shared(resv);
	if (WARN_ON(ret < 0))
		goto err_mutex;

	vop_state->fence = drm_sw_fence_new(vop_win->fence_context,
				atomic_add_return(1, &vop_win->fence_seqno));
	if (WARN_ON(IS_ERR(vop_state->fence))) {
		ret = PTR_ERR(vop_state->fence);
		vop_state->fence = NULL;
		goto err_mutex;
	}

	drm_reservation_cb_init(&vop_state->rcb,
				rockchip_drm_atomic_commit_cb, commit);

	ret = drm_reservation_cb_add(&vop_state->rcb, resv, false);
	if (WARN_ON(ret < 0))
		goto err_fence;

	atomic_inc(&commit->pending_resv);
	drm_reservation_cb_done(&vop_state->rcb);
	reservation_object_add_shared_fence(resv, vop_state->fence);

	ww_mutex_unlock(&resv->lock);
	return 0;

err_fence:
	fence_put(vop_state->fence);
	vop_state->fence = NULL;
err_mutex:
	ww_mutex_unlock(&resv->lock);
	return ret;
}

static int rockchip_drm_atomic_get_fences(struct rockchip_drm_private *private,
					  struct rockchip_atomic_commit *commit)
{
	struct drm_atomic_state *state = commit->state;
	struct drm_device *dev = private->drm;
	int nplanes = dev->mode_config.num_total_plane;
	int ret;
	int i;

	init_completion(&commit->rcb_complete);
	atomic_set(&commit->pending_resv, 1);

	for (i = 0; i < nplanes; i++) {
		struct drm_plane *plane = state->planes[i];
		struct drm_plane_state *plane_state;
		struct drm_gem_object *obj;

		if (!plane)
			continue;

		plane_state = state->plane_states[i];
		if (!plane_state->fb)
			continue;

		obj = rockchip_fb_get_gem_obj(plane_state->fb, 0);
		if (WARN_ON(!obj))
			goto err_undo;

		if (!obj->dma_buf || !obj->dma_buf->resv)
			continue;

		ret = rockchip_drm_init_plane_fence(commit, plane, plane_state,
							obj->dma_buf->resv);
		if (WARN_ON(ret))
			goto err_undo;
	}

	/*
	 * To handle cases without any pending reservations in a uniform way,
	 * we intentionally set pending_resv to 1 before the above loop
	 * and then call the callback one more time to reduce it and
	 * signal the completion, if there is no more pending reservation.
	 */
	rockchip_drm_atomic_commit_cb(NULL, commit);

	return 0;

err_undo:
	for (--i; i >= 0; --i) {
		struct drm_plane *plane = state->planes[i];
		struct vop_plane_state *plane_state;

		if (!plane)
			continue;

		plane_state = to_vop_plane_state(plane->state);
		if (!plane_state->fence)
			continue;

		drm_reservation_cb_fini(&plane_state->rcb);
		drm_fence_signal_and_put(&plane_state->fence);
	}
	return ret;
}
#else
static int rockchip_drm_atomic_get_fences(struct rockchip_drm_private *private,
					  struct rockchip_atomic_commit *commit)
{
	return 0;
}
#endif

static int rockchip_drm_atomic_commit(struct drm_device *dev,
				      struct drm_atomic_state *state, bool async)
{
	struct rockchip_atomic_commit *commit;
	struct rockchip_drm_private *private = dev->dev_private;
	int err;

	commit = kzalloc(sizeof(*commit), GFP_KERNEL);
	if (!commit)
		return -ENOMEM;
	commit->state = state;

	err = drm_atomic_helper_prepare_planes(dev, state);
	if (err)
		goto err_free_commit;

	mutex_lock(&private->commit_lock);

	err = rockchip_drm_atomic_get_fences(private, commit);
	if (err)
		goto err_mutex_unlock;

	wait_for_completion(&private->commit_complete);

	/*
	 * This is the point of no return - everything below never fails except
	 * when the hw goes bonghits. Which means we can commit the new state on
	 * the software side now.
	 */
	drm_atomic_helper_swap_state(dev, state);

	if (async)
		rockchip_drm_atomic_schedule(private, commit);
	else
		rockchip_drm_atomic_complete(private, commit);

	mutex_unlock(&private->commit_lock);
	return 0;

err_mutex_unlock:
	mutex_unlock(&private->commit_lock);
err_free_commit:
	kfree(commit);

	return err;
}

static const struct drm_mode_config_funcs rockchip_drm_mode_config_funcs = {
	.fb_create = rockchip_user_fb_create,
	.output_poll_changed = rockchip_drm_output_poll_changed,
	.atomic_check = drm_atomic_helper_check,
	.atomic_commit = rockchip_drm_atomic_commit,
};

struct drm_framebuffer *
rockchip_drm_framebuffer_init(struct drm_device *dev,
			      struct drm_mode_fb_cmd2 *mode_cmd,
			      struct drm_gem_object *obj)
{
	struct rockchip_drm_fb *rockchip_fb;

	rockchip_fb = rockchip_fb_alloc(dev, mode_cmd, &obj, 1);
	if (IS_ERR(rockchip_fb))
		return NULL;

	return &rockchip_fb->fb;
}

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
