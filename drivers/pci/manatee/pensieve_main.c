// SPDX-License-Identifier: GPL-2.0+
/*
 * - "pensieve" represents an emulated MMIO based PCI device that
 *   effectively forwards guest physical memory to the host.
 * - This file contains the entry point of the driver which reads
 *   the device configuration and sets up the virtual memory mapped
 *   to available BARs.
 * - Writing to the BAR of this device results in the emulated host
 *   device getting information about guest physical memory.
 * - The guest user interacts with the device via a character
 *  device exposed in pensieve_chardev.c
 *
 * Copyright (C) 2021 Google, Inc.
 *
 * Author: Abhishek Bhardwaj <abhishekbh@chromium.org>
 */

#include <linux/fs.h>
#include <linux/init.h>
#include <linux/interrupt.h>
#include <linux/module.h>
#include <linux/pci.h>
#include <linux/spinlock.h>

#include "pensieve_chardev.h"
#include "pensieve_common.h"
#include "pensieve_log.h"

#define CLASS_NAME "pensieve-dev"
#define DEVICE_NAME "pensieve"
#define DEV_MINOR_NUMBER 0
#define DRIVER_VERSION "0.1"
#define DRIVER_DESCRIPTION "pensieve guest-to-host memory forwarder"
#define DRIVER_COPYRIGHT "Copyright (c) 2021 Google Inc."

static struct pci_device_id pensieve_id_table[] = {
	{ PCI_DEVICE(PENSIEVE_VENDOR_ID, PENSIEVE_DEVICE_ID) },
	{
		0,
	}
};

MODULE_DEVICE_TABLE(pci, pensieve_id_table);

static const struct file_operations pensieve_fops = { .owner = THIS_MODULE,
						      .open = pensieve_open,
						      .release =
							      pensieve_release,
						      .unlocked_ioctl =
							      pensieve_ioctl,
						      .read = pensieve_read,
						      .write = pensieve_write };

// Holds all driver private state.
static struct pensieve_driver_priv *driver_priv;

struct pensieve_driver_priv *get_driver_data(void)
{
	return driver_priv;
}

static int pensieve_probe(struct pci_dev *pdev,
			  const struct pci_device_id *ent);
static void pensieve_remove(struct pci_dev *pdev);

static struct pci_driver pensieve_pci_driver = { .name = DRIVER_NAME,
						 .id_table = pensieve_id_table,
						 .probe = pensieve_probe,
						 .remove = pensieve_remove };

static int __init pensieve_init(void)
{
	LOG_INFO("Loading pensieve driver");
	return pci_register_driver(&pensieve_pci_driver);
}

static void __exit pensieve_exit(void)
{
	pci_unregister_driver(&pensieve_pci_driver);
}

static void pci_read_irq(struct pci_dev *dev)
{
	u8 b;

	pci_read_config_byte(dev, PCI_INTERRUPT_PIN, &b);
	dev->pin = b;
	pci_read_config_byte(dev, PCI_INTERRUPT_LINE, &b);
	dev->irq = b;
	LOG_INFO("XXX: %s %u %u\n", __func__, dev->pin, dev->irq);
}

static irqreturn_t pensieve_irq(int irq, void *cookie)
{
	LOG_INFO("XXX: In IRQ irq=%d cookie=%x\n", irq, cookie);
	return IRQ_HANDLED;
}

int read_device_config(struct pci_dev *pdev)
{
	u16 vendor, device, status_reg, command_reg;

	pci_read_config_word(pdev, PCI_VENDOR_ID, &vendor);
	pci_read_config_word(pdev, PCI_DEVICE_ID, &device);

	LOG_INFO("Device vid: 0x%X  pid: 0x%X\n", vendor, device);

	pci_read_config_word(pdev, PCI_STATUS, &status_reg);

	LOG_INFO("Device status reg: 0x%X\n", status_reg);

	pci_read_config_word(pdev, PCI_COMMAND, &command_reg);

	if (command_reg | PCI_COMMAND_MEMORY) {
		LOG_INFO("Device supports memory access\n");

		return 0;
	}

	pr_err("Device doesn't supports memory access!");

	return -EIO;
}

static int setup_irq_handler(struct pci_dev *pdev)
{
	pci_read_irq(pdev);
	LOG_INFO("XXX: PIN=%u IRQ=%u\n", pdev->pin, pdev->irq);
	if (request_irq(pdev->irq, pensieve_irq, IRQF_SHARED, DRIVER_NAME,
			(void *)3)) {
		pr_err("XXX: Pensieve IRQ can't be installed\n");
		return -EIO;
	}

	return 0;
}

void release_device(struct pci_dev *pdev)
{
	pci_release_region(pdev, pci_select_bars(pdev, IORESOURCE_MEM));
	pci_disable_device(pdev);
}

