/*
 * Copyright (C) Fuzhou Rockchip Electronics Co.Ltd
 * Author:mark yao <mark.yao@rock-chips.com>
 *
 * based on exynos_drm_drv.h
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

#ifndef _ROCKCHIP_DRM_DRV_H_
#define _ROCKCHIP_DRM_DRV_H_

#include <linux/module.h>

#define MAX_CRTC	3
#define MAX_PLANE	5
#define MAX_FB_BUFFER	4
#define DEFAULT_ZPOS	-1

#define _wait_for(COND, MS) ({ \
	unsigned long timeout__ = jiffies + msecs_to_jiffies(MS);	\
	int ret__ = 0;							\
	while (!(COND)) {						\
		if (time_after(jiffies, timeout__)) {			\
			ret__ = -ETIMEDOUT;				\
			break;						\
		}							\
	}								\
	ret__;								\
})

#define wait_for(COND, MS) _wait_for(COND, MS)

struct drm_device;
struct drm_connector;

/* This enumerates device type. */
enum rockchip_drm_device_type {
	ROCKCHIP_DEVICE_TYPE_NONE,
	ROCKCHIP_DEVICE_TYPE_CRTC,
	ROCKCHIP_DEVICE_TYPE_CONNECTOR,
};

/* this enumerates display type. */
enum rockchip_drm_output_type {
	ROCKCHIP_DISPLAY_TYPE_NONE = 0,
	/* RGB Interface. */
	ROCKCHIP_DISPLAY_TYPE_RGB = (1 << 0),
	/* LVDS Interface. */
	ROCKCHIP_DISPLAY_TYPE_LVDS = (1 << 1),
	/* EDP Interface. */
	ROCKCHIP_DISPLAY_TYPE_EDP = (1 << 2),
	/* HDMI Interface. */
	ROCKCHIP_DISPLAY_TYPE_HDMI = (1 << 3),
};

struct drm_rockchip_file_private {
	struct file *anon_filp;
};

/*
 * Rockchip drm private structure.
 *
 * @da_start: start address to device address space.
 *      device address space starts from this address
 *      otherwise default one.
 * @da_space_size: size of device address space.
 *      if 0 then default value is used for it.
 * @pipe: the pipe number for this crtc/manager.
 */
struct rockchip_drm_private {
	struct drm_fbdev_cma *fbdev_cma;
	/*
	 * created crtc object would be contained at this array and
	 * this array is used to be aware of which crtc did it request vblank.
	 */
	struct drm_crtc *crtc[MAX_CRTC];
	struct drm_property *plane_zpos_property;
	struct drm_property *crtc_mode_property;

	unsigned int pipe;
};

void rockchip_drm_crtc_finish_pageflip(struct drm_device *dev, int pipe);
void rockchip_drm_crtc_cancel_pending_flip(struct drm_device *dev);
int rockchip_drm_crtc_enable_vblank(struct drm_device *dev, int pipe);
void rockchip_drm_crtc_disable_vblank(struct drm_device *dev, int pipe);

struct drm_plane *rockchip_plane_init(struct drm_device *dev,
				      unsigned long possible_crtcs, bool priv);

void rockchip_drm_encoder_setup(struct drm_device *dev);

void *rockchip_drm_component_data_get(struct device *dev,
				      enum rockchip_drm_device_type dev_type);
int rockchip_drm_pipe_get(struct device *dev);

int rockchip_drm_component_add(struct device *dev,
			       enum rockchip_drm_device_type dev_type,
			       int out_type, void *data);
void rockchip_drm_component_del(struct device *dev,
				enum rockchip_drm_device_type dev_type);
#endif /* _ROCKCHIP_DRM_DRV_H_ */
