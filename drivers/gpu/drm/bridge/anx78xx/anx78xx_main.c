/*
 * Copyright(c) 2015, Analogix Semiconductor. All rights reserved.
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
#include <drm/drm_dp_helper.h>

#include <linux/async.h>
#include <linux/delay.h>
#include <linux/err.h>
#include <linux/interrupt.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/of_gpio.h>
#include <linux/of_platform.h>
#include <linux/types.h>

#include "anx78xx.h"

static int anx78xx_init_gpio(struct anx78xx *anx78xx)
{
	struct device *dev = &anx78xx->client->dev;
	struct anx78xx_platform_data *pdata = anx78xx->pdata;

	/* gpio for chip power down */
	pdata->gpiod_pd = devm_gpiod_get(dev, "pd", GPIOD_OUT_HIGH);
	if (IS_ERR(pdata->gpiod_pd)) {
		dev_err(dev, "unable to claim pd gpio\n");
		return PTR_ERR(pdata->gpiod_pd);
	}

	/* gpio for chip reset */
	pdata->gpiod_reset = devm_gpiod_get(dev, "reset", GPIOD_OUT_LOW);
	if (IS_ERR(pdata->gpiod_reset)) {
		dev_err(dev, "unable to claim reset gpio\n");
		return PTR_ERR(pdata->gpiod_reset);
	}

	/* gpio for V10 power control */
	pdata->gpiod_v10 = devm_gpiod_get_optional(dev, "v10", GPIOD_OUT_LOW);
	if (IS_ERR(pdata->gpiod_v10)) {
		dev_err(dev, "unable to claim v10 gpio\n");
		return PTR_ERR(pdata->gpiod_v10);
	}

	return 0;
}

static inline struct anx78xx *bridge_to_anx78xx(struct drm_bridge *bridge)
{
	return container_of(bridge, struct anx78xx, bridge);
}

static int anx78xx_bridge_attach(struct drm_bridge *bridge)
{
	return 0;
}

static bool anx78xx_bridge_mode_fixup(struct drm_bridge *bridge,
				      const struct drm_display_mode *mode,
				      struct drm_display_mode *adjusted_mode)
{
	return true;
}

static void anx78xx_bridge_disable(struct drm_bridge *bridge) {}
static void anx78xx_bridge_post_disable(struct drm_bridge *bridge) {}
static void anx78xx_bridge_mode_set(struct drm_bridge *bridge,
				    struct drm_display_mode *mode,
				    struct drm_display_mode *adjusted_mode) {}
static void anx78xx_bridge_pre_enable(struct drm_bridge *bridge) {}
static void anx78xx_bridge_enable(struct drm_bridge *bridge) {}

static const struct drm_bridge_funcs anx78xx_bridge_funcs = {
	.attach		= anx78xx_bridge_attach,
	.mode_fixup	= anx78xx_bridge_mode_fixup,
	.disable	= anx78xx_bridge_disable,
	.post_disable	= anx78xx_bridge_post_disable,
	.mode_set	= anx78xx_bridge_mode_set,
	.pre_enable	= anx78xx_bridge_pre_enable,
	.enable		= anx78xx_bridge_enable,
};

static int anx78xx_i2c_probe(struct i2c_client *client,
			     const struct i2c_device_id *id)
{
	struct anx78xx *anx78xx;
	int ret;

	if (!i2c_check_functionality(client->adapter,
				     I2C_FUNC_SMBUS_I2C_BLOCK)) {
		dev_err(&client->dev, "i2c bus does not support the device\n");
		return -ENODEV;
	}

	anx78xx = devm_kzalloc(&client->dev, sizeof(*anx78xx), GFP_KERNEL);
	if (!anx78xx)
		return -ENOMEM;

	anx78xx->pdata = devm_kzalloc(&client->dev,
				      sizeof(struct anx78xx_platform_data),
				      GFP_KERNEL);
	if (!anx78xx->pdata)
		return -ENOMEM;

#ifdef CONFIG_OF
	anx78xx->bridge.of_node = client->dev.of_node;
#endif
	anx78xx->bridge.funcs = &anx78xx_bridge_funcs;
	ret = drm_bridge_add(&anx78xx->bridge);
	if (ret < 0) {
		dev_err(&client->dev, "add drm bridge failed\n");
		return ret;
	}

	anx78xx->client = client;

	i2c_set_clientdata(client, anx78xx);

	ret = anx78xx_init_gpio(anx78xx);
	if (ret) {
		dev_err(&client->dev, "failed to initialize gpios\n");
		goto fail_remove_bridge;
	}

	return 0;

fail_remove_bridge:
	drm_bridge_remove(&anx78xx->bridge);
	return ret;
}

static int anx78xx_i2c_remove(struct i2c_client *client)
{
	struct anx78xx *anx78xx = i2c_get_clientdata(client);

	drm_bridge_remove(&anx78xx->bridge);

	return 0;
}

static const struct i2c_device_id anx78xx_id[] = {
	{"anx7814", 0},
	{ /* sentinel */ }
};

MODULE_DEVICE_TABLE(i2c, anx78xx_id);

#ifdef CONFIG_OF
static const struct of_device_id anx78xx_match_table[] = {
	{.compatible = "analogix,anx7814",},
	{ /* sentinel */ },
};
MODULE_DEVICE_TABLE(of, anx78xx_match_table);
#endif

static struct i2c_driver anx78xx_driver = {
	.driver = {
		   .name = "anx7814",
		   .of_match_table = of_match_ptr(anx78xx_match_table),
		  },
	.probe = anx78xx_i2c_probe,
	.remove = anx78xx_i2c_remove,
	.id_table = anx78xx_id,
};

module_i2c_driver(anx78xx_driver);

MODULE_DESCRIPTION("Slimport transmitter ANX78XX driver");
MODULE_AUTHOR("Junhua Xia <jxia@analogixsemi.com>");
MODULE_LICENSE("GPL v2");
MODULE_VERSION("1.1");
