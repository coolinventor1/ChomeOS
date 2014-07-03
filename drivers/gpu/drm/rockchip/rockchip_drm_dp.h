/*
 * Copyright (C) Fuzhou Rockchip Electronics Co.Ltd
 * Author:mark yao <mark.yao@rock-chips.com>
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

#ifndef _ROCKCHIP_DRM_DP_H_
#define _ROCKCHIP_DRM_DP_H_

#include <drm/drm_crtc.h>

#include "rockchip_drm_drv.h"

struct rockchip_dp {
	struct device *dev;
	int type;
	void *priv;
	u32 flags;

	void (*enable)(struct rockchip_dp *dp);
	void (*disable)(struct rockchip_dp *dp);
	int (*setmode)(struct rockchip_dp *dp, struct drm_display_mode *mode);
};

void *rockchip_dp_register(struct rockchip_dp *dp);
void rockchip_dp_unregister(void *data);
#endif
