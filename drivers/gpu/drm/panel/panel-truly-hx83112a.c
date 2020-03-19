// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2019, The Linux Foundation. All rights reserved.
 */

#include <linux/backlight.h>
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/module.h>
#include <linux/of_device.h>
#include <linux/of_graph.h>
#include <linux/pinctrl/consumer.h>
#include <linux/regulator/consumer.h>

#ifdef CONFIG_DRM
	#include <linux/msm_drm_notify.h>
#elif defined(CONFIG_FB)
	#include <linux/notifier.h>
	#include <linux/fb.h>
#endif


#include <video/mipi_display.h>

#include <drm/drm_mipi_dsi.h>
#include <drm/drm_modes.h>
#include <drm/drm_panel.h>
#include <drm/drm_print.h>

static const char * const regulator_names[] = {
	"vdda",
	"vdispp",
	"vdispn",
};

static unsigned long const regulator_enable_loads[] = {
	62000,
	100000,
	100000,
};

static unsigned long const regulator_disable_loads[] = {
	80,
	100,
	100,
};

struct cmd_set {
	u8 commands[0x3B];
	u8 size;
};

struct hx83112a_config {
	u32 width_mm;
	u32 height_mm;
	const char *panel_name;
	const struct cmd_set *panel_on_cmds;
	u32 num_on_cmds;
	const struct drm_display_mode *dm;
};

struct truly_hx83112a {
	struct device *dev;
	struct drm_panel panel;

	struct regulator_bulk_data supplies[ARRAY_SIZE(regulator_names)];

	struct gpio_desc *reset_gpio;

	struct backlight_device *backlight;

	struct mipi_dsi_device *dsi;

	const struct hx83112a_config *config;
	bool prepared;
	bool enabled;
};

static inline struct truly_hx83112a *panel_to_ctx(struct drm_panel *panel)
{
	return container_of(panel, struct truly_hx83112a, panel);
}

