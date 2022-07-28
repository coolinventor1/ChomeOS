// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright © 2020-2022 Intel Corporation
 */

#include <linux/bitfield.h>
#include <linux/highmem.h>

#include "vpu_drv.h"
#include "vpu_hw.h"
#include "vpu_mmu.h"
#include "vpu_mmu_context.h"

#define VPU_MMU_PGD_INDEX_MASK          GENMASK(38, 30)
#define VPU_MMU_PMD_INDEX_MASK          GENMASK(29, 21)
#define VPU_MMU_PTE_INDEX_MASK          GENMASK(20, 12)
#define VPU_MMU_ENTRY_FLAGS_MASK        GENMASK(11, 0)
#define VPU_MMU_ENTRY_FLAG_NG           BIT(11)
#define VPU_MMU_ENTRY_FLAG_AF           BIT(10)
#define VPU_MMU_ENTRY_FLAG_USER         BIT(6)
#define VPU_MMU_ENTRY_FLAG_LLC_COHERENT BIT(2)
#define VPU_MMU_ENTRY_FLAG_TYPE_PAGE    BIT(1)
#define VPU_MMU_ENTRY_FLAG_VALID        BIT(0)

#define VPU_MMU_PAGE_SIZE    SZ_4K
#define VPU_MMU_PTE_MAP_SIZE (VPU_MMU_PGTABLE_ENTRIES * VPU_MMU_PAGE_SIZE)
#define VPU_MMU_PMD_MAP_SIZE (VPU_MMU_PGTABLE_ENTRIES * VPU_MMU_PTE_MAP_SIZE)
#define VPU_MMU_PGTABLE_SIZE (VPU_MMU_PGTABLE_ENTRIES * sizeof(u64))

#define VPU_MMU_DUMMY_ADDRESS 0xdeadb000
#define VPU_MMU_ENTRY_VALID   (VPU_MMU_ENTRY_FLAG_TYPE_PAGE | VPU_MMU_ENTRY_FLAG_VALID)
#define VPU_MMU_ENTRY_INVALID (VPU_MMU_DUMMY_ADDRESS & ~VPU_MMU_ENTRY_FLAGS_MASK)
#define VPU_MMU_ENTRY_MAPPED  (VPU_MMU_ENTRY_FLAG_AF | VPU_MMU_ENTRY_FLAG_USER | \
			       VPU_MMU_ENTRY_FLAG_NG | VPU_MMU_ENTRY_VALID)

static int vpu_mmu_pgtable_init(struct vpu_device *vdev, struct vpu_mmu_pgtable *pgtable)
{
	dma_addr_t pgd_dma;
	u64 *pgd;

	pgd = dma_alloc_wc(vdev->drm.dev, VPU_MMU_PGTABLE_SIZE, &pgd_dma, GFP_KERNEL);
	if (!pgd)
		return -ENOMEM;

	pgtable->pgd = pgd;
	pgtable->pgd_dma = pgd_dma;

	return 0;
}

static void vpu_mmu_pgtable_free(struct vpu_device *vdev, struct vpu_mmu_pgtable *pgtable)
{
	int pgd_index, pmd_index;

	for (pgd_index = 0; pgd_index < VPU_MMU_PGTABLE_ENTRIES; ++pgd_index) {
		u64 **pmd_entries = pgtable->pgd_cpu_entries[pgd_index];
		u64 *pmd = pgtable->pgd_entries[pgd_index];

		if (!pmd_entries)
			continue;

		for (pmd_index = 0; pmd_index < VPU_MMU_PGTABLE_ENTRIES; ++pmd_index) {
			if (pmd_entries[pmd_index])
				dma_free_wc(vdev->drm.dev, VPU_MMU_PGTABLE_SIZE,
					    pmd_entries[pmd_index],
					    pmd[pmd_index] & ~VPU_MMU_ENTRY_FLAGS_MASK);
		}

		kfree(pmd_entries);
		dma_free_wc(vdev->drm.dev, VPU_MMU_PGTABLE_SIZE, pgtable->pgd_entries[pgd_index],
			    pgtable->pgd[pgd_index] & ~VPU_MMU_ENTRY_FLAGS_MASK);
	}

	dma_free_wc(vdev->drm.dev, VPU_MMU_PGTABLE_SIZE, pgtable->pgd,
		    pgtable->pgd_dma & ~VPU_MMU_ENTRY_FLAGS_MASK);
}

