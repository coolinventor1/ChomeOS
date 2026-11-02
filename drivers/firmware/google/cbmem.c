// SPDX-License-Identifier: GPL-2.0-only
/*
 * cbmem.c
 *
 * Driver for exporting cbmem entries in sysfs.
 *
 * Copyright 2022 Google LLC
 */

#include <linux/device.h>
#include <linux/init.h>
#include <linux/io.h>
#include <linux/kernel.h>
#include <linux/kobject.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/string.h>
#include <linux/sysfs.h>

#include "coreboot_table.h"

static struct lb_cbmem_entry *to_cbmem_entry(struct kobject *kobj)
{
	return &dev_to_coreboot_device(kobj_to_dev(kobj))->cbmem_entry;
}

static ssize_t mem_read(struct file *filp, struct kobject *kobj,
			struct bin_attribute *bin_attr, char *buf, loff_t pos,
			size_t count)
{
	struct lb_cbmem_entry *entry = to_cbmem_entry(kobj);
	void *mem;

	if (pos < 0)
		return -EINVAL;
	if (pos >= entry->entry_size || !count)
		return 0;
	if (count > entry->entry_size - pos)
		count = entry->entry_size - pos;

	mem = memremap(entry->address + pos, count, MEMREMAP_WB);
	if (!mem)
		return -ENXIO;

	memcpy(buf, mem, count);
	memunmap(mem);

	return count;
}

static ssize_t mem_write(struct file *filp, struct kobject *kobj,
			 struct bin_attribute *bin_attr, char *buf, loff_t pos,
			 size_t count)
{
	struct lb_cbmem_entry *entry = to_cbmem_entry(kobj);
	void *mem;

	if (pos < 0 || pos >= entry->entry_size)
		return -EINVAL;
	if (!count)
		return 0;
	if (count > entry->entry_size - pos)
		count = entry->entry_size - pos;

	mem = memremap(entry->address + pos, count, MEMREMAP_WB);
	if (!mem)
		return -ENXIO;

	memcpy(mem, buf, count);
	memunmap(mem);

	return count;
}
static BIN_ATTR_ADMIN_RW(mem, 0);

static ssize_t address_show(struct device *dev, struct device_attribute *attr,
			    char *buf)
{
	struct coreboot_device *cbdev = dev_to_coreboot_device(dev);

	return sysfs_emit(buf, "0x%llx\n", cbdev->cbmem_entry.address);
}
static DEVICE_ATTR_RO(address);

static ssize_t size_show(struct device *dev, struct device_attribute *attr,
			 char *buf)
{
	struct coreboot_device *cbdev = dev_to_coreboot_device(dev);

	return sysfs_emit(buf, "0x%x\n", cbdev->cbmem_entry.entry_size);
}
static DEVICE_ATTR_RO(size);

static struct attribute *attrs[] = {
	&dev_attr_address.attr,
	&dev_attr_size.attr,
	NULL,
};

static struct bin_attribute *bin_attrs[] = {
	&bin_attr_mem,
	NULL,
};

static const struct attribute_group cbmem_entry_group = {
	.attrs = attrs,
	.bin_attrs = bin_attrs,
};

static const struct attribute_group *dev_groups[] = {
	&cbmem_entry_group,
	NULL,
};

static int cbmem_entry_probe(struct coreboot_device *dev)
{
	if (!dev->cbmem_entry.entry_size)
		return -EINVAL;

	return 0;
}

static struct coreboot_driver cbmem_entry_driver = {
	.probe = cbmem_entry_probe,
	.drv = {
		.name = "cbmem",
		.owner = THIS_MODULE,
		.dev_groups = dev_groups,
	},
	.tag = LB_TAG_CBMEM_ENTRY,
};
module_coreboot_driver(cbmem_entry_driver);

MODULE_AUTHOR("Jack Rosenthal <jrosenth@chromium.org>");
MODULE_LICENSE("GPL");
