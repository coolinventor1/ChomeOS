/*
 * Copyright (c) 2019, Huaqin Electronics Co., Ltd
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <linux/backlight.h>
#include <linux/gpio/consumer.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_device.h>
#include <linux/regulator/consumer.h>

#include <drm/drmP.h>
#include <drm/drm_crtc.h>
#include <drm/drm_mipi_dsi.h>
#include <drm/drm_panel.h>

#include <video/mipi_display.h>
#include <linux/err.h>

#define MAX_PANEL_LEN      256
static char panel_cmdline[MAX_PANEL_LEN];

struct dsi_cmd_desc {
	char	wait;
	char	cmd;
	char 	len;
	char 	*payload;
};

struct dsi_panel_cmds {
	char 				*buf;
	int 				blen;
	struct dsi_cmd_desc *cmds;
	int 				cmd_cnt;
};

struct innolux_panel {
	struct drm_panel		base;
	struct mipi_dsi_device	*link;

	struct backlight_device *backlight;
	struct gpio_desc		*reset_gpio;
	struct gpio_desc		*pp33000_gpio;
	struct gpio_desc		*pp18000_gpio;

	u32 rst_seq[10];
	u32 rst_seq_len;

	struct dsi_panel_cmds	*on_cmds;
	struct dsi_panel_cmds	*off_cmds;
	struct drm_display_mode	*panel_display_mode;

	unsigned int	panel_width_mm;
	unsigned int	panel_height_mm;
	unsigned int	per_color_channel;

	bool prepared;
	bool enabled;
};

#define PANEL_NAME_MAX 	30
static char *panel_name=NULL;

static int dsi_parse_reset_seq(struct device_node *np, u32 rst_seq[10], u32 *rst_len, const char *name)
{
    int num = 0, i;
    int rc;
    struct property *data;
    u32 tmp[10];
    *rst_len = 0;
    data = of_find_property(np, name, &num);
    num /= sizeof(u32);
    if (!data || !num || num > 10 || num % 2) {
        pr_debug("%s:%d, error reading %s, length found = %d\n", __func__, __LINE__, name, num);
    } else {
        rc = of_property_read_u32_array(np, name, tmp, num);
        if (rc)
            pr_debug("%s:%d, error reading %s, rc = %d\n",
                __func__, __LINE__, name, rc);
        else {
            for (i = 0; i < num; ++i)
                rst_seq[i] = tmp[i];
            *rst_len = num;
        }
    }
    return 0;
}

static char *detect_panel_name(int panel_id)
{

#if 0		/* use panel name from Kernel cmd */

	panel_name = panel_cmdline;

#else
	panel_name = kzalloc(PANEL_NAME_MAX, GFP_KERNEL);

	if (panel_name == NULL) {
		pr_err("sugar - panel_name == NULL\n");
		return NULL;
	}

	if (panel_id >= 0 && panel_id < 300) {
		memcpy(panel_name, "c19_boe", strlen("c19_boe"));
	} else if (panel_id >= 300 && panel_id < 700) {
		memcpy(panel_name, "c18_boe", strlen("c18_boe"));
	} else if (panel_id >= 1000 && panel_id < 1900) {
		memcpy(panel_name, "c19_inx", strlen("c19_inx"));
	} else if (panel_id >= 1900 && panel_id < 3000) {
		memcpy(panel_name, "c18_inx", strlen("c19_inx"));
	} else {
		memcpy(panel_name, "default_panel", strlen("default"));
	}
#endif

	pr_info("sugar - %s: Panel Name = %s\n", __func__, panel_name);

	return panel_name;
}

ssize_t mipi_dsi_dcs_write_delay(struct mipi_dsi_device *dsi, u8 cmd, const void *data, size_t len, size_t time) {
	ssize_t ret;

	if (len == 0) {
		ret = mipi_dsi_dcs_write(dsi, cmd, NULL, 0);
	} else {
		ret = mipi_dsi_dcs_write(dsi, cmd, data, len);
	}

	msleep(time);

	return ret;
}

