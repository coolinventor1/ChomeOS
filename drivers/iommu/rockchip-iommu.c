/*
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#ifdef CONFIG_ROCKCHIP_IOMMU_DEBUG
#define DEBUG
#endif

#include <asm/cacheflush.h>
#include <asm/pgtable.h>
#include <linux/errno.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/iommu.h>
#include <linux/mm.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/slab.h>
#include <linux/spinlock.h>

#include "rockchip-iommu.h"

#define SPAGE_ORDER 12
#define SPAGE_SIZE (1 << SPAGE_ORDER)
#define SPAGE_MASK (~(SPAGE_SIZE - 1))

enum iommu_entry_flags {
	IOMMU_FLAGS_PRESENT = 0x01,
	IOMMU_FLAGS_READ_PERMISSION = 0x02,
	IOMMU_FLAGS_WRITE_PERMISSION = 0x04,
	IOMMU_FLAGS_OVERRIDE_CACHE = 0x8,
	IOMMU_FLAGS_WRITE_CACHEABLE = 0x10,
	IOMMU_FLAGS_WRITE_ALLOCATE = 0x20,
	IOMMU_FLAGS_WRITE_BUFFERABLE = 0x40,
	IOMMU_FLAGS_READ_CACHEABLE = 0x80,
	IOMMU_FLAGS_READ_ALLOCATE = 0x100,
	IOMMU_FLAGS_MASK = 0x1FF,
};

#define DTE_ADDR_RAW_RESET 0xCAFEBABE
#define DET_ADDR_RAW_RESET_RET 0xCAFEB000

#define lv1ent_fault(sent) ((*(sent) & IOMMU_FLAGS_PRESENT) == 0)
#define lv1ent_page(sent) ((*(sent) & IOMMU_FLAGS_PRESENT) == 1)
#define lv2ent_fault(pent) ((*(pent) & IOMMU_FLAGS_PRESENT) == 0)
#define spage_phys(pent) (*(pent) & SPAGE_MASK)
#define spage_offs(iova) ((iova) & 0x0FFF)

#define lv1ent_offset(iova) (((iova)>>22) & 0x03FF)
#define lv2ent_offset(iova) (((iova)>>12) & 0x03FF)

#define NUM_LV1ENTRIES 1024
#define NUM_LV2ENTRIES 1024

#define LV2TABLE_SIZE (NUM_LV2ENTRIES * sizeof(long))

#define lv2table_base(sent) (*(sent) & 0xFFFFFFFE)

#define mk_lv1ent_page(pa) ((pa) | IOMMU_FLAGS_PRESENT)
/*write and read permission for level2 page default*/
#define mk_lv2ent_spage(pa) ((pa) | IOMMU_FLAGS_PRESENT | \
			     IOMMU_FLAGS_READ_PERMISSION | \
			     IOMMU_FLAGS_WRITE_PERMISSION)

#define IOMMU_REG_POLL_COUNT_FAST 1000

/* rk3036:vpu and hevc share ahb interface */
#define BIT_VCODEC_SEL (1<<3)


/**
 * MMU register numbers
 * Used in the register read/write routines.
 * See the hardware documentation for more information about each register
 */
enum iommu_register {
	/**< Current Page Directory Pointer */
	IOMMU_REGISTER_DTE_ADDR = 0x0000,
	/**< Status of the MMU */
	IOMMU_REGISTER_STATUS = 0x0004,
	/**< Command register, used to control the MMU */
	IOMMU_REGISTER_COMMAND = 0x0008,
	/**< Logical address of the last page fault */
	IOMMU_REGISTER_PAGE_FAULT_ADDR = 0x000C,
	/**< Used to invalidate the mapping of a single page from the MMU */
	IOMMU_REGISTER_ZAP_ONE_LINE = 0x010,
	/**< Raw interrupt status, all interrupts visible */
	IOMMU_REGISTER_INT_RAWSTAT = 0x0014,
	/**< Indicate to the MMU that the interrupt has been received */
	IOMMU_REGISTER_INT_CLEAR = 0x0018,
	/**< Enable/disable types of interrupts */
	IOMMU_REGISTER_INT_MASK = 0x001C,
	/**< Interrupt status based on the mask */
	IOMMU_REGISTER_INT_STATUS = 0x0020,
	IOMMU_REGISTER_AUTO_GATING = 0x0024
};