static const struct cmd_set qsip7c_1080p_panel_magic_cmds[] = {
	{ { 0xB9, 0x83, 0x11, 0x2A }, 4 },
	{ { 0xB1, 0x08, 0x29, 0x29, 0x00, 0x00, 0x4F, 0x54, \
		0x33 }, 0x09 },
	{ { 0xB2, 0x00, 0x02, 0x00, 0x80, 0x70, 0x00, 0x08, \
	    0x26, 0xFC, 0x01, 0x00, 0x03, 0x15, 0xA3, 0x87, \
		0x09 }, 0x11 },
	{ { 0xBD, 0x02 }, 2 },
	{ { 0xBD, 0x00 }, 2 },
	{ { 0xD2, 0x2C, 0x2C }, 3 },
	{ { 0xB4, 0x01, 0xCE, 0x01, 0xCE, 0x01, 0xCE, 0x0A, \
		0xCE, 0x0A, 0xCE, 0x0A, 0xCE, 0x00, 0xFF, 0x00, \
		0xFF, 0x00, 0x00, 0x22, 0x23, 0x00, 0x28, 0x0A, \
		0x13, 0x14, 0x00, 0x8A }, 0x1C },
	{ { 0xBD, 0x02 }, 2 },
	{ { 0xB4, 0x00, 0x92, 0x12, 0x22, 0x88, 0x12, 0x12, \
		0x00, 0x53 }, 0x0A },
	{ { 0xBD, 0x00 }, 2 },
	{ { 0xB6, 0x82, 0x82, 0xE3 }, 4 },
	{ { 0xCC, 0x08 }, 2 },
	{ { 0xD3, 0x40, 0x00, 0x00, 0x00, 0x00, 0x01, 0x01, \
		0x0A, 0x0A, 0x07, 0x07, 0x00, 0x08, 0x09, 0x09, \
		0x09, 0x09, 0x32, 0x10, 0x09, 0x00, 0x09, 0x32, \
		0x21, 0x0A, 0x00, 0x0A, 0x32, 0x10, 0x08, 0x00, \
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, \
		0x0B, 0x08, 0x82 }, 0x2B },
	{ { 0xBD, 0x01 }, 2 },
	{ { 0xD3, 0x00, 0x00, 0x19, 0x00, 0x00, 0x0A, 0x00, \
		0x81 }, 0x09 },
	{ { 0xBD, 0x00 }, 2 },
	{ { 0xD5, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18, \
		0x18, 0x31, 0x31, 0x30, 0x30, 0x2F, 0x2F, 0x31, \
		0x31, 0x30, 0x30, 0x2F, 0x2F, 0xC0, 0x18, 0x40, \
		0x40, 0x01, 0x00, 0x07, 0x06, 0x05, 0x04, 0x03, \
		0x02, 0x21, 0x20, 0x18, 0x18, 0x19, 0x19, 0x18, \
		0x18, 0x03, 0x03, 0x18, 0x18, 0x18, 0x18, 0x18, \
		0x18 }, 0x31 },
	{ { 0xD6, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18, \
		0x18, 0x31, 0x31, 0x30, 0x30, 0x2F, 0x2F, 0x31, \
		0x31, 0x30, 0x30, 0x2F, 0x2F, 0xC0, 0x18, 0x40, \
		0x40, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x00, \
		0x01, 0x20, 0x21, 0x18, 0x18, 0x18, 0x18, 0x19, \
		0x19, 0x20, 0x20, 0x18, 0x18, 0x18, 0x18, 0x18, \
		0x18 }, 0x31 },
	{ { 0xD8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, \
	    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, \
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, \
		0x00 }, 0x19 },
	{ { 0xBD, 0x01 }, 2 },
	{ { 0xD8, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, \
	    0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, \
		0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, \
		0xAA }, 0x19 },
	{ { 0xBD, 0x02 }, 2 },
	{ { 0xD8, 0xAF, 0xFF, 0xFA, 0xAA, 0xBA, 0xAA, 0xAA, \
		0xFF, 0xFA, 0xAA, 0xBA, 0xAA }, 0x0D },
	{ { 0xBD, 0x03 }, 2 },
	{ { 0xD8, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, \
		0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, \
		0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, \
		0xAA }, 0x19 },
	{ { 0xBD, 0x00 }, 2 },
	{ { 0xE7, 0x0E, 0x0E, 0x1E, 0x6A, 0x1D, 0x6A, 0x00, \
		0x32, 0x02, 0x02, 0x00, 0x00, 0x02, 0x02, 0x02, \
		0x05, 0x14, 0x14, 0x32, 0xB9, 0x23, 0xB9, 0x08  \
		}, 0x18 },
	{ { 0xBD, 0x01 }, 2 },
	{ { 0xE7, 0x02, 0x00, 0x98, 0x01, 0x9A, 0x0D, 0xA8, \
		0x0E, 0x01 }, 0x0A },
	{ { 0xBD, 0x02 }, 2 },
	{ { 0xE7, 0x00, 0x00, 0x08, 0x00, 0x01, 0x00, 0x00, \
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, \
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04, \
		0x00, 0x00, 0x00, 0x00, 0x02, 0x00}, 0x1E },
	{ { 0xBD, 0x00 }, 2 },
	{ { 0xC1, 0x01 }, 2 },
	{ { 0xBD, 0x01 }, 2 },
	{ { 0xC1, 0xFF, 0xF7, 0xF0, 0xE9, 0xE2, 0xDB, 0xD4, \
		0xC6, 0xBF, 0xB8, 0xB1, 0xAB, 0xA5, 0x9F, 0x99, \
		0x94, 0x8E, 0x8A, 0x85, 0x7C, 0x74, 0x6C, 0x65, \
		0x5F, 0x58, 0x52, 0x4B, 0x47, 0x42, 0x3C, 0x37, \
		0x31, 0x2C, 0x27, 0x22, 0x1C, 0x18, 0x12, 0x0D, \
		0x08, 0x05, 0x04, 0x02, 0x01, 0x00, 0x27, 0xB9, \
		0xBE, 0x54, 0xC6, 0xB8, 0x9C, 0x37, 0x43, 0x3D, \
		0xE5, 0x00 }, 0x3A },
	{ { 0xBD, 0x02 }, 2 },
	{ { 0xC1, 0xFF, 0xF7, 0xF0, 0xE9, 0xE2, 0xDB, 0xD4, \
		0xC6, 0xBF, 0xB8, 0xB1, 0xAB, 0xA5, 0x9F, 0x99, \
		0x94, 0x8E, 0x8A, 0x85, 0x7C, 0x74, 0x6C, 0x65, \
		0x5F, 0x58, 0x52, 0x4B, 0x47, 0x42, 0x3C, 0x37, \
		0x31, 0x2C, 0x27, 0x22, 0x1C, 0x18, 0x12, 0x0D, \
		0x08, 0x05, 0x04, 0x02, 0x01, 0x00, 0x27, 0xB9, \
		0xBE, 0x54, 0xC6, 0xB8, 0x9C, 0x37, 0x43, 0x3D, \
		0xE5, 0x00 }, 0x3A },
	{ { 0xBD, 0x03 }, 2 },
	{ { 0xC1, 0xFF, 0xF7, 0xF0, 0xE9, 0xE2, 0xDB, 0xD4, \
		0xC6, 0xBF, 0xB8, 0xB1, 0xAB, 0xA5, 0x9F, 0x99, \
		0x94, 0x8E, 0x8A, 0x85, 0x7C, 0x74, 0x6C, 0x65, \
		0x5F, 0x58, 0x52, 0x4B, 0x47, 0x42, 0x3C, 0x37, \
		0x31, 0x2C, 0x27, 0x22, 0x1C, 0x18, 0x12, 0x0D, \
		0x08, 0x05, 0x04, 0x02, 0x01, 0x00, 0x27, 0xB9, \
		0xBE, 0x54, 0xC6, 0xB8, 0x9C, 0x37, 0x43, 0x3D, \
		0xE5, 0x00 }, 0x3A },
	{ { 0xBD, 0x00 }, 2 },
	{ { 0xE9, 0xC3 }, 2 },
	{ { 0xCB, 0x92, 0x01 }, 3 },
	{ { 0xE9, 0x3F }, 2 },
	{ { 0xC7, 0x70, 0x00, 0x04, 0xE0, 0x33, 0x00 }, 7 },
	{ { 0x51, 0x0F, 0xFF }, 2 },
	{ { 0x53, 0x24 }, 2 },
	{ { 0x55, 0x00 }, 2 },
	{ { 0x35, 0x00 }, 2 },
};

