// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2021 MediaTek Inc.
 */
#include <linux/backlight.h>
#include <drm/drm_mipi_dsi.h>
#include <drm/drm_panel.h>
#include <drm/drm_modes.h>
#include <linux/delay.h>
#include <drm/drm_connector.h>
#include <drm/drm_device.h>
#include <drm/display/drm_dsc_helper.h>
#include <drm/display/drm_dsc.h>
#include <linux/gpio/consumer.h>
#include <linux/regulator/consumer.h>
#include <video/mipi_display.h>
#include <video/of_videomode.h>
#include <video/videomode.h>
#include <linux/module.h>
#include <linux/of_platform.h>
#include <linux/of_graph.h>
#include <linux/platform_device.h>
#include "gate_i2c.h"
#include "rt4831a.h"

struct panel_desc {
	const struct drm_display_mode *modes;
	unsigned int bpc;
	/**
	 * @width_mm: width of the panel's active display area
	 * @height_mm: height of the panel's active display area
	 */
	struct {
		unsigned int width_mm;
		unsigned int height_mm;
	} size;
	unsigned long mode_flags;
	enum mipi_dsi_pixel_format format;
	const struct panel_init_cmd *init_cmds;
	unsigned int lanes;
};
struct boe {
	struct device *dev;
	struct mipi_dsi_device *dsi;
	struct drm_panel panel;
	struct backlight_device *backlight;
	struct gpio_desc *reset_gpio;
	struct gpio_desc *bias_pos;
	struct gpio_desc *bias_neg;
	struct regulator *reg;
	bool prepared;
	bool enabled;
	int error;
	unsigned int gate_ic;
	bool display_dual_swap;
	struct drm_dsc_config dsc;
	bool dsc_enable;
	char pps_table[128];
};
#define boe_dcs_write_seq(ctx, seq...)                                     \
	({                                                                     \
		const u8 d[] = {seq};                                          \
		BUILD_BUG_ON_MSG(ARRAY_SIZE(d) > 64,                           \
				 "DCS sequence too big for stack");            \
		boe_dcs_write(ctx, d, ARRAY_SIZE(d));                      \
	})
#define boe_dcs_write_seq_static(ctx, seq...)                              \
	({                                                                     \
		static const u8 d[] = {seq};                                   \
		boe_dcs_write(ctx, d, ARRAY_SIZE(d));                      \
	})
#define DSC_SLICE_NUM (2)
static inline struct boe *panel_to_boe(struct drm_panel *panel)
{
	return container_of(panel, struct boe, panel);
}

static void boe_dcs_write(struct boe *ctx, const void *data, size_t len)
{
	struct mipi_dsi_device *dsi = to_mipi_dsi_device(ctx->dev);
	ssize_t ret;
	char *addr;
	if (ctx->error < 0)
		return;
	addr = (char *)data;
	if ((int)*addr < 0xB0)
		ret = mipi_dsi_dcs_write_buffer(dsi, data, len);
	else
		ret = mipi_dsi_generic_write(dsi, data, len);
	if (ret < 0) {
		dev_err(ctx->dev, "error %zd writing seq: %ph\n", ret, data);
		ctx->error = ret;
	}
}
/* rc_buf_thresh will right shift 6bits (which means the values here will be divided by 64)
 * when setting to PPS8~PPS11 registers in mtk_dsc_config() function, so the original values
 * need left sihft 6bit (which means the original values are multiplied by 64), so that
 * PPS8~PPS11 registers can get right setting
 */
