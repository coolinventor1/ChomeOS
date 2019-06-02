// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2018 MediaTek Inc.
 *
 * Author: Frederic Chen <frederic.chen@mediatek.com>
 *
 */

#include <asm/cacheflush.h>
#include <linux/iommu.h>
#include <linux/module.h>
#include <linux/of_address.h>
#include <linux/of_fdt.h>
#include <linux/of_reserved_mem.h>
#include <linux/platform_data/mtk_scp.h>
#include <linux/platform_device.h>
#include <linux/slab.h>
#include <media/videobuf2-dma-contig.h>
#include "mtk_dip-smem.h"
#include "mtk_dip-hw.h"

struct dma_coherent_mem {
	void		*virt_base;
	dma_addr_t	device_base;
	unsigned long	pfn_base;
	int		size;
	int		flags;
	unsigned long	*bitmap;
	spinlock_t	spinlock; /* protect dma_coherent_mem member */
	bool		use_dev_dma_pfn_offset;
};

static struct dma_coherent_mem *dev_get_coherent_memory(struct device *dev)
{
	if (dev && dev->dma_mem)
		return dev->dma_mem;
	return NULL;
}

phys_addr_t mtk_dip_smem_iova_to_phys(struct mtk_dip_smem_dev *smem_dev,
				      dma_addr_t iova)
{
		struct iommu_domain *smem_dom;
		phys_addr_t addr;
		phys_addr_t limit;

		if (!smem_dev)
			return 0;

		smem_dom = iommu_get_domain_for_dev(&smem_dev->dev);

		if (!smem_dom)
			return 0;

		addr = iommu_iova_to_phys(smem_dom, iova);

		limit = smem_dev->smem_base + smem_dev->smem_size;

		if (addr < smem_dev->smem_base || addr >= limit) {
			dev_err(&smem_dev->dev,
				"Unexpected scp_daddr %pa (must >= %pa and <%pa)\n",
				&addr, &smem_dev->smem_base, &limit);
			return 0;
		}
		dev_dbg(&smem_dev->dev, "Pa verifcation pass: %pa(>=%pa, <%pa)\n",
			&addr, &smem_dev->smem_base, &limit);
		return addr;
}

/********************************************
 * MTK DIP SMEM DMA ops *
 ********************************************/
static int mtk_dip_smem_get_sgtable(struct device *dev,
				    struct sg_table *sgt,
				    void *cpu_addr,
				    dma_addr_t dma_addr,
				    size_t size, unsigned long attrs)
{
	struct mtk_dip_smem_dev *smem_dev = dev_get_drvdata(dev);
	phys_addr_t paddr = mtk_dip_smem_iova_to_phys(smem_dev, dma_addr);
	unsigned long long offset_p = (unsigned long long)paddr -
				      (unsigned long long)smem_dev->smem_base;
	int page_start = offset_p >> PAGE_SHIFT;
	size_t size_align = round_up(size, PAGE_SIZE);
	int n_pages_align = size_align >> PAGE_SHIFT;

	dev_dbg(dev, "%s: d_addr(%pad), v_addr(%p), pa(%pa), s(%zd), p_start(%d), p_pa(%llx), aligned s(%zd), pages(%d)\n",
		__func__,
		&dma_addr, cpu_addr, &paddr, size,
		page_start, page_to_phys(*(smem_dev->smem_pages + page_start)),
		size_align, n_pages_align);

	return sg_alloc_table_from_pages(sgt,
					 smem_dev->smem_pages + page_start,
					 n_pages_align,
					 0, size_align, GFP_KERNEL);
}

static void *mtk_dip_smem_get_cpu_addr(struct mtk_dip_smem_dev *smem_dev,
				       struct scatterlist *sg)
{
	struct device *dev = &smem_dev->dev;
	struct dma_coherent_mem *dma_mem =
		dev_get_coherent_memory(dev);

	phys_addr_t addr = (phys_addr_t)sg_phys(sg);

	if (addr < smem_dev->smem_base ||
	    addr > smem_dev->smem_base + smem_dev->smem_size) {
		dev_err(dev, "%s: Invalid paddr %pa from sg\n",
			__func__, &addr);
		return NULL;
	}