static int truly_dcs_write(struct drm_panel *panel, u32 command)
{
	struct truly_hx83112a *ctx = panel_to_ctx(panel);
	int ret;

	ret = mipi_dsi_dcs_write(ctx->dsi, command, NULL, 0);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->dev,
			"cmd 0x%x failed for dsi0\n",
			command);
	}

	return ret;
}

static int truly_dcs_write_buf(struct drm_panel *panel,
	u32 size, const u8 *buf)
{
	struct truly_hx83112a *ctx = panel_to_ctx(panel);
	int ret = 0;

	ret = mipi_dsi_dcs_write_buffer(ctx->dsi, buf, size);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->dev,
			"failed to tx cmd , err: %d\n", ret);
		return ret;
	}

	return ret;
}

static int truly_hx83112a_power_on(struct truly_hx83112a *ctx)
{
	int ret, i;

	for (i = 0; i < ARRAY_SIZE(ctx->supplies); i++) {
		ret = regulator_set_load(ctx->supplies[i].consumer,
					regulator_enable_loads[i]);
		if (ret)
			return ret;
	}

	ret = regulator_bulk_enable(ARRAY_SIZE(ctx->supplies), ctx->supplies);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->dev,
			"regulator_bulk_enable failed %d\n", ret);
		return ret;
	}

	/*
	 * Reset sequence of truly panel requires the panel to be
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

static int truly_hx83112a_power_off(struct truly_hx83112a *ctx)
{
	int ret = 0;
	int i;

	gpiod_set_value(ctx->reset_gpio, 0);

	for (i = 0; i < ARRAY_SIZE(ctx->supplies); i++) {
		ret = regulator_set_load(ctx->supplies[i].consumer,
				regulator_disable_loads[i]);
		if (ret) {
			DRM_DEV_ERROR(ctx->dev,
				"regulator_set_load failed %d\n", ret);
			return ret;
		}
	}

	ret = regulator_bulk_disable(ARRAY_SIZE(ctx->supplies), ctx->supplies);
	if (ret) {
		DRM_DEV_ERROR(ctx->dev,
			"regulator_bulk_disable failed %d\n", ret);
	}
	return ret;
}

static int truly_hx83112a_disable(struct drm_panel *panel)
{
	struct truly_hx83112a *ctx = panel_to_ctx(panel);
	int ret;
	#ifdef CONFIG_DRM
	struct msm_drm_notifier notifier_data;
	int blank;
	#endif

	if (!ctx->enabled)
		return 0;

	DRM_DEV_INFO(ctx->dev, "LCD PAnel shutdown, send event to put HX83112 touch in sleep\n");
	#ifdef CONFIG_DRM
	DRM_DEV_INFO(ctx->dev, "backlight is going down, first ts\n");
	{
		blank = MSM_DRM_BLANK_POWERDOWN;
		notifier_data.data = &blank;
		notifier_data.id = 0x1402;
		DRM_DEV_INFO(ctx->dev, "disabling ts\n");
		msm_drm_notifier_call_chain(MSM_DRM_EARLY_EVENT_BLANK, &notifier_data);
	}
	#elif defined(CONFIG_FB)
	// TODO: include FB support
	#endif

	if (ctx->backlight) {
		ret = backlight_disable(ctx->backlight);
		if (ret < 0)
			DRM_DEV_ERROR(ctx->dev, "backlight disable failed %d\n",
				ret);
	}

	ctx->enabled = false;
	return 0;
}

static int truly_hx83112a_unprepare(struct drm_panel *panel)
{
	struct truly_hx83112a *ctx = panel_to_ctx(panel);
	int ret = 0;

	if (!ctx->prepared)
		return 0;

	ctx->dsi->mode_flags = 0;

	ret = truly_dcs_write(panel, MIPI_DCS_SET_DISPLAY_OFF);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->dev,
			"set_display_off cmd failed ret = %d\n",
			ret);
	}

	/* 120ms delay required here as per DCS spec */
	msleep(120);

	ret = truly_dcs_write(panel, MIPI_DCS_ENTER_SLEEP_MODE);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->dev,
			"enter_sleep cmd failed ret = %d\n", ret);
	}

	ret = truly_hx83112a_power_off(ctx);
	if (ret < 0)
		DRM_DEV_ERROR(ctx->dev, "power_off failed ret = %d\n", ret);

	ctx->prepared = false;
	return ret;
}

