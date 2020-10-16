// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2020, The Linux Foundation. All rights reserved.
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 */

#include <linux/slab.h>
#include <linux/mm.h>
#include <linux/scatterlist.h>
#include <linux/dma-buf.h>

#include <media/cam_req_mgr.h>

#include "cam_buf_mgr.h"

struct ion_vma_list {
	struct list_head list;
	struct vm_area_struct *vma;
};

/**
 * struct cbm_context - camera buffer manager context
 *
 * @nodes:     an rb tree of all the existing nodes
 * @t_lock:    lock protecting the tree of nodes
 * @gfp_mask:  page alocation mask
 */
struct cbm_context {
	struct rb_root nodes;
	struct mutex t_lock;	/* table lock */
	gfp_t gfp_mask;
};

/**
 * struct cbm_buffer - metadata for a buffer
 *
 * @node:     node in the CBM nodes tree
 * @flags:    buffer specific flags
 * @size:     size of the buffer
 * @b_lock:   protects the camera buffer fields
 * @kmap_cnt: number of times the buffer is mapped to the kernel
 * @vaddr:    the kernel mapping if kmap_cnt is not zero
 * @sg_table: the sg table for the buffer
 * @vmas:     list of vma's mapping this buffer
 * @ctx:      reference to CBM
 */
struct cbm_buffer {
	struct rb_node node;
	unsigned long flags;
	size_t size;
	struct mutex b_lock;	/* buffer lock */
	int kmap_cnt;
	void *vaddr;
	struct sg_table *sg_table;
	struct list_head attachments;
	struct list_head vmas;
	struct cbm_context *ctx;
};

struct page_info {
	struct page *page;
	struct list_head list;
};

struct pages_mem {
	struct page **pages;
	u32 size;
};

struct cbm_dma_buf_attachment {
	struct device *dev;
	struct sg_table *table;
	struct list_head list;
	bool dma_mapped;
};

static struct cbm_context *idev;

static void _cbm_vm_open(struct vm_area_struct *vma)
{
	struct cbm_buffer *buffer = vma->vm_private_data;
	struct ion_vma_list *vma_list;

	vma_list = kmalloc(sizeof(*vma_list), GFP_KERNEL);
	if (!vma_list)
		return;

	vma_list->vma = vma;
	mutex_lock(&buffer->b_lock);
	list_add(&vma_list->list, &buffer->vmas);
	mutex_unlock(&buffer->b_lock);
}

static void _cbm_vm_close(struct vm_area_struct *vma)
{
	struct cbm_buffer *buffer = vma->vm_private_data;
	struct ion_vma_list *vma_list, *tmp;

	mutex_lock(&buffer->b_lock);
	list_for_each_entry_safe(vma_list, tmp, &buffer->vmas, list) {
		if (vma_list->vma != vma)
			continue;
		list_del(&vma_list->list);
		kfree(vma_list);
		break;
	}
	mutex_unlock(&buffer->b_lock);
}

static const struct vm_operations_struct cbm_vma_ops = {
	.open  = _cbm_vm_open,
	.close = _cbm_vm_close,
};

static void _cbm_cbuf_free(struct cbm_buffer *buffer)
{
	struct sg_table *table = buffer->sg_table;
	struct scatterlist *sg;
	int i;

	for_each_sg(table->sgl, sg, table->nents, i)
		__free_pages(sg_page(sg), 0);
	sg_free_table(table);
	kfree(table);
}

static void _cbm_cbuf_destroy(struct cbm_buffer *buffer)
{
	struct cbm_context *ctx = buffer->ctx;

	mutex_lock(&ctx->t_lock);
	rb_erase(&buffer->node, &ctx->nodes);
	mutex_unlock(&ctx->t_lock);

	if (buffer->kmap_cnt > 0) {
		pr_warn_ratelimited("Likely missing a call to map\n");
		vunmap(buffer->vaddr);
	}
	_cbm_cbuf_free(buffer);
	kfree(buffer);
}

