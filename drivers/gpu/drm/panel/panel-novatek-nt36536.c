// SPDX-License-Identifier: GPL-2.0-only
/*
 * Novatek NT36523 DriverIC panels driver
 *
 * Copyright (c) 2025 Owen <qwt9588@gmail.com>
 */

#include <linux/backlight.h>
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_graph.h>
#include <linux/regulator/consumer.h>

#include <video/mipi_display.h>

#include <drm/drm_connector.h>
#include <drm/drm_crtc.h>
#include <drm/drm_mipi_dsi.h>
#include <drm/drm_modes.h>
#include <drm/drm_panel.h>
#include <drm/display/drm_dsc.h>
#include <drm/display/drm_dsc_helper.h>

#define DSI_NUM_MIN 1

#define mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, cmd, seq...)        \
		do {                                                 \
			mipi_dsi_dcs_write_seq(dsi0, cmd, seq);      \
			dsi1 = dsi1;								\
		} while (0)

struct nt36536 {
	struct drm_panel panel;
	struct mipi_dsi_device *dsi[2];
	const struct panel_desc *desc;
	enum drm_panel_orientation orientation;

	struct gpio_desc *reset_gpio;
	struct backlight_device *backlight;
	struct regulator *vddi;
	struct regulator *avdd;
	struct regulator *avee;
	struct drm_dsc_config dsc;
};

struct panel_desc {
	unsigned int width_mm;
	unsigned int height_mm;

	unsigned int bpc;
	unsigned int lanes;
	unsigned long mode_flags;
	enum mipi_dsi_pixel_format format;

	const struct drm_display_mode *modes;
	unsigned int num_modes;
	const struct mipi_dsi_device_info dsi_info;
	int (*init_sequence)(struct nt36536 *pinfo);

	bool is_dual_dsi;
	bool has_dcs_backlight;
};

static inline struct nt36536 *to_nt36536(struct drm_panel *panel)
{
	return container_of(panel, struct nt36536, panel);
}

