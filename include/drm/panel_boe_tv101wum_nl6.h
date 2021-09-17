/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2018 MediaTek Inc.
 * Author: Jitao Shi <jitao.shi@mediatek.com>
 */

#ifndef __PANEL_BOE_TV101WUM_NL6_H__
#define __PANEL_BOE_TV101WUM_NL6_H__

#include <linux/types.h>
#include <drm/drm_panel.h>

#if IS_ENABLED(CONFIG_DRM_PANEL) && IS_BUILTIN(CONFIG_DRM_PANEL_BOE_TV101WUM_NL6)

int boe_panel_unprepare_power(struct drm_panel *panel);
int boe_panel_prepare_power(struct drm_panel *panel);
#else
int boe_panel_unprepare_power(struct drm_panel *panel)
{
	return 0;
}

int boe_panel_prepare_power(struct drm_panel *panel)
{
	return 0;
}

#endif
#endif /* __PANEL_BOE_TV101WUM_NL6_H__ */

