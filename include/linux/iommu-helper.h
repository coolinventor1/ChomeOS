#ifndef _LINUX_IOMMU_HELPER_H
#define _LINUX_IOMMU_HELPER_H

#include <linux/kernel.h>
#include <linux/dma-attrs.h>

#ifdef CONFIG_DMA_USE_IOMMU_HELPER_MAPPING
#include <linux/mm_types.h>
#include <linux/dma-debug.h>
#include <linux/kmemcheck.h>
#include <linux/kref.h>
#include <linux/dma-mapping.h>

struct dma_iommu_mapping {
	/* iommu specific data */
	struct iommu_domain	*domain;

	unsigned long		**bitmaps;	/* array of bitmaps */
	unsigned int		nr_bitmaps;	/* nr of elements in array */
	unsigned int		extensions;
	size_t			bitmap_size;	/* size of a single bitmap */
	size_t			bits;		/* per bitmap */
	dma_addr_t		base;

	spinlock_t		lock;
	struct kref		kref;
};

extern dma_addr_t iommu_helper_create_mapping(struct device *dev, struct page **pages,
					size_t size);

extern int iommu_helper_remove_mapping(struct device *dev, dma_addr_t iova,
				size_t size);

extern dma_addr_t iommu_helper_map_page(struct device *dev, struct page *page,
		unsigned long offset, size_t size, enum dma_data_direction dir);

extern void iommu_helper_unmap_page(struct device *dev, dma_addr_t handle,
		size_t size, enum dma_data_direction dir);

extern int iommu_helper_map_sg(struct device *dev, struct scatterlist *sg, int nents,
		     enum dma_data_direction dir, struct dma_attrs *attrs);

extern void iommu_helper_unmap_sg(struct device *dev, struct scatterlist *sg,
		int nents, enum dma_data_direction dir,
		struct dma_attrs *attrs);

extern struct page **iommu_helper_alloc_buffer(struct device *dev, size_t size,
					  gfp_t gfp, struct dma_attrs *attrs,
			void (*arch_clear_buffer_cb)(struct page*, size_t));

extern int iommu_helper_free_buffer(struct device *dev, struct page **pages,
			       size_t size, struct dma_attrs *attrs);

extern void iommu_helper_detach_device(struct device *dev);

extern int iommu_helper_attach_device(struct device *dev,
			    struct dma_iommu_mapping *mapping);

extern struct dma_iommu_mapping *
iommu_helper_init_mapping(struct bus_type *bus, dma_addr_t base, size_t size);

extern void iommu_helper_release_mapping(struct dma_iommu_mapping *mapping);
#define to_dma_iommu_mapping(dev) ((dev)->mapping)
#endif

static inline unsigned long iommu_device_max_index(unsigned long size,
						   unsigned long offset,
						   u64 dma_mask)
{
	if (size + offset > dma_mask)
		return dma_mask - offset + 1;
	else
		return size;
}

extern int iommu_is_span_boundary(unsigned int index, unsigned int nr,
				  unsigned long shift,
				  unsigned long boundary_size);
extern unsigned long iommu_area_alloc(unsigned long *map, unsigned long size,
				      unsigned long start, unsigned int nr,
				      unsigned long shift,
				      unsigned long boundary_size,
				      unsigned long align_mask);

static inline unsigned long iommu_num_pages(unsigned long addr,
					    unsigned long len,
					    unsigned long io_page_size)
{
	unsigned long size = (addr & (io_page_size - 1)) + len;

	return DIV_ROUND_UP(size, io_page_size);
}

#endif
