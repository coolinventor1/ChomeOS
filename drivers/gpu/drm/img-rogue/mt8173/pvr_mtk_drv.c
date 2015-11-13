/* -*- mode: c; indent-tabs-mode: t; c-basic-offset: 8; tab-width: 8 -*- */
/* vi: set ts=8 sw=8 sts=8: */
/*************************************************************************/ /*!
@File
@Title          MT8173 DRM platform driver
@Codingstyle    LinuxKernel
@Copyright      Copyright (c) Imagination Technologies Ltd. All Rights Reserved
@License        Strictly Confidential.
*/ /**************************************************************************/

#include <drm/drmP.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/version.h>

#include "module_common.h"
#include "pvr_drv.h"
#include "pvrmodule.h"

#include "mt8173/mt8173_mfgsys.h"

static struct drm_driver pvr_drm_platform_driver;

static int pvr_probe(struct platform_device *pdev)
{
	int err;

	DRM_DEBUG_DRIVER("device %p\n", &pdev->dev);

	err = MTKMFGBaseInit(&pdev->dev);
	if (err != 0)
		return err;

	return drm_platform_init(&pvr_drm_platform_driver, pdev);
}

static int pvr_remove(struct platform_device *pdev)
{
	struct drm_device *ddev = platform_get_drvdata(pdev);

	DRM_DEBUG_DRIVER("device %p\n", &pdev->dev);
	MTKMFGBaseDeInit(&pdev->dev);
	drm_put_dev(ddev);

	return 0;
}

static void pvr_shutdown(struct platform_device *pdev)
{
	struct drm_device *ddev = platform_get_drvdata(pdev);

	DRM_DEBUG_DRIVER("device %p\n", &pdev->dev);

	PVRSRVCommonDeviceShutdown(ddev->dev_private);
}

static const struct of_device_id mtk_powervr_of_match[] = {
	{ .compatible = "mediatek,mt8173-gpu", },
	{ .compatible = "mediatek,mt8173-han", },
	{ .compatible = "mediatek,HAN", },
	{},
};

MODULE_DEVICE_TABLE(of, mtk_powervr_of_match);

static struct platform_driver pvr_platform_driver = {
	.driver = {
		.name		= DRVNAME,
		.of_match_table = of_match_ptr(mtk_powervr_of_match),
		.pm		= &pvr_pm_ops,
	},
	.probe			= pvr_probe,
	.remove			= pvr_remove,
	.shutdown		= pvr_shutdown,
};

static int __init pvr_init(void)
{
	int err = 0;

	DRM_DEBUG_DRIVER("\n");

	pvr_drm_platform_driver = pvr_drm_generic_driver;
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(3, 18, 0))
	pvr_drm_platform_driver.set_busid = drm_platform_set_busid;
#endif

	err = PVRSRVCommonDriverInit();
	if (err)
		return err;

	return platform_driver_register(&pvr_platform_driver);
}

static void __exit pvr_exit(void)
{
	DRM_DEBUG_DRIVER("\n");

	platform_driver_unregister(&pvr_platform_driver);

	PVRSRVCommonDriverDeinit();

	DRM_DEBUG_DRIVER("done\n");
}

late_initcall(pvr_init);
module_exit(pvr_exit);