enum iommu_command {
	/**< Enable paging (memory translation) */
	IOMMU_COMMAND_ENABLE_PAGING = 0x00,
	/**< Disable paging (memory translation) */
	IOMMU_COMMAND_DISABLE_PAGING = 0x01,
	/**<  Enable stall on page fault */
	IOMMU_COMMAND_ENABLE_STALL = 0x02,
	/**< Disable stall on page fault */
	IOMMU_COMMAND_DISABLE_STALL = 0x03,
	/**< Zap the entire page table cache */
	IOMMU_COMMAND_ZAP_CACHE = 0x04,
	/**< Page fault processed */
	IOMMU_COMMAND_PAGE_FAULT_DONE = 0x05,
	/**< Reset the MMU back to power-on settings */
	IOMMU_COMMAND_HARD_RESET = 0x06
};

#define RK_IOMMU_INT_PAGE_FAULT   0x01  /**< page fault */
#define RK_IOMMU_INT_BUS_ERROR    0x02  /**< bus read error */
#define RK_IOMMU_INT_MASK \
	(RK_IOMMU_INT_PAGE_FAULT | RK_IOMMU_INT_BUS_ERROR)

enum iommu_status_bits {
	IOMMU_STATUS_BIT_PAGING_ENABLED      = 1 << 0,
	IOMMU_STATUS_BIT_PAGE_FAULT_ACTIVE   = 1 << 1,
	IOMMU_STATUS_BIT_STALL_ACTIVE        = 1 << 2,
	IOMMU_STATUS_BIT_IDLE                = 1 << 3,
	IOMMU_STATUS_BIT_REPLAY_BUFFER_EMPTY = 1 << 4,
	IOMMU_STATUS_BIT_PAGE_FAULT_IS_WRITE = 1 << 5,
	IOMMU_STATUS_BIT_STALL_NOT_ACTIVE    = 1 << 31,
};

struct rk_iommu_domain {
	struct list_head iommus;
	spinlock_t iommus_lock; /* lock for iommus list */
	u32 *pgtable; /* lv1 page table, 4KB */
	spinlock_t pgtablelock; /* lock for modifying page table @ pgtable */
};

static u32 *section_entry(u32 *pgtable, dma_addr_t iova)
{
	return pgtable + lv1ent_offset(iova);
}

static u32 *page_entry(u32 *sent, dma_addr_t iova)
{
	return (u32 *)phys_to_virt(lv2table_base(sent)) + lv2ent_offset(iova);
}

static u32 rk_iommu_read(struct rk_iommu *iommu, u32 offset)
{
	return __raw_readl(iommu->base + offset);
}

static void rk_iommu_write(struct rk_iommu *iommu, u32 offset, u32 value)
{
	__raw_writel(value, iommu->base + offset);
}

static void rk_iommu_command(struct rk_iommu *iommu, u32 command)
{
	__raw_writel(command, iommu->base + IOMMU_REGISTER_COMMAND);
}

static void rk_iommu_disable_stall(struct rk_iommu *iommu)
{
	int i;
	u32 status = rk_iommu_read(iommu, IOMMU_REGISTER_STATUS);

	if (!(status & IOMMU_STATUS_BIT_PAGING_ENABLED))
		return;
	if (status & IOMMU_STATUS_BIT_PAGE_FAULT_ACTIVE) {
		dev_err(iommu->dev, "Aborting MMU disable stall request since it is in pagefault state.\n");
		return;
	}

	rk_iommu_command(iommu, IOMMU_COMMAND_DISABLE_STALL);

	for (i = 0; i < IOMMU_REG_POLL_COUNT_FAST; ++i) {
		status = rk_iommu_read(iommu, IOMMU_REGISTER_STATUS);

		if (!(status & IOMMU_STATUS_BIT_STALL_ACTIVE) ||
		    (status & IOMMU_STATUS_BIT_PAGE_FAULT_ACTIVE) ||
		    !(status & IOMMU_STATUS_BIT_PAGING_ENABLED))
			break;
	}
	if (IOMMU_REG_POLL_COUNT_FAST == i)
		dev_err(iommu->dev, "Disable stall request failed, MMU status is 0x%08x\n",
			status);
}

