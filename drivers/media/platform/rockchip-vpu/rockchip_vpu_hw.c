/*
 * Rockchip VPU codec driver
 *
 * Copyright (C) 2014 Google, Inc.
 *	Tomasz Figa <tfiga@chromium.org>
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

#include "rockchip_vpu_common.h"

#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/interrupt.h>
#include <linux/pm.h>
#include <linux/pm_runtime.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/sched.h>
#include <linux/slab.h>
#include <linux/of.h>
#include <linux/of_platform.h>

/*
 * Hardware control routines.
 */

void rockchip_vpu_power_on(struct rockchip_vpu_dev *vpu)
{
	vpu_debug_enter();

	/* TODO: Clock gating. */

	pm_runtime_get_sync(vpu->dev);

	vpu_debug_leave();
}

static void rockchip_vpu_power_off(struct rockchip_vpu_dev *vpu)
{
	vpu_debug_enter();

	pm_runtime_mark_last_busy(vpu->dev);
	pm_runtime_put_autosuspend(vpu->dev);

	/* TODO: Clock gating. */

	vpu_debug_leave();
}

/*
 * Interrupt handlers.
 */

void rockchip_vpu_irq_done(struct rockchip_vpu_dev *vpu)
{
	struct rockchip_vpu_ctx *ctx = vpu->current_ctx;

	rockchip_vpu_power_off(vpu);
	cancel_delayed_work(&vpu->watchdog_work);

	ctx->hw.codec_ops->done(ctx, VB2_BUF_STATE_DONE);
}

static void rockchip_vpu_watchdog(struct work_struct *work)
{
	struct rockchip_vpu_dev *vpu = container_of(to_delayed_work(work),
					struct rockchip_vpu_dev, watchdog_work);
	struct rockchip_vpu_ctx *ctx = vpu->current_ctx;
	unsigned long flags;

	spin_lock_irqsave(&vpu->irqlock, flags);

	ctx->hw.codec_ops->reset(ctx);

	spin_unlock_irqrestore(&vpu->irqlock, flags);

	vpu_err("frame processing timed out!\n");

	rockchip_vpu_power_off(vpu);
	ctx->hw.codec_ops->done(ctx, VB2_BUF_STATE_ERROR);
}

/*
 * Initialization/clean-up.
 */

int rockchip_vpu_of_init(struct rockchip_vpu_dev *vpu)
{
	struct resource *res;
	int irq_enc, irq_dec;
	int ret = 0;

	vpu->aclk = devm_clk_get(vpu->dev, "aclk_vcodec");
	if (IS_ERR(vpu->aclk)) {
		dev_err(vpu->dev, "failed to get aclk\n");
		return PTR_ERR(vpu->aclk);
	}

	vpu->hclk = devm_clk_get(vpu->dev, "hclk_vcodec");
	if (IS_ERR(vpu->hclk)) {
		dev_err(vpu->dev, "failed to get hclk\n");
		return PTR_ERR(vpu->hclk);
	}

	res = platform_get_resource(vpu->pdev, IORESOURCE_MEM, 0);
	vpu->base = devm_ioremap_resource(vpu->dev, res);
	if (IS_ERR(vpu->base))
		return PTR_ERR(vpu->base);

	vpu->enc_base = vpu->base + vpu->variant->enc_offset;
	vpu->dec_base = vpu->base + vpu->variant->dec_offset;

	ret = dma_set_coherent_mask(vpu->dev, DMA_BIT_MASK(32));
	if (ret) {
		dev_err(vpu->dev, "could not set DMA coherent mask\n");
		return ret;
	}

	irq_enc = platform_get_irq_byname(vpu->pdev, "vepu");
	if (irq_enc <= 0) {
		dev_err(vpu->dev, "could not get vepu IRQ\n");
		return -ENXIO;
	}

	ret = devm_request_threaded_irq(vpu->dev, irq_enc, NULL, rk3288_vepu_irq,
					IRQF_ONESHOT, dev_name(vpu->dev), vpu);
	if (ret) {
		dev_err(vpu->dev, "could not request vepu IRQ\n");
		return ret;
	}

	irq_dec = platform_get_irq_byname(vpu->pdev, "vdpu");
	if (irq_dec <= 0) {
		dev_err(vpu->dev, "could not get vdpu IRQ\n");
		return -ENXIO;
	}

	ret = devm_request_threaded_irq(vpu->dev, irq_dec, NULL, rk3288_vdpu_irq,
					IRQF_ONESHOT, dev_name(vpu->dev), vpu);
	if (ret) {
		dev_err(vpu->dev, "could not request vdpu IRQ\n");
		return ret;
	}

	return 0;
}

