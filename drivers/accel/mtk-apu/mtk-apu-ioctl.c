/*
 * Copyright (c) 2023, MediaTek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

//#include <drm/drm_gem.h>

#include "mtk-apu-ioctl.h"
#include "mtk-apu-mem.h"

int mtk_apu_ceate_bo_ioctl(struct drm_device *dev, void *data, struct drm_file *file_priv)
{
	return mtk_apu_ceate_bo(dev, data, file_priv);
}

int mtk_apu_mmap_bo_ioctl(struct drm_device *dev, void *data, struct drm_file *file_priv)
{
	return 0;
}

int mtk_apu_execute_bo_ioctl(struct drm_device *dev, void *data, struct drm_file *file_priv)
{
	return 0;
}

int mtk_apu_wait_bo_ioctl(struct drm_device *dev, void *data, struct drm_file *file_priv)
{
	return 0;
}
