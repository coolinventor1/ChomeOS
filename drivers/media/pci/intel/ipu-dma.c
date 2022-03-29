// SPDX-License-Identifier: GPL-2.0
// Copyright (C) 2013 - 2021 Intel Corporation

#include <asm/cacheflush.h>

#include <linux/slab.h>
#include <linux/device.h>
#include <linux/dma-mapping.h>
#include <linux/gfp.h>
#include <linux/highmem.h>
#include <linux/iova.h>
#include <linux/module.h>
#include <linux/scatterlist.h>
#include <linux/version.h>
#include <linux/vmalloc.h>
#include <linux/dma-map-ops.h>

#include "ipu-dma.h"
#include "ipu-bus.h"
#include "ipu-mmu.h"

struct vm_info {
	struct list_head list;
	struct page **pages;
	dma_addr_t *pci_dma_addrs;
	dma_addr_t ipu_iova;
	void *vaddr;
	unsigned long size;
};

static struct vm_info *get_vm_info(struct ipu_mmu *mmu, dma_addr_t iova)
{
	struct vm_info *info, *save;

	pr_info("%s iova 0x%lx\n", __func__, iova);
	list_for_each_entry_safe(info, save, &mmu->vma_list, list) {
		if (iova >= info->ipu_iova &&
		    iova < (info->ipu_iova + info->size))
			return info;
	}

	pr_err("get_vm_info failed.\n");
	return NULL;
}

/* Begin of things adapted from arch/arm/mm/dma-mapping.c */
static void __dma_clear_buffer(struct page *page, size_t size,
			       unsigned long attrs)
{
	/*
	 * Ensure that the allocated pages are zeroed, and that any data
	 * lurking in the kernel direct-mapped region is invalidated.
	 */
	void *ptr = page_address(page);

	pr_info("%s\n", __func__);

	memset(ptr, 0, size);
	if ((attrs & DMA_ATTR_SKIP_CPU_SYNC) == 0)
		clflush_cache_range(ptr, size);
}

static struct page **__dma_alloc_buffer(struct device *dev, size_t size,
					gfp_t gfp,
					unsigned long attrs)
{
	struct page **pages;
	int count = size >> PAGE_SHIFT;
	int array_size = count * sizeof(struct page *);
	int i = 0;

	dev_info(dev, "%s\n", __func__);
	pages = kvzalloc(array_size, GFP_KERNEL);
	if (!pages)
		return NULL;

	gfp |= __GFP_NOWARN;

	while (count) {
		int j, order = __fls(count);

		pages[i] = alloc_pages(gfp, order);
		while (!pages[i] && order)
			pages[i] = alloc_pages(gfp, --order);
		if (!pages[i])
			goto error;

		if (order) {
			split_page(pages[i], order);
			j = 1 << order;
			while (--j)
				pages[i + j] = pages[i] + j;
		}

		__dma_clear_buffer(pages[i], PAGE_SIZE << order, attrs);
		i += 1 << order;
		count -= 1 << order;
	}

	return pages;
error:
	while (i--)
		if (pages[i])
			__free_pages(pages[i], 0);
	kvfree(pages);
	return NULL;
}

static int __dma_free_buffer(struct device *dev, struct page **pages,
			     size_t size,
			     unsigned long attrs)
{
	int count = size >> PAGE_SHIFT;
	int i;

	dev_info(dev, "%s\n", __func__);
	for (i = 0; i < count; i++) {
		if (pages[i]) {
			__dma_clear_buffer(pages[i], PAGE_SIZE, attrs);
			__free_pages(pages[i], 0);
		}
	}

	kvfree(pages);
	return 0;
}

static dma_addr_t *__alloc_pci_dma_addrs(struct device *dev, size_t size)
{
	dma_addr_t *pci_dma_addrs;
	int count = size >> PAGE_SHIFT;
	int array_size = count * sizeof(dma_addr_t);

	dev_info(dev, "%s\n", __func__);
	pci_dma_addrs = kvzalloc(array_size, GFP_KERNEL);
	if (!pci_dma_addrs)
		return NULL;

	return pci_dma_addrs;
}

static void __pci_dma_unmap(struct pci_dev *pdev, dma_addr_t *pci_dma_addrs,
			    size_t size, unsigned long attrs)
{
	int count = size >> PAGE_SHIFT;
	int i;

	pr_info("%s\n", __func__);
	for (i = 0; i < count; i++) {
		if (!pci_dma_addrs[i])
			break;
		dma_unmap_page_attrs(&pdev->dev, pci_dma_addrs[i], PAGE_SIZE,
				     DMA_BIDIRECTIONAL, attrs);
	}

	kvfree(pci_dma_addrs);
}

/* End of things adapted from arch/arm/mm/dma-mapping.c */

