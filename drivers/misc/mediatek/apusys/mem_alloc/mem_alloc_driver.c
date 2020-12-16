/*
 * Copyright (c) 2020 MediaTek Inc.
 * Author: JB Tsai <jb.tsai@mediatek.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include <linux/platform_device.h>

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/of_irq.h>
#include <linux/of_platform.h>
#include <linux/interrupt.h>
#include <linux/syscalls.h>
#include <linux/cdev.h>
#include <linux/kthread.h>

#include "mem_alloc_dbgfs.h"
#include "mem_alloc_driver.h"
#include "vpubuf-core.h"

#define MEM_ALLOC_DEV_NAME		"mem_alloc"

static struct class *mem_alloc_class;

int mem_alloc_initialize(struct mem_alloc_device *mem_alloc_device)
{
	int ret = 0;

	vbuf_std_init(mem_alloc_device->dev);

	return ret;
}

int mem_alloc_create_user(struct mem_alloc_user **user, struct mem_alloc_device *mem_alloc_device)
{
	struct mem_alloc_user *u;

	u = kzalloc(sizeof(struct mem_alloc_user), GFP_KERNEL);
	if (!u)
		return -ENOMEM;

	u->dev = mem_alloc_device->dev;
	u->id = ++(mem_alloc_device->mem_alloc_num_users);
	u->open_pid = current->pid;
	u->open_tgid = current->tgid;

	*user = u;
	return 0;
}

int mem_alloc_delete_user(struct mem_alloc_user *user, struct mem_alloc_device *mem_alloc_device)
{
	kfree(user);

	return 0;
}

static int mem_alloc_open(struct inode *inode, struct file *flip)
{
	int ret = 0;
	struct mem_alloc_user *user = NULL;
	struct mem_alloc_device *mem_alloc_device;

	mem_alloc_device =
	    container_of(inode->i_cdev, struct mem_alloc_device, mem_alloc_chardev);

	mem_alloc_create_user(&user, mem_alloc_device);
	if (IS_ERR_OR_NULL(user)) {
		pr_notice("fail to create user\n");
		return -ENOMEM;
	}

	flip->private_data = user;

	return ret;
}

static int mem_alloc_release(struct inode *inode, struct file *flip)
{
	struct mem_alloc_user *user = flip->private_data;
	struct mem_alloc_device *mem_alloc_device;

	if (user) {
		mem_alloc_device = dev_get_drvdata(user->dev);
		mem_alloc_delete_user(user, mem_alloc_device);
	} else {
		pr_notice("delete empty user!\n");
		return -EINVAL;
	}

	return 0;
}

static int mem_alloc_mmap(struct file *flip, struct vm_area_struct *vma)
{
	unsigned long length = 0;
	unsigned int pfn = 0x0;

	length = (vma->vm_end - vma->vm_start);
	vma->vm_page_prot = pgprot_noncached(vma->vm_page_prot);
	pfn = vma->vm_pgoff << PAGE_SHIFT;

	switch (pfn) {

	default:
		pr_notice("illegal hw addr for mmap!\n");
		return -EAGAIN;
	}
}

static const struct file_operations mem_alloc_fops = {
	.owner = THIS_MODULE,
	.open = mem_alloc_open,
	.release = mem_alloc_release,
	.mmap = mem_alloc_mmap,
#ifdef CONFIG_COMPAT
	.unlocked_ioctl = mem_alloc_ioctl
#endif
};

static inline void mem_alloc_unreg_chardev(struct mem_alloc_device *mem_alloc_device)
{
	cdev_del(&mem_alloc_device->mem_alloc_chardev);
	unregister_chrdev_region(mem_alloc_device->mem_alloc_devt, 1);
}

static inline int mem_alloc_reg_chardev(struct mem_alloc_device *mem_alloc_device)
{
	int ret = 0;

	ret = alloc_chrdev_region(&mem_alloc_device->mem_alloc_devt, 0, 1, MEM_ALLOC_DEV_NAME);
	if ((ret) < 0) {
		pr_notice("alloc_chrdev_region failed, %d\n", ret);
		return ret;
	}

	/* Attatch file operation. */
	cdev_init(&mem_alloc_device->mem_alloc_chardev, &mem_alloc_fops);
	mem_alloc_device->mem_alloc_chardev.owner = THIS_MODULE;

	/* Add to system */
	ret = cdev_add(&mem_alloc_device->mem_alloc_chardev, mem_alloc_device->mem_alloc_devt, 1);
	if ((ret) < 0) {
		pr_notice("Attatch file operation failed, %d\n", ret);
		goto out;
	}

