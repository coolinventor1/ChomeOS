/*
 * Copyright (C) 2014 Google, Inc.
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

#include <linux/gpio/consumer.h>
#include <linux/i2c.h>
#include <linux/module.h>
#include <linux/regulator/consumer.h>

#include <drm/drmP.h>
#include <drm/drm_crtc_helper.h>

struct stdp25xx {
	struct drm_bridge bridge;
	struct drm_connector connector;
	struct drm_encoder *encoder;
	struct i2c_client *client;
	struct regulator *avdd12;
	struct regulator *avdd33;
	struct gpio_desc *reset_gpio;
};

static inline struct stdp25xx *bridge_to_stdp25xx(struct drm_bridge *b)
{
	return container_of(b, struct stdp25xx, bridge);
}

static inline struct stdp25xx *connector_to_stdp25xx(struct drm_connector *c)
{
	return container_of(c, struct stdp25xx, connector);
}

static int stdp25xx_connector_get_modes(struct drm_connector *connector)
{
	return 0;
}

static int stdp25xx_connector_mode_valid(struct drm_connector *connector,
		struct drm_display_mode *mode)
{
	return MODE_OK;
}

static struct drm_encoder *stdp25xx_connector_best_encoder(
		struct drm_connector *connector)
{
	struct stdp25xx *stdp = connector_to_stdp25xx(connector);

	return stdp->encoder;
}

static const struct drm_connector_helper_funcs
		stdp25xx_connector_helper_funcs = {
	.get_modes = stdp25xx_connector_get_modes,
	.mode_valid = stdp25xx_connector_mode_valid,
	.best_encoder = stdp25xx_connector_best_encoder,
};

static enum drm_connector_status stdp25xx_connector_detect(
		struct drm_connector *connector, bool force)
{
	return connector_status_disconnected;
}

static void stdp25xx_connector_destroy(struct drm_connector *connector)
{
	drm_sysfs_connector_remove(connector);
	drm_connector_cleanup(connector);
}

static const struct drm_connector_funcs stdp25xx_connector_funcs = {
	.dpms = drm_helper_connector_dpms,
	.detect = stdp25xx_connector_detect,
	.fill_modes = drm_helper_probe_single_connector_modes,
	.destroy = stdp25xx_connector_destroy,
};

static int stdp25xx_bridge_attach(struct drm_bridge *bridge)
{
	struct stdp25xx *stdp = bridge_to_stdp25xx(bridge);
	struct drm_device *dev = bridge->dev;
	struct drm_encoder *encoder;

	list_for_each_entry(encoder, &dev->mode_config.encoder_list, head) {
		if (encoder->bridge == bridge) {
			stdp->encoder = encoder;
			break;
		}
	}
	if (!stdp->encoder) {
		DRM_ERROR("Could not find encoder for STDP25xx bridge\n");
		return -EINVAL;
	}

	drm_connector_init(dev, &stdp->connector, &stdp25xx_connector_funcs,
			DRM_MODE_CONNECTOR_HDMIA);
	drm_connector_helper_add(&stdp->connector,
			&stdp25xx_connector_helper_funcs);
	stdp->connector.dpms = DRM_MODE_DPMS_OFF;

	drm_mode_connector_attach_encoder(&stdp->connector, stdp->encoder);
	drm_sysfs_connector_add(&stdp->connector);

	return 0;
}

static bool stdp25xx_bridge_mode_fixup(struct drm_bridge *bridge,
		const struct drm_display_mode *mode,
		struct drm_display_mode *adjusted_mode)
{
	return true;
}

static void stdp25xx_bridge_disable(struct drm_bridge *bridge)
{
}

static void stdp25xx_bridge_post_disable(struct drm_bridge *bridge)
{
}

static void stdp25xx_bridge_mode_set(struct drm_bridge *bridge,
		struct drm_display_mode *mode,
		struct drm_display_mode *adjusted_mode)
{
}

static void stdp25xx_bridge_pre_enable(struct drm_bridge *bridge)
{
}

static void stdp25xx_bridge_enable(struct drm_bridge *bridge)
{
}

static const struct drm_bridge_funcs stdp25xx_bridge_funcs = {
	.attach = stdp25xx_bridge_attach,
	.mode_fixup = stdp25xx_bridge_mode_fixup,
	.disable = stdp25xx_bridge_disable,
	.post_disable = stdp25xx_bridge_post_disable,
	.mode_set = stdp25xx_bridge_mode_set,
	.pre_enable = stdp25xx_bridge_pre_enable,
	.enable = stdp25xx_bridge_enable,
};

static int stdp25xx_probe(struct i2c_client *client,
		const struct i2c_device_id *id)
{
	struct device *dev = &client->dev;
	struct stdp25xx *stdp;
	int ret;

	stdp = devm_kzalloc(dev, sizeof(*stdp), GFP_KERNEL);
	if (!stdp) {
		DRM_ERROR("Failed to allocate stdp25xx data\n");
		return -ENOMEM;
	}

	stdp->avdd12 = devm_regulator_get(dev, "avdd12");
	if (IS_ERR(stdp->avdd12)) {
		ret = PTR_ERR(stdp->avdd12);
		DRM_ERROR("Failed to get regulator avdd12, ret=%d\n", ret);
		return ret;
	}
	stdp->avdd33 = devm_regulator_get(dev, "avdd33");
	if (IS_ERR(stdp->avdd33)) {
		ret = PTR_ERR(stdp->avdd33);
		DRM_ERROR("Failed to get regulator avdd33, ret=%d\n", ret);
		return ret;
	}

	stdp->reset_gpio = gpiod_get_index(dev, "reset", 0);
	if (IS_ERR(stdp->reset_gpio)) {
		ret = PTR_ERR(stdp->reset_gpio);
		DRM_ERROR("reset gpio failed: %d\n", ret);
		return ret;
	}

	ret = gpiod_direction_output(stdp->reset_gpio, 1);
	if (ret) {
		DRM_ERROR("could not set reset gpio as output: %d\n", ret);
		goto err;
	}

	stdp->client = client;
	i2c_set_clientdata(client, stdp);

	stdp->bridge.of_node = dev->of_node;
	stdp->bridge.funcs = &stdp25xx_bridge_funcs;

	if (regulator_enable(stdp->avdd12))
		DRM_ERROR("Failed to enable avdd12\n");
	if (regulator_enable(stdp->avdd33))
		DRM_ERROR("Failed to enable avdd33\n");
	gpiod_set_value(stdp->reset_gpio, 0);

	return drm_bridge_add(&stdp->bridge);

err:
	gpiod_put(stdp->reset_gpio);

	return ret;
}

static int stdp25xx_remove(struct i2c_client *client)
{
	struct stdp25xx *stdp = i2c_get_clientdata(client);

	drm_bridge_remove(&stdp->bridge);
	gpiod_put(stdp->reset_gpio);
	return 0;
}

static const struct of_device_id stdp25xx_dt_ids[] = {
	{ .compatible = "megachips,stdp25xx", },
	{ }
};
MODULE_DEVICE_TABLE(of, stdp25xx_dt_ids);

static const struct i2c_device_id stdp25xx_ids[] = {
	{"stdp25xx", 0},
	{ }
};
MODULE_DEVICE_TABLE(i2c, stdp25xx_ids);

static struct i2c_driver stdp25xx_driver = {
	.driver = {
		.name = "stdp25xx",
		.of_match_table = of_match_ptr(stdp25xx_dt_ids),
	},
	.probe = stdp25xx_probe,
	.remove = stdp25xx_remove,
	.id_table = stdp25xx_ids,
};
module_i2c_driver(stdp25xx_driver);

MODULE_DESCRIPTION("MegaChips STDP25XX HDMI/DP Bridge driver");
MODULE_AUTHOR("Sean Paul <seanpaul@chromium.org>");
MODULE_LICENSE("GPL and additional rights");
