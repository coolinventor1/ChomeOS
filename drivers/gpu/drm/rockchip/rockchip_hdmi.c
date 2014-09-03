/*
 *  Copyright (C) Fuzhou Rockchip Electronics Co.Ltd
 *Authors:
 *      zwl<zwl@rock-chips.com>
 *      Andy yan <andy.yan@rock-chips.com>
 * Based on drivers/video/rockchip/hdmi/chips/rockchip/rk3188_hdmi.c
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 */

#include <linux/kernel.h>
#include <linux/delay.h>
#include <linux/interrupt.h>
#include <linux/clk.h>
#include <linux/pm_runtime.h>
#include <linux/uaccess.h>
#include <linux/regmap.h>
#include <linux/mfd/syscon.h>
#include <linux/pinctrl/consumer.h>
#include <drm/drmP.h>
#include <drm/drm_crtc_helper.h>
#include <drm/drm_panel.h>
#include <drm/drm_of.h>

#include <linux/of.h>
#include <linux/of_device.h>

#if defined(CONFIG_DEBUG_FS)
#include <linux/fs.h>
#include <linux/debugfs.h>
#include <linux/seq_file.h>
#endif

#include "rockchip_hdmi_hw.h"
#include "rockchip_drm_vop.h"
#include "rockchip_drm_drv.h"

#define DRV_NAME		"rockchip_hdmi"

#define GRF_SOC_CON6             0x025c
#define HDMI_SEL_VOP_LIT	(1 << 4)

#define encoder_to_hdmi_drv(p)	\
	container_of(p, struct rockchip_hdmi_driver, encoder)
#define connector_to_hdmi_drv(p)	\
	container_of(p, struct rockchip_hdmi_driver, connector)

#if defined(CONFIG_DEBUG_FS)
struct rk32_hdmi_reg_table {
	int reg_base;
	int reg_end;
};

static const struct rk32_hdmi_reg_table hdmi_reg_table[] = {
	{IDENTIFICATION_BASE, CONFIG3_ID},
	{INTERRUPT_BASE, IH_MUTE},
	{VIDEO_SAMPLER_BASE, TX_BCBDATA1},
	{VIDEO_PACKETIZER_BASE, VP_MASK},
	{FRAME_COMPOSER_BASE, FC_DBGTMDS2},
	{HDMI_SOURCE_PHY_BASE, PHY_PLLCFGFREQ2},
	{I2C_MASTER_PHY_BASE, PHY_I2CM_SDA_HOLD},
	{AUDIO_SAMPLER_BASE, AHB_DMA_STPADDR_SET1_0},
	{MAIN_CONTROLLER_BASE, MC_SWRSTZREQ_2},
	{COLOR_SPACE_CONVERTER_BASE, CSC_SPARE_2},
	{HDCP_ENCRYPTION_ENGINE_BASE, HDCP_REVOC_LIST},
	{HDCP_BKSV_BASE, HDCPREG_BKSV4},
	{HDCP_AN_BASE, HDCPREG_AN7},
	{ENCRYPTED_DPK_EMBEDDED_BASE, HDCPREG_DPK6},
	{CEC_ENGINE_BASE, CEC_WKUPCTRL},
	{I2C_MASTER_BASE, I2CM_SCDC_UPDATE1},
};

static int rockchip_hdmi_reg_show(struct seq_file *s, void *v)
{
	int i = 0, j = 0;
	u32 val = 0;
	struct rockchip_hdmi *hdmi = s->private;
	seq_puts(s, "\n>>>hdmi_ctl reg");
	for (i = 0; i < 16; i++)
		seq_printf(s, " %2x", i);

	seq_puts(s, "\n------------------------------------------------------");
	for (i = 0; i < ARRAY_SIZE(hdmi_reg_table); i++) {
		for (j = hdmi_reg_table[i].reg_base;
			j <= hdmi_reg_table[i].reg_end; j++) {
			val = hdmi_readl(hdmi, j);
			if ((j - hdmi_reg_table[i].reg_base) % 16 == 0)
				seq_printf(s, "\n>>>hdmi_ctl %2x:", j);
			seq_printf(s, " %02x", val);
		}
	}
	seq_puts(s, "\n----------------------------------------------------\n");

	return 0;
}

