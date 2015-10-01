/*
 * Copyright (c) 2014 MediaTek Inc.
 * Author: Jie Qiu <jie.qiu@mediatek.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */
#include <drm/drmP.h>
#include <drm/drm_crtc.h>
#include <drm/drm_crtc_helper.h>
#include <drm/drm_atomic_helper.h>
#include <linux/clk.h>
#include <linux/debugfs.h>
#include <linux/i2c.h>
#include <linux/kernel.h>
#include <linux/of_platform.h>
#include <linux/of.h>
#include <linux/of_gpio.h>
#include <linux/of_graph.h>
#include <linux/of_irq.h>
#include <linux/phy/phy.h>
#include <linux/platform_device.h>
#include "mtk_hdmi.h"
#include "mtk_hdmi_hw.h"
#include "mtk_hdmi_phy.h"

static const char * const mtk_hdmi_clk_names[MTK_HDMI_CLK_COUNT] = {
	[MTK_HDMI_CLK_CEC] = "cec",
	[MTK_HDMI_CLK_HDMI_SEL] = "hdmi_sel",
	[MTK_HDMI_CLK_HDMI_DIV1] = "hdmi_div1",
	[MTK_HDMI_CLK_HDMI_PIXEL] = "hdmi_pixel",
	[MTK_HDMI_CLK_HDMI_PLL] = "hdmi_pll",
	[MTK_HDMI_CLK_AUD_BCLK] = "aud_bclk",
	[MTK_HDMI_CLK_AUD_SPDIF] = "aud_spdif",
};

static const enum mtk_hdmi_clk_id mtk_hdmi_enable_clocks[] = {
	MTK_HDMI_CLK_CEC,
	MTK_HDMI_CLK_HDMI_PIXEL,
	MTK_HDMI_CLK_HDMI_PLL,
	MTK_HDMI_CLK_AUD_BCLK,
	MTK_HDMI_CLK_AUD_SPDIF,
};

static int mtk_hdmi_get_all_clk(struct mtk_hdmi *hdmi,
				struct device_node *np)
{
	int i;

	for (i = 0; i < ARRAY_SIZE(mtk_hdmi_clk_names); i++) {
		hdmi->clk[i] = of_clk_get_by_name(np,
						  mtk_hdmi_clk_names[i]);
		if (IS_ERR(hdmi->clk[i]))
			return PTR_ERR(hdmi->clk[i]);
	}
	return 0;
}

static int mtk_hdmi_clk_all_enable(struct mtk_hdmi *hdmi)
{
	int i;
	int ret;

	for (i = 0; i < ARRAY_SIZE(mtk_hdmi_enable_clocks); i++) {
		ret = clk_prepare_enable(hdmi->clk[mtk_hdmi_enable_clocks[i]]);
		if (ret) {
			dev_err(hdmi->dev, "enable clk %s failed!\n",
				mtk_hdmi_clk_names[mtk_hdmi_enable_clocks[i]]);
			goto err;
		}
	}

	return 0;

err:
	while (--i >= 0)
		clk_disable_unprepare(hdmi->clk[mtk_hdmi_enable_clocks[i]]);

	return ret;
}

static void mtk_hdmi_clk_all_disable(struct mtk_hdmi *hdmi)
{
	int i;

	for (i = 0; i < ARRAY_SIZE(mtk_hdmi_enable_clocks); i++)
		clk_disable_unprepare(hdmi->clk[mtk_hdmi_enable_clocks[i]]);
}

static enum drm_connector_status hdmi_conn_detect(struct drm_connector *conn,
						  bool force)
{
	struct mtk_hdmi *hdmi = hdmi_ctx_from_conn(conn);

	return hdmi->hpd ?
	       connector_status_connected : connector_status_disconnected;
}

static void hdmi_conn_destroy(struct drm_connector *conn)
{
	drm_connector_unregister(conn);
	drm_connector_cleanup(conn);
}

static int hdmi_conn_set_property(struct drm_connector *conn,
				  struct drm_property *property, uint64_t val)
{
	return 0;
}

