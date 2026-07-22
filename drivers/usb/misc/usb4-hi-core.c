// SPDX-License-Identifier: GPL-2.0+
/*
 * USB4 HI character device interface
 *
 * Copyright (C) 2026 USB-IF
 * Author: USB-IF <admin@usb.org>
 */

#include <linux/module.h>
#include <linux/types.h>
#include <linux/err.h>
#include <linux/list.h>
#include <linux/slab.h>
#include <linux/fs.h>
#include <linux/mm.h>
#include <linux/device.h>
#include <linux/sysfs.h>
#include <linux/miscdevice.h>
#include <linux/dma-mapping.h>
#include <linux/string_choices.h>
#include "usb4-hi.h"

/**
 * struct usb4_hi_dev - Core usb4_hi representation of the misc character device
 * @misc: Underlying dynamic miscdevice registration structure
 * @ops: Low-level hardware operations used to interact with the device
 *
 * Tracks the state of the active misc character device interface and exposes
 * the hardware-specific callback interface to user space.
 */
struct usb4_hi_dev {
	struct miscdevice misc;
	struct usb4_hi_operations *ops;
};

/**
 * struct dma_buffer - Managed descriptor for a coherent DMA allocation
 * @dev: Pointer to the parent device object
 * @vaddr: Virtual address of the allocated buffer
 * @paddr: Physical address of the allocated buffer
 * @size: Total size of the allocated memory area in bytes
 *
 * Encapsulates metadata for a coherent DMA buffer allocated during user-space
 * mmap requests, facilitating tracking and deferred cleanup on release.
 */
struct dma_buffer {
	struct device *dev;
	void *vaddr;
	dma_addr_t paddr;
	size_t size;
};

static void usb4_hi_dma_vma_close(struct vm_area_struct *vma)
{
	struct dma_buffer *buf = vma->vm_private_data;

	if (buf) {
		vma->vm_private_data = NULL;
		dma_free_coherent(buf->dev, buf->size, buf->vaddr, buf->paddr);
		kfree(buf);
	}
}

static const struct vm_operations_struct my_dma_vm_ops = {
	.close = usb4_hi_dma_vma_close,
};

/**
 * usb4_hi_dev_mmap() - Map device registers or allocate coherent DMA memory to user space
 * @file: Pointer to the character device file structure
 * @vma: Pointer to the virtual memory area descriptor
 *
 * Provides user space access to hardware resources through two operational modes based
 * on the requested page offset (@vma->vm_pgoff):
 * - Offset 0: Maps physical MMIO register space using non-cached page protections.
 * - Non-zero offset: Allocates a coherent, page-aligned DMA buffer and maps it into
 * user space. The physical DMA address (paddr) is written into the first 64 bits of
 * the buffer for hardware descriptor programming.
 *
 * Return: 0 on success, or a negative error code on failure.
 */
static int usb4_hi_dev_mmap(struct file *file, struct vm_area_struct *vma)
{
	struct miscdevice *misc = file->private_data;
	struct usb4_hi_dev *usb4_dev = container_of(misc, struct usb4_hi_dev, misc);
	const size_t requested_size = PAGE_ALIGN(vma->vm_end - vma->vm_start);
	struct dma_buffer *buf;
	int ret = 0;

	if (vma->vm_pgoff == 0) {
		resource_size_t paddr;
		resource_size_t size;

		/* Mapping physical Register IO space */
		usb4_dev->ops->get_resources(dev_get_drvdata(misc->parent), &paddr, &size);
		if (requested_size > PAGE_ALIGN(size))
			return -EINVAL;

		vma->vm_page_prot = pgprot_noncached(vma->vm_page_prot);

		return io_remap_pfn_range(vma, vma->vm_start, PHYS_PFN(paddr),
					  requested_size, vma->vm_page_prot);
	}

	/* Mapping client-allocated coherent DMA buffers */
	if (requested_size < sizeof(u64))
		return -EINVAL;

	buf = kzalloc_obj(*buf);
	if (!buf)
		return -ENOMEM;

	buf->size = requested_size;
	buf->vaddr = dma_alloc_coherent(misc->parent, buf->size, &buf->paddr, GFP_KERNEL);
	if (!buf->vaddr) {
		kfree(buf);
		return -ENOMEM;
	}

	vma->vm_pgoff = 0;
	ret = dma_mmap_coherent(misc->parent, vma, buf->vaddr, buf->paddr, buf->size);
	if (ret) {
		dma_free_coherent(misc->parent, buf->size, buf->vaddr, buf->paddr);
		kfree(buf);
		return ret;
	}

	*(u64 *)buf->vaddr = buf->paddr;
	buf->dev = misc->parent;
	vm_flags_set(vma, VM_DONTCOPY);
	vma->vm_private_data = buf;
	vma->vm_ops = &my_dma_vm_ops;

	return 0;
}