static int rk_iommu_enable_stall(struct rk_iommu *iommu)
{
	int i;
	u32 status = rk_iommu_read(iommu, IOMMU_REGISTER_STATUS);

	if (!(status & IOMMU_STATUS_BIT_PAGING_ENABLED))
		return 0;
	if (status & IOMMU_STATUS_BIT_PAGE_FAULT_ACTIVE) {
		dev_err(iommu->dev, "Aborting MMU stall request since it is in pagefault state.\n");
		return -EFAULT;
	}

	rk_iommu_command(iommu, IOMMU_COMMAND_ENABLE_STALL);

	for (i = 0; i < IOMMU_REG_POLL_COUNT_FAST; ++i) {
		status = rk_iommu_read(iommu, IOMMU_REGISTER_STATUS);

		if (status & IOMMU_STATUS_BIT_PAGE_FAULT_ACTIVE)
			break;
		if ((status & IOMMU_STATUS_BIT_STALL_ACTIVE) &&
		    !(status & IOMMU_STATUS_BIT_STALL_NOT_ACTIVE))
			break;
		if (!(status & (IOMMU_STATUS_BIT_PAGING_ENABLED)))
			break;
	}

	if (IOMMU_REG_POLL_COUNT_FAST == i) {
		dev_err(iommu->dev, "Enable stall request failed, MMU status is 0x%08x\n",
			status);
		return -ETIMEDOUT;
	}

	if (status & IOMMU_STATUS_BIT_PAGE_FAULT_ACTIVE) {
		dev_err(iommu->dev, "Aborting MMU stall request since it has a pagefault.\n");
		return -EFAULT;
	}
	return 0;
}

static int rk_iommu_enable_paging(struct rk_iommu *iommu)
{
	int i;
	u32 status;

	rk_iommu_command(iommu, IOMMU_COMMAND_ENABLE_PAGING);

	for (i = 0; i < IOMMU_REG_POLL_COUNT_FAST; ++i) {
		status = rk_iommu_read(iommu, IOMMU_REGISTER_STATUS);

		if (status & IOMMU_STATUS_BIT_PAGING_ENABLED)
			break;
	}

	if (IOMMU_REG_POLL_COUNT_FAST == i) {
		dev_err(iommu->dev, "Enable paging request failed, MMU status is 0x%08x\n",
			status);
		return -ETIMEDOUT;
	}

	return 0;
}

static int rk_iommu_disable_paging(struct rk_iommu *iommu)
{
	int i;
	u32 status;

	rk_iommu_command(iommu, IOMMU_COMMAND_DISABLE_PAGING);

	for (i = 0; i < IOMMU_REG_POLL_COUNT_FAST; ++i) {
		status = rk_iommu_read(iommu, IOMMU_REGISTER_STATUS);

		if (!(status & IOMMU_STATUS_BIT_PAGING_ENABLED))
			break;
	}

	if (IOMMU_REG_POLL_COUNT_FAST == i) {
		dev_err(iommu->dev, "Disable paging request failed, MMU status is 0x%08x\n",
			status);
		return -ETIMEDOUT;
	}

	return 0;
}

static void rk_iommu_page_fault_done(struct rk_iommu *iommu)
{
	dev_dbg(iommu->dev, "Leaving page fault mode\n");
	rk_iommu_command(iommu, IOMMU_COMMAND_PAGE_FAULT_DONE);
}

static int rk_iommu_zap_tlb(struct rk_iommu *iommu)
{
	int ret;

	ret = rk_iommu_enable_stall(iommu);
	if (ret)
		return ret;

	rk_iommu_command(iommu, IOMMU_COMMAND_ZAP_CACHE);
	rk_iommu_disable_stall(iommu);

	return 0;
}

static int rk_iommu_raw_reset(struct rk_iommu *iommu)
{
	int i;
	u32 dte_addr;

	/*
	 * Write DTE_ADDR_RAW_RESET to check if register
	 * IOMMU_REGISTER_DTE_ADDR is working.
	 * The value read back must be DET_ADDR_RAW_RESET_RET.
	 */
	rk_iommu_write(iommu, IOMMU_REGISTER_DTE_ADDR, DTE_ADDR_RAW_RESET);

	dte_addr = rk_iommu_read(iommu, IOMMU_REGISTER_DTE_ADDR);
	if (dte_addr != DET_ADDR_RAW_RESET_RET) {
		dev_err(iommu->dev, "Error during raw reset\n");
		return -EFAULT;
	}

	rk_iommu_command(iommu, IOMMU_COMMAND_HARD_RESET);

	for (i = 0; i < IOMMU_REG_POLL_COUNT_FAST; ++i) {
		dte_addr = rk_iommu_read(iommu, IOMMU_REGISTER_DTE_ADDR);
		if (dte_addr == 0)
			break;
	}

	if (IOMMU_REG_POLL_COUNT_FAST == i) {
		dev_err(iommu->dev, "Reset request failed, MMU status is 0x%08x\n",
			dte_addr);
		return -ETIMEDOUT;
	}

	return 0;
}