static int mtk_hdmi_conn_get_modes(struct drm_connector *conn)
{
	struct mtk_hdmi *hdmi = hdmi_ctx_from_conn(conn);
	struct edid *edid;
	int ret;

	if (!hdmi->ddc_adpt)
		return -ENODEV;

	edid = drm_get_edid(conn, hdmi->ddc_adpt);
	if (!edid)
		return -ENODEV;

	hdmi->dvi_mode = !drm_detect_hdmi_monitor(edid);

	drm_mode_connector_update_edid_property(conn, edid);

	ret = drm_add_edid_modes(conn, edid);
	kfree(edid);
	return ret;
}

static int mtk_hdmi_conn_mode_valid(struct drm_connector *conn,
				    struct drm_display_mode *mode)
{
	struct mtk_hdmi *hdmi = hdmi_ctx_from_conn(conn);

	dev_info(hdmi->dev, "xres=%d, yres=%d, refresh=%d, intl=%d clock=%d\n",
		 mode->hdisplay, mode->vdisplay, mode->vrefresh,
		 !!(mode->flags & DRM_MODE_FLAG_INTERLACE), mode->clock * 1000);

	if (hdmi->bridge.next) {
		struct drm_display_mode adjusted_mode;

		drm_mode_copy(&adjusted_mode, mode);
		if (!drm_bridge_mode_fixup(hdmi->bridge.next, mode,
					   &adjusted_mode))
			return MODE_BAD;
	}

	if (mode->clock >= hdmi->min_clock &&
	    mode->clock <= hdmi->max_clock &&
	    mode->hdisplay <= 0x1fff &&
	    mode->vdisplay <= 0x1fff)
		return MODE_OK;

	return MODE_BAD;
}

static struct drm_encoder *mtk_hdmi_conn_best_enc(struct drm_connector *conn)
{
	struct mtk_hdmi *hdmi = hdmi_ctx_from_conn(conn);

	return hdmi->bridge.encoder;
}

static const struct drm_connector_funcs mtk_hdmi_connector_funcs = {
	.dpms = drm_atomic_helper_connector_dpms,
	.detect = hdmi_conn_detect,
	.fill_modes = drm_helper_probe_single_connector_modes,
	.destroy = hdmi_conn_destroy,
	.set_property = hdmi_conn_set_property,
	.reset = drm_atomic_helper_connector_reset,
	.atomic_duplicate_state = drm_atomic_helper_connector_duplicate_state,
	.atomic_destroy_state = drm_atomic_helper_connector_destroy_state,
};

static const struct drm_connector_helper_funcs
		mtk_hdmi_connector_helper_funcs = {
	.get_modes = mtk_hdmi_conn_get_modes,
	.mode_valid = mtk_hdmi_conn_mode_valid,
	.best_encoder = mtk_hdmi_conn_best_enc,
};

/*
 * Bridge callbacks
 */

int mtk_hdmi_bridge_attach(struct drm_bridge *bridge)
{
	struct mtk_hdmi *hdmi = hdmi_ctx_from_bridge(bridge);
	int ret;

	ret = drm_connector_init(bridge->encoder->dev, &hdmi->conn,
				 &mtk_hdmi_connector_funcs,
				 DRM_MODE_CONNECTOR_HDMIA);
	if (ret) {
		dev_err(hdmi->dev, "Failed to initialize connector: %d\n", ret);
		return ret;
	}
	drm_connector_helper_add(&hdmi->conn, &mtk_hdmi_connector_helper_funcs);

	hdmi->conn.polled = DRM_CONNECTOR_POLL_HPD;
	hdmi->conn.interlace_allowed = true;
	hdmi->conn.doublescan_allowed = false;

	ret = drm_connector_register(&hdmi->conn);
	if (ret) {
		dev_err(hdmi->dev, "Failed to register connector: %d\n", ret);
		return ret;
	}

	ret = drm_mode_connector_attach_encoder(&hdmi->conn,
						bridge->encoder);
	if (ret) {
		dev_err(hdmi->dev,
			"Failed to attach connector to encoder: %d\n", ret);
		return ret;
	}

	if (bridge->next) {
		bridge->next->encoder = bridge->encoder;
		ret = drm_bridge_attach(bridge->encoder->dev, bridge->next);
		if (ret) {
			dev_err(hdmi->dev,
				"Failed to attach external bridge: %d\n", ret);
			return ret;
		}
	}

	return 0;
}