static int boe_init_sequence(struct nt36536 *pinfo)
{
	struct mipi_dsi_device *dsi0 = pinfo->dsi[0];
	struct mipi_dsi_device *dsi1 = pinfo->dsi[1];
	pr_info("%s @%d +++\n", __func__, __LINE__);
	#if 1
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFF, 0x20);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFB, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x01, 0x44);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x05, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x07, 0x41);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x08, 0x23);
	//mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x0D, 0x43);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x0D, 0x73);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x0E, 0x10);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x0F, 0x82);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x10, 0x46);
	//mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x1F, 0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x1F, 0x00,0x00,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x30, 0x10);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x32, 0x72);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x58, 0x43);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x65, 0x66);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x69, 0xDD);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x6A, 0x73);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x6B, 0x71);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x6D, 0x66);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x6E, 0x20);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x78, 0x93);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x7D, 0x99);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x95, 0xFF);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x96, 0xFF);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFF, 0x22);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFB, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x1E, 0x91);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x1F, 0x05);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x2F, 0x02);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x30, 0x6A);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x31, 0x02);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x32, 0x28);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x33, 0x03);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x34, 0x4A);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x6E, 0x13);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x6F, 0x04);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x70, 0x47);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x71, 0x04);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x73, 0x04);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x75, 0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x76, 0x04);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x8A, 0x04);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x8C, 0x04);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x8E, 0xF3);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x8F, 0x23);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x90, 0x23);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x91, 0x23);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x92, 0x23);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x93, 0x23);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x96, 0x1A);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x9D, 0x1A);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x9F, 0x4C);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xA0, 0x17);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xA5, 0x09);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xA6, 0x10);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xA7, 0x16);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xA9, 0x50);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xAA, 0x5C);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xAB, 0x4A);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xAD, 0x10);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xB0, 0x0F,0x0B,0x0F,0x0F);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xB1, 0xD7,0xA8,0xD7,0xD7);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xB2, 0x0E,0x0A,0x0E,0x0E);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xB3, 0xD1,0xC0,0xD1,0xD1);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xB4, 0x0F,0x0B,0x0F,0x0F);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xB5, 0x3D,0x2C,0x3D,0x3D);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xB8, 0x03);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xB9, 0x6C,0xA8);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xBA, 0x6C);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xBB, 0x6C);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xBC, 0x02);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xBD, 0x6C);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xBE, 0x0B);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xBF, 0x6C);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xC1, 0x6C);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xC2, 0x0C);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xC3, 0x6C);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xC6, 0x02);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xC7, 0x68);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xC8, 0x02);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xC9, 0x60);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xCB, 0x64);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xD0, 0x64);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xD1, 0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xD2, 0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xD4, 0x64);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xD8, 0x05);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xD9, 0x64);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xDA, 0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xDB, 0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xDC, 0x05);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xDD, 0x64);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xDE, 0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xDF, 0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xE1, 0x05);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xE2, 0x64);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xE6, 0x02);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xE7, 0x68);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xE8, 0x02);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xE9, 0x60);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xEB, 0x64);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xF3, 0x02);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xF4, 0x68);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xF6, 0x02);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xF7, 0x60);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xF8, 0x66);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xF9, 0x66);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFF, 0x23);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFB, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x6B, 0x1A);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x6D, 0x1A);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x72, 0x04);
	//mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x75, 0x01,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x76, 0x07,0x02);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x77, 0x01,0x02);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x78, 0x01,0x02);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x7A, 0x12,0xF4);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x7B, 0x32,0x32);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x7C, 0x2D,0x32);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x7E, 0x11,0x10);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x89, 0xA4);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xBA, 0x00,0x00,0x21,0x70,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xBB, 0x00,0x00,0x1F,0x70,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xBC, 0xFF,0x00,0x01,0x27,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFF, 0x24);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFB, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x00, 0x03,0x27,0x0D,0x0C,0x0F,0x0E,0x26,0x26,0x28,0x04,0x05,0x27,0x26,0x29,0x29,0x08);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x01, 0x27,0x27,0x30,0x2E,0x2C,0x41,0x3F,0x3D);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x02, 0x03,0x27,0x0D,0x0C,0x0F,0x0E,0x26,0x26,0x28,0x04,0x05,0x27,0x26,0x29,0x29,0x08);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x03, 0x27,0x27,0x41,0x3F,0x3D,0x30,0x2E,0x2C);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x09, 0x79,0x79,0x79,0x79,0x79,0x79,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x0A, 0xA0,0xA0,0xA0,0xA0,0xA0,0xA0,0xA0,0xA0,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x0B, 0x26,0x26,0x26,0x26,0x26,0x26,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x0C, 0x64,0x64,0x64,0x64,0x64,0x64,0x64,0x64,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x0D, 0x31,0x31,0x31,0x31,0x31,0x31,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x12, 0x21,0x43,0x65,0x87,0x34,0x12,0x56,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x13, 0x21,0x43,0x00,0x00,0x00,0x00,0x34,0x12,0x56,0x00,0x00,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x17, 0x41,0x25,0x63,0xA7,0x8B,0xC9,0x0D,0xE1,0x2F,0x63,0x47,0x85,0x00,0x60,0xFE);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x18, 0x41,0x25,0x63,0xA7,0x8B,0xC9,0x0D,0xE1,0x2F,0x63,0x47,0x85,0x00,0x60,0xFE);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x1C, 0x80);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x2B, 0x12,0x01,0x00,0x80);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x2F, 0x02);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x30, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x31, 0x52);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x37, 0x22);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x3B, 0x59);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x3D, 0x02);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x3F, 0x0C);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x40, 0x04);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x41, 0x52);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x47, 0x24);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x4B, 0x51);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x4C, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x50, 0x87);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x55, 0x0B,0x03);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x56, 0x04);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x58, 0x10);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x59, 0x10);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x5A, 0x03);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x5B, 0x55);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x5E, 0x00,0x0B);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x60, 0x81,0xB6);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x61, 0x8E);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x67, 0x21);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x68, 0x43);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x71, 0x04);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x7E, 0x20);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x7F, 0xE1);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x92, 0x5C,0x00,0xF5,0x7B);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x93, 0x3C,0x00,0x42,0x00,0x2C,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x94, 0xBE,0x00,0x14,0x98);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x95, 0x09);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x96, 0x80,0xAA,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x97, 0xC0);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x9A, 0x0B);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xA4, 0x00,0x17);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xAA, 0xA3,0xA3,0x28);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xB6, 0x08,0x08,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xBC, 0x00,0x00,0x43,0x22);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xC2, 0xCC,0x00,0x01,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xD4, 0x03);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xD6, 0x46);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xD7, 0x25);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xD9, 0x21);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xDB, 0x34);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xDC, 0xA0);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xDD, 0x33);
	//mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xDE, 0x07);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xDE, 0x07,0x00,0x00,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xDF, 0x04);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xE0, 0xA0);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xE1, 0x04);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xE2, 0xA0);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xE3, 0x04);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xE4, 0xA0);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xE5, 0x04);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xE6, 0xA0);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xE7, 0x03);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xE9, 0x04);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xEA, 0xA0);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xEB, 0x04);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xEC, 0x81);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xEE, 0xA0);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xEF, 0x04);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xF0, 0xA0);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xF1, 0x23);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xF2, 0x23);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xF3, 0x23);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xF4, 0x22);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xF5, 0x23);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xF6, 0x23);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFF, 0x25);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFB, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x10, 0x00,0x02,0x53,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x13, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x14, 0xEB);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x15, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x16, 0xB7);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x1F, 0x03);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x20, 0x55);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x24, 0x12);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x26, 0x03);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x27, 0x55);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x2B, 0x12);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x31, 0x20);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x33, 0x03);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x34, 0x55);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x38, 0x12);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x39, 0x08);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x3A, 0x02);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x3F, 0x20);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x40, 0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x42, 0x0B);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x45, 0x59);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x47, 0x51);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x48, 0x03);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x49, 0x55);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x4D, 0x12);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x4E, 0x08);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x50, 0x03);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x51, 0x55);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x55, 0x12);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x56, 0x08);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x5B, 0xA0);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x5E, 0x59);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x60, 0x51);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x61, 0x03);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x62, 0x55);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x66, 0x12);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x67, 0x08);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x68, 0x0B);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x6A, 0x02);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x6B, 0x44);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x6C, 0x0E);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x6E, 0x1A);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x7B, 0x58);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x7F, 0x58);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x83, 0x58);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xBC, 0x02);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xBD, 0x9E);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xC6, 0x10);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xDC, 0xD0);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xDD, 0x02);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xDE, 0x83);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xEE, 0x1B);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xF6, 0x03);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xF7, 0xD6);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xF8, 0x0E,0x00,0x1A,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xF9, 0x0E,0x00,0x1A,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFF, 0x26);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFB, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x04, 0x68);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x06, 0x01,0x64,0x1E);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x0A, 0x03);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x0C, 0x06);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x0D, 0x06);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x0F, 0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x12, 0x51);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x13, 0x3A);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x14, 0x32);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x16, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x19, 0x20,0x1F,0x20,0x20);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x1A, 0xC4,0xD0,0xC4,0xC4);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x1B, 0x1E,0x1D,0x1E,0x1E);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x1C, 0xD6,0xEB,0xD6,0xD6);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x1D, 0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x1E, 0x5C);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x1F, 0x5C);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x24, 0x02);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x25, 0x5C);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x26, 0x26);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x27, 0x22);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x28, 0x22);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x29, 0x02);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x2A, 0x1F,0x1E,0x1F,0x1F);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x2B, 0x42,0x57,0x42,0x42);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x2F, 0x0B);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x30, 0x5C);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x32, 0x5C);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x33, 0x22);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x34, 0x92);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x35, 0x78);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x36, 0x96);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x37, 0x78);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x38, 0x16,0x11,0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x3A, 0x5C);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x3D, 0x00,0x00,0x2A,0x20,0x00,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x40, 0x57);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x40, 0x57,0x6E);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x41, 0x57);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x42, 0x57);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x43, 0x02);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x44, 0x57);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x45, 0x0B);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x46, 0x57);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x48, 0x57);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x4A, 0x57);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x4D, 0x02);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x4E, 0x54);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x4F, 0x02);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x50, 0x4C);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x51, 0x03);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x53, 0x02);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x54, 0x72);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x56, 0x03);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x59, 0x02);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x5A, 0x72);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x5B, 0x03);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x5D, 0x02);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x5E, 0x72);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x60, 0x03);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x61, 0x50);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x63, 0x72);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x64, 0x03);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x65, 0x50);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x67, 0x72);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x69, 0x03);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x6A, 0x50);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x6B, 0x02);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x6C, 0x72);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x6E, 0x02);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x6F, 0x54);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x70, 0x02);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x71, 0x4C);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x72, 0x03);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x74, 0x02);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x75, 0x72);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x7B, 0x02);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x7C, 0x54);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x7E, 0x02);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x7F, 0x4C);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x80, 0x66);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x81, 0x66);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x82, 0x00,0x64,0x64,0x64);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x84, 0x14,0x14,0x14);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x85, 0x1A,0x1A,0x1A);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x8B, 0x74);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x8C, 0x08);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x8D, 0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x8F, 0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x91, 0x07);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x93, 0xF5);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x94, 0xE6);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x96, 0x10);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x99, 0x10,0x0F,0x10,0x10);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x9A, 0xF5,0x4C,0xF5,0xF5);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x9B, 0x0F,0x0E,0x0F,0x0F);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x9C, 0x7C,0x3D,0x7C,0x7C);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x9D, 0x0F,0x0E,0x0F,0x0F);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x9E, 0xE8,0xA9,0xE8,0xE8);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xA7, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xC9, 0x1E,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xCD, 0x1F,0x97,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xCE, 0x1D,0x97,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xCF, 0xFF,0x00,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xD2, 0x2D);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xD3, 0x12);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFF, 0x27);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFB, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x00, 0x80);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x01, 0x36);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x03, 0x96);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x05, 0x04);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x06, 0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x07, 0x04);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x08, 0x6A,0x06);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x09, 0x48,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x0A, 0x66,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x0B, 0x30,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x0C, 0x26,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x0D, 0x46,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x0E, 0x66,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x0F, 0x30,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x10, 0x26,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x11, 0x80);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x13, 0x06);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x31, 0x2A,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x58, 0x80);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x59, 0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x5B, 0xB8);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x5E, 0x2A);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x5F, 0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x61, 0x00,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x63, 0x00,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x64, 0x00,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x65, 0x00,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x67, 0x00,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x68, 0x00,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x69, 0x80);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x77, 0x2A,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x78, 0x80);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x79, 0xA4);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x7A, 0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x7B, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x7D, 0x04);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x7E, 0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x7F, 0x04);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x80, 0x7E,0x0A);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x81, 0x59,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x82, 0xFE,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x83, 0x23,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x84, 0x32,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x85, 0x56,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x86, 0xFE,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x87, 0x23,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x88, 0x32,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x89, 0x80);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x97, 0x2A,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xD1, 0x02,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFF, 0x2A);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFB, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x00, 0x13);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x01, 0x04);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x02, 0x44);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x03, 0x04);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x04, 0x64);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x05, 0x04);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x06, 0x64);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x08, 0x04);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x09, 0x64);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x0A, 0x04);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x0B, 0x64);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x0C, 0x04);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x0D, 0x64);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x0E, 0x23);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x0F, 0x23);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x10, 0x23);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x11, 0x23);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x12, 0x23);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x13, 0x23);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x16, 0x14);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x18, 0x14);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x1A, 0x14);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x1C, 0x14);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x1D, 0x06);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x27, 0x5F);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x28, 0x78);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x2F, 0x44,0x21,0x02);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x30, 0x03);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x32, 0x74);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x33, 0x91);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x40, 0x79,0x79,0x79,0x79,0x79,0x79,0x00,0x79,0x79,0x79,0x79,0x79,0x79,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x41, 0xA0,0xA0,0xA0,0xA0,0xA0,0xA0,0xA0,0xA0,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x42, 0x26,0x26,0x26,0x26,0x26,0x26,0x00,0x26,0x26,0x26,0x26,0x26,0x26,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x43, 0x64,0x64,0x64,0x64,0x64,0x64,0x64,0x64,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x44, 0x31,0x31,0x31,0x31,0x31,0x31,0x00,0x31,0x31,0x31,0x31,0x31,0x31,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x4B, 0x00,0x00,0xFF,0x00,0xFF,0x00,0x00,0x00,0x00,0x00,0xFF,0x00,0xFF,0x00,0xFF);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x59, 0x00,0x02,0x00,0x40);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x5C, 0x13);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x63, 0x22,0x72,0x86,0x67,0x78,0x16,0x11,0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x64, 0x96);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x66, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x67, 0x9E);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x68, 0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x69, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x6A, 0x9E);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x6B, 0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x6C, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x7F, 0x96);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x81, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x82, 0x96);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x84, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x88, 0x9E);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x89, 0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x8A, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x8B, 0x16);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x8C, 0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x8D, 0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x8E, 0x16);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x8F, 0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x90, 0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x92, 0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x93, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x94, 0x06);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x99, 0x91);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x9A, 0x05);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xA2, 0x3F,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xA4, 0x0F,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xA5, 0xC3,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xA9, 0x21);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xB1, 0x00,0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xB3, 0x16,0x00,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xB6, 0x00,0xFF,0xFF,0x00,0x00,0x77,0x77,0x00,0x00,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xB9, 0xA0,0x06,0x40,0x04,0x5F,0x41,0x89,0xEC,0x89,0xEC,0x55,0x10,0x40,0x80,0x40,0x40);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xBC, 0x77,0x07);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xC4, 0x22);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xC6, 0x12);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xC7, 0x73);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xC8, 0x08);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xCA, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xCB, 0x11,0x00,0x00,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xCC, 0x11,0x33,0x22,0x44,0x33,0x11,0x22,0x44,0x11,0x33,0x22,0x44,0x33,0x11,0x22,0x44);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xD0, 0x04);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xD1, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xE4, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xF4, 0x91);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xF5, 0x05);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFF, 0xE0);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFB, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xBB, 0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFF, 0xF0);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFB, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xE6, 0x02);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFF, 0x10);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFB, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x3B, 0x03,0xBE,0x3C,0x04,0x04,0x00,0x80,0x14,0x98);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x60, 0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x90, 0x03,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x91, 0xAB,0xA8,0x00,0x1E,0xD2,0x00,0x00,0x00,0x03,0x68,0x00,0x0C,0x03,0x97,0x02,0x17);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x92, 0x10,0xF0);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xB2, 0x91,0x80);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xB3, 0x40);
	#else
	//Enable bist mode
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFF, 0x25);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xEC, 0x01);
	#endif

	#if 1
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x11);
	msleep(120);

	pr_info("%s @%d +++\n", __func__, __LINE__);

	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x29);

	u8 cmd_ff10[] = {0xFF, 0x10};
	u8 value = 0;
	int ret;
	ret = mipi_dsi_dcs_write_buffer(dsi0, cmd_ff10, sizeof(cmd_ff10));
	if (ret < 0) {
		dev_err(&dsi0->dev, "Failed to write 0xFF 0x10: %d\n", ret);
		return ret;
	}
	pr_info("%s @%d +++\n", __func__, __LINE__);
	ret = mipi_dsi_dcs_read(dsi0, 0x0A, &value, 1);
	if (ret < 0) {
		dev_err(&dsi0->dev, "Failed to read 0x0A: %d\n", ret);
		return ret;
	}
	dev_info(&dsi0->dev, "Panel REGR(0x0A) = 0x%02x\n", value);

	#else
	//BIST
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFF, 0x23);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFB, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x89, 0xA4);

	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFF, 0x2A);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFB, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xBC, 0x77,0x07);

	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFF, 0xE0);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFB, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xBB, 0x00);

	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFF, 0xF0);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFB, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xE6, 0x02);

	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFF, 0x10);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFB, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x3B, 0x03,0xE0,0x1A,0x04,0x04,0x00,0x80,0x36,0xA1);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x60, 0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x90, 0x03,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x91, 0xAB,0xA8,0x00,0x1E,0xD2,0x00,0x00,0x00,0x03,0x68,0x00,0x0C,0x03,0x97,0x02,0x17);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x92, 0x10,0xF0);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xB2, 0x91,0x80);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xB3, 0x40);

	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFF, 0x20);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFB, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0x58, 0x60);

	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFF, 0x25);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xFB, 0x01);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xDF, 0x54);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xE0, 0x21);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xE1, 0x03);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xE2, 0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xE3, 0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xE4, 0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xE5, 0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xE6, 0x20);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xE7, 0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xE8, 0x03,0xFC);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xE9, 0x00,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xEA, 0x00,0x00);
	mipi_dsi_dual_dcs_write_seq(dsi0, dsi1, 0xEC, 0x01);
	#endif

	return 0;
}