static void boe_panel_init(struct boe *ctx)
{
	pr_info("%s +\n", __func__);

	gpiod_set_value(ctx->reset_gpio, 1);
	usleep_range(10 * 1000, 15 * 1000);
	gpiod_set_value(ctx->reset_gpio, 0);
	usleep_range(10 * 1000, 15 * 1000);
	gpiod_set_value(ctx->reset_gpio, 1);
	usleep_range(10 * 1000, 15 * 1000);

	boe_dcs_write_seq_static(ctx, 0xFF, 0x20);
	boe_dcs_write_seq_static(ctx, 0xFB, 0x01);
	boe_dcs_write_seq_static(ctx, 0x08, 0x23);
	boe_dcs_write_seq_static(ctx, 0x10, 0x46);
	boe_dcs_write_seq_static(ctx, 0x44, 0x02);
	boe_dcs_write_seq_static(ctx, 0x65, 0xEE);
	boe_dcs_write_seq_static(ctx, 0x6D, 0xEE);
	boe_dcs_write_seq_static(ctx, 0x78, 0x93);
	boe_dcs_write_seq_static(ctx, 0x89, 0x73);
	boe_dcs_write_seq_static(ctx, 0x8A, 0x73);
	boe_dcs_write_seq_static(ctx, 0x8D, 0xAF);
	boe_dcs_write_seq_static(ctx, 0x95, 0xEB);
	boe_dcs_write_seq_static(ctx, 0x96, 0xEB);
	boe_dcs_write_seq_static(ctx, 0xB0, 0x00, 0x00, 0x00, 0x29, 0x00, 0x5F, 0x00,
			0x87, 0x00, 0xA6, 0x00, 0xC1, 0x00, 0xD8, 0x00, 0xEC);
	boe_dcs_write_seq_static(ctx, 0xB1, 0x00, 0xFE, 0x01, 0x38, 0x01, 0x63, 0x01,
			0xA3, 0x01, 0xD3, 0x02, 0x1B, 0x02, 0x54, 0x02, 0x55);
	boe_dcs_write_seq_static(ctx, 0xB2, 0x02, 0x8C, 0x02, 0xC9, 0x02, 0xF1, 0x03,
			0x24, 0x03, 0x45, 0x03, 0x71, 0x03, 0x7F, 0x03, 0x8E);
	boe_dcs_write_seq_static(ctx, 0xB3, 0x03, 0x9E, 0x03, 0xAE, 0x03, 0xD0, 0x03,
			0xF0, 0x03, 0xFE, 0x03, 0xFF, 0x00, 0x00);
	boe_dcs_write_seq_static(ctx, 0xB4, 0x00, 0x00, 0x00, 0x29, 0x00, 0x5F, 0x00,
			0x87, 0x00, 0xA6, 0x00, 0xC1, 0x00, 0xD8, 0x00, 0xEC);
	boe_dcs_write_seq_static(ctx, 0xB5, 0x00, 0xFE, 0x01, 0x38, 0x01, 0x63, 0x01,
			0xA3, 0x01, 0xD3, 0x02, 0x1B, 0x02, 0x54, 0x02, 0x55);
	boe_dcs_write_seq_static(ctx, 0xB6, 0x02, 0x8C, 0x02, 0xC9, 0x02, 0xF1, 0x03,
			0x24, 0x03, 0x45, 0x03, 0x71, 0x03, 0x7F, 0x03, 0x8E);
	boe_dcs_write_seq_static(ctx, 0xB7, 0x03, 0x9E, 0x03, 0xAE, 0x03, 0xD0, 0x03,
			0xF0, 0x03, 0xFE, 0x03, 0xFF, 0x00, 0x00);
	boe_dcs_write_seq_static(ctx, 0xB8, 0x00, 0x00, 0x00, 0x29, 0x00, 0x5F, 0x00,
			0x87, 0x00, 0xA6, 0x00, 0xC1, 0x00, 0xD8, 0x00, 0xEC);
	boe_dcs_write_seq_static(ctx, 0xB9, 0x00, 0xFE, 0x01, 0x38, 0x01, 0x63, 0x01,
			0xA3, 0x01, 0xD3, 0x02, 0x1B, 0x02, 0x54, 0x02, 0x55);
	boe_dcs_write_seq_static(ctx, 0xBA, 0x02, 0x8C, 0x02, 0xC9, 0x02, 0xF1, 0x03,
			0x24, 0x03, 0x45, 0x03, 0x71, 0x03, 0x7F, 0x03, 0x8E);
	boe_dcs_write_seq_static(ctx, 0xBB, 0x03, 0x9E, 0x03, 0xAE, 0x03, 0xD0, 0x03,
			0xF0, 0x03, 0xFE, 0x03, 0xFF, 0x00, 0x00);
	boe_dcs_write_seq_static(ctx, 0xC6, 0xD8);
	boe_dcs_write_seq_static(ctx, 0xC7, 0x54);
	boe_dcs_write_seq_static(ctx, 0xC8, 0x53);
	boe_dcs_write_seq_static(ctx, 0xC9, 0x42);
	boe_dcs_write_seq_static(ctx, 0xCA, 0x31);
	boe_dcs_write_seq_static(ctx, 0xCC, 0x22);
	boe_dcs_write_seq_static(ctx, 0xCD, 0x53);
	boe_dcs_write_seq_static(ctx, 0xCE, 0x54);
	boe_dcs_write_seq_static(ctx, 0xCF, 0xA6);
	boe_dcs_write_seq_static(ctx, 0xD0, 0xA4);
	boe_dcs_write_seq_static(ctx, 0xD1, 0xF8);
	boe_dcs_write_seq_static(ctx, 0xD2, 0xD8);
	boe_dcs_write_seq_static(ctx, 0xD3, 0x54);
	boe_dcs_write_seq_static(ctx, 0xD4, 0x53);
	boe_dcs_write_seq_static(ctx, 0xD5, 0x42);
	boe_dcs_write_seq_static(ctx, 0xD6, 0x31);
	boe_dcs_write_seq_static(ctx, 0xD8, 0x22);
	boe_dcs_write_seq_static(ctx, 0xD9, 0x53);
	boe_dcs_write_seq_static(ctx, 0xDA, 0x54);
	boe_dcs_write_seq_static(ctx, 0xDB, 0xA6);
	boe_dcs_write_seq_static(ctx, 0xDC, 0xA4);
	boe_dcs_write_seq_static(ctx, 0xDD, 0xF8);
	boe_dcs_write_seq_static(ctx, 0xDE, 0xD8);
	boe_dcs_write_seq_static(ctx, 0xDF, 0x54);
	boe_dcs_write_seq_static(ctx, 0xE0, 0x53);
	boe_dcs_write_seq_static(ctx, 0xE1, 0x42);
	boe_dcs_write_seq_static(ctx, 0xE2, 0x31);
	boe_dcs_write_seq_static(ctx, 0xE4, 0x22);
	boe_dcs_write_seq_static(ctx, 0xE5, 0x53);
	boe_dcs_write_seq_static(ctx, 0xE6, 0x54);
	boe_dcs_write_seq_static(ctx, 0xE7, 0xA6);
	boe_dcs_write_seq_static(ctx, 0xE8, 0xA4);
	boe_dcs_write_seq_static(ctx, 0xE9, 0xF8);

	boe_dcs_write_seq_static(ctx, 0xFF, 0x21);
	boe_dcs_write_seq_static(ctx, 0xFB, 0x01);
	boe_dcs_write_seq_static(ctx, 0xB0, 0x00, 0x00, 0x00, 0x29, 0x00, 0x5F, 0x00,
			0x87, 0x00, 0xA6, 0x00, 0xC1, 0x00, 0xD8, 0x00, 0xEC);
	boe_dcs_write_seq_static(ctx, 0xB1, 0x00, 0xFE, 0x01, 0x38, 0x01, 0x63, 0x01,
			0xA3, 0x01, 0xD3, 0x02, 0x1B, 0x02, 0x54, 0x02, 0x55);
	boe_dcs_write_seq_static(ctx, 0xB2, 0x02, 0x8C, 0x02, 0xC9, 0x02, 0xF1, 0x03,
			0x24, 0x03, 0x45, 0x03, 0x71, 0x03, 0x7F, 0x03, 0x8E);
	boe_dcs_write_seq_static(ctx, 0xB3, 0x03, 0x9E, 0x03, 0xAE, 0x03, 0xD0, 0x03,
			0xF0, 0x03, 0xFE, 0x03, 0xFF, 0x00, 0x00);
	boe_dcs_write_seq_static(ctx, 0xB4, 0x00, 0x00, 0x00, 0x29, 0x00, 0x5F, 0x00,
			0x87, 0x00, 0xA6, 0x00, 0xC1, 0x00, 0xD8, 0x00, 0xEC);
	boe_dcs_write_seq_static(ctx, 0xB5, 0x00, 0xFE, 0x01, 0x38, 0x01, 0x63, 0x01,
			0xA3, 0x01, 0xD3, 0x02, 0x1B, 0x02, 0x54, 0x02, 0x55);
	boe_dcs_write_seq_static(ctx, 0xB6, 0x02, 0x8C, 0x02, 0xC9, 0x02, 0xF1, 0x03,
			0x24, 0x03, 0x45, 0x03, 0x71, 0x03, 0x7F, 0x03, 0x8E);
	boe_dcs_write_seq_static(ctx, 0xB7, 0x03, 0x9E, 0x03, 0xAE, 0x03, 0xD0, 0x03,
			0xF0, 0x03, 0xFE, 0x03, 0xFF, 0x00, 0x00);
	boe_dcs_write_seq_static(ctx, 0xB8, 0x00, 0x00, 0x00, 0x29, 0x00, 0x5F, 0x00,
			0x87, 0x00, 0xA6, 0x00, 0xC1, 0x00, 0xD8, 0x00, 0xEC);
	boe_dcs_write_seq_static(ctx, 0xB9, 0x00, 0xFE, 0x01, 0x38, 0x01, 0x63, 0x01,
			0xA3, 0x01, 0xD3, 0x02, 0x1B, 0x02, 0x54, 0x02, 0x55);
	boe_dcs_write_seq_static(ctx, 0xBA, 0x02, 0x8C, 0x02, 0xC9, 0x02, 0xF1, 0x03,
			0x24, 0x03, 0x45, 0x03, 0x71, 0x03, 0x7F, 0x03, 0x8E);
	boe_dcs_write_seq_static(ctx, 0xBB, 0x03, 0x9E, 0x03, 0xAE, 0x03, 0xD0, 0x03,
			0xF0, 0x03, 0xFE, 0x03, 0xFF, 0x00, 0x00);

	boe_dcs_write_seq_static(ctx, 0xFF, 0x23);
	boe_dcs_write_seq_static(ctx, 0xFB, 0x01);
	boe_dcs_write_seq_static(ctx, 0x75, 0x03, 0x00);
	boe_dcs_write_seq_static(ctx, 0x76, 0x07, 0x02);
	boe_dcs_write_seq_static(ctx, 0x77, 0x03, 0x05);
	boe_dcs_write_seq_static(ctx, 0x78, 0x01, 0x02);
	boe_dcs_write_seq_static(ctx, 0x7A, 0xCD, 0x63);
	boe_dcs_write_seq_static(ctx, 0x7B, 0xA0, 0x70);
	boe_dcs_write_seq_static(ctx, 0x7C, 0x2D, 0x32);
	boe_dcs_write_seq_static(ctx, 0x7E, 0x00, 0x10);
	boe_dcs_write_seq_static(ctx, 0xBA, 0x3A, 0x7A);
	boe_dcs_write_seq_static(ctx, 0xBB, 0x39, 0x7C);
	boe_dcs_write_seq_static(ctx, 0xBC, 0x04, 0x00, 0x3C);

	boe_dcs_write_seq_static(ctx, 0xFF, 0x24);
	boe_dcs_write_seq_static(ctx, 0xFB, 0x01);
	boe_dcs_write_seq_static(ctx, 0x00, 0x27, 0x0D, 0x0C, 0x0F, 0x0E, 0x28, 0x28,
			0x26, 0x26, 0x3A, 0x04, 0x05, 0x23, 0x03, 0x22, 0x29);
	boe_dcs_write_seq_static(ctx, 0x01, 0x29, 0x08, 0x30, 0x2E, 0x2C, 0x30, 0x2E,
			0x2C);
	boe_dcs_write_seq_static(ctx, 0x02, 0x27, 0x0D, 0x0C, 0x0F, 0x0E, 0x28, 0x28,
			0x26, 0x26, 0x3A, 0x04, 0x05, 0x25, 0x03, 0x24, 0x29);
	boe_dcs_write_seq_static(ctx, 0x03, 0x29, 0x08, 0x30, 0x2E, 0x2C, 0x30, 0x2E,
			0x2C);
	boe_dcs_write_seq_static(ctx, 0x17, 0x41, 0x25, 0x63, 0xA7, 0x8B, 0xC9, 0x41,
			0x25, 0x63, 0xA7, 0x8B, 0xC9);
	boe_dcs_write_seq_static(ctx, 0x1C, 0x80);
	boe_dcs_write_seq_static(ctx, 0x2F, 0x02);
	boe_dcs_write_seq_static(ctx, 0x30, 0x01);
	boe_dcs_write_seq_static(ctx, 0x31, 0x02);
	boe_dcs_write_seq_static(ctx, 0x32, 0x03);
	boe_dcs_write_seq_static(ctx, 0x33, 0x04);
	boe_dcs_write_seq_static(ctx, 0x34, 0x05);
	boe_dcs_write_seq_static(ctx, 0x35, 0x06);
	boe_dcs_write_seq_static(ctx, 0x36, 0x07);
	boe_dcs_write_seq_static(ctx, 0x37, 0x22);
	boe_dcs_write_seq_static(ctx, 0x3A, 0x05);
	boe_dcs_write_seq_static(ctx, 0x3B, 0x61);
	boe_dcs_write_seq_static(ctx, 0x3D, 0x02);
	boe_dcs_write_seq_static(ctx, 0x3F, 0x0B);
	boe_dcs_write_seq_static(ctx, 0x47, 0x24);
	boe_dcs_write_seq_static(ctx, 0x4B, 0x61);
	boe_dcs_write_seq_static(ctx, 0x4C, 0x01);
	boe_dcs_write_seq_static(ctx, 0x55, 0x0A, 0x0A);
	boe_dcs_write_seq_static(ctx, 0x56, 0x04);
	boe_dcs_write_seq_static(ctx, 0x58, 0x10);
	boe_dcs_write_seq_static(ctx, 0x59, 0x10);
	boe_dcs_write_seq_static(ctx, 0x5A, 0x05);
	boe_dcs_write_seq_static(ctx, 0x5B, 0x63);
	boe_dcs_write_seq_static(ctx, 0x60, 0x71, 0x70);
	boe_dcs_write_seq_static(ctx, 0x61, 0x30);
	boe_dcs_write_seq_static(ctx, 0x72, 0x80);
	boe_dcs_write_seq_static(ctx, 0x92, 0x66, 0x01, 0x24);
	boe_dcs_write_seq_static(ctx, 0x93, 0x1A, 0x00);
	boe_dcs_write_seq_static(ctx, 0x94, 0xB8, 0x00);
	boe_dcs_write_seq_static(ctx, 0x95, 0x09);
	boe_dcs_write_seq_static(ctx, 0x96, 0x80, 0xBA, 0x00);
	boe_dcs_write_seq_static(ctx, 0x9A, 0x0B);
	boe_dcs_write_seq_static(ctx, 0xA5, 0x00);
	boe_dcs_write_seq_static(ctx, 0xAA, 0x92, 0x92, 0x24);
	boe_dcs_write_seq_static(ctx, 0xAB, 0x22);
	boe_dcs_write_seq_static(ctx, 0xC2, 0xC4, 0x00, 0x01);
	boe_dcs_write_seq_static(ctx, 0xC4, 0x2A);
	boe_dcs_write_seq_static(ctx, 0xC8, 0x03);
	boe_dcs_write_seq_static(ctx, 0xC9, 0x08);
	boe_dcs_write_seq_static(ctx, 0xCA, 0x03);
	boe_dcs_write_seq_static(ctx, 0xD4, 0x03);
	boe_dcs_write_seq_static(ctx, 0xD6, 0x46);
	boe_dcs_write_seq_static(ctx, 0xD7, 0x35);
	boe_dcs_write_seq_static(ctx, 0xD8, 0x25);
	boe_dcs_write_seq_static(ctx, 0xD9, 0x12);
	boe_dcs_write_seq_static(ctx, 0xDB, 0x08);
	boe_dcs_write_seq_static(ctx, 0xDD, 0x45);
	boe_dcs_write_seq_static(ctx, 0xDE, 0x02);
	boe_dcs_write_seq_static(ctx, 0xDF, 0x08);
	boe_dcs_write_seq_static(ctx, 0xE1, 0x08);
	boe_dcs_write_seq_static(ctx, 0xE3, 0x08);
	boe_dcs_write_seq_static(ctx, 0xE5, 0x08);
	boe_dcs_write_seq_static(ctx, 0xE9, 0x08);
	boe_dcs_write_seq_static(ctx, 0xEB, 0x08);
	boe_dcs_write_seq_static(ctx, 0xEF, 0x08);
	boe_dcs_write_seq_static(ctx, 0xF1, 0x23);
	boe_dcs_write_seq_static(ctx, 0xF2, 0x23);
	boe_dcs_write_seq_static(ctx, 0xF3, 0x23);
	boe_dcs_write_seq_static(ctx, 0xF4, 0x22);
	boe_dcs_write_seq_static(ctx, 0xF5, 0x23);
	boe_dcs_write_seq_static(ctx, 0xF6, 0x23);
	boe_dcs_write_seq_static(ctx, 0xF7, 0x24);

	boe_dcs_write_seq_static(ctx, 0xFF, 0x25);
	boe_dcs_write_seq_static(ctx, 0xFB, 0x01);
	boe_dcs_write_seq_static(ctx, 0x05, 0x00);
	boe_dcs_write_seq_static(ctx, 0x14, 0x49);
	boe_dcs_write_seq_static(ctx, 0x15, 0x01);
	boe_dcs_write_seq_static(ctx, 0x16, 0xE7);
	boe_dcs_write_seq_static(ctx, 0x1F, 0x05);
	boe_dcs_write_seq_static(ctx, 0x20, 0x63);
	boe_dcs_write_seq_static(ctx, 0x23, 0x09);
	boe_dcs_write_seq_static(ctx, 0x24, 0x17);
	boe_dcs_write_seq_static(ctx, 0x26, 0x05);
	boe_dcs_write_seq_static(ctx, 0x27, 0x63);
	boe_dcs_write_seq_static(ctx, 0x2A, 0x09);
	boe_dcs_write_seq_static(ctx, 0x2B, 0x17);
	boe_dcs_write_seq_static(ctx, 0x33, 0x05);
	boe_dcs_write_seq_static(ctx, 0x34, 0x63);
	boe_dcs_write_seq_static(ctx, 0x37, 0x09);
	boe_dcs_write_seq_static(ctx, 0x38, 0x17);
	boe_dcs_write_seq_static(ctx, 0x39, 0x09);
	boe_dcs_write_seq_static(ctx, 0x3B, 0x00);
	boe_dcs_write_seq_static(ctx, 0x3F, 0x20);
	boe_dcs_write_seq_static(ctx, 0x40, 0x00);
	boe_dcs_write_seq_static(ctx, 0x42, 0x04);
	boe_dcs_write_seq_static(ctx, 0x44, 0x05);
	boe_dcs_write_seq_static(ctx, 0x45, 0x61);
	boe_dcs_write_seq_static(ctx, 0x47, 0x61);
	boe_dcs_write_seq_static(ctx, 0x48, 0x05);
	boe_dcs_write_seq_static(ctx, 0x49, 0x63);
	boe_dcs_write_seq_static(ctx, 0x4C, 0x09);
	boe_dcs_write_seq_static(ctx, 0x4D, 0x17);
	boe_dcs_write_seq_static(ctx, 0x4E, 0x09);
	boe_dcs_write_seq_static(ctx, 0x50, 0x05);
	boe_dcs_write_seq_static(ctx, 0x51, 0x63);
	boe_dcs_write_seq_static(ctx, 0x54, 0x09);
	boe_dcs_write_seq_static(ctx, 0x55, 0x17);
	boe_dcs_write_seq_static(ctx, 0x56, 0x09);
	boe_dcs_write_seq_static(ctx, 0x5B, 0xA0);
	boe_dcs_write_seq_static(ctx, 0x5D, 0x05);
	boe_dcs_write_seq_static(ctx, 0x5E, 0x61);
	boe_dcs_write_seq_static(ctx, 0x60, 0x61);
	boe_dcs_write_seq_static(ctx, 0x61, 0x05);
	boe_dcs_write_seq_static(ctx, 0x62, 0x63);
	boe_dcs_write_seq_static(ctx, 0x65, 0x09);
	boe_dcs_write_seq_static(ctx, 0x66, 0x17);
	boe_dcs_write_seq_static(ctx, 0x67, 0x09);
	boe_dcs_write_seq_static(ctx, 0x6A, 0x01);
	boe_dcs_write_seq_static(ctx, 0x6B, 0x44);
	boe_dcs_write_seq_static(ctx, 0x6C, 0x0D);
	boe_dcs_write_seq_static(ctx, 0x6D, 0x0D);
	boe_dcs_write_seq_static(ctx, 0x6E, 0x1A);
	boe_dcs_write_seq_static(ctx, 0x6F, 0x1A);
	boe_dcs_write_seq_static(ctx, 0x79, 0x77);
	boe_dcs_write_seq_static(ctx, 0x7B, 0x00);
	boe_dcs_write_seq_static(ctx, 0x7D, 0x77);
	boe_dcs_write_seq_static(ctx, 0x7F, 0x00);
	boe_dcs_write_seq_static(ctx, 0x81, 0x77);
	boe_dcs_write_seq_static(ctx, 0x83, 0x00);
	boe_dcs_write_seq_static(ctx, 0xC6, 0x10);
	boe_dcs_write_seq_static(ctx, 0xDC, 0x9B);
	boe_dcs_write_seq_static(ctx, 0xDD, 0x02);
	boe_dcs_write_seq_static(ctx, 0xDE, 0x2C);

	boe_dcs_write_seq_static(ctx, 0xFF, 0x26);
	boe_dcs_write_seq_static(ctx, 0xFB, 0x01);
	boe_dcs_write_seq_static(ctx, 0x04, 0x75);
	boe_dcs_write_seq_static(ctx, 0x0A, 0x05);
	boe_dcs_write_seq_static(ctx, 0x0C, 0x08);
	boe_dcs_write_seq_static(ctx, 0x0D, 0x00);
	boe_dcs_write_seq_static(ctx, 0x0F, 0x03);
	boe_dcs_write_seq_static(ctx, 0x13, 0xC8);
	boe_dcs_write_seq_static(ctx, 0x14, 0xCD);
	boe_dcs_write_seq_static(ctx, 0x16, 0x10);
	boe_dcs_write_seq_static(ctx, 0x19, 0x1C, 0x1D, 0x16, 0x1D);
	boe_dcs_write_seq_static(ctx, 0x1A, 0xDB, 0xB1, 0xA4, 0xB1);
	boe_dcs_write_seq_static(ctx, 0x1B, 0x1B, 0x1C, 0x1C, 0x1C);
	boe_dcs_write_seq_static(ctx, 0x1C, 0xFB, 0xD1, 0xD1, 0xD1);
	boe_dcs_write_seq_static(ctx, 0x1D, 0x00);
	boe_dcs_write_seq_static(ctx, 0x1E, 0x88);
	boe_dcs_write_seq_static(ctx, 0x1F, 0x66);
	boe_dcs_write_seq_static(ctx, 0x24, 0x01);
	boe_dcs_write_seq_static(ctx, 0x25, 0x4A);
	boe_dcs_write_seq_static(ctx, 0x2A, 0x1C, 0x1D, 0x16, 0x1D);
	boe_dcs_write_seq_static(ctx, 0x2B, 0xD3, 0xA9, 0x9C, 0xA9);
	boe_dcs_write_seq_static(ctx, 0x2D, 0x00, 0x00, 0x00, 0x0E, 0x00, 0xC0, 0x0F,
			0x04, 0x00);
	boe_dcs_write_seq_static(ctx, 0x2F, 0x0B);
	boe_dcs_write_seq_static(ctx, 0x30, 0x66);
	boe_dcs_write_seq_static(ctx, 0x32, 0x66);
	boe_dcs_write_seq_static(ctx, 0x34, 0x11);
	boe_dcs_write_seq_static(ctx, 0x35, 0x11);
	boe_dcs_write_seq_static(ctx, 0x36, 0x91);
	boe_dcs_write_seq_static(ctx, 0x37, 0x78);
	boe_dcs_write_seq_static(ctx, 0x38, 0x06);
	boe_dcs_write_seq_static(ctx, 0x3A, 0x66);
	boe_dcs_write_seq_static(ctx, 0x3D, 0x00, 0x80, 0x28, 0x20);
	boe_dcs_write_seq_static(ctx, 0x3F, 0x00);
	boe_dcs_write_seq_static(ctx, 0x40, 0x64);
	boe_dcs_write_seq_static(ctx, 0x41, 0x86);
	boe_dcs_write_seq_static(ctx, 0x42, 0x64);
	boe_dcs_write_seq_static(ctx, 0x43, 0x01);
	boe_dcs_write_seq_static(ctx, 0x44, 0x4C);
	boe_dcs_write_seq_static(ctx, 0x45, 0x0B);
	boe_dcs_write_seq_static(ctx, 0x46, 0x64);
	boe_dcs_write_seq_static(ctx, 0x48, 0x64);
	boe_dcs_write_seq_static(ctx, 0x4A, 0x64);
	boe_dcs_write_seq_static(ctx, 0x4E, 0x61);
	boe_dcs_write_seq_static(ctx, 0x4F, 0x02);
	boe_dcs_write_seq_static(ctx, 0x50, 0x61);
	boe_dcs_write_seq_static(ctx, 0x52, 0x63);
	boe_dcs_write_seq_static(ctx, 0x53, 0x02);
	boe_dcs_write_seq_static(ctx, 0x54, 0x72);
	boe_dcs_write_seq_static(ctx, 0x58, 0x63);
	boe_dcs_write_seq_static(ctx, 0x5C, 0x63);
	boe_dcs_write_seq_static(ctx, 0x60, 0x05);
	boe_dcs_write_seq_static(ctx, 0x61, 0x63);
	boe_dcs_write_seq_static(ctx, 0x64, 0x05);
	boe_dcs_write_seq_static(ctx, 0x65, 0x63);
	boe_dcs_write_seq_static(ctx, 0x69, 0x05);
	boe_dcs_write_seq_static(ctx, 0x6A, 0x63);
	boe_dcs_write_seq_static(ctx, 0x6F, 0x61);
	boe_dcs_write_seq_static(ctx, 0x70, 0x02);
	boe_dcs_write_seq_static(ctx, 0x71, 0x61);
	boe_dcs_write_seq_static(ctx, 0x73, 0x62);
	boe_dcs_write_seq_static(ctx, 0x74, 0x02);
	boe_dcs_write_seq_static(ctx, 0x75, 0x72);
	boe_dcs_write_seq_static(ctx, 0x7C, 0x61);
	boe_dcs_write_seq_static(ctx, 0x7E, 0x02);
	boe_dcs_write_seq_static(ctx, 0x7F, 0x61);
	boe_dcs_write_seq_static(ctx, 0x80, 0xFF);
	boe_dcs_write_seq_static(ctx, 0x81, 0xFF);
	boe_dcs_write_seq_static(ctx, 0x82, 0x00, 0x4C, 0x4C, 0x4C);
	boe_dcs_write_seq_static(ctx, 0x84, 0x17, 0x17, 0x17);
	boe_dcs_write_seq_static(ctx, 0x8B, 0x8C);
	boe_dcs_write_seq_static(ctx, 0x8C, 0x04);
	boe_dcs_write_seq_static(ctx, 0x8D, 0x00);
	boe_dcs_write_seq_static(ctx, 0x8F, 0x00);
	boe_dcs_write_seq_static(ctx, 0x92, 0x51);
	boe_dcs_write_seq_static(ctx, 0x93, 0x4A);
	boe_dcs_write_seq_static(ctx, 0x94, 0xC2);
	boe_dcs_write_seq_static(ctx, 0x96, 0x11);
	boe_dcs_write_seq_static(ctx, 0x97, 0x00, 0x00);
	boe_dcs_write_seq_static(ctx, 0x99, 0x15, 0x1E, 0x04, 0x18);
	boe_dcs_write_seq_static(ctx, 0x9A, 0x30, 0x94, 0x3B, 0x29);
	boe_dcs_write_seq_static(ctx, 0x9B, 0x14, 0x1D, 0x07, 0x17);
	boe_dcs_write_seq_static(ctx, 0x9C, 0x52, 0xB4, 0x06, 0x4A);
	boe_dcs_write_seq_static(ctx, 0x9D, 0x15, 0x1E, 0x04, 0x18);
	boe_dcs_write_seq_static(ctx, 0x9E, 0x2A, 0x8C, 0x00, 0x22);
	boe_dcs_write_seq_static(ctx, 0xA7, 0x05);
	boe_dcs_write_seq_static(ctx, 0xC9, 0x00);
	boe_dcs_write_seq_static(ctx, 0xCD, 0x4A, 0x69);
	boe_dcs_write_seq_static(ctx, 0xCE, 0x48, 0x6B);
	boe_dcs_write_seq_static(ctx, 0xCF, 0x01, 0x00, 0x32);
	boe_dcs_write_seq_static(ctx, 0xD0, 0x00, 0x00);
	boe_dcs_write_seq_static(ctx, 0xD1, 0x00, 0x00);
	boe_dcs_write_seq_static(ctx, 0xD2, 0x2D);
	boe_dcs_write_seq_static(ctx, 0xD6, 0x01);
	boe_dcs_write_seq_static(ctx, 0xD7, 0x02);
	boe_dcs_write_seq_static(ctx, 0xD8, 0x03);
	boe_dcs_write_seq_static(ctx, 0xD9, 0x04);
	boe_dcs_write_seq_static(ctx, 0xDA, 0x05);
	boe_dcs_write_seq_static(ctx, 0xDB, 0x06);
	boe_dcs_write_seq_static(ctx, 0xDC, 0x07);
	boe_dcs_write_seq_static(ctx, 0xDD, 0x08);
	boe_dcs_write_seq_static(ctx, 0xDE, 0x09);
	boe_dcs_write_seq_static(ctx, 0xDF, 0x0A);
	boe_dcs_write_seq_static(ctx, 0xE0, 0x0B);
	boe_dcs_write_seq_static(ctx, 0xE1, 0x0C);
	boe_dcs_write_seq_static(ctx, 0xE2, 0x0D);
	boe_dcs_write_seq_static(ctx, 0xE3, 0x0E);
	boe_dcs_write_seq_static(ctx, 0xE4, 0x0F);
	boe_dcs_write_seq_static(ctx, 0xE5, 0x10);
	boe_dcs_write_seq_static(ctx, 0xE6, 0x11);
	boe_dcs_write_seq_static(ctx, 0xE7, 0x12);
	boe_dcs_write_seq_static(ctx, 0xE8, 0x13);
	boe_dcs_write_seq_static(ctx, 0xE9, 0x14);
	boe_dcs_write_seq_static(ctx, 0xEA, 0x15);
	boe_dcs_write_seq_static(ctx, 0xEB, 0x16);
	boe_dcs_write_seq_static(ctx, 0xEC, 0x17);
	boe_dcs_write_seq_static(ctx, 0xED, 0x18);
	boe_dcs_write_seq_static(ctx, 0xEE, 0x19);
	boe_dcs_write_seq_static(ctx, 0xEF, 0x1A);
	boe_dcs_write_seq_static(ctx, 0xF0, 0x1B);
	boe_dcs_write_seq_static(ctx, 0xF1, 0x1C);
	boe_dcs_write_seq_static(ctx, 0xF2, 0x1D);

	boe_dcs_write_seq_static(ctx, 0xFF, 0x27);
	boe_dcs_write_seq_static(ctx, 0xFB, 0x01);
	boe_dcs_write_seq_static(ctx, 0x13, 0x06);
	boe_dcs_write_seq_static(ctx, 0x50, 0x00);
	boe_dcs_write_seq_static(ctx, 0x58, 0x80);
	boe_dcs_write_seq_static(ctx, 0x59, 0x00);
	boe_dcs_write_seq_static(ctx, 0x5A, 0x00);
	boe_dcs_write_seq_static(ctx, 0x5B, 0xB5);
	boe_dcs_write_seq_static(ctx, 0x5C, 0x00);
	boe_dcs_write_seq_static(ctx, 0x5D, 0x00);
	boe_dcs_write_seq_static(ctx, 0x5E, 0x00);
	boe_dcs_write_seq_static(ctx, 0x5F, 0x00);
	boe_dcs_write_seq_static(ctx, 0x60, 0x00, 0x00);
	boe_dcs_write_seq_static(ctx, 0x61, 0x00, 0x00);
	boe_dcs_write_seq_static(ctx, 0x62, 0x00, 0x00);
	boe_dcs_write_seq_static(ctx, 0x63, 0x00, 0x00);
	boe_dcs_write_seq_static(ctx, 0x64, 0x00, 0x00);
	boe_dcs_write_seq_static(ctx, 0x65, 0x00, 0x00);
	boe_dcs_write_seq_static(ctx, 0x66, 0x00, 0x00);
	boe_dcs_write_seq_static(ctx, 0x67, 0x00, 0x00);
	boe_dcs_write_seq_static(ctx, 0x68, 0x00, 0x00);
	boe_dcs_write_seq_static(ctx, 0x69, 0x80);
	boe_dcs_write_seq_static(ctx, 0x76, 0x80);
	boe_dcs_write_seq_static(ctx, 0x77, 0x2C, 0x00);
	boe_dcs_write_seq_static(ctx, 0x78, 0x80);
	boe_dcs_write_seq_static(ctx, 0x79, 0xE9);
	boe_dcs_write_seq_static(ctx, 0x7A, 0x00);
	boe_dcs_write_seq_static(ctx, 0x7B, 0xB6);
	boe_dcs_write_seq_static(ctx, 0x7D, 0x04);
	boe_dcs_write_seq_static(ctx, 0x7E, 0x53);
	boe_dcs_write_seq_static(ctx, 0x7F, 0x04);
	boe_dcs_write_seq_static(ctx, 0x80, 0x1D, 0x08);
	boe_dcs_write_seq_static(ctx, 0x81, 0x2D, 0x00);
	boe_dcs_write_seq_static(ctx, 0x82, 0x7B, 0x40);
	boe_dcs_write_seq_static(ctx, 0x83, 0x13, 0x00);
	boe_dcs_write_seq_static(ctx, 0x84, 0x35, 0x00);
	boe_dcs_write_seq_static(ctx, 0x85, 0x28, 0x00);
	boe_dcs_write_seq_static(ctx, 0x86, 0x7B, 0x40);
	boe_dcs_write_seq_static(ctx, 0x87, 0x13, 0x00);
	boe_dcs_write_seq_static(ctx, 0x88, 0x35, 0x00);
	boe_dcs_write_seq_static(ctx, 0x89, 0x80);
	boe_dcs_write_seq_static(ctx, 0x96, 0x80);
	boe_dcs_write_seq_static(ctx, 0x97, 0x2C, 0x00);
	boe_dcs_write_seq_static(ctx, 0xC0, 0x00);
	boe_dcs_write_seq_static(ctx, 0xC1, 0x00);
	boe_dcs_write_seq_static(ctx, 0xD1, 0x04);
	boe_dcs_write_seq_static(ctx, 0xD2, 0x3C);

	boe_dcs_write_seq_static(ctx, 0xFF, 0x2A);
	boe_dcs_write_seq_static(ctx, 0xFB, 0x01);
	boe_dcs_write_seq_static(ctx, 0x00, 0x23);
	boe_dcs_write_seq_static(ctx, 0x01, 0x08);
	boe_dcs_write_seq_static(ctx, 0x02, 0x88);
	boe_dcs_write_seq_static(ctx, 0x03, 0x08);
	boe_dcs_write_seq_static(ctx, 0x05, 0x08);
	boe_dcs_write_seq_static(ctx, 0x07, 0x7F);
	boe_dcs_write_seq_static(ctx, 0x08, 0x08);
	boe_dcs_write_seq_static(ctx, 0x0A, 0x08);
	boe_dcs_write_seq_static(ctx, 0x0C, 0x08);
	boe_dcs_write_seq_static(ctx, 0x0E, 0x23);
	boe_dcs_write_seq_static(ctx, 0x0F, 0x23);
	boe_dcs_write_seq_static(ctx, 0x10, 0x23);
	boe_dcs_write_seq_static(ctx, 0x11, 0x23);
	boe_dcs_write_seq_static(ctx, 0x12, 0x23);
	boe_dcs_write_seq_static(ctx, 0x13, 0x23);
	boe_dcs_write_seq_static(ctx, 0x14, 0x09);
	boe_dcs_write_seq_static(ctx, 0x15, 0x09);
	boe_dcs_write_seq_static(ctx, 0x16, 0x17);
	boe_dcs_write_seq_static(ctx, 0x17, 0x09);
	boe_dcs_write_seq_static(ctx, 0x18, 0x17);
	boe_dcs_write_seq_static(ctx, 0x19, 0x09);
	boe_dcs_write_seq_static(ctx, 0x1A, 0x17);
	boe_dcs_write_seq_static(ctx, 0x1B, 0x09);
	boe_dcs_write_seq_static(ctx, 0x1C, 0x17);
	boe_dcs_write_seq_static(ctx, 0x1D, 0x09);
	boe_dcs_write_seq_static(ctx, 0x1E, 0x09);
	boe_dcs_write_seq_static(ctx, 0x1F, 0x09);
	boe_dcs_write_seq_static(ctx, 0x25, 0x15);
	boe_dcs_write_seq_static(ctx, 0x27, 0x5F);
	boe_dcs_write_seq_static(ctx, 0x28, 0x78);
	boe_dcs_write_seq_static(ctx, 0x2F, 0x44, 0x21, 0x02);
	boe_dcs_write_seq_static(ctx, 0x30, 0x02);
	boe_dcs_write_seq_static(ctx, 0x32, 0x86);
	boe_dcs_write_seq_static(ctx, 0x33, 0xAB);
	boe_dcs_write_seq_static(ctx, 0x35, 0x00);
	boe_dcs_write_seq_static(ctx, 0x4B, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
			0x00, 0x00, 0x00, 0x00, 0x00, 0x00);
	boe_dcs_write_seq_static(ctx, 0x64, 0x96);
	boe_dcs_write_seq_static(ctx, 0x67, 0x9E);
	boe_dcs_write_seq_static(ctx, 0x68, 0x00);
	boe_dcs_write_seq_static(ctx, 0x69, 0x00);
	boe_dcs_write_seq_static(ctx, 0x6A, 0x9E);
	boe_dcs_write_seq_static(ctx, 0x6B, 0x00);
	boe_dcs_write_seq_static(ctx, 0x6C, 0x00);
	boe_dcs_write_seq_static(ctx, 0x79, 0x96);
	boe_dcs_write_seq_static(ctx, 0x7C, 0x96);
	boe_dcs_write_seq_static(ctx, 0x7F, 0x96);
	boe_dcs_write_seq_static(ctx, 0x82, 0x96);
	boe_dcs_write_seq_static(ctx, 0x85, 0x96);
	boe_dcs_write_seq_static(ctx, 0x88, 0x9E);
	boe_dcs_write_seq_static(ctx, 0x89, 0x00);
	boe_dcs_write_seq_static(ctx, 0x8A, 0x00);
	boe_dcs_write_seq_static(ctx, 0x8B, 0x16);
	boe_dcs_write_seq_static(ctx, 0x8C, 0x00);
	boe_dcs_write_seq_static(ctx, 0x8D, 0x00);
	boe_dcs_write_seq_static(ctx, 0x8E, 0x16);
	boe_dcs_write_seq_static(ctx, 0x8F, 0x00);
	boe_dcs_write_seq_static(ctx, 0x90, 0x00);
	boe_dcs_write_seq_static(ctx, 0x92, 0x00);
	boe_dcs_write_seq_static(ctx, 0x93, 0x00);
	boe_dcs_write_seq_static(ctx, 0x94, 0x06);
	boe_dcs_write_seq_static(ctx, 0x99, 0x91);
	boe_dcs_write_seq_static(ctx, 0x9A, 0x0A);
	boe_dcs_write_seq_static(ctx, 0xA2, 0x15);
	boe_dcs_write_seq_static(ctx, 0xA3, 0x50);
	boe_dcs_write_seq_static(ctx, 0xA4, 0x15);
	boe_dcs_write_seq_static(ctx, 0xA5, 0x41);
	boe_dcs_write_seq_static(ctx, 0xA6, 0x10);
	boe_dcs_write_seq_static(ctx, 0xA9, 0x21);
	boe_dcs_write_seq_static(ctx, 0xB1, 0x00, 0x01);
	boe_dcs_write_seq_static(ctx, 0xB3, 0x16, 0x00, 0x00);
	boe_dcs_write_seq_static(ctx, 0xB7, 0xFF);
	boe_dcs_write_seq_static(ctx, 0xB8, 0x40);
	boe_dcs_write_seq_static(ctx, 0xB9, 0x98, 0x00, 0x6F, 0x00, 0xCB, 0xB7, 0x14,
			0x5F, 0x41);
	boe_dcs_write_seq_static(ctx, 0xBA, 0xAA, 0xAA, 0xA5, 0xA5, 0xE1, 0xE1, 0xFF,
			0xFF);
	boe_dcs_write_seq_static(ctx, 0xBB, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0x55, 0xAA,
			0x55, 0x38, 0xC7, 0x38, 0xC7, 0xFF, 0xFF, 0xFF, 0xFF);
	boe_dcs_write_seq_static(ctx, 0xBC, 0x66, 0x06);
	boe_dcs_write_seq_static(ctx, 0xC4, 0x12);
	boe_dcs_write_seq_static(ctx, 0xC5, 0x09);
	boe_dcs_write_seq_static(ctx, 0xC6, 0x17);
	boe_dcs_write_seq_static(ctx, 0xC8, 0x09);
	boe_dcs_write_seq_static(ctx, 0xCA, 0x01);
	boe_dcs_write_seq_static(ctx, 0xCB, 0x10, 0x00, 0x00, 0x00);
	boe_dcs_write_seq_static(ctx, 0xCC, 0xF5, 0xAA, 0x5F, 0x55, 0x00, 0x00);
	boe_dcs_write_seq_static(ctx, 0xD0, 0x04);
	boe_dcs_write_seq_static(ctx, 0xD1, 0x01);
	boe_dcs_write_seq_static(ctx, 0xE8, 0x0A);
	boe_dcs_write_seq_static(ctx, 0xF4, 0x91);
	boe_dcs_write_seq_static(ctx, 0xF5, 0x0A);

	boe_dcs_write_seq_static(ctx, 0xFF, 0x10);
	boe_dcs_write_seq_static(ctx, 0xFB, 0x01);
	boe_dcs_write_seq_static(ctx, 0x3B, 0x03, 0xB8, 0x1A, 0x0A, 0x0A, 0x00);
	boe_dcs_write_seq_static(ctx, 0x90, 0x03);
	boe_dcs_write_seq_static(ctx, 0x91, 0x89, 0x28, 0x00, 0x14, 0xD2, 0x00, 0x00,
			0x00, 0x02, 0x19, 0x00, 0x0A, 0x05, 0x7A, 0x03, 0xAC);
	boe_dcs_write_seq_static(ctx, 0x92, 0x10, 0xD0);
	boe_dcs_write_seq_static(ctx, 0x9D, 0x01);
	boe_dcs_write_seq_static(ctx, 0xB2, 0x80);
	boe_dcs_write_seq_static(ctx, 0xB3, 0x00);

#ifdef AP_RESOLUTION_SWITCH
	pr_info("%s current_fps:%d\n", __func__, current_fps);
	switch (current_fps) {
	case 144:
		boe_dcs_write_seq_static(ctx, 0xFF, 0x10);
		boe_dcs_write_seq_static(ctx, 0xFB, 0x01);
		boe_dcs_write_seq_static(ctx, 0xB2, 0x80);
		boe_dcs_write_seq_static(ctx, 0xB3, 0x00);
		break;
	case 120:
		boe_dcs_write_seq_static(ctx, 0xFF, 0x10);
		boe_dcs_write_seq_static(ctx, 0xFB, 0x01);
		boe_dcs_write_seq_static(ctx, 0xB2, 0x91);
		boe_dcs_write_seq_static(ctx, 0xB3, 0x40);
		break;
	case 90:
		boe_dcs_write_seq_static(ctx, 0xFF, 0x10);
		boe_dcs_write_seq_static(ctx, 0xFB, 0x01);
		boe_dcs_write_seq_static(ctx, 0xB2, 0x80);
		boe_dcs_write_seq_static(ctx, 0xB3, 0x00);
		break;
	case 60:
		boe_dcs_write_seq_static(ctx, 0xFF, 0x10);
		boe_dcs_write_seq_static(ctx, 0xFB, 0x01);
		boe_dcs_write_seq_static(ctx, 0xB2, 0x91);
		boe_dcs_write_seq_static(ctx, 0xB3, 0x40);
		break;
	case 30:
		boe_dcs_write_seq_static(ctx, 0xFF, 0x10);
		boe_dcs_write_seq_static(ctx, 0xFB, 0x01);
		boe_dcs_write_seq_static(ctx, 0xB2, 0x91);
		boe_dcs_write_seq_static(ctx, 0xB3, 0x40);
		break;

	default:
		pr_info("%s current_fps mismatch:%d\n", __func__, current_fps);
		break;
	}
#endif
	msleep(20);
	boe_dcs_write_seq_static(ctx, 0x11);
	msleep(120);
	boe_dcs_write_seq_static(ctx, 0x29);

	pr_info("%s -\n", __func__);
}