static ssize_t rockchip_hdmi_reg_write(struct file *file,
				       const char __user *buf,
				       size_t count, loff_t *ppos)
{
	u32 reg;
	u32 val;
	char kbuf[25];
	struct rockchip_hdmi *hdmi =
		((struct seq_file *)file->private_data)->private;

	if (copy_from_user(kbuf, buf, count))
		return -EFAULT;
	if (sscanf(kbuf, "%x%x", &reg, &val) != 2)
		return -EINVAL;

	if ((reg < 0) || (reg > I2CM_SCDC_UPDATE1)) {
		dev_info(hdmi->dev, "it is no hdmi reg\n");
		return count;
	}
	DRM_INFO("/**********rockchip hdmi reg config******/");
	DRM_INFO("\n reg=%x val=%x\n", reg, val);
	hdmi_writel(hdmi, reg, val);

	return count;
}

static int rockchip_hdmi_reg_open(struct inode *inode, struct file *file)
{
	struct rockchip_hdmi *hdmi = inode->i_private;

	return single_open(file, rockchip_hdmi_reg_show, hdmi);
}

static const struct file_operations rockchip_hdmi_reg_fops = {
	.owner = THIS_MODULE,
	.open = rockchip_hdmi_reg_open,
	.read = seq_read,
	.write = rockchip_hdmi_reg_write,
	.llseek = seq_lseek,
	.release = single_release,
};
#endif

int hdmi_init_video_para(struct rockchip_hdmi_driver *hdmi_drv,
			 struct hdmi_video_para *video)
{
	struct drm_connector *connector = &hdmi_drv->connector;
	struct drm_display_info *display_info = &connector->display_info;

	video->vic = hdmi_drv->vic;
	video->input_mode = VIDEO_INPUT_RGB_YCBCR_444;
	video->input_color = VIDEO_INPUT_COLOR_RGB;
	video->output_mode = hdmi_drv->prop.sink_hdmi;
	video->format_3d = 0;	/* TODO modify according to EDID if need */
	video->pixel_repet = 0;
	/* 0:IT Video Format  1:CE Video Format
	 * TODO modify according to EDID
	 */
	video->color_limit_range = 1;

	switch (display_info->bpc) {
	case 6:
	case 8:
		video->color_depth = HDMI_COLOR_DEPTH_8BIT;
		break;
	case 10:
		video->color_depth = HDMI_COLOR_DEPTH_10BIT;
		break;
	case 12:
		video->color_depth = HDMI_COLOR_DEPTH_12BIT;
		break;
	case 16:
		video->color_depth = HDMI_COLOR_DEPTH_16BIT;
		break;
	default:
		video->color_depth = HDMI_COLOR_DEPTH_8BIT;
		break;
	}

	if (display_info->color_formats & DRM_COLOR_FORMAT_YCRCB444)
		video->output_color = VIDEO_OUTPUT_YCBCR444;
	else if (display_info->color_formats & DRM_COLOR_FORMAT_YCRCB422)
		video->output_color = VIDEO_OUTPUT_YCBCR422;
	else
		video->output_color = VIDEO_OUTPUT_RGB444;

	/*For DVI, output RGB */
	if (hdmi_drv->prop.sink_hdmi == 0)
		video->output_color = VIDEO_OUTPUT_RGB444;

	return 0;
}

static int rockchip_hdmi_clk_enable(struct rockchip_hdmi *hdmi)
{
	clk_prepare_enable(hdmi->pclk);
	clk_prepare_enable(hdmi->hdcp_clk);

	return 0;
}

static int rockchip_hdmi_clk_disable(struct rockchip_hdmi *hdmi)
{
	clk_disable_unprepare(hdmi->pclk);
	clk_disable_unprepare(hdmi->hdcp_clk);

	return 0;
}

static int rockchip_hdmi_init(struct rockchip_hdmi *hdmi)
{
	/* TODO: modify register operta */
	int ret = 0;
	u32 val = 0;

	hdmi->lcdc_id = 1;
	/* lcdc source select */
	val = (0x01 << 20) | (hdmi->lcdc_id << 4);
	ret += regmap_write(hdmi->grf, GRF_SOC_CON6, val);
	ret += regmap_write(hdmi->grf, 0x74, 0x30002000);
	ret += regmap_write(hdmi->grf, 0x78, 0x00030002);
	if (ret != 0) {
		dev_err(hdmi->dev, "Could not write to GRF: %d\n", ret);
		return ret;
	}

	rockchip_hdmi_hw_reset(hdmi);

	return ret;
}