static ssize_t interrupts_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	struct miscdevice *misc = dev_get_drvdata(dev);
	struct usb4_hi_dev *usb4_dev = container_of(misc, struct usb4_hi_dev, misc);
	bool enable;

	enable = usb4_dev->ops->interrupt_state(dev_get_drvdata(misc->parent), 0, NULL);

	return sysfs_emit(buf, "%s\n", str_on_off(enable));
}

static ssize_t interrupts_store(struct device *dev, struct device_attribute *attr,
				const char *buf, size_t size)
{
	struct miscdevice *misc = dev_get_drvdata(dev);
	struct usb4_hi_dev *usb4_dev = container_of(misc, struct usb4_hi_dev, misc);
	bool enable;
	int ret = kstrtobool(buf, &enable);

	if (ret)
		return ret;

	usb4_dev->ops->interrupt_enable(dev_get_drvdata(misc->parent), enable);

	return size;
}
static DEVICE_ATTR_RW(interrupts);

static ssize_t reg_size_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	struct miscdevice *misc = dev_get_drvdata(dev);
	struct usb4_hi_dev *usb4_dev = container_of(misc, struct usb4_hi_dev, misc);
	resource_size_t size;

	usb4_dev->ops->get_resources(dev_get_drvdata(misc->parent), NULL, &size);

	return sysfs_emit(buf, "%lld\n", size);
}
static DEVICE_ATTR_RO(reg_size);

struct ring_attribute {
	struct device_attribute dev_attr;
	u32 index;
};

static ssize_t ring_counter_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	struct miscdevice *misc = dev_get_drvdata(dev);
	struct usb4_hi_dev *usb4_dev = container_of(misc, struct usb4_hi_dev, misc);
	struct ring_attribute *ra = container_of(attr, struct ring_attribute, dev_attr);
	u32 count;

	usb4_dev->ops->interrupt_state(dev_get_drvdata(misc->parent), ra->index, &count);

	return sysfs_emit(buf, "%u\n", count);
}

static struct attribute *usb4_hi_attrs[] = {
	&dev_attr_reg_size.attr,
	&dev_attr_interrupts.attr,
	NULL,
};

static const struct attribute_group usb4_hi_attr_group = {
	.attrs = usb4_hi_attrs,
};

const struct file_operations usb4_hi_dev_fops = {
	.owner = THIS_MODULE,
	.mmap = usb4_hi_dev_mmap,
};

struct usb4_hi_dev *usb4_hi_dev_register(struct device *dev,
					 const char *dev_name,
					 struct usb4_hi_operations *ops,
					 const int num_rings)
{
	struct usb4_hi_dev *usb4_dev;
	struct attribute **attrs;
	struct ring_attribute *r_attrs;
	const struct attribute_group **groups;
	struct attribute_group *ring_group;
	const int num_irqs = 3 * num_rings;
	int i;
	int ret = 0;

	if (!dev || !ops || !ops->get_resources || !ops->interrupt_enable || !ops->interrupt_state)
		return ERR_PTR(-EINVAL);

	usb4_dev = devm_kzalloc(dev, sizeof(*usb4_dev), GFP_KERNEL);
	attrs = devm_kzalloc(dev, sizeof(**attrs) * (num_irqs + 1), GFP_KERNEL);
	r_attrs = devm_kzalloc(dev, sizeof(*r_attrs) * num_irqs, GFP_KERNEL);
	groups = devm_kzalloc(dev, sizeof(*groups) * 3, GFP_KERNEL);
	ring_group = devm_kzalloc(dev, sizeof(*ring_group), GFP_KERNEL);
	if (!usb4_dev || !attrs || !r_attrs || !groups || !ring_group)
		return ERR_PTR(-ENOMEM);

	for (i = 0; i < num_irqs; i++) {
		const char *irq_type[3] = {"tx", "rx", "rx_vacancy"};
		const int type = i / num_rings;
		const int idx = i % num_rings;
		const char *name = devm_kasprintf(dev, GFP_KERNEL,
						  "%s_ring_%d",
						  irq_type[type], idx);

		r_attrs[i].index = i;
		r_attrs[i].dev_attr.attr.name = name;
		r_attrs[i].dev_attr.attr.mode = 0444;
		r_attrs[i].dev_attr.show = ring_counter_show;
		attrs[i] = &r_attrs[i].dev_attr.attr;
	}

	ring_group->name = "interrupt_counters";
	ring_group->attrs = attrs;
	groups[0] = &usb4_hi_attr_group;
	groups[1] = ring_group;

	usb4_dev->misc.groups = groups;
	usb4_dev->misc.minor = MISC_DYNAMIC_MINOR;
	usb4_dev->misc.fops = &usb4_hi_dev_fops;
	usb4_dev->misc.parent = dev;
	usb4_dev->misc.name = dev_name;
	usb4_dev->ops = ops;

	ret = misc_register(&usb4_dev->misc);
	if (ret) {
		dev_err(dev, "Could not register misc device.\n");
		return ERR_PTR(ret);
	}

	return usb4_dev;
}

void usb4_hi_dev_deregister(struct usb4_hi_dev *usb4_hi)
{
	misc_deregister(&usb4_hi->misc);
}
