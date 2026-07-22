/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * USB4 HI character device interface
 *
 * Copyright (C) 2026 USB-IF
 * Author: USB-IF <admin@usb.org>
 */

#ifndef USB4_HI_H_
#define USB4_HI_H_

#include <linux/types.h>
#include <linux/miscdevice.h>

/* Host Register Offsets */
#define REG_RING_NOTIFY_BASE	0x37800
#define REG_RING_INTERRUPT_BASE	0x38200
#define REG_HOP_COUNT		0x39640
#define TOTAL_PATHS_MASK	0x7ff

/**
 * struct usb4_hi - USB4_HI data structure for PCI-based host controller.
 * @dev: device interface object
 * @irq: interrupt number
 * @num_rings: number of rings
 * @num_irqs: number of tx/rx interrupts
 * @irq_cnts: array of interrupt counters
 * @interrupt_enabled: enable/disable interrupt counting
 * @iobase: base address for read/write operations to USB4 HI
 * @misc: Underlying dynamic miscdevice registration structure
 */
struct usb4_hi {
	struct device *dev;
	int irq;
	int num_rings;
	int num_irqs;
	int *irq_cnts;
	bool interrupt_enabled;
	void __iomem *iobase;
	struct miscdevice misc;
};

/**
 * usb4_hi_dev_register - Register a usb4_hi client character device interface
 * @usb4_dev: Parent device object
 * @dev_name: Name for the registered misc device
 *
 * Configures, and registers a character device interface under the Linux misc
 * subsystem, allocating sysfs interrupt counters.
 *
 * Return: 0 on success, or error code on failure.
 */
int usb4_hi_dev_register(struct usb4_hi *usb4_dev, const char *dev_name);

/**
 * usb4_hi_dev_deregister - Deregister and clean up a usb4_hi character device
 * @usb4_dev: Pointer to the registered usb4_hi device context
 *
 * Dismantles the misc device freeing up associated dynamic structures.
 */
void usb4_hi_dev_deregister(struct usb4_hi *usb4_dev);

irqreturn_t usb4_hi_ring_irq(struct usb4_hi *usb4_dev);

#endif