//tableA_pen120
static const struct drm_display_mode boe_modes[] = {
	{
		.clock = (3504 + 104 + 8 + 128) * (2190 + 60 + 4 + 186) * 120 / 1000,
		.hdisplay = 3504,
		.hsync_start = 3504 + 104,
		.hsync_end = 3504 + 104 + 8,
		.htotal = 3504 + 104 + 8 + 128,
		.vdisplay = 2190,
		.vsync_start = 2190 + 60,
		.vsync_end = 2190 + 60 + 4,
		.vtotal = 2190 + 60 + 4 + 186,
	},
//tableA_pen120 ext60
	{
		.clock = (int)((long long)(3504 + 104 + 8 + 128) * (2190 + 2500 + 4 + 186) * 120 / 1000),
		.hdisplay = 3504,
		.hsync_start = 3504 + 104,
		.hsync_end = 3504 + 104 + 8,
		.htotal = 3504 + 104 + 8 + 128,
		.vdisplay = 2190,
		.vsync_start = 2190 + 2500,
		.vsync_end = 2190 + 2500 + 4,
		.vtotal = 2190 + 2500 + 4 + 186,
	},
//tableA_pen120 ext30
	{
		.clock = (int)((long long)(3504 + 104 + 8 + 128) * (2190 + 7380 + 4 + 186) * 120 / 1000),
		.hdisplay = 3504,
		.hsync_start = 3504 + 104,
		.hsync_end = 3504 + 104 + 8,
		.htotal = 3504 + 104 + 8 + 128,
		.vdisplay = 2190,
		.vsync_start = 2190 + 7380,
		.vsync_end = 2190 + 7380 + 4,
		.vtotal = 2190 + 7380 + 4 + 186,
	},
//tableB_finger144
	{
		.clock = (3504 + 104 + 8 + 128) * (2190 + 66 + 4 + 16) * 144 / 1000,
		.hdisplay = 3504,
		.hsync_start = 3504 + 104,
		.hsync_end = 3504 + 104 + 8,
		.htotal = 3504 + 104 + 8 + 128,
		.vdisplay = 2190,
		.vsync_start = 2190 + 66,
		.vsync_end = 2190 + 66 + 4,
		.vtotal = 2190 + 66 + 4 + 16,
	},
//tableB_finger144 ext120
	{
		.clock = (3504 + 104 + 8 + 128) * (2190 + 521 + 4 + 186) * 144 / 1000,
		.hdisplay = 3504,
		.hsync_start = 3504 + 104,
		.hsync_end = 3504 + 104 + 8,
		.htotal = 3504 + 104 + 8 + 128,
		.vdisplay = 2190,
		.vsync_start = 2190 + 521,
		.vsync_end = 2190 + 521 + 4,
		.vtotal = 2190 + 521 + 4 + 186,
	},
//tableB_finger144 ext90
	{
		.clock = (3504 + 104 + 8 + 128) * (2190 + 1432 + 4 + 186) * 144 / 1000,
		.hdisplay = 3504,
		.hsync_start = 3504 + 104,
		.hsync_end = 3504 + 104 + 8,
		.htotal = 3504 + 104 + 8 + 128,
		.vdisplay = 2190,
		.vsync_start = 2190 + 1432,
		.vsync_end = 2190 + 1432 + 4,
		.vtotal = 2190 + 1432 + 4 + 186,
	},
//tableB_finger144 ext60
	{
		.clock = (int)((long long)(3504 + 104 + 8 + 128) * (2190 + 3252 + 4 + 186) * 144 / 1000),//qxk add
		.hdisplay = 3504,
		.hsync_start = 3504 + 104,
		.hsync_end = 3504 + 104 + 8,
		.htotal = 3504 + 104 + 8 + 128,
		.vdisplay = 2190,
		.vsync_start = 2190 + 3252,
		.vsync_end = 2190 + 3252 + 4,
		.vtotal = 2190 + 3252 + 4 + 186,
	},
//tableC_finger90
	{
		.clock = (3504 + 104 + 8 + 128) * (2190 + 44 + 4 + 148) * 120 / 1000,
		.hdisplay = 3504,
		.hsync_start = 3504 + 104,
		.hsync_end = 3504 + 104 + 8,
		.htotal = 3504 + 104 + 8 + 128,
		.vdisplay = 2190,
		.vsync_start = 2190 + 44,
		.vsync_end = 2190 + 44 + 4,
		.vtotal = 2190 + 44 + 4 + 148,
	},
//tableC_finger90 ext60
	{
		.clock = (3504 + 104 + 8 + 128) * (2190 + 1237 + 4 + 186) * 120 / 1000,
		.hdisplay = 3504,
		.hsync_start = 3504 + 104,
		.hsync_end = 3504 + 104 + 8,
		.htotal = 3504 + 104 + 8 + 128,
		.vdisplay = 2190,
		.vsync_start = 2190 + 1237,
		.vsync_end = 2190 + 1237 + 4,
		.vtotal = 2190 + 1237 + 4 + 186,
	},
//tableC_finger90 ext30
	{
		.clock = (int)((long long)(3504 + 104 + 8 + 128) * (2190 + 4816 + 4 + 186) * 120 / 1000),//qxk add
		.hdisplay = 3504,
		.hsync_start = 3504 + 104,
		.hsync_end = 3504 + 104 + 8,
		.htotal = 3504 + 104 + 8 + 128,
		.vdisplay = 2190,
		.vsync_start = 2190 + 4816,
		.vsync_end = 2190 + 4816 + 4,
		.vtotal = 2190 + 4816 + 4 + 186,
	},
};