static struct page_info *_cbm_cbuf_info_alloc(struct cbm_context *ctx,
					      struct cbm_buffer *buffer,
					      unsigned long size)
{
	struct page *page;
	struct page_info *info;

	info = kmalloc(sizeof(*info), GFP_KERNEL);
	if (!info)
		return ERR_PTR(-ENOMEM);

	page = alloc_page(ctx->gfp_mask);
	if (IS_ERR(page))
		goto err_info_free;

	info->page = page;
	INIT_LIST_HEAD(&info->list);
	return info;

err_info_free:
	kfree(info);
	return ERR_PTR(-ENOMEM);
}

static unsigned int _cbm_cbuf_info_process(struct page_info *info,
					   struct scatterlist *sg,
					   struct scatterlist *sg_sync,
					   struct pages_mem *data,
					   unsigned int i)
{
	struct page *page = info->page;

	if (sg_sync) {
		sg_set_page(sg_sync, page, PAGE_SIZE, 0);
		sg_dma_address(sg_sync) = page_to_phys(page);
	}

	sg_set_page(sg, page, PAGE_SIZE, 0);
	sg_dma_address(sg) = page_to_phys(page);

	if (data)
		data->pages[i++] = nth_page(page, 0);

	list_del(&info->list);
	kfree(info);

	return i;
}

static int _cbm_cbuf_pages_alloc(struct pages_mem *pages_mem)
{
	struct page **pages;
	unsigned int page_tbl_size;

	page_tbl_size = sizeof(struct page *) * (pages_mem->size >> PAGE_SHIFT);
	pages = kmalloc(page_tbl_size, GFP_KERNEL);
	if (!pages)
		return -ENOMEM;

	pages_mem->pages = pages;

	return 0;
}

static void _cbm_cbuf_pages_free(struct pages_mem *pages_mem)
{
	kvfree(pages_mem->pages);
}

static int _cbm_cbuf_alloc(struct cbm_context *ctx, struct cbm_buffer *buffer,
			   unsigned long size, unsigned long flags)
{
	struct sg_table table_sync = {0};
	struct scatterlist *sg;
	struct scatterlist *sg_sync;
	struct list_head pages;
	struct page_info *info;
	unsigned int nents_sync = 0;
	unsigned long size_remaining = PAGE_ALIGN(size);
	struct pages_mem data;
	int i = 0;
	int ret = -ENOMEM;

	if (size / PAGE_SIZE > totalram_pages() / 2)
		return -ENOMEM;

	data.size = 0;
	INIT_LIST_HEAD(&pages);

	while (size_remaining > 0) {
		info = _cbm_cbuf_info_alloc(ctx, buffer, size_remaining);
		if (IS_ERR(info)) {
			ret = PTR_ERR(info);
			goto err_info_free;
		}
		list_add_tail(&info->list, &pages);
		data.size += PAGE_SIZE;
		++nents_sync;
		size_remaining -= PAGE_SIZE;
		i++;
	}

	ret = _cbm_cbuf_pages_alloc(&data);
	if (ret)
		goto err_info_free;

	buffer->sg_table = kzalloc(sizeof(*buffer->sg_table), GFP_KERNEL);
	if (!buffer->sg_table) {
		ret = -ENOMEM;
		goto err_cbuf_pages_free;
	}

	ret = sg_alloc_table(buffer->sg_table, i, GFP_KERNEL);
	if (ret)
		goto err_sgt_free;

	if (nents_sync) {
		ret = sg_alloc_table(&table_sync, nents_sync, GFP_KERNEL);
		if (ret)
			goto err_sg_table_free;
	}

	i = 0;
	sg = buffer->sg_table->sgl;
	sg_sync = table_sync.sgl;

	do {
		info = list_first_entry_or_null(&pages, struct page_info, list);
		i = _cbm_cbuf_info_process(info, sg, sg_sync, &data, i);
		sg_sync = sg_next(sg_sync);
		sg	= sg_next(sg);
	} while (sg);

	if (nents_sync)
		sg_free_table(&table_sync);
	_cbm_cbuf_pages_free(&data);

	return 0;

err_sg_table_free:
	sg_free_table(buffer->sg_table);
err_sgt_free:
	kfree(buffer->sg_table);
err_cbuf_pages_free:
	_cbm_cbuf_pages_free(&data);
err_info_free:
	__free_pages(info->page, 0);
	kfree(info);

	return ret;
}

