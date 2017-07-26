/*
 *  HID driver for Google Hammer device.
 *
 *  Copyright (c) 2017 Google Inc.
 *  Author: Wei-Ning Huang <wnhuang@google.com>
 */

/*
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation; either version 2 of the License, or (at your option)
 * any later version.
 */

#include <linux/hid.h>
#include <linux/leds.h>
#include <linux/module.h>
#include <linux/usb.h>

#include "hid-ids.h"

#define MAX_BRIGHTNESS 100

struct hammer_kbd_leds {
	struct led_classdev cdev;
	struct hid_device *hdev;
	unsigned int brightness;
};

struct hammer_drvdata {
	struct hammer_kbd_leds *kbd_backlight;
};

static int hammer_kbd_brightness_set_blocking(struct led_classdev *cdev,
		enum led_brightness br)
{
	struct hammer_kbd_leds *led = container_of(cdev,
						   struct hammer_kbd_leds,
						   cdev);
	char buf[2] = { 0, br };
	int ret;

	ret = hid_hw_output_report(led->hdev, buf, sizeof(buf));
	if (ret == -ENOSYS)
		ret = hid_hw_raw_request(led->hdev, 0, buf, sizeof(buf),
				         HID_OUTPUT_REPORT,
					 HID_REQ_SET_REPORT);
	if (ret < 0)
		hid_err(led->hdev, "failed to set keyboard backlight: %d\n",
			ret);
	return ret;
}

static int hammer_register_leds(struct hid_device *hdev)
{
	struct hammer_drvdata *drvdata = hid_get_drvdata(hdev);

	drvdata->kbd_backlight = devm_kzalloc(&hdev->dev,
					      sizeof(struct hammer_kbd_leds),
					      GFP_KERNEL);
	if (!drvdata->kbd_backlight)
		return -ENOMEM;

	drvdata->kbd_backlight->brightness = 0;
	drvdata->kbd_backlight->hdev = hdev;
	drvdata->kbd_backlight->cdev.name = "hammer::kbd_backlight";
	drvdata->kbd_backlight->cdev.max_brightness = MAX_BRIGHTNESS;
	drvdata->kbd_backlight->cdev.brightness_set_blocking =
		hammer_kbd_brightness_set_blocking;
	drvdata->kbd_backlight->cdev.flags = LED_HW_PLUGGABLE;

	return devm_led_classdev_register(&hdev->dev,
		&drvdata->kbd_backlight->cdev);
}

static int hammer_input_configured(struct hid_device *hdev,
				   struct hid_input *hi)
{
	struct usb_interface *intf = to_usb_interface(hdev->dev.parent);
	struct hammer_drvdata *drvdata;

	drvdata = devm_kzalloc(&hdev->dev, sizeof(*drvdata), GFP_KERNEL);
	if (drvdata == NULL) {
		hid_err(hdev, "Can't alloc hammer driver data.\n");
		return -ENOMEM;
	}
	hid_set_drvdata(hdev, drvdata);

	if (intf->cur_altsetting->desc.bInterfaceProtocol ==
	    USB_INTERFACE_PROTOCOL_KEYBOARD) {
		if (hammer_register_leds(hdev))
			hid_warn(hdev,
				"Failed to initialize keyboard backlight.\n");
	}

	return 0;
}

static const struct hid_device_id hammer_devices[] = {
	{ HID_USB_DEVICE(USB_VENDOR_ID_GOOGLE, USB_DEVICE_ID_GOOGLE_HAMMER) },
	{ }
};
MODULE_DEVICE_TABLE(hid, hammer_devices);

static struct hid_driver hammer_driver = {
	.name = "hammer",
	.id_table = hammer_devices,
	.input_configured = hammer_input_configured,
};
module_hid_driver(hammer_driver);

MODULE_LICENSE("GPL");
