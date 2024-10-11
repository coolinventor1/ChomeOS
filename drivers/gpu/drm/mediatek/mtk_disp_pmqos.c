// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2024 MediaTek Inc.
 */

#include <linux/module.h>
#include <linux/soc/mediatek/mtk-dpc.h>
#include "mtk_disp_pmqos.h"

/* add for mm qos */
#if IS_REACHABLE(CONFIG_MTK_DPC)
static struct device *dpc;
#endif
static unsigned long *g_freq_steps;
static int g_freq_level[MAX_CRTC] = {-1, -1, -1};
static int step_size = 1;

void mtk_disp_set_module_srt(struct icc_path *request, struct device *dev, unsigned int bandwidth)
{
#if IS_REACHABLE(CONFIG_INTERCONNECT_MTK_EXTENSION)
	mtk_icc_set_bw(request, MBps_to_icc(bandwidth), 0);
#endif
	dev_dbg(dev, "Set srt module bw: %d\n", bandwidth);
}

void mtk_disp_set_module_hrt(struct icc_path *request, struct device *dev, unsigned int bandwidth)
{
#if IS_REACHABLE(CONFIG_INTERCONNECT_MTK_EXTENSION)
	mtk_icc_set_bw(request, 0, MBps_to_icc(bandwidth));
#endif
	dev_dbg(dev, "Set peak module bw: %d\n", bandwidth);
}

void mtk_disp_set_channel_hrt_bw(struct mtk_crtc *mtk_crtc, unsigned int bw, int i)
{
#if IS_REACHABLE(CONFIG_MTK_DPC)
	struct drm_crtc *crtc = &mtk_crtc->base;
	struct mtk_drm_private *priv = crtc->dev->dev_private;
	unsigned int crtc_idx = drm_crtc_index(crtc);
	unsigned int total = 0;
	int j;

	if (!dpc)
		return;

	if (priv->req_hrt_channel_bw[crtc_idx][i] == bw)
		return;

	priv->req_hrt_channel_bw[crtc_idx][i] = bw;

	for (j = 0; j < MAX_CRTC; j++)
		total += priv->req_hrt_channel_bw[j][i];

	dpc_channel_bw_set_by_idx(dpc, DPC_SUBSYS_DISP, CHANNEL_HRT_READ, i, total);

	dev_dbg(crtc->dev->dev, "%s, CRTC%d chan[%d] bw=%u, total=%u\n",
		__func__, crtc_idx, i, bw, total);
#endif
}

void mtk_disp_set_channel_srt_bw(struct mtk_crtc *mtk_crtc, unsigned int bw, int i)
{
#if IS_REACHABLE(CONFIG_MTK_DPC)
	struct drm_crtc *crtc = &mtk_crtc->base;
	struct mtk_drm_private *priv = crtc->dev->dev_private;
	unsigned int crtc_idx = drm_crtc_index(crtc);
	unsigned int total = 0;
	int j;

	if (!dpc)
		return;

	priv->req_srt_channel_bw[crtc_idx][i] = bw;
	for (j = 0; j < MAX_CRTC; j++)
		total += priv->req_srt_channel_bw[j][i];

	dpc_channel_bw_set_by_idx(dpc, DPC_SUBSYS_DISP, CHANNEL_SRT_READ, i, total);
	dev_dbg(crtc->dev->dev, "%s, CRTC%d chan[%d] srt bw=%u, total=%u\n",
		__func__, crtc_idx, i, bw, total);
#endif
}

void mtk_disp_clear_channel_srt_bw(struct mtk_crtc *mtk_crtc)
{
	struct drm_crtc *crtc = &mtk_crtc->base;
	struct mtk_drm_private *priv = crtc->dev->dev_private;
	unsigned int crtc_idx = drm_crtc_index(crtc);
	int i;

	for (i = 0; i < BW_CHANNEL_NR; i++)
		priv->req_srt_channel_bw[crtc_idx][i] = 0;
}

void mtk_disp_set_srt_bw(struct mtk_crtc *mtk_crtc, unsigned int bw)
{
#if IS_REACHABLE(CONFIG_MTK_DPC)
	struct drm_crtc *crtc = &mtk_crtc->base;
	struct mtk_drm_private *priv = crtc->dev->dev_private;
	unsigned int crtc_idx;
	unsigned int total = 0;

	if (!dpc)
		return;

	crtc_idx = drm_crtc_index(crtc);

	if (priv->req_srt[crtc_idx] == bw)
		return;

	priv->req_srt[crtc_idx] = bw;
	for (int i = 0; i < MAX_CRTC; i++)
		total += priv->req_srt[i];

	dpc_srt_bw_set(dpc, DPC_SUBSYS_DISP, total);
	dev_dbg(crtc->dev->dev, "set CRTC %d SRT bw: %uMB, total: %uMB\n", crtc_idx, bw, total);
#endif
}