	return dma_mem->virt_base + (addr - smem_dev->smem_base);
}

static void mtk_dip_smem_sync_sg_for_cpu(struct device *dev,
					 struct scatterlist *sgl,
					 int nelems,
					 enum dma_data_direction dir)
{
	struct mtk_dip_smem_dev *smem_dev =
		dev_get_drvdata(dev);
	void *cpu_addr;

	cpu_addr = mtk_dip_smem_get_cpu_addr(smem_dev, sgl);

	dev_dbg(dev, "%s: paddr(%p),vaddr(%p),size(%d)\n",
		__func__, sg_phys(sgl), cpu_addr, sgl->length);

	if (cpu_addr)
		__dma_unmap_area(cpu_addr, sgl->length, dir);
}

static void mtk_dip_smem_sync_sg_for_device(struct device *dev,
					    struct scatterlist *sgl,
					    int nelems,
					    enum dma_data_direction dir)
{
	struct mtk_dip_smem_dev *smem_dev =
			dev_get_drvdata(dev);
	void *cpu_addr;

	cpu_addr = mtk_dip_smem_get_cpu_addr(smem_dev, sgl);

	dev_dbg(dev, "%s: pa(%p),va(%p),size(%d),dir(%d)\n",
		__func__, sg_phys(sgl), cpu_addr, sgl->length, dir);

	if (cpu_addr)
		__dma_map_area(cpu_addr, sgl->length, dir);
}

void mtk_dip_smem_setup_dma_ops(struct mtk_dip_smem_dev *smem_dev)
{
	memcpy((void *)&smem_dev->smem_dma_ops, smem_dev->dev.parent->dma_ops,
	       sizeof(smem_dev->smem_dma_ops));

	smem_dev->smem_dma_ops.get_sgtable =
		mtk_dip_smem_get_sgtable;
	smem_dev->smem_dma_ops.sync_sg_for_device =
		mtk_dip_smem_sync_sg_for_device;
	smem_dev->smem_dma_ops.sync_sg_for_cpu =
		mtk_dip_smem_sync_sg_for_cpu;
	smem_dev->dev.dma_ops = &smem_dev->smem_dma_ops;

	dev_dbg(&smem_dev->dev, "setup smem_dma_ops: %p\n",
		smem_dev->dev.dma_ops);
}

void mtk_dip_smem_alloc_dev_release(struct mtk_dip_smem_dev *smem_dev)
{
	struct device *dev = &smem_dev->dev;

	dma_unmap_sg_attrs(dev, smem_dev->sgt.sgl, smem_dev->sgt.nents,
			   DMA_BIDIRECTIONAL, DMA_ATTR_SKIP_CPU_SYNC);
	sg_free_table(&smem_dev->sgt);
	devm_kfree(dev, smem_dev->smem_pages);
	device_unregister(dev);
}

int mtk_dip_smem_alloc_dev_init(struct mtk_dip_smem_dev *smem_dev,
				struct device *parent)
{
	struct device *dev = &smem_dev->dev;
	phys_addr_t scp_dip_mem_base = scp_get_reserve_mem_phys(SCP_DIP_MEM_ID);
	int total_scp_dip_mem_size = scp_get_reserve_mem_size(SCP_DIP_MEM_ID);
	int i, ret;
	phys_addr_t addr;

	if (!scp_dip_mem_base || !total_scp_dip_mem_size) {
		dev_err(parent,
			"No mem from SCP_DIP_MEM_ID base(%pa) size(%d)\n",
			&scp_dip_mem_base, total_scp_dip_mem_size);
		return -EPROBE_DEFER;
	}

	if (DIP_V4l2_META_BUF_OFFSET >= total_scp_dip_mem_size) {
		dev_err(parent,
			"Mem space not enough, offset(%d), size(%d)\n",
			DIP_V4l2_META_BUF_OFFSET, total_scp_dip_mem_size);
		return -EPROBE_DEFER;
	}

