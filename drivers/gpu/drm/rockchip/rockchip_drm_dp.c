/*
 * Copyright (C) Fuzhou Rockchip Electronics Co.Ltd
 * Author:mark yao <mark.yao@rock-chips.com>
 *
 * based on exynos_drm_dpi.c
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
#include <drm/drm_crtc_helper.h>
#include <drm/drm_panel.h>

#include <linux/regulator/consumer.h>
#include <linux/component.h>

#include <video/of_videomode.h>
#include <video/videomode.h>

#include "rockchip_drm_drv.h"
#include "rockchip_drm_dp.h"
#include "rockchip_drm_lcdc.h"

struct rockchip_dp_context {
	struct device *dev;

	struct rockchip_dp *dp;
	struct drm_panel *panel;
	struct drm_connector connector;
	struct drm_encoder encoder;

	struct drm_display_mode mode;

	u32 flags;
	int type;

	int dpms_mode;
};

#define connector_to_ctx(c) \
		container_of(c, struct rockchip_dp_context, connector)

#define encoder_to_ctx(c) \
		container_of(c, struct rockchip_dp_context, encoder)

static inline int rockchip_convert_conn_type(int type)
{
	switch (type) {
	case SCREEN_RGB:
	case SCREEN_LVDS:
		return DRM_MODE_CONNECTOR_LVDS;
	case SCREEN_EDP:
		return DRM_MODE_CONNECTOR_eDP;
	}

	return  DRM_MODE_CONNECTOR_Unknown;
}

static inline int rockchip_convert_encoder_type(int type)
{
	switch (type) {
	case SCREEN_RGB:
	case SCREEN_LVDS:
	case SCREEN_EDP:
		return DRM_MODE_ENCODER_LVDS;
	}

	return DRM_MODE_ENCODER_NONE;
}

static enum drm_connector_status
rockchip_dp_detect(struct drm_connector *connector, bool force)
{
	return true;
}

static void rockchip_dp_connector_destroy(struct drm_connector *connector)
{
	drm_sysfs_connector_remove(connector);
	drm_connector_cleanup(connector);
}

static struct drm_connector_funcs rockchip_dp_connector_funcs = {
	.dpms = drm_helper_connector_dpms,
	.detect = rockchip_dp_detect,
	.fill_modes = drm_helper_probe_single_connector_modes,
	.destroy = rockchip_dp_connector_destroy,
};

static int rockchip_dp_get_modes(struct drm_connector *connector)
{
	struct rockchip_dp_context *ctx = connector_to_ctx(connector);
	struct drm_display_mode *mode;

	mode = drm_mode_duplicate(connector->dev, &ctx->mode);
	if (mode) {
		drm_mode_probed_add(connector, mode);
		return 1;
	}
	return 0;
}

static struct drm_encoder *
	rockchip_dp_best_encoder(struct drm_connector *connector)
{
	struct rockchip_dp_context *ctx = connector_to_ctx(connector);

	return &ctx->encoder;
}

static struct drm_connector_helper_funcs rockchip_dp_connector_helper_funcs = {
	.get_modes = rockchip_dp_get_modes,
	.best_encoder = rockchip_dp_best_encoder,
};

static void rockchip_drm_encoder_dpms(struct drm_encoder *encoder, int mode)
{
	struct rockchip_dp_context *ctx = encoder_to_ctx(encoder);
	struct rockchip_dp *dp = ctx->dp;

	switch (mode) {
	case DRM_MODE_DPMS_ON:
		if (ctx->dpms_mode != DRM_MODE_DPMS_ON)
			dp->enable(ctx->dp);
		break;
	case DRM_MODE_DPMS_STANDBY:
	case DRM_MODE_DPMS_SUSPEND:
	case DRM_MODE_DPMS_OFF:
		if (ctx->dpms_mode == DRM_MODE_DPMS_ON)
			dp->disable(ctx->dp);
		break;
	default:
		break;
	}

	ctx->dpms_mode = mode;
}

static bool
rockchip_drm_encoder_mode_fixup(struct drm_encoder *encoder,
				const struct drm_display_mode *mode,
				struct drm_display_mode *adjusted_mode)
{
	return true;
}

static void rockchip_drm_encoder_mode_set(struct drm_encoder *encoder,
					  struct drm_display_mode *mode,
					  struct drm_display_mode *adjusted)
{
	/* just set dummy now */
}