static void ipu_dma_sync_single_for_cpu(struct device *dev,
					dma_addr_t dma_handle,
					size_t size,
					enum dma_data_direction dir)
{
	void *vaddr;
	u32 offset;
	struct vm_info *info;
	struct ipu_mmu *mmu = to_ipu_bus_device(dev)->mmu;
#if 0
	struct pci_dev *pdev = to_ipu_bus_device(dev)->isp->pdev;
	dma_addr_t pci_dma_addr = ipu_mmu_iova_to_phys(mmu->dmap->mmu_info,
						       dma_handle);
#endif
	dev_info(dev, "%s for pci_dma 0x%lx\n", __func__, dma_handle);
	info = get_vm_info(mmu, dma_handle);
	if (WARN_ON(!info))
		return;

	offset = dma_handle - info->ipu_iova;
	if (WARN_ON(size > (info->size - offset)))
		return;

	vaddr = info->vaddr + offset;
	dev_info(dev, "%s flush virt 0x%px\n", __func__, vaddr);
	clflush_cache_range(vaddr, size);
	//dma_sync_single_for_cpu(&pdev->dev, pci_dma_addr, size, dir);
}

static void ipu_dma_sync_sg_for_cpu(struct device *dev,
				    struct scatterlist *sglist,
				    int nents, enum dma_data_direction dir)
{
	struct ipu_mmu *mmu = to_ipu_bus_device(dev)->mmu;
	struct scatterlist *sg;
	dma_addr_t pci_dma_addr;
	int i;

	dev_info(dev, "%s for sglist 0x%px\n", __func__, sglist);
	for_each_sg(sglist, sg, nents, i) {
		pci_dma_addr = ipu_mmu_iova_to_phys(mmu->dmap->mmu_info,
						    sg_dma_address(sg));
		dev_info(dev, "%s: ipu_dma 0x%lx pci_dma 0x%lx nents %d/%d\n",
			 __func__, sg_dma_address(sg), pci_dma_addr, i, nents);
		clflush_cache_range(page_to_virt(sg_page(sg)), sg->length);
	}

	//dma_sync_sg_for_cpu(&pdev->dev, sglist, nents, dir);
}

static void *ipu_dma_alloc(struct device *dev, size_t size,
			   dma_addr_t *dma_handle, gfp_t gfp,
			   unsigned long attrs)
{
	struct ipu_mmu *mmu = to_ipu_bus_device(dev)->mmu;
	struct pci_dev *pdev = to_ipu_bus_device(dev)->isp->pdev;
	struct page **pages;
	dma_addr_t *pci_dma_addrs;
	struct iova *iova;
	struct vm_info *info;
	int i;
	int rval;
	unsigned long count;

	dev_info(dev, "%s size = 0x%zx\n", __func__, size);

	info = kzalloc(sizeof(*info), GFP_KERNEL);
	if (!info)
		return NULL;

	size = PAGE_ALIGN(size);
	count = size >> PAGE_SHIFT;

	iova = alloc_iova(&mmu->dmap->iovad, count,
			  dma_get_mask(dev) >> PAGE_SHIFT, 0);
	if (!iova)
		goto out_kfree;

	pages = __dma_alloc_buffer(dev, size, gfp, attrs);
	if (!pages)
		goto out_free_iova;

	pci_dma_addrs = __alloc_pci_dma_addrs(dev, size);
	if (!pci_dma_addrs) {
		dev_err(dev, "__alloc_pci_dma_addrs() failed\n");
		goto out_free_dma;
	}

	for (i = 0; iova->pfn_lo + i <= iova->pfn_hi; i++) {
		pci_dma_addrs[i] = dma_map_page_attrs(&pdev->dev, pages[i], 0,
						      PAGE_SIZE, DMA_BIDIRECTIONAL,
						      attrs);
		if (dma_mapping_error(&pdev->dev, pci_dma_addrs[i])) {
			dev_err(dev, "pci_dma_mapping for size %zu failed",
				size);
			goto out_free_pci_dma_addrs;
		}
	}

	for (i = 0; iova->pfn_lo + i <= iova->pfn_hi; i++) {
		rval = ipu_mmu_map(mmu->dmap->mmu_info,
				   (iova->pfn_lo + i) << PAGE_SHIFT,
				   pci_dma_addrs[i], PAGE_SIZE);
		if (rval)
			goto out_unmap;
	}

	info->vaddr = vmap(pages, count, VM_USERMAP, PAGE_KERNEL);
	if (!info->vaddr)
		goto out_unmap;

	*dma_handle = iova->pfn_lo << PAGE_SHIFT;
	dev_info(dev, "%s ipu dma_handle = 0x%lx vaddr = 0x%px\n", __func__,
		 *dma_handle, info->vaddr);

	info->pages = pages;
	info->pci_dma_addrs = pci_dma_addrs;
	info->ipu_iova = *dma_handle;
	info->size = size;
	list_add(&info->list, &mmu->vma_list);

	return info->vaddr;

out_unmap:
	for (i--; i >= 0; i--) {
		ipu_mmu_unmap(mmu->dmap->mmu_info,
			      (iova->pfn_lo + i) << PAGE_SHIFT, PAGE_SIZE);
	}

out_free_pci_dma_addrs:
	for (i--; i >= 0; i--) {
		pci_unmap_page(pdev, pci_dma_addrs[i], PAGE_SIZE,
			       DMA_BIDIRECTIONAL);
	}

out_free_dma:
	__dma_free_buffer(dev, pages, size, attrs);

out_free_iova:
	__free_iova(&mmu->dmap->iovad, iova);
out_kfree:
	kfree(info);

	return NULL;
}

