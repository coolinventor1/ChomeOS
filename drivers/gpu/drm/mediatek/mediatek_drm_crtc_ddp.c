/*
 * Copyright (c) 2015 MediaTek Inc.
 * Authors:
 *	YT Shen <yt.shen@mediatek.com>
 *	CK Hu <ck.hu@mediatek.com>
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
#include <linux/clk.h>
#include <linux/component.h>
#include <linux/of_device.h>
#include <linux/platform_device.h>
#include <linux/pm_runtime.h>

#include "mediatek_drm_drv.h"
#include "mediatek_drm_crtc.h"
#include "mediatek_drm_gem.h"
#include "mediatek_drm_ddp.h"
#include "mediatek_drm_ddp_comp.h"
#include "mediatek_drm_plane.h"


struct crtc_ddp_context {
	struct device			*dev;
	struct drm_device		*drm_dev;
	struct mtk_drm_crtc		*crtc;
	struct mtk_drm_plane		planes[OVL_LAYER_NR];
	int				pipe;

	struct device			*ddp_dev;
	u32				ddp_comp_nr;
	struct clk			**ddp_comp_clk;
	void __iomem			**ddp_comp_regs;
	const struct mtk_ddp_comp_funcs	**ddp_comp;

	bool				pending_config;
	unsigned int			pending_width;
	unsigned int			pending_height;

	bool				pending_ovl_config;
	bool				pending_ovl_enable;
	unsigned int			pending_ovl_addr;
	unsigned int			pending_ovl_width;
	unsigned int			pending_ovl_height;
	unsigned int			pending_ovl_pitch;
	unsigned int			pending_ovl_format;

	bool				pending_ovl_cursor_config;
	bool				pending_ovl_cursor_enable;
	unsigned int			pending_ovl_cursor_addr;
	int				pending_ovl_cursor_x;
	int				pending_ovl_cursor_y;
};


static int crtc_ddp_ctx_initialize(struct crtc_ddp_context *ctx,
				   struct drm_device *drm_dev)
{
	struct mtk_drm_private *priv = drm_dev->dev_private;

	ctx->drm_dev = drm_dev;
	ctx->pipe = priv->pipe++;

	return 0;
}

static void crtc_ddp_ctx_remove(struct crtc_ddp_context *ctx)
{
}

static void crtc_ddp_power_on(struct crtc_ddp_context *ctx)
{
	int ret;
	int i;

	DRM_INFO("crtc_ddp_power_on\n");
	for (i = 0; i < ctx->ddp_comp_nr; i++) {
		if (ctx->ddp_comp_clk[i])
			ret = clk_enable(ctx->ddp_comp_clk[i]);

		if (ret)
			DRM_ERROR("clk_enable(ctx->ddp_comp_clk[%d])\n", i);
	}
}

static void crtc_ddp_power_off(struct crtc_ddp_context *ctx)
{
	int i;

	DRM_INFO("crtc_ddp_power_off\n");
	for (i = 0; i < ctx->ddp_comp_nr; i++)
		if (ctx->ddp_comp_clk[i])
			clk_disable(ctx->ddp_comp_clk[i]);
}

static void crtc_ddp_hw_init(struct mtk_drm_crtc *crtc)
{
	struct crtc_ddp_context *ctx = crtc->ctx;
	unsigned int width, height;
	int i;

	if (ctx->crtc->base.state) {
		width = ctx->crtc->base.state->adjusted_mode.hdisplay;
		height = ctx->crtc->base.state->adjusted_mode.vdisplay;
	} else {
		width = 1920;
		height = 1080;
	}

	DRM_INFO("crtc_ddp_hw_init\n");
	mtk_ddp_clock_on(ctx->ddp_dev);
	crtc_ddp_power_on(ctx);

	DRM_INFO("mediatek_ddp_ddp_path_setup\n");
	for (i = 0; i < (ctx->ddp_comp_nr-1); i++) {
		mtk_ddp_add_comp_to_path(ctx->ddp_dev, ctx->pipe,
					 ctx->ddp_comp[i]->comp_type,
					 ctx->ddp_comp[i+1]->comp_type);
	}

	DRM_INFO("ddp_disp_path_power_on %dx%d\n", width, height);
	for (i = 0; i < ctx->ddp_comp_nr; i++) {
		if (ctx->ddp_comp[i]->comp_config)
			ctx->ddp_comp[i]->comp_config(ctx->ddp_comp_regs[i],
						      width, height);

		if (ctx->ddp_comp[i]->comp_power_on)
			ctx->ddp_comp[i]->comp_power_on(ctx->ddp_comp_regs[i]);
	}
}

static void crtc_ddp_hw_fini(struct mtk_drm_crtc *crtc)
{
	struct crtc_ddp_context *ctx = crtc->ctx;

	DRM_INFO("crtc_ddp_hw_fini\n");
	crtc_ddp_power_off(ctx);
	mtk_ddp_clock_off(ctx->ddp_dev);
}

static void crtc_ddp_dpms(struct mtk_drm_crtc *crtc, int mode)
{
	switch (mode) {
	case DRM_MODE_DPMS_ON:
		crtc_ddp_hw_init(crtc);
		break;
	case DRM_MODE_DPMS_STANDBY:
	case DRM_MODE_DPMS_SUSPEND:
	case DRM_MODE_DPMS_OFF:
		crtc_ddp_hw_fini(crtc);
		break;
	default:
		DRM_DEBUG_KMS("unspecified mode %d\n", mode);
		break;
	}
}

static int crtc_ddp_enable_vblank(struct mtk_drm_crtc *crtc)
{
	struct crtc_ddp_context *ctx = crtc->ctx;

	if (ctx->ddp_comp[0]->comp_enable_vblank)
		ctx->ddp_comp[0]->comp_enable_vblank(ctx->ddp_comp_regs[0]);

	return 0;
}

static void crtc_ddp_disable_vblank(struct mtk_drm_crtc *crtc)
{
	struct crtc_ddp_context *ctx = crtc->ctx;

	if (ctx->ddp_comp[0]->comp_disable_vblank)
		ctx->ddp_comp[0]->comp_disable_vblank(ctx->ddp_comp_regs[0]);
}

static void crtc_ddp_commit(struct mtk_drm_crtc *crtc)
{
	struct crtc_ddp_context *ctx = crtc->ctx;

	ctx->pending_ovl_config = true;
}

static void crtc_ddp_config(struct mtk_drm_crtc *crtc,
			    unsigned int width, unsigned int height)
{
	struct crtc_ddp_context *ctx = crtc->ctx;

	ctx->pending_width = width;
	ctx->pending_height = height;
	ctx->pending_config = true;
}

static void crtc_ddp_plane_config(struct mtk_drm_crtc *crtc,
				  bool enable, dma_addr_t addr)
{
	struct crtc_ddp_context *ctx = crtc->ctx;
	unsigned int pitch = 0;
	unsigned int width = 0;
	unsigned int height = 0;

	if (crtc->base.primary && crtc->base.primary->fb) {
		width = crtc->base.primary->fb->width;
		height = crtc->base.primary->fb->height;

		if (crtc->base.primary->fb->pitches[0])
			pitch = crtc->base.primary->fb->pitches[0];

		if (width == 0 || height == 0)
			enable = false;

		if (width > ctx->pending_width || height > ctx->pending_height)
			enable = false;
	} else {
		enable = false;
	}

	ctx->pending_ovl_enable = enable;
	ctx->pending_ovl_addr = addr;
	ctx->pending_ovl_width = width;
	ctx->pending_ovl_height = height;
	ctx->pending_ovl_pitch = pitch;
	if (crtc->base.primary && crtc->base.primary->fb)
		ctx->pending_ovl_format = crtc->base.primary->fb->pixel_format;
}

static void crtc_ddp_ovl_layer_config_cursor(struct mtk_drm_crtc *crtc,
					     bool enable, dma_addr_t addr)
{
	struct crtc_ddp_context *ctx = crtc->ctx;

	ctx->pending_ovl_cursor_enable = enable;
	ctx->pending_ovl_cursor_addr = addr;
	ctx->pending_ovl_cursor_x = crtc->cursor_x;
	ctx->pending_ovl_cursor_y = crtc->cursor_y;
	ctx->pending_ovl_cursor_config = true;
}

static const struct mediatek_drm_crtc_ops crtc_ddp_crtc_ops = {
	.dpms = crtc_ddp_dpms,
	.hw_init = crtc_ddp_hw_init,
	.hw_fini = crtc_ddp_hw_fini,
	.enable_vblank = crtc_ddp_enable_vblank,
	.disable_vblank = crtc_ddp_disable_vblank,
	.crtc_config = crtc_ddp_config,
	.plane_config = crtc_ddp_plane_config,
	.ovl_layer_config_cursor = crtc_ddp_ovl_layer_config_cursor,
	.crtc_commit = crtc_ddp_commit,
};

static void crtc_ddp_irq(struct crtc_ddp_context *ctx)
{
	struct drm_device *dev = ctx->drm_dev;
	struct mtk_drm_crtc *mtk_crtc = ctx->crtc;
	unsigned long flags;

	if (ctx->pending_config) {
		ctx->pending_config = false;

		ctx->ddp_comp[0]->comp_layer_off(ctx->ddp_comp_regs[0]);
		ctx->ddp_comp[0]->comp_config(ctx->ddp_comp_regs[0],
					      ctx->pending_width,
					      ctx->pending_height);
	}

	if (ctx->pending_ovl_config) {
		ctx->pending_ovl_config = false;

		if (!ctx->pending_ovl_enable)
			ctx->ddp_comp[0]->comp_layer_off(ctx->ddp_comp_regs[0]);

		ctx->ddp_comp[0]->comp_layer_config(ctx->ddp_comp_regs[0],
						    ctx->pending_ovl_addr,
						    ctx->pending_ovl_width,
						    ctx->pending_ovl_height,
						    ctx->pending_ovl_pitch,
						    ctx->pending_ovl_format);

		if (ctx->pending_ovl_enable)
			ctx->ddp_comp[0]->comp_layer_on(ctx->ddp_comp_regs[0]);
	}

	if (ctx->pending_ovl_cursor_config) {
		ctx->pending_ovl_cursor_config = false;

		ctx->ddp_comp[0]->comp_layer_config_cursor(
				ctx->ddp_comp_regs[0],
				ctx->pending_ovl_cursor_enable,
				ctx->pending_ovl_cursor_addr,
				ctx->pending_ovl_cursor_x,
				ctx->pending_ovl_cursor_y,
				ctx->pending_ovl_width,
				ctx->pending_ovl_height);
	}

	drm_handle_vblank(ctx->drm_dev, ctx->pipe);
	spin_lock_irqsave(&dev->event_lock, flags);
	if (mtk_crtc->pending_needs_vblank) {
		mtk_plane_finish_page_flip(mtk_crtc);
		mtk_crtc->pending_needs_vblank = false;
	}
	spin_unlock_irqrestore(&dev->event_lock, flags);
}

irqreturn_t crtc_ddp_irq_handler(int irq, void *dev_id)
{
	struct crtc_ddp_context *ctx = dev_id;

	if (ctx->ddp_comp[0]->comp_clear_vblank)
		ctx->ddp_comp[0]->comp_clear_vblank(ctx->ddp_comp_regs[0]);

	if (ctx->pipe >= 0 && ctx->drm_dev)
		crtc_ddp_irq(ctx);

	return IRQ_HANDLED;
}

static int crtc_ddp_bind(struct device *dev, struct device *master, void *data)
{
	struct crtc_ddp_context *ctx = dev_get_drvdata(dev);
	struct drm_device *drm_dev = data;
	enum drm_plane_type type;
	unsigned int zpos;
	int ret;

	ret = crtc_ddp_ctx_initialize(ctx, drm_dev);
	if (ret) {
		DRM_ERROR("crtc_ddp_ctx_initialize failed.\n");
		return ret;
	}

	for (zpos = 0; zpos < OVL_LAYER_NR; zpos++) {
		type = (zpos == 0) ? DRM_PLANE_TYPE_PRIMARY :
						DRM_PLANE_TYPE_OVERLAY;
		ret = mtk_plane_init(drm_dev, &ctx->planes[zpos],
				1 << ctx->pipe, type, zpos, OVL_LAYER_NR);
		if (ret)
			return ret;
	}

	ctx->crtc = mtk_drm_crtc_create(drm_dev, &ctx->planes[0].base,
			ctx->pipe, &crtc_ddp_crtc_ops, ctx);

	if (IS_ERR(ctx->crtc)) {
		crtc_ddp_ctx_remove(ctx);
		return PTR_ERR(ctx->crtc);
	}

	crtc_ddp_hw_init(ctx->crtc);
	ctx->ddp_comp[0]->comp_layer_off(ctx->ddp_comp_regs[0]);

	return 0;
}

static void crtc_ddp_unbind(struct device *dev, struct device *master,
		void *data)
{
	struct crtc_ddp_context *ctx = dev_get_drvdata(dev);

	crtc_ddp_hw_fini(ctx->crtc);
}

static const struct component_ops crtc_ddp_component_ops = {
	.bind	= crtc_ddp_bind,
	.unbind = crtc_ddp_unbind,
};

static int crtc_ddp_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct crtc_ddp_context *ctx;
	struct device_node *node;
	struct platform_device *ddp_pdev;
	struct resource *res;
	int irq;
	int ret;
	int i;
	const char *comp_name;

	if (!dev->of_node)
		return -ENODEV;

	ctx = devm_kzalloc(dev, sizeof(*ctx), GFP_KERNEL);
	if (!ctx)
		return -ENOMEM;

	node = of_parse_phandle(dev->of_node, "ddp", 0);
	if (!node) {
		dev_err(dev, "Get ddp node fail.\n");
		ret = -EINVAL;
		goto err;
	}

	ddp_pdev = of_find_device_by_node(node);
	if (!ddp_pdev) {
		dev_err(dev, "Find ddp device fail.\n");
		ret = -EINVAL;
		goto err;
	}
	ctx->ddp_dev = &ddp_pdev->dev;

	ret = of_property_read_u32(dev->of_node,
			"ddp-comp-nr", &ctx->ddp_comp_nr);
	if (ret) {
		dev_err(dev, "Get ddp-comp-nr fail.\n");
		ret = -EINVAL;
		goto err;
	}

	ctx->ddp_comp_clk = devm_kmalloc_array(dev, ctx->ddp_comp_nr,
			sizeof(struct clk *), GFP_KERNEL);
	ctx->ddp_comp_regs = devm_kmalloc_array(dev, ctx->ddp_comp_nr,
			sizeof(void __iomem *), GFP_KERNEL);
	ctx->ddp_comp =	devm_kmalloc_array(dev, ctx->ddp_comp_nr,
			sizeof(struct mtk_ddp_comp_funcs *), GFP_KERNEL);

	for (i = 0; i < ctx->ddp_comp_nr; i++) {
		ctx->ddp_comp_clk[i] = of_clk_get(dev->of_node, i);
		if (IS_ERR(ctx->ddp_comp_clk[i])) {
			ctx->ddp_comp_clk[i] = NULL;
		} else {
			ret = clk_prepare(ctx->ddp_comp_clk[i]);
			if (ret) {
				dev_err(dev, "clk_prepare comp[%d]\n", i);
				ret = -EINVAL;
				goto unprepare;
			}
		}

		res = platform_get_resource(pdev, IORESOURCE_MEM, i);
		if (res)
			ctx->ddp_comp_regs[i] =	devm_ioremap_resource(dev, res);

		ret = of_property_read_string_index(dev->of_node,
				"ddp-comp-names", i, &comp_name);
		if (ret) {
			dev_err(dev, "Get ddp-comp-names fail.\n");
			ret = -EINVAL;
			goto unprepare;
		}

		ctx->ddp_comp[i] = mtk_ddp_get_comp(comp_name);
		if (!ctx->ddp_comp[i]) {
			dev_err(dev, "Get component %s fail\n", comp_name);
			ret = -EINVAL;
			goto unprepare;
		}
	}

	irq = platform_get_irq(pdev, 0);
	ret = devm_request_irq(dev, irq, crtc_ddp_irq_handler,
			IRQF_TRIGGER_NONE, dev_name(dev), ctx);
	if (ret < 0) {
		dev_err(dev, "devm_request_irq %d fail %d\n", irq, ret);
		ret = -ENXIO;
		goto unprepare;
	}

	platform_set_drvdata(pdev, ctx);

	ret = component_add(&pdev->dev, &crtc_ddp_component_ops);
	if (ret) {
		dev_err(dev, "component_add fail\n");
		goto unprepare;
	}

	return 0;

unprepare:
	for (i = 0; i < ctx->ddp_comp_nr; i++)
		clk_prepare(ctx->ddp_comp_clk[i]);
err:
	if (node)
		of_node_put(node);

	return ret;
}

static int crtc_ddp_remove(struct platform_device *pdev)
{
	struct crtc_ddp_context *ctx = platform_get_drvdata(pdev);
	int idx;

	component_del(&pdev->dev, &crtc_ddp_component_ops);

	for (idx = 0; idx < ctx->ddp_comp_nr; idx++)
		if (ctx->ddp_comp_clk[idx])
			clk_unprepare(ctx->ddp_comp_clk[idx]);

	return 0;
}

static const struct of_device_id crtc_ddp_driver_dt_match[] = {
	{ .compatible = "mediatek,mt8173-crtc-ddp" },
	{},
};
MODULE_DEVICE_TABLE(of, crtc_ddp_driver_dt_match);

struct platform_driver mtk_crtc_ddp_driver = {
	.probe		= crtc_ddp_probe,
	.remove		= crtc_ddp_remove,
	.driver		= {
		.name	= "mediatek-crtc-ddp",
		.owner	= THIS_MODULE,
		.of_match_table = crtc_ddp_driver_dt_match,
	},
};

module_platform_driver(mtk_crtc_ddp_driver);