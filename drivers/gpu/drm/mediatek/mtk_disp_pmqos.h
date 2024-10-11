/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2024 MediaTek Inc.
 */

#ifndef _MTK_DRM_PMQOS_H_
#define _MTK_DRM_PMQOS_H_

#include "mtk-interconnect-provider.h"
#include "mtk_crtc.h"

#define NO_PENDING_HRT (0xFFFFFFFF)

void mtk_drm_mmdvfs_init(struct device *dev);
void mtk_drm_set_mmclk(struct drm_crtc *crtc, int level, const char *caller);
void mtk_drm_set_mmclk_by_pixclk(struct drm_crtc *crtc, unsigned int pixclk, const char *caller);
unsigned long mtk_drm_get_mmclk(struct drm_crtc *crtc, const char *caller);
void mtk_disp_set_channel_hrt_bw(struct mtk_crtc *mtk_crtc, unsigned int bw, int i);
void mtk_disp_set_module_hrt(struct icc_path *request, struct device *dev, unsigned int bandwidth);
void mtk_disp_set_hrt_bw(struct mtk_crtc *mtk_crtc, unsigned int bw);

void mtk_disp_set_module_srt(struct icc_path *request, struct device *dev, unsigned int bandwidth);
void mtk_disp_clear_channel_srt_bw(struct mtk_crtc *mtk_crtc);
void mtk_disp_set_channel_srt_bw(struct mtk_crtc *mtk_crtc, unsigned int bw, int i);
void mtk_disp_set_srt_bw(struct mtk_crtc *mtk_crtc, unsigned int bw);

#endif