static int truly_hx83112a_prepare(struct drm_panel *panel)
{
	struct truly_hx83112a *ctx = panel_to_ctx(panel);
	int ret;
	int i;
	const struct cmd_set *panel_on_cmds;
	const struct hx83112a_config *config;
	u32 num_cmds;

	if (ctx->prepared)
		return 0;

	ret = truly_hx83112a_power_on(ctx);
	if (ret < 0)
		return ret;

	ctx->dsi->mode_flags |= MIPI_DSI_MODE_LPM;

	config = ctx->config;
	panel_on_cmds = config->panel_on_cmds;
	num_cmds = config->num_on_cmds;

	for (i = 0; i < num_cmds; i++) {
		ret = truly_dcs_write_buf(panel,
				panel_on_cmds[i].size,
					panel_on_cmds[i].commands);
		if (ret < 0) {
			DRM_DEV_ERROR(ctx->dev,
				"cmd set tx failed i = %d ret = %d\n",
					i, ret);
			goto power_off;
		}
	}

	ret = truly_dcs_write(panel, MIPI_DCS_EXIT_SLEEP_MODE);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->dev,
			"exit_sleep_mode cmd failed ret = %d\n",
			ret);
		goto power_off;
	}

	/* Per DSI spec wait 120ms after sending exit sleep DCS command */
	msleep(120);

	ret = truly_dcs_write(panel, MIPI_DCS_SET_DISPLAY_ON);
	if (ret < 0) {
		DRM_DEV_ERROR(ctx->dev,
			"set_display_on cmd failed ret = %d\n", ret);
		goto power_off;
	}

	/* Per DSI spec wait 120ms after sending set_display_on DCS command */
	msleep(120);

	ctx->prepared = true;

	return 0;