static void ipu_dma_free(struct device *dev, size_t size, void *vaddr,
			 dma_addr_t dma_handle,
			 unsigned long attrs)
{
	struct ipu_mmu *mmu = to_ipu_bus_device(dev)->mmu;
	struct pci_dev *pdev = to_ipu_bus_device(dev)->isp->pdev;
	struct page **pages;
	struct vm_info *info;
	struct iova *iova = find_iova(&mmu->dmap->iovad,
				      dma_handle >> PAGE_SHIFT);

	dev_info(dev, "%s\n", __func__);
	if (WARN_ON(!iova))
		return;

	info = get_vm_info(mmu, dma_handle);
	if (WARN_ON(!info))
		return;

	if (WARN_ON(!info->vaddr))
		return;

	if (WARN_ON(!info->pages))
		return;

	if (WARN_ON(!info->pci_dma_addrs))
		return;

	list_del(&info->list);

	size = PAGE_ALIGN(size);

	pages = info->pages;

	vunmap(vaddr);

	ipu_mmu_unmap(mmu->dmap->mmu_info, iova->pfn_lo << PAGE_SHIFT,
		      (iova->pfn_hi - iova->pfn_lo + 1) << PAGE_SHIFT);

	__pci_dma_unmap(pdev, info->pci_dma_addrs, size, attrs);

	__dma_free_buffer(dev, pages, size, attrs);

	mmu->tlb_invalidate(mmu);

	__free_iova(&mmu->dmap->iovad, iova);

	kfree(info);
}

static int ipu_dma_mmap(struct device *dev, struct vm_area_struct *vma,
			void *addr, dma_addr_t iova, size_t size,
			unsigned long attrs)
{
	struct ipu_mmu *mmu = to_ipu_bus_device(dev)->mmu;
	struct vm_info *info;
	size_t count = PAGE_ALIGN(size) >> PAGE_SHIFT;
	size_t i;

	dev_info(dev, "%s\n", __func__);
	info = get_vm_info(mmu, iova);
	if (!info)
		return -EFAULT;

	if (!info->vaddr)
		return -EFAULT;

	if (vma->vm_start & ~PAGE_MASK)
		return -EINVAL;

	if (size > info->size)
		return -EFAULT;

	for (i = 0; i < count; i++)
		vm_insert_page(vma, vma->vm_start + (i << PAGE_SHIFT),
			       info->pages[i]);

	return 0;
}

static void ipu_dma_unmap_sg(struct device *dev,
			     struct scatterlist *sglist,
			     int nents, enum dma_data_direction dir,
			     unsigned long attrs)
{
	int i;
	struct scatterlist *sg;
	dma_addr_t pci_dma_addr;
	struct ipu_mmu *mmu = to_ipu_bus_device(dev)->mmu;
	struct pci_dev *pdev = to_ipu_bus_device(dev)->isp->pdev;
	struct iova *iova = find_iova(&mmu->dmap->iovad,
				      sg_dma_address(sglist) >> PAGE_SHIFT);

	dev_info(dev, "%s for sglist 0x%px with %d nents\n", __func__,
		 sglist, nents);
	if (!nents)
		return;

	if (WARN_ON(!iova))
		return;

	if ((attrs & DMA_ATTR_SKIP_CPU_SYNC) == 0)
		ipu_dma_sync_sg_for_cpu(dev, sglist, nents, DMA_BIDIRECTIONAL);

	/* before ipu mmu unmap, return the pci dma address back to sg */
	for_each_sg(sglist, sg, nents, i) {
		dev_info(dev, "%s ipu_unmap sg[%d] 0x%lx\n", __func__, i,
			 sg_dma_address(sg));
		pci_dma_addr = ipu_mmu_iova_to_phys(mmu->dmap->mmu_info,
						    sg_dma_address(sg));
		dev_info(dev, "%s return 0x%lx back to sg[%d]\n", __func__,
			 pci_dma_addr, i);
		sg_dma_address(sg) = pci_dma_addr;
	}

	ipu_mmu_unmap(mmu->dmap->mmu_info, iova->pfn_lo << PAGE_SHIFT,
		      (iova->pfn_hi - iova->pfn_lo + 1) << PAGE_SHIFT);

	mmu->tlb_invalidate(mmu);

	dma_unmap_sg_attrs(&pdev->dev, sglist, nents, dir, attrs);

	__free_iova(&mmu->dmap->iovad, iova);
}

