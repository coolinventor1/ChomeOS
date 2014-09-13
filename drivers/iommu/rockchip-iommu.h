/*
 * Data structure definition for Rockchip IOMMU driver
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */
#ifndef __ROCKCHIP_IOMMU_H
#define __ROCKCHIP_IOMMU_HH

#include <linux/kernel.h>
#include <linux/spinlock.h>
#include <linux/device.h>
#include <linux/of_iommu.h>

struct rk_iommu {
	struct device *dev;
	void __iomem *base;
	int irq;
	spinlock_t lock;
	struct iommu iommu_wrapper;
	struct list_head node; /* entry in rk_iommu_domain.iommus */
};

#define IOVA_START 0x10000000
#define IOVM_SIZE (SZ_1G - SZ_4K) /* last 4K is for error values */

#ifdef CONFIG_ROCKCHIP_IOMMU
/**
 * rockchip_iommu_tlb_invalidate() - flush all TLB entry in iommu
 * @owner: The device whose IOMMU.
 *
 * This function flush all TLB entry in iommu
 */
void rockchip_iommu_tlb_invalidate(struct device *owner);

#else /* CONFIG_ROCKCHIP_IOMMU */
static inline void rockchip_iommu_tlb_invalidate(struct device *owner)
{
	return false;
}

#endif

#endif /* ROCKCHIP_IOMMU_H */