static int
rockchip_hdmi_connector_fill_modes(struct drm_connector *connector,
				   unsigned int max_width,
				   unsigned int max_height)
{
	/* TODO: */
	max_width = 1920;
	max_height = 1080;

	return drm_helper_probe_single_connector_modes(connector,
						max_width, max_height);
}

static enum drm_connector_status
rockchip_hdmi_connector_detect(struct drm_connector *connector, bool force)
{
	struct rockchip_hdmi_driver *hdmi_drv =
				connector_to_hdmi_drv(connector);
	struct rockchip_hdmi *hdmi = hdmi_drv_to_hdmi(hdmi_drv);
	enum drm_connector_status status;
	int hotplug;

	hotplug = rockchip_hdmi_hw_detect_hotplug(hdmi);

	status = (hotplug == HDMI_HPD_ACTIVED) ?
		 connector_status_connected : connector_status_disconnected;
	if (status != connector->status) {
		DRM_INFO("%s status updated from %s to %s\n",
			 drm_get_connector_name(connector),
			 drm_get_connector_status_name(connector->status),
			 drm_get_connector_status_name(status));
	}

	if (status == connector_status_disconnected)
		hdmi_drv->edid = NULL;

	return status;
}

static void rockchip_hdmi_connector_destroy(struct drm_connector *connector)
{
	drm_sysfs_connector_remove(connector);
	drm_connector_cleanup(connector);
}

static const struct drm_connector_funcs rockchip_drm_connector_funcs = {
	.dpms = drm_helper_connector_dpms,
	.detect = rockchip_hdmi_connector_detect,
	.fill_modes = rockchip_hdmi_connector_fill_modes,
	.destroy = rockchip_hdmi_connector_destroy,
};

static int
rockchip_hdmi_connector_get_modes(struct drm_connector *connector)
{
	struct rockchip_hdmi_driver *hdmi_drv =
					connector_to_hdmi_drv(connector);
	struct edid *edid;

	/* the system will get edid more than one time,
	 * if we aready have get the edid success before,
	 * reused it
	 */
	if (hdmi_drv->edid)
		edid = hdmi_drv->edid;
	else
		edid = drm_get_edid(connector, &hdmi_drv->i2c);

	if (!edid)
		return 0;

	/* this will destory when hdmi unplug */
	hdmi_drv->edid = edid;
	hdmi_drv->prop.sink_hdmi = 1;
	drm_mode_connector_update_edid_property(connector, edid);

	return drm_add_edid_modes(connector, edid);
}

static struct drm_encoder *
rockchip_hdmi_connector_best_encoder(struct drm_connector *connector)
{
	struct rockchip_hdmi_driver *hdmi_drv =
					connector_to_hdmi_drv(connector);

	return &hdmi_drv->encoder;
}

static enum drm_mode_status
rockchip_hdmi_connector_mode_valid(struct drm_connector *connector,
				   struct drm_display_mode *mode)
{
	bool valid = false;

	valid = ((mode->vdisplay == 1080) && (mode->hdisplay == 1920)) ||
		((mode->vdisplay == 768) && (mode->hdisplay == 1024)) ||
		((mode->vdisplay == 720) && (mode->hdisplay == 1280)) ||
		((mode->vdisplay == 576) && (mode->hdisplay == 720)) ||
		((mode->vdisplay == 480) && (mode->hdisplay == 720));
	if (!valid)
		return MODE_BAD;

	DRM_DEBUG_KMS("valid mode xres:%d yres:%d\n", mode->hdisplay,
		      mode->vdisplay);

	return MODE_OK;
}

static struct drm_connector_helper_funcs rockchip_drm_connector_helper_funcs = {
	.get_modes = rockchip_hdmi_connector_get_modes,
	.mode_valid = rockchip_hdmi_connector_mode_valid,
	.best_encoder = rockchip_hdmi_connector_best_encoder,
};

