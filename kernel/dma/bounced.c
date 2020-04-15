#include <linux/dma-mapping.h>
#include <linux/dma-direct.h>
#include <linux/dma-noncoherent.h>

void *bounced_dma_to_virt(struct device *dev, dma_addr_t dma_handle)
{
	return dev->dma_bounced_buf_base +
	       (u64)(dma_handle - dev->dma_bounced_base);
}

void **bounced_dma_to_orig_virt(struct device *dev, dma_addr_t bounced_dma)
{
	u64 idx = (bounced_dma - dev->dma_bounced_base) >> PAGE_SHIFT;

	if (bounced_dma < dev->dma_bounced_base ||
	    idx >= dev->dma_bounced_buf_size)
		return NULL;

	return &dev->dma_bounced_orig_addr[idx];
}

void *dma_bounced_alloc(struct device *dev, size_t size, dma_addr_t *dma_handle,
			gfp_t gfp, unsigned long attrs)
{
	return dma_alloc_coherent(dev, size, dma_handle, gfp);
}

void dma_bounced_free(struct device *dev, size_t size, void *cpu_addr,
		      dma_addr_t dma_addr, unsigned long attrs)
{
	return dma_free_coherent(dev, size, cpu_addr, dma_addr);
}

int dma_bounced_mmap(struct device *dev, struct vm_area_struct *vma,
		     void *cpu_addr, dma_addr_t dma_addr, size_t size,
		     unsigned long attrs)
{
	return dma_common_mmap(dev, vma, cpu_addr, dma_addr, size, attrs);
}

int dma_bounced_get_sgtable(struct device *dev, struct sg_table *sgt,
			    void *cpu_addr, dma_addr_t dma_addr, size_t size,
			    unsigned long attrs)
{
	return dma_common_get_sgtable(dev, sgt, cpu_addr, dma_addr, size,
				      attrs);
}

static dma_addr_t dma_bounced_map_page(struct device *dev, struct page *page,
				       unsigned long offset, size_t size,
				       enum dma_data_direction dir,
				       unsigned long attrs)
{
	dma_addr_t bounced_dma;
	void *orig_virt = page_to_virt(page) + offset;
	void **orig_virt_ptr, *bounce_buf;

	bounce_buf = dma_alloc_coherent(dev, size, &bounced_dma, GFP_ATOMIC);
	if (unlikely(!bounce_buf))
		return DMA_MAPPING_ERROR;

	if (dir == DMA_TO_DEVICE || dir == DMA_BIDIRECTIONAL)
		memcpy(bounce_buf, orig_virt, size);

	orig_virt_ptr = bounced_dma_to_orig_virt(dev, bounced_dma);
	if (unlikely(!orig_virt_ptr))
		return DMA_MAPPING_ERROR;

	*orig_virt_ptr = orig_virt;

	return bounced_dma;
}

void dma_bounced_unmap_page(struct device *dev, dma_addr_t bounced_dma,
			    size_t size, enum dma_data_direction dir,
			    unsigned long attrs)
{
	void **orig_virt_ptr = bounced_dma_to_orig_virt(dev, bounced_dma);
	void *bounced_virt = bounced_dma_to_virt(dev, bounced_dma);

	if (unlikely(!orig_virt_ptr)) {
		dev_err(dev, "Can't unmap dma addr 0x%llX\n", bounced_dma);
		return;
	}

	if (dir == DMA_FROM_DEVICE || dir == DMA_BIDIRECTIONAL)
		memcpy(*orig_virt_ptr, bounced_virt, size);

	*orig_virt_ptr = NULL;
	dma_free_coherent(dev, size, bounced_virt, bounced_dma);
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
	dma_direct_unmap_sg(dev, sgl, i, dir, attrs | DMA_ATTR_SKIP_CPU_SYNC);
	return 0;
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

void dma_bounced_sync_single_for_cpu(struct device *dev, dma_addr_t bounced_dma,
				     size_t size, enum dma_data_direction dir)
{
	void **orig_virt_ptr = bounced_dma_to_orig_virt(dev, bounced_dma);
	void *bounced_virt = bounced_dma_to_virt(dev, bounced_dma);

	if (unlikely(!orig_virt_ptr)) {
		dev_err(dev, "Can't sync dma addr 0x%llX for cpu\n",
			bounced_dma);
		return;
	}

	if (dir == DMA_FROM_DEVICE || dir == DMA_BIDIRECTIONAL)
		memcpy(*orig_virt_ptr, bounced_virt, size);
}

void dma_bounced_sync_single_for_device(struct device *dev,
					dma_addr_t bounced_dma, size_t size,
					enum dma_data_direction dir)
{
	void **orig_virt_ptr = bounced_dma_to_orig_virt(dev, bounced_dma);
	void *bounced_virt = bounced_dma_to_virt(dev, bounced_dma);

	if (unlikely(!orig_virt_ptr)) {
		dev_err(dev, "Can't sync dma addr 0x%llX for device\n",
			bounced_dma);
		return;
	}

	if (dir == DMA_TO_DEVICE || dir == DMA_BIDIRECTIONAL)
		memcpy(bounced_virt, *orig_virt_ptr, size);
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
	return dev->dma_bounced_buf_size;
}

const struct dma_map_ops dma_bounced_ops = {
	.alloc			= dma_bounced_alloc,
	.free			= dma_bounced_free,
	.mmap			= dma_bounced_mmap,
	.get_sgtable		= dma_bounced_get_sgtable,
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
EXPORT_SYMBOL(dma_bounced_ops);