static const struct panel_desc boe_ns130070_m00 = {
        .modes = boe_modes,
        .num_modes = ARRAY_SIZE(boe_modes),
        .dsi_info = {
                .type = "BOE",
                .channel = 0,
                .node = NULL,
        },
        .width_mm = 127,
        .height_mm = 203,
        .bpc = 8,
        .lanes = 8,
        .format = MIPI_DSI_FMT_RGB888,
        .mode_flags = MIPI_DSI_MODE_VIDEO | MIPI_DSI_CLOCK_NON_CONTINUOUS | MIPI_DSI_MODE_LPM,
        .init_sequence = boe_init_sequence,
        .is_dual_dsi = true,
};

static int nt36536_prepare(struct drm_panel *panel)
{
	/* init sequence */
	struct nt36536 *pinfo = to_nt36536(panel);
	int ret;
	#if 0
	/* 1. Enable VDDI */
	ret = regulator_enable(pinfo->vddi);
	if (ret) {
		dev_err(panel->dev, "failed to enable vddio regulator: %d\n", ret);
		return ret;
	}

	usleep_range(2000, 3000);
	/* 2. Enable AVDD / AVEE */
	ret = regulator_enable(pinfo->avdd);
	if (ret) {
		dev_err(panel->dev, "failed to enable avdd regulator: %d\n", ret);
 		return ret;
	 }

	ret = regulator_enable(pinfo->avee);
	if (ret) {
		dev_err(panel->dev, "failed to enable avee regulator: %d\n", ret);
 		return ret;
	}

	usleep_range(1000, 2000);/* tPON1 ~ 1ms */

	/* 3. Reset sequence */
	gpiod_set_value(pinfo->reset_gpio, 0);
	usleep_range(10000, 11000); /* tRW >= 10ms */
	gpiod_set_value(pinfo->reset_gpio, 1);
	msleep(65); /* tFW_Reload = 65ms */

	ret = pinfo->desc->init_sequence(pinfo);
	if (ret < 0) {
		regulator_disable(pinfo->vddi);
		dev_err(panel->dev, "failed to initialize panel: %d\n", ret);
		return ret;
	}

	return 0;

	#else
	/* 3. Reset sequence */
	gpiod_set_value(pinfo->reset_gpio, 0);
	usleep_range(10000, 11000); /* tRW >= 10ms */
	gpiod_set_value(pinfo->reset_gpio, 1);
	msleep(65); /* tFW_Reload = 65ms */
	pr_info("%s @%d +++\n", __func__, __LINE__);
	ret = pinfo->desc->init_sequence(pinfo);
	if (ret < 0) {
		//regulator_disable(pinfo->vddi);
		dev_err(panel->dev, "failed to initialize panel: %d\n", ret);
		return ret;
	}
	return 0;
	#endif
}

