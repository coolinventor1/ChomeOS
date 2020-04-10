// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2019 - 2020 DisplayLink (UK) Ltd.
 */
#include "hcd.h"

#include "utils.h"

static int mausb_bus_match(struct device *dev, struct device_driver *drv);

static const struct file_operations mausb_fops;

static unsigned int major;
static unsigned int minor = 1;
static dev_t devt;
static struct device *device;

struct mausb_hcd	*mhcd;
static struct class	*mausb_class;
static struct bus_type	mausb_bus_type = {
	.name	= DEVICE_NAME,
	.match	= mausb_bus_match,
};

static struct device_driver mausb_driver = {
	.name	= DEVICE_NAME,
	.bus	= &mausb_bus_type,
	.owner	= THIS_MODULE,
};

static void mausb_remove(void)
{
	struct usb_hcd *hcd, *shared_hcd;

	hcd	   = mhcd->hcd_hs_ctx->hcd;
	shared_hcd = mhcd->hcd_ss_ctx->hcd;

	if (shared_hcd) {
		usb_remove_hcd(shared_hcd);
		usb_put_hcd(shared_hcd);
		mhcd->hcd_ss_ctx = NULL;
	}

	usb_remove_hcd(hcd);
	usb_put_hcd(hcd);
	mhcd->hcd_hs_ctx = NULL;
}

static int mausb_bus_match(struct device *dev, struct device_driver *drv)
{
	if (strncmp(dev->bus->name, drv->name, strlen(drv->name)))
		return 0;
	else
		return 1;
}

int mausb_init_hcd(void)
{
	int retval = register_chrdev(0, DEVICE_NAME, &mausb_fops);

	if (retval < 0)
		return retval;

	major = (unsigned int)retval;
	retval = bus_register(&mausb_bus_type);
	if (retval)
		goto bus_register_error;

	mausb_class = class_create(THIS_MODULE, CLASS_NAME);
	if (IS_ERR(mausb_class)) {
		retval = (int)PTR_ERR(mausb_class);
		goto class_error;
	}

	retval = driver_register(&mausb_driver);
	if (retval)
		goto driver_register_error;

	mhcd = kzalloc(sizeof(*mhcd), GFP_ATOMIC);
	if (!mhcd) {
		retval = -ENOMEM;
		goto mausb_hcd_alloc_failed;
	}

	devt = MKDEV(major, minor);
	device = device_create(mausb_class, NULL, devt, mhcd, DEVICE_NAME);
	if (IS_ERR(device)) {
		retval = (int)IS_ERR(device);
		goto device_create_error;
	}

	device->driver = &mausb_driver;

	return retval;
device_create_error:
	kfree(mhcd);
	mhcd = NULL;
mausb_hcd_alloc_failed:
	driver_unregister(&mausb_driver);
driver_register_error:
	class_destroy(mausb_class);
class_error:
	bus_unregister(&mausb_bus_type);
bus_register_error:
	unregister_chrdev(major, DEVICE_NAME);

	return retval;
}

void mausb_deinit_hcd(void)
{
	if (mhcd) {
		mausb_remove();
		device_destroy(mausb_class, devt);
		driver_unregister(&mausb_driver);
		class_destroy(mausb_class);
		bus_unregister(&mausb_bus_type);
		unregister_chrdev(major, DEVICE_NAME);
	}
}