bool mtk_hdmi_bridge_mode_fixup(struct drm_bridge *bridge,
				const struct drm_display_mode *mode,
				struct drm_display_mode *adjusted_mode)
{
	return true;
}


void mtk_hdmi_bridge_disable(struct drm_bridge *bridge)
{
	struct mtk_hdmi *hdmi = hdmi_ctx_from_bridge(bridge);

	phy_power_off(hdmi->phy);
}

void mtk_hdmi_bridge_post_disable(struct drm_bridge *bridge)
{
	struct mtk_hdmi *hdmi = hdmi_ctx_from_bridge(bridge);

	mtk_hdmi_power_off(hdmi);
}

void mtk_hdmi_bridge_mode_set(struct drm_bridge *bridge,
			      struct drm_display_mode *mode,
			      struct drm_display_mode *adjusted_mode)
{
	struct mtk_hdmi *hdmi = hdmi_ctx_from_bridge(bridge);

	dev_info(hdmi->dev, "cur info: name:%s, hdisplay:%d\n",
		 adjusted_mode->name, adjusted_mode->hdisplay);
	dev_info(hdmi->dev, "hsync_start:%d,hsync_end:%d, htotal:%d",
		 adjusted_mode->hsync_start, adjusted_mode->hsync_end,
		 adjusted_mode->htotal);
	dev_info(hdmi->dev, "hskew:%d, vdisplay:%d\n",
		 adjusted_mode->hskew, adjusted_mode->vdisplay);
	dev_info(hdmi->dev, "vsync_start:%d, vsync_end:%d, vtotal:%d",
		 adjusted_mode->vsync_start, adjusted_mode->vsync_end,
		 adjusted_mode->vtotal);
	dev_info(hdmi->dev, "vscan:%d, flag:%d\n",
		 adjusted_mode->vscan, adjusted_mode->flags);

	drm_mode_copy(&hdmi->mode, adjusted_mode);
	hdmi->mode_changed = true;
}

void mtk_hdmi_bridge_pre_enable(struct drm_bridge *bridge)
{
	struct mtk_hdmi *hdmi = hdmi_ctx_from_bridge(bridge);

	mtk_hdmi_power_on(hdmi);
}

void mtk_hdmi_bridge_enable(struct drm_bridge *bridge)
{
	struct mtk_hdmi *hdmi = hdmi_ctx_from_bridge(bridge);

	if (hdmi->mode_changed) {
		mtk_hdmi_output_set_display_mode(hdmi, &hdmi->mode);
		hdmi->mode_changed = false;
	}
	phy_power_on(hdmi->phy);
}

static const struct drm_bridge_funcs mtk_hdmi_bridge_funcs = {
	.attach = mtk_hdmi_bridge_attach,
	.mode_fixup = mtk_hdmi_bridge_mode_fixup,
	.disable = mtk_hdmi_bridge_disable,
	.post_disable = mtk_hdmi_bridge_post_disable,
	.mode_set = mtk_hdmi_bridge_mode_set,
	.pre_enable = mtk_hdmi_bridge_pre_enable,
	.enable = mtk_hdmi_bridge_enable,
};

static void __iomem *mtk_hdmi_resource_ioremap(struct platform_device *pdev,
					       const char *name)
{
	struct resource *mem;

	mem = platform_get_resource_byname(pdev, IORESOURCE_MEM, name);
	if (mem)
		dev_info(&pdev->dev,
			 "name: %s, physical adr: 0x%llx, end: 0x%llx\n",
			 name, mem->start, mem->end);

	return devm_ioremap_resource(&pdev->dev, mem);
}

static int mtk_hdmi_dt_parse_pdata(struct mtk_hdmi *hdmi,
				   struct platform_device *pdev)
{
	struct device_node *np = pdev->dev.of_node;
	struct device_node *i2c_np = NULL;
	int ret;

