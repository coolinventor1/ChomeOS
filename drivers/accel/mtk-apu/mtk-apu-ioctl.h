/*
 * Copyright (c) 2023, MediaTek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef __MTK_APU_IOCTL_H__
#define __MTK_APU_IOCTL_H__

#include <drm/drm_file.h>

int mtk_apu_ceate_bo_ioctl(struct drm_device *dev, void *data, struct drm_file *file_priv);
int mtk_apu_mmap_bo_ioctl(struct drm_device *dev, void *data, struct drm_file *file_priv);
int mtk_apu_execute_bo_ioctl(struct drm_device *dev, void *data, struct drm_file *file_priv);
int mtk_apu_wait_bo_ioctl(struct drm_device *dev, void *data, struct drm_file *file_priv);

#endif /* __MTK_APU_IOCTL_H__ */