static void _cbm_cbuf_add(struct cbm_context *ctx, struct cbm_buffer *buffer)
{
	struct rb_node **p = &ctx->nodes.rb_node;
	struct rb_node *parent = NULL;
	struct cbm_buffer *entry;

	while (*p) {
		parent = *p;
		entry = rb_entry(parent, struct cbm_buffer, node);

		if (buffer < entry)
			p = &(*p)->rb_left;
		else if (buffer > entry)
			p = &(*p)->rb_right;
		else
			pr_err("%s: buffer already found.", __func__);
	}

	rb_link_node(&buffer->node, parent, p);
	rb_insert_color(&buffer->node, &ctx->nodes);
}

static struct cbm_buffer *_cbm_cbuf_create(struct cbm_context *ctx,
					   unsigned long len,
					   unsigned long flags)
{
	struct cbm_buffer *buffer;
	struct sg_table *table;
	int ret;

	buffer = kzalloc(sizeof(*buffer), GFP_KERNEL);
	if (!buffer)
		return ERR_PTR(-ENOMEM);

	buffer->ctx = ctx;
	buffer->flags = flags;

	ret = _cbm_cbuf_alloc(ctx, buffer, len, flags);
	if (ret)
		goto err_buf_free;

	if (IS_ERR_OR_NULL(buffer->sg_table)) {
		ret = PTR_ERR(buffer->sg_table);
		goto err_cbuf_free;
	}

	table = buffer->sg_table;
	buffer->ctx = ctx;
	buffer->size = len;

	buffer->ctx = ctx;
	buffer->size = len;
	INIT_LIST_HEAD(&buffer->attachments);
	INIT_LIST_HEAD(&buffer->vmas);
	mutex_init(&buffer->b_lock);

	mutex_lock(&ctx->t_lock);
	_cbm_cbuf_add(ctx, buffer);
	mutex_unlock(&ctx->t_lock);

	return buffer;

err_cbuf_free:
	_cbm_cbuf_free(buffer);
err_buf_free:
	kfree(buffer);

	return ERR_PTR(ret);
}

static void *_cbm_cbuf_kmap_get(struct cbm_buffer *buffer)
{
	struct scatterlist *sg;
	pgprot_t pgprot;
	struct sg_table *table = buffer->sg_table;
	int npages = PAGE_ALIGN(buffer->size) / PAGE_SIZE;
	struct page **pages = vmalloc(sizeof(struct page *) * npages);
	struct page **tmp = pages;
	void *vaddr;
	int i, j;

	if (buffer->kmap_cnt) {
		buffer->kmap_cnt++;
		return buffer->vaddr;
	}

	if (!pages)
		return ERR_PTR(-ENOMEM);

	if (buffer->flags & CAM_MEM_FLAG_CACHE)
		pgprot = PAGE_KERNEL;
	else
		pgprot = pgprot_writecombine(PAGE_KERNEL);

	for_each_sg(table->sgl, sg, table->nents, i) {
		int npages_this_entry = PAGE_ALIGN(sg->length) / PAGE_SIZE;
		struct page *page = sg_page(sg);

		WARN_ON(i >= npages);
		for (j = 0; j < npages_this_entry; j++)
			*(tmp++) = page++;
	}

	vaddr = vmap(pages, npages, VM_MAP, pgprot);
	vfree(pages);

	if (IS_ERR_OR_NULL(vaddr)) {
		if (WARN_ONCE(1, "Map should return valid pointer"))
			return ERR_PTR(-ENOMEM);
	}

	buffer->vaddr = vaddr;
	buffer->kmap_cnt++;

	return vaddr;
}