	hdmi->flt_n_5v_gpio = of_get_named_gpio(np, "flt_n_5v-gpios", 0);
	if (hdmi->flt_n_5v_gpio < 0) {
		dev_err(&pdev->dev, "hdmi->flt_n_5v_gpio = %d\n",
			hdmi->flt_n_5v_gpio);
		goto err;
	}

	ret = mtk_hdmi_get_all_clk(hdmi, np);
	if (ret) {
		dev_err(&pdev->dev, "get clk from dt failed!\n");
		goto err;
	}

	hdmi->sys_regs = mtk_hdmi_resource_ioremap(pdev, "sys");
	if (IS_ERR(hdmi->sys_regs)) {
		dev_err(&pdev->dev, "Failed to ioremap mmsys config: %ld\n",
			PTR_ERR(hdmi->sys_regs));
		goto err;
	}

	hdmi->grl_regs = mtk_hdmi_resource_ioremap(pdev, "grl");
	if (IS_ERR(hdmi->grl_regs)) {
		dev_err(&pdev->dev, "Failed to ioremap hdmi_shell: %ld\n",
			PTR_ERR(hdmi->grl_regs));
		goto err;
	}

	hdmi->cec_regs = mtk_hdmi_resource_ioremap(pdev, "cec");
	if (IS_ERR(hdmi->cec_regs)) {
		dev_err(&pdev->dev, "Failed to ioremap cec: %ld\n",
			PTR_ERR(hdmi->grl_regs));
		goto err;
	}

	hdmi->irq = irq_of_parse_and_map(np, 0);
	if (hdmi->irq < 0) {
		dev_err(&pdev->dev, "get irq failed, irq = %d !\n", hdmi->irq);
		goto err;
	}

	i2c_np = of_parse_phandle(np, "ddc-i2c-bus", 0);
	if (!i2c_np) {
		dev_err(&pdev->dev, "find i2c node failed!\n");
		goto err;
	}

	hdmi->ddc_adpt = of_find_i2c_adapter_by_node(i2c_np);
	if (!hdmi->ddc_adpt) {
		dev_err(&pdev->dev, "Failed to get ddc i2c adapter by node\n");
		goto err;
	}

	ret = of_property_read_u32(np, "min_clock", &hdmi->min_clock);
	if (ret < 0) {
		dev_err(&pdev->dev, "fail to get min clock\n");
		goto err;
	}

	ret = of_property_read_u32(np, "max_clock", &hdmi->max_clock);
	if (ret < 0) {
		dev_err(&pdev->dev, "fail to get max clock\n");
		goto err;
	}

	return 0;

err:
	return -ENXIO;
}

static irqreturn_t hdmi_flt_n_5v_irq_thread(int irq, void *arg)
{
	struct mtk_hdmi *hdmi = arg;

	dev_err(hdmi->dev, "detected 5v pin error status\n");
	return IRQ_HANDLED;
}

static irqreturn_t hdmi_htplg_isr_thread(int irq, void *arg)
{
	struct mtk_hdmi *hdmi = arg;
	bool hpd;

	mtk_hdmi_htplg_irq_clr(hdmi);
	hpd = mtk_hdmi_hpd_high(hdmi);

	if (hdmi->hpd != hpd) {
		dev_err(hdmi->dev, "hotplug event!,cur hpd = %d, hpd = %d\n",
			hdmi->hpd, hpd);
		hdmi->hpd = hpd;
		if (hdmi->bridge.encoder && hdmi->bridge.encoder->dev)
			drm_helper_hpd_irq_event(hdmi->bridge.encoder->dev);
	}
	return IRQ_HANDLED;
}

