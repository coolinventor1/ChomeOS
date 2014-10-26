/*
 * Copyright (C) 2011 Freescale Semiconductor, Inc.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#ifndef __DW_HDMI_H__
#define __DW_HDMI_H__

#include <drm/drmP.h>

enum {
	RES_8,
	RES_10,
	RES_12,
	RES_MAX,
};

enum dw_hdmi_devtype {
	IMX6Q_HDMI,
	IMX6DL_HDMI,
};

struct mpll_config {
	unsigned long mpixelclock;
	struct {
		u16 cpce;
		u16 gmp;
	} res[RES_MAX];
};

struct curr_ctrl {
	unsigned long mpixelclock;
	u16 curr[RES_MAX];
};

struct dw_hdmi_plat_data {
	void * (*setup)(struct platform_device *pdev);
	void (*exit)(void *priv);
	void (*encoder_commit)(void *priv, struct drm_encoder *encoder);
	void (*encoder_prepare)(struct drm_connector *connector,
				struct drm_encoder *encoder);
	enum drm_mode_status (*mode_valid)(struct drm_connector *connector,
					   struct drm_display_mode *mode);
	const struct mpll_config *mpll_cfg;
	const struct curr_ctrl *cur_ctr;
	enum dw_hdmi_devtype dev_type;

};

int dw_hdmi_platform_register(struct platform_device *pdev,
			      const struct dw_hdmi_plat_data *plat_data);
int dw_hdmi_platform_unregister(struct platform_device *pdev);
#endif /* __IMX_HDMI_H__ */