static void _cbm_cbuf_kmap_put(struct cbm_buffer *buffer)
{
	if (buffer->kmap_cnt == 0) {
		pr_warn_ratelimited("Likely unbalanced map/unmap, pid:%d\n",
				    current->pid);
		return;
	}

	buffer->kmap_cnt--;
	if (!buffer->kmap_cnt) {
		vunmap(buffer->vaddr);
		buffer->vaddr = NULL;
	}
}

static struct sg_table *_cbm_sg_table_dup(struct sg_table *table)
{
	struct sg_table *new_table;
	int ret, i;
	struct scatterlist *sg, *new_sg;

	new_table = kzalloc(sizeof(*new_table), GFP_KERNEL);
	if (!new_table)
		return ERR_PTR(-ENOMEM);

	ret = sg_alloc_table(new_table, table->nents, GFP_KERNEL);
	if (ret) {
		kfree(new_table);
		return ERR_PTR(-ENOMEM);
	}

	new_sg = new_table->sgl;
	for_each_sg(table->sgl, sg, table->nents, i) {
		memcpy(new_sg, sg, sizeof(*sg));
		sg_dma_address(new_sg) = 0;
		sg_dma_len(new_sg) = 0;
		new_sg = sg_next(new_sg);
	}

	return new_table;
}

static void _cbm_sg_table_free(struct sg_table *table)
{
	sg_free_table(table);
	kfree(table);
}

static int _op_dma_buf_attach(struct dma_buf *dmabuf,
			      struct dma_buf_attachment *attachment)
{
	struct cbm_dma_buf_attachment *a;
	struct sg_table *table;
	struct cbm_buffer *buffer = dmabuf->priv;

	a = kzalloc(sizeof(*a), GFP_KERNEL);
	if (!a)
		return -ENOMEM;

	table = _cbm_sg_table_dup(buffer->sg_table);
	if (IS_ERR(table)) {
		kfree(a);
		return -ENOMEM;
	}

	a->table = table;
	a->dma_mapped = false;
	INIT_LIST_HEAD(&a->list);

	attachment->priv = a;

	mutex_lock(&buffer->b_lock);
	list_add(&a->list, &buffer->attachments);
	mutex_unlock(&buffer->b_lock);

	return 0;
}

static void _op_dma_buf_detatch(struct dma_buf *dmabuf,
				struct dma_buf_attachment *attachment)
{
	struct cbm_dma_buf_attachment *a = attachment->priv;
	struct cbm_buffer *buffer = dmabuf->priv;

	mutex_lock(&buffer->b_lock);
	list_del(&a->list);
	mutex_unlock(&buffer->b_lock);
	_cbm_sg_table_free(a->table);

	kfree(a);
}

static struct sg_table *_op_dma_buf_map(struct dma_buf_attachment *attachment,
					enum dma_data_direction direction)
{
	struct cbm_dma_buf_attachment *a = attachment->priv;
	struct sg_table *table;
	int count, map_attrs;
	struct cbm_buffer *buffer = attachment->dmabuf->priv;

	table = a->table;

	map_attrs = attachment->dma_map_attrs;
	if (!(buffer->flags & CAM_MEM_FLAG_CACHE))
		map_attrs |= DMA_ATTR_SKIP_CPU_SYNC;

	mutex_lock(&buffer->b_lock);
	count = dma_map_sg_attrs(attachment->dev, table->sgl,
				 table->nents, direction,
				 map_attrs);

	if (count <= 0) {
		mutex_unlock(&buffer->b_lock);
		return ERR_PTR(-ENOMEM);
	}

	a->dma_mapped = true;
	mutex_unlock(&buffer->b_lock);

	return table;
}