static void rockchip_hdmi_encoder_dpms(struct drm_encoder *encoder, int mode)
{
	struct rockchip_hdmi_driver *hdmi_drv = encoder_to_hdmi_drv(encoder);
	struct rockchip_hdmi *hdmi = hdmi_drv_to_hdmi(hdmi_drv);

	dev_info(hdmi->dev, "%s mode:%d\n", __func__, mode);

	if (hdmi->drv.dpms_mode == mode)
		return;

	switch (mode) {
	case DRM_MODE_DPMS_ON:
		if (pm_runtime_suspended(hdmi->dev))
			pm_runtime_get_sync(hdmi->dev);
		break;
	case DRM_MODE_DPMS_STANDBY:
	case DRM_MODE_DPMS_SUSPEND:
	case DRM_MODE_DPMS_OFF:
		if (!pm_runtime_suspended(hdmi->dev))
			pm_runtime_get_sync(hdmi->dev);
		break;
	default:
		break;
	}

	hdmi->drv.dpms_mode = mode;
}

static void rockchip_hdmi_mode_fixup(struct drm_connector *connector,
				     const struct drm_display_mode *mode,
				     struct drm_display_mode *adjusted_mode)
{
	struct drm_display_mode *m;
	enum drm_mode_status mode_ok;
	struct rockchip_hdmi_driver *hdmi_drv =
					connector_to_hdmi_drv(connector);
	struct rockchip_hdmi *hdmi = hdmi_drv_to_hdmi(hdmi_drv);

	DRM_DEBUG_KMS("%s\n", drm_get_connector_name(connector));

	drm_mode_set_crtcinfo(adjusted_mode, 0);

	mode_ok = rockchip_hdmi_connector_mode_valid(connector, adjusted_mode);

	/* just return if user desired mode exists. */
	if (mode_ok == MODE_OK)
		return;

	/*
	 * otherwise, find the most suitable mode among modes and change it
	 * to adjusted_mode.
	 */
	list_for_each_entry(m, &connector->modes, head) {
		mode_ok = rockchip_hdmi_connector_mode_valid(connector, m);

		if (mode_ok == MODE_OK) {
			struct drm_mode_object base;
			struct list_head head;

			dev_info(hdmi->dev, "desired mode doesn't exist so\n"
				 "use the most suitable mode among modes:.\n"
				 "Adjusted Mode: [%d]x[%d] [%d]Hz\n",
				 m->hdisplay, m->vdisplay, m->vrefresh);

			/* preserve display mode header while copying. */
			head = adjusted_mode->head;
			base = adjusted_mode->base;
			memcpy(adjusted_mode, m, sizeof(*m));
			adjusted_mode->head = head;
			adjusted_mode->base = base;
			break;
		}
	}
}

static bool rockchip_hdmi_encoder_mode_fixup(struct drm_encoder *encoder,
					const struct drm_display_mode *mode,
					struct drm_display_mode *adjusted_mode)
{
	struct drm_device *dev = encoder->dev;
	struct drm_connector *connector;

	list_for_each_entry(connector, &dev->mode_config.connector_list, head) {
		if (connector->encoder == encoder)
			rockchip_hdmi_mode_fixup(connector,
						 mode, adjusted_mode);
	}

	return true;
}

static int drm_display_mode_to_vic(struct drm_display_mode *m)
{
	int vic;
	int xres = m->hdisplay;
	int yres = m->vdisplay;
	int vrefresh = drm_mode_vrefresh(m);

	vic = drm_match_cea_mode(m);
	if (!vic) {
		if ((xres == 1920) && (yres == 1080) && (vrefresh == 60))
			vic = 16;
		else if ((xres == 1920) && (yres == 1080) && (vrefresh == 50))
			vic = 31;
		else if ((xres == 1280) && (yres == 720) && (vrefresh == 60))
			vic = 4;
		else if ((xres == 1280) && (yres == 720) && (vrefresh == 50))
			vic = 19;
		else if ((xres == 720) && (yres == 576) && (vrefresh == 50))
			vic = 17;
		else if ((xres == 720) && (yres == 480) && (vrefresh == 60))
			vic = 2;
		else
			vic = 0;
	}
	DRM_INFO("%s: %dx%d@%d--%d vic:%d\n", __func__,
		 xres, yres, m->clock * 1000, vrefresh, vic);

	return vic;
}

static void rockchip_hdmi_encoder_mode_set(struct drm_encoder *encoder,
					   struct drm_display_mode *mode,
					   struct drm_display_mode *adjusted)
{
	struct rockchip_hdmi_driver *hdmi_drv = encoder_to_hdmi_drv(encoder);
	struct rockchip_hdmi *hdmi = hdmi_drv_to_hdmi(hdmi_drv);
	struct device *dev = hdmi->dev;
	struct hdmi_video_para *video;
	struct hdmi_audio *audio;
	u32 val;
	int ret;

