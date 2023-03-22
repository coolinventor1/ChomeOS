// SPDX-License-Identifier: GPL-2.0
/*
 * DMABUF mtk_secure_heap exporter
 *
 * Copyright (C) 2022 MediaTek Inc.
 */

#define pr_fmt(fmt) "dma_heap: mtk_sec: "fmt

#include <linux/dma-buf.h>
#include <linux/dma-mapping.h>
#include <linux/dma-heap.h>
#include <linux/err.h>
#include <linux/module.h>
#include <linux/scatterlist.h>
#include <linux/slab.h>

#if IS_ENABLED(CONFIG_CMA)
#include <linux/cma.h>
#include <linux/of_reserved_mem.h>
#if IS_MODULE(CONFIG_DMABUF_HEAPS_MTK_SECURE)
#include <linux/of.h>
#include <linux/platform_device.h>
#endif	/* IS_MODULE(CONFIG_DMABUF_HEAPS_MTK_SECURE) */
#endif	/* CONFIG_CMA */
#include <linux/tee_drv.h>
#include <linux/uuid.h>
#include <uapi/linux/tee.h>

#include "kree_system.h"
#include "kree_memory.h"

#define TEEC_PAYLOAD_REF_COUNT	4

struct mtk_secure_heap_buffer {
	struct dma_heap		*heap;
	unsigned long		len;

	KREE_SECURECM_HANDLE	sec_handle;
};

struct mtk_secure_heap_attachment {
	struct sg_table		*table;
	bool			mapped;
};

struct mtk_secure_heap;

struct mtk_secure_heap_ops {
	int (*init_heap)(struct mtk_secure_heap *);
	int (*allocate)(struct mtk_secure_heap *, struct mtk_secure_heap_buffer *);
	void (*release)(struct mtk_secure_heap *, struct mtk_secure_heap_buffer *);
	int (*export_handle)(struct mtk_secure_heap_buffer *, struct sg_table *);
	void (*revoke_handle)(struct mtk_secure_heap_buffer *, struct sg_table *);
};

struct mtk_secure_heap {
	struct dma_heap		*heap;
	const char		*name;
	const struct mtk_secure_heap_ops *ops;

	const enum kree_mem_type mem_type;
	KREE_SESSION_HANDLE	mem_session;
	struct tee_context	*tee_ctx;

#if IS_ENABLED(CONFIG_CMA)
	const char		*mem_comp;	/* NULL for static secure memory */
	struct cma		*cma;
	struct page		*cma_page;
	unsigned long		cma_paddr;
	unsigned long		cma_size;
	/* for dynamic secure memory occupancy record */
	unsigned long		used_size;
	struct mutex		lock;
#endif	/* CONFIG_CMA */
};

static int
mtk_sec_heap_attach(struct dma_buf *dmabuf, struct dma_buf_attachment *attachment)
{
	struct mtk_secure_heap_buffer *sec_buf = dmabuf->priv;
	struct mtk_secure_heap_attachment *a;
	struct sg_table *table;
	int ret = 0;

	a = kzalloc(sizeof(*a), GFP_KERNEL);
	if (!a)
		return -ENOMEM;

	table = kzalloc(sizeof(*table), GFP_KERNEL);
	if (!table) {
		ret = -ENOMEM;
		goto err_free_attach;
	}

	ret = sg_alloc_table(table, 1, GFP_KERNEL);
	if (ret)
		goto err_free_sgt;
	sg_set_page(table->sgl, 0, sec_buf->len, 0);

	a->table = table;
	a->mapped = false;
	attachment->priv = a;

	return 0;

err_free_sgt:
	kfree(table);
err_free_attach:
	kfree(a);
	return ret;
}

static void
mtk_sec_heap_detach(struct dma_buf *dmabuf, struct dma_buf_attachment *attachment)
{
	struct mtk_secure_heap_attachment *a = attachment->priv;

	sg_free_table(a->table);
	kfree(a->table);
	kfree(a);
}