static void rockchip_drm_encoder_prepare(struct drm_encoder *encoder)
{
	/* drm framework doesn't check NULL. */
}

static void rockchip_drm_encoder_commit(struct drm_encoder *encoder)
{
	rockchip_drm_encoder_dpms(encoder, DRM_MODE_DPMS_ON);
}

static void rockchip_drm_encoder_disable(struct drm_encoder *encoder)
{
	struct drm_plane *plane;
	struct drm_device *dev = encoder->dev;

	rockchip_drm_encoder_dpms(encoder, DRM_MODE_DPMS_OFF);

	/* all planes connected to this encoder should be also disabled. */
	list_for_each_entry(plane, &dev->mode_config.plane_list, head) {
		if (plane->crtc == encoder->crtc)
			plane->funcs->disable_plane(plane);
	}
}


static struct drm_encoder_helper_funcs rockchip_encoder_helper_funcs = {
	.dpms = rockchip_drm_encoder_dpms,
	.mode_fixup = rockchip_drm_encoder_mode_fixup,
	.mode_set = rockchip_drm_encoder_mode_set,
	.prepare = rockchip_drm_encoder_prepare,
	.commit = rockchip_drm_encoder_commit,
	.disable = rockchip_drm_encoder_disable,
};
static void rockchip_drm_encoder_destroy(struct drm_encoder *encoder)
{
	drm_encoder_cleanup(encoder);
}

static struct drm_encoder_funcs rockchip_encoder_funcs = {
	.destroy = rockchip_drm_encoder_destroy,
};

static unsigned int rockchip_drm_encoder_clones(struct drm_encoder *encoder)
{
	struct rockchip_dp_context *ctx = encoder_to_ctx(encoder);
	struct drm_encoder *clone;
	struct drm_device *dev = encoder->dev;
	unsigned int clone_mask = 0;
	int cnt = 0;

	list_for_each_entry(clone, &dev->mode_config.encoder_list, head) {
		switch (ctx->type) {
		case ROCKCHIP_DISPLAY_TYPE_RGB:
		case ROCKCHIP_DISPLAY_TYPE_LVDS:
		case ROCKCHIP_DISPLAY_TYPE_EDP:
		case ROCKCHIP_DISPLAY_TYPE_HDMI:
			clone_mask |= (1 << (cnt++));
			break;
		default:
			continue;
		}
	}

	return clone_mask;
}

static int rockchip_dp_bind(struct device *dev, struct device *master,
			    void *data)
{
	struct rockchip_dp_context *ctx;
	unsigned long possible_crtcs = 0;
	struct drm_encoder *encoder;
	struct drm_connector *connector;
	struct drm_device *drm_dev = data;
	int ret;

	ctx = rockchip_drm_component_data_get(dev,
					      ROCKCHIP_DEVICE_TYPE_CONNECTOR);
	if (!ctx) {
		DRM_ERROR("can't find dp content form component\n");
		return -EINVAL;
	}

	ret = rockchip_drm_pipe_get(dev);
	if (ret < 0) {
		DRM_ERROR("failed to bind display port\n");
		return ret;
	}

	possible_crtcs |= 1 << ret;

	encoder = &ctx->encoder;
	encoder->possible_crtcs = possible_crtcs;

	DRM_DEBUG_KMS("possible_crtcs = 0x%x\n", encoder->possible_crtcs);

	ret = drm_encoder_init(drm_dev, encoder, &rockchip_encoder_funcs,
			       rockchip_convert_encoder_type(ctx->type));
	if (ret) {
		DRM_ERROR("failed to initialize encoder with drm\n");
		return ret;
	}

	drm_encoder_helper_add(encoder, &rockchip_encoder_helper_funcs);

	connector = &ctx->connector;
	connector->polled = DRM_CONNECTOR_POLL_HPD;
	connector->dpms = DRM_MODE_DPMS_OFF;

	ret = drm_connector_init(drm_dev, connector,
				 &rockchip_dp_connector_funcs,
				 rockchip_convert_conn_type(ctx->type));
	if (ret) {
		DRM_ERROR("failed to initialize connector with drm\n");
		return ret;
	}

	drm_connector_helper_add(connector,
				 &rockchip_dp_connector_helper_funcs);

	ret = drm_sysfs_connector_add(connector);
	if (ret) {
		DRM_ERROR("failed to add drm_sysfs\n");
		return ret;
	}

	ret = drm_mode_connector_attach_encoder(connector, encoder);
	if (ret) {
		DRM_ERROR("failed to attach connector and encoder\n");
		return ret;
	}

	return 0;
}