static int ipu_dma_map_sg(struct device *dev, struct scatterlist *sglist,
			  int nents, enum dma_data_direction dir,
			  unsigned long attrs)
{
	struct ipu_mmu *mmu = to_ipu_bus_device(dev)->mmu;
	struct pci_dev *pdev = to_ipu_bus_device(dev)->isp->pdev;
	struct scatterlist *sg;
	struct iova *iova;
	size_t size = 0;
	u32 iova_addr;
	int i, ret;

	dev_info(dev, "%s for sglist 0x%px\n", __func__, sglist);
	ret = dma_map_sg_attrs(&pdev->dev, sglist, nents, dir, attrs);
	if (ret <= 0) {
		dev_err(dev, "pci_dma_map_sg %d ents failed", nents);
		return 0;
	}

	for_each_sg(sglist, sg, nents, i)
		size += PAGE_ALIGN(sg->length) >> PAGE_SHIFT;

	dev_info(dev, "dmamap: mapping sg %d entries, %zu pages\n", nents, size);

	iova = alloc_iova(&mmu->dmap->iovad, size,
			  dma_get_mask(dev) >> PAGE_SHIFT, 0);
	if (!iova)
		return 0;

	dev_info(dev, "dmamap: iova low pfn %lu, high pfn %lu\n", iova->pfn_lo,
		iova->pfn_hi);

	iova_addr = iova->pfn_lo;

	for_each_sg(sglist, sg, nents, i) {
		int rval;

		dev_info(dev, "mapping entry %d: iova 0x%lx,phy 0x%lx\n",
			i, iova_addr << PAGE_SHIFT,
			(unsigned long long)sg_dma_address(sg));
		rval = ipu_mmu_map(mmu->dmap->mmu_info, iova_addr << PAGE_SHIFT,
				   sg_dma_address(sg),
				   PAGE_ALIGN(sg->length));
		if (rval)
			goto out_fail;
		sg_dma_address(sg) = iova_addr << PAGE_SHIFT;
#ifdef CONFIG_NEED_SG_DMA_LENGTH
		sg_dma_len(sg) = sg->length;
#endif /* CONFIG_NEED_SG_DMA_LENGTH */

		iova_addr += PAGE_ALIGN(sg->length) >> PAGE_SHIFT;
	}

	if ((attrs & DMA_ATTR_SKIP_CPU_SYNC) == 0)
		ipu_dma_sync_sg_for_cpu(dev, sglist, nents, DMA_BIDIRECTIONAL);

	mmu->tlb_invalidate(mmu);

	return nents;

out_fail:
	ipu_dma_unmap_sg(dev, sglist, i, dir, attrs);

	return 0;
}

/*
 * Create scatter-list for the already allocated DMA buffer
 */
static int ipu_dma_get_sgtable(struct device *dev, struct sg_table *sgt,
			       void *cpu_addr, dma_addr_t handle, size_t size,
			       unsigned long attrs)
{
	struct ipu_mmu *mmu = to_ipu_bus_device(dev)->mmu;
	struct vm_info *info;
	int n_pages;
	int ret = 0;

	dev_info(dev, "%s: IPU get sgt table\n", __func__);
	info = get_vm_info(mmu, handle);
	if (!info)
		return -EFAULT;

	if (!info->vaddr)
		return -EFAULT;

	if (WARN_ON(!info->pages))
		return -ENOMEM;

	n_pages = PAGE_ALIGN(size) >> PAGE_SHIFT;

	ret = sg_alloc_table_from_pages(sgt, info->pages, n_pages, 0, size,
					GFP_KERNEL);
	if (ret)
		dev_warn(dev, "IPU get sgt table fail\n");

	return ret;
}

const struct dma_map_ops ipu_dma_ops = {
	.alloc = ipu_dma_alloc,
	.free = ipu_dma_free,
	.mmap = ipu_dma_mmap,
	.map_sg = ipu_dma_map_sg,
	.unmap_sg = ipu_dma_unmap_sg,
	.sync_single_for_cpu = ipu_dma_sync_single_for_cpu,
	.sync_single_for_device = ipu_dma_sync_single_for_cpu,
	.sync_sg_for_cpu = ipu_dma_sync_sg_for_cpu,
	.sync_sg_for_device = ipu_dma_sync_sg_for_cpu,
	.get_sgtable = ipu_dma_get_sgtable,
};