static int mtk_drm_hdmi_probe(struct platform_device *pdev)
{
	struct mtk_hdmi *hdmi;
	struct device *dev = &pdev->dev;
	int ret;
	struct device_node *ep, *bridge_node;
	struct mtk_hdmi_audio_data audio_data;
	struct platform_device_info audio_pdev_info;

	hdmi = devm_kzalloc(dev, sizeof(*hdmi), GFP_KERNEL);
	if (!hdmi)
		return -ENOMEM;

	hdmi->dev = dev;

	ret = mtk_hdmi_dt_parse_pdata(hdmi, pdev);
	if (ret) {
		dev_err(dev, "mtk_hdmi_dt_parse_pdata failed!!\n");
		return ret;
	}

	ep = of_graph_get_next_endpoint(dev->of_node, NULL);
	if (ep) {
		ep = of_graph_get_next_endpoint(dev->of_node, ep);
		bridge_node = of_graph_get_remote_port_parent(ep);
		of_node_put(ep);
		if (bridge_node) {
			dev_info(dev, "Found external bridge node %s\n",
				 bridge_node->full_name);
			hdmi->bridge.next = of_drm_find_bridge(bridge_node);
			if (!hdmi->bridge.next) {
				dev_err(dev, "Waiting for external bridge\n");
				return -EPROBE_DEFER;
			}
		}
	}

	hdmi->flt_n_5v_irq = gpio_to_irq(hdmi->flt_n_5v_gpio);
	if (hdmi->flt_n_5v_irq < 0) {
		dev_err(dev, "hdmi->flt_n_5v_irq = %d\n",
			hdmi->flt_n_5v_irq);
		return hdmi->flt_n_5v_irq;
	}

	ret = devm_request_threaded_irq(dev, hdmi->flt_n_5v_irq,
					NULL, hdmi_flt_n_5v_irq_thread,
					IRQF_TRIGGER_RISING |
					IRQF_TRIGGER_FALLING | IRQF_ONESHOT,
					"hdmi flt_n_5v", hdmi);
	if (ret) {
		dev_err(dev, "Failed to register hdmi flt_n_5v interrupt\n");
		return ret;
	}

	ret = devm_request_threaded_irq(dev, hdmi->irq,
					NULL, hdmi_htplg_isr_thread,
					IRQF_SHARED | IRQF_TRIGGER_LOW |
					IRQF_ONESHOT,
					"hdmi hpd", hdmi);
	if (ret) {
		dev_err(dev, "Failed to register hdmi hpd interrupt\n");
		return ret;
	}

	hdmi->phy = devm_phy_get(dev, "hdmi");
	if (IS_ERR(hdmi->phy)) {
		ret = PTR_ERR(hdmi->phy);
		dev_err(dev, "Failed to get HDMI PHY: %d\n", ret);
		return ret;
	}

	platform_set_drvdata(pdev, hdmi);

	ret = mtk_drm_hdmi_debugfs_init(hdmi);
	if (ret) {
		dev_err(dev, "Failed to initialize hdmi debugfs\n");
		return ret;
	}

	ret = mtk_hdmi_output_init(hdmi);
	if (ret) {
		dev_err(dev, "Failed to initialize hdmi output\n");
		return ret;
	}

	memset(&audio_data, 0, sizeof(audio_data));
	audio_data.irq = hdmi->irq;
	audio_data.mtk_hdmi = hdmi;
	audio_data.enable = mtk_hdmi_audio_enable;
	audio_data.disable = mtk_hdmi_audio_disable;
	audio_data.set_audio_param = mtk_hdmi_audio_set_param;
	audio_data.hpd_detect = mtk_hdmi_hpd_high;
	audio_data.detect_dvi_monitor = mtk_hdmi_detect_dvi_monitor;

	memset(&audio_pdev_info, 0, sizeof(audio_pdev_info));
	audio_pdev_info.parent = dev;
	audio_pdev_info.id = PLATFORM_DEVID_NONE;
	audio_pdev_info.name = "mtk-hdmi-codec";
	audio_pdev_info.dma_mask = DMA_BIT_MASK(32);
	audio_pdev_info.data = &audio_data;
	audio_pdev_info.size_data = sizeof(audio_data);
	hdmi->audio_pdev = platform_device_register_full(&audio_pdev_info);
	if (IS_ERR(hdmi->audio_pdev))
		dev_err(dev, "Failed to register audio device: %ld\n", PTR_ERR(hdmi->audio_pdev));

	hdmi->bridge.funcs = &mtk_hdmi_bridge_funcs;
	hdmi->bridge.of_node = pdev->dev.of_node;
	ret = drm_bridge_add(&hdmi->bridge);
	if (ret) {
		dev_err(dev, "failed to add bridge, ret = %d\n", ret);
		goto err_debugfs_exit;
	}

	ret = mtk_hdmi_clk_all_enable(hdmi);
	if (ret) {
		dev_err(dev, "enable all clk failed!\n");
		goto err_bridge_remove;
	}

	dev_info(dev, "mediatek hdmi probe success\n");
	return 0;

err_bridge_remove:
	drm_bridge_remove(&hdmi->bridge);
err_debugfs_exit:
	mtk_drm_hdmi_debugfs_exit(hdmi);
	return ret;
}

