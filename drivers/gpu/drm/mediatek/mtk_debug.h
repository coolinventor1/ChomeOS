/*
 * SPDX-License-Identifier: GPL-2.0-only
 * Copyright (c) 2024 MediaTek Inc.
 */

#ifndef __MTK_DEBUG_H__
#define __MTK_DEBUG_H__

#include "mtk_drm_crtc.h"

void mtk_debug_init(struct drm_crtc *crtc);
void mtk_debug_add(struct device *dev);
void mtk_debug_remove(struct device *dev);
bool mtk_debug_match(struct device *dev);

#endif /* __MTK_DEBUG_H__ */
