/*
 * Copyright (c) 2015, NVIDIA CORPORATION. All rights reserved.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL
 * THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */

#include <core/gpuobj.h>
#include <subdev/fb.h>
#include <subdev/ltc.h>
#include <subdev/mmu.h>
#include <subdev/timer.h>

#ifdef __KERNEL__
#include <linux/iommu.h>
#include <nouveau_platform.h>
#endif

#include "gk20a.h"

struct gk20a_big_page {
	u64 iova;
	u64 phys;
	struct kref ref;
	struct nvkm_mmu *mmu;
	struct nvkm_mm_node *node;
};

extern void
gk20a_instobj_map_sg(struct nvkm_vma *vma, struct nvkm_object *object,
		struct nvkm_mem *mem, u32 pte, u32 cnt, dma_addr_t *list);
extern void
gk20a_instobj_unmap_sg(struct nvkm_object *object, u32 pte, u32 cnt);

static struct gk20a_big_page*
gk20a_big_page_find(struct nvkm_mmu *mmu, dma_addr_t addr)
{
	struct gk20a_mmu_priv *priv = (void *)mmu;
	struct gk20a_big_page *page;

	page = radix_tree_lookup(&priv->page_tree, addr);

	return page;
}

static void
gk20a_big_page_get(struct nvkm_mmu *mmu, struct gk20a_big_page *page)
{
	struct gk20a_mmu_priv *priv = (void *)mmu;

	nv_trace(priv, "%s() getting mapping for IOVA 0x%16llx\n",
			__func__, page->iova);
	kref_get(&page->ref);
}

static void
gk20a_big_page_put(struct kref *ref)
{
	struct gk20a_big_page *page = container_of(ref,
			struct gk20a_big_page, ref);
	struct gk20a_big_page *r;
	struct nvkm_mmu *mmu = page->mmu;
	struct gk20a_mmu_priv *priv = (void *)mmu;
	struct nouveau_platform_device *plat;
	int ret;

	plat = nv_device_to_platform(nv_device(&mmu->base));

	ret = iommu_unmap(plat->gpu->iommu.domain, page->iova,
			1 << mmu->lpg_shift);
	WARN(ret != 1 << mmu->lpg_shift,
			"failed to unmap IOMMU address 0x%16llx, ret=%d\n",
			page->iova, ret);

	mutex_lock(&plat->gpu->iommu.mutex);
	nvkm_mm_free(plat->gpu->iommu.mm, &page->node);
	mutex_unlock(&plat->gpu->iommu.mutex);

	r = radix_tree_delete(&priv->page_tree, page->phys);
	if (r != page)
		nv_error(priv, "invalid item in big pages!\n");

	nv_trace(priv, "%s() putting mapping for IOVA 0x%16llx\n", __func__,
			page->iova);
	kfree(page);
}

/*
 * Note that this functions is only used by mapping of GMMU <-> IOMMU.
 */
static void
gk20a_vm_map(struct nvkm_vma *vma, struct nvkm_gpuobj *pgt,
		struct nvkm_mem *mem, u32 pte, u64 list, u32 index)
{
	struct nvkm_vm *vm = vma->vm;
	struct nvkm_mmu *mmu = vm->mmu;
	int npages = 1 << (mmu->lpg_shift - mmu->spg_shift);
	u32 target = BIT(0); /* always un-cached for now */
	u64 phys;

	pte <<= 3;
	phys = gf100_vm_addr(vma, list, mem->memtype, target);

	if (mem->tag) {
		u32 tag = mem->tag->offset + (index / npages);
		phys |= (u64)tag << (32 + 12);
	}

	nv_wo32(pgt, pte + 0, lower_32_bits(phys));
	nv_wo32(pgt, pte + 4, upper_32_bits(phys));
}

