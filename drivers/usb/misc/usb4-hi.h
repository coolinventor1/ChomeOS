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

struct usb4_hi_dev;
struct usb4_hi;

/**
 * struct usb4_hi_operations - USB4 Host Interface low-level hardware operations
 * @interrupt_enable: Callback to enable or disable event/ring interrupt
 * counting on the host controller.
 * @interrupt_state: Callback to retrieve the current interrupt counting state.
 * If @count is non-NULL, writes the interrupt trigger count associated with
 * interrupt index @num to it.
 * @get_resources: Callback to retrieve the physical BAR address and mapped memory
 * size of the USB4 Host Controller.
 *
 * This structure defines the driver-specific operations that a hardware-specific
 * transport module (such as PCI) must implement to interface with the core
 * usb4_hi character device layer.
 */
struct usb4_hi_operations {
	void (*interrupt_enable)(struct usb4_hi *usb4_hi, const bool enable);
	bool (*interrupt_state)(struct usb4_hi *usb4_hi, const u32 num, u32 *count);
	void (*get_resources)(struct usb4_hi *usb4_hi,
			      resource_size_t *paddr, resource_size_t *size);
};

/**
 * usb4_hi_dev_register - Register a usb4_hi client character device interface
 * @dev: Parent device object
 * @dev_name: Name for the registered misc device
 * @ops: Pointer to hardware-specific operations structure
 * @num_rings: Total number of TX/RX rings supported by the hardware
 *
 * Configures, and registers a character device interface under the Linux misc
 * subsystem, allocating sysfs interrupt counters based on the supplied @num_rings.
 *
 * Return: A pointer to the newly allocated &struct usb4_hi_dev on success,
 * or an ERR_PTR value on failure.
 */
struct usb4_hi_dev *usb4_hi_dev_register(struct device *dev,
					 const char *dev_name,
					 struct usb4_hi_operations *ops,
					 const int num_rings);

/**
 * usb4_hi_dev_deregister - Deregister and clean up a usb4_hi character device
 * @usb4_hi: Pointer to the registered usb4_hi device context
 *
 * Dismantles the misc device freeing up associated dynamic structures.
 */
void usb4_hi_dev_deregister(struct usb4_hi_dev *usb4_hi);

#endif