static struct sg_table *
mtk_sec_heap_map_dma_buf(struct dma_buf_attachment *attachment, enum dma_data_direction direction)
{
	struct mtk_secure_heap_attachment *a = attachment->priv;
	struct dma_buf *dmabuf = attachment->dmabuf;
	struct mtk_secure_heap_buffer *sec_buf = dmabuf->priv;
	struct sg_table *table = a->table;
	struct mtk_secure_heap *sec_heap;

	sec_heap = (struct mtk_secure_heap *)dma_heap_get_drvdata(sec_buf->heap);
	if (sec_heap->ops->export_handle(sec_buf, table))
		return NULL;

	a->mapped = true;
	return table;
}

static void
mtk_sec_heap_unmap_dma_buf(struct dma_buf_attachment *attachment, struct sg_table *table,
			   enum dma_data_direction direction)
{
	struct mtk_secure_heap_attachment *a = attachment->priv;
	struct dma_buf *dmabuf = attachment->dmabuf;
	struct mtk_secure_heap_buffer *sec_buf = dmabuf->priv;
	struct mtk_secure_heap *sec_heap;

	WARN_ON(a->table != table);

	sec_heap = (struct mtk_secure_heap *)dma_heap_get_drvdata(sec_buf->heap);
	a->mapped = false;
	sec_heap->ops->revoke_handle(sec_buf, table);
}

static int
mtk_sec_heap_dma_buf_begin_cpu_access(struct dma_buf *dmabuf, enum dma_data_direction direction)
{
	return -EPERM;
}

static int
mtk_sec_heap_dma_buf_end_cpu_access(struct dma_buf *dmabuf, enum dma_data_direction direction)
{
	return -EPERM;
}

static int
mtk_sec_heap_dma_buf_mmap(struct dma_buf *dmabuf, struct vm_area_struct *vma)
{
	return -EPERM;
}

static int
mtk_sec_heap_dma_buf_vmap(struct dma_buf *dmabuf, struct dma_buf_map *map)
{
	return -EPERM;
}

static void
mtk_sec_heap_dma_buf_vunmap(struct dma_buf *dmabuf, struct dma_buf_map *map)
{
}

static void mtk_sec_heap_free(struct dma_buf *dmabuf)
{
	struct mtk_secure_heap_buffer *sec_buf = dmabuf->priv;
	struct mtk_secure_heap *sec_heap;

	sec_heap = (struct mtk_secure_heap *)dma_heap_get_drvdata(sec_buf->heap);
	sec_heap->ops->release(sec_heap, sec_buf);
	kfree(sec_buf);
}

static const struct dma_buf_ops mtk_sec_heap_buf_ops = {
	.attach		= mtk_sec_heap_attach,
	.detach		= mtk_sec_heap_detach,
	.map_dma_buf	= mtk_sec_heap_map_dma_buf,
	.unmap_dma_buf	= mtk_sec_heap_unmap_dma_buf,
	.begin_cpu_access = mtk_sec_heap_dma_buf_begin_cpu_access,
	.end_cpu_access	= mtk_sec_heap_dma_buf_end_cpu_access,
	.mmap		= mtk_sec_heap_dma_buf_mmap,
	.vmap		= mtk_sec_heap_dma_buf_vmap,
	.vunmap		= mtk_sec_heap_dma_buf_vunmap,
	.release	= mtk_sec_heap_free,
};