static int boe_disable(struct drm_panel *panel)
{
	struct boe *ctx = panel_to_boe(panel);
	pr_info("%s+++\n", __func__);
	if (!ctx->enabled)
		return 0;
	if (ctx->backlight) {
		ctx->backlight->props.power = FB_BLANK_POWERDOWN;
		backlight_update_status(ctx->backlight);
	}
	//lcd_bl_set_led_brightness(0x0);
	ctx->enabled = false;
	pr_info("%s---\n", __func__);
	return 0;
}
static int boe_unprepare(struct drm_panel *panel)
{
	struct boe *ctx = panel_to_boe(panel);
	pr_info("%s+++\n", __func__);
	if (!ctx->prepared)
		return 0;
	boe_dcs_write_seq_static(ctx, MIPI_DCS_SET_DISPLAY_OFF);
	msleep(120);
	boe_dcs_write_seq_static(ctx, MIPI_DCS_ENTER_SLEEP_MODE);
	msleep(20);
	ctx->reset_gpio = devm_gpiod_get(ctx->dev, "reset", GPIOD_OUT_HIGH);
	gpiod_set_value(ctx->reset_gpio, 0);
	usleep_range(5 * 1000, 5 * 1000);
	devm_gpiod_put(ctx->dev, ctx->reset_gpio);
	if (ctx->gate_ic == 0) {
		ctx->bias_neg =
			devm_gpiod_get_index(ctx->dev, "bias", 1, GPIOD_OUT_HIGH);
		gpiod_set_value(ctx->bias_neg, 0);
		devm_gpiod_put(ctx->dev, ctx->bias_neg);
		usleep_range(2000, 2001);
		ctx->bias_pos =
			devm_gpiod_get_index(ctx->dev, "bias", 0, GPIOD_OUT_HIGH);
		gpiod_set_value(ctx->bias_pos, 0);
		devm_gpiod_put(ctx->dev, ctx->bias_pos);
	} else if (ctx->gate_ic == 4831) {
		pr_info("%s, Using gate-ic 4831\n", __func__);
		_gate_ic_i2c_panel_bias_enable(0);
		_gate_ic_Power_off();
	}
	ctx->error = 0;
	ctx->prepared = false;
	pr_info("%s---\n", __func__);
	return 0;
}
static int boe_prepare(struct drm_panel *panel)
{
	struct boe *ctx = panel_to_boe(panel);
	int ret;
	pr_info("%s+++ %d\n", __func__, __LINE__);
	dump_stack();
	if (ctx->prepared)
		return 0;
	if (ctx->gate_ic == 0) {
		pr_info("%s+++ %d\n", __func__, __LINE__);
		ctx->bias_pos =
			devm_gpiod_get_index(ctx->dev, "bias", 0, GPIOD_OUT_HIGH);
		gpiod_set_value(ctx->bias_pos, 1);
		devm_gpiod_put(ctx->dev, ctx->bias_pos);
		usleep_range(2000, 2001);
		ctx->bias_neg =
			devm_gpiod_get_index(ctx->dev, "bias", 1, GPIOD_OUT_HIGH);
		gpiod_set_value(ctx->bias_neg, 1);
		devm_gpiod_put(ctx->dev, ctx->bias_neg);
	} else if (ctx->gate_ic == 4831) {
		pr_info("%s, Using gate-ic 4831\n", __func__);
		_gate_ic_Power_on();
		/*rt4831a co-work with leds_i2c*/
		_gate_ic_i2c_panel_bias_enable(1);
	}
	boe_panel_init(ctx);
	ret = ctx->error;
	if (ret < 0) {
		pr_info("Send initial code error!\n");
		boe_unprepare(panel);
	}
	ctx->prepared = true;

	pr_info("%s---\n", __func__);
	return ret;
}
static int boe_enable(struct drm_panel *panel)
{
	struct boe *ctx = panel_to_boe(panel);
	pr_info("%s+++\n", __func__);
	if (ctx->enabled)
		return 0;
	if (ctx->backlight) {
		ctx->backlight->props.power = FB_BLANK_UNBLANK;
		backlight_update_status(ctx->backlight);
	}

	if (ctx->gate_ic == 4831) {
		pr_info("%s, line=%d\n", __func__, __LINE__);
		_gate_ic_backlight_set(0xFFF);
	}

	ctx->enabled = true;
	pr_info("%s---\n", __func__);
	return 0;
}
static const struct drm_display_mode default_mode = {
	.clock = 886486,
	.hdisplay = 2944,
	.hsync_start = 2944 + 25,
	.hsync_end = 2944 + 25 + 10,
	.htotal = 2944 + 25 + 10 + 24,
	.vdisplay = 1840,
	.vsync_start = 1840 + 26,
	.vsync_end = 1840 + 26 + 2,
	.vtotal = 1840 + 26 + 2 + 182,
};

