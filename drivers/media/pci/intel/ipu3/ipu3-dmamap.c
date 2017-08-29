/*
 * Copyright (c) 2017 Intel Corporation.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License version
 * 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 */

#include <linux/types.h>
#include <linux/highmem.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/version.h>
#include <linux/vmalloc.h>
#include "ipu3-mmu.h"

/*
 * Based on arch/arm64/mm/dma-mapping.c, with simplifications possible due
 * to driver-specific character of this file.
 */

static int dma_direction_to_prot(enum dma_data_direction dir, bool coherent)
{
	int prot = coherent ? IOMMU_CACHE : 0;

	switch (dir) {
	case DMA_BIDIRECTIONAL:
		return prot | IOMMU_READ | IOMMU_WRITE;
	case DMA_TO_DEVICE:
		return prot | IOMMU_READ;
	case DMA_FROM_DEVICE:
		return prot | IOMMU_WRITE;
	default:
		return 0;
	}
}

static struct page **ipu3_dmamap_alloc_buffer(struct device *dev, size_t size,
					      gfp_t gfp)
{
	struct page **pages;
	int count = size >> PAGE_SHIFT;
	int i = 0;

	/* Allocate mem for array of page ptrs */
	pages = kvmalloc_array(count, sizeof(struct page *), GFP_KERNEL);

	if (!pages)
		return NULL;

	gfp |= __GFP_NOWARN;

	while (count) {
		int j, order = __fls(count);

		pages[i] = alloc_pages(gfp | __GFP_ZERO, order);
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

/*
 * Free a buffer allocated by ipu3_dmamap_alloc_buffer()
 */
static int ipu3_dmamap_free_buffer(struct device *dev, struct page **pages,
				   size_t size)
{
	int count = size >> PAGE_SHIFT;
	int i;

	for (i = 0; i < count; i++) {
		if (pages[i])
			__free_pages(pages[i], 0);
	}

	kvfree(pages);
	return 0;
}

/**
 * ipu3_dmamap_alloc - allocate and map a buffer into KVA
 * @dev: struct device pointer
 * @size: size of buffer in bytes
 * @gfp: specify the get free page type
 *
 * Return KVA on success or NULL on failure
 */
void *ipu3_dmamap_alloc(struct device *dev, size_t size,
			dma_addr_t *dma_handle, struct vm_struct **vma,
			gfp_t gfp)
{
	struct ipu3_mmu *mmu = to_ipu3_mmu(dev);
	struct page **pages;
	struct iova *iova;
	struct vm_struct *area;
	int i;
	int rval;

	if (WARN(!dev, "cannot create IOMMU mapping for unknown device\n"))
		return NULL;

	size = PAGE_ALIGN(size);

	dev_dbg(dev, "%s: allocating %zu\n", __func__, size);

	iova = alloc_iova(&mmu->iova_domain, size >> PAGE_SHIFT,
			dma_get_mask(dev) >> PAGE_SHIFT, 0);
	if (!iova)
		return NULL;

	pages = ipu3_dmamap_alloc_buffer(dev, size, gfp);
	if (!pages)
		goto out_free_iova;

	/* Call IOMMU driver to setup pgt */
	for (i = 0; iova->pfn_lo + i <= iova->pfn_hi; i++) {
		rval = iommu_map(&mmu->domain->domain,
				 (iova->pfn_lo + i) << PAGE_SHIFT,
				 page_to_phys(pages[i]), PAGE_SIZE, 0);
		if (rval)
			goto out_unmap;
	}
	/* Now grab a virtual region */
	area = __get_vm_area(size, VM_USERMAP, VMALLOC_START, VMALLOC_END);
	if (!area)
		goto out_unmap;

	area->pages = pages;
	/* And map it in KVA */
	if (map_vm_area(area, PAGE_KERNEL, pages))
		goto out_vunmap;

	*dma_handle = iova->pfn_lo << PAGE_SHIFT;
	*vma = area;

	dev_dbg(dev, "%s: allocated %zu @ IOVA %pad @ VA %p\n",
		__func__, size, dma_handle, area->addr);

	return area->addr;

out_vunmap:
	vunmap(area->addr);

out_unmap:
	ipu3_dmamap_free_buffer(dev, pages, size);
	for (i--; i >= 0; i--) {
		iommu_unmap(&mmu->domain->domain,
			    (iova->pfn_lo + i) << PAGE_SHIFT,
			    PAGE_SIZE);
	}
	*vma = NULL;

out_free_iova:
	__free_iova(&mmu->iova_domain, iova);

	return NULL;
}
EXPORT_SYMBOL_GPL(ipu3_dmamap_alloc);

/*
 * Counterpart of ipu3_dmamap_alloc
 */
void ipu3_dmamap_free(struct device *dev, size_t size, void *vaddr,
		      dma_addr_t dma_handle, struct vm_struct *area)
{
	struct ipu3_mmu *mmu = to_ipu3_mmu(dev);
	struct iova *iova = find_iova(&mmu->iova_domain,
				      dma_handle >> PAGE_SHIFT);

	if (WARN_ON(!area) || WARN_ON(!iova))
		return;

	if (WARN_ON(!area->pages))
		return;

	size = PAGE_ALIGN(size);

	dev_dbg(dev, "%s: freeing %zu @ IOVA %pad @ VA %p\n",
		__func__, size, &dma_handle, vaddr);

	iommu_unmap(&mmu->domain->domain, iova->pfn_lo << PAGE_SHIFT,
		(iova->pfn_hi - iova->pfn_lo + 1) << PAGE_SHIFT);

	__free_iova(&mmu->iova_domain, iova);

	ipu3_dmamap_free_buffer(dev, area->pages, size);

	vunmap(vaddr);
}
EXPORT_SYMBOL_GPL(ipu3_dmamap_free);

void ipu3_dmamap_unmap_sg(struct device *dev, struct scatterlist *sglist,
				 int nents, enum dma_data_direction dir)
{
	struct ipu3_mmu *mmu = to_ipu3_mmu(dev);
	struct iova *iova = find_iova(&mmu->iova_domain,
					sg_dma_address(sglist) >> PAGE_SHIFT);

	if (!nents || WARN_ON(!iova))
		return;

	iommu_unmap(&mmu->domain->domain, iova->pfn_lo << PAGE_SHIFT,
			(iova->pfn_hi - iova->pfn_lo + 1) << PAGE_SHIFT);

	__free_iova(&mmu->iova_domain, iova);
}
EXPORT_SYMBOL_GPL(ipu3_dmamap_unmap_sg);

int ipu3_dmamap_map_sg(struct device *dev, struct scatterlist *sglist,
			      int nents, enum dma_data_direction dir)
{
	struct ipu3_mmu *mmu = to_ipu3_mmu(dev);
	struct scatterlist *sg;
	struct iova *iova;
	size_t size = 0;
	uint32_t iova_addr;
	int i;

	for_each_sg(sglist, sg, nents, i)
		size += PAGE_ALIGN(sg->length) >> PAGE_SHIFT;

	dev_dbg(dev, "dmamap: mapping sg %d entries, %zu pages\n", nents, size);

	iova = alloc_iova(&mmu->iova_domain, size,
			  dma_get_mask(dev) >> PAGE_SHIFT, 0);
	if (!iova)
		return 0;

	dev_dbg(dev, "dmamap: iova low pfn %lu, high pfn %lu\n", iova->pfn_lo,
		iova->pfn_hi);

	iova_addr = iova->pfn_lo;

	for_each_sg(sglist, sg, nents, i) {
		int rval;

		dev_dbg(dev,
			"dmamap: entry %d: iova 0x%8.8x, phys 0x%16.16llx\n",
			i, iova_addr << PAGE_SHIFT, page_to_phys(sg_page(sg)));
		rval = iommu_map(&mmu->domain->domain, iova_addr << PAGE_SHIFT,
				 page_to_phys(sg_page(sg)),
				 PAGE_ALIGN(sg->length),
				 dma_direction_to_prot(dir, true));
		if (rval)
			goto out_fail;
		sg_dma_address(sg) = iova_addr << PAGE_SHIFT;
#ifdef CONFIG_NEED_SG_DMA_LENGTH
		sg_dma_len(sg) = sg->length;
#endif /* CONFIG_NEED_SG_DMA_LENGTH */

		iova_addr += PAGE_ALIGN(sg->length) >> PAGE_SHIFT;
	}

	return nents;

out_fail:
	ipu3_dmamap_unmap_sg(dev, sglist, i, dir);

	return 0;
}
EXPORT_SYMBOL_GPL(ipu3_dmamap_map_sg);
