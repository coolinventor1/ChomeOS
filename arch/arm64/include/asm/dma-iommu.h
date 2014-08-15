#ifndef ASMARM64_DMA_IOMMU_H
#define ASMARM64_DMA_IOMMU_H

#ifdef __KERNEL__

#include <linux/mm_types.h>
#include <linux/scatterlist.h>
#include <linux/dma-debug.h>
#include <linux/kmemcheck.h>
#include <linux/kref.h>
#include <linux/iommu-helper.h>

struct dma_iommu_mapping *
arm64_iommu_create_mapping(struct bus_type *bus, dma_addr_t base, size_t size);

void arm64_iommu_release_mapping(struct dma_iommu_mapping *mapping);

int arm64_iommu_attach_device(struct device *dev,
					struct dma_iommu_mapping *mapping);
void arm64_iommu_detach_device(struct device *dev);

#endif /* __KERNEL__ */
#endif
