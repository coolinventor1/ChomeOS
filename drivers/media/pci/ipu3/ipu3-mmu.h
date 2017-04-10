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

#ifndef __IPU3_MMU_H
#define __IPU3_MMU_H

#include <linux/iova.h>
#include <linux/iommu.h>

#define to_ipu3_mmu(dev)		dev_get_drvdata(dev)

#define IPU3_MMU_NAME			"ipu3-mmu"
#define IPU3_MMU_BUS_NAME		"ipu3-bus"

#define IPU3_MMU_ADDRESS_BITS		32

#define IPU3_MMU_PAGE_SHIFT		12
#define IPU3_MMU_PAGE_SIZE		(1U << IPU3_MMU_PAGE_SHIFT)
#define IPU3_MMU_PAGE_MASK		(~(IPU3_MMU_PAGE_SIZE - 1))

#define IPU3_MMU_L1PT_SHIFT		22
#define IPU3_MMU_L1PT_MASK		(~((1U << IPU3_MMU_L1PT_SHIFT) - 1))
#define IPU3_MMU_L1PT_PTES		1024

#define IPU3_MMU_L2PT_SHIFT		12
#define IPU3_MMU_L2PT_MASK		(~(IPU3_MMU_L1PT_MASK | \
					 (~(IPU3_MMU_PAGE_MASK))))
#define IPU3_MMU_L2PT_PTES		1024

#define IMGU_REG_BASE			0x4000
#define REG_TLB_INVALIDATE		(IMGU_REG_BASE + 0x300)
#define TLB_INVALIDATE			1
#define REG_L1_PHYS			(IMGU_REG_BASE + 0x304) /* 27-bit pfn */

#define TBL_VIRT_ADDR(a)		phys_to_virt(TBL_PHYS_ADDR(a))
#define TBL_PHYS_ADDR(a)		((phys_addr_t)(a) << \
						IPU3_MMU_PAGE_SHIFT)

struct ipu3_mmu_domain {
	struct ipu3_mmu *mmu;
	struct iommu_domain domain;
	spinlock_t lock;
	unsigned int users;

	uint32_t __iomem *pgtbl;
	uint32_t dummy_l2_tbl;
	uint32_t dummy_page;
};

struct ipu3_mmu {
	struct device *dev;
	struct iommu_domain *domain;
	struct iova_domain iova_domain;
	phys_addr_t pgtbl;
	u64 dma_mask;
	void __iomem *base;
};

void ipu3_mmu_dump_page_table(struct ipu3_mmu *mmu);
int ipu3_mmu_init(struct ipu3_mmu *mmu, void __iomem *base, struct device *dev);
void ipu3_mmu_exit(struct ipu3_mmu *mmu);

#endif