static int write_cmds(struct mipi_dsi_device *dsi_device, struct dsi_panel_cmds *init_cmds)
{
	struct dsi_cmd_desc *one_cmd = init_cmds->cmds;
	int i =0;

	for (i = 0; i < init_cmds->cmd_cnt; i++) {
		if (one_cmd == NULL) {
			return -1;
		}
		mipi_dsi_dcs_write_delay(dsi_device, one_cmd->cmd, one_cmd->payload, one_cmd->len, one_cmd->wait);
		one_cmd++;
	}

	return 0;
}

static int parse_dcs_cmds(struct device_node *np, struct dsi_panel_cmds *pcmds, char *cmd_key) {
	const char *data;
	int blen = 0, len, cnt = 0;
	char *buf, *bp;
	struct dsi_cmd_desc *temp_cmd;

	data = of_get_property(np, cmd_key, &blen);
	if (!data) {
		pr_err("%s: failed, key=%s\n", __func__, cmd_key);
		return -ENOMEM;
	}

	buf = kzalloc(sizeof(char) * blen, GFP_KERNEL);
	if (!buf)
		return -ENOMEM;

	memcpy(buf, data, blen);

	/* scan dcs commands */
	bp 	= buf;
	len = blen;

	/* get how much cmd cnt  */
	while (len > 0) {
		cnt++;
		len = len - *(bp);
		bp = bp + *(bp);
	}

	pcmds->cmd_cnt 	= cnt;

	pcmds->cmds = kzalloc(cnt * sizeof(struct dsi_cmd_desc), GFP_KERNEL);
	if ((pcmds->cmds) == NULL) {
		pr_err("sugar - pcmds->cmds == NULL\n");
		return 0;
	}
	temp_cmd = pcmds->cmds;
	if (temp_cmd == NULL) {
		pr_err("sugar - temp_cmd == NULL\n");
		return 0;
	}

	bp 	= buf;
	len = blen;

	while (cnt != 0) {
		temp_cmd->wait = *(bp+1);
		temp_cmd->cmd  = *(bp+2);
		temp_cmd->len  = *(bp) - 3;
		temp_cmd->payload = bp + 3;

		cnt--;
		temp_cmd++;
		bp = bp + *(bp);
	}

	pcmds->buf 		= buf;
	pcmds->blen 	= blen;

	return 0;
}

