// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2019 - 2020 DisplayLink (UK) Ltd.
 */
#include "utils.h"

#include <linux/atomic.h>
#include <linux/cdev.h>
#include <linux/completion.h>
#include <linux/device.h>
#include <linux/fs.h>
#include <linux/mm.h>
#include <linux/slab.h>
#include <linux/uaccess.h>

#define MAUSB_KERNEL_DEV_NAME "mausb_host"
#define MAUSB_READ_DEVICE_TIMEOUT_MS 500

static dev_t mausb_major_kernel;
static struct cdev  mausb_kernel_dev;
static struct class *mausb_kernel_class;

static int mausb_file_open(struct inode *inode, struct file *filp)
{
	filp->private_data = NULL;

	return 0;
}

static int mausb_file_close(struct inode *inode, struct file *filp)
{
	kfree(filp->private_data);
	filp->private_data = NULL;

	return 0;
}

static const struct file_operations mausb_file_ops = {
	.open	 = mausb_file_open,
	.release = mausb_file_close,
};

int mausb_create_dev(void)
{
	int device_created = 0;
	int status = alloc_chrdev_region(&mausb_major_kernel, 0, 1,
					 MAUSB_KERNEL_DEV_NAME "_proc");
	if (status)
		goto cleanup;

	mausb_kernel_class = class_create(THIS_MODULE,
					  MAUSB_KERNEL_DEV_NAME "_sys");
	if (!mausb_kernel_class) {
		status = -ENOMEM;
		goto cleanup;
	}

	if (!device_create(mausb_kernel_class, NULL, mausb_major_kernel, NULL,
			   MAUSB_KERNEL_DEV_NAME "_dev")) {
		status = -ENOMEM;
		goto cleanup;
	}
	device_created = 1;
	cdev_init(&mausb_kernel_dev, &mausb_file_ops);
	status = cdev_add(&mausb_kernel_dev, mausb_major_kernel, 1);
	if (status)
		goto cleanup;
	return 0;
cleanup:
	mausb_cleanup_dev(device_created);
	return status;
}

void mausb_cleanup_dev(int device_created)
{
	if (device_created) {
		device_destroy(mausb_kernel_class, mausb_major_kernel);
		cdev_del(&mausb_kernel_dev);
	}

	if (mausb_kernel_class)
		class_destroy(mausb_kernel_class);

	unregister_chrdev_region(mausb_major_kernel, 1);
}
