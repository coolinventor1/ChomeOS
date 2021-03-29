// SPDX-License-Identifier: GPL-2.0+
/*
 * Character device API via which user space sends memory over to the host.
 *
 * Copyright (C) 2021 Google, Inc.
 *
 * Author: Abhishek Bhardwaj <abhishekbh@chromium.org>
 */

#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/idr.h>
#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/uaccess.h>
#include <linux/fs.h>

#include "pensieve_log.h"
#include "pensieve_user.h"

#define KERNEL_MEM_MAP_ID_START 1

int pensieve_open(struct inode *inode, struct file *file)
{
	file->private_data = get_driver_data();
	return 0;
}

int pensieve_release(struct inode *inode, struct file *file)
{
	return 0;
}

static long handle_ioctl_send(struct pensieve_driver_priv *driver_priv,
			      void *arg)
{
	void *kernel_addr = NULL;
	int id = -1;
	int ret = -1;
	struct pensieve_ioctl_send buf = { 0 };
	struct pensieve_ioctl_send_data data = { 0 };
	bool lock_acquired = false;
	unsigned long flags;

	if (copy_from_user(&buf, arg, sizeof(buf))) {
		LOG_ERR("Failed to copy send ioctl data\n");
		ret = -EFAULT;
		goto err;
	}
	LOG_INFO("addr: 0x%llx size: %llu\n", buf.guest_addr, buf.size);

	kernel_addr = kmalloc(buf.size, GFP_KERNEL);
	if (!kernel_addr) {
		LOG_ERR("Failed to allocate send ioctl kernel memory\n");
		ret = -ENOMEM;
		goto err;
	}

	if (copy_from_user(kernel_addr, (void *)buf.guest_addr, buf.size)) {
		LOG_ERR("Failed to copy user memory into kernel memory\n");
		ret = -EFAULT;
		goto err;
	}

	spin_lock_irqsave(&driver_priv->lock, flags);
	lock_acquired = true;
	// Each kernel memory needs to be stored till the guest
	// device indicates it doesn't need it any more.
	id = idr_alloc(&driver_priv->kernel_mem_map, kernel_addr,
		       KERNEL_MEM_MAP_ID_START, -1, GFP_KERNEL);
	if (id < KERNEL_MEM_MAP_ID_START) {
		LOG_ERR("Failed to allocate map entry for kernel memory");
		ret = -EFAULT;
		goto err;
	}

	data.id = id;
	data.guest_phys_addr = virt_to_phys(kernel_addr);
	data.size = buf.size;
	LOG_INFO(
		"Kernel VA: 0x%llx Kernel PA: 0x%llx kernel PA Raw: %llu ID:%d\n",
		kernel_addr, data.guest_phys_addr, data.guest_phys_addr, id);
	memcpy_toio(driver_priv->hwmem, &data, sizeof(data));
	ret = 0;

err:
	if (ret)
		kfree(kernel_addr);

	if (lock_acquired)
		spin_unlock_irqrestore(&driver_priv->lock, flags);

	return ret;
}

long pensieve_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	struct pensieve_driver_priv *driver_priv = file->private_data;

	switch (cmd) {
	case PENSIEVE_IOCTL_SEND: {
		return handle_ioctl_send(driver_priv, (void __user *)arg);
	}

	default:
		return -EINVAL;
	};

	return 0;
}

ssize_t pensieve_read(struct file *file, char __user *buf, size_t count,
		      loff_t *offset)
{
	return -EIO;
}

ssize_t pensieve_write(struct file *file, const char __user *buf, size_t count,
		       loff_t *offset)
{
	return -EIO;
}