static int panel_parse_dt(struct innolux_panel *pinfo)
{
	struct device_node *panel_node;
	static const char *lcd_name;
	struct drm_display_mode *display_mode;
	struct mipi_dsi_device	*dsi_device = pinfo->link;
	int ret = 0;
	u32	tmp;

	if (panel_name == NULL) {
		pr_err("sugar - panel_name == NULL\n");
		return -1;
	}
	panel_node = of_find_node_by_name(NULL, panel_name);

	/* get lcd name */
	lcd_name = of_get_property(panel_node, "dsi-panel-name", NULL);
	if (lcd_name == NULL) {
		pr_err("sugar - lcd_name == NULL\n");
		return 0;
	}
	pr_info("sugar - %s: Lcd Name = %s\n", __func__, lcd_name);

	/* get lcd init code */
	pinfo->on_cmds = kzalloc(sizeof(struct dsi_panel_cmds), GFP_KERNEL);
	if (!(pinfo->on_cmds))
		return -ENOMEM;

	ret = parse_dcs_cmds(panel_node, pinfo->on_cmds, "dsi-on-command");
	if (ret !=0) {
		return -1;
	}

	/* get lcd off code */
	pinfo->off_cmds = kzalloc(sizeof(struct dsi_panel_cmds), GFP_KERNEL);
	if (!(pinfo->off_cmds))
		return -ENOMEM;
	ret = parse_dcs_cmds(panel_node, pinfo->off_cmds, "dsi-off-command");
	if (ret != 0) {
		return -1;
	}

	/* get Porch  */
	display_mode = kzalloc(sizeof(struct drm_display_mode), GFP_KERNEL);
	if (!display_mode) {
		pr_err("sugar - panel_display_mode == NULL\n");
		return -1;
	}
	pinfo->panel_display_mode = display_mode;
	ret = of_property_read_u32(panel_node, "dsi-pixel-clk", &tmp);
	display_mode->clock = (!ret ? tmp : 0);

	ret = of_property_read_u32(panel_node, "dsi-panel-hzorizontal", &tmp);
	display_mode->hdisplay = (!ret ? tmp : 0);

	ret = of_property_read_u32(panel_node, "dsi-h-front-porch", &tmp);
	tmp = (!ret ? tmp : 0);
	display_mode->hsync_start = display_mode->hdisplay + tmp;

	ret = of_property_read_u32(panel_node, "dsi-h-back-porch", &tmp);
	tmp = (!ret ? tmp : 0);
	display_mode->hsync_end = display_mode->hsync_start + tmp;

	ret = of_property_read_u32(panel_node, "dsi-h-pulse-width", &tmp);
	tmp = (!ret ? tmp : 0);
	display_mode->htotal = display_mode->hsync_end + tmp;


	ret = of_property_read_u32(panel_node, "dsi-panel-vertical", &tmp);
	display_mode->vdisplay = (!ret ? tmp : 0);

	ret = of_property_read_u32(panel_node, "dsi-v-front-porch", &tmp);
	tmp = (!ret ? tmp : 0);
	display_mode->vsync_start = display_mode->vdisplay + tmp;

	ret = of_property_read_u32(panel_node, "dsi-v-back-porch", &tmp);
	tmp = (!ret ? tmp : 0);
	display_mode->vsync_end = display_mode->vsync_start + tmp;

	ret = of_property_read_u32(panel_node, "dsi-v-pulse-width", &tmp);
	tmp = (!ret ? tmp : 0);
	display_mode->vtotal = display_mode->vsync_end + tmp;

	ret = of_property_read_u32(panel_node, "dsi-panel-refresh", &tmp);
	display_mode->vrefresh = (!ret ? tmp : 0);

	/* get lans */
	ret = of_property_read_u32(panel_node, "dsi-panel-lanes", &tmp);
	dsi_device->lanes  = (!ret ? tmp : 0);

	ret = of_property_read_u32(panel_node, "dsi-panel-format", &tmp);
	dsi_device->format = (!ret ? tmp : 0);

	ret = of_property_read_u32(panel_node, "dsi-panel-mode-flags", &tmp);
	dsi_device->mode_flags = (!ret ? tmp : 0);

	/*  */
	ret = of_property_read_u32(panel_node, "dsi-panel-width-mm", &tmp);
	pinfo->panel_width_mm  = (!ret ? tmp : 0);

	ret = of_property_read_u32(panel_node, "dsi-panel-height-mm", &tmp);
	pinfo->panel_height_mm  = (!ret ? tmp : 0);

	ret = of_property_read_u32(panel_node, "per-color-channel", &tmp);
	pinfo->per_color_channel = (!ret ? tmp : 0);

	/* reset time */
	dsi_parse_reset_seq(panel_node, pinfo->rst_seq, &(pinfo->rst_seq_len), "dsi-reset-sequence");

	return 0;
}

static inline struct innolux_panel *to_innolux_panel(struct drm_panel *panel)
{
	return container_of(panel, struct innolux_panel, base);
}

static int innolux_panel_disable(struct drm_panel *panel)
{
	struct innolux_panel *innolux = to_innolux_panel(panel);

	if (!innolux->enabled)
		return 0;

	DRM_DEV_ERROR(panel->dev, "sugar - in innolux_panel_disable\n");
	innolux->backlight->props.power = FB_BLANK_POWERDOWN;
	backlight_update_status(innolux->backlight);

	innolux->enabled = false;

	return 0;
}

static int innolux_panel_unprepare(struct drm_panel *panel)
{
	struct innolux_panel *innolux = to_innolux_panel(panel);

	if (!innolux->prepared)
		return 0;

	write_cmds(innolux->link, innolux->off_cmds);
	usleep_range(1000, 1000);
	gpiod_set_value_cansleep(innolux->reset_gpio, 0);
	gpiod_set_value_cansleep(innolux->pp33000_gpio, 0);
	gpiod_set_value_cansleep(innolux->pp18000_gpio, 0);

	innolux->prepared = false;

	return 0;
}

