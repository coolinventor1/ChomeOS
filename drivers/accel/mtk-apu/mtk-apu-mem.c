/*
 * Copyright (c) 2023, MediaTek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <drm/drm_device.h>
#include <drm/drm_drv.h>
#include <uapi/drm/mtk_apu_accel.h>

#include "mtk-apu-mem.h"

static void mtk_apu_free_object(struct drm_gem_object *obj);

static const struct drm_gem_object_funcs mtk_apu_gem_funcs = {
	.free = mtk_apu_free_object,
//	.print_info = qaic_gem_print_info,
//	.mmap = qaic_gem_object_mmap,
//	.vm_ops = &drm_vm_ops,
};

static void mtk_apu_free_object(struct drm_gem_object *obj)
{
	pr_info("[Eric][%s][%d] free ++\n", __func__, __LINE__);
	drm_gem_object_release(obj);
	pr_info("[Eric][%s][%d] free 0x%lx\n", __func__, __LINE__, (uintptr_t)obj);
	kfree(obj);
}

#if 0
static struct mdw_mem *mdw_mem_create(void)
{
	struct mdw_mem *m = NULL;
//	struct mdw_device *mdev = mpriv->mdev;

	m = kzalloc(sizeof(*m), GFP_KERNEL);
	if (m) {
//		m->mpriv = mpriv;
		m->release = mdw_mem_delete;
		m->handle = -1;
		m->pool = NULL;
		INIT_LIST_HEAD(&m->p_chunk);
		mutex_init(&m->mtx);
		INIT_LIST_HEAD(&m->maps);
		mdw_mem_show(m);
//		mpriv->get(mpriv);
//		mutex_lock(&mdev->m_mtx);
//		list_add_tail(&m->d_node, &mdev->m_list);
//		mutex_unlock(&mdev->m_mtx);
	}

	return m;
}

struct mdw_mem *mdw_mem_alloc(uint32_t size, uint32_t align, uint64_t flags, bool need_handle)
{
	struct mdw_mem *m = NULL;
	int ret = -EINVAL;

//	mdw_trace_begin("apumdw:mem_alloc|size:%u align:%u",
//		size, align);

	/* create mem struct */
	m = mdw_mem_create();
	if (!m)
		goto out;

	/* setup in args */
	m->size = size;
	m->align = align;
	m->flags = flags;
//	m->type = type;
	m->belong_apu = true;
	m->need_handle = need_handle;
	list_add_tail(&m->u_item, &mpriv->mems);

	/* alloc mem */
//	ret = mdw_mem_alloc_internal(m);
//	if (ret || IS_ERR_OR_NULL(m->dbuf)) {
//		mdw_drv_err("alloc mem(%d/%d/%p) fail(%d)\n",
//			m->type, m->need_handle, m->dbuf, ret);
//		goto delete_mem;
//	}

	/* generate handle */
//	if (need_handle) {
//		ret = mdw_mem_gen_handle(m);
//		if (ret) {
//			mdw_drv_err("generate mem handle fail\n");
//			dma_buf_put(m->dbuf);
//			m = NULL;
//			goto out;
//		}
//	}

//	mdw_mem_show(m);
//	goto out;

//delete_mem:
	/* delete mem struct */
//	mdw_mem_release(m, true);
//	m = NULL;
//out:
//	mdw_trace_end();
	return m;
}
#endif

int mtk_apu_ceate_bo(struct drm_device *dev, void *data, struct drm_file *file_priv)
{
#if 0

#else
	struct mdw_mem_in *in;
	struct drm_gem_object *obj;
	int ret;
	u32 handle;

	pr_info("[Eric][%s][%d] dev_name(dev->dev) = %s ++\n", __func__, __LINE__, dev_name(dev->dev));

	in = (struct mdw_mem_in *)data;
	if (in) {
		pr_info("[Eric][%s][%d] in->alloc.size = %d\n", __func__, __LINE__, in->alloc.size);
		pr_info("[Eric][%s][%d] in->alloc.type = %d\n", __func__, __LINE__, in->alloc.type);
		pr_info("[Eric][%s][%d] in->alloc.align = %d\n", __func__, __LINE__, in->alloc.align);
		pr_info("[Eric][%s][%d] in->alloc.flags = %llu\n", __func__, __LINE__, in->alloc.flags);
		pr_info("[Eric][%s][%d] in->flags = 0x%llx\n", __func__, __LINE__, in->flags);
		pr_info("[Eric][%s][%d] in->op = 0x%x\n", __func__, __LINE__, in->op);
	}

	obj = kzalloc(sizeof(struct drm_gem_object), GFP_KERNEL);
	if (!obj) {
		pr_info("[Eric][%s][%d] kzalloc fail!!!!\n", __func__, __LINE__);
		return -ENOMEM;
	}

	drm_gem_private_object_init(dev, obj, PAGE_SIZE);
	obj->funcs = &mtk_apu_gem_funcs;
	
	ret = drm_gem_handle_create(file_priv, obj, &handle);
	if (ret) {
		pr_info("[Eric][%s][%d] drm_gem_handle_create fail!!!!\n", __func__, __LINE__);
		return -1;
	}

	drm_gem_object_put(obj);

	pr_info("[Eric][%s][%d] obj = 0x%lx, ret = %d --\n", __func__, __LINE__, (uintptr_t)obj, ret);

	return ret;
#endif
}
