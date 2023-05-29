// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2021 MediaTek Inc.
 */

#include <linux/slab.h>
#include <linux/uaccess.h>
#include <uapi/drm/mtk_apu_accel.h>

#include <drm/drm_device.h>

#include "mdw_ioctl.h"
#include "mdw_cmn.h"

int mtk_apu_handshake_ioctl(struct drm_device *drm_device, void *data, struct drm_file *drm_file)
{
	int ret = 0;
	struct mdw_fpriv *mpriv = drm_file->driver_priv;

	ret = mdw_hs_ioctl(mpriv, data);
	return ret;
}

int mtk_apu_mem_ioctl(struct drm_device *drm_device, void *data, struct drm_file *drm_file)
{
	int ret = 0;
	struct mdw_fpriv *mpriv = drm_file->driver_priv;

	pr_info("[Eric][%s][%d] drm_device = 0x%lx ++\n", __func__, __LINE__, (uintptr_t)drm_device);
	ret = mdw_mem_ioctl(mpriv, data);
	return ret;
}

int mtk_apu_cmd_ioctl(struct drm_device *drm_device, void *data, struct drm_file *drm_file)
{
	int ret = 0;
	struct mdw_fpriv *mpriv = drm_file->driver_priv;

	ret = mdw_cmd_ioctl(mpriv, data);
	return ret;
}

int mtk_apu_util_ioctl(struct drm_device *drm_device, void *data, struct drm_file *drm_file)
{
	int ret = 0;
	struct mdw_fpriv *mpriv = drm_file->driver_priv;

	ret = mdw_util_ioctl(mpriv, data);
	return ret;
}

