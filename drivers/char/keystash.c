/* Copyright (c) 2011 The Chromium OS Authors. All rights reserved.
 * Use of this source code is governed by a BSD-style license that can be
 * found in the LICENSE file. */

#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/fs.h>
#include <linux/kernel.h>
#include <linux/module.h>

#include <asm/io.h>
#include <asm-generic/uaccess.h>

static const int KEYSTASH_MAGIC = 0x4b455953;

struct keystash {
	unsigned int magic;
	char buf[PAGE_SIZE - sizeof(unsigned int)];
} __attribute__((packed));

static struct keystash *keystash;
static struct class *keystash_class;
static struct device *keystash_dev;
static struct cdev keystash_cdev;

static int keystash_is_valid(void)
{
	return keystash && keystash->magic == KEYSTASH_MAGIC;
}

static int keystash_open(struct inode *, struct file *);
static ssize_t keystash_read(struct file *file, char __user *buf, size_t count,
                             loff_t *ppos);
static ssize_t keystash_write(struct file *file, const char __user *buf,
                              size_t count, loff_t *ppos);

static struct file_operations keystash_fops = {
	.open = keystash_open,
	.read = keystash_read,
	.write = keystash_write,
	.llseek = noop_llseek,
};

static int keystash_open(struct inode *inode, struct file *filp)
{
	filp->f_op = &keystash_fops;
	return 0;
}

static ssize_t keystash_read(struct file *file, char __user *buf, size_t count,
                             loff_t *ppos)
{
	loff_t pos = *ppos;
	size_t n = min(count, sizeof(keystash->buf) - pos);
	int error = -ENXIO;
	if (!keystash_is_valid())
		goto out;

	error = -EINVAL;
	if (pos < 0 || pos > sizeof(keystash->buf))
		goto out;

	error = -EFAULT;
	if (copy_to_user(buf, keystash->buf, n))
		goto out;

	pos += n;
	*ppos = pos;
	error = n;
out:
	return error;
}

static ssize_t keystash_write(struct file *file, const char __user *buf,
                              size_t count, loff_t *ppos)
{
	loff_t pos = *ppos;
	size_t n = min(count, sizeof(keystash->buf) - pos);
	int error = -EFAULT;

	if (!n) {
		memset(keystash->buf, 0, sizeof(keystash->buf));
		keystash->magic = 0;
		return 0;
	}

	error = -EINVAL;
	if (pos < 0 || pos > sizeof(keystash->buf))
		goto out;

	error = -EFAULT;
	if (copy_from_user(keystash->buf, buf, n))
		goto out;

	keystash->magic = KEYSTASH_MAGIC;
	pos += n;
	*ppos = pos;
	error = n;
out:
	return error;
}

static int __init modinit(void)
{
	int result = -ENOSYS;
	dev_t dev;
	resource_size_t phys = CONFIG_CHROMEOS_RAMOOPS_RAM_START + CONFIG_CHROMEOS_RAMOOPS_RAM_SIZE;

	keystash_class = class_create(THIS_MODULE, "keystash");

	printk(KERN_INFO "keystash: map %u @ %lx", sizeof(*keystash), phys);
	if (!request_mem_region(phys, sizeof(*keystash), "keystash")) {
		printk(KERN_ERR "keystash: request_mem_region() failed");
		goto nomem;
	}

	keystash = ioremap(phys, sizeof(*keystash));
	printk(KERN_INFO "keystash: ioremap %lx -> %p", phys, keystash);
	if (!keystash) {
		printk(KERN_ERR "keystash: ioremap() failed");
		goto noremap;
	}

	if (IS_ERR(keystash_class)) {
		printk(KERN_ERR "keystash: class_create() failed: %ld\n",
		       PTR_ERR(keystash_class));
		result = PTR_ERR(keystash_class);
		goto noclass;
	}

	dev = register_chrdev(0, "keystash", &keystash_fops);
	if (!result)
		goto noregion;

	cdev_init(&keystash_cdev, &keystash_fops);
	result = cdev_add(&keystash_cdev, dev, 1);
	printk(KERN_INFO "keystash: cdev add %d -> %d", dev, result);

	keystash_dev = device_create(keystash_class, NULL, dev, NULL, "keystash");
	if (!keystash_dev) {
		printk(KERN_ERR "keystash: no device");
		goto nodev;
	}

	printk(KERN_INFO "keystash: init %d @ %p %p (%s)", result, keystash,
	       keystash_dev, keystash_is_valid() ? "valid" : "invalid");
	return 0;
nodev:
	unregister_chrdev(0, "keystash");
noregion:
	class_destroy(keystash_class);
noclass:
	iounmap(keystash);
	keystash = NULL;
noremap:
	release_mem_region(phys, sizeof(*keystash));
nomem:
	return result;
}

static void __exit modexit(void)
{

}

module_init(modinit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Elly Jones <ellyjones@chromium.org>");
MODULE_DESCRIPTION("Persistent key store across reboots");