static int rk_iommu_reset(struct rk_iommu *iommu)
{
	int ret;

	ret = rk_iommu_enable_stall(iommu);
	if (ret)
		return ret;

	ret = rk_iommu_raw_reset(iommu);
	if (ret)
		return ret;

	rk_iommu_write(iommu, IOMMU_REGISTER_INT_MASK, 0);
	rk_iommu_disable_stall(iommu);

	return 0;
}

static inline void pgtable_flush(void *vastart, void *vaend)
{
	dmac_flush_range(vastart, vaend);
	outer_flush_range(virt_to_phys(vastart), virt_to_phys(vaend));
}

static void dump_pagetbl(struct device *dev, u32 fault_address, u32 addr_dte)
{
	u32 dte_index, pte_index, page_offset;
	phys_addr_t mmu_dte_addr_phys, dte_addr_phys;
	u32 *dte_addr_virt;
	u32 dte;
	phys_addr_t pte_addr_phys;
	u32 *pte_addr_virt;
	u32 pte;
	phys_addr_t page_addr_phys;
	u32 page_flags;

	dte_index = (fault_address & 0xffc00000) >> 22;
	pte_index = (fault_address & 0x003ff000) >> 12;
	page_offset = (fault_address & 0x00000fff);

	dev_info(dev, "fault address = 0x%08x: dte_index: 0x%03x pte_index: 0x%03x page_offset: 0x%03x\n",
		fault_address, dte_index, pte_index, page_offset);

	mmu_dte_addr_phys = (phys_addr_t)addr_dte;
	dev_info(dev, "Using mmu_dte_addr: %pa\n", &mmu_dte_addr_phys);

	dte_addr_phys = mmu_dte_addr_phys + (4 * dte_index);
	dte_addr_virt = phys_to_virt(dte_addr_phys);
	dte = *dte_addr_virt;

	dev_info(dev, "dte@%pa => 0x%08x\n", &dte_addr_phys, dte);
	if (!(dte & 0x1)) {
		dev_info(dev, "page table at dte@%pa is invalid\n",
				&dte_addr_phys);
		return;
	}

	pte_addr_phys = (dte & 0xfffff000) + (pte_index * 4);
	pte_addr_virt = phys_to_virt(pte_addr_phys);
	pte = *pte_addr_virt;

	dev_info(dev, "pte@%pa => 0x%08x\n", &pte_addr_phys, pte);
	if (!(pte & 0x1)) {
		dev_info(dev, "page at pte@%pa is invalid\n",
				&pte_addr_phys);
		return;
	}

	page_addr_phys = (pte & 0xfffff000) + page_offset;
	page_flags = pte & 0x000001fe;

	dev_info(dev, "page@%pa flags: 0x%03x\n", &page_addr_phys, page_flags);
}

static irqreturn_t rockchip_iommu_irq(int irq, void *dev_id)
{
	struct rk_iommu *iommu = dev_id;
	unsigned long flags;
	u32 status;
	u32 int_status;
	u32 fault_address;
	u32 dte_addr;

	spin_lock_irqsave(&iommu->lock, flags);

	int_status = rk_iommu_read(iommu, IOMMU_REGISTER_INT_STATUS);
	if (int_status == 0) {
		spin_unlock_irqrestore(&iommu->lock, flags);
		return IRQ_NONE;
	}

	if (int_status & RK_IOMMU_INT_PAGE_FAULT) {
		status = rk_iommu_read(iommu, IOMMU_REGISTER_STATUS);
		fault_address = rk_iommu_read(iommu,
					      IOMMU_REGISTER_PAGE_FAULT_ADDR);
		dte_addr = rk_iommu_read(iommu, IOMMU_REGISTER_DTE_ADDR);

		dev_err(iommu->dev,
			"Page fault at %#x from bus id %d of type %s\n",
			fault_address,
			(status >> 6) & 0x1F,
			(status & 32) ? "write" : "read");

		dump_pagetbl(iommu->dev, fault_address, dte_addr);

		rk_iommu_zap_tlb(iommu);
		rk_iommu_page_fault_done(iommu);
	}

	if (int_status & RK_IOMMU_INT_BUS_ERROR) {
		dev_err(iommu->dev, "BUS_ERROR occurred at %#x\n",
			fault_address);
	}

	rk_iommu_write(iommu, IOMMU_REGISTER_INT_CLEAR, int_status);
	spin_unlock_irqrestore(&iommu->lock, flags);

	return IRQ_HANDLED;
}