static struct dma_buf *
mtk_sec_heap_allocate(struct dma_heap *heap, unsigned long len,
		      unsigned long fd_flags, unsigned long heap_flags)
{
	struct mtk_secure_heap *sec_heap = dma_heap_get_drvdata(heap);
	struct mtk_secure_heap_buffer *sec_buf;
	DEFINE_DMA_BUF_EXPORT_INFO(exp_info);
	struct dma_buf *dmabuf;
	int ret;

	sec_buf = kzalloc(sizeof(*sec_buf), GFP_KERNEL);
	if (!sec_buf)
		return ERR_PTR(-ENOMEM);

	sec_buf->len = len;
	sec_buf->heap = heap;

	ret = sec_heap->ops->allocate(sec_heap, sec_buf);
	if (ret)
		goto err_free_buf;

	exp_info.exp_name = dma_heap_get_name(sec_buf->heap);
	exp_info.ops = &mtk_sec_heap_buf_ops;
	exp_info.size = sec_buf->len;
	exp_info.flags = fd_flags;
	exp_info.priv = sec_buf;

	dmabuf = dma_buf_export(&exp_info);
	if (IS_ERR(dmabuf)) {
		ret = PTR_ERR(dmabuf);
		goto err_free_sec_mem;
	}

	return dmabuf;

err_free_sec_mem:
	sec_heap->ops->release(sec_heap, sec_buf);
err_free_buf:
	kfree(sec_buf);
	return ERR_PTR(ret);
}

static const struct dma_heap_ops mtk_sec_heap_ops = {
	.allocate	= mtk_sec_heap_allocate,
};

static int
mtk_kree_chunkmem_service_call(struct tee_context *tee_ctx, KREE_SESSION_HANDLE session,
			       uint32_t command, struct tee_param *params)
{
	struct tee_ioctl_invoke_arg arg;
	int ret;

	memset(&arg, 0, sizeof(arg));
	arg.num_params = TEEC_PAYLOAD_REF_COUNT;
	arg.session = (u32)session;
	arg.func = command;

	ret = tee_client_invoke_func(tee_ctx, &arg, params);
	if (!ret && arg.ret) {
		pr_err("%s(): ret %d:%d\n", __func__, arg.ret, arg.ret_origin);
		ret = -EFAULT;
	}

	return ret;
}

static int
mtk_kree_chunkmem_allocate(struct mtk_secure_heap *sec_heap,
			   struct mtk_secure_heap_buffer *sec_buf)
{
	KREE_SESSION_HANDLE mem_session = sec_heap->mem_session;
	struct tee_param params[TEEC_PAYLOAD_REF_COUNT];
	struct tee_shm *shm;
	uint32_t name_size;
	char *name = NULL;
	int ret;
#if IS_ENABLED(CONFIG_CMA)
	bool init_alloc = false;

	if (sec_heap->cma) {
		mutex_lock(&sec_heap->lock);
		if (sec_heap->used_size)
			goto add_used_size;

		sec_heap->cma_page = cma_alloc(sec_heap->cma,
					       (sec_heap->cma_size >> PAGE_SHIFT),
					       get_order(PAGE_SIZE), false);
		if (!sec_heap->cma_page) {
			mutex_unlock(&sec_heap->lock);
			pr_err("%s: cma_alloc fail\n", __func__);
			return -ENOMEM;
		}
		init_alloc = true;
add_used_size:
		sec_heap->used_size += sec_buf->len;
		mutex_unlock(&sec_heap->lock);
	}
#endif /* CONFIG_CMA */

	name_size = strlen(sec_heap->name) + 1;
	name = kzalloc(name_size, GFP_KERNEL);
	if (!name) {
		ret = -ENOMEM;
		goto out;
	}

	shm = tee_shm_register_kernel_buf(sec_heap->tee_ctx, (void *)name, name_size);
	if (IS_ERR(shm)) {
		ret = PTR_ERR(shm);
		pr_err("%s: register share mem failed, ret=%d\n",
		       sec_heap->name, ret);
		goto out;
	}
	memcpy(name, sec_heap->name, name_size);

	memset(params, 0, sizeof(params));
	params[0].attr = TEE_IOCTL_PARAM_ATTR_TYPE_VALUE_INPUT;
	params[0].u.value.a = SZ_4K;			/* alignment as 4K */
	params[0].u.value.b = sec_heap->mem_type;	/* memory type */
	params[1].attr = TEE_IOCTL_PARAM_ATTR_TYPE_VALUE_INPUT;
	params[1].u.value.a = sec_buf->len;		/* size */
	params[2].attr = TEE_IOCTL_PARAM_ATTR_TYPE_MEMREF_INPUT;
	params[2].u.memref.shm = shm;
	params[2].u.memref.size = name_size;
	params[2].u.memref.shm_offs = 0;
	params[3].attr = TEE_IOCTL_PARAM_ATTR_TYPE_VALUE_INOUT;
#if IS_ENABLED(CONFIG_CMA)
	if (init_alloc) {
		params[3].u.value.a = sec_heap->cma_paddr;
		params[3].u.value.b = sec_heap->cma_size;
	}
#endif