	ret = rockchip_drm_encoder_get_mux_id(hdmi->dev->of_node, encoder);
	if (ret < 0)
		return;

	if (ret)
		val = HDMI_SEL_VOP_LIT | (HDMI_SEL_VOP_LIT << 16);
	else
		val = HDMI_SEL_VOP_LIT << 16;

	dev_info(hdmi->dev, "vop %s output to hdmi\n",
		 ret ? "LIT" : "BIG");
	ret = regmap_write(hdmi->grf, GRF_SOC_CON6, val);
	if (ret != 0) {
		dev_err(dev, "cannot write to GRF: %d\n", ret);
		return;
	}

	/* hdmi video parameter config */
	video = kzalloc(sizeof(struct hdmi_video_para), GFP_KERNEL);
	if (!video) {
		dev_err(dev, "no memory for hdmi video para!\n");
		return;
	}
	video->private = mode;
	hdmi_drv->vic = drm_display_mode_to_vic(mode);
	hdmi_init_video_para(hdmi_drv, video);
	ret = rockchip_hdmi_hw_config_video(hdmi, video);
	if (ret < 0) {
		dev_err(dev, "hdmi hw config video failed.\n");
		return;
	}

	/* hdmi audio parameter config */
	audio = kzalloc(sizeof(struct hdmi_audio), GFP_KERNEL);
	if (!audio) {
		dev_err(dev, "no memory for hdmi video para!\n");
		return;
	}
	audio->channel = I2S_CHANNEL_7_8;
	audio->rate = HDMI_AUDIO_FS_44100;
	audio->word_length = HDMI_AUDIO_WORD_LENGTH_16bit;
	audio->type = INPUT_IIS;
	ret = rockchip_hdmi_hw_config_audio(hdmi, audio);
	if (ret < 0)
		dev_err(dev, "hdmi hw config audio failed.\n");

	rockchip_hdmi_hw_control_output(hdmi, HDMI_ENABLE);
}

static void rockchip_hdmi_encoder_prepare(struct drm_encoder *encoder)
{
	struct rockchip_hdmi_driver *hdmi_drv = encoder_to_hdmi_drv(encoder);
	struct rockchip_hdmi *hdmi = hdmi_drv_to_hdmi(hdmi_drv);
	int ret;

	ret = rockchip_drm_crtc_mode_config(encoder->crtc,
					    hdmi_drv->connector.connector_type,
					    ROCKCHIP_OUT_MODE_AAAA);
	if (ret < 0) {
		dev_err(hdmi->dev, "Could not set crtc mode config: %d.\n", ret);
		return;
	}

	DRM_DEBUG_KMS("........\n");
}

static void rockchip_hdmi_encoder_commit(struct drm_encoder *encoder)
{
	/* TODO: */
	/* rockchip_hdmi_encoder_dpms(encoder, DRM_MODE_DPMS_ON); */
}

static void rockchip_hdmi_encoder_disable(struct drm_encoder *encoder)
{
	DRM_DEBUG_KMS("........\n");
}

static struct drm_encoder_helper_funcs rockchip_drm_encoder_helper_funcs = {
	.dpms = rockchip_hdmi_encoder_dpms,
	.mode_fixup = rockchip_hdmi_encoder_mode_fixup,
	.mode_set = rockchip_hdmi_encoder_mode_set,
	.prepare = rockchip_hdmi_encoder_prepare,
	.commit = rockchip_hdmi_encoder_commit,
	.disable = rockchip_hdmi_encoder_disable,
};

static void rockchip_hdmi_encoder_destroy(struct drm_encoder *encoder)
{
	drm_encoder_cleanup(encoder);
}

static struct drm_encoder_funcs rockchip_drm_encoder_funcs = {
	.destroy = rockchip_hdmi_encoder_destroy,
};

