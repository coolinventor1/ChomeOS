// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2021, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#include <linux/kernel.h>
#include <linux/module.h>

#include "t7xx_dev.h"
#include "t7xx_skb_util.h"

static struct class *dev_class;

int ccci_register_device(const char *name, int major, int minor)
{
	struct device *dev;

	dev = device_create(dev_class, NULL, MKDEV(major, minor), NULL, "%s", name);

	return IS_ERR(dev) ? PTR_ERR(dev) : 0;
}

void ccci_unregister_device(int major, int minor)
{
	device_destroy(dev_class, MKDEV(major, minor));
}

int __init ccci_init(void)
{
	dev_class = class_create(THIS_MODULE, "ccci_node");
	return ccci_skb_pool_alloc();
}

void ccci_release(void)
{
	ccci_skb_pool_free();

	if (dev_class) {
		class_destroy(dev_class);
		dev_class = NULL;
	}
}