	/* Always to request zeroed buffer */
	ret = mtk_kree_chunkmem_service_call(sec_heap->tee_ctx, mem_session,
					     TZCMD_MEM_SECURECM_ZALLOC_WITH_TAG, params);
	if (ret) {
		pr_err("%s: allocation failed, len=0x%lx, ret=%d\n",
		       sec_heap->name, sec_buf->len, ret);
		ret = -ENOMEM;
		goto free_shm;
	}
	sec_buf->sec_handle = (KREE_SECURECM_HANDLE)params[3].u.value.a;

free_shm:
	tee_shm_free(shm);
out:
	kfree(name);
#if IS_ENABLED(CONFIG_CMA)
	if (ret && sec_heap->cma) {
		mutex_lock(&sec_heap->lock);
		sec_heap->used_size -= sec_buf->len;
		if (!sec_heap->used_size)
			cma_release(sec_heap->cma, sec_heap->cma_page,
				    (sec_heap->cma_size >> PAGE_SHIFT));
		mutex_unlock(&sec_heap->lock);
	}
#endif
	return ret;
}

static void
mtk_kree_chunkmem_release(struct mtk_secure_heap *sec_heap,
			  struct mtk_secure_heap_buffer *sec_buf)
{
	KREE_SESSION_HANDLE mem_session = sec_heap->mem_session;
	struct tee_param params[TEEC_PAYLOAD_REF_COUNT];
	int ret;

	memset(params, 0, sizeof(params));
	params[0].attr = TEE_IOCTL_PARAM_ATTR_TYPE_VALUE_INPUT;
	params[0].u.value.a = sec_buf->sec_handle;
	params[1].attr = TEE_IOCTL_PARAM_ATTR_TYPE_VALUE_OUTPUT;
	params[2].attr = TEE_IOCTL_PARAM_ATTR_TYPE_NONE;
	params[3].attr = TEE_IOCTL_PARAM_ATTR_TYPE_NONE;

	ret = mtk_kree_chunkmem_service_call(sec_heap->tee_ctx, mem_session,
					     TZCMD_MEM_SECURECM_UNREF, params);
	if (ret) {
		pr_err("%s: unreference failed, ret=%d\n", sec_heap->name, ret);
		return;
	}

#if IS_ENABLED(CONFIG_CMA)
	if (!sec_heap->cma)
		return;

	mutex_lock(&sec_heap->lock);
	sec_heap->used_size -= sec_buf->len;
	if (!sec_heap->used_size)
		cma_release(sec_heap->cma, sec_heap->cma_page,
			    (sec_heap->cma_size >> PAGE_SHIFT));
	sec_heap->cma_page = NULL;
	mutex_unlock(&sec_heap->lock);
#endif /* CONFIG_CMA */
}

static int mtk_kree_secure_memory_match(struct tee_ioctl_version_data *t, const void *v)
{
	return 1;
}