static int rockchip_hdmi_parse_dt(struct rockchip_hdmi *hdmi)
{
	int val = 0;
	struct device *dev = hdmi->dev;
	struct device_node *np = hdmi->dev->of_node;

	if (!of_property_read_u32(np, "rockchips,hdmi_audio_source", &val))
		hdmi->drv.audio.type = val;

	hdmi->grf = syscon_regmap_lookup_by_phandle(np, "rockchip,grf");
	if (IS_ERR(hdmi->grf)) {
		dev_err(dev, "read rockchip,grf node failed\n");
		return PTR_ERR(hdmi->grf);
	}

	hdmi->pclk = devm_clk_get(dev, "pclk_hdmi");
	if (IS_ERR(hdmi->pclk)) {
		dev_err(dev, "cannot get hdmi pclk\n");
		return PTR_ERR(hdmi->pclk);
	}

	hdmi->hdcp_clk = devm_clk_get(dev, "hdcp_clk_hdmi");
	if (IS_ERR(hdmi->hdcp_clk)) {
		dev_err(dev, "cannot get hdmi hdcp clk\n");
		return PTR_ERR(hdmi->hdcp_clk);
	}

	return 0;
}

static int rockchip_hdmi_drv_init(struct rockchip_hdmi *hdmi)
{
	struct device *dev = hdmi->dev;
	struct platform_device *pdev = to_platform_device(dev);
	struct resource *res;
	int ret;

	if (!dev->of_node) {
		dev_err(dev, "no dts node found for  rockchip hdmi!\n");
		return -EINVAL;
	}

	ret = rockchip_hdmi_parse_dt(hdmi);
	if (ret < 0)
		return ret;

	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	hdmi->regbase = devm_ioremap_resource(dev, res);
	if (IS_ERR(hdmi->regbase)) {
		dev_err(dev, "cannot ioremap registers\n");
		return PTR_ERR(hdmi->regbase);
	}

	ret = rockchip_hdmi_ddc_i2c_register(&hdmi->drv);
	if (ret) {
		dev_err(dev, "cannot create i2c adapter for ddc\n");
		return ret;
	}

	rockchip_hdmi_clk_enable(hdmi);
	rockchip_hdmi_init(hdmi);

#if defined(CONFIG_DEBUG_FS)
	hdmi->drv.debugfs_dir = debugfs_create_dir("rockchip-hdmi", NULL);
	if (IS_ERR(hdmi->drv.debugfs_dir))
		dev_err(dev, "failed to create debugfs dir!\n");

	debugfs_create_file("hdmi", S_IRUSR, hdmi->drv.debugfs_dir,
			    hdmi, &rockchip_hdmi_reg_fops);
#endif

	pm_runtime_enable(dev);
	dev_set_name(dev, DRV_NAME);

	return 0;
}

static int rockchip_hdmi_bind(struct device *dev, struct device *master,
			      void *data)
{
	struct rockchip_hdmi *hdmi = dev_get_drvdata(dev);
	struct rockchip_hdmi_driver *hdmi_drv;
	struct drm_encoder *encoder;
	struct drm_connector *connector;
	struct drm_device *drm_dev = data;
	int ret;

	ret = rockchip_hdmi_drv_init(hdmi);
	if (ret < 0)
		return ret;

	hdmi_drv = &hdmi->drv;
	hdmi_drv->drm_dev = drm_dev;

	encoder = &hdmi_drv->encoder;

	encoder->possible_crtcs = drm_of_find_possible_crtcs(drm_dev,
							     dev->of_node);
	DRM_DEBUG_KMS("possible_crtcs = 0x%x\n", encoder->possible_crtcs);

	ret = drm_encoder_init(drm_dev, encoder, &rockchip_drm_encoder_funcs,
			       DRM_MODE_ENCODER_TMDS);
	if (ret) {
		DRM_ERROR("failed to initialize encoder with drm\n");
		return ret;
	}

	drm_encoder_helper_add(encoder, &rockchip_drm_encoder_helper_funcs);

	connector = &hdmi_drv->connector;
	connector->polled = DRM_CONNECTOR_POLL_CONNECT |
			    DRM_CONNECTOR_POLL_DISCONNECT;
	connector->dpms = DRM_MODE_DPMS_OFF;

	ret = drm_connector_init(drm_dev, connector,
				 &rockchip_drm_connector_funcs,
				 DRM_MODE_CONNECTOR_HDMIA);
	if (ret) {
		DRM_ERROR("failed to initialize connector with drm\n");
		goto err_free_encoder;
	}

	drm_connector_helper_add(connector,
				 &rockchip_drm_connector_helper_funcs);

	ret = drm_sysfs_connector_add(connector);
	if (ret) {
		DRM_ERROR("failed to add drm_sysfs\n");
		goto err_free_connector;
	}

	ret = drm_mode_connector_attach_encoder(connector, encoder);
	if (ret) {
		DRM_ERROR("failed to attach connector and encoder\n");
		goto err_free_connector_sysfs;
	}

	return 0;

err_free_connector_sysfs:
	drm_sysfs_connector_remove(connector);
err_free_connector:
	drm_connector_cleanup(connector);
err_free_encoder:
	drm_encoder_cleanup(encoder);
	return ret;
}