static int init_driver_priv(struct pensieve_driver_priv *driver_priv,
			    unsigned long mmio_start, unsigned long mmio_len)
{
	driver_priv->hwmem = ioremap(mmio_start, mmio_len);
	if (!driver_priv->hwmem) {
		pr_err("Failed to ioremap BAR");
		return -EIO;
	}

	LOG_INFO("pensieve mapped resource 0x%lx to 0x%x\n", mmio_start,
		 driver_priv->hwmem);
	idr_init(&driver_priv->kernel_mem_map);
	spin_lock_init(&driver_priv->lock);
	return 0;
}

int create_char_devs(struct pensieve_driver_priv *driver_priv)
{
	int ret = -1;
	dev_t dev = -1;

	ret = alloc_chrdev_region(&dev, 0, 1, DEVICE_NAME);
	if (ret) {
		LOG_ERR("Failed to allocate char dev region. err: %d\n", ret);
		return ret;
	}
	driver_priv->dev_major = MAJOR(dev);

	cdev_init(&driver_priv->cdev, &pensieve_fops);
	driver_priv->cdev.owner = THIS_MODULE;
	cdev_add(&driver_priv->cdev,
		 MKDEV(driver_priv->dev_major, DEV_MINOR_NUMBER), 1);

	driver_priv->pensieve_class = class_create(THIS_MODULE, CLASS_NAME);

	driver_priv->pensieve_device =
		device_create(driver_priv->pensieve_class, NULL,
			      MKDEV(driver_priv->dev_major, DEV_MINOR_NUMBER),
			      NULL, DEVICE_NAME);

	// At this point the device is visible to the universe.
	return 0;
}

void destroy_char_devs(struct pensieve_driver_priv *driver_priv)
{
	device_destroy(driver_priv->pensieve_class,
		       MKDEV(driver_priv->dev_major, DEV_MINOR_NUMBER));
	class_destroy(driver_priv->pensieve_class);
	cdev_del(&driver_priv->cdev);
	unregister_chrdev_region(
		MKDEV(driver_priv->dev_major, DEV_MINOR_NUMBER), MINORMASK);
}

static int pensieve_probe(struct pci_dev *pdev, const struct pci_device_id *ent)
{
	int bar = -1;
	int ret = -1;
	unsigned long mmio_start = 0;
	unsigned long mmio_len = 0;

	ret = read_device_config(pdev);
	if (ret) {
		LOG_ERR("Failed to read device config. err: %d\n", ret);
		return ret;
	}

	bar = pci_select_bars(pdev, IORESOURCE_MEM);
	LOG_INFO("Device available MEM BAR are 0x%x\n", bar);

	ret = pci_enable_device_mem(pdev);
	if (ret) {
		LOG_ERR("Failed to enable device memory. err: %d\n", ret);
		return ret;
	}

	ret = pci_request_region(pdev, bar, DRIVER_NAME);
	if (ret) {
		pci_disable_device(pdev);
		LOG_ERR("Failed to request region. err: %d\n", ret);
		return ret;
	}

	mmio_start = pci_resource_start(pdev, 0 /* bar */);
	mmio_len = pci_resource_len(pdev, 0 /* bar */);
	LOG_INFO("Device resource 0: start at 0x%lx with length %lu\n",
		 mmio_start, mmio_len);

	driver_priv = kzalloc(sizeof(struct pensieve_driver_priv), GFP_KERNEL);
	if (!driver_priv) {
		release_device(pdev);
		LOG_ERR("Failed to alloc private data space\n");
		return -ENOMEM;
	}

	ret = init_driver_priv(driver_priv, mmio_start, mmio_len);
	if (ret) {
		LOG_ERR("Failed to initialize private data. err: %d\n", ret);
		release_device(pdev);
		return ret;
	}
	pci_set_drvdata(pdev, driver_priv);

	// At this point all PCI related state is initialized. The device is
	// ready to handle interrupts.
	ret = setup_irq_handler(pdev);
	if (ret) {
		release_device(pdev);
		LOG_ERR("Failed to setup IRQ. err: %d\n", ret);
		return ret;
	}

	// At this point the device is visible and all code flows should be SMP
	// safe.
	create_char_devs(driver_priv);
	return 0;
}

static void pensieve_remove(struct pci_dev *pdev)
{
	struct pensieve_driver_priv *driver_priv = pci_get_drvdata(pdev);

	destroy_char_devs(driver_priv);

	// Destroy the character device after freeing |driver_priv|. This
	// ensures the character device can access |driver_priv| without
	// worrying about resources being invalidated from underneath.
	if (driver_priv) {
		if (driver_priv->hwmem)
			iounmap(driver_priv->hwmem);
		idr_destroy(&driver_priv->kernel_mem_map);
		kfree(driver_priv);
	}

	release_device(pdev);
	LOG_INFO("Unloaded %s\n", DRIVER_DESCRIPTION);
}

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Abhishek Bhardwaj <abhishekbh@chromium.org>");
MODULE_DESCRIPTION(DRIVER_DESCRIPTION);
MODULE_VERSION(DRIVER_VERSION);

module_init(pensieve_init);
module_exit(pensieve_exit);