static void
gk20a_vm_map_sg(struct nvkm_vma *vma, struct nvkm_gpuobj *pgt,
		struct nvkm_mem *mem, u32 pte, u32 cnt, dma_addr_t *list)
{
	gk20a_instobj_map_sg(vma, pgt->parent, mem, pte, cnt, list);
}

static void
gk20a_vm_unmap(struct nvkm_gpuobj *pgt, u32 pte, u32 cnt)
{
	gk20a_instobj_unmap_sg(pgt->parent, pte, cnt);
}

static void
gk20a_vm_map_iommu(struct nvkm_vma *vma, struct nvkm_gpuobj *pgt,
		struct nvkm_mem *mem, u32 pte, dma_addr_t *list,
		void **priv, int index)
{
	struct nvkm_vm *vm = vma->vm;
	struct nvkm_mmu *mmu = vm->mmu;
	struct gk20a_mmu_priv *gk20a_mmu = (void *)mmu;
	struct nvkm_mm_node *node;
	struct nouveau_platform_device *plat;
	struct gk20a_big_page *page;
	int npages = 1 << (mmu->lpg_shift - mmu->spg_shift);
	int i, ret;
	u64 addr;

	plat = nv_device_to_platform(nv_device(&mmu->base));

	/*
	 * Check if the buffer is already mapped into IOMMU by other VM.
	 * If yes, map the mapped IOVA into the GVA of this VM and increase
	 * the reference count.
	 */
	page = gk20a_big_page_find(mmu, *list);
	if (page) {
		gk20a_big_page_get(mmu, page);
		addr = iommu_iova_to_phys(plat->gpu->iommu.domain, page->iova);
		BUG_ON(addr != page->phys);
		gk20a_vm_map(vma, pgt, mem, pte, page->iova, index);
		*priv = page;
		return;
	}

	*priv = kzalloc(sizeof(struct gk20a_big_page), GFP_KERNEL);
	if (!*priv) {
		nv_error(mmu, "failed to allocate private data\n");
		return;
	}

	page = *priv;
	page->phys = *list;
	page->mmu = mmu;
	kref_init(&page->ref);

	mutex_lock(&plat->gpu->iommu.mutex);
	ret = nvkm_mm_head(plat->gpu->iommu.mm,
			0,
			1,
			npages,
			npages,
			(1 << mmu->lpg_shift) >> 12,
			&node);
	mutex_unlock(&plat->gpu->iommu.mutex);
	if (ret) {
		nv_error(mmu, "failed to allocate iommu space\n");
		goto iommu_va_error;
	}

	for (i = 0; i < npages; i++, list++) {
		ret = iommu_map(plat->gpu->iommu.domain,
				(node->offset + i) << PAGE_SHIFT,
				*list,
				PAGE_SIZE,
				IOMMU_READ | IOMMU_WRITE);

		if (ret < 0) {
			nv_error(mmu, "failed to map iommu\n");
			i--;
			iommu_unmap(plat->gpu->iommu.domain,
					node->offset << PAGE_SHIFT, i * PAGE_SIZE);
			goto iommu_map_error;
		}

		nv_trace(mmu, "IOMMU: IOVA=0x%016llx-> IOMMU -> PA=%016llx\n",
				(u64)(node->offset + i) << PAGE_SHIFT, (u64)(*list));
	}

	addr = (u64)node->offset << PAGE_SHIFT;
	addr |= BIT_ULL(plat->gpu->iommu.translation_enable_bit);
	gk20a_vm_map(vma, pgt, mem, pte, addr, index);
	nv_trace(mmu, "%s(): MAP address 0x%016llx in GMMU\n", __func__, addr);

	page->node = node;
	page->iova = node->offset << PAGE_SHIFT;
	radix_tree_insert(&gk20a_mmu->page_tree, page->phys, page);

	return;

iommu_map_error:
	mutex_lock(&plat->gpu->iommu.mutex);
	nvkm_mm_free(plat->gpu->iommu.mm, &node);
	mutex_unlock(&plat->gpu->iommu.mutex);
iommu_va_error:
	kfree(priv);
	return;
}