void rockchip_iommu_tlb_invalidate(struct device *dev)
{
	unsigned long flags;
	struct rk_iommu *iommu = dev_get_drvdata(dev->archdata.iommu);
	int ret;

	spin_lock_irqsave(&iommu->lock, flags);
	ret = rk_iommu_zap_tlb(iommu);
	if (ret)
		dev_err(iommu->dev, "invalidating TLB failed, %d\n", ret);

	spin_unlock_irqrestore(&iommu->lock, flags);
}

static void rk_iommu_invalidate_iova(struct rk_iommu *iommu, dma_addr_t iova)
{
	rk_iommu_write(iommu, IOMMU_REGISTER_ZAP_ONE_LINE, iova);
}

static phys_addr_t rockchip_iommu_iova_to_phys(struct iommu_domain *domain,
					       dma_addr_t iova)
{
	struct rk_iommu_domain *priv = domain->priv;
	u32 *entry;
	unsigned long flags;
	phys_addr_t phys = 0;

	spin_lock_irqsave(&priv->pgtablelock, flags);

	entry = section_entry(priv->pgtable, iova);
	entry = page_entry(entry, iova);
	phys = spage_phys(entry) + spage_offs(iova);

	spin_unlock_irqrestore(&priv->pgtablelock, flags);

	return phys;
}

static int lv2set_page(u32 *pent, phys_addr_t paddr, size_t size)
{
	if (!lv2ent_fault(pent))
		return -EADDRINUSE;

	*pent = mk_lv2ent_spage(paddr);
	pgtable_flush(pent, pent + 1);
	return 0;
}

static u32 *alloc_lv2entry(u32 *sent, dma_addr_t iova)
{
	if (lv1ent_fault(sent)) {
		u32 *pent;
		phys_addr_t pent_phys;

		/* Allocate a new (4 KB) page table */
		pent = (u32 *)get_zeroed_page(GFP_ATOMIC);
		BUG_ON((u32)pent & (LV2TABLE_SIZE - 1));
		if (!pent)
			return NULL;

		pent_phys = virt_to_phys(pent);
		*sent = mk_lv1ent_page(pent_phys);
		kmemleak_ignore(pent);
		pgtable_flush(pent, pent + NUM_LV2ENTRIES);
		pgtable_flush(sent, sent + 1);
	}
	return page_entry(sent, iova);
}

static size_t rockchip_iommu_unmap(struct iommu_domain *domain,
				   unsigned long iova, size_t size)
{
	struct rk_iommu_domain *rk_domain = domain->priv;
	struct list_head *pos;
	unsigned long flags;
	u32 *ent;

	spin_lock_irqsave(&rk_domain->pgtablelock, flags);

	ent = section_entry(rk_domain->pgtable, (dma_addr_t)iova);

	if (unlikely(lv1ent_fault(ent))) {
		if (size > SPAGE_SIZE)
			size = SPAGE_SIZE;
		goto done;
	}

	/* lv1ent_page(sent) == true here */

	ent = page_entry(ent, (dma_addr_t)iova);

	if (unlikely(lv2ent_fault(ent))) {
		size = SPAGE_SIZE;
		goto done;
	}

	*ent = 0;
	size = SPAGE_SIZE;

	spin_lock_irqsave(&rk_domain->iommus_lock, flags);
	list_for_each(pos, &rk_domain->iommus) {
		struct rk_iommu *iommu;
		iommu = list_entry(pos, struct rk_iommu, node);
		rk_iommu_invalidate_iova(iommu, iova);
	}
	spin_unlock_irqrestore(&rk_domain->iommus_lock, flags);

done:
	/*pr_info("%s:unmap iova 0x%lx/0x%x bytes\n",
	 *	  __func__, iova,size);
	 */
	spin_unlock_irqrestore(&rk_domain->pgtablelock, flags);

	return size;
}