power_off:
	if (truly_hx83112a_power_off(ctx))
		DRM_DEV_ERROR(ctx->dev, "power_off failed\n");
	return ret;
}

static int truly_hx83112a_enable(struct drm_panel *panel)
{
	struct truly_hx83112a *ctx = panel_to_ctx(panel);
	int ret;
	#ifdef CONFIG_DRM
	struct msm_drm_notifier notifier_data;
	int blank;
	#endif

	if (ctx->enabled)
		return 0;

	DRM_DEV_INFO(ctx->dev, "At this point, should send an event to frame buffer so it can initialize HX83112 for touch panel\n");

	if (ctx->backlight) {
		ret = backlight_enable(ctx->backlight);
		if (ret < 0) {
			DRM_DEV_ERROR(ctx->dev, "backlight enable failed %d\n",
						  ret);
		}
		else {
			#ifdef CONFIG_DRM
			DRM_DEV_INFO(ctx->dev, "backlight enable SUCCESS %d\n", ret);
			{
				blank = MSM_DRM_BLANK_UNBLANK;
				notifier_data.data = &blank;
				notifier_data.id = 0x1402;
				DRM_DEV_INFO(ctx->dev, "Notify early unblank\n");
				msm_drm_notifier_call_chain(MSM_DRM_EVENT_BLANK, &notifier_data);
			}
			#elif defined(CONFIG_FB)
			// TODO: include FB support
			#endif
		}
	}

	ctx->enabled = true;

	return 0;
}

static int truly_hx83112a_get_modes(struct drm_panel *panel)
{
	struct drm_connector *connector = panel->connector;
	struct truly_hx83112a *ctx = panel_to_ctx(panel);
	struct drm_display_mode *mode;
	const struct hx83112a_config *config;

	config = ctx->config;
	mode = drm_mode_create(connector->dev);
	if (!mode) {
		DRM_DEV_ERROR(ctx->dev,
			"failed to create a new display mode\n");
		return 0;
	}

	connector->display_info.width_mm = config->width_mm;
	connector->display_info.height_mm = config->height_mm;
	drm_mode_copy(mode, config->dm);
	mode->type = DRM_MODE_TYPE_DRIVER | DRM_MODE_TYPE_PREFERRED;
	drm_mode_probed_add(connector, mode);

	return 1;
}

static const struct drm_panel_funcs truly_hx83112a_drm_funcs = {
	.disable = truly_hx83112a_disable,
	.unprepare = truly_hx83112a_unprepare,
	.prepare = truly_hx83112a_prepare,
	.enable = truly_hx83112a_enable,
	.get_modes = truly_hx83112a_get_modes,
};

static int truly_hx83112a_panel_add(struct truly_hx83112a *ctx)
{
	struct device *dev = ctx->dev;
	int ret, i;
	const struct hx83112a_config *config;

	config = ctx->config;
	for (i = 0; i < ARRAY_SIZE(ctx->supplies); i++)
		ctx->supplies[i].supply = regulator_names[i];

	ret = devm_regulator_bulk_get(dev, ARRAY_SIZE(ctx->supplies),
				      ctx->supplies);
	if (ret < 0)
		return ret;

	ctx->reset_gpio = devm_gpiod_get(dev, "reset", GPIOD_OUT_LOW);
	if (IS_ERR(ctx->reset_gpio)) {
		DRM_DEV_ERROR(dev, "cannot get reset gpio %ld\n",
			PTR_ERR(ctx->reset_gpio));
		return PTR_ERR(ctx->reset_gpio);
	}

	drm_panel_init(&ctx->panel, dev, &truly_hx83112a_drm_funcs,
		       DRM_MODE_CONNECTOR_DSI);
	ctx->panel.dev = dev;
	ctx->panel.funcs = &truly_hx83112a_drm_funcs;
	drm_panel_add(&ctx->panel);

	return 0;
}

