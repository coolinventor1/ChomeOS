/*
   pensieve_chardev.c
	- Character device API via which user space sends memory over to
          the host.

   Copyright 2021  Abhishek Bhardwaj <abhishekbh@chromium.org>

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.
   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.
   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <http://www.gnu.org/licenses/>.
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

#define DEV_MAJOR 89
#define KERNEL_MEM_MAP_ID_START 1

int pensieve_uevent(struct device *dev, struct kobj_uevent_env *env)
{
	add_uevent_var(env, "DEVMODE=%#o", 0666);
	return 0;
}

char *pensieve_class_devnode(struct device *dev, umode_t *mode)
{
	if (mode != NULL) {
		*mode = 0777;
        }

	return NULL;
}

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
	struct pensieve_ioctl_send buf = { 0 };
	struct pensieve_ioctl_send_data data = { 0 };

	if (copy_from_user(&buf, arg, sizeof(buf))) {
		return -EFAULT;
        }
	LOG_INFO("XXX: addr: 0x%llx size: %llu\n", buf.guest_addr, buf.size);

	kernel_addr = kmalloc(buf.size, GFP_KERNEL);
	if (!kernel_addr) {
		return -EFAULT;
        }

	if (copy_from_user(kernel_addr, (void *)buf.guest_addr, buf.size)) {
		return -EFAULT;
        }

	// Each kernel memory needs to be stored till the guest
	// device indicates it doesn't need it any more.
	id = idr_alloc(&driver_priv->kernel_mem_map, kernel_addr,
		       KERNEL_MEM_MAP_ID_START, -1, GFP_KERNEL);
	if (id < KERNEL_MEM_MAP_ID_START) {
		LOG_ERR("Failed to allocate map entry for kernel memory");
		kfree(kernel_addr);
		return -EFAULT;
	}

	data.id = id;
	data.guest_phys_addr = virt_to_phys(kernel_addr);
	data.size = buf.size;
	LOG_INFO(
		"XXX: Kernel VA: 0x%llx Kernel PA: 0x%llx kernel PA Raw: %llu ID:%d\n",
		kernel_addr, data.guest_phys_addr, data.guest_phys_addr, id);
	memcpy_toio(driver_priv->hwmem, &data, sizeof(data));

        return 0;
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