static void rockchip_hdmi_unbind(struct device *dev, struct device *master,
				 void *data)
{
	struct rockchip_hdmi *hdmi = dev_get_drvdata(dev);
	struct drm_encoder *encoder;

	encoder = &hdmi->drv.encoder;

	rockchip_hdmi_encoder_dpms(encoder, DRM_MODE_DPMS_OFF);
	encoder->funcs->destroy(encoder);
	drm_sysfs_connector_remove(&hdmi->drv.connector);
	drm_connector_cleanup(&hdmi->drv.connector);
	drm_encoder_cleanup(encoder);
}

static const struct component_ops rockchip_hdmi_component_ops = {
	.bind = rockchip_hdmi_bind,
	.unbind = rockchip_hdmi_unbind,
};

static int rockchip_hdmi_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct rockchip_hdmi *hdmi;

	if (!dev->of_node) {
		dev_err(dev, "can't find hdmi devices\n");
		return -ENODEV;
	}

	hdmi = devm_kzalloc(dev, sizeof(*hdmi), GFP_KERNEL);
	if (!hdmi) {
		dev_err(dev, "no memory for rockchip hdmi!\n");
		return -ENOMEM;
	}
	hdmi->dev = dev;
	platform_set_drvdata(pdev, hdmi);

	return component_add(dev, &rockchip_hdmi_component_ops);
}

static int rockchip_hdmi_remove(struct platform_device *pdev)
{
	struct rockchip_hdmi *hdmi = platform_get_drvdata(pdev);
	component_del(&pdev->dev, &rockchip_hdmi_component_ops);
	rockchip_hdmi_clk_disable(hdmi);

	return 0;
}

static void rockchip_hdmi_shutdown(struct platform_device *pdev)
{
	struct rockchip_hdmi *hdmi = platform_get_drvdata(pdev);
	rockchip_hdmi_clk_disable(hdmi);
}

#ifdef CONFIG_PM_RUNTIME
static int hdmi_runtime_suspend(struct device *dev)
{
	struct rockchip_hdmi *hdmi = dev_get_drvdata(dev);

	rockchip_hdmi_clk_disable(hdmi);
	DRM_INFO("%s ....\n", __func__);

	return 0;
}

static int hdmi_runtime_resume(struct device *dev)
{
	struct rockchip_hdmi *hdmi = dev_get_drvdata(dev);

	rockchip_hdmi_clk_enable(hdmi);
	rockchip_hdmi_init(hdmi);
	DRM_INFO("%s ....\n", __func__);

	return 0;
}
#endif

static const struct dev_pm_ops hdmi_pm_ops = {
	SET_SYSTEM_SLEEP_PM_OPS(hdmi_runtime_suspend, hdmi_runtime_resume)
};

static const struct of_device_id rockchip_hdmi_of_match[] = {
	{.compatible = "rockchip,rk3288-hdmi",},
	{}
};

static struct platform_driver rockchip_hdmi_driver = {
	.probe = rockchip_hdmi_probe,
	.remove = rockchip_hdmi_remove,
	.driver = {
		.name = DRV_NAME,
		.owner = THIS_MODULE,
		.pm = &hdmi_pm_ops,
		.of_match_table = rockchip_hdmi_of_match,
	},
	.shutdown = rockchip_hdmi_shutdown,
};
module_platform_driver(rockchip_hdmi_driver);

MODULE_AUTHOR("Andy yan <andy.yan@rock-chips.com>");
MODULE_DESCRIPTION("Rockchip HDMI Driver");
MODULE_LICENSE("GPL v2");
MODULE_ALIAS("platform:" DRV_NAME);
MODULE_DEVICE_TABLE(of, rockchip_hdmi_of_match)
