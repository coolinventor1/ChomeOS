/*************************************************************************/ /*!
@File
@Title          MT8173 module setup
@Copyright      Copyright (c) Imagination Technologies Ltd. All Rights Reserved
@License        Dual MIT/GPLv2

The contents of this file are subject to the MIT license as set out below.

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

Alternatively, the contents of this file may be used under the terms of
the GNU General Public License Version 2 ("GPL") in which case the provisions
of GPL are applicable instead of those above.

If you wish to allow use of your version of this file only under the terms of
GPL, and not to allow others to use your version of this file under the terms
of the MIT license, indicate your decision by deleting the provisions above
and replace them with the notice and other provisions required by GPL as set
out in the file called "GPL-COPYING" included in this distribution. If you do
not delete the provisions above, a recipient may use your version of this file
under the terms of either the MIT license or GPL.

This License is also included in this distribution in the file called
"MIT-COPYING".

EXCEPT AS OTHERWISE STATED IN A NEGOTIATED AGREEMENT: (A) THE SOFTWARE IS
PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING
BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR
PURPOSE AND NONINFRINGEMENT; AND (B) IN NO EVENT SHALL THE AUTHORS OR
COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
*/ /**************************************************************************/

#include <drm/drmP.h>
#include <linux/component.h>
#include <linux/dma-mapping.h>
#include <linux/device.h>
#include <linux/module.h>
#include <linux/of_platform.h>
#include <linux/pm_runtime.h>
#include <linux/version.h>

#include "module_common.h"
#include "pvr_debug.h"
#include "pvr_drm.h"
#include "pvrmodule.h"
#include "linkage.h"
#include "srvkm.h"
#include "syscommon.h"
#include "sysinfo.h"
#include "mt8173/mt8173_mfgsys.h"

#if defined(SUPPORT_SHARED_SLC)
#include "rgxapi_km.h"
#endif

/*
 * DRVNAME is the name we use to register our driver.
 * DEVNAME is the name we use to register actual device nodes.
 */
#define	DRVNAME		PVR_LDM_DRIVER_REGISTRATION_NAME
#define DEVNAME		PVRSRV_MODNAME

/*
 * This is all module configuration stuff required by the linux kernel.
 */
MODULE_SUPPORTED_DEVICE(DEVNAME);

#if defined(SUPPORT_SHARED_SLC)
EXPORT_SYMBOL(RGXInitSLC);
#endif

static const struct dev_pm_ops powervr_dev_pm_ops = {
	.suspend	= PVRSRVDriverSuspend,
	.resume		= PVRSRVDriverResume,
};

int PVRSRVSystemInit(struct drm_device *pDrmDevice)
{
	struct platform_device *pDevice = pDrmDevice->platformdev;
	PVRSRV_ERROR err;

	/* PVRSRVInit is only designed to be called once */
	gpsPVRLDMDev = pDevice;

	err = PVRSRVInit(pDevice);
	if (err != PVRSRV_OK) {
		dev_err(&pDevice->dev, "%s failed => %d\n", __func__, err);
		return -ENODEV;
	}

	return 0;
}

void PVRSRVSystemDeInit(struct platform_device *pDevice)
{
	PVRSRVDeInit(pDevice);
}

static int compare_of(struct device *dev, void *data)
{
	return dev->of_node == data;
}

static int powervr_bind(struct device *dev)
{
	struct powervr *powervr = dev_get_drvdata(dev);
	struct platform_device *pdev;
	int ret;

	pdev = of_find_device_by_node(powervr->mfg_node);
	if (!pdev) {
		dev_err(dev, "Waiting for mfgsys device %s\n",
			powervr->mfg_node->full_name);
		return -EPROBE_DEFER;
	}
	powervr->mfg = platform_get_drvdata(pdev);

	ret = component_bind_all(dev, powervr);
	if (ret) {
		dev_err(dev, "component_bind_all: %d\n", ret);
		return ret;
	}

	pdev = to_platform_device(dev);
	ret = drm_platform_init(&sPVRDRMDriver, pdev);
	if (ret) {
		dev_err(dev, "%s drm_platform_init => %d\n", __func__, ret);
		goto err_unbind_all;
	}

	/*
	 * powervr->drm is set by PVRSRVSystemInit() on success.
	 * drm_platform_init(drv, pdev)
	 *   drm_get_platform_dev(pdev, drv)
	 *     drm_dev_register(drm, 0)
	 *       drm->driver->load(drm) => PVRSRVDRMLoad(drm)
	 *         powervr = dev_get_drvdata(drm->dev);
	 *         powervr->drm = drm
	 */

	ret = PVRSRVDeviceInit();
	if (ret) {
		dev_err(dev, "%s PVRSRVDeviceInit => %d\n", __func__, ret);
		goto err_drm_unregister;
	}

	return 0;
err_unbind_all:
	component_unbind_all(dev, powervr);
err_drm_unregister:
	drm_dev_unregister(powervr->drm);
	drm_dev_unref(powervr->drm);
	powervr->drm = NULL;

	return ret;
}

static void powervr_unbind(struct device *dev)
{
	struct powervr *powervr = dev_get_drvdata(dev);

	PVRSRVDeviceDeinit();

	drm_dev_unregister(powervr->drm);
	drm_dev_unref(powervr->drm);
	powervr->drm = NULL;
}

static const struct component_master_ops powervr_component_ops = {
	.bind = powervr_bind,
	.unbind = powervr_unbind,
};