static void rockchip_dp_unbind(struct device *dev, struct device *master,
			       void *data)
{
	struct rockchip_dp_context *ctx;
	struct drm_encoder *encoder;

	ctx = rockchip_drm_component_data_get(dev,
					      ROCKCHIP_DEVICE_TYPE_CONNECTOR);
	encoder = &ctx->encoder;
	rockchip_drm_encoder_dpms(encoder, DRM_MODE_DPMS_OFF);
	encoder->funcs->destroy(encoder);
	drm_connector_cleanup(&ctx->connector);

	rockchip_drm_component_del(dev, ROCKCHIP_DEVICE_TYPE_CONNECTOR);
}

static const struct component_ops rockchip_dp_component_ops = {
	.bind = rockchip_dp_bind,
	.unbind = rockchip_dp_unbind,
};

static int rockchip_dp_parse_dt(struct rockchip_dp_context *ctx)
{
	struct device *dev = ctx->dev;
	struct device_node *dn = dev->of_node;
	struct device_node *np;
	struct videomode vm;
	int ret;

	np = of_get_child_by_name(dn, "display-timings");
	if (!np) {
		DRM_ERROR("can't find display timings\n");
		return 0;
	}

	of_node_put(np);

	memset(&vm, 0, sizeof(vm));

	ret = of_get_videomode(dn, &vm, 0);
	if (ret < 0)
		return ret;

	drm_display_mode_from_videomode(&vm, &ctx->mode);
	ctx->mode.type = DRM_MODE_TYPE_DRIVER | DRM_MODE_TYPE_PREFERRED;
	ctx->flags = vm.flags;

	return 0;
}

void *rockchip_dp_register(struct rockchip_dp *dp)
{
	struct rockchip_dp_context *ctx;
	struct device *dev = dp->dev;
	int ret;

	if (!dev) {
		DRM_ERROR("please provide a device at dp register\n");
		return NULL;
	}

	ctx = devm_kzalloc(dev, sizeof(*ctx), GFP_KERNEL);
	if (!ctx)
		return NULL;

	ret = rockchip_drm_component_add(dev, ROCKCHIP_DEVICE_TYPE_CONNECTOR,
					 dp->type, ctx);
	if (ret < 0) {
		DRM_ERROR("register connector component fail ret =%d\n", ret);
		return NULL;
	}

	ctx->dp = dp;
	ctx->dev = dev;
	ctx->type = dp->type;
	ctx->dpms_mode = DRM_MODE_DPMS_OFF;
	ret = rockchip_dp_parse_dt(ctx);
	if (ret < 0) {
		dev_err(dev, "parse dp devices tree failed %d\n", ret);
		goto err_del_component;
	}

	ret = component_add(dev, &rockchip_dp_component_ops);

	DRM_DEBUG_KMS("succes register dp type=%d\n", dp->type);

	return ctx;

err_del_component:
	rockchip_drm_component_del(dev, ROCKCHIP_DEVICE_TYPE_CONNECTOR);
	return NULL;
}

void rockchip_dp_unregister(void *data)
{
	struct rockchip_dp_context *ctx = data;

	if (!ctx)
		return;
	rockchip_drm_component_del(ctx->dev, ROCKCHIP_DEVICE_TYPE_CONNECTOR);
	component_del(ctx->dev, &rockchip_dp_component_ops);
}

void rockchip_drm_encoder_setup(struct drm_device *dev)
{
	struct drm_encoder *encoder;

	list_for_each_entry(encoder, &dev->mode_config.encoder_list, head)
		encoder->possible_clones =
				rockchip_drm_encoder_clones(encoder);
}