static const struct drm_display_mode qsip_7c_1080p_mode = {
	.name = "1080x2160",
	.clock = 154122,
	.hdisplay = 1080,
	.hsync_start = 1080 + 42,
	.hsync_end = 1080 + 42 + 10,
	.htotal = 1080 + 42 + 10 + 42,
	.vdisplay = 2160,
	.vsync_start = 2160 + 10,
	.vsync_end = 2160 + 10 + 3,
	.vtotal = 2160 + 10 + 3 + 15,
	.vrefresh = 60,
	.flags = 0,
};

static const struct hx83112a_config hx83112a_dir = {
	.width_mm = 74,
	.height_mm = 131,
	.panel_name = "qsip_7c_1080p_panel",
	.dm = &qsip_7c_1080p_mode,
	.panel_on_cmds = qsip7c_1080p_panel_magic_cmds,
	.num_on_cmds = ARRAY_SIZE(qsip7c_1080p_panel_magic_cmds),
};

static int truly_hx83112a_probe(struct mipi_dsi_device *dsi)
{
	struct device *dev = &dsi->dev;
	struct truly_hx83112a *ctx;
	int ret = 0;

	DRM_DEV_INFO(dev, "####JOCO####: Hx83112a Probe....\n");
	ctx = devm_kzalloc(dev, sizeof(*ctx), GFP_KERNEL);

	if (!ctx)
		return -ENOMEM;

	ctx->config = of_device_get_match_data(dev);

	if (!ctx->config) {
		dev_err(dev, "missing device configuration\n");
		return -ENODEV;
	}

	mipi_dsi_set_drvdata(dsi, ctx);

	ctx->dev = dev;
	ctx->dsi = dsi;

	ret = truly_hx83112a_panel_add(ctx);
	if (ret) {
		DRM_DEV_ERROR(dev, "failed to add panel\n");
		goto err_panel_add;
	}

	dsi->lanes = 4;
	dsi->format = MIPI_DSI_FMT_RGB888;
	dsi->mode_flags = MIPI_DSI_MODE_VIDEO | MIPI_DSI_MODE_LPM |
		MIPI_DSI_CLOCK_NON_CONTINUOUS;
	ret = mipi_dsi_attach(dsi);
	if (ret < 0) {
		DRM_DEV_ERROR(dev,
			"dsi attach failed ret = %d\n", ret);
		goto err_dsi_attach;
	}
	
	ctx->backlight = backlight_device_get_by_type(BACKLIGHT_RAW);
	if (!(ctx->backlight)) {
		DRM_DEV_ERROR(dev,
			"Backlight device list empty\n");
		goto err_bl;
	}

	return 0;

err_bl:
	mipi_dsi_detach(dsi);
err_dsi_attach:
	drm_panel_remove(&ctx->panel);
err_panel_add:
	mipi_dsi_device_unregister(dsi);
	return ret;
}

static int truly_hx83112a_remove(struct mipi_dsi_device *dsi)
{
	struct truly_hx83112a *ctx = mipi_dsi_get_drvdata(dsi);

	if (ctx->dsi) {
		mipi_dsi_detach(ctx->dsi);
		mipi_dsi_device_unregister(ctx->dsi);
	}

	drm_panel_remove(&ctx->panel);
	return 0;
}

static const struct of_device_id truly_hx83112a_of_match[] = {
	{
		.compatible = "truly,hx83112a-1080p-display",
		.data = &hx83112a_dir,
	},
	{ }
};
MODULE_DEVICE_TABLE(of, truly_hx83112a_of_match);

static struct mipi_dsi_driver truly_hx83112a_driver = {
	.driver = {
		.name = "panel-truly-hx83112a",
		.of_match_table = truly_hx83112a_of_match,
	},
	.probe = truly_hx83112a_probe,
	.remove = truly_hx83112a_remove,
};
module_mipi_dsi_driver(truly_hx83112a_driver);

MODULE_DESCRIPTION("Truly hx83112a DSI Panel Driver");
MODULE_LICENSE("GPL v2");
