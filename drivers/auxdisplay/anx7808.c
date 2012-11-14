/*
 * Analogix ANX7808 HDMI/myDP bridge driver
 *
 * Copyright (C) 2012 Google, Inc.
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include <linux/module.h>
#include <linux/delay.h>
#include <linux/err.h>
#include <linux/gpio.h>
#include <linux/i2c.h>
#include <linux/of.h>
#include <linux/of_gpio.h>
#include <linux/pm.h>
#include <linux/regulator/consumer.h>

struct anx7808_platform_data {
	struct i2c_client *client;
	struct regulator *dvdd;
	int gpio_pd;
	int gpio_rst_n;
	int free_plat_data;
};

static int anx7808_init_platform_data_from_dt(struct device *dev)
{
	struct anx7808_platform_data *pd;

	dev->platform_data = devm_kzalloc(dev,
				sizeof(struct anx7808_platform_data),
				GFP_KERNEL);
	if (!dev->platform_data) {
		dev_err(dev, "Can't allocate platform data\n");
		return -ENOMEM;
	}
	pd = dev->platform_data;

	/* Fill platform data with device tree data */
	pd->gpio_pd = of_get_named_gpio(dev->of_node, "pd-gpio", 0);
	pd->gpio_rst_n = of_get_named_gpio(dev->of_node, "reset-gpio", 0);

	return 0;

}

static int anx7808_set(struct anx7808_platform_data *pd, u8 page, u8 reg, u8 val)
{
	int ret;
	struct i2c_client *client = pd->client;
	struct i2c_adapter *adap = client->adapter;
	struct i2c_msg msg;
	u8 data[] = {reg, val};

	msg.addr = client->addr + page;
	msg.flags = 0;
	msg.len = sizeof(data);
	msg.buf = data;

	ret = i2c_transfer(adap, &msg, 1);
	if (ret != 1)
		pr_warn("ANX7808 I2C write (0x%02x,0x%02x,0x%02x) failed: %d\n",
			client->addr + page, reg, val, ret);
	return !(ret == 1);
}

static int anx7808_send_config(struct anx7808_platform_data *pd)
{
	int err = 0;

	/* wait 20ms after power ON */
	usleep_range(20000, 30000);

	err |= anx7808_set(pd, 0x01, 0x05, 0x30); /* ... */
	err |= anx7808_set(pd, 0x00, 0x01, 0x03); /* ... */
	err |= anx7808_set(pd, 0x00, 0xce, 0x50); /* ... */
	err |= anx7808_set(pd, 0x00, 0x92, 0x02); /* ... */
	err |= anx7808_set(pd, 0x00, 0xb0, 0x92); /* ... */
	err |= anx7808_set(pd, 0x00, 0xb8, 0x30); /* ... */
	err |= anx7808_set(pd, 0x00, 0xe9, 0x08); /* ... */
	err |= anx7808_set(pd, 0x01, 0xdd, 0x06); /* ... */
	err |= anx7808_set(pd, 0x01, 0xdf, 0xb4); /* ... */
	err |= anx7808_set(pd, 0x01, 0x0a, 0x40); /* ... */
	err |= anx7808_set(pd, 0x05, 0x30, 0x16); /* ... */
	err |= anx7808_set(pd, 0x05, 0x36, 0x1b); /* ... */
	err |= anx7808_set(pd, 0x05, 0x39, 0x22); /* ... */
	err |= anx7808_set(pd, 0x05, 0x3b, 0x23); /* ... */
	err |= anx7808_set(pd, 0x05, 0x46, 0x09); /* ... */
	err |= anx7808_set(pd, 0x05, 0x49, 0x16); /* ... */
	err |= anx7808_set(pd, 0x05, 0x4b, 0x1f); /* ... */
	err |= anx7808_set(pd, 0x05, 0x31, 0x26); /* ... */
	err |= anx7808_set(pd, 0x05, 0x37, 0x28); /* ... */
	err |= anx7808_set(pd, 0x05, 0x3a, 0x2f); /* ... */
	err |= anx7808_set(pd, 0x05, 0x47, 0x10); /* ... */
	err |= anx7808_set(pd, 0x05, 0x4a, 0x1f); /* ... */
	err |= anx7808_set(pd, 0x05, 0x34, 0x36); /* ... */
	err |= anx7808_set(pd, 0x05, 0x38, 0x3c); /* ... */
	err |= anx7808_set(pd, 0x05, 0x48, 0x10); /* ... */
	err |= anx7808_set(pd, 0x05, 0x35, 0x3f); /* ... */
	err |= anx7808_set(pd, 0x07, 0x18, 0x01); /* ... */
	err |= anx7808_set(pd, 0x07, 0x19, 0x00); /* ... */
	err |= anx7808_set(pd, 0x07, 0x1a, 0x00); /* ... */
	err |= anx7808_set(pd, 0x07, 0x1b, 0x02); /* ... */
	err |= anx7808_set(pd, 0x07, 0x56, 0x50); /* ... */
	err |= anx7808_set(pd, 0x07, 0xe3, 0xe9); /* ... */
	err |= anx7808_set(pd, 0x00, 0xa0, 0x0a); /* ... */
	err |= anx7808_set(pd, 0x00, 0xa3, 0x09); /* ... */
	err |= anx7808_set(pd, 0x00, 0x83, 0x08); /* ... */
	err |= anx7808_set(pd, 0x00, 0xa7, 0x10); /* ... */
	err |= anx7808_set(pd, 0x00, 0xa8, 0x01); /* ... */
	err |= anx7808_set(pd, 0x01, 0x09, 0x10); /* ... */
	err |= anx7808_set(pd, 0x01, 0x11, 0x00); /* ... */
	err |= anx7808_set(pd, 0x01, 0x12, 0x0d); /* ... */
	err |= anx7808_set(pd, 0x01, 0x13, 0x02); /* ... */
	err |= anx7808_set(pd, 0x01, 0x14, 0xe0); /* ... */
	err |= anx7808_set(pd, 0x01, 0x15, 0x01); /* ... */
	err |= anx7808_set(pd, 0x01, 0x16, 0x09); /* ... */
	err |= anx7808_set(pd, 0x01, 0x17, 0x06); /* ... */
	err |= anx7808_set(pd, 0x01, 0x18, 0x1e); /* ... */
	err |= anx7808_set(pd, 0x01, 0x19, 0x5a); /* ... */
	err |= anx7808_set(pd, 0x01, 0x1a, 0x03); /* ... */
	err |= anx7808_set(pd, 0x01, 0x1b, 0xd0); /* ... */
	err |= anx7808_set(pd, 0x01, 0x1c, 0x02); /* ... */
	err |= anx7808_set(pd, 0x01, 0x1d, 0x10); /* ... */
	err |= anx7808_set(pd, 0x01, 0x1e, 0x00); /* ... */
	err |= anx7808_set(pd, 0x01, 0x1f, 0x3e); /* ... */
	err |= anx7808_set(pd, 0x01, 0x20, 0x00); /* ... */
	err |= anx7808_set(pd, 0x01, 0x21, 0x3c); /* ... */
	err |= anx7808_set(pd, 0x01, 0x22, 0x00); /* ... */
	err |= anx7808_set(pd, 0x01, 0x0b, 0x00 /*0x08*/); /* ... */
	err |= anx7808_set(pd, 0x01, 0x08, 0x8f); /* ... */

	return err ? -EIO : 0;
}