static int nt36536_disable(struct drm_panel *panel)
{
	struct nt36536 *pinfo = to_nt36536(panel);
	int i, ret;

	//for (i = 0; i < DSI_NUM_MIN + pinfo->desc->is_dual_dsi; i++) {
	for (i = 0; i < 1; i++) {
		ret = mipi_dsi_dcs_set_display_off(pinfo->dsi[i]);
		if (ret < 0)
			dev_err(&pinfo->dsi[i]->dev, "failed to set display off: %d\n", ret);
	}

	//for (i = 0; i < DSI_NUM_MIN + pinfo->desc->is_dual_dsi; i++) {
	for (i = 0; i < 1; i++) {
		ret = mipi_dsi_dcs_enter_sleep_mode(pinfo->dsi[i]);
		if (ret < 0)
			dev_err(&pinfo->dsi[i]->dev, "failed to enter sleep mode: %d\n", ret);
	}

	msleep(70);

	return 0;
}

static int nt36536_unprepare(struct drm_panel *panel)
{
	struct nt36536 *pinfo = to_nt36536(panel);

	gpiod_set_value_cansleep(pinfo->reset_gpio, 1);
	regulator_disable(pinfo->vddi);

	return 0;
}

static int nt36536_get_modes(struct drm_panel *panel,
			       struct drm_connector *connector)
{
	struct nt36536 *pinfo = to_nt36536(panel);
	int i;
	pr_info("%s @%d +++\n", __func__, __LINE__);
	for (i = 0; i < pinfo->desc->num_modes; i++) {
		const struct drm_display_mode *m = &pinfo->desc->modes[i];
		struct drm_display_mode *mode;

		mode = drm_mode_duplicate(connector->dev, m);
		if (!mode) {
			dev_err(panel->dev, "failed to add mode %ux%u@%u\n",
				m->hdisplay, m->vdisplay, drm_mode_vrefresh(m));
			return -ENOMEM;
		}
		pr_info("%s @%d +++\n", __func__, __LINE__);
		mode->type = DRM_MODE_TYPE_DRIVER;
		if (i == 0)
			mode->type |= DRM_MODE_TYPE_PREFERRED;

		drm_mode_set_name(mode);
		drm_mode_probed_add(connector, mode);
	}
	pr_info("%s @%d +++\n", __func__, __LINE__);
	connector->display_info.width_mm = pinfo->desc->width_mm;
	connector->display_info.height_mm = pinfo->desc->height_mm;
	connector->display_info.bpc = pinfo->desc->bpc;

