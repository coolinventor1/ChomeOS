/*
 * Copyright(c) 2012, Analogix Semiconductor. All rights reserved.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 and
 * only version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 */

struct anx7808_data {
	int pd_gpio;
	int reset_gpio;
	int intp_gpio;
	int cable_det_gpio;
	struct regulator *vdd_mydp;
};

static struct anx7808_data *anx7808;

#include <linux/i2c.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/of_gpio.h>
#include <linux/regulator/consumer.h>
#include <linux/slab.h>
#include "drmP.h"

static void anx7808_free_gpios(void)
{
	if (gpio_is_valid(anx7808->cable_det_gpio))
		gpio_free(anx7808->cable_det_gpio);
	if (gpio_is_valid(anx7808->intp_gpio))
		gpio_free(anx7808->intp_gpio);
	if (gpio_is_valid(anx7808->reset_gpio))
		gpio_free(anx7808->reset_gpio);
	if (gpio_is_valid(anx7808->pd_gpio))
		gpio_free(anx7808->pd_gpio);
}

static int anx7808_init_gpio(void)
{
	int ret = 0;

	DRM_DEBUG("Initializing gpios in anx7808.\n");

	ret = gpio_request(anx7808->pd_gpio, "anx7808_pd_gpio");
	if (ret) {
		DRM_ERROR("Failed to request pd_gpio.\n");
		goto err;
	}
	gpio_direction_output(anx7808->pd_gpio, 1);

	ret = gpio_request(anx7808->reset_gpio, "anx7808_reset_gpio");
	if (ret) {
		DRM_ERROR("Failed to request reset_gpio.\n");
		goto err;
	}
	gpio_direction_output(anx7808->reset_gpio, 0);

	ret = gpio_request(anx7808->intp_gpio, "anx7808_intp_gpio");
	if (ret) {
		DRM_ERROR("Failed to request intp_gpio.\n");
		goto err;
	}
	gpio_direction_input(anx7808->intp_gpio);

	ret = gpio_request(anx7808->cable_det_gpio, "anx7808_cable_det_gpio");
	if (ret) {
		DRM_ERROR("Failed to request cable_det_gpio.\n");
		goto err;
	}
	gpio_direction_input(anx7808->cable_det_gpio);

	return 0;

err:
	anx7808_free_gpios();
	return ret;
}

static int anx7808_probe(struct i2c_client *client,
			const struct i2c_device_id *id)
{
	int ret = 0;
	struct device_node *node = client->dev.of_node;

	anx7808 = kzalloc(sizeof(struct anx7808_data), GFP_KERNEL);
	if (!anx7808) {
		DRM_ERROR("Failed to allocate platform_data.\n");
		return -ENOMEM;
	}

	anx7808->vdd_mydp = regulator_get(&client->dev, "vdd_mydp");
	if (IS_ERR(anx7808->vdd_mydp)) {
		DRM_ERROR("Failed to find regulator vdd_mydp.\n");
		ret = -EINVAL;
		goto err0;
	}

	anx7808->pd_gpio = of_get_named_gpio(node, "pd-gpio", 0);
	if (!gpio_is_valid(anx7808->pd_gpio)) {
		DRM_ERROR("Failed to locate pd-gpio.\n");
		ret = -EINVAL;
		goto err1;
	}

	anx7808->reset_gpio = of_get_named_gpio(node, "reset-gpio", 0);
	if (!gpio_is_valid(anx7808->reset_gpio)) {
		DRM_ERROR("Failed to locate reset-gpio.\n");
		ret = -EINVAL;
		goto err1;
	}

	anx7808->intp_gpio = of_get_named_gpio(node, "intp-gpio", 0);
	if (!gpio_is_valid(anx7808->intp_gpio)) {
		DRM_ERROR("Failed to locate intp-gpio.\n");
		ret = -EINVAL;
		goto err1;
	}

	anx7808->cable_det_gpio = of_get_named_gpio(node, "cable-det-gpio", 0);
	if (!gpio_is_valid(anx7808->cable_det_gpio)) {
		DRM_ERROR("Failed to locate cable-det-gpio.\n");
		ret = -EINVAL;
		goto err1;
	}

	ret = anx7808_init_gpio();
	if (ret)
		return ret;

	DRM_INFO("ANX7808 initialization successful.\n");

	return 0;

err1:
	regulator_put(anx7808->vdd_mydp);
err0:
	kfree(anx7808);
	return ret;
}

static int anx7808_remove(struct i2c_client *client)
{
	anx7808_free_gpios();
	regulator_put(anx7808->vdd_mydp);
	kfree(anx7808);
	return 0;
}

static const struct i2c_device_id anx7808_id[] = {
	{ "anx7808", 0 },
	{ }
};

MODULE_DEVICE_TABLE(i2c, anx7808_id);

static struct i2c_driver anx7808_driver = {
	.driver = {
		.name = "anx7808",
		.owner = THIS_MODULE,
	},
	.probe = anx7808_probe,
	.remove = anx7808_remove,
	.id_table = anx7808_id,
};

static int __init anx7808_init(void)
{
	int ret = 0;

	ret = i2c_add_driver(&anx7808_driver);
	if (ret < 0)
		DRM_ERROR("Failed to register anx7808 i2c driver.\n");
	return ret;
}

static void __exit anx7808_exit(void)
{
	i2c_del_driver(&anx7808_driver);
}

module_init(anx7808_init);
module_exit(anx7808_exit);

MODULE_DESCRIPTION("Slimport transmitter ANX7808 driver");
MODULE_AUTHOR("FeiWang <fwang@analogixsemi.com>");
MODULE_LICENSE("GPL");
MODULE_VERSION("V0.1");