static u64*
vpu_mmu_ensure_pmd(struct vpu_device *vdev, struct vpu_mmu_pgtable *pgtable, u64 pgd_index)
{
	u64 **pmd_entries;
	dma_addr_t pmd_dma;
	u64 *pmd;

	if (pgtable->pgd_entries[pgd_index])
		return pgtable->pgd_entries[pgd_index];

	pmd = dma_alloc_wc(vdev->drm.dev, VPU_MMU_PGTABLE_SIZE, &pmd_dma, GFP_KERNEL);
	if (!pmd)
		return NULL;

	pmd_entries = kzalloc(VPU_MMU_PGTABLE_SIZE, GFP_KERNEL);
	if (!pmd_entries)
		goto err_free_pgd;

	pgtable->pgd_entries[pgd_index] = pmd;
	pgtable->pgd_cpu_entries[pgd_index] = pmd_entries;
	pgtable->pgd[pgd_index] = pmd_dma | VPU_MMU_ENTRY_VALID;

	return pmd;

err_free_pgd:
	dma_free_wc(vdev->drm.dev, VPU_MMU_PGTABLE_SIZE, pmd, pmd_dma);
	return NULL;
}

static u64*
vpu_mmu_ensure_pte(struct vpu_device *vdev, struct vpu_mmu_pgtable *pgtable,
		   int pgd_index, int pmd_index)
{
	dma_addr_t pte_dma;
	u64 *pte;

	if (pgtable->pgd_cpu_entries[pgd_index][pmd_index])
		return pgtable->pgd_cpu_entries[pgd_index][pmd_index];

	pte = dma_alloc_wc(vdev->drm.dev, VPU_MMU_PGTABLE_SIZE, &pte_dma, GFP_KERNEL);
	if (!pte)
		return NULL;

	pgtable->pgd_cpu_entries[pgd_index][pmd_index] = pte;
	pgtable->pgd_entries[pgd_index][pmd_index] = pte_dma | VPU_MMU_ENTRY_VALID;

	return pte;
}

static int
vpu_mmu_context_map_page(struct vpu_device *vdev, struct vpu_mmu_context *ctx,
			 u64 vpu_addr, dma_addr_t dma_addr, int prot)
{
	u64 *pte;
	int pgd_index = FIELD_GET(VPU_MMU_PGD_INDEX_MASK, vpu_addr);
	int pmd_index = FIELD_GET(VPU_MMU_PMD_INDEX_MASK, vpu_addr);
	int pte_index = FIELD_GET(VPU_MMU_PTE_INDEX_MASK, vpu_addr);

	/* Allocate PMD - second level page table if needed */
	if (!vpu_mmu_ensure_pmd(vdev, &ctx->pgtable, pgd_index))
		return -ENOMEM;

	/* Allocate PTE - third level page table if needed */
	pte = vpu_mmu_ensure_pte(vdev, &ctx->pgtable, pgd_index, pmd_index);
	if (!pte)
		return -ENOMEM;

	/* Update PTE - third level page table with DMA address */
	pte[pte_index] = dma_addr | prot;

	return 0;
}

static void vpu_mmu_context_unmap_page(struct vpu_mmu_context *ctx, u64 vpu_addr)
{
	int pgd_index = FIELD_GET(VPU_MMU_PGD_INDEX_MASK, vpu_addr);
	int pmd_index = FIELD_GET(VPU_MMU_PMD_INDEX_MASK, vpu_addr);
	int pte_index = FIELD_GET(VPU_MMU_PTE_INDEX_MASK, vpu_addr);

	/* Update PTE with dummy physical address and clear flags */
	ctx->pgtable.pgd_cpu_entries[pgd_index][pmd_index][pte_index] = VPU_MMU_ENTRY_INVALID;
}

static void
vpu_mmu_context_flush_page_tables(struct vpu_mmu_context *ctx, u64 vpu_addr, size_t size)
{
	u64 end_addr = vpu_addr + size;
	u64 *pgd = ctx->pgtable.pgd;

	/* Align to PMD entry (2 MB) */
	vpu_addr &= ~(VPU_MMU_PTE_MAP_SIZE - 1);

	while (vpu_addr < end_addr) {
		int pgd_index = FIELD_GET(VPU_MMU_PGD_INDEX_MASK, vpu_addr);
		u64 pmd_end = (pgd_index + 1) * (u64)VPU_MMU_PMD_MAP_SIZE;
		u64 *pmd = ctx->pgtable.pgd_entries[pgd_index];

		while (vpu_addr < end_addr && vpu_addr < pmd_end) {
			int pmd_index = FIELD_GET(VPU_MMU_PMD_INDEX_MASK, vpu_addr);
			u64 *pte = ctx->pgtable.pgd_cpu_entries[pgd_index][pmd_index];

			clflush_cache_range(pte, VPU_MMU_PGTABLE_SIZE);
			vpu_addr += VPU_MMU_PTE_MAP_SIZE;
		}
		clflush_cache_range(pmd, VPU_MMU_PGTABLE_SIZE);
	}
	clflush_cache_range(pgd, VPU_MMU_PGTABLE_SIZE);
}