static int mtk_drm_hdmi_remove(struct platform_device *pdev)
{
	struct mtk_hdmi *hdmi = platform_get_drvdata(pdev);

	drm_bridge_remove(&hdmi->bridge);
	platform_device_unregister(hdmi->audio_pdev);
	platform_set_drvdata(pdev, NULL);
	mtk_drm_hdmi_debugfs_exit(hdmi);
	mtk_hdmi_clk_all_disable(hdmi);
	return 0;
}

#ifdef CONFIG_PM_SLEEP
static int mtk_hdmi_suspend(struct device *dev)
{
	struct mtk_hdmi *hdmi = dev_get_drvdata(dev);

	mtk_hdmi_power_off(hdmi);
	mtk_hdmi_clk_all_disable(hdmi);
	dev_info(dev, "hdmi suspend success!\n");
	return 0;
}

static int mtk_hdmi_resume(struct device *dev)
{
	struct mtk_hdmi *hdmi = dev_get_drvdata(dev);
	int ret = 0;

	ret = mtk_hdmi_clk_all_enable(hdmi);
	if (ret) {
		dev_err(dev, "hdmi resume failed!\n");
		return ret;
	}

	mtk_hdmi_power_on(hdmi);
	mtk_hdmi_output_set_display_mode(hdmi, &hdmi->mode);
	hdmi->mode_changed = false;
	dev_info(dev, "hdmi resume success!\n");
	return 0;
}
#endif
static SIMPLE_DEV_PM_OPS(mtk_hdmi_pm_ops,
			 mtk_hdmi_suspend, mtk_hdmi_resume);

static const struct of_device_id mtk_drm_hdmi_of_ids[] = {
	{ .compatible = "mediatek,mt8173-hdmi", },
	{}
};

struct platform_driver mtk_hdmi_driver = {
	.probe = mtk_drm_hdmi_probe,
	.remove = mtk_drm_hdmi_remove,
	.driver = {
		.name = "mediatek-drm-hdmi",
		.of_match_table = mtk_drm_hdmi_of_ids,
		.pm = &mtk_hdmi_pm_ops,
	},
};

static int __init mtk_hdmitx_init(void)
{
	int ret;

	ret = platform_driver_register(&mtk_hdmi_phy_driver);
	if (ret < 0) {
		pr_err("register hdmiddc platform driver failed!");
		goto err;
	}

	ret = platform_driver_register(&mtk_hdmi_ddc_driver);
	if (ret < 0) {
		pr_err("register hdmiddc platform driver failed!");
		goto phy_err;
	}

	ret = platform_driver_register(&mtk_hdmi_driver);
	if (ret < 0) {
		pr_err("register hdmitx platform driver failed!");
		goto ddc_err;
	}

	return 0;

ddc_err:
	platform_driver_unregister(&mtk_hdmi_ddc_driver);
phy_err:
	platform_driver_unregister(&mtk_hdmi_phy_driver);
err:
	return ret;
}

static void __exit mtk_hdmitx_exit(void)
{
	platform_driver_unregister(&mtk_hdmi_driver);
	platform_driver_unregister(&mtk_hdmi_ddc_driver);
	platform_driver_unregister(&mtk_hdmi_phy_driver);
}

module_init(mtk_hdmitx_init);
module_exit(mtk_hdmitx_exit);

MODULE_AUTHOR("Jie Qiu <jie.qiu@mediatek.com>");
MODULE_DESCRIPTION("MediaTek HDMI Driver");
MODULE_LICENSE("GPL v2");
