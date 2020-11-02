// SPDX-License-Identifier: GPL-2.0
/*
 * Driver for Goodix touchscreens that use the i2c-hid protocol.
 *
 * Copyright 2020 Google LLC
 */

#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/i2c.h>
#include <linux/input/i2c-hid-core.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_data/i2c-hid.h>
#include <linux/platform_device.h>
#include <linux/regulator/consumer.h>

struct goodix_i2c_hid_timing_data {
	unsigned int post_gpio_reset_delay_ms;
	unsigned int post_power_delay_ms;
};

static const struct goodix_i2c_hid_timing_data goodix_gt7375p_timing_data = {
	.post_power_delay_ms = 10,
	.post_gpio_reset_delay_ms = 120,
};

struct goodix_i2c_hid_plat_data {
	struct gpio_desc *reset_gpio;
	const struct goodix_i2c_hid_timing_data *timings;

	struct i2c_hid_platform_data ihid_pdata;
};

static int goodix_i2c_hid_power_up_device(struct i2c_hid_platform_data *ihid_pdata)
{
	struct goodix_i2c_hid_plat_data *pdata = ihid_pdata->power_data;
	int ret;

	ret = regulator_bulk_enable(ARRAY_SIZE(ihid_pdata->supplies),
				    ihid_pdata->supplies);
	if (ret)
		return ret;

	if (pdata->timings->post_power_delay_ms)
		msleep(pdata->timings->post_power_delay_ms);

	gpiod_set_value_cansleep(pdata->reset_gpio, 0);
	if (pdata->timings->post_gpio_reset_delay_ms)
		msleep(pdata->timings->post_gpio_reset_delay_ms);

	return 0;
}

static void goodix_i2c_hid_power_down_device(struct i2c_hid_platform_data *ihid_pdata)
{
	struct goodix_i2c_hid_plat_data *pdata = ihid_pdata->power_data;

	gpiod_set_value_cansleep(pdata->reset_gpio, 1);
	regulator_bulk_disable(ARRAY_SIZE(ihid_pdata->supplies),
			       ihid_pdata->supplies);
}

static int goodix_i2c_hid_ts_probe(struct i2c_client *client,
				   const struct i2c_device_id *id)
{
	struct goodix_i2c_hid_plat_data *pdata;

	pdata = devm_kzalloc(&client->dev, sizeof(*pdata), GFP_KERNEL);

	/* Start out with reset asserted */
	pdata->reset_gpio =
		devm_gpiod_get_optional(&client->dev, "reset", GPIOD_OUT_HIGH);
	if (IS_ERR(pdata->reset_gpio))
		return PTR_ERR(pdata->reset_gpio);

	pdata->timings = device_get_match_data(&client->dev);

	pdata->ihid_pdata.hid_descriptor_address = 0x0001;
	pdata->ihid_pdata.power_data = pdata;
	pdata->ihid_pdata.power_up_device = goodix_i2c_hid_power_up_device;
	pdata->ihid_pdata.power_down_device = goodix_i2c_hid_power_down_device;

	client->dev.platform_data = &pdata->ihid_pdata;

	return i2c_hid_probe(client, id);
}

static const struct of_device_id goodix_i2c_hid_of_match[] = {
	{ .compatible = "goodix,gt7375p", .data = &goodix_gt7375p_timing_data },
	{ }
};
MODULE_DEVICE_TABLE(of, goodix_i2c_hid_of_match);

static const struct dev_pm_ops goodix_i2c_hid_pm = {
	SET_SYSTEM_SLEEP_PM_OPS(i2c_hid_suspend, i2c_hid_resume)
};

static struct i2c_driver goodix_i2c_hid_ts_driver = {
	.driver = {
		.name	= "goodix-i2c-hid",
		.pm	= &goodix_i2c_hid_pm,
		.probe_type = PROBE_PREFER_ASYNCHRONOUS,
		.of_match_table = of_match_ptr(goodix_i2c_hid_of_match),
	},
	.probe		= goodix_i2c_hid_ts_probe,
	.remove		= i2c_hid_remove,
	.shutdown	= i2c_hid_shutdown,
};
module_i2c_driver(goodix_i2c_hid_ts_driver);

MODULE_AUTHOR("Douglas Anderson <dianders@chromium.org>");
MODULE_DESCRIPTION("Goodix i2c-hid touchscreen driver");
MODULE_LICENSE("GPL v2");
