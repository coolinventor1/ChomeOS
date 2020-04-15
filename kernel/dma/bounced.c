#include <linux/dma-direct.h>
#include <linux/dma-mapping.h>
#include <linux/dma-noncoherent.h>
#include <linux/io.h>
#include <linux/slab.h>

struct dma_bounced_mem {
	void		**orig_addr;
	void		*virt_base;
	dma_addr_t	device_base;
	unsigned long	pages;
	unsigned long	*bitmap;
	spinlock_t	spinlock;
};

void *dma_bounced_get_orig_virt(struct device *dev, dma_addr_t dma_addr)
{
	struct dma_bounced_mem *mem = dev->dma_bounced_mem;
	unsigned long idx = (dma_addr - mem->device_base) >> PAGE_SHIFT;

	return mem->orig_addr[idx];
}

void *dma_bounced_get_virt(struct device *dev, dma_addr_t dma_addr)
{
	struct dma_bounced_mem *mem = dev->dma_bounced_mem;

	return (dma_addr - mem->device_base) + mem->virt_base;
}

void dma_bounced_set_orig_virt(struct device *dev, dma_addr_t dma_addr,
			       void *orig_addr)
{
	struct dma_bounced_mem *mem = dev->dma_bounced_mem;
	unsigned long idx = (dma_addr - mem->device_base) >> PAGE_SHIFT;

	mem->orig_addr[idx] = orig_addr;
}

void dma_bounced_unmap_page(struct device *dev, dma_addr_t dma_addr,
			    size_t size, enum dma_data_direction dir,
			    unsigned long attrs)
{
	struct dma_bounced_mem *mem = dev->dma_bounced_mem;
	void *orig_virt = dma_bounced_get_orig_virt(dev, dma_addr);
	void *bounced_virt = dma_bounced_get_virt(dev, dma_addr);
	int pageno = (dma_addr - mem->device_base) >> PAGE_SHIFT;
	int order = get_order(size);
	unsigned long flags;

	if (!(attrs & DMA_ATTR_SKIP_CPU_SYNC))
		dma_direct_sync_single_for_cpu(dev, dma_addr, size, dir);

	if (dir == DMA_FROM_DEVICE || dir == DMA_BIDIRECTIONAL)
		memcpy(orig_virt, bounced_virt, size);

	dma_bounced_set_orig_virt(dev, dma_addr, NULL);

	spin_lock_irqsave(&mem->spinlock, flags);
	bitmap_release_region(mem->bitmap, pageno, order);
	spin_unlock_irqrestore(&mem->spinlock, flags);
}

static dma_addr_t dma_bounced_map_page(struct device *dev, struct page *page,
				       unsigned long offset, size_t size,
				       enum dma_data_direction dir,
				       unsigned long attrs)
{
	struct dma_bounced_mem *mem = dev->dma_bounced_mem;
	dma_addr_t dma_addr;
	void *orig_virt, *bounced_virt;
	unsigned long flags;
	int pageno;
	int order = get_order(size);

	spin_lock_irqsave(&mem->spinlock, flags);
	pageno = bitmap_find_free_region(mem->bitmap, mem->pages, order);
	spin_unlock_irqrestore(&mem->spinlock, flags);

	if (unlikely(pageno < 0))
		return DMA_MAPPING_ERROR;

	orig_virt = page_to_virt(page) + offset;
	bounced_virt = mem->virt_base + (pageno << PAGE_SHIFT);
	if (dir == DMA_TO_DEVICE || dir == DMA_BIDIRECTIONAL)
		memcpy(bounced_virt, orig_virt, size);

	dma_addr = mem->device_base + (pageno << PAGE_SHIFT);
	if (!dev_is_dma_coherent(dev) && !(attrs & DMA_ATTR_SKIP_CPU_SYNC))
		arch_sync_dma_for_device(dev, dma_to_phys(dev, dma_addr), size,
					 dir);

	dma_bounced_set_orig_virt(dev, dma_addr, orig_virt);

	return dma_addr;
}

