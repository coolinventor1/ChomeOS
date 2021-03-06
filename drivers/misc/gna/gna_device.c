// SPDX-License-Identifier: GPL-2.0-only
// Copyright(c) 2017-2021 Intel Corporation

#include <linux/module.h>
#include <linux/pci.h>

#include "gna_device.h"
#include "gna_driver.h"
#include "gna_hw.h"
#include "gna_request.h"

#define GNA_DEV_HWID_CNL	0x5A11
#define GNA_DEV_HWID_EHL	0x4511
#define GNA_DEV_HWID_GLK	0x3190
#define GNA_DEV_HWID_ICL	0x8A11
#define GNA_DEV_HWID_JSL	0x4E11
#define GNA_DEV_HWID_TGL	0x9A11

#define GNA_FEATURES \
	.max_hw_mem = 256 * 1024 * 1024, \
	.num_pagetables = 64, \
	.num_page_entries = PAGE_SIZE / sizeof(u32), \
	/* desc_info all in bytes */ \
	.desc_info = { \
		.rsvd_size = 256, \
		.cfg_size = 256, \
		.desc_size = 784, \
		.mmu_info = { \
			.vamax_size = 4, \
			.rsvd_size = 12, \
			.pd_size = 4 * 64, \
		}, \
	}

#define GNA_GEN1_FEATURES \
	GNA_FEATURES, \
	.max_layer_count = 1024

#define GNA_GEN2_FEATURES \
	GNA_FEATURES, \
	.max_layer_count = 4096

static const struct gna_drv_info cnl_drv_info = {
	.hwid = GNA_DEV_HWID_CNL,
	GNA_GEN1_FEATURES
};

static const struct gna_drv_info glk_drv_info = {
	.hwid = GNA_DEV_HWID_GLK,
	GNA_GEN1_FEATURES
};

static const struct gna_drv_info ehl_drv_info = {
	.hwid = GNA_DEV_HWID_EHL,
	GNA_GEN1_FEATURES
};

static const struct gna_drv_info icl_drv_info = {
	.hwid = GNA_DEV_HWID_ICL,
	GNA_GEN1_FEATURES
};

static const struct gna_drv_info jsl_drv_info = {
	.hwid = GNA_DEV_HWID_JSL,
	GNA_GEN2_FEATURES
};

static const struct gna_drv_info tgl_drv_info = {
	.hwid = GNA_DEV_HWID_TGL,
	GNA_GEN2_FEATURES
};

#define INTEL_GNA_DEVICE(hwid, info) \
	{ PCI_VDEVICE(INTEL, hwid), (kernel_ulong_t)(info) }

const struct pci_device_id gna_pci_ids[] = {
	INTEL_GNA_DEVICE(GNA_DEV_HWID_CNL, &cnl_drv_info),
	INTEL_GNA_DEVICE(GNA_DEV_HWID_EHL, &ehl_drv_info),
	INTEL_GNA_DEVICE(GNA_DEV_HWID_GLK, &glk_drv_info),
	INTEL_GNA_DEVICE(GNA_DEV_HWID_ICL, &icl_drv_info),
	INTEL_GNA_DEVICE(GNA_DEV_HWID_JSL, &jsl_drv_info),
	INTEL_GNA_DEVICE(GNA_DEV_HWID_TGL, &tgl_drv_info),
	{ }
};

MODULE_DEVICE_TABLE(pci, gna_pci_ids);

static int gna_dev_init(struct gna_private *gna_priv, struct pci_dev *pcidev,
			const struct pci_device_id *pci_id)
{
	u32 bld_reg;
	int ret;

	pci_set_drvdata(pcidev, gna_priv);

	gna_priv->parent = &pcidev->dev;
	gna_priv->pdev = pcidev;
	gna_priv->info = *(struct gna_drv_info *)pci_id->driver_data;
	gna_priv->drv_priv = &gna_drv_priv;

	bld_reg = gna_reg_read(gna_priv->bar0.mem_addr, GNA_MMIO_IBUFFS);
	gna_priv->hw_info.in_buf_s = bld_reg & GENMASK(7, 0);

	if (gna_mmu_alloc(gna_priv)) {
		dev_err(&gna_priv->dev, "gna mmu allocation failed\n");
		ret = -EFAULT;
		goto err_pci_drvdata_unset;

	}
	dev_dbg(&pcidev->dev, "maximum memory size %llu num pd %d\n",
		gna_priv->info.max_hw_mem, gna_priv->info.num_pagetables);
	dev_dbg(&pcidev->dev, "desc rsvd size %d mmu vamax size %d\n",
		gna_priv->info.desc_info.rsvd_size,
		gna_priv->info.desc_info.mmu_info.vamax_size);

	mutex_init(&gna_priv->mmu_lock);
	init_waitqueue_head(&gna_priv->busy_waitq);

	mutex_init(&gna_priv->filelist_lock);
	INIT_LIST_HEAD(&gna_priv->file_list);

	atomic_set(&gna_priv->request_count, 0);

	idr_init(&gna_priv->memory_idr);
	mutex_init(&gna_priv->memidr_lock);

	gna_priv->request_wq = create_singlethread_workqueue("gna_request_wq");
	if (!gna_priv->request_wq) {
		dev_err(&pcidev->dev, "could not create wq for gna device\n");
		ret = -EFAULT;
		goto err_pci_drvdata_unset;
	}
	mutex_init(&gna_priv->reqlist_lock);
	INIT_LIST_HEAD(&gna_priv->request_list);

	return 0;

err_pci_drvdata_unset:
	pci_set_drvdata(pcidev, NULL);

	return ret;
}

