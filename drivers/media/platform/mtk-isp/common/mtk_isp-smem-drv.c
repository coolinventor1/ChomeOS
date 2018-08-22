/*
 * Copyright (c) 2018 MediaTek Inc.
 * Author: Frederic Chen <frederic.chen@mediatek.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include <linux/module.h>
#include <linux/device.h>
#include <linux/pm_runtime.h>
#include <linux/of.h>
#include <linux/of_fdt.h>
#include <linux/of_platform.h>
#include <linux/of_reserved_mem.h>
#include <linux/dma-contiguous.h>
#include <linux/cma.h>
#include <linux/memblock.h>
#include <linux/platform_device.h>
#include <linux/dma-mapping.h>
#include <linux/slab.h>
#include <linux/err.h>
#include <asm/dma-contiguous.h>


#define MTK_ISP_SMEM_DEV_NAME			"MTK-ISP-SMEM"

struct mtk_isp_smem_drv {
	struct platform_device *pdev;
};

static struct cma *mtk_isp_smem_cam_area;
static ssize_t mtk_isp_smem_cma_write_test(struct device *cma_dev,
	long size_kb);

/* Recored the allocated CMA buffer */
struct mtk_isp_smem_cma_buffer {
	struct list_head list;
	unsigned long size;
	dma_addr_t dma;
	void *virt;
};


static int mtk_isp_smem_init(
	struct mtk_isp_smem_drv **mtk_isp_smem_drv_out,
	struct platform_device *pdev)
{
	struct mtk_isp_smem_drv *isp_sys = NULL;
	struct device *dev = &pdev->dev;

	isp_sys = devm_kzalloc(dev,
		sizeof(*isp_sys), GFP_KERNEL);

	isp_sys->pdev = pdev;

	*mtk_isp_smem_drv_out = isp_sys;

	return 0;
}



static int mtk_isp_smem_drv_probe(struct platform_device *pdev)
{
	struct mtk_isp_smem_drv *isp_sys;
	int r;
	struct device *dev = &pdev->dev;

	dev_dbg(dev, "probe mtk_isp_smem_drv\n");

	r = mtk_isp_smem_init(&isp_sys, pdev);

	if (!isp_sys)
		return -ENOMEM;

	/* Put the instance of the ISP system to the driver data */
	dev_set_drvdata(dev, isp_sys);

	if (mtk_isp_smem_cam_area) {
		dev_dbg(dev, "register CAM with dev_set_cma_area\n");
		dev_set_cma_area(dev, mtk_isp_smem_cam_area);
	} else {
		dev_warn(dev, "No cma area initialized\n");
	}

	if (mtk_isp_smem_cma_write_test(dev, 1) > 0)
		dev_dbg(dev, "cma allocation self-test success\n");
	else
		dev_warn(dev, "cma allocation self-test failed\n");

	return 0;

}

/* Self-test to check if the CMA allocation works */
static ssize_t mtk_isp_smem_cma_write_test(struct device *cma_dev,
	long size_kb)
{
	struct mtk_isp_smem_cma_buffer *alloc
		= kmalloc(sizeof(*alloc), GFP_KERNEL);

	if (!alloc)
		return -ENOMEM;

	alloc->size = size_kb;

	if (alloc->size > (ULONG_MAX << PAGE_SHIFT))
		return -EOVERFLOW;

	alloc->size *= SZ_1K;
	dev_dbg(cma_dev, "alloc by dma_alloc_coherent\n");
	alloc->virt = dma_alloc_coherent(cma_dev, alloc->size,
		&alloc->dma, GFP_KERNEL);

	if (alloc->virt != NULL) {
		dev_dbg(cma_dev,
			"allocated at vaddr: 0x%p, daddr: 0x%p size:%luKiB\n",
			alloc->virt, (void *)alloc->dma, alloc->size/SZ_1K);

		dma_free_coherent(cma_dev, alloc->size,
				alloc->virt, alloc->dma);
		dev_dbg(cma_dev,
			"release at vaddr: 0x%p, daddr: 0x%p size:%luKiB\n",
			alloc->virt, (void *)alloc->dma, alloc->size/SZ_1K);
		return size_kb;
	}

	dev_err(cma_dev, "dma_alloc_coherent failed: no va\n");
	kfree(alloc);
	return -ENOSPC;
}

static int mtk_isp_smem_drv_remove(struct platform_device *pdev)
{
	return 0;
}

static int __maybe_unused mtk_isp_smem_drv_suspend(struct device *dev)
{
	return 0;
}

static int __maybe_unused mtk_isp_smem_drv_resume(struct device *dev)
{
	return 0;
}

static int mtk_isp_smem_drv_dummy_cb(struct device *dev)
{
	return 0;
}


