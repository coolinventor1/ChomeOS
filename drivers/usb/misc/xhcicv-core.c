// SPDX-License-Identifier: (GPL-2.0+)
/*
 * XHCI Compliance Driver - init and chardev functions
 *
 * Copyright (C) 2026 USB-IF
 * Author: USB-IF <admin@usb.org>
 */

#include <linux/bitfield.h>
#include <linux/device.h>
#include <linux/fs.h>
#include <linux/interrupt.h>
#include <linux/types.h>
#include <linux/string_choices.h>

#include "xhcicv.h"
#include "xhcicv-ioctl.h"

#define XHCI_DRIVER_INTERFACE_VERSION       0x01000000

#define XHCICV_IOCTL_BASE 0x70

#define IOCTL_XHCI_READ_REGISTER_64         _IOWR(XHCICV_IOCTL_BASE, 0x01, struct xhcicv_64bit_register)
#define IOCTL_XHCI_WRITE_REGISTER_64        _IOR(XHCICV_IOCTL_BASE, 0x02, struct xhcicv_64bit_register)
#define IOCTL_XHCI_READ_REGISTER_32         _IOWR(XHCICV_IOCTL_BASE, 0x03, struct xhcicv_32bit_register)
#define IOCTL_XHCI_WRITE_REGISTER_32        _IOR(XHCICV_IOCTL_BASE, 0x04, struct xhcicv_32bit_register)

#define IOCTL_XHCI_ALLOCATE_BUFFER          _IOWR(XHCICV_IOCTL_BASE, 0x7, struct xhcicv_allocate_buffer)
#define IOCTL_XHCI_FREE_BUFFER              _IOR(XHCICV_IOCTL_BASE, 0x8,  void*)
#define IOCTL_XHCI_READ_BUFFER              _IOWR(XHCICV_IOCTL_BASE, 0x9, struct xhcicv_read_write_buffer)
#define IOCTL_XHCI_WRITE_BUFFER             _IOWR(XHCICV_IOCTL_BASE, 0xa, struct xhcicv_read_write_buffer)

//#define IOCTL_XHCI_CREATE_EVENT_RING        _IOW(XHCICV_IOCTL_BASE, 0xb, uint16_t)
//#define IOCTL_XHCI_REMOVE_EVENT_RING        _IOW(XHCICV_IOCTL_BASE, 0xc, uint16_t)
#define IOCTL_XHCI_GET_EVENT_TRB            _IOWR(XHCICV_IOCTL_BASE, 0xd, struct xhcicv_event_trb)
#define IOCTL_XHCI_WAIT_FOR_INTERRUPT       _IOWR(XHCICV_IOCTL_BASE, 0xf, struct xhcicv_wait_for_interrupt)

static ssize_t version_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "%x\n", XHCI_DRIVER_INTERFACE_VERSION);
}
static DEVICE_ATTR_RO(version);

static ssize_t interface_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	struct miscdevice *misc = dev_get_drvdata(dev);
	struct xhcicv *xhcicv = container_of(misc, struct xhcicv, misc);

	return sysfs_emit(buf, "%x\n", xhcicv_get_host_controller_interface(xhcicv));
}
static DEVICE_ATTR_RO(interface);

static ssize_t clear_event_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t size)
{
	struct miscdevice *misc = dev_get_drvdata(dev);
	struct xhcicv *xhcicv = container_of(misc, struct xhcicv, misc);
	u32 interrupter;
	int err = kstrtou32(buf, 10, &interrupter);

	if (!err)
		err = xhcicv_clear_portstatus_event(xhcicv, interrupter);

	if (!err)
		return size;
	return err;
}
static DEVICE_ATTR_WO(clear_event);

static ssize_t event_ring_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t size)
{
	struct miscdevice *misc = dev_get_drvdata(dev);
	struct xhcicv *xhcicv = container_of(misc, struct xhcicv, misc);
	bool enabled;
	int err = kstrtobool(buf, &enabled);

	if (err)
		return err;

	if (enabled)
		err = xhcicv_create_event_ring(xhcicv);
	else
		err = xhcicv_remove_event_ring(xhcicv);

	if (!err)
		return size;
	return err;
}
static DEVICE_ATTR_WO(event_ring);