static int mtk_kree_secure_memory_init_heap(struct mtk_secure_heap *sec_heap)
{
	struct tee_param t_param[TEEC_PAYLOAD_REF_COUNT];
	struct tee_ioctl_open_session_arg arg;
	uuid_t ta_mem_uuid;
	int ret;

#if IS_ENABLED(CONFIG_CMA)
	if (sec_heap->mem_comp && !sec_heap->cma)
		return -ENXIO;

	sec_heap->cma_page = NULL;
	sec_heap->used_size = 0;
#endif

	sec_heap->tee_ctx = tee_client_open_context(NULL, mtk_kree_secure_memory_match,
						    NULL, NULL);
	if (IS_ERR(sec_heap->tee_ctx)) {
		pr_err("%s: open context failed, ret=%d\n", sec_heap->name,
		       PTR_ERR(sec_heap->tee_ctx));
		return -EFAULT;
	}

	memset(&arg, 0, sizeof(arg));
	arg.num_params = TEEC_PAYLOAD_REF_COUNT;
	arg.clnt_login = TEE_IOCTL_LOGIN_PUBLIC;
	uuid_parse(TZ_TA_MEM_UUID, &ta_mem_uuid);
	memcpy(&arg.uuid, &ta_mem_uuid.b, sizeof(ta_mem_uuid));
	memset(t_param, 0, sizeof(t_param));

	ret = tee_client_open_session(sec_heap->tee_ctx, &arg, t_param);
	if (ret || arg.ret) {
		pr_err("%s: open session failed, ret=%d:%d\n",
		       sec_heap->name, ret, arg.ret);
		return -EFAULT;
	}
	sec_heap->mem_session = arg.session;

#if IS_ENABLED(CONFIG_CMA)
	mutex_init(&sec_heap->lock);
#endif

	return 0;
}

static int
mtk_kree_secure_memory_export_handle(struct mtk_secure_heap_buffer *sec_buf,
				     struct sg_table *table)
{
	/* Export secure buffer handle by dma address of sg_table. */
	sg_dma_address(table->sgl) = sec_buf->sec_handle;
	sg_dma_len(table->sgl) = sec_buf->len;
	return 0;
}

static void
mtk_kree_secure_memory_revoke_handle(struct mtk_secure_heap_buffer *sec_buf,
				     struct sg_table *table)
{
	sg_dma_address(table->sgl) = 0;
}

static const struct mtk_secure_heap_ops mtk_kree_chunkmem_ops = {
	.init_heap		= mtk_kree_secure_memory_init_heap,
	.allocate		= mtk_kree_chunkmem_allocate,
	.release		= mtk_kree_chunkmem_release,
	.export_handle		= mtk_kree_secure_memory_export_handle,
	.revoke_handle		= mtk_kree_secure_memory_revoke_handle,
};

static struct mtk_secure_heap mtk_sec_heap[] = {
	{
		.name		= "mtk_svp",
		.mem_type	= KREE_MEM_SEC_CM_TZ,
		.ops		= &mtk_kree_chunkmem_ops,
	},
#if IS_ENABLED(CONFIG_CMA)
	{
		.name		= "mtk_svp_cma",
		.mem_type	= KREE_MEM_SEC_CM_CMA,
		.ops		= &mtk_kree_chunkmem_ops,
		.mem_comp	= "mediatek,secure_cma_chunkmem",
	},
#endif
};

#if IS_ENABLED(CONFIG_CMA)

#if IS_MODULE(CONFIG_DMABUF_HEAPS_MTK_SECURE)

static int mtk_kree_cma_heap_memory_probe(struct platform_device *pdev)
{
	struct mtk_secure_heap *sec_heap;
	struct device_node *rmem_node;
	struct reserved_mem *rmem;
	unsigned int heap_nr;
	int ret = -ENODEV;

	rmem_node = of_parse_phandle(pdev->dev.of_node, "memory-region", 0);
	if (!rmem_node)
		return -EINVAL;

	rmem = of_reserved_mem_lookup(rmem_node);
	if (!rmem) {
		of_node_put(rmem_node);
		return -EFAULT;
	}

	for (sec_heap = mtk_sec_heap, heap_nr = 0; heap_nr < ARRAY_SIZE(mtk_sec_heap);
	     sec_heap++, heap_nr++) {
		if (!sec_heap->mem_comp ||
		    !of_device_is_compatible(rmem_node, sec_heap->mem_comp))
			continue;
		sec_heap->cma = (struct cma *)rmem->priv;
		sec_heap->cma_paddr = rmem->base;
		sec_heap->cma_size = rmem->size;
		pr_debug("get 0x%lx for %s\n", sec_heap->cma_size, sec_heap->name);
		ret = 0;
		break;
	}
	of_node_put(rmem_node);

	return 0;
}