	dev->parent = parent;
	dev->iommu_group = parent->iommu_group;
	dev_set_name(&smem_dev->dev, "dip-smem");
	set_dma_ops(dev, get_dma_ops(parent));

	ret = dma_set_coherent_mask(dev, DMA_BIT_MASK(32));
	if (ret)
		dev_warn(dev, "No sdma_set_coherent_mask failed ret(%d)\n",
			 ret);

	ret = device_register(dev);
	if (ret) {
		dev_err(parent, "Failed to register smem device, ret(%d)\n",
			ret);
		return -EPROBE_DEFER;
	}

	dev_set_drvdata(dev, smem_dev);
	vb2_dma_contig_set_max_seg_size(dev, DMA_BIT_MASK(32));

	smem_dev->smem_base =
		round_up(scp_dip_mem_base + DIP_V4l2_META_BUF_OFFSET,
			 PAGE_SIZE);
	smem_dev->smem_size =
		round_down(scp_dip_mem_base + total_scp_dip_mem_size -
			   smem_dev->smem_base, PAGE_SIZE);
	smem_dev->num_smem_pages = smem_dev->smem_size >> PAGE_SHIFT;
	smem_dev->smem_pages = devm_kcalloc(dev, smem_dev->num_smem_pages,
					    sizeof(struct page *),
					    GFP_KERNEL);
	if (!smem_dev->smem_pages) {
		ret = -EPROBE_DEFER;
		goto err_device_unregister;
	}

	for (i = 0; i < smem_dev->num_smem_pages; i++)
		smem_dev->smem_pages[i] =
			phys_to_page(smem_dev->smem_base + i * PAGE_SIZE);

	ret = sg_alloc_table_from_pages(&smem_dev->sgt, smem_dev->smem_pages,
					smem_dev->num_smem_pages, 0,
					smem_dev->smem_size, GFP_KERNEL);
	if (ret) {
		dev_err(dev, "failed to get alloc sg table ret(%d)\n", ret);
		ret = -EPROBE_DEFER;
		goto err_free_smem_pages;
	}

	ret = dma_map_sg_attrs(dev, smem_dev->sgt.sgl, smem_dev->sgt.nents,
			       DMA_BIDIRECTIONAL, DMA_ATTR_SKIP_CPU_SYNC);

	if (ret <= 0) {
		dev_err(dev, "failed to get map sg ret(%d)\n", ret);
		ret = -EPROBE_DEFER;
		goto err_free_sg_table;
	}

	smem_dev->smem_dma_base = sg_dma_address(smem_dev->sgt.sgl);
	addr = iommu_iova_to_phys(iommu_get_domain_for_dev(dev),
				  smem_dev->smem_dma_base);
	if (addr != smem_dev->smem_base) {
		dev_err(dev,
			"incorrect pa(%pa) of smem_dma_base, should be %pa\n",
			&addr, &smem_dev->smem_base);
		ret = -EPROBE_DEFER;
		goto err_unmap_sg;
	}

	ret = dma_declare_coherent_memory(dev, smem_dev->smem_base,
					  smem_dev->smem_dma_base,
					  smem_dev->smem_size,
					  DMA_MEMORY_EXCLUSIVE);
	if (ret) {
		dev_err(dev,
			"dma_declare_coherent_memory failed, ret(%d)\n",
			ret);
		ret = -ENOMEM;
		goto err_unmap_sg;
	}

	dev_dbg(dev, "smem_dev setting (%pa,%d,%p,%d)\n",
		&smem_dev->smem_base, smem_dev->smem_size,
		smem_dev->smem_pages, smem_dev->num_smem_pages);

	mtk_dip_smem_setup_dma_ops(smem_dev);

	return 0;

err_unmap_sg:
	dma_unmap_sg_attrs(dev, smem_dev->sgt.sgl, smem_dev->sgt.nents,
			   DMA_BIDIRECTIONAL, DMA_ATTR_SKIP_CPU_SYNC);

err_free_sg_table:
	sg_free_table(&smem_dev->sgt);

err_free_smem_pages:
	devm_kfree(dev, smem_dev->smem_pages);

err_device_unregister:
	device_unregister(dev);

	return ret;
}