/*
 * gk20a_vm_map_sg_iommu: aggregate 32 small pages(4K) into one big
 *                        page(128K) and map it to IOMMU and GMMU
 *
 * @vma: virtual memory address instance
 * @pgt: pinter to the big page table (PDE)
 * @mem: memory instance
 * @pte: page table entry to be updated
 * @iter: iterator to the sg table
 * @priv: private data for output
 *
 * No return value
 */
static void
gk20a_vm_map_sg_iommu(struct nvkm_vma *vma, struct nvkm_gpuobj *pgt,
		struct nvkm_mem *mem, u32 pte, struct sg_page_iter *iter,
		void **priv, int index)
{
	struct nvkm_vm *vm = vma->vm;
	struct nvkm_mmu *mmu = vm->mmu;
	struct gk20a_mmu_priv *gk20a_mmu = (void *)mmu;
	struct nvkm_mm_node *node;
	struct nouveau_platform_device *plat;
	struct gk20a_big_page *page;
	int npages = 1 << (mmu->lpg_shift - mmu->spg_shift);
	int i, ret;
	u64 addr;


	plat = nv_device_to_platform(nv_device(&mmu->base));

	/*
	 * Check if the buffer is already mapped into IOMMU by other VM.
	 * If yes, map the mapped IOVA into the GVA of this VM and increase
	 * the reference count.
	 */
	page = gk20a_big_page_find(mmu, sg_page_iter_dma_address(iter));
	if (page) {
		gk20a_big_page_get(mmu, page);
		addr = iommu_iova_to_phys(plat->gpu->iommu.domain, page->iova);
		BUG_ON(addr != page->phys);
		gk20a_vm_map(vma, pgt, mem, pte, page->iova, index);
		i = 0;
		while (i++ < (npages - 1))
			__sg_page_iter_next(iter);
		*priv = page;
		return;
	}

	*priv = kzalloc(sizeof(struct gk20a_big_page), GFP_KERNEL);
	if (!*priv) {
		nv_error(mmu, "failed to allocate private data\n");
		return;
	}

	page = *priv;
	/* sg paget iter should always point to the start of a big page */
	page->phys = sg_page_iter_dma_address(iter);
	page->mmu = mmu;
	kref_init(&page->ref);

	mutex_lock(&plat->gpu->iommu.mutex);
	ret = nvkm_mm_head(plat->gpu->iommu.mm,
			0,
			1,
			npages,
			npages,
			(1 << mmu->lpg_shift) >> 12,
			&node);
	mutex_unlock(&plat->gpu->iommu.mutex);
	if (ret) {
		nv_error(mmu, "failed to allocate iommu space\n");
		goto iommu_va_error;
	}

	for (i = 0; i < npages; i++) {
		dma_addr_t phys = sg_page_iter_dma_address(iter);

		ret = iommu_map(plat->gpu->iommu.domain,
				(node->offset + i) << PAGE_SHIFT,
				phys,
				PAGE_SIZE,
				IOMMU_READ | IOMMU_WRITE);

		if (ret < 0) {
			nv_error(mmu, "failed to map iommu\n");
			i--;
			iommu_unmap(plat->gpu->iommu.domain,
					node->offset << PAGE_SHIFT, i * PAGE_SIZE);
			goto iommu_map_error;
		}

		nv_trace(mmu, "IOMMU: IOVA=0x%016llx-> IOMMU -> PA=%016llx\n",
				(u64)(node->offset + i) << PAGE_SHIFT, (u64)phys);

		if ((i < npages - 1) && !__sg_page_iter_next(iter)) {
			nv_error(mmu, "failed to iterate sg table\n");
			goto iommu_map_error;
		}
	}

	addr = (u64)node->offset << PAGE_SHIFT;
	addr |= BIT_ULL(plat->gpu->iommu.translation_enable_bit);

	gk20a_vm_map(vma, pgt, mem, pte, addr, index);
	nv_trace(mmu, "%s(): MAP address 0x%016llx in GMMU\n", __func__, addr);

	page->node = node;
	page->iova = addr;
	radix_tree_insert(&gk20a_mmu->page_tree, page->phys, page);

	return;

iommu_map_error:
	mutex_lock(&plat->gpu->iommu.mutex);
	nvkm_mm_free(plat->gpu->iommu.mm, &node);
	mutex_unlock(&plat->gpu->iommu.mutex);
iommu_va_error:
	kfree(priv);
	return;
}