void mtk_disp_set_hrt_bw(struct mtk_crtc *mtk_crtc, unsigned int bw)
{
#if IS_REACHABLE(CONFIG_MTK_DPC)
	struct drm_crtc *crtc = &mtk_crtc->base;
	struct mtk_drm_private *priv = crtc->dev->dev_private;
	unsigned int total = 0;
	unsigned int crtc_idx = drm_crtc_index(crtc);
	int i;

	if (!dpc)
		return;
	if (priv->req_hrt[crtc_idx] == bw)
		return;

	priv->req_hrt[crtc_idx] = bw;

	for (i = 0; i < MAX_CRTC; ++i)
		total += priv->req_hrt[i];

	dpc_hrt_bw_set(dpc, DPC_SUBSYS_DISP, total);
	dev_dbg(crtc->dev->dev, "set CRTC %d HRT bw: %uMB, total: %uMB\n", crtc_idx, bw, total);
#endif
}

void mtk_drm_mmdvfs_init(struct device *dev)
{
#if IS_REACHABLE(CONFIG_MTK_DPC)
	int i;

	dpc = dev;
	step_size = dpc_get_freq_step(dev);
	if (step_size > 0)
		g_freq_steps = kcalloc(step_size, sizeof(unsigned long), GFP_KERNEL);

	if (g_freq_steps)
		for (i = 0; i < step_size; i++)
			g_freq_steps[i] = dpc_get_freq_by_idx(dev, i);
#endif
}

void mtk_drm_set_mmclk(struct drm_crtc *crtc, int level, const char *caller)
{
#if IS_REACHABLE(CONFIG_MTK_DPC)
	unsigned long freq;
	int idx, i;
	int final_level = -1;

	if (!dpc)
		return;

	idx = drm_crtc_index(crtc);
	dev_dbg(crtc->dev->dev, "%s[%d] g_freq_level[idx=%d]: %d\n",
		__func__, __LINE__, idx, level);

	if (level < 0 || level > (step_size - 1))
		level = -1;

	if (level == g_freq_level[idx])
		return;

	g_freq_level[idx] = level;

	for (i = 0; i < MAX_CRTC; i++)
		if (g_freq_level[i] > final_level)
			final_level = g_freq_level[i];

	if (final_level >= 0) {
		freq = g_freq_steps[final_level];
	} else {
		freq = g_freq_steps[0];
		final_level = 0;
	}

	dev_info(crtc->dev->dev, "%s[%d] final_level(freq=%d, %lu)\n",
		 __func__, __LINE__, final_level, freq);

	dpc_dvfs_set(dpc, DPC_SUBSYS_DISP, final_level, true);
#endif
}

void mtk_drm_set_mmclk_by_pixclk(struct drm_crtc *crtc, unsigned int pixclk, const char *caller)
{
	int i;
	unsigned long freq = pixclk * 1000000;

	if (freq > g_freq_steps[step_size - 1]) {
		dev_dbg(crtc->dev->dev, "%s:pixleclk (%lu) is to big for mmclk (%lu)\n",
			caller, freq, g_freq_steps[step_size - 1]);
		mtk_drm_set_mmclk(crtc, step_size - 1, caller);
		return;
	}
	if (!freq) {
		mtk_drm_set_mmclk(crtc, -1, caller);
		return;
	}

	for (i = step_size - 2 ; i >= 0; i--) {
		if (freq > g_freq_steps[i]) {
			mtk_drm_set_mmclk(crtc, i + 1, caller);
			break;
		}
		if (i == 0)
			mtk_drm_set_mmclk(crtc, 0, caller);
	}
}

unsigned long mtk_drm_get_mmclk(struct drm_crtc *crtc, const char *caller)
{
	int idx;
	unsigned long freq;

	if (!crtc || !g_freq_steps)
		return 0;

	idx = drm_crtc_index(crtc);

	if (g_freq_level[idx] >= 0)
		freq = g_freq_steps[g_freq_level[idx]];
	else
		freq = g_freq_steps[0];

	dev_dbg(crtc->dev->dev, "%s[%d]g_freq_level[idx=%d]: %d (freq=%lu)\n",
		__func__, __LINE__, idx, g_freq_level[idx], freq);

	return freq;
}