	return pinfo->desc->num_modes;
}

static enum drm_panel_orientation nt36536_get_orientation(struct drm_panel *panel)
{
	struct nt36536 *pinfo = to_nt36536(panel);

	return pinfo->orientation;
}

static const struct drm_panel_funcs nt36536_panel_funcs = {
	.disable = nt36536_disable,
	.prepare = nt36536_prepare,
	.unprepare = nt36536_unprepare,
	.get_modes = nt36536_get_modes,
	.get_orientation = nt36536_get_orientation,
};

static int nt36536_bl_update_status(struct backlight_device *bl)
{
	struct mipi_dsi_device *dsi = bl_get_data(bl);
	u16 brightness = backlight_get_brightness(bl);
	int ret;

	dsi->mode_flags &= ~MIPI_DSI_MODE_LPM;

	ret = mipi_dsi_dcs_set_display_brightness_large(dsi, brightness);
	if (ret < 0)
		return ret;

	dsi->mode_flags |= MIPI_DSI_MODE_LPM;

	return 0;
}

static int nt36536_bl_get_brightness(struct backlight_device *bl)
{
	struct mipi_dsi_device *dsi = bl_get_data(bl);
	u16 brightness;
	int ret;

	dsi->mode_flags &= ~MIPI_DSI_MODE_LPM;

	ret = mipi_dsi_dcs_get_display_brightness(dsi, &brightness);
	if (ret < 0)
		return ret;

	dsi->mode_flags |= MIPI_DSI_MODE_LPM;

	return brightness;
}

static const struct backlight_ops nt36536_bl_ops = {
	.update_status = nt36536_bl_update_status,
	.get_brightness = nt36536_bl_get_brightness,
};

static struct backlight_device *nt36536_create_backlight(struct mipi_dsi_device *dsi)
{
	struct device *dev = &dsi->dev;
	const struct backlight_properties props = {
		.type = BACKLIGHT_RAW,
		.brightness = 512,
		.max_brightness = 4095,
		.scale = BACKLIGHT_SCALE_NON_LINEAR,
	};

	return devm_backlight_device_register(dev, dev_name(dev), dev, dsi,
					      &nt36536_bl_ops, &props);
}

static int nt36536_panel_add(struct nt36536 *ctx)
{
	struct device *dev = &ctx->dsi[0]->dev; //qxk add_err
	#if 0
	int i;
	// Initialize all DSI devices with their specific configurations
	for (i = 0; i < DSI_NUM_MIN + ctx->desc->is_dual_dsi; i++) {

		struct device *dev = &ctx->dsi[i]->dev; //qxk add_err
			//int err;
		ctx->avdd = devm_regulator_get(dev, "avdd");
			if (IS_ERR(ctx->avdd))
			return PTR_ERR(ctx->avdd);

		ctx->avdd = devm_regulator_get(dev, "avee");
			if (IS_ERR(ctx->avee))
			return PTR_ERR(ctx->avee);

		ctx->avdd = devm_regulator_get(dev, "vddi");
			if (IS_ERR(ctx->vddi))
			return PTR_ERR(ctx->vddi);

		ctx->reset_gpio = devm_gpiod_get(dev, "reset", GPIOD_OUT_HIGH);
		if (IS_ERR(ctx->reset_gpio))
		return dev_err_probe(dev, PTR_ERR(ctx->reset_gpio), "failed to get reset gpio\n");
	}
	#else
	ctx->reset_gpio = devm_gpiod_get(dev, "reset", GPIOD_OUT_HIGH);
	if (IS_ERR(ctx->reset_gpio))
	return dev_err_probe(dev, PTR_ERR(ctx->reset_gpio), "failed to get reset gpio\n");
	#endif
	return 0; //qxk add
}

