// SPDX-License-Identifier: GPL-2.0
/*
 * Keyboard backlight LED driver for the Wilco Embedded Controller
 *
 * Copyright 2019 Google LLC
 *
 * The EC is in charge of controlling the keyboard backlight on
 * the Wilco platform. We expose a standard LED class device at
 * /sys/class/leds/wilco::kbd_backlight. Power Manager normally
 * controls the backlight by writing a percentage in range [0, 100]
 * to the brightness property. This driver is modeled after the
 * standard Chrome OS keyboard backlight driver at
 * drivers/platform/chrome/cros_kbd_led_backlight.c
 *
 * Some Wilco devices do not support a keyboard backlight. This
 * is checked in probe(), and in this case the sysfs entry will
 * not appear, and everything will behave normally.
 *
 * When the EC is reset (loses all AC and battery power), it will
 * restart in some unpredictable state. The brightness on the
 * keyboard could be anything, and reading the brightness
 * from the EC is undefined behavior. Therefore, at startup the
 * brightness should be set, and then everything will work.
 */

#include <linux/leds.h>
#include <linux/err.h>
#include <linux/module.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/platform_data/wilco-ec.h>
#include <linux/platform_device.h>
#include <linux/slab.h>

#define DRV_NAME		"wilco-kbd-backlight"

#define EC_COMMAND_KB_BKLIGHT	0x75
#define KBBL_MSG_SIZE		16
/*
 * The mode we care about is PWM mode, where we separately supply a
 * literal percentage to set the brightness to. We need to set the proper
 * KBBL_PWM_MODE flag in the KBBL_MODE_INDEX-th byte in the message, and
 * then supply the percentage within the KBBL_BRIGHTNESS_INDEX-th byte
 * within the message. When we read the brightness, the percentage is
 * returned in this same byte location.
 */
#define KBBL_PWM_MODE		BIT(1)	/* flag to set brightness by percent */
#define KBBL_MODE_INDEX		2	/* location of mode flags */
#define KBBL_BRIGHTNESS_INDEX	7	/* location of brightness percent */

/* What action do we want the EC to perform? */
enum kbbl_subcommand {
	KBBL_GET_FEATURES = 0x00,
	KBBL_GET_STATE = 0x01,
	KBBL_SET_STATE = 0x02,
};

struct wilco_keyboard_led_data {
	struct wilco_ec_device *ec;
	struct led_classdev led;
};

static void keyboard_led_set_brightness(struct led_classdev *cdev,
					enum led_brightness brightness)
{
	u8 request[KBBL_MSG_SIZE];
	struct wilco_ec_message msg;
	struct wilco_keyboard_led_data *data;
	int ret;

	memset(&request, 0, sizeof(request));
	request[0] = KBBL_SET_STATE;
	request[KBBL_MODE_INDEX] = KBBL_PWM_MODE;
	request[KBBL_BRIGHTNESS_INDEX] = brightness;

	memset(&msg, 0, sizeof(msg));
	msg.type = WILCO_EC_MSG_LEGACY;
	msg.command = EC_COMMAND_KB_BKLIGHT;
	msg.request_data = &request;
	msg.request_size = sizeof(request);
	msg.response_size = 0;

	data = container_of(cdev, struct wilco_keyboard_led_data, led);
	ret = wilco_ec_mailbox(data->ec, &msg);
	if (ret < 0)
		dev_err(cdev->dev, "Failed setting keyboard brightness: %d",
			ret);
}

static enum led_brightness
keyboard_led_get_brightness(struct led_classdev *cdev)
{
	u8 request = KBBL_GET_STATE;
	u8 response[KBBL_MSG_SIZE];
	struct wilco_ec_message msg;
	struct wilco_keyboard_led_data *data;
	int ret;

	memset(&msg, 0, sizeof(msg));
	msg.type = WILCO_EC_MSG_LEGACY;
	msg.command = EC_COMMAND_KB_BKLIGHT;
	msg.request_data = &request;
	msg.request_size = sizeof(request);
	msg.response_data = &response;
	msg.response_size = sizeof(response);

	data = container_of(cdev, struct wilco_keyboard_led_data, led);
	ret = wilco_ec_mailbox(data->ec, &msg);
	if (ret < 0) {
		dev_err(cdev->dev, "Failed getting keyboard brightness: %d",
			ret);
		/*
		 * The LED core doesn't actually do anything with this,
		 * it just fails to update the brightness field of the
		 * led_classdev. In that case the old value will be displayed,
		 * which was initialized to 0 at probe().
		 */
		return ret;
	}

	return response[KBBL_BRIGHTNESS_INDEX];
}

static inline bool keyboard_leds_exist(struct wilco_ec_device *ec)
{
	u8 request = KBBL_GET_FEATURES;
	u8 response;
	struct wilco_ec_message msg;
	int ret;

	memset(&msg, 0, sizeof(msg));
	msg.flags = WILCO_EC_FLAG_RAW_RESPONSE;
	msg.type = WILCO_EC_MSG_LEGACY;
	msg.command = EC_COMMAND_KB_BKLIGHT;
	msg.request_data = &request;
	msg.request_size = sizeof(request);
	msg.response_data = &response;
	msg.response_size = sizeof(response);

	ret = wilco_ec_mailbox(ec, &msg);
	if (ret < 0) {
		dev_err(ec->dev,
			"Failed checking keyboard backlight support: %d", ret);
		return false;
	}

	/* EC returns 0xFF in MBOX[0] if backlight is not supported. */
	return response != 0xFF;
}

static int keyboard_led_probe(struct platform_device *pdev)
{
	struct wilco_ec_device *ec = dev_get_drvdata(pdev->dev.parent);
	struct wilco_keyboard_led_data *data;
	int error;

	if (!keyboard_leds_exist(ec))
		return -ENXIO;

	data = devm_kzalloc(&pdev->dev, sizeof(*data), GFP_KERNEL);
	if (!data)
		return -ENOMEM;

	data->ec = ec;
	/* To get recognized by Power Manager needs to have "*:kbd_backlight" */
	data->led.name = "wilco::kbd_backlight";
	data->led.max_brightness = 100;
	/* Init so if led.brightness_get() fails, we have default val to show */
	data->led.brightness = 0;
	data->led.flags = LED_CORE_SUSPENDRESUME;
	data->led.brightness_set = keyboard_led_set_brightness;
	data->led.brightness_get = keyboard_led_get_brightness;

	error = devm_led_classdev_register(&pdev->dev, &data->led);
	if (error)
		return error;

	return 0;
}

static struct platform_driver keyboard_led_driver = {
	.driver = {
		.name = DRV_NAME,
	},
	.probe = keyboard_led_probe,
};
module_platform_driver(keyboard_led_driver);

MODULE_AUTHOR("Nick Crews <ncrews@chromium.org>");
MODULE_DESCRIPTION("Wilco keyboard backlight LED driver");
MODULE_LICENSE("GPL v2");
MODULE_ALIAS("platform:" DRV_NAME);