static int innolux_panel_prepare(struct drm_panel *panel)
{
	struct innolux_panel *innolux = to_innolux_panel(panel);
	int err, i;

	if (innolux->prepared)
		return 0;

	gpiod_set_value_cansleep(innolux->pp18000_gpio, 1);
	gpiod_set_value_cansleep(innolux->pp33000_gpio, 1);

	/* reset sequence */
	for (i = 0; i < innolux->rst_seq_len; ++i) {
		gpiod_set_value_cansleep(innolux->reset_gpio, innolux->rst_seq[i]);
		if (innolux->rst_seq[++i])
			usleep_range(innolux->rst_seq[i] * 1000, innolux->rst_seq[i] * 1000);
	}

	err = write_cmds(innolux->link, innolux->on_cmds);
	if (err != 0) {
		pr_err("send init code failed!\n");
		goto poweroff;
	}

	innolux->prepared = true;

	return 0;

poweroff:
	gpiod_set_value_cansleep(innolux->reset_gpio, 0);
	gpiod_set_value_cansleep(innolux->pp33000_gpio, 0);
	gpiod_set_value_cansleep(innolux->pp18000_gpio, 0);
	return err;
}

static int innolux_panel_enable(struct drm_panel *panel)
{
	struct innolux_panel *innolux = to_innolux_panel(panel);
	int ret;

	if (innolux->enabled)
		return 0;

	DRM_DEV_ERROR(panel->drm->dev, "sugar - in innolux_panel_enable\n");
	innolux->backlight->props.power = FB_BLANK_UNBLANK;
	ret = backlight_update_status(innolux->backlight);
	if (ret) {
		DRM_DEV_ERROR(panel->drm->dev,
			      "Failed to enable backlight %d\n", ret);
		return ret;
	}

	innolux->enabled = true;

	return 0;
}

static int innolux_panel_get_modes(struct drm_panel *panel)
{
	struct innolux_panel *innolux = to_innolux_panel(panel);
	struct drm_display_mode *mode;

	if (innolux->panel_display_mode == NULL) {
		pr_err("sugar - innolux_panel_get_modes innolux->panel_display_mode == NULL\n");
		return -1;
	}

	mode = drm_mode_duplicate(panel->drm, innolux->panel_display_mode);
	if (!mode) {
		pr_err("sugar - in innolux_panel_get_modes failed to add mode\n");
		return -ENOMEM;
	}

	drm_mode_set_name(mode);

	drm_mode_probed_add(panel->connector, mode);

	panel->connector->display_info.width_mm = innolux->panel_width_mm;
	panel->connector->display_info.height_mm = innolux->panel_height_mm;
	panel->connector->display_info.bpc = innolux->per_color_channel;

	return 1;
}

static const struct drm_panel_funcs innolux_panel_funcs = {
	.disable = innolux_panel_disable,
	.unprepare = innolux_panel_unprepare,
	.prepare = innolux_panel_prepare,
	.enable = innolux_panel_enable,
	.get_modes = innolux_panel_get_modes,
};

static const struct of_device_id innolux_of_match[] = {
	{ .compatible = "HQ,LCM", },
	{ }
};
MODULE_DEVICE_TABLE(of, innolux_of_match);

