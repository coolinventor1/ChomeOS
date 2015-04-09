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

#include <subdev/fb.h>
#include <subdev/ltc.h>
#include <subdev/mmu.h>

#ifdef __KERNEL__
#include <linux/iommu.h>
#include <nouveau_platform.h>
#endif

#include "gf100.h"

struct gk20a_iommu_mapping {
	u64 iova;
	u64 phys;
	struct kref ref;
	struct list_head head;
	struct nvkm_mmu *mmu;
	struct nvkm_mm_node *node;
};

/* XXX: Use RB tree later*/
static LIST_HEAD(gk20a_iommu_mapping_list);

static struct gk20a_iommu_mapping*
gk20a_vm_find_iommu_mapping(dma_addr_t addr)
{
	struct gk20a_iommu_mapping *mapping;

	list_for_each_entry(mapping, &gk20a_iommu_mapping_list, head) {
		if (unlikely(mapping->phys == addr))
			return mapping;
	}

	return NULL;
}

static void
gk20a_vm_get_iommu_mapping(struct gk20a_iommu_mapping *mapping)
{
	nv_debug(mapping->mmu, "%s()\n", __func__);
	kref_get(&mapping->ref);
}

static void
gk20a_vm_put_iommu_mapping(struct kref *ref)
{
	struct gk20a_iommu_mapping *mapping = container_of(ref,
			struct gk20a_iommu_mapping, ref);
	struct nvkm_mmu *mmu = mapping->mmu;
	struct nouveau_platform_device *plat;
	int ret;

	plat = nv_device_to_platform(nv_device(&mmu->base));

	mutex_lock(&plat->gpu->iommu.mutex);

	ret = iommu_unmap(plat->gpu->iommu.domain, mapping->iova,
			1 << mmu->lpg_shift);
	WARN(ret != 1 << mmu->lpg_shift,
			"failed to unmap IOMMU address 0x%16llx, ret=%d\n",
			mapping->iova, ret);

	nvkm_mm_free(plat->gpu->iommu.mm, &mapping->node);
	mutex_unlock(&plat->gpu->iommu.mutex);

	kfree(mapping);
}

static void
gk20a_vm_map(struct nvkm_vma *vma, struct nvkm_gpuobj *pgt,
		struct nvkm_mem *mem, u32 pte, u64 list)
{
	/* Disble caching for now */
	u32 target = BIT(0);
	u64 phys;

	pte <<= 3;
	phys = gf100_vm_addr(vma, list, mem->memtype, target);

	if (mem->tag) {
		struct nvkm_ltc *ltc = nvkm_ltc(vma->vm->mmu);
		u32 tag = mem->tag->offset;
		phys |= (u64)tag << (32 + 12);
		ltc->tags_clear(ltc, tag, 1);
	}

	nv_wo32(pgt, pte + 0, lower_32_bits(phys));
	nv_wo32(pgt, pte + 4, upper_32_bits(phys));
}