static void _op_dma_buf_unmap(struct dma_buf_attachment *attachment,
			      struct sg_table *table,
			      enum dma_data_direction direction)
{
	int map_attrs;
	struct cbm_buffer *buffer = attachment->dmabuf->priv;
	struct cbm_dma_buf_attachment *a = attachment->priv;

	map_attrs = attachment->dma_map_attrs;
	if (!(buffer->flags & CAM_MEM_FLAG_CACHE))
		map_attrs |= DMA_ATTR_SKIP_CPU_SYNC;

	mutex_lock(&buffer->b_lock);
	dma_unmap_sg_attrs(attachment->dev, table->sgl, table->nents,
			   direction, map_attrs);
	a->dma_mapped = false;
	mutex_unlock(&buffer->b_lock);
}

static int _op_dma_buf_mmap(struct dma_buf *dmabuf, struct vm_area_struct *vma)
{
	struct cbm_buffer *buffer = dmabuf->priv;
	struct sg_table *table = buffer->sg_table;
	unsigned long addr = vma->vm_start;
	unsigned long offset = vma->vm_pgoff * PAGE_SIZE;
	struct scatterlist *sg;
	int i, ret = 0;

	if (!(buffer->flags & CAM_MEM_FLAG_CACHE))
		vma->vm_page_prot = pgprot_writecombine(vma->vm_page_prot);

	vma->vm_private_data = buffer;
	vma->vm_ops = &cbm_vma_ops;
	_cbm_vm_open(vma);

	mutex_lock(&buffer->b_lock);

	for_each_sg(table->sgl, sg, table->nents, i) {
		struct page *page = sg_page(sg);
		unsigned long remainder = vma->vm_end - addr;
		unsigned long len = sg->length;

		if (offset >= sg->length) {
			offset -= sg->length;
			continue;
		} else if (offset) {
			page += offset / PAGE_SIZE;
			len = sg->length - offset;
			offset = 0;
		}
		len = min(len, remainder);
		ret = remap_pfn_range(vma, addr, page_to_pfn(page), len,
				      vma->vm_page_prot);
		if (ret)
			goto err_mutex_unlock;

		addr += len;
		if (addr >= vma->vm_end)
			break;
	}

	mutex_unlock(&buffer->b_lock);

	return ret;

err_mutex_unlock:
	mutex_unlock(&buffer->b_lock);
	pr_err("%s: failure mapping buffer to userspace\n", __func__);

	return ret;
}

static void _op_dma_buf_release(struct dma_buf *dmabuf)
{
	struct cbm_buffer *buffer = dmabuf->priv;

	_cbm_cbuf_destroy(buffer);
	kfree(dmabuf->exp_name);
}

static void *_op_dma_buf_vmap(struct dma_buf *dmabuf)
{
	struct cbm_buffer *buffer = dmabuf->priv;
	void *vaddr = ERR_PTR(-EINVAL);

	mutex_lock(&buffer->b_lock);
	vaddr = _cbm_cbuf_kmap_get(buffer);
	mutex_unlock(&buffer->b_lock);

	return vaddr;
}

static void _op_dma_buf_vunmap(struct dma_buf *dmabuf, void *vaddr)
{
	struct cbm_buffer *buffer = dmabuf->priv;

	mutex_lock(&buffer->b_lock);
	_cbm_cbuf_kmap_put(buffer);
	mutex_unlock(&buffer->b_lock);
}

static void *_op_dma_buf_kmap(struct dma_buf *dmabuf, unsigned long offset)
{
	void *vaddr = _op_dma_buf_vmap(dmabuf);

	if (IS_ERR_OR_NULL(vaddr))
		return ERR_CAST(vaddr);

	return vaddr + offset * PAGE_SIZE;
}

static void _op_dma_buf_kunmap(struct dma_buf *dmabuf, unsigned long offset,
			       void *ptr)
{
	_op_dma_buf_vunmap(dmabuf, ptr);
}