static const struct dev_pm_ops mtk_isp_smem_drv_pm_ops = {
	SET_RUNTIME_PM_OPS(&mtk_isp_smem_drv_dummy_cb,
		&mtk_isp_smem_drv_dummy_cb, NULL)
	SET_SYSTEM_SLEEP_PM_OPS
		(&mtk_isp_smem_drv_suspend, &mtk_isp_smem_drv_resume)
};

static const struct of_device_id mtk_isp_smem_drv_of_match[] = {
	{
	 .compatible = "mediatek,camera_v4l2_smem",
	 },
	{},
};

MODULE_DEVICE_TABLE(of, mtk_isp_smem_drv_of_match);

static struct platform_driver mtk_isp_smem_driver = {
	.probe = mtk_isp_smem_drv_probe,
	.remove = mtk_isp_smem_drv_remove,
	.driver = {
			.name = MTK_ISP_SMEM_DEV_NAME,
			.of_match_table =
				of_match_ptr(mtk_isp_smem_drv_of_match),
			.pm = &mtk_isp_smem_drv_pm_ops,
			},
};


static int __init mtk_isp_smem_cma_setup(struct reserved_mem
	*rmem)
{
	int err;
	struct cma *cma;
	phys_addr_t alignment;
	phys_addr_t start;
	phys_addr_t end;
	/* Currently we only reserve 4 MB for mtk v4l2 CMA shared memory */
	phys_addr_t cma_size = 1024 * 1024 * 4;
	int is_region_reserved = 0;

	pr_debug("V4L2 reserved memory init base: %llx, size: %lld\n",
			rmem->base, rmem->size);

	/* I use dma_declare_contiguous and the memory blcok */
	/* will be reserved by this function. */
	is_region_reserved =
		memblock_is_region_reserved(rmem->base, rmem->size);

	if (is_region_reserved) {
		pr_warn("The memblock is already reserved base(%llx), size(%llx)\n",
			rmem->base, rmem->size);
	}

	/* Align for CMA allocator */
	alignment = PAGE_SIZE << max(MAX_ORDER - 1, pageblock_order);
	start = ALIGN(rmem->base, alignment);
	cma_size = ALIGN(cma_size, alignment);
	end = start + cma_size;

	pr_debug("Reserve mem in DTS - [%pa - %pa]\n", &rmem->base, &end);
	pr_debug("Aligned reserved mem pass to cma init - [%pa - %pa]\n",
		&start, &end);

	if (is_region_reserved) {
		if (start < rmem->base) {
			pr_warn("Reserve fail due to insufficient memory\n");
			pr_warn("Reserve mem in DTS - [%pa - %pa]\n",
				&rmem->base, &end);
			pr_warn("Aligned reserved mem pass to cma init - [%pa - %pa]\n",
			&start, &end);
			return -ENOMEM;
		}

		/* If the memory region is alread reserved, */
		/* try to init the CAM */
		err = cma_init_reserved_mem(start,
			cma_size, 0, rmem->name, &cma);
		if (err) {
			pr_warn("cma_init_reserved_mem failed ret: %d\n",  err);
			return err;
		}

		pr_debug("cma_init_reserved_mem: pass\n");

		if (rmem->size > 0) {
			memblock_free(rmem->base, rmem->size);
			memblock_add(rmem->base, rmem->size);
		}

	} else {
		/* use dma_contiguous_reserve_area to reserve the region */
		/* before init CMA */
		pr_debug("Call dma_contiguous_reserve_area: start");
		err = dma_contiguous_reserve_area(cma_size,
			rmem->base, rmem->base + rmem->size,
			&cma, true);
		if (err) {
			pr_err("dma_contiguous_reserve_area failed (%d)\n",
				err);
			return err;
		}
		pr_debug("Call dma_contiguous_reserve_area: pass");
	}

	mtk_isp_smem_cam_area = cma;
	pr_debug("Reserved memory: private CMA for ISP v4l2 at %pa, size %ld MiB\n",
		&rmem->base, (unsigned long)cma_size/SZ_1M);
	return 0;
}

RESERVEDMEM_OF_DECLARE(isp_v4l2_smem,
	"mediatek,reserve-memory-camera_v4l2_smem",
	mtk_isp_smem_cma_setup);

int __init mtk_isp_smem_drv_init(void)
{
	int ret = 0;

	pr_debug("platform_driver_register: mtk_isp_smem_driver\n");
	ret = platform_driver_register(&mtk_isp_smem_driver);

	if (ret)
		pr_warn("isp smem drv init failed, driver didn't probe\n");

	return ret;
}
subsys_initcall(mtk_isp_smem_drv_init);

void __exit mtk_isp_smem_drv_ext(void)
{
	platform_driver_unregister(&mtk_isp_smem_driver);
}
module_exit(mtk_isp_smem_drv_ext);


MODULE_AUTHOR("Frederic Chen <frederic.chen@mediatek.com>");
MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("Mediatek ISP V4L2 driver common framework");