static int anx7808_power_up(struct anx7808_platform_data *pd)
{

	if (pd->dvdd)
		regulator_enable(pd->dvdd);

	if (pd->gpio_pd > 0)
		gpio_set_value(pd->gpio_pd, 0);

	if (pd->gpio_rst_n > 0) {
		gpio_set_value(pd->gpio_rst_n, 0);
		udelay(10);
		gpio_set_value(pd->gpio_rst_n, 1);
	}

	return anx7808_send_config(pd);
}

static int anx7808_power_down(struct anx7808_platform_data *pd)
{
	if (pd->gpio_rst_n > 0)
		gpio_set_value(pd->gpio_rst_n, 1);

	if (pd->gpio_pd > 0)
		gpio_set_value(pd->gpio_pd, 1);

	if (pd->dvdd)
		regulator_disable(pd->dvdd);

	return 0;
}

int anx7808_suspend(struct device *dev)
{
	return anx7808_power_down(dev->platform_data);
}

int anx7808_resume(struct device *dev)
{
	return anx7808_power_up(dev->platform_data);
}

int anx7808_probe(struct i2c_client *client, const struct i2c_device_id *device)
{
	struct device *dev = &client->dev;
	struct anx7808_platform_data *pd;
	int ret;

	ret = anx7808_init_platform_data_from_dt(dev);
	if (ret)
		return ret;

	pd = dev->platform_data;
	pd->client = client;

	pd->dvdd = regulator_get(dev, "dvdd_mydp");
	if (IS_ERR(pd->dvdd)) {
		printk(KERN_WARNING"no 1.0v regulator found for ANX7808\n");
		pd->dvdd = NULL;
	}

	if (pd->gpio_pd > 0) {
		ret = gpio_request_one(pd->gpio_pd, GPIOF_OUT_INIT_HIGH,
					"anx7808 pd");
		if (ret)
			goto err_pd;
	}
	if (pd->gpio_rst_n > 0) {
		/*
		 * Request the reset pin low to avoid the bridge being
		 * initialized prematurely
		 */
		ret = gpio_request_one(pd->gpio_rst_n, GPIOF_OUT_INIT_LOW,
					"anx7808 rst_n");
		if (ret)
			goto err_pd;
	}

	ret = anx7808_power_up(pd);
	if (ret)
		goto err_pd;

	return 0;

err_pd:
	devm_kfree(dev, pd);
	return ret;
}

int anx7808_remove(struct i2c_client *client)
{
	struct anx7808_platform_data *pd = client->dev.platform_data;
	if (pd) {
		if (pd->dvdd)
			regulator_put(pd->dvdd);
		devm_kfree(&client->dev, pd);
	}
	return 0;
}

static const struct i2c_device_id anx7808_ids[] = {
	{ "anx7808", 0 },
	{},
};
MODULE_DEVICE_TABLE(i2c, anx7808_ids);

static SIMPLE_DEV_PM_OPS(anx7808_pm_ops, anx7808_suspend, anx7808_resume);

static struct i2c_driver anx7808_driver = {
	.id_table	= anx7808_ids,
	.probe          = anx7808_probe,
	.remove         = anx7808_remove,
	.driver		= {
		.name	= "anx7808",
		.owner	= THIS_MODULE,
		.pm	= &anx7808_pm_ops,
	},
};
module_i2c_driver(anx7808_driver);
