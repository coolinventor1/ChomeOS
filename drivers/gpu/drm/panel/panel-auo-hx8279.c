// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2019, The Linux Foundation. All rights reserved.
 */


// SPDX-License-Identifier: GPL-2.0
/*
 * Driver for Goodix touchscreens that use the i2c-hid protocol.
 *
 * Copyright 2020 Google LLC
 */

#include <linux/delay.h>
#include <linux/module.h>
#include <linux/of_device.h>
#include <linux/gpio/consumer.h>
#include <linux/regulator/consumer.h>

#include <video/mipi_display.h>

#include <drm/drm_mipi_dsi.h>
#include <drm/drm_modes.h>
#include <drm/drm_panel.h>
#include <drm/drm_print.h>

struct auo_hx8279 {
	struct drm_panel panel;
	struct regulator_bulk_data supplies[3];
	struct gpio_desc *reset_gpio;
	struct mipi_dsi_device *dsi;
	bool prepared;
	bool enabled;
};

static inline struct auo_hx8279 *panel_to_ctx(struct drm_panel *panel)
{
	return container_of(panel, struct auo_hx8279, panel);
}

static int auo_hx8279_power_on(struct auo_hx8279 *ctx)
{
	int ret;

	ret = regulator_bulk_enable(ARRAY_SIZE(ctx->supplies), ctx->supplies);
	if (ret < 0)
		return ret;

	usleep_range(10000, 20000);

	/*
	 * Reset sequence of auo panel requires the panel to be
	 * out of reset for 10ms, followed by being held in reset
	 * for 10ms and then out again
	 */
	gpiod_set_value(ctx->reset_gpio, 1);
	usleep_range(10000, 20000);
	gpiod_set_value(ctx->reset_gpio, 0);
	usleep_range(10000, 20000);
	gpiod_set_value(ctx->reset_gpio, 1);
	usleep_range(10000, 20000);

	return 0;
}

static int auo_hx8279_power_off(struct auo_hx8279 *ctx)
{
	gpiod_set_value(ctx->reset_gpio, 0);

	return regulator_bulk_disable(ARRAY_SIZE(ctx->supplies), ctx->supplies);
}

static int auo_hx8279_unprepare(struct drm_panel *panel)
{
	struct auo_hx8279 *ctx = panel_to_ctx(panel);
	int ret;

	ctx->dsi->mode_flags = 0;

	ret = mipi_dsi_dcs_write(ctx->dsi, MIPI_DCS_SET_DISPLAY_OFF, NULL, 0);
	if (ret < 0)
		DRM_DEV_ERROR(ctx->panel.dev,
			      "set_display_off cmd failed ret = %d\n", ret);

	/* 120ms delay required here as per DCS spec */
	msleep(120);

	ret = mipi_dsi_dcs_write(ctx->dsi, MIPI_DCS_ENTER_SLEEP_MODE, NULL, 0);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "enter_sleep cmd failed ret = %d\n", ret);
	}

	ret = auo_hx8279_power_off(ctx);

	ctx->prepared = false;
	return ret;
}

static int auo_hx8279_prepare(struct drm_panel *panel)
{
	struct auo_hx8279 *ctx = panel_to_ctx(panel);
	int ret;

	if (ctx->prepared)
		return 0;

	ret = auo_hx8279_power_on(ctx);
	if (ret < 0)
		return ret;

	ctx->dsi->mode_flags |= MIPI_DSI_MODE_LPM;

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xb0, 0x01 }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 0 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xc0, 0x48 }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 1 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xc1, 0x48 }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 2 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xc2, 0x47 }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 3 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xc3, 0x47 }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 4 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xc4, 0x46 }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 5 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xc5, 0x46 }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 6 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xc6, 0x45 }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 7 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xc7, 0x45 }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 8 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xc8, 0x64 }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 9 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xc9, 0x64 }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 10 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xca, 0x4f }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 11 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xcb, 0x4f }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 12 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xcc, 0x40 }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 13 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xcd, 0x40 }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 14 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xce, 0x66 }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 15 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xcf, 0x66 }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 16 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xd0, 0x4f }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 17 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xd1, 0x4f }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 18 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xd2, 0x41 }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 19 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xd3, 0x41 }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 20 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xd4, 0x48 }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 21 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xd5, 0x48 }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 22 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xd6, 0x47 }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 23 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xd7, 0x47 }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 24 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xd8, 0x46 }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 25 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xd9, 0x46 }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 26 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xda, 0x45 }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 27 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xdb, 0x45 }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 28 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xdc, 0x64 }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 29 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xdd, 0x64 }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 30 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xde, 0x4f }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 31 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xdf, 0x4f }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 32 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xe0, 0x40 }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 33 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xe1, 0x40 }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 34 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xe2, 0x66 }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 35 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xe3, 0x66 }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 36 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xe4, 0x4f }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 37 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xe5, 0x4f }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 38 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xe6, 0x41 }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 39 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, (u8[]) { 0xe7, 0x41 }, 2);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "cmd set tx 40 failed, ret = %d\n", ret);
		goto power_off;
	}

	ret = mipi_dsi_dcs_write(ctx->dsi, MIPI_DCS_EXIT_SLEEP_MODE, NULL, 0);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "exit_sleep_mode cmd failed ret = %d\n", ret);
		goto power_off;
	}

	/* Per DSI spec wait 120ms after sending exit sleep DCS command */
	msleep(120);

	ret = mipi_dsi_dcs_write(ctx->dsi, MIPI_DCS_SET_DISPLAY_ON, NULL, 0);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "set_display_on cmd failed ret = %d\n", ret);
		goto power_off;
	}

	/* Per DSI spec wait 120ms after sending set_display_on DCS command */
	msleep(120);

	ctx->prepared = true;

	return 0;