static int rockchip_iommu_map(struct iommu_domain *domain, unsigned long iova,
			      phys_addr_t paddr, size_t size, int prot)
{
	struct rk_iommu_domain *rk_domain = domain->priv;
	struct list_head *pos;
	u32 *entry;
	unsigned long flags;
	int ret;
	u32 *pent;

	spin_lock_irqsave(&rk_domain->pgtablelock, flags);

	entry = section_entry(rk_domain->pgtable, iova);

	pent = alloc_lv2entry(entry, (dma_addr_t)iova);
	if (!pent)
		ret = -ENOMEM;
	else
		ret = lv2set_page(pent, paddr, size);

	if (ret) {
		pr_err("Failed to map iova 0x%lx/0x%x bytes\n",
		       iova, size);
	}
	spin_unlock_irqrestore(&rk_domain->pgtablelock, flags);

	spin_lock_irqsave(&rk_domain->iommus_lock, flags);
	list_for_each(pos, &rk_domain->iommus) {
		struct rk_iommu *iommu;
		iommu = list_entry(pos, struct rk_iommu, node);
		rk_iommu_invalidate_iova(iommu, iova);
	}
	spin_unlock_irqrestore(&rk_domain->iommus_lock, flags);

	return ret;
}

static void rockchip_iommu_detach_device(struct iommu_domain *domain,
					 struct device *dev)
{
	struct rk_iommu *iommu = dev_get_drvdata(dev->archdata.iommu);
	struct rk_iommu_domain *rk_domain = domain->priv;
	unsigned long flags;

	/* Allow 'virtual devices' (eg drm) to detach to the iommu_domain */
	if (!iommu)
		return;

	spin_lock_irqsave(&rk_domain->iommus_lock, flags);
	list_del_init(&iommu->node);
	spin_unlock_irqrestore(&rk_domain->iommus_lock, flags);

	spin_lock_irqsave(&iommu->lock, flags);

	/* Ignore error while disabling, just keep going */
	rk_iommu_enable_stall(iommu);
	rk_iommu_disable_paging(iommu);
	rk_iommu_write(iommu, IOMMU_REGISTER_INT_MASK, 0);
	rk_iommu_command(iommu, IOMMU_COMMAND_ZAP_CACHE);
	rk_iommu_write(iommu, IOMMU_REGISTER_DTE_ADDR, 0);
	rk_iommu_disable_stall(iommu);

	dev_info(dev, "Detached from iommu domain\n");

	spin_unlock_irqrestore(&iommu->lock, flags);
}

static int rockchip_iommu_attach_device(struct iommu_domain *domain,
					struct device *dev)
{
	struct rk_iommu *iommu = dev_get_drvdata(dev->archdata.iommu);
	struct rk_iommu_domain *rk_domain = domain->priv;
	unsigned long flags;
	int ret;
	phys_addr_t dte_addr;

	/*
	 * Allow 'virtual devices' (eg drm) to attach to the iommu_domain.
	 * Such a device has a NULL archdata.iommu.
	 */
	if (!iommu)
		return 0;

	spin_lock_irqsave(&iommu->lock, flags);

	ret = rk_iommu_enable_stall(iommu);
	if (ret)
		goto finish;

	dte_addr = virt_to_phys(rk_domain->pgtable);
	rk_iommu_write(iommu, IOMMU_REGISTER_DTE_ADDR, dte_addr);
	rk_iommu_command(iommu, IOMMU_COMMAND_ZAP_CACHE);
	rk_iommu_write(iommu, IOMMU_REGISTER_INT_MASK, RK_IOMMU_INT_MASK);

	ret = rk_iommu_enable_paging(iommu);
	if (ret)
		goto finish;
	rk_iommu_disable_stall(iommu);

	spin_lock_irqsave(&rk_domain->iommus_lock, flags);
	list_add_tail(&iommu->node, &rk_domain->iommus);
	spin_unlock_irqrestore(&rk_domain->iommus_lock, flags);

	dev_info(dev, "Attached to iommu domain\n");

finish:
	spin_unlock_irqrestore(&iommu->lock, flags);
	return ret;
}

static void rockchip_iommu_domain_destroy(struct iommu_domain *domain)
{
	struct rk_iommu_domain *priv = domain->priv;
	int i;

	for (i = 0; i < NUM_LV1ENTRIES; i++) {
		if (lv1ent_page(priv->pgtable + i)) {
			phys_addr_t phys = lv2table_base(priv->pgtable + i);
			void *virt = phys_to_virt(phys);
			free_page((unsigned long)virt);
		}
	}

	free_page((unsigned long)priv->pgtable);
	kfree(domain->priv);
	domain->priv = NULL;
}