int rockchip_vdec_of_init(struct rockchip_vpu_dev *vpu)
{
	struct resource *res;
	int irq_dec;
	int ret = 0;

	vpu->aclk = devm_clk_get(vpu->dev, "aclk_vdu");
	if (IS_ERR(vpu->aclk)) {
		dev_err(vpu->dev, "failed to get aclk\n");
		return PTR_ERR(vpu->aclk);
	}

	vpu->hclk = devm_clk_get(vpu->dev, "hclk_vdu");
	if (IS_ERR(vpu->hclk)) {
		dev_err(vpu->dev, "failed to get hclk\n");
		return PTR_ERR(vpu->hclk);
	}

	vpu->sclk_cabac = devm_clk_get(vpu->dev, "sclk_cabac");
	if (IS_ERR(vpu->sclk_cabac)) {
		dev_err(vpu->dev, "failed to get sclk_cabac\n");
		return PTR_ERR(vpu->sclk_cabac);
	}

	vpu->sclk_core = devm_clk_get(vpu->dev, "sclk_core");
	if (IS_ERR(vpu->sclk_core)) {
		dev_err(vpu->dev, "failed to get sclk_core\n");
		return PTR_ERR(vpu->sclk_core);
	}

	res = platform_get_resource(vpu->pdev, IORESOURCE_MEM, 0);
	vpu->base = devm_ioremap_resource(vpu->dev, res);
	if (IS_ERR(vpu->base))
		return PTR_ERR(vpu->base);

	vpu->dec_base = vpu->base + vpu->variant->dec_offset;

	ret = dma_set_coherent_mask(vpu->dev, DMA_BIT_MASK(32));
	if (ret) {
		dev_err(vpu->dev, "could not set DMA coherent mask\n");
		return ret;
	}

	irq_dec = platform_get_irq_byname(vpu->pdev, "vdpu");
	if (irq_dec <= 0) {
		dev_err(vpu->dev, "could not get vdpu IRQ\n");
		return -ENXIO;
	}

	ret = devm_request_threaded_irq(vpu->dev, irq_dec, NULL, rk3399_vdec_irq,
					IRQF_ONESHOT, dev_name(vpu->dev), vpu);
	if (ret) {
		dev_err(vpu->dev, "could not request vdpu IRQ\n");
		return ret;
	}

	return 0;
}

void rockchip_vpu_clk_enable(struct rockchip_vpu_dev *vpu, int enable)
{
	if (enable) {
		clk_prepare_enable(vpu->aclk);
		clk_prepare_enable(vpu->hclk);

		/*
		 * Bump ACLK to max. possible freq. (400 MHz) to improve performance.
		 *
		 * VP8 encoding 1280x720@1.2Mbps 200 MHz: 39 fps, 400: MHz 77 fps
		 */
		clk_set_rate(vpu->aclk, 400*1000*1000);
	} else  {
		clk_disable_unprepare(vpu->hclk);
		clk_disable_unprepare(vpu->aclk);
	}

}

void rockchip_vdec_clk_enable(struct rockchip_vpu_dev *vpu, int enable)
{
	if (enable) {
		clk_prepare_enable(vpu->aclk);
		clk_prepare_enable(vpu->hclk);
		clk_prepare_enable(vpu->sclk_cabac);
		clk_prepare_enable(vpu->sclk_core);

		clk_set_rate(vpu->aclk, 300*1000*1000);
	} else  {
		clk_disable_unprepare(vpu->sclk_core);
		clk_disable_unprepare(vpu->sclk_cabac);
		clk_disable_unprepare(vpu->hclk);
		clk_disable_unprepare(vpu->aclk);
	}

}

int rockchip_vpu_hw_probe(struct rockchip_vpu_dev *vpu)
{
	int ret;

	pr_info("probe device %s\n", dev_name(vpu->dev));

	INIT_DELAYED_WORK(&vpu->watchdog_work, rockchip_vpu_watchdog);

	ret = vpu->variant->of_init(vpu);
	if (ret) {
		dev_err(vpu->dev, "of init failed\n");
		return ret;
	}

	vpu->variant->clk_enable(vpu, 1);

	pm_runtime_set_autosuspend_delay(vpu->dev, 100);
	pm_runtime_use_autosuspend(vpu->dev);
	pm_runtime_enable(vpu->dev);

	return 0;
}

void rockchip_vpu_hw_remove(struct rockchip_vpu_dev *vpu)
{
	pm_runtime_disable(vpu->dev);

	vpu->variant->clk_enable(vpu, 0);
}

void rockchip_vpu_run(struct rockchip_vpu_ctx *ctx)
{
	ctx->hw.codec_ops->run(ctx);
}

int rockchip_vpu_init(struct rockchip_vpu_ctx *ctx)
{
	enum rockchip_vpu_codec_mode codec_mode;

	if (rockchip_vpu_ctx_is_encoder(ctx))
		codec_mode = ctx->vpu_dst_fmt->codec_mode; /* Encoder */
	else
		codec_mode = ctx->vpu_src_fmt->codec_mode; /* Decoder */

	ctx->hw.codec_ops = &ctx->dev->variant->mode_ops[codec_mode];

	if (!ctx->hw.codec_ops)
		return -1;

	return ctx->hw.codec_ops->init(ctx);
}

void rockchip_vpu_deinit(struct rockchip_vpu_ctx *ctx)
{
	ctx->hw.codec_ops->exit(ctx);
}