static int boe_get_modes(struct drm_panel *panel,
					struct drm_connector *connector)
{
	struct drm_display_mode *mode;
	pr_info("%s @%d +++\n", __func__, __LINE__);
	mode = drm_mode_duplicate(connector->dev, &default_mode);
	pr_info("%s @%d +++\n", __func__, __LINE__);
	if (!mode) {
		pr_info("failed to add mode %ux%ux@%u\n",
			default_mode.hdisplay, default_mode.vdisplay,
			drm_mode_vrefresh(&default_mode));
		return -ENOMEM;
	}
	pr_info("%s @%d +++\n", __func__, __LINE__);
	drm_mode_set_name(mode);
	pr_info("%s @%d +++\n", __func__, __LINE__);
	mode->type = DRM_MODE_TYPE_DRIVER | DRM_MODE_TYPE_PREFERRED;
	drm_mode_probed_add(connector, mode);
	pr_info("%s @%d +++\n", __func__, __LINE__);
	connector->display_info.width_mm = 273;
	connector->display_info.height_mm = 171;
	return 1;
}
static const struct drm_panel_funcs boe_drm_funcs = {
	.disable = boe_disable,
	.unprepare = boe_unprepare,
	.prepare = boe_prepare,
	.enable = boe_enable,
	.get_modes = boe_get_modes,
};
static int boe_probe(struct mipi_dsi_device *dsi)
{
	struct device_node *dsi_node, *remote_node = NULL, *endpoint = NULL;
	struct device *dev = &dsi->dev;
	struct device_node *backlight;
	struct boe *ctx;
	unsigned int value;
	int ret;
	pr_info("%s+++\n", __func__);
	dsi_node = of_get_parent(dev->of_node);
	if (dsi_node) {
		endpoint = of_graph_get_next_endpoint(dsi_node, NULL);
		if (endpoint) {
			remote_node = of_graph_get_remote_port_parent(endpoint);
			if (!remote_node) {
				pr_info("No panel connected,skip probe lcm\n");
				return -ENODEV;
			}
			pr_info("device node name:%s\n", remote_node->name);
		}
	}
	if (!of_device_is_compatible(dev->of_node, "boe,ts127qfmll1dkp0,120hz")) {
		pr_info("skip probe due to not current panel compatible\n");
		return -ENODEV;
	}
	pr_info("It's panel-boe-ts127qfmll1dkp0-120hz\n");
	ctx = devm_kzalloc(dev, sizeof(struct boe), GFP_KERNEL);
	if (!ctx)
		return -ENOMEM;
	mipi_dsi_set_drvdata(dsi, ctx);
	ctx->dev = dev;
	dsi->lanes = 4;
	dsi->format = MIPI_DSI_FMT_RGB888;
	dsi->mode_flags = MIPI_DSI_MODE_VIDEO | MIPI_DSI_MODE_VIDEO_SYNC_PULSE;
	ctx->dsc_enable = true;
	backlight = of_parse_phandle(dev->of_node, "backlight", 0);
	if (backlight) {
		ctx->backlight = of_find_backlight_by_node(backlight);
		of_node_put(backlight);
		if (!ctx->backlight)
			return -EPROBE_DEFER;
	}
	ctx->display_dual_swap = of_property_read_bool(dev->of_node,
					      "display-dual-swap");
	pr_notice("ctx->display_dual_swap=%d\n", ctx->display_dual_swap);
	ret = of_property_read_u32(dev->of_node, "gate-ic", &value);
	if (ret < 0) {
		pr_info("%s, Failed to find gate-ic\n", __func__);
		value = 0;
	} else {
		pr_info("%s, Find gate-ic, value=%d\n", __func__, value);
		ctx->gate_ic = value;
	}
	pr_info("%s @%d +++\n", __func__, __LINE__);
	if (ctx->gate_ic == 0) {
		ctx->bias_pos = devm_gpiod_get_index(dev, "bias", 0, GPIOD_OUT_HIGH);
		if (IS_ERR(ctx->bias_pos)) {
			dev_info(dev, "cannot get bias-gpios 0 %ld\n",
				 PTR_ERR(ctx->bias_pos));
			return PTR_ERR(ctx->bias_pos);
		}
		devm_gpiod_put(dev, ctx->bias_pos);
		ctx->bias_neg = devm_gpiod_get_index(dev, "bias", 1, GPIOD_OUT_HIGH);
		if (IS_ERR(ctx->bias_neg)) {
			dev_info(dev, "cannot get bias-gpios 1 %ld\n",
				 PTR_ERR(ctx->bias_neg));
			return PTR_ERR(ctx->bias_neg);
		}
		devm_gpiod_put(dev, ctx->bias_neg);
	}
	pr_info("%s @%d +++\n", __func__, __LINE__);
	ctx->reset_gpio = devm_gpiod_get(dev, "reset", GPIOD_OUT_HIGH);
	if (IS_ERR(ctx->reset_gpio)) {
		dev_err(dev, "cannot get reset-gpios %ld\n",
			PTR_ERR(ctx->reset_gpio));
		return PTR_ERR(ctx->reset_gpio);
	}
	pr_info("%s @%d +++\n", __func__, __LINE__);
	devm_gpiod_put(dev, ctx->reset_gpio);
	/*
	 * ctx->hwen = devm_gpiod_get(dev, "pm-enable", GPIOD_OUT_HIGH);
	 * if (IS_ERR(ctx->hwen)) {
	 *	dev_err(dev, "cannot get hwen-gpios %ld\n",
	 *	PTR_ERR(ctx->hwen));
	 *	return PTR_ERR(ctx->hwen);
	 * }
	 * devm_gpiod_put(dev, ctx->hwen);
	 */
	//ctx->prepared = true; //need to remove, otherwise it will not be lighted up
	//ctx->enabled = true; //need to remove, otherwise it will not be lighted up
	
	pr_info("%s @%d +++\n", __func__, __LINE__);
	if (1) {
		ctx->dsc.dsc_version_major = 1;
		ctx->dsc.dsc_version_minor = 1;
		ctx->dsc.slice_height = 20;
		ctx->dsc.slice_width = 736;
		ctx->dsc.slice_count = DSC_SLICE_NUM;
		ctx->dsc.bits_per_component = 8;
		ctx->dsc.bits_per_pixel = 8 << 4; /* 4 fractional bits */
		ctx->dsc.block_pred_enable = true;
		ctx->dsc.native_420 = false;
		ctx->dsc.native_422 = false;
		ctx->dsc.simple_422 = false;
		ctx->dsc.vbr_enable = false;
		ctx->dsc.rc_model_size = DSC_RC_MODEL_SIZE_CONST;
		ctx->dsc.pic_width = 1472;
		ctx->dsc.pic_height = 1840;
		ctx->dsc.convert_rgb = 0;
		ctx->dsc.vbr_enable = 0;

		//drm_dsc_set_rc_buf_thresh(&ctx->dsc);
		#if 0
		ctx->dsc.rc_buf_thresh[0] = 896;
		ctx->dsc.rc_buf_thresh[1] = 1792;
		ctx->dsc.rc_buf_thresh[2] = 2688;
		ctx->dsc.rc_buf_thresh[3] = 3584;
		ctx->dsc.rc_buf_thresh[4] = 4480;
		ctx->dsc.rc_buf_thresh[5] = 5376;
		ctx->dsc.rc_buf_thresh[6] = 6272;
		ctx->dsc.rc_buf_thresh[7] = 6720;
		ctx->dsc.rc_buf_thresh[8] = 7168;
		ctx->dsc.rc_buf_thresh[9] = 7616;
		ctx->dsc.rc_buf_thresh[10] = 7744;
		ctx->dsc.rc_buf_thresh[11] = 7872;
		ctx->dsc.rc_buf_thresh[12] = 8000;
		ctx->dsc.rc_buf_thresh[13] = 8064;
		#else
		ctx->dsc.rc_buf_thresh[0] = 14;
		ctx->dsc.rc_buf_thresh[1] = 28;
		ctx->dsc.rc_buf_thresh[2] = 42;
		ctx->dsc.rc_buf_thresh[3] = 56;
		ctx->dsc.rc_buf_thresh[4] = 70;
		ctx->dsc.rc_buf_thresh[5] = 84;
		ctx->dsc.rc_buf_thresh[6] = 98;
		ctx->dsc.rc_buf_thresh[7] = 105;
		ctx->dsc.rc_buf_thresh[8] = 112;
		ctx->dsc.rc_buf_thresh[9] = 119;
		ctx->dsc.rc_buf_thresh[10] = 121;
		ctx->dsc.rc_buf_thresh[11] = 123;
		ctx->dsc.rc_buf_thresh[12] = 125;
		ctx->dsc.rc_buf_thresh[13] = 126;
		#endif
		//drm_dsc_set_c
		ctx->dsc.rc_model_size = DSC_RC_MODEL_SIZE_CONST;
		ctx->dsc.rc_edge_factor = DSC_RC_EDGE_FACTOR_CONST;
		ctx->dsc.rc_tgt_offset_high = DSC_RC_TGT_OFFSET_HI_CONST;
		ctx->dsc.rc_tgt_offset_low = DSC_RC_TGT_OFFSET_LO_CONST;
		ctx->dsc.mux_word_size = DSC_MUX_WORD_SIZE_8_10_BPC;



		ctx->dsc.line_buf_depth = ctx->dsc.bits_per_component + 1;
		//ret = drm_dsc_setup_rc_params(&ctx->dsc, DRM_DSC_1_2_444);

		ctx->dsc.first_line_bpg_offset = 13;
		ctx->dsc.initial_xmit_delay = 512;
		ctx->dsc.initial_offset = 6144;
		ctx->dsc.rc_quant_incr_limit0 = 11;
		ctx->dsc.rc_quant_incr_limit1 = 11;

		ctx->dsc.nfl_bpg_offset = 1402;
		ctx->dsc.rc_range_params[0].range_min_qp = 0;
		ctx->dsc.rc_range_params[1].range_min_qp = 0;
		ctx->dsc.rc_range_params[2].range_min_qp = 1;
		ctx->dsc.rc_range_params[3].range_min_qp = 1;
		ctx->dsc.rc_range_params[4].range_min_qp = 3;
		ctx->dsc.rc_range_params[5].range_min_qp = 3;
		ctx->dsc.rc_range_params[6].range_min_qp = 3;
		ctx->dsc.rc_range_params[7].range_min_qp = 3;
		ctx->dsc.rc_range_params[8].range_min_qp = 3;
		ctx->dsc.rc_range_params[9].range_min_qp = 3;
		ctx->dsc.rc_range_params[10].range_min_qp = 5;
		ctx->dsc.rc_range_params[11].range_min_qp = 5;
		ctx->dsc.rc_range_params[12].range_min_qp = 5;
		ctx->dsc.rc_range_params[13].range_min_qp = 7;
		ctx->dsc.rc_range_params[14].range_min_qp = 13;

		ctx->dsc.rc_range_params[0].range_max_qp = 4;
		ctx->dsc.rc_range_params[1].range_max_qp = 4;
		ctx->dsc.rc_range_params[2].range_max_qp = 5;
		ctx->dsc.rc_range_params[3].range_max_qp = 6;
		ctx->dsc.rc_range_params[4].range_max_qp = 7;
		ctx->dsc.rc_range_params[5].range_max_qp = 7;
		ctx->dsc.rc_range_params[6].range_max_qp = 7;
		ctx->dsc.rc_range_params[7].range_max_qp = 8;
		ctx->dsc.rc_range_params[8].range_max_qp = 9;
		ctx->dsc.rc_range_params[9].range_max_qp = 10;
		ctx->dsc.rc_range_params[10].range_max_qp = 11;
		ctx->dsc.rc_range_params[11].range_max_qp = 12;
		ctx->dsc.rc_range_params[12].range_max_qp = 13;
		ctx->dsc.rc_range_params[13].range_max_qp = 13;
		ctx->dsc.rc_range_params[14].range_max_qp = 15;
		/*
		 * Range BPG Offset uses 2's complement and is only a 6 bits. So
		 * mask it to get only 6 bits.
		 */
		ctx->dsc.rc_range_params[0].range_bpg_offset = 2 & DSC_RANGE_BPG_OFFSET_MASK;
		ctx->dsc.rc_range_params[1].range_bpg_offset = 0 & DSC_RANGE_BPG_OFFSET_MASK;
		ctx->dsc.rc_range_params[2].range_bpg_offset = 0 & DSC_RANGE_BPG_OFFSET_MASK;
		ctx->dsc.rc_range_params[3].range_bpg_offset = -2 & DSC_RANGE_BPG_OFFSET_MASK;
		ctx->dsc.rc_range_params[4].range_bpg_offset = -4 & DSC_RANGE_BPG_OFFSET_MASK;
		ctx->dsc.rc_range_params[5].range_bpg_offset = -6 & DSC_RANGE_BPG_OFFSET_MASK;
		ctx->dsc.rc_range_params[6].range_bpg_offset = -8 & DSC_RANGE_BPG_OFFSET_MASK;
		ctx->dsc.rc_range_params[7].range_bpg_offset = -8 & DSC_RANGE_BPG_OFFSET_MASK;
		ctx->dsc.rc_range_params[8].range_bpg_offset = -8 & DSC_RANGE_BPG_OFFSET_MASK;
		ctx->dsc.rc_range_params[9].range_bpg_offset = -10 & DSC_RANGE_BPG_OFFSET_MASK;
		ctx->dsc.rc_range_params[10].range_bpg_offset = -10 & DSC_RANGE_BPG_OFFSET_MASK;
		ctx->dsc.rc_range_params[11].range_bpg_offset = -12 & DSC_RANGE_BPG_OFFSET_MASK;
		ctx->dsc.rc_range_params[12].range_bpg_offset = -12 & DSC_RANGE_BPG_OFFSET_MASK;
		ctx->dsc.rc_range_params[13].range_bpg_offset = -12 & DSC_RANGE_BPG_OFFSET_MASK;
		ctx->dsc.rc_range_params[14].range_bpg_offset = -12 & DSC_RANGE_BPG_OFFSET_MASK;

		ctx->dsc.initial_scale_value = 32;
		if (ret < 0)
			dev_warn(dev, "drm_dsc_setup_rc_params ret %d\n", ret);
		pr_info("%s @%d +++\n", __func__, __LINE__);
		//drm_dsc_compute_rc_parameters(&ctx->dsc);
		ctx->dsc.slice_chunk_size = 736;
		ctx->dsc.initial_dec_delay = 656;
		ctx->dsc.final_offset = 4304;
		ctx->dsc.scale_increment_interval = 537;
		ctx->dsc.scale_decrement_interval = 10;
		ctx->dsc.initial_scale_value = 32;
		ctx->dsc.nfl_bpg_offset = 1402;
		ctx->dsc.slice_bpg_offset = 940;
		dev_dbg(dev, "boe 3K enable dsc\n");
	}
	pr_info("%s @%d +++\n", __func__, __LINE__);
	dsi->dsc = &ctx->dsc;
	ctx->dsi = dsi;
	pr_info(" dsi->dsc->nfl_bpg_offset %d, %s @%d +++\n", dsi->dsc->nfl_bpg_offset, __func__, __LINE__);
	pr_info(" dsi->dsc->final_offset %d, %s @%d +++\n", dsi->dsc->final_offset, __func__, __LINE__);
	pr_info("%s @%d +++\n", __func__, __LINE__);
	pr_info("%s @%d +++\n", __func__, __LINE__);
	drm_panel_init(&ctx->panel, dev, &boe_drm_funcs, DRM_MODE_CONNECTOR_DSI);
	pr_info("%s @%d +++\n", __func__, __LINE__);
	ctx->panel.dev = dev;
	ctx->panel.funcs = &boe_drm_funcs;
	drm_panel_add(&ctx->panel);
	pr_info("%s @%d +++\n", __func__, __LINE__);
	ret = mipi_dsi_attach(dsi);
	pr_info("%s @%d +++\n", __func__, __LINE__);
	if (ret < 0) {
		drm_panel_remove(&ctx->panel);
		dev_err(dev, "mipi_dsi_attach fail, ret=%d\n", ret);
		return -EPROBE_DEFER;
	}
	pr_info("%s @%d +++\n", __func__, __LINE__);
	pr_info("%s-\n", __func__);
	return ret;
}
static void boe_remove(struct mipi_dsi_device *dsi)
{
	struct boe *ctx = mipi_dsi_get_drvdata(dsi);

	mipi_dsi_detach(dsi);
	drm_panel_remove(&ctx->panel);
}
static const struct of_device_id boe_of_match[] = {
	{
		.compatible = "boe,ts127qfmll1dkp0,120hz",
	},
	{}
};
MODULE_DEVICE_TABLE(of, boe_of_match);
static struct mipi_dsi_driver boe_driver = {
	.probe = boe_probe,
	.remove = boe_remove,
	.driver = {
			.name = "panel-boe-ts127qfmll1dkp0-120hz",
			.owner = THIS_MODULE,
			.of_match_table = boe_of_match,
		},
};
module_mipi_dsi_driver(boe_driver);
MODULE_AUTHOR("Huijuan Xie <huijuan.xie@mediatek.com>");
MODULE_DESCRIPTION("boe ts127qfmll1dkp0 wqxga2944 144Hz DPHY sPanel Driver");
MODULE_LICENSE("GPL");