static int rockchip_iommu_domain_init(struct iommu_domain *domain)
{
	struct rk_iommu_domain *priv;

	priv = kzalloc(sizeof(*priv), GFP_KERNEL);
	if (!priv)
		return -ENOMEM;

	/* rk32xx iommu use 2 level pagetable,
	  * level1 and leve2 both have 1024 entries,each entry  occupy 4 bytes,
	  * so alloc a page size for each page table
	  */
	priv->pgtable = (u32 *)get_zeroed_page(GFP_KERNEL);
	if (!priv->pgtable)
		goto err_pgtable;

	pgtable_flush(priv->pgtable, priv->pgtable + NUM_LV1ENTRIES);

	spin_lock_init(&priv->iommus_lock);
	spin_lock_init(&priv->pgtablelock);
	INIT_LIST_HEAD(&priv->iommus);

	domain->priv = priv;
	return 0;

err_pgtable:
	kfree(priv);
	return -ENOMEM;
}

static const struct iommu_ops rk_iommu_ops = {
	.domain_init = rockchip_iommu_domain_init,
	.domain_destroy = rockchip_iommu_domain_destroy,
	.attach_dev = rockchip_iommu_attach_device,
	.detach_dev = rockchip_iommu_detach_device,
	.map = rockchip_iommu_map,
	.unmap = rockchip_iommu_unmap,
	.iova_to_phys = rockchip_iommu_iova_to_phys,
	.pgsize_bitmap = SPAGE_SIZE,
};

static int rockchip_iommu_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	int ret;
	struct rk_iommu *iommu;
	struct resource *res;

	iommu = devm_kzalloc(dev, sizeof(*iommu), GFP_KERNEL);
	if (!iommu)
		return -ENOMEM;

	dev_set_drvdata(dev, iommu);
	iommu->dev = dev;

	dev_info(dev, "Start probe\n");

	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	iommu->base = devm_ioremap_resource(&pdev->dev, res);
	if (IS_ERR(iommu->base))
		return PTR_ERR(iommu->base);

	iommu->irq = platform_get_irq(pdev, 0);
	if (iommu->irq < 0) {
		dev_err(dev, "Failed to get IRQ, %d\n", iommu->irq);
		return -ENXIO;
	}

	if (rk_iommu_reset(iommu))
		return ret;

	ret = devm_request_irq(dev, iommu->irq, rockchip_iommu_irq,
			       IRQF_SHARED, dev_name(dev), iommu);
	if (ret)
		return ret;

	spin_lock_init(&iommu->lock);

	iommu->iommu_wrapper.dev = iommu->dev;
	iommu_add(&iommu->iommu_wrapper);

	dev_info(dev, "Initialized\n");
	return 0;
}

static int rockchip_iommu_remove(struct platform_device *pdev)
{
	platform_set_drvdata(pdev, NULL);
	return 0;
}

#ifdef CONFIG_OF
static const struct of_device_id iommu_dt_ids[] = {
	{ .compatible = "rockchip,iommu" },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, iommu_dt_ids);
#endif

static struct platform_driver rk_iommu_driver = {
	.probe = rockchip_iommu_probe,
	.remove = rockchip_iommu_remove,
	.driver = {
		   .name = "rk_iommu",
		   .owner = THIS_MODULE,
		   .of_match_table = of_match_ptr(iommu_dt_ids),
	},
};

static int __init rockchip_iommu_init_driver(void)
{
	int ret;

	ret = bus_set_iommu(&platform_bus_type, &rk_iommu_ops);
	if (ret)
		return ret;

	return platform_driver_register(&rk_iommu_driver);
}
static void __exit rockchip_iommu_driver_exit(void)
{
	platform_driver_unregister(&rk_iommu_driver);
}

subsys_initcall(rockchip_iommu_init_driver);
module_exit(rockchip_iommu_driver_exit);

MODULE_DESCRIPTION("IOMMU API for Rockchip");
MODULE_AUTHOR("Simon Xue <xxm@rock-chips.com> and Daniel Kurtz <djkurtz@chromium.org>");
MODULE_ALIAS("platform:rockchip-iommu");
MODULE_LICENSE("GPL v2");