/* Reverse gna_dev_init() */
static void gna_dev_deinit(struct gna_private *gna_priv)
{
	flush_workqueue(gna_priv->request_wq);
	destroy_workqueue(gna_priv->request_wq);

	idr_destroy(&gna_priv->memory_idr);
	gna_mmu_free(gna_priv);
	pci_set_drvdata(gna_priv->pdev, NULL);
}

int gna_probe(struct pci_dev *pcidev, const struct pci_device_id *pci_id)
{
	struct gna_private *gna_priv;
	int ret;

	ret = pcim_enable_device(pcidev);
	if (ret) {
		dev_err(&pcidev->dev, "pci device can't be enabled\n");
		goto end;
	}

	ret = pci_request_regions(pcidev, GNA_DRV_NAME);
	if (ret)
		goto end;

	ret = pci_set_dma_mask(pcidev, DMA_BIT_MASK(64));
	if (ret) {
		dev_err(&pcidev->dev, "pci_set_dma_mask returned error %d\n", ret);
		goto err_release_regions;
	}

	pci_set_master(pcidev);

	/* init gna device */
	gna_priv = devm_kzalloc(&pcidev->dev, sizeof(*gna_priv), GFP_KERNEL);
	if (!gna_priv) {
		ret = -ENOMEM;
		goto err_clear_master;
	}

	ret = pci_alloc_irq_vectors(pcidev, 1, 1, PCI_IRQ_ALL_TYPES);
	if (ret < 0)
		goto err_clear_master;

	gna_priv->irq = pci_irq_vector(pcidev, 0);
	if (unlikely(gna_priv->irq < 0)) {
		dev_err(&pcidev->dev, "could not obtain irq number\n");
		ret = -EIO;
		goto err_free_irq_vector;
	}

	ret = request_irq(gna_priv->irq, gna_interrupt,
				   IRQF_SHARED, GNA_DRV_NAME, gna_priv);

	if (ret) {
		dev_err(&pcidev->dev, "could not register for interrupt\n");
		goto err_free_irq_vector;
	}

	dev_dbg(&pcidev->dev, "irq num %d\n", gna_priv->irq);

	/* Map BAR0 */
	gna_priv->bar0.iostart = pci_resource_start(pcidev, 0);
	gna_priv->bar0.iosize = pci_resource_len(pcidev, 0);
	gna_priv->bar0.mem_addr = pcim_iomap(pcidev, 0, 0);
	if (!gna_priv->bar0.mem_addr) {
		dev_err(&pcidev->dev, "could not map BAR 0\n");
		ret = -EINVAL;
		goto err_free_irq;
	}

	dev_dbg(&pcidev->dev, "bar0 io start: 0x%llx\n", (unsigned long long)gna_priv->bar0.iostart);
	dev_dbg(&pcidev->dev, "bar0 io size: %llu\n", (unsigned long long)gna_priv->bar0.iosize);
	dev_dbg(&pcidev->dev, "bar0 memory address: %p\n", gna_priv->bar0.mem_addr);

	ret = gna_dev_init(gna_priv, pcidev, pci_id);
	if (ret) {
		dev_err(&pcidev->dev, "could not initialize gna private structure\n");
		goto err_free_irq;
	}

	return 0;

err_free_irq:
	free_irq(gna_priv->irq, gna_priv);
err_free_irq_vector:
	pci_free_irq_vectors(pcidev);
err_clear_master:
	pci_clear_master(pcidev);
err_release_regions:
	pci_release_regions(pcidev);
end:
	dev_err(&pcidev->dev, "gna probe failed with %d\n", ret);
	return ret;
}

void gna_remove(struct pci_dev *pcidev)
{
	struct gna_private *gna_priv;

	gna_priv = pci_get_drvdata(pcidev);

	free_irq(gna_priv->irq, gna_priv);

	gna_dev_deinit(gna_priv);
	pci_free_irq_vectors(pcidev);

	pci_clear_master(pcidev);
	pci_release_regions(pcidev);
}

static u32 gna_device_type_by_hwid(u32 hwid)
{
	switch (hwid) {
	case GNA_DEV_HWID_CNL:
		return GNA_DEV_TYPE_0_9;
	case GNA_DEV_HWID_GLK:
	case GNA_DEV_HWID_EHL:
	case GNA_DEV_HWID_ICL:
		return GNA_DEV_TYPE_1_0;
	case GNA_DEV_HWID_JSL:
	case GNA_DEV_HWID_TGL:
		return GNA_DEV_TYPE_2_0;
	default:
		return 0;
	}
}

int gna_getparam(struct gna_private *gna_priv, union gna_parameter *param)
{
	switch (param->in.id) {
	case GNA_PARAM_DEVICE_ID:
		param->out.value = gna_priv->info.hwid;
		break;
	case GNA_PARAM_RECOVERY_TIMEOUT:
		param->out.value = recovery_timeout;
		break;
	case GNA_PARAM_INPUT_BUFFER_S:
		param->out.value = gna_priv->hw_info.in_buf_s;
		break;
	case GNA_PARAM_DEVICE_TYPE:
		param->out.value = gna_device_type_by_hwid(gna_priv->info.hwid);
		break;
	default:
		dev_err(&gna_priv->dev, "unknown parameter id %llu\n", param->in.id);
		return -EINVAL;
	}

	return 0;
}
