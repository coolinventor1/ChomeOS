/*
 * Copyright (C) 2014 Google, Inc.
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */

#ifndef __ROCKCHIP_DRM_NOTIFY_H
#define __ROCKCHIP_DRM_NOTIFY_H

#include <linux/notifier.h>

enum vblank_enable_op {
	VBLANK_ENABLE = 0,
	VBLANK_DISABLE,
};

void rockchip_drm_vblank_enable(void);
void rockchip_drm_vblank_disable(void);
int rockchip_drm_vblank_register_notifier(struct notifier_block *nb);
int rockchip_drm_vblank_unregister_notifier(struct notifier_block *nb);

int rockchip_psr_ready_wait(void);
int rockchip_drm_psr_ready_register_notifier(struct notifier_block *nb);
int rockchip_drm_psr_ready_unregister_notifier(struct notifier_block *nb);

#endif /* __ROCKCHIP_DRM_NOTIFY_H */