static int powervr_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct component_match *match = NULL;
	struct resource *res;
	struct powervr *powervr;
	int ret;

	powervr = devm_kzalloc(dev, sizeof(*powervr), GFP_KERNEL);
	if (!powervr)
		return -ENOMEM;
	powervr->dev = dev;

	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	if (!res)
		return -ENODEV;
	powervr->start = res->start;
	powervr->size = resource_size(res);

	powervr->irq = platform_get_irq_byname(pdev, "RGX");
	if (powervr->irq < 0)
		return powervr->irq;

	powervr->mfg_node = of_parse_phandle(dev->of_node,
					     "imagination,mfgsys", 0);
	if (!powervr->mfg_node) {
		dev_err(dev, "Cannot find sys node.\n");
		return -ENODEV;
	}
	dev_info(dev, "%s: Adding match %s\n", __func__, powervr->mfg_node->full_name);
	component_match_add(dev, &match, compare_of, powervr->mfg_node);
	of_node_put(powervr->mfg_node);

	pm_runtime_enable(dev);
	pm_runtime_get_sync(dev);

	platform_set_drvdata(pdev, powervr);

	ret = component_master_add_with_match(dev, &powervr_component_ops,
					       match);

	return ret;
}

static int powervr_remove(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;

	component_master_del(dev, &powervr_component_ops);
	pm_runtime_put_sync(dev);
	pm_runtime_disable(dev);

	return 0;
}

static void powervr_shutdown(struct platform_device *pdev)
{
	PVRSRVDriverShutdown(pdev);
}

static const struct of_device_id powervr_of_match[] = {
	{ .compatible = "imagination,powervr", },
	{},
};

MODULE_DEVICE_TABLE(of, powervr_of_match);

static struct platform_driver powervr_driver = {
	.driver = {
		.name	= DRVNAME,
		.of_match_table = of_match_ptr(powervr_of_match),
		.pm	= &powervr_dev_pm_ops,
	},
	.probe		= powervr_probe,
	.remove		= powervr_remove,
	.shutdown	= powervr_shutdown,
};

/*!
******************************************************************************

 @Function		PVRSRVOpen

 @Description

 Open the PVR services node.

 @input pInode - the inode for the file being opened.
 @input dev    - the DRM device corresponding to this driver.

 @input pFile - the file handle data for the actual file being opened

 @Return 0 for success or <0 for an error.

*****************************************************************************/
int PVRSRVOpen(struct drm_device *dev, struct drm_file *pDRMFile)
{
	int err;
	struct file *pFile = PVR_FILE_FROM_DRM_FILE(pDRMFile);

	if (!try_module_get(THIS_MODULE)) {
		dev_err(dev->dev, "%s Failed to get module\n", __func__);
		return -ENOENT;
	}

	err = PVRSRVCommonOpen(pFile);
	if (err)
		module_put(THIS_MODULE);

	return err;
}

/*!
******************************************************************************

 @Function		PVRSRVRelease

 @Description

 Release access the PVR services node - called when a file is closed, whether
 at exit or using close(2) system call.

 @input pInode - the inode for the file being released
 @input pvPrivData - driver private data

 @input pFile - the file handle data for the actual file being released

 @Return 0 for success or <0 for an error.

*****************************************************************************/
void PVRSRVRelease(struct drm_device unref__ *dev, struct drm_file *pDRMFile)
{
	struct file *pFile = PVR_FILE_FROM_DRM_FILE(pDRMFile);

	PVRSRVCommonRelease(pFile);

	module_put(THIS_MODULE);
}

/*!
******************************************************************************

 @Function		PVRCore_Init

 @Description

 Insert the driver into the kernel.

 Readable and/or writable debugfs entries under /sys/kernel/debug/pvr are
 created with PVRDebugFSCreateEntry().  These can be read at runtime to get
 information about the device (eg. 'cat /sys/kernel/debug/pvr/nodes')

 __init places the function in a special memory section that the kernel frees
 once the function has been run.  Refer also to module_init() macro call below.

 @input none

 @Return none

*****************************************************************************/
static int __init PVRCore_Init(void)
{
	int error = 0;

	PVR_TRACE(("PVRCore_Init"));

#if defined(PDUMP)
	error = dbgdrv_init();
	if (error != 0)
		return error;
#endif

	error = PVRSRVDriverInit();
	if (error != 0)
		return error;

	error = platform_driver_register(&powervr_driver);
	if (error != 0) {
		PVR_DPF((PVR_DBG_ERROR, "PVRCore_Init: unable to register platform driver (%d)",
				error));
		return error;
	}

	return 0;
}

/*!
*****************************************************************************

 @Function		PVRCore_Cleanup

 @Description

 Remove the driver from the kernel.

 There's no way we can get out of being unloaded other than panicking; we
 just do everything and plough on regardless of error.

 __exit places the function in a special memory section that the kernel frees
 once the function has been run.  Refer also to module_exit() macro call below.

 @input none

 @Return none

*****************************************************************************/
static void __exit PVRCore_Cleanup(void)
{
	PVR_TRACE(("PVRCore_Cleanup"));

	platform_driver_unregister(&powervr_driver);

	PVRSRVDriverDeinit();

#if defined(PDUMP)
	dbgdrv_cleanup();
#endif
	PVR_TRACE(("PVRCore_Cleanup: unloading"));
}

/*
 * These macro calls define the initialisation and removal functions of the
 * driver.  Although they are prefixed `module_', they apply when compiling
 * statically as well; in both cases they define the function the kernel will
 * run to start/stop the driver.
 */
module_init(PVRCore_Init);
module_exit(PVRCore_Cleanup);