static int
vpu_mmu_context_map_pages(struct vpu_device *vdev, struct vpu_mmu_context *ctx,
			  u64 vpu_addr, dma_addr_t dma_addr, size_t size, int prot)
{
	while (size) {
		int ret = vpu_mmu_context_map_page(vdev, ctx, vpu_addr, dma_addr, prot);

		if (ret)
			return ret;

		vpu_addr += VPU_MMU_PAGE_SIZE;
		dma_addr += VPU_MMU_PAGE_SIZE;
		size -= VPU_MMU_PAGE_SIZE;
	}

	return 0;
}

static void vpu_mmu_context_unmap_pages(struct vpu_mmu_context *ctx, u64 vpu_addr, size_t size)
{
	while (size) {
		vpu_mmu_context_unmap_page(ctx, vpu_addr);
		vpu_addr += VPU_MMU_PAGE_SIZE;
		size -= VPU_MMU_PAGE_SIZE;
	}
}

int
vpu_mmu_context_map_sgt(struct vpu_device *vdev, struct vpu_mmu_context *ctx,
			u64 vpu_addr, struct sg_table *sgt,  bool llc_coherent)
{
	struct scatterlist *sg;
	int prot;
	int ret;
	u64 i;

	if (!IS_ALIGNED(vpu_addr, VPU_MMU_PAGE_SIZE))
		return -EINVAL;
	/*
	 * VPU is only 32 bit, but DMA engine is 38 bit
	 * Ranges < 2 GB are reserved for VPU internal registers
	 * Limit range to 8 GB
	 */
	if (vpu_addr < SZ_2G || vpu_addr > SZ_8G)
		return -EINVAL;

	prot = VPU_MMU_ENTRY_MAPPED;
	if (llc_coherent)
		prot |= VPU_MMU_ENTRY_FLAG_LLC_COHERENT;

	mutex_lock(&ctx->lock);

	for_each_sgtable_dma_sg(sgt, sg, i) {
		u64 dma_addr = sg_dma_address(sg) - sg->offset;
		size_t size = sg_dma_len(sg) + sg->offset;

		ret = vpu_mmu_context_map_pages(vdev, ctx, vpu_addr, dma_addr, size, prot);
		if (ret) {
			vpu_err(vdev, "Failed to map context pages\n");
			mutex_unlock(&ctx->lock);
			return ret;
		}
		vpu_mmu_context_flush_page_tables(ctx, vpu_addr, size);
		vpu_addr += size;
	}

	mutex_unlock(&ctx->lock);

	ret = vpu_mmu_invalidate_tlb(vdev, ctx->id);
	if (ret)
		vpu_err(vdev, "Failed to invalidate TLB for ctx %u: %d\n", ctx->id, ret);
	return ret;
}

void
vpu_mmu_context_unmap_sgt(struct vpu_device *vdev, struct vpu_mmu_context *ctx,
			  u64 vpu_addr, struct sg_table *sgt)
{
	struct scatterlist *sg;
	int ret;
	u64 i;

	if (!IS_ALIGNED(vpu_addr, VPU_MMU_PAGE_SIZE))
		vpu_warn(vdev, "Unaligned vpu_addr: 0x%llx\n", vpu_addr);

	mutex_lock(&ctx->lock);

	for_each_sgtable_dma_sg(sgt, sg, i) {
		size_t size = sg_dma_len(sg) + sg->offset;

		vpu_mmu_context_unmap_pages(ctx, vpu_addr, size);
		vpu_mmu_context_flush_page_tables(ctx, vpu_addr, size);
		vpu_addr += size;
	}

	mutex_unlock(&ctx->lock);

	ret = vpu_mmu_invalidate_tlb(vdev, ctx->id);
	if (ret)
		vpu_warn(vdev, "Failed to invalidate TLB for ctx %u: %d\n", ctx->id, ret);
}