void dma_bounced_unmap_sg(struct device *dev, struct scatterlist *sgl,
			  int nents, enum dma_data_direction dir,
			  unsigned long attrs)
{
	struct scatterlist *sg;
	int i;

	for_each_sg(sgl, sg, nents, i) {
		dma_bounced_unmap_page(dev, sg->dma_address, sg_dma_len(sg),
				       dir, attrs);
	}
}

int dma_bounced_map_sg(struct device *dev, struct scatterlist *sgl, int nents,
		       enum dma_data_direction dir, unsigned long attrs)
{
	int i;
	struct scatterlist *sg;

	for_each_sg(sgl, sg, nents, i) {
		sg->dma_address = dma_bounced_map_page(
			dev, sg_page(sg), sg->offset, sg->length, dir, attrs);
		if (sg->dma_address == DMA_MAPPING_ERROR)
			goto out_unmap;
		sg_dma_len(sg) = sg->length;
	}

	return nents;

out_unmap:
	dma_bounced_unmap_sg(dev, sgl, i, dir, attrs | DMA_ATTR_SKIP_CPU_SYNC);
	return 0;
}

void dma_bounced_sync_single_for_cpu(struct device *dev, dma_addr_t dma_addr,
				     size_t size, enum dma_data_direction dir)
{
	void *orig_virt = dma_bounced_get_orig_virt(dev, dma_addr);
	void *bounced_virt = dma_bounced_get_virt(dev, dma_addr);
	phys_addr_t phys = dma_to_phys(dev, dma_addr);

	if (!dev_is_dma_coherent(dev)) {
		arch_sync_dma_for_cpu(dev, phys, size, dir);
		arch_sync_dma_for_cpu_all(dev);
	}

	if (dir == DMA_FROM_DEVICE || dir == DMA_BIDIRECTIONAL)
		memcpy(orig_virt, bounced_virt, size);
}

void dma_bounced_sync_single_for_device(struct device *dev, dma_addr_t dma_addr,
					size_t size,
					enum dma_data_direction dir)
{
	void *orig_virt = dma_bounced_get_orig_virt(dev, dma_addr);
	void *bounced_virt = dma_bounced_get_virt(dev, dma_addr);
	phys_addr_t phys = dma_to_phys(dev, dma_addr);

	if (dir == DMA_TO_DEVICE || dir == DMA_BIDIRECTIONAL)
		memcpy(bounced_virt, orig_virt, size);

	if (!dev_is_dma_coherent(dev))
		arch_sync_dma_for_device(dev, phys, size, dir);
}

void dma_bounced_sync_sg_for_cpu(struct device *dev, struct scatterlist *sgl,
				 int nents, enum dma_data_direction dir)
{
	struct scatterlist *sg;
	int i;

	for_each_sg(sgl, sg, nents, i) {
		dma_bounced_sync_single_for_cpu(dev, sg->dma_address,
						sg->length, dir);
	}
}

void dma_bounced_sync_sg_for_device(struct device *dev, struct scatterlist *sgl,
				    int nents, enum dma_data_direction dir)
{
	struct scatterlist *sg;
	int i;

	for_each_sg(sgl, sg, nents, i) {
		dma_bounced_sync_single_for_device(dev, sg->dma_address,
						   sg->length, dir);
	}
}

size_t dma_bounced_max_mapping_size(struct device *dev)
{
	return dev->dma_bounced_mem->pages << PAGE_SHIFT;
}