out:
	if (ret < 0)
		mem_alloc_unreg_chardev(mem_alloc_device);

	return ret;
}

static int mem_alloc_probe(struct platform_device *pdev)
{
	struct mem_alloc_device *mem_alloc_device;
	struct device *dev = &pdev->dev;
	int ret;

	mem_alloc_device = devm_kzalloc(dev, sizeof(*mem_alloc_device), GFP_KERNEL);
	if (!mem_alloc_device)
		return -ENOMEM;

//	mutex_init(&mem_alloc_device->user_mutex);
	mem_alloc_device->dev = &pdev->dev;

	if (mem_alloc_reg_chardev(mem_alloc_device) == 0) {
		/* Create class register */
		mem_alloc_class = class_create(THIS_MODULE, MEM_ALLOC_DEV_NAME);
		if (IS_ERR(mem_alloc_class)) {
			ret = PTR_ERR(mem_alloc_class);
			dev_notice(dev, "Unable to create class, err = %d\n",
									ret);
			goto dev_out;
		}

		dev = device_create(mem_alloc_class, NULL, mem_alloc_device->mem_alloc_devt,
				    NULL, MEM_ALLOC_DEV_NAME);
		if (IS_ERR(dev)) {
			ret = PTR_ERR(dev);
			dev_notice(dev,
				"Failed to create device: /dev/%s, err = %d",
				MEM_ALLOC_DEV_NAME, ret);
			goto dev_out;
		}

		platform_set_drvdata(pdev, mem_alloc_device);
		dev_set_drvdata(dev, mem_alloc_device);
		mem_alloc_create_sysfs(dev);
	}
	mem_alloc_initialize(mem_alloc_device);
	pr_notice("mem_alloc probe done\n");

	return 0;

dev_out:
	mem_alloc_unreg_chardev(mem_alloc_device);

	return ret;
}

static int mem_alloc_remove(struct platform_device *pdev)
{
	struct mem_alloc_device *mem_alloc_device = platform_get_drvdata(pdev);

	mem_alloc_unreg_chardev(mem_alloc_device);
	device_destroy(mem_alloc_class, mem_alloc_device->mem_alloc_devt);
	class_destroy(mem_alloc_class);

	mem_alloc_remove_sysfs(&pdev->dev);
	vbuf_std_deinit();

	return 0;
}


static const struct of_device_id mem_alloc_of_ids[] = {
	{.compatible = "mediatek,apu_mem_alloc",},
	{}
};

static struct platform_driver mem_alloc_driver = {
	.probe = mem_alloc_probe,
	.remove = mem_alloc_remove,
	.driver = {
		   .name = MEM_ALLOC_DEV_NAME,
		   .owner = THIS_MODULE,
		   .of_match_table = mem_alloc_of_ids,
	}
};

static int __init MEM_ALLOC_INIT(void)
{
	int ret = 0;

	ret = platform_driver_register(&mem_alloc_driver);
	if (ret != 0) {
		pr_notice("failed to register mem_alloc driver");
	}

	return ret;
}

static void __exit MEM_ALLOC_EXIT(void)
{
	platform_driver_unregister(&mem_alloc_driver);
}

module_init(MEM_ALLOC_INIT);
module_exit(MEM_ALLOC_EXIT);
MODULE_LICENSE("GPL");
