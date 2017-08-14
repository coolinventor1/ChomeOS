/*
 * Backlight driver for Richtek RT8555
 *
 * Copyright (C) 2017 Google, Inc.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#include <linux/backlight.h>
#include <linux/delay.h>
#include <linux/gpio.h>
#include <linux/i2c.h>
#include <linux/of_device.h>
#include <linux/of_gpio.h>

#define RT8555_MAX_BRIGHTNESS 0xFF

#define RT8555_REG_0x00		0x00
#define RT8555_REG_BRIGHTNESS_LSB_1	0x04

#define RT8555_ILED_BRIGHTNESS_SEL	BIT(1)

/* TODO
   DC mode
   ILED Brightness Selection
   ?switching frequency
   ?current limit
   ?ovp
   ?led current
   ?ldo reg voltage
   ?brightness compensation
   ?fade in/out
   ?soft start
   ?smart dither
   ?26kHz mode division freq
   ?otp
*/
 

struct rt8555 {
	struct i2c_client *i2c;
	struct backlight_device *bl_dev;
	struct device *dev;
	int enable_gpio;
	bool bl_on;
	// TODO: lock?
};

static void __rt8555_bl_on_off(struct rt8555 *rt8555, bool on) {
	if ((on == rt8555->bl_on) || !gpio_is_valid(rt8555->enable_gpio))
		return;

	gpio_set_value(rt8555->enable_gpio, on);
	rt8555->bl_on = on;
}

static void rt8555_bl_on(struct rt8555 *rt8555)
{
	__rt8555_bl_on_off(rt8555, true);
}

static void rt8555_bl_off(struct rt8555 *rt8555)
{
	__rt8555_bl_on_off(rt8555, false);
}

static int rt8555_update_status(struct backlight_device *bl)
{
	int rc;
	struct rt8555 *rt8555 = bl_get_data(bl);
	int brightness = bl->props.brightness;

	if (bl->props.state & BL_CORE_SUSPENDED)
		brightness = 0;

	if ((bl->props.power != FB_BLANK_UNBLANK) ||
		(bl->props.fb_blank != FB_BLANK_UNBLANK))
		/* framebuffer in low power mode or blanking active */
		brightness = 0;

	if (brightness > 0) {
		// TODO: set brightness

		if (!rt8555->bl_on)
			rt8555_bl_on(rt8555);
	} else {
		rt8555_bl_off(rt8555);
	}

	dev_dbg(rt8555->dev, "brightness set to %d\n", brightness);

	return rc;
}

static const struct backlight_ops rt8555_bl_ops = {
	.options = BL_CORE_SUSPENDRESUME,
	// .get_brightness		= rt8555_get_brightness,
	.update_status		= rt8555_update_status,
};

static void rt8555_hw_reset(struct rt8555 *rt8555) {
	if (!gpio_is_valid(rt8555->enable_gpio))
		return;

	gpio_set_value_cansleep(rt8555->enable_gpio, 0);
	msleep(20);
	gpio_set_value_cansleep(rt8555->enable_gpio, 1);
}

static int rt8555_init(struct rt8555 *rt8555)
{
	int rc;
	s32 val;

	rt8555_hw_reset(rt8555);

	// TODO: init other regs first?
	val = i2c_smbus_read_byte_data(rt8555->i2c, 0x00);
	if (val < 0)
		return val;
	val |= RT8555_ILED_BRIGHTNESS_SEL;
	rc = i2c_smbus_write_byte_data(rt8555->i2c, 0x00, val);
	if (rc < 0)
		return rc;

	return 0;
}

static int rt8555_probe(struct i2c_client *client,
			const struct i2c_device_id *id)
{
	struct rt8555 *rt8555;
	struct device_node *np;
	struct backlight_device *bl_dev;
	struct backlight_properties props;
	s32 val;

	np = client->dev.of_node;
	if (!np) {
		// TODO: support platform data?
		// TODO: message
		return -EINVAL;
	}

	rt8555 = devm_kzalloc(&client->dev, sizeof(*rt8555), GFP_KERNEL);
	if (!rt8555)
		return -ENOMEM;

	i2c_set_clientdata(client, rt8555);
	rt8555->i2c = client;

	rt8555->enable_gpio = of_get_named_gpio(np, "gpios-enable", 0);
	if (gpio_is_valid(rt8555->enable_gpio))
		rt8555->bl_on = gpio_get_value(rt8555->enable_gpio);
	else
		rt8555->bl_on = true; // TODO: needed?

	memset(&props, 0, sizeof(struct backlight_properties));
	props.type = BACKLIGHT_RAW;
	props.max_brightness = RT8555_MAX_BRIGHTNESS;
	// TODO: set default brightness?

	rt8555->bl_dev = devm_backlight_device_register(&client->dev, "rt8555",
							&client->dev, NULL,
							&rt8555_bl_ops, &props);
	if (IS_ERR(rt8555->bl_dev))
		return PTR_ERR(rt8555->bl_dev);

	rt8555->dev = &rt8555->bl_dev->dev;

	rt8555_init(rt8555);

	backlight_update_status(rt8555->bl_dev);

	return 0;
}

static int rt8555_remove(struct i2c_client *client)
{
	struct rt8555 *rt8555 = i2c_get_clientdata(client);

	rt8555->bl_dev->props.brightness = 0;
	backlight_update_status(rt8555->bl_dev);

	// TODO: have enable/disable if state isn't lost w/o enable/disable?
	if (rt8555->enable_gpio >= 0)
		gpio_set_value(rt8555->enable_gpio, 0);

	return 0;
}

static const struct of_device_id rt8555_dt_match[] = {
	{ .compatible = "richtek,rt8555", },
	{ }
};
MODULE_DEVICE_TABLE(of, rt8555_dt_match); // TODO: is this redundant?

static const struct i2c_device_id rt8555_i2c_id[] = {
	{ "rt8555", },
	{ }
};
MODULE_DEVICE_TABLE(i2c, rt8555_i2c_id);  // TODO: is this redundant?

static struct i2c_driver rt8555_driver = {
	.driver = {
		   .name = "rt8555",
		   .of_match_table = of_match_ptr(rt8555_dt_match),
		   },
	.probe = rt8555_probe,
	.remove = rt8555_remove,
	.id_table = rt8555_i2c_id,
};

module_i2c_driver(rt8555_driver);


MODULE_DESCRIPTION("Backlight Driver for Richtek 8555");
MODULE_AUTHOR("Matthias Kaehlcke <mka@chromium.org>");
MODULE_LICENSE("GPL v2");
