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
#ifndef _MTK_HDMI_CTRL_H
#define _MTK_HDMI_CTRL_H

#include <linux/types.h>
#include <linux/bug.h>
#include <linux/kernel.h>
#include <linux/hdmi.h>
#include <linux/clk.h>
#include <drm/drm_crtc.h>
#include <linux/regmap.h>
#include "mtk_hdmi_display_core.h"
#include <drm/mediatek/mtk_hdmi_audio.h>

enum mtk_hdmi_clk_id {
	MTK_HDMI_CLK_CEC,
	MTK_HDMI_CLK_TVDPLL,
	MTK_HDMI_CLK_DPI_SEL,
	MTK_HDMI_CLK_DPI_DIV2,
	MTK_HDMI_CLK_DPI_DIV4,
	MTK_HDMI_CLK_DPI_DIV8,
	MTK_HDMI_CLK_HDMI_SEL,
	MTK_HDMI_CLK_HDMI_DIV1,
	MTK_HDMI_CLK_HDMI_DIV2,
	MTK_HDMI_CLK_HDMI_DIV3,
	MTK_HDMI_CLK_HDMI_PIXEL,
	MTK_HDMI_CLK_HDMI_PLL,
	MTK_HDMI_CLK_DPI_PIXEL,
	MTK_HDMI_CLK_DPI_ENGING,
	MTK_HDMI_CLK_AUD_BCLK,
	MTK_HDMI_CLK_AUD_SPDIF,
	MTK_HDMI_CLK_COUNT
};

struct mtk_hdmi {
	struct drm_device *drm_dev;
	struct drm_encoder encoder;
	struct drm_connector conn;
	struct i2c_adapter *ddc_adpt;
	struct task_struct *kthread;
	struct clk *clk[MTK_HDMI_CLK_COUNT];
	#if defined(CONFIG_DEBUG_FS)
	struct dentry *debugfs;
	#endif
	struct mtk_hdmi_audio_data audio_data;
	struct platform_device_info audio_pdev_info;
	struct platform_device *audio_pdev;
	struct mtk_hdmi_display_node *display_node;
	bool dvi_mode;
	int flt_n_5v_gpio;
	int flt_n_5v_irq;
	bool hpd;
	int irq;
	u32 min_clock;
	u32 max_clock;
	u32 max_hdisplay;
	u32 max_vdisplay;
	u32 ibias;
	u32 ibias_up;
	void __iomem *sys_regs;
	void __iomem *grl_regs;
	void __iomem *pll_regs;
	void __iomem *cec_regs;
	bool init;
	enum HDMI_DISPLAY_COLOR_DEPTH depth;
	enum hdmi_colorspace csp;
	bool audio_enable;
	bool output;
	struct hdmi_audio_param aud_param;
	struct mutex hdmi_mutex;/*to do */
};

static inline int mtk_hdmi_clk_sel_div(struct mtk_hdmi *hdmi,
				       enum mtk_hdmi_clk_id id,
				       enum mtk_hdmi_clk_id parent_id)
{
	int ret;

	ret = clk_set_parent(hdmi->clk[id], hdmi->clk[parent_id]);
	if (ret)
		mtk_hdmi_err("enable clk %d failed!\n", id);

	return ret;
}

static inline int mtk_hdmi_clk_set_rate(struct mtk_hdmi *hdmi,
					enum mtk_hdmi_clk_id id,
					unsigned long rate)
{
	int ret;

	ret = clk_set_rate(hdmi->clk[id], rate);
	if (ret)
		mtk_hdmi_err("enable clk %d failed!\n", id);

	return ret;
}

static inline void mtk_hdmi_clk_disable(struct mtk_hdmi *hdmi,
					enum mtk_hdmi_clk_id id)
{
	clk_disable_unprepare(hdmi->clk[id]);
}

static inline int mtk_hdmi_clk_enable(struct mtk_hdmi *hdmi,
				      enum mtk_hdmi_clk_id id)
{
	int ret;

	ret = clk_prepare_enable(hdmi->clk[id]);
	if (ret)
		mtk_hdmi_err("enable clk %d failed!\n", id);

	return ret;
}

#define hdmi_ctx_from_encoder(e)	\
	container_of(e, struct mtk_hdmi, encoder)
#define hdmi_ctx_from_conn(e)	\
	container_of(e, struct mtk_hdmi, conn)
int mtk_hdmi_output_init(void *private_data);
int mtk_hdmi_hpd_high(struct mtk_hdmi *hdmi_context);
void mtk_hdmi_htplg_irq_clr(struct mtk_hdmi *hdmi_context);
int mtk_hdmi_signal_output(struct mtk_hdmi *hdmi_context, bool enable);
int mtk_hdmi_output_set_display_mode(struct drm_display_mode *display_mode,
				     void *private_data);
void mtk_hdmi_power_on(struct mtk_hdmi *hdmi_context);
void mtk_hdmi_power_off(struct mtk_hdmi *hdmi_context);
void mtk_hdmi_audio_enable(struct mtk_hdmi *hctx);
void mtk_hdmi_audio_disable(struct mtk_hdmi *hctx);
int mtk_hdmi_audio_set_param(struct mtk_hdmi *hctx,
			     struct hdmi_audio_param *param);
int mtk_hdmi_detect_dvi_monitor(struct mtk_hdmi *hctx);
#if defined(CONFIG_DEBUG_FS)
int mtk_drm_hdmi_debugfs_init(struct mtk_hdmi *hdmi_context);
void mtk_drm_hdmi_debugfs_exit(struct mtk_hdmi *hdmi_context);
#else
int mtk_drm_hdmi_debugfs_init(struct mtk_hdmi *hdmi_context)
{
	return 0;
}

void mtk_drm_hdmi_debugfs_exit(struct mtk_hdmi *hdmi_context)
{
}
#endif
#endif /* _MTK_HDMI_CTRL_H */