const struct dma_map_ops dma_bounced_ops = {
	.alloc			= NULL,
	.free			= NULL,
	.mmap			= dma_common_mmap,
	.get_sgtable		= NULL,
	.map_page		= dma_bounced_map_page,
	.unmap_page		= dma_bounced_unmap_page,
	.map_sg			= dma_bounced_map_sg,
	.unmap_sg		= dma_bounced_unmap_sg,
	.map_resource		= NULL,
	.unmap_resource		= NULL,
	.sync_single_for_cpu	= dma_bounced_sync_single_for_cpu,
	.sync_single_for_device = dma_bounced_sync_single_for_device,
	.sync_sg_for_cpu	= dma_bounced_sync_sg_for_cpu,
	.sync_sg_for_device	= dma_bounced_sync_sg_for_device,
	.cache_sync		= NULL,
	.dma_supported		= dma_direct_supported,
	.get_required_mask	= dma_direct_get_required_mask,
	.max_mapping_size	= dma_bounced_max_mapping_size,
	.get_merge_boundary	= NULL,
};

/*
 * Support for reserved memory regions defined in device tree
 */
#include <linux/of.h>
#include <linux/of_fdt.h>
#include <linux/of_reserved_mem.h>

static int dma_bounced_device_init(struct reserved_mem *rmem,
				   struct device *dev)
{
	struct dma_bounced_mem *mem;
	int bitmap_size, ret = 0;

	mem = kcalloc(1, sizeof(struct dma_bounced_mem), GFP_KERNEL);
	if (!mem) {
		pr_err("DMA bounced: failed to allocate dma_bounced_mem\n");
		ret = -ENOMEM;
		goto out;
	}

	mem->virt_base = memremap(rmem->base, rmem->size, MEMREMAP_WB);
	mem->pages = rmem->size >> PAGE_SHIFT;
	mem->device_base = phys_to_dma(dev, rmem->base);

	mem->orig_addr = kcalloc(mem->pages, sizeof(void *), GFP_KERNEL);
	if (!mem->orig_addr) {
		pr_err("DMA bounced: failed to kmalloc(%d * sizeof(void*))\n",
		       mem->pages);
		ret = -ENOMEM;
		goto out;
	}

	bitmap_size = BITS_TO_LONGS(mem->pages) * sizeof(long);
	mem->bitmap = kcalloc(1, bitmap_size, GFP_KERNEL);
	if (!mem->bitmap) {
		ret = -ENOMEM;
		goto out;
	}

	spin_lock_init(&mem->spinlock);

	dev->dma_bounced_mem = mem;
	set_dma_ops(dev, &dma_bounced_ops);

	return 0;

out:
	kfree(mem->orig_addr);
	kfree(mem);
	if (mem->virt_base)
		memunmap(mem->virt_base);

	return ret;
}

static void dma_bounced_device_release(struct reserved_mem *rmem,
				       struct device *dev)
{
	struct dma_bounced_mem *mem = dev->dma_bounced_mem;

	set_dma_ops(dev, NULL);
	dev->dma_bounced_mem = NULL;

	memunmap(mem->virt_base);

	kfree(mem->orig_addr);
	kfree(mem->bitmap);
	kfree(mem);
}

static const struct reserved_mem_ops rmem_dma_bounced_ops = {
	.device_init	= dma_bounced_device_init,
	.device_release	= dma_bounced_device_release,
};

static int __init dma_bounced_setup(struct reserved_mem *rmem)
{
	unsigned long node = rmem->fdt_node;

	if (of_get_flat_dt_prop(node, "reusable", NULL) ||
	    of_get_flat_dt_prop(node, "linux,cma-default", NULL) ||
	    of_get_flat_dt_prop(node, "linux,dma-default", NULL) ||
	    of_get_flat_dt_prop(node, "no-map", NULL))
		return -EINVAL;

	rmem->ops = &rmem_dma_bounced_ops;
	pr_info("Reserved memory: created DMA bounced memory pool at %pa, size %ld MiB\n",
		&rmem->base, (unsigned long)rmem->size / SZ_1M);
	return 0;
}

RESERVEDMEM_OF_DECLARE(dma, "bounced-dma-pool", dma_bounced_setup);