power_off:
	return ret;
}

static const struct drm_display_mode auo_hx8279_1200x1920_60hz = {
	.name = "1200x1920",
	.clock = 159828,
	.hdisplay = 1200,
	.hsync_start = 1200 + 60,
	.hsync_end = 1200 + 60 + 4,
	.htotal = 1200 + 60 + 4 + 80,
	.vdisplay = 1920,
	.vsync_start = 1920 + 34,
	.vsync_end = 1920 + 34 + 4,
	.vtotal = 1920 + 34 + 4 + 24,
	.vrefresh = 60,
	.flags = 0,
};

static int auo_hx8279_get_modes(struct drm_panel *panel,
				      struct drm_connector *connector)
{
	struct auo_hx8279 *ctx = panel_to_ctx(panel);
	struct drm_display_mode *mode;

	mode = drm_mode_create(connector->dev);
	if (!mode) {
		DRM_DEV_ERROR(ctx->panel.dev,
			      "failed to create a new display mode\n");
		return 0;
	}

	connector->display_info.width_mm = 141;
	connector->display_info.height_mm = 227;
	drm_mode_copy(mode, &auo_hx8279_1200x1920_60hz);
	mode->type = DRM_MODE_TYPE_DRIVER | DRM_MODE_TYPE_PREFERRED;
	drm_mode_probed_add(connector, mode);

	return 1;
}

static const struct drm_panel_funcs auo_hx8279_drm_funcs = {
	.unprepare = auo_hx8279_unprepare,
	.prepare = auo_hx8279_prepare,
	.get_modes = auo_hx8279_get_modes,
};

static int auo_hx8279_probe(struct mipi_dsi_device *dsi)
{
	struct device *dev = &dsi->dev;
	struct auo_hx8279 *ctx;
	int ret;

	ctx = devm_kzalloc(dev, sizeof(*ctx), GFP_KERNEL);
	if (!ctx)
		return -ENOMEM;

	mipi_dsi_set_drvdata(dsi, ctx);

	ctx->panel.dev = dev;
	ctx->dsi = dsi;

	ctx->supplies[0].supply = "pp1800";
	ctx->supplies[1].supply = "avdd";
	ctx->supplies[2].supply = "avee";

	ret = devm_regulator_bulk_get(ctx->panel.dev, ARRAY_SIZE(ctx->supplies),
				      ctx->supplies);
	if (ret < 0)
		return ret;

	ctx->reset_gpio = devm_gpiod_get(ctx->panel.dev,
					 "reset", GPIOD_OUT_LOW);
	if (IS_ERR(ctx->reset_gpio)) {
		DRM_DEV_ERROR(dev, "cannot get reset gpio %ld\n",
			      PTR_ERR(ctx->reset_gpio));
		return PTR_ERR(ctx->reset_gpio);
	}

	drm_panel_init(&ctx->panel, dev, &auo_hx8279_drm_funcs,
		       DRM_MODE_CONNECTOR_DSI);
	ctx->panel.dev = dev;
	ctx->panel.funcs = &auo_hx8279_drm_funcs;
	drm_panel_add(&ctx->panel);

	dsi->lanes = 4;
	dsi->format = MIPI_DSI_FMT_RGB888;
	dsi->mode_flags = MIPI_DSI_MODE_VIDEO | MIPI_DSI_MODE_LPM |
			  MIPI_DSI_CLOCK_NON_CONTINUOUS;
	ret = mipi_dsi_attach(dsi);
	if (ret < 0) {
		DRM_DEV_ERROR(dev, "dsi attach failed ret = %d\n", ret);
		goto err_dsi_attach;
	}

	ret = regulator_set_load(ctx->supplies[0].consumer, 32000);
	if (ret) {
		DRM_DEV_ERROR(dev,
			      "regulator set load failed for vdda supply ret = %d\n",
			      ret);
		goto err_set_load;
	}

	ret = regulator_set_load(ctx->supplies[1].consumer, 13200);
	if (ret) {
		DRM_DEV_ERROR(dev,
			      "regulator set load failed for vdd3p3 supply ret = %d\n",
			      ret);
		goto err_set_load;
	}

	return 0;

err_set_load:
	mipi_dsi_detach(dsi);
err_dsi_attach:
	drm_panel_remove(&ctx->panel);
	return ret;
}

static int auo_hx8279_remove(struct mipi_dsi_device *dsi)
{
	struct auo_hx8279 *ctx = mipi_dsi_get_drvdata(dsi);

	mipi_dsi_detach(ctx->dsi);
	mipi_dsi_device_unregister(ctx->dsi);

	drm_panel_remove(&ctx->panel);
	return 0;
}

static const struct of_device_id auo_hx8279_of_match[] = {
	{ .compatible = "auo,hx8279-1200p-display", },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, auo_hx8279_of_match);

static struct mipi_dsi_driver auo_hx8279_driver = {
	.driver = {
		.name = "panel-auo-hx8279",
		.of_match_table = auo_hx8279_of_match,
	},
	.probe = auo_hx8279_probe,
	.remove = auo_hx8279_remove,
};
module_mipi_dsi_driver(auo_hx8279_driver);

MODULE_DESCRIPTION("AUO DSI Panel Driver");
MODULE_LICENSE("GPL v2");