static int nt36536_probe(struct mipi_dsi_device *dsi)
{
	struct device *dev = &dsi->dev;
	struct device_node *dsi1;
	struct mipi_dsi_host *dsi1_host;
	struct nt36536 *pinfo;
	const struct mipi_dsi_device_info *info;
	int i, ret;
	pr_info("%s @%d +++\n", __func__, __LINE__);
	pinfo = devm_kzalloc(dev, sizeof(*pinfo), GFP_KERNEL);
	if (!pinfo)
		return -ENOMEM;
	pr_info("%s @%d +++\n", __func__, __LINE__);
	pinfo->desc = of_device_get_match_data(dev);
	if (!pinfo->desc)
		return -ENODEV;
	pr_info("%s @%d +++\n", __func__, __LINE__);
	
	/* If the panel is dual dsi, register DSI1 */
	if (pinfo->desc->is_dual_dsi) {
		info = &pinfo->desc->dsi_info;
		pr_info("%s @%d +++\n", __func__, __LINE__);
		dsi1 = of_graph_get_remote_node(dsi->dev.of_node, 1, -1);
		if (!dsi1) {
			dev_err(dev, "cannot get secondary DSI node.\n");
			return -ENODEV;
		}
		pr_info("%s @%d +++\n", __func__, __LINE__);
		dsi1_host = of_find_mipi_dsi_host_by_node(dsi1);
		of_node_put(dsi1);
		if (!dsi1_host)
			return dev_err_probe(dev, -EPROBE_DEFER, "cannot get secondary DSI host\n");
		pr_info("%s @%d +++\n", __func__, __LINE__);
		pinfo->dsi[1] = mipi_dsi_device_register_full(dsi1_host, info);
		if (IS_ERR(pinfo->dsi[1])) {
			dev_err(dev, "cannot get secondary DSI device\n");
			return PTR_ERR(pinfo->dsi[1]);
		}
		pr_info("%s @%d +++\n", __func__, __LINE__);
	}
	pr_info("%s @%d +++\n", __func__, __LINE__);
	pinfo->dsi[0] = dsi;
	dsi->dsc = &pinfo->dsc;
	mipi_dsi_set_drvdata(dsi, pinfo);

	ret = nt36536_panel_add(pinfo);
	if (ret < 0)
		return ret;
	pr_info("%s @%d +++\n", __func__, __LINE__);

	drm_panel_init(&pinfo->panel, dev, &nt36536_panel_funcs, DRM_MODE_CONNECTOR_DSI);
	pr_info("%s @%d +++\n", __func__, __LINE__);
	ret = of_drm_get_panel_orientation(dev->of_node, &pinfo->orientation);
	pr_info("%s @%d +++\n", __func__, __LINE__);
	if (ret < 0) {
		dev_err(dev, "%pOF: failed to get orientation %d\n", dev->of_node, ret);
		return ret;
	}
	pr_info("%s @%d +++\n", __func__, __LINE__);
	pinfo->panel.prepare_prev_first = true;

	if (pinfo->desc->has_dcs_backlight) {
		pinfo->panel.backlight = nt36536_create_backlight(dsi);
		if (IS_ERR(pinfo->panel.backlight))
			return dev_err_probe(dev, PTR_ERR(pinfo->panel.backlight),
					     "Failed to create backlight\n");
		pr_info("%s @%d +++\n", __func__, __LINE__);
	} else {
		ret = drm_panel_of_backlight(&pinfo->panel);
		if (ret)
			return dev_err_probe(dev, ret, "Failed to get backlight\n");
	}
	pr_info("%s @%d +++\n", __func__, __LINE__);
	drm_panel_add(&pinfo->panel);
	pr_info("%s @%d +++\n", __func__, __LINE__);
	pinfo->dsc.dsc_version_major = 0x12;		//pps0
	pinfo->dsc.dsc_version_minor = 0x12;		//pps0

	pinfo->dsc.bits_per_component = 0xab;		//pps3

	pinfo->dsc.block_pred_enable = true;		//pps4?
	pinfo->dsc.convert_rgb = 1;			//pps4?
	pinfo->dsc.simple_422 = false;			//pps4?
	pinfo->dsc.vbr_enable = false;			//pps4?

	pinfo->dsc.bits_per_pixel = 8 << 4;		//pps5

	pinfo->dsc.pic_height = 2190;			//pps6-7
	pinfo->dsc.pic_width = 3504;			//pps8-9
	pinfo->dsc.slice_height = 30;			//pps10-11
	pinfo->dsc.slice_width = 876;			//pps12-13
	pinfo->dsc.slice_chunk_size = 876;		//pps14-15
	pinfo->dsc.initial_xmit_delay = 512;		//pps16-17
	pinfo->dsc.initial_dec_delay = 731;		//pps18-19
	pinfo->dsc.initial_scale_value = 32;		//pps20-21
	pinfo->dsc.scale_increment_interval = 872;	//pps22-23
	pinfo->dsc.scale_decrement_interval = 12;	//pps24-25
	pinfo->dsc.first_line_bpg_offset = 13;		//pps27
	pinfo->dsc.nfl_bpg_offset = 919;		//pps28-29
	pinfo->dsc.slice_bpg_offset = 535;		//pps30-31
	pinfo->dsc.initial_offset = 6144;		//pps32-33
	pinfo->dsc.final_offset = 4336;			//pps34-35
	pinfo->dsc.flatness_min_qp = 7;			//pps36
	pinfo->dsc.flatness_max_qp = 16;		//pps37
	pinfo->dsc.rc_model_size = 8192;		//pps38-39
	pinfo->dsc.rc_edge_factor = 6;			//pps40
	pinfo->dsc.rc_quant_incr_limit0 = 15;		//pps41
	pinfo->dsc.rc_quant_incr_limit1 = 15;		//pps42
	pinfo->dsc.rc_tgt_offset_high = 3;               //pps43
	pinfo->dsc.rc_tgt_offset_low = 3;		//pps43

	pinfo->dsc.rc_buf_thresh[0] = 896;		//pps44-57
	pinfo->dsc.rc_buf_thresh[1] = 1792;
	pinfo->dsc.rc_buf_thresh[2] = 2688;
	pinfo->dsc.rc_buf_thresh[3] = 3584;
	pinfo->dsc.rc_buf_thresh[4] = 4480;
	pinfo->dsc.rc_buf_thresh[5] = 5376;
	pinfo->dsc.rc_buf_thresh[6] = 6272;
	pinfo->dsc.rc_buf_thresh[7] = 6720;
	pinfo->dsc.rc_buf_thresh[8] = 7168;
	pinfo->dsc.rc_buf_thresh[9] = 7616;
	pinfo->dsc.rc_buf_thresh[10] = 7744;
	pinfo->dsc.rc_buf_thresh[11] = 7872;
	pinfo->dsc.rc_buf_thresh[12] = 8000;
	pinfo->dsc.rc_buf_thresh[13] = 8064;

	pinfo->dsc.rc_range_params[0].range_min_qp = 0; //pps58-87
	pinfo->dsc.rc_range_params[1].range_min_qp = 4;
	pinfo->dsc.rc_range_params[2].range_min_qp = 5;
	pinfo->dsc.rc_range_params[3].range_min_qp = 5;
	pinfo->dsc.rc_range_params[4].range_min_qp = 7;
	pinfo->dsc.rc_range_params[5].range_min_qp = 7;
	pinfo->dsc.rc_range_params[6].range_min_qp = 7;
	pinfo->dsc.rc_range_params[7].range_min_qp = 7;
	pinfo->dsc.rc_range_params[8].range_min_qp = 7;
	pinfo->dsc.rc_range_params[9].range_min_qp = 7;
	pinfo->dsc.rc_range_params[10].range_min_qp = 9;
	pinfo->dsc.rc_range_params[11].range_min_qp = 9;
	pinfo->dsc.rc_range_params[12].range_min_qp = 9;
	pinfo->dsc.rc_range_params[13].range_min_qp = 13;
	pinfo->dsc.rc_range_params[14].range_min_qp = 16;

	pinfo->dsc.rc_range_params[0].range_max_qp = 8; //pps58-87
	pinfo->dsc.rc_range_params[1].range_max_qp = 8;
	pinfo->dsc.rc_range_params[2].range_max_qp = 9;
	pinfo->dsc.rc_range_params[3].range_max_qp = 10;
	pinfo->dsc.rc_range_params[4].range_max_qp = 11;
	pinfo->dsc.rc_range_params[5].range_max_qp = 11;
	pinfo->dsc.rc_range_params[6].range_max_qp = 11;
	pinfo->dsc.rc_range_params[7].range_max_qp = 12;
	pinfo->dsc.rc_range_params[8].range_max_qp = 13;
	pinfo->dsc.rc_range_params[9].range_max_qp = 14;
	pinfo->dsc.rc_range_params[10].range_max_qp = 14;
	pinfo->dsc.rc_range_params[11].range_max_qp = 15;
	pinfo->dsc.rc_range_params[12].range_max_qp = 15;
	pinfo->dsc.rc_range_params[13].range_max_qp = 16;
	pinfo->dsc.rc_range_params[14].range_max_qp = 17;

	pinfo->dsc.rc_range_params[0].range_bpg_offset = 2; //pps58-87
	pinfo->dsc.rc_range_params[1].range_bpg_offset = 0;
	pinfo->dsc.rc_range_params[2].range_bpg_offset = 0;
	pinfo->dsc.rc_range_params[3].range_bpg_offset = -2;
	pinfo->dsc.rc_range_params[4].range_bpg_offset = -4;
	pinfo->dsc.rc_range_params[5].range_bpg_offset = -6;
	pinfo->dsc.rc_range_params[6].range_bpg_offset = -8;
	pinfo->dsc.rc_range_params[7].range_bpg_offset = -8;
	pinfo->dsc.rc_range_params[8].range_bpg_offset = -8;
	pinfo->dsc.rc_range_params[9].range_bpg_offset = -10;
	pinfo->dsc.rc_range_params[10].range_bpg_offset = -10;
	pinfo->dsc.rc_range_params[11].range_bpg_offset = -12;
	pinfo->dsc.rc_range_params[12].range_bpg_offset = -12;
	pinfo->dsc.rc_range_params[13].range_bpg_offset = -12;
	pinfo->dsc.rc_range_params[14].range_bpg_offset = -12;

	//for (i = 0; i < DSI_NUM_MIN + pinfo->desc->is_dual_dsi; i++) {
	for (i = 0; i < 1; i++) {
		if (pinfo->desc->is_dual_dsi)
			pinfo->dsi[i]->lanes = pinfo->desc->lanes/2;
		else
			pinfo->dsi[i]->lanes = pinfo->desc->lanes;
		pinfo->dsi[i]->format = pinfo->desc->format;
		pinfo->dsi[i]->mode_flags = pinfo->desc->mode_flags;

		ret = mipi_dsi_attach(pinfo->dsi[i]);
		if (ret < 0)
			return dev_err_probe(dev, ret, "cannot attach to DSI%d host.\n", i);
	}
	pr_info("%s @%d +++\n", __func__, __LINE__);

	return 0;
}

