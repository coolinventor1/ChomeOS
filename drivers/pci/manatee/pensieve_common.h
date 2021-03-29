/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * Common state for the PCI device.
 *
 * Copyright (C) 2021 Google, Inc.
 *
 * Author: Abhishek Bhardwaj <abhishekbh@chromium.org>
 */

#ifndef PENSIEVE_COMMON_H_
#define PENSIEVE_COMMON_H_

#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/idr.h>
#include <linux/spinlock.h>
#include <linux/types.h>

#define DRIVER_NAME "pensieve"

#define PENSIEVE_VENDOR_ID 0x1AE0
#define PENSIEVE_DEVICE_ID 0x1234

struct pensieve_driver_priv {
	// BARs for the PCI device.
	u8 __iomem *hwmem;

	// Maps a UID to kernel memory allocated in response to
	// |PENSIEVE_IOCTL_SEND|.
	struct idr kernel_mem_map;

	struct cdev cdev;

	int dev_major;

	struct device *pensieve_device;
	struct class *pensieve_class;

	spinlock_t lock;
};

struct pensieve_driver_priv *get_driver_data(void);

#endif
