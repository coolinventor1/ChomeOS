/*
 * Copyright (c) 2023, MediaTek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <linux/module.h>
//#include <linux/of.h>
//#include <linux/of_device.h>
#include <linux/of_platform.h>
#include <drm/drm_accel.h>
#include <drm/drm_drv.h>
#include <drm/drm_ioctl.h>
#include <uapi/drm/mtk_apu_accel.h>

#include "mtk-apu-drv.h"
#include "mtk-apu-ioctl.h"

#define MTK_APU_NAME			"mtk-apu"
#define MTK_APU_DESC			"Mediatek AI Accelerator"

static int apu_probe(struct platform_device *pdev);
static int apu_remove(struct platform_device *pdev);
static int mtk_apu_open(struct drm_device *dev, struct drm_file *file);
static void mtk_apu_postclose(struct drm_device *dev, struct drm_file *file);

DEFINE_DRM_ACCEL_FOPS(mtk_apu_accel_fops);

static const struct drm_ioctl_desc mtk_apu_drm_ioctls[] = {
	DRM_IOCTL_DEF_DRV(MTK_APU_CREATE_BO, mtk_apu_ceate_bo_ioctl, 0),
	DRM_IOCTL_DEF_DRV(MTK_APU_MMAP_BO, mtk_apu_mmap_bo_ioctl, 0),
	DRM_IOCTL_DEF_DRV(MTK_APU_EXECUTE_BO, mtk_apu_execute_bo_ioctl, 0),
	DRM_IOCTL_DEF_DRV(MTK_APU_WAIT_BO, mtk_apu_wait_bo_ioctl, 0),
};

static const struct drm_driver mtk_apu_accel_driver = {
	.driver_features	= DRIVER_GEM | DRIVER_COMPUTE_ACCEL,

	.name			= MTK_APU_NAME,
	.desc			= MTK_APU_DESC,

	.fops			= &mtk_apu_accel_fops,
	.open			= mtk_apu_open,
	.postclose		= mtk_apu_postclose,

	.ioctls			= mtk_apu_drm_ioctls,
	.num_ioctls		= ARRAY_SIZE(mtk_apu_drm_ioctls),
//	.prime_fd_to_handle	= drm_gem_prime_fd_to_handle,
//	.gem_prime_import	= mtk_apu_gem_prime_import,
};

static const struct of_device_id mtk_apu_of_match[] = {
	{ .compatible = "mediatek,mt8188-apusys"},
	{},
};

static struct platform_driver mtk_apu_driver = {
	.probe = apu_probe,
	.remove = apu_remove,
	.driver = {
		.name = "mtk-apu",
		.of_match_table = of_match_ptr(mtk_apu_of_match),
	},
};

static int mtk_apu_open(struct drm_device *dev, struct drm_file *file)
{
	pr_info("[Eric][%s][%d] ++\n", __func__, __LINE__);
	return 0;
}

static void mtk_apu_postclose(struct drm_device *dev, struct drm_file *file)
{
	pr_info("[Eric][%s][%d] ++\n", __func__, __LINE__);
}

static int apu_probe(struct platform_device *pdev)
{
	struct drm_device *drm_device;
	int ret;
	
pr_info("[Eric][%s][%d] ++\n", __func__, __LINE__);
	drm_device = drm_dev_alloc(&mtk_apu_accel_driver, &pdev->dev);
	if (IS_ERR(drm_device)) {
		dev_err(&pdev->dev, "%s: drm_dev_alloc failed\n", __func__);
		ret = PTR_ERR(drm_device);
		goto drm_dev_alloc_fail;
	}

	ret = drm_dev_register(drm_device, 0);
	if (ret) {
		dev_err(&pdev->dev, "%s: drm_dev_register failed %d\n", __func__, ret);
		goto drm_dev_register_fail;
	}

pr_info("[Eric][%s][%d] --\n", __func__, __LINE__);
	return 0;

drm_dev_register_fail:
	drm_dev_put(drm_device);
drm_dev_alloc_fail:
	return ret;
}

static int apu_remove(struct platform_device *pdev)
{
	return 0;
}

static int __init mtk_apu_init(void)
{
	int ret;

pr_info("[Eric][%s][%d] ++\n", __func__, __LINE__);
	ret = platform_driver_register(&mtk_apu_driver);
	if (ret)
		pr_info("failed to register mtk_apu_driver\n");

	return ret;
}

static void __exit mtk_apu_exit(void)
{
	platform_driver_unregister(&mtk_apu_driver);
}

module_init(mtk_apu_init);
module_exit(mtk_apu_exit);