static void
gk20a_vm_update_kind(struct nvkm_vma *vma, struct nvkm_gpuobj *pgt,
		struct nvkm_mem *mem, u32 pte, struct sg_page_iter *iter,
		void *priv, int index)
{
	struct gk20a_big_page *page = priv;
	struct nvkm_mmu *mmu = vma->vm->mmu;
	int npages = 1 << (mmu->lpg_shift - mmu->spg_shift);
	int i = 0;

	gk20a_vm_map(vma, pgt, mem, pte, page->iova, index);
	while (i++ < (npages - 1))
		__sg_page_iter_next(iter);
}

static void
gk20a_vm_unmap_iommu(struct nvkm_vma *vma, void *priv)
{
	struct gk20a_big_page *page = priv;

	nv_trace(vma->vm->mmu, "%s() unmapping IOVA 0x%16llx\n", __func__,
			page->iova);
	kref_put(&page->ref, gk20a_big_page_put);

}

extern const u8 gf100_pte_storage_type_map[256];

static u32
gk20a_vm_uc_type(struct nvkm_mmu *mmu, u32 type)
{
	return mmu->storage_type_map[(u8)(type & 0xff)];
}

int
gk20a_mmu_ctor(struct nvkm_object *parent, struct nvkm_object *engine,
	       struct nvkm_oclass *oclass, void *data, u32 size,
	       struct nvkm_object **pobject)
{
	struct gk20a_mmu_priv *priv;
	struct nouveau_platform_device *plat;
	int ret;

	ret = nvkm_mmu_create(parent, engine, oclass, "VM", "vm", &priv);
	*pobject = nv_object(priv);
	if (ret)
		return ret;

	plat = nv_device_to_platform(nv_device(parent));
	if (plat->gpu->iommu.domain)
		priv->base.iommu_capable = true;

	priv->base.limit = 1ULL << 40;
	priv->base.dma_bits = 40;
	priv->base.pgt_bits  = 27 - 12;
	priv->base.spg_shift = 12;
	priv->base.lpg_shift = 17;
	priv->base.create = gf100_vm_create;
	priv->base.map_pgt = gf100_vm_map_pgt;
	priv->base.map = gf100_vm_map;
	priv->base.map_sg = gk20a_vm_map_sg;
	priv->base.map_iommu = gk20a_vm_map_iommu;
	priv->base.unmap_iommu = gk20a_vm_unmap_iommu;
	priv->base.map_sg_iommu = gk20a_vm_map_sg_iommu;
	priv->base.update_kind = gk20a_vm_update_kind;
	priv->base.unmap = gk20a_vm_unmap;
	priv->base.flush = gf100_vm_flush;
	priv->base.uc_type = gk20a_vm_uc_type;
	priv->base.storage_type_map = gf100_pte_storage_type_map;
	INIT_RADIX_TREE(&priv->page_tree, GFP_KERNEL);

	return 0;
}

struct nvkm_oclass
gk20a_mmu_oclass = {
	.handle = NV_SUBDEV(MMU, 0xea),
	.ofuncs = &(struct nvkm_ofuncs) {
		.ctor = gk20a_mmu_ctor,
		.dtor = _nvkm_mmu_dtor,
		.init = _nvkm_mmu_init,
		.fini = _nvkm_mmu_fini,
	},
};
