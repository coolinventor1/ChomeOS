/*
 * Copyright (C) Fuzhou Rockchip Electronics Co.Ltd
 * Author:mark yao <mark.yao@rock-chips.com>
 *
 * based on exynos_drm_gem.c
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

#ifndef _ROCKCHIP_DRM_GEM_H_
#define _ROCKCHIP_DRM_GEM_H_

#define to_rockchip_gem_obj(x)	container_of(x,\
					     struct rockchip_drm_gem_obj, base)

/*
 * rockchip drm gem object structure.
 *
 * @base: a gem object.
 *      - a new handle to this gem object would be created
 *      by drm_gem_handle_create().
 * @vma: a pointer to vm_area.
 * @pages: Array of backing pages.
 * @sgt: sg table to transfer page data.
 * @dma_addr: bus address(accessed by dma) to allocated memory region.
 *        - this address could be physical address without IOMMU and
 *        device address with IOMMU.
 * @size: size requested from user, in bytes and this size is aligned
 *      in page unit.
 * @flags: indicate memory type to allocated buffer and cache attruibute.
 */
struct rockchip_drm_gem_obj {
	struct drm_gem_object base;
	struct dma_attrs dma_attrs;
	struct vm_area_struct *vma;
	struct page **pages;
	struct sg_table *sgt;
	dma_addr_t dma_addr;
	unsigned long size;
	unsigned int flags;
};

/*
 * request gem object creation and buffer allocation as the size
 * that it is calculated with framebuffer information such as width,
 * height and bpp.
 */
int rockchip_drm_gem_create_ioctl(struct drm_device *dev, void *data,
				  struct drm_file *file_priv);

/* get buffer offset to map to user space. */
int rockchip_drm_gem_map_offset_ioctl(struct drm_device *dev, void *data,
				      struct drm_file *file_priv);

/*
 * mmap the physically continuous memory that a gem object contains
 * to user space.
 */
int rockchip_drm_gem_mmap_ioctl(struct drm_device *dev, void *data,
				struct drm_file *file_priv);

/* get buffer information to memory region allocated by gem. */
int rockchip_drm_gem_get_ioctl(struct drm_device *dev, void *data,
			       struct drm_file *file_priv);
#endif