static void nt36536_remove(struct mipi_dsi_device *dsi)
{
	struct nt36536 *pinfo = mipi_dsi_get_drvdata(dsi);
	int ret;

	ret = mipi_dsi_detach(pinfo->dsi[0]);
	if (ret < 0)
		dev_err(&dsi->dev, "failed to detach from DSI0 host: %d\n", ret);

	if (pinfo->desc->is_dual_dsi) {
		ret = mipi_dsi_detach(pinfo->dsi[1]);
		if (ret < 0)
			dev_err(&pinfo->dsi[1]->dev, "failed to detach from DSI1 host: %d\n", ret);
		mipi_dsi_device_unregister(pinfo->dsi[1]);
	}

	drm_panel_remove(&pinfo->panel);
}

static const struct of_device_id nt36536_of_match[] = {
	{
		.compatible = "boe,ns130070-m00",
		.data = &boe_ns130070_m00,
	},
	{},
};
MODULE_DEVICE_TABLE(of, nt36536_of_match);

static struct mipi_dsi_driver nt36536_driver = {
	.probe = nt36536_probe,
	.remove = nt36536_remove,
	.driver = {
		.name = "panel-novatek-nt36536",
		.of_match_table = nt36536_of_match,
	},
};
module_mipi_dsi_driver(nt36536_driver);

MODULE_AUTHOR("owen <qwt9588@gmail.com>");
MODULE_DESCRIPTION("DRM driver for Novatek NT36536 based MIPI DSI panels");
MODULE_LICENSE("GPL");