static const struct of_device_id mtk_kree_cma_heap_of_match[] = {
	{ .compatible = "mediatek,secure_heap", },
	{}
};
MODULE_DEVICE_TABLE(of, mtk_kree_cma_heap_of_match);

static struct platform_driver mtk_kree_cma_heap_driver = {
	.probe = mtk_kree_cma_heap_memory_probe,
	.driver = {
		.name = "mtk-kree-cma-heap",
		.owner = THIS_MODULE,
#if IS_ENABLED(CONFIG_OF)
		.of_match_table = mtk_kree_cma_heap_of_match,
#endif
	},
};

#else	/* CONFIG_DMABUF_HEAPS_MTK_SECURE is built-in */

static int __init _mtk_kree_cma_heap_memory_init(struct reserved_mem *rmem,
						 const enum kree_mem_type mem_type)
{
	struct mtk_secure_heap *sec_heap = NULL;
	unsigned int heap_nr;
	int ret = 0;

	for (heap_nr = 0; heap_nr < ARRAY_SIZE(mtk_sec_heap); heap_nr++) {
		if (mtk_sec_heap[heap_nr].mem_type != mem_type)
			continue;
		sec_heap = &mtk_sec_heap[heap_nr];
		break;
	}
	if (!sec_heap)
		return -EPERM;

	ret = cma_init_reserved_mem(rmem->base, rmem->size, 0, sec_heap->name,
				    &sec_heap->cma);
	if (ret) {
		pr_err("%s: %s set up CMA fail\n", __func__, rmem->name);
		return ret;
	}
	sec_heap->cma_paddr = rmem->base;
	sec_heap->cma_size = rmem->size;

	pr_debug("get 0x%lx for %s\n", sec_heap->cma_size, sec_heap->name);

	return 0;
}

static int __init mtk_kree_cma_chunkmem_init(struct reserved_mem *rmem)
{
	return _mtk_kree_cma_heap_memory_init(rmem, KREE_MEM_SEC_CM_CMA);
}

RESERVEDMEM_OF_DECLARE(mtk_kree_cma_chunkmem, "mediatek,secure_cma_chunkmem",
		       mtk_kree_cma_chunkmem_init);

#endif /* CONFIG_MTK_ION_CHUNK_HEAP is module */
#endif /* CONFIG_CMA */

static int mtk_sec_heap_init(void)
{
	struct mtk_secure_heap *sec_heap = mtk_sec_heap;
	struct dma_heap_export_info exp_info;
	struct dma_heap *heap;
	unsigned int i;
	int ret;

#if (IS_ENABLED(CONFIG_CMA) && IS_MODULE(CONFIG_DMABUF_HEAPS_MTK_SECURE))
	ret = platform_driver_register(&mtk_kree_cma_heap_driver);
	if (ret) {
		pr_err("%s: driver register fail %d\n", __func__, ret);
		return ret;
	}
#endif

	for (i = 0; i < ARRAY_SIZE(mtk_sec_heap); i++, sec_heap++) {
		ret = sec_heap->ops->init_heap(sec_heap);
		if (ret == -ENXIO)	/* cma memory is not supported for this heap */
			continue;
		else if (ret)
			return ret;

		exp_info.name = sec_heap->name;
		exp_info.ops = &mtk_sec_heap_ops;
		exp_info.priv = (void *)sec_heap;

		heap = dma_heap_add(&exp_info);
		if (IS_ERR(heap))
			return PTR_ERR(heap);

		sec_heap->heap = heap;
		pr_debug("add %s heap success\n", sec_heap->name);
	}

	return 0;
}
#if IS_MODULE(CONFIG_DMABUF_HEAPS_MTK_SECURE)
module_init(mtk_sec_heap_init);
#else
late_initcall(mtk_sec_heap_init);
#endif
MODULE_DESCRIPTION("MediaTek DMA Secure Heap Driver");
MODULE_LICENSE("GPL v2");