int
vpu_mmu_context_insert_node_locked(struct vpu_mmu_context *ctx, const struct vpu_addr_range *range,
				   u64 size, struct drm_mm_node *node)
{
	lockdep_assert_held(&ctx->lock);

	return drm_mm_insert_node_in_range(&ctx->mm, node, size, VPU_MMU_PAGE_SIZE,
					  0, range->start, range->end, DRM_MM_INSERT_BEST);
}

void
vpu_mmu_context_remove_node_locked(struct vpu_mmu_context *ctx, struct drm_mm_node *node)
{
	lockdep_assert_held(&ctx->lock);

	drm_mm_remove_node(node);
}

static int
vpu_mmu_context_init(struct vpu_device *vdev, struct vpu_mmu_context *ctx, u32 context_id)
{
	u64 start, end;
	int ret;

	mutex_init(&ctx->lock);
	INIT_LIST_HEAD(&ctx->bo_list);

	ret = vpu_mmu_pgtable_init(vdev, &ctx->pgtable);
	if (ret)
		return ret;

	if (!context_id) {
		start = vdev->hw->ranges.global_low.start;
		end = vdev->hw->ranges.global_high.end;
	} else {
		start = vdev->hw->ranges.user_low.start;
		end = vdev->hw->ranges.user_high.end;
	}

	drm_mm_init(&ctx->mm, start, end - start);
	ctx->id = context_id;

	return 0;
}

static void vpu_mmu_context_fini(struct vpu_device *vdev, struct vpu_mmu_context *ctx)
{
	WARN_ON(!ctx->pgtable.pgd);

	mutex_destroy(&ctx->lock);
	vpu_mmu_pgtable_free(vdev, &ctx->pgtable);
	drm_mm_takedown(&ctx->mm);
}

int vpu_mmu_global_context_init(struct vpu_device *vdev)
{
	return vpu_mmu_context_init(vdev, &vdev->gctx, VPU_GLOBAL_CONTEXT_MMU_SSID);
}

void vpu_mmu_global_context_fini(struct vpu_device *vdev)
{
	return vpu_mmu_context_fini(vdev, &vdev->gctx);
}

int vpu_mmu_user_context_init(struct vpu_file_priv *file_priv)
{
	struct vpu_device *vdev = file_priv->vdev;
	u32 context_id;
	void *old;
	int ret;

	mutex_lock(&file_priv->lock);

	if (file_priv->ctx.id)
		goto unlock;

	ret = xa_alloc(&vdev->context_xa, &context_id, NULL, vdev->context_xa_limit, GFP_KERNEL);
	if (ret) {
		vpu_err(vdev, "Failed to allocate context_id\n");
		goto err_unlock;
	}

	ret = vpu_mmu_context_init(vdev, &file_priv->ctx, context_id);
	if (ret) {
		vpu_err(vdev, "Failed to initialize context\n");
		goto err_erase_context_id;
	}

	ret = vpu_mmu_set_pgtable(vdev, context_id, &file_priv->ctx.pgtable);
	if (ret) {
		vpu_err(vdev, "Failed to set page table\n");
		goto err_context_fini;
	}

	old = xa_store(&vdev->context_xa, context_id, file_priv, GFP_KERNEL);
	if (xa_is_err(old)) {
		ret = xa_err(old);
		vpu_err(vdev, "Failed to store context %u: %d\n", context_id, ret);
		goto err_clear_pgtable;
	}

	vpu_dbg(FILE, "file_priv context init: id %u process %s pid %d\n",
		context_id, current->comm, task_pid_nr(current));

unlock:
	mutex_unlock(&file_priv->lock);
	return 0;

err_clear_pgtable:
	vpu_mmu_clear_pgtable(vdev, context_id);
err_context_fini:
	vpu_mmu_context_fini(vdev, &file_priv->ctx);
err_erase_context_id:
	xa_erase(&vdev->context_xa, context_id);
err_unlock:
	mutex_unlock(&file_priv->lock);
	return ret;
}

void vpu_mmu_user_context_fini(struct vpu_file_priv *file_priv)
{
	struct vpu_device *vdev = file_priv->vdev;

	WARN_ON(!file_priv->ctx.id);

	xa_store(&vdev->context_xa, file_priv->ctx.id,  NULL, GFP_KERNEL);
	vpu_mmu_clear_pgtable(vdev, file_priv->ctx.id);
	vpu_mmu_context_fini(vdev, &file_priv->ctx);
	xa_erase(&vdev->context_xa, file_priv->ctx.id);
}