static void
gk20a_vm_map_iommu(struct nvkm_vma *vma, struct nvkm_gpuobj *pgt,
		struct nvkm_mem *mem, u32 pte, dma_addr_t *list,
		void **priv)
{
	struct nvkm_vm *vm = vma->vm;
	struct nvkm_mmu *mmu = vm->mmu;
	struct nvkm_mm_node *node;
	struct nouveau_platform_device *plat;
	struct gk20a_iommu_mapping *p;
	int npages = 1 << (mmu->lpg_shift - mmu->spg_shift);
	int i, ret;
	u64 addr;

	plat = nv_device_to_platform(nv_device(&mmu->base));

	*priv = kzalloc(sizeof(struct gk20a_iommu_mapping), GFP_KERNEL);
	if (!*priv)
		return;

	mutex_lock(&plat->gpu->iommu.mutex);
	ret = nvkm_mm_head(plat->gpu->iommu.mm,
			0,
			1,
			npages,
			npages,
			(1 << mmu->lpg_shift) >> 12,
			&node);
	if (ret) {
		mutex_unlock(&plat->gpu->iommu.mutex);
		return;
	}

	for (i = 0; i < npages; i++, list++) {
		ret = iommu_map(plat->gpu->iommu.domain,
				(node->offset + i) << PAGE_SHIFT,
				*list,
				PAGE_SIZE,
				IOMMU_READ | IOMMU_WRITE);

		if (ret < 0) {
			mutex_unlock(&plat->gpu->iommu.mutex);
			return;
		}

		nv_trace(mmu, "IOMMU: IOVA=0x%016llx-> IOMMU -> PA=%016llx\n",
				(u64)(node->offset + i) << PAGE_SHIFT, (u64)(*list));
	}
	mutex_unlock(&plat->gpu->iommu.mutex);

	addr = (u64)node->offset << PAGE_SHIFT;
	addr |= BIT_ULL(plat->gpu->iommu.addr_bit);
	nv_debug(mmu, "%s(): MAP address 0x%016llx in GMMU\n", __func__, addr);

	gk20a_vm_map(vma, pgt, mem, pte, addr);

	p = *priv;
	p->node = node;
	p->iova = node->offset << PAGE_SHIFT;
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
		void **priv)
{
	struct nvkm_vm *vm = vma->vm;
	struct nvkm_mmu *mmu = vm->mmu;
	struct nvkm_mm_node *node;
	struct nouveau_platform_device *plat;
	struct gk20a_iommu_mapping *p;
	int npages = 1 << (mmu->lpg_shift - mmu->spg_shift);
	int i, ret;
	u64 addr;

	p = gk20a_vm_find_iommu_mapping(sg_page_iter_dma_address(iter));
	if (p) {
		gk20a_vm_get_iommu_mapping(p);
		gk20a_vm_map(vma, pgt, mem, pte, p->iova);
		return;
	}

	*priv = kzalloc(sizeof(struct gk20a_iommu_mapping), GFP_KERNEL);
	if (!*priv) {
		WARN(1, "failed to allocate private data\n");
		return;
	}

	p = *priv;
	/* sg paget iter should always point to the start of a big page */
	p->phys = sg_page_iter_dma_address(iter);
	p->mmu = mmu;
	kref_init(&p->ref);

	plat = nv_device_to_platform(nv_device(&mmu->base));

	mutex_lock(&plat->gpu->iommu.mutex);
	ret = nvkm_mm_head(plat->gpu->iommu.mm,
			0,
			1,
			npages,
			npages,
			(1 << mmu->lpg_shift) >> 12,
			&node);
	//mutex_unlock(&plat->gpu->iommu.mutex);
	if (ret) {
		mutex_unlock(&plat->gpu->iommu.mutex);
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
			mutex_unlock(&plat->gpu->iommu.mutex);
			nv_error(mmu, "failed to iommu map\n");
			goto iommu_map_error;
		}

		nv_trace(mmu, "IOMMU: IOVA=0x%016llx-> IOMMU -> PA=%016llx\n",
				(u64)(node->offset + i) << PAGE_SHIFT, (u64)phys);

		if ((i < npages - 1) && !__sg_page_iter_next(iter)) {
			mutex_unlock(&plat->gpu->iommu.mutex);
			nv_error(mmu, "failed to iterate sg table\n");
			goto iommu_map_error;
		}
	}
	mutex_unlock(&plat->gpu->iommu.mutex);

	addr = (u64)node->offset << PAGE_SHIFT;
	addr |= BIT_ULL(plat->gpu->iommu.addr_bit);

	gk20a_vm_map(vma, pgt, mem, pte, addr);

	p->node = node;
	p->iova = addr;

	return;

iommu_map_error:
iommu_va_error:
	kfree(priv);
	return;
}

static void
gk20a_vm_update_kind(struct nvkm_vma *vma, struct nvkm_gpuobj *pgt,
		struct nvkm_mem *mem, u32 pte, void *priv)
{
	struct gk20a_iommu_mapping *p = priv;

	nv_trace(vma->vm->mmu, "%s()\n", __func__);

	gk20a_vm_map(vma, pgt, mem, pte, p->iova);
}

static void
gk20a_vm_unmap_iommu(struct nvkm_vma *vma, void *priv)
{
	struct gk20a_iommu_mapping *p = priv;

	kref_put(&p->ref, gk20a_vm_put_iommu_mapping);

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
	struct gf100_mmu_priv *priv;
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
	priv->base.map_sg = gf100_vm_map_sg;
	priv->base.map_iommu = gk20a_vm_map_iommu;
	priv->base.unmap_iommu = gk20a_vm_unmap_iommu;
	priv->base.map_sg_iommu = gk20a_vm_map_sg_iommu;
	priv->base.update_kind = gk20a_vm_update_kind;
	priv->base.unmap = gf100_vm_unmap;
	priv->base.flush = gf100_vm_flush;
	priv->base.uc_type = gk20a_vm_uc_type;
	priv->base.storage_type_map = gf100_pte_storage_type_map;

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