static struct attribute *xhcicv_attrs[] = {
	&dev_attr_version.attr,
	&dev_attr_interface.attr,
	&dev_attr_clear_event.attr,
	&dev_attr_event_ring.attr,
	NULL
};

static const struct attribute_group xhcicv_attr_group = {
	.attrs = xhcicv_attrs
};

static const struct attribute_group *xhcicv_groups[] = {
	&xhcicv_attr_group,
	NULL
};

static long xhcicv_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	struct miscdevice *misc = file->private_data;
	struct device *dev = misc->parent;
	struct xhcicv *xhcicv = container_of(misc, struct xhcicv, misc);
	int ret = 0;

	switch (cmd) {
	case IOCTL_XHCI_READ_REGISTER_32:
		ret = xhcicv_read_write_register32(xhcicv, arg, true);
		break;
	case IOCTL_XHCI_WRITE_REGISTER_32:
		ret = xhcicv_read_write_register32(xhcicv, arg, false);
		break;
	case IOCTL_XHCI_READ_REGISTER_64:
		ret = xhcicv_read_write_register64(xhcicv, arg, true);
		break;
	case IOCTL_XHCI_WRITE_REGISTER_64:
		ret = xhcicv_read_write_register64(xhcicv, arg, false);
		break;
	case IOCTL_XHCI_ALLOCATE_BUFFER:
		ret = xhcicv_allocate_buffer(xhcicv, arg);
		break;
	case IOCTL_XHCI_FREE_BUFFER:
		ret = xhcicv_free_buffer(xhcicv, arg);
		break;
	case IOCTL_XHCI_READ_BUFFER:
		ret = xhcicv_read_buffer(xhcicv, arg);
		break;
	case IOCTL_XHCI_WRITE_BUFFER:
		ret = xhcicv_write_buffer(xhcicv, arg);
		break;
/*	case IOCTL_XHCI_CREATE_EVENT_RING:
		ret = xhcicv_create_event_ring(xhcicv, arg);
		break;
	case IOCTL_XHCI_REMOVE_EVENT_RING:
		ret = xhcicv_remove_event_ring(xhcicv, arg);
		break;*/
	case IOCTL_XHCI_GET_EVENT_TRB:
		ret = xhcicv_get_event_trb(xhcicv, arg);
		break;
	case IOCTL_XHCI_WAIT_FOR_INTERRUPT:
		ret = xhcicv_wait_for_interrupt(xhcicv, arg);
		break;
	default:
		dev_err(dev, "Unhandled IOCTL call: %u", cmd);
		ret = -EINVAL;
	}

	return ret;
}

const struct file_operations xhcicv_fops = {
	.owner                  = THIS_MODULE,
	.unlocked_ioctl         = xhcicv_ioctl,
};

int xhcicv_init(struct xhcicv *xhcicv, const char *dev_name)
{
	uint32_t offset;

	init_completion(&xhcicv->completion);
	INIT_KFIFO(xhcicv->intr_fifo);
	spin_lock_init(&xhcicv->intr_lock);
	init_waitqueue_head(&xhcicv->intr_wait);

	xhcicv->cap_regs = xhcicv->xhc_base;
	offset = FIELD_GET(0xFF, readl(xhcicv->cap_regs));
	xhcicv->op_regs = xhcicv->xhc_base + offset;

	offset = readl(xhcicv->cap_regs + RUNTIME_REG_OFFSET) & RUNTIME_REG_OFFSET_MASK;
	xhcicv->runtime_regs = xhcicv->xhc_base + offset;
	offset = readl(xhcicv->cap_regs + DB_REG_OFFSET) & DB_REG_OFFSET_MASK;
	xhcicv->db_regs = xhcicv->xhc_base + offset;

	xhcicv->misc.groups = xhcicv_groups;
	xhcicv->misc.minor = MISC_DYNAMIC_MINOR;
	xhcicv->misc.fops = &xhcicv_fops;
	xhcicv->misc.parent = xhcicv->dev;
	xhcicv->misc.name = dev_name;
	xhcicv->misc.mode = 0644;

	return misc_register(&xhcicv->misc);
}

void xhcicv_exit(struct xhcicv *xhcicv)
{
	misc_deregister(&xhcicv->misc);
}