static int _op_dma_buf_beg_cpu_access(struct dma_buf *dmabuf,
				      enum dma_data_direction direction)
{
	struct cbm_buffer *buffer = dmabuf->priv;
	struct cbm_dma_buf_attachment *a;
	int ret = 0;

	mutex_lock(&buffer->b_lock);
	list_for_each_entry(a, &buffer->attachments, list) {
		dma_sync_sg_for_cpu(a->dev, a->table->sgl,
				    a->table->nents, direction);
	}
	mutex_unlock(&buffer->b_lock);

	return ret;
}

static int _op_dma_buf_end_cpu_access(struct dma_buf *dmabuf,
				      enum dma_data_direction direction)
{
	struct cbm_buffer *buffer = dmabuf->priv;
	struct cbm_dma_buf_attachment *a;
	int ret = 0;

	mutex_lock(&buffer->b_lock);
	list_for_each_entry(a, &buffer->attachments, list) {
		dma_sync_sg_for_device(a->dev, a->table->sgl,
				       a->table->nents, direction);
	}
	mutex_unlock(&buffer->b_lock);

	return ret;
}

static int _op_dma_buf_get_flags(struct dma_buf *dmabuf,
				 unsigned long *flags)
{
	struct cbm_buffer *buffer = dmabuf->priv;
	*flags = buffer->flags;

	return 0;
}

static const struct dma_buf_ops cbm_dma_buf_ops = {
	.map_dma_buf	  = _op_dma_buf_map,
	.unmap_dma_buf	  = _op_dma_buf_unmap,
	.mmap		  = _op_dma_buf_mmap,
	.release	  = _op_dma_buf_release,
	.attach		  = _op_dma_buf_attach,
	.detach		  = _op_dma_buf_detatch,
	.begin_cpu_access = _op_dma_buf_beg_cpu_access,
	.end_cpu_access   = _op_dma_buf_end_cpu_access,
	.map		  = _op_dma_buf_kmap,
	.unmap		  = _op_dma_buf_kunmap,
	.vmap		  = _op_dma_buf_vmap,
	.vunmap		  = _op_dma_buf_vunmap,
	.get_flags	  = _op_dma_buf_get_flags,
};

struct dma_buf *cbm_alloc_buffer(size_t len, unsigned int flags)
{
	struct cbm_context *ctx = idev;
	struct cbm_buffer *buffer = NULL;
	DEFINE_DMA_BUF_EXPORT_INFO(exp_info);
	struct dma_buf *dmabuf;

	pr_debug("%s: len %zu flags %x\n", __func__, len, flags);

	len = PAGE_ALIGN(len);
	if (!len)
		return ERR_PTR(-EINVAL);

	buffer = _cbm_cbuf_create(ctx, len, flags);
	if (IS_ERR_OR_NULL(buffer))
		return ERR_CAST(buffer);

	if (IS_ERR(buffer))
		return ERR_CAST(buffer);

	exp_info.ops = &cbm_dma_buf_ops;
	exp_info.size = buffer->size;
	exp_info.flags = O_RDWR;
	exp_info.priv = buffer;
	exp_info.exp_name = kasprintf(GFP_KERNEL, "%s%p", KBUILD_MODNAME, ctx);

	dmabuf = dma_buf_export(&exp_info);
	if (IS_ERR(dmabuf)) {
		_cbm_cbuf_destroy(buffer);
		kfree(exp_info.exp_name);
		return ERR_CAST(dmabuf);
	}

	return dmabuf;
}

int cbm_init(struct platform_device *pdev)
{
	idev = kzalloc(sizeof(*idev), GFP_KERNEL);
	if (!idev)
		return -ENOMEM;

	idev->nodes = RB_ROOT;
	mutex_init(&idev->t_lock);

	return 0;
}

void cbm_exit(struct platform_device *pdev)
{
	mutex_destroy(&idev->t_lock);
	kfree(idev);
}