static int innolux_panel_add(struct innolux_panel *innolux)
{
	struct device *dev = &innolux->link->dev;
	struct device_node *np;
	int err;

	innolux->pp33000_gpio = devm_gpiod_get_optional(dev, "pp33000", GPIOD_OUT_HIGH);
	if (IS_ERR(innolux->pp33000_gpio)) {
		err = PTR_ERR(innolux->pp33000_gpio);
		dev_err(dev, "sugar - failed to get pp33000 gpio: %d\n", err);
		innolux->pp33000_gpio = NULL;
	}

	innolux->pp18000_gpio = devm_gpiod_get_optional(dev, "pp18000", GPIOD_OUT_HIGH);
	if (IS_ERR(innolux->pp18000_gpio)) {
		err = PTR_ERR(innolux->pp18000_gpio);
		dev_err(dev, "sugar - failed to get pp18000 gpio: %d\n", err);
		innolux->pp18000_gpio = NULL;
	}

	innolux->reset_gpio = devm_gpiod_get_optional(dev, "enable", GPIOD_OUT_HIGH);
	if (IS_ERR(innolux->reset_gpio)) {
		err = PTR_ERR(innolux->reset_gpio);
		dev_dbg(dev, "failed to get enable gpio: %d\n", err);
		innolux->reset_gpio = NULL;
	}

	np = of_parse_phandle(dev->of_node, "backlight", 0);
	if (np) {
		innolux->backlight = of_find_backlight_by_node(np);
		of_node_put(np);

		if (!innolux->backlight)
			return -EPROBE_DEFER;
	}

	drm_panel_init(&innolux->base);
	innolux->base.funcs = &innolux_panel_funcs;
	innolux->base.dev = &innolux->link->dev;

	err = drm_panel_add(&innolux->base);
	if (err < 0)
		goto put_backlight;

	return 0;

put_backlight:
	put_device(&innolux->backlight->dev);

	return err;
}

static void innolux_panel_del(struct innolux_panel *innolux)
{
	if (innolux->base.dev)
		drm_panel_remove(&innolux->base);

	put_device(&innolux->backlight->dev);
}

static int innolux_panel_probe(struct mipi_dsi_device *dsi)
{
	struct innolux_panel *innolux;
	int err;

	DRM_DEV_ERROR(&dsi->dev, "sugar - in HQ_LCM innolux_panel_probe - LCM_ID:%d\n", LCM_ID);

	innolux = devm_kzalloc(&dsi->dev, sizeof(*innolux), GFP_KERNEL);
	if (!innolux)
		return -ENOMEM;

	innolux->link = dsi;
	detect_panel_name(LCM_ID);
	panel_parse_dt(innolux);
	mipi_dsi_set_drvdata(dsi, innolux);

	err = innolux_panel_add(innolux);
	if (err < 0)
		return err;

	err = mipi_dsi_attach(dsi);
	return err;
}

static int innolux_panel_remove(struct mipi_dsi_device *dsi)
{
	struct innolux_panel *innolux = mipi_dsi_get_drvdata(dsi);
	int err;

	err = innolux_panel_unprepare(&innolux->base);
	if (err < 0)
		DRM_DEV_ERROR(&dsi->dev, "failed to unprepare panel: %d\n",
			      err);

	err = innolux_panel_disable(&innolux->base);
	if (err < 0)
		DRM_DEV_ERROR(&dsi->dev, "failed to disable panel: %d\n", err);

	err = mipi_dsi_detach(dsi);
	if (err < 0)
		DRM_DEV_ERROR(&dsi->dev, "failed to detach from DSI host: %d\n",
			      err);

	drm_panel_detach(&innolux->base);
	innolux_panel_del(innolux);

	return 0;
}

static void innolux_panel_shutdown(struct mipi_dsi_device *dsi)
{
	struct innolux_panel *innolux = mipi_dsi_get_drvdata(dsi);

	innolux_panel_unprepare(&innolux->base);
	innolux_panel_disable(&innolux->base);
}

static struct mipi_dsi_driver innolux_panel_driver = {
	.driver = {
		.name = "panel-HQ-LCM",
		.of_match_table = innolux_of_match,
	},
	.probe = innolux_panel_probe,
	.remove = innolux_panel_remove,
	.shutdown = innolux_panel_shutdown,
};
module_mipi_dsi_driver(innolux_panel_driver);

module_param_string(detect_panel, panel_cmdline, MAX_PANEL_LEN, 0);

MODULE_AUTHOR("Jerry Han <hanxu5@huaqin.com>");
MODULE_DESCRIPTION("HQ panel driver");
MODULE_LICENSE("GPL v2");
