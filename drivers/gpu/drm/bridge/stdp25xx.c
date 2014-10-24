/*
 * Copyright (C) 2014 Google, Inc.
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

#include <linux/gpio/consumer.h>
#include <linux/i2c.h>
#include <linux/module.h>
#include <linux/regulator/consumer.h>

#include <drm/drmP.h>

struct stdp25xx {
	struct regulator *avdd12;
	struct regulator *avdd33;
	struct gpio_desc *reset_gpio;
};

static int stdp25xx_reg_read(struct i2c_client *client, u8 reg)
{
	int ret;
	struct i2c_adapter *adap = client->adapter;
	unsigned char wr_buf[] = { 0xC2, 0x00, 0x00, 0x46, 0x01, 0x1, 0x1 };
	unsigned char rd_buf[2];
	struct i2c_msg msgs[] = {
		{
			.addr	= 0x37,
			.flags	= 0,
			.buf	= wr_buf,
			.len	= sizeof(wr_buf),
		}, {
			.addr	= 0x37,
			.flags	= I2C_M_RD,
			.buf	= rd_buf,
			.len	= sizeof(rd_buf),
		}
	};

	ret = i2c_transfer(adap, msgs, ARRAY_SIZE(msgs));
	DRM_ERROR("i2c transfer ret=%d\n", ret);

	return ret;
}

static int stdp25xx_test(struct i2c_client *client)
{
	struct stdp25xx *stdp = i2c_get_clientdata(client);
	int ret;

	ret = regulator_enable(stdp->avdd12);
	DRM_ERROR("Enable vdd12, ret=%d\n", ret);

	ret = regulator_enable(stdp->avdd33);
	DRM_ERROR("Enable vdd33, ret=%d\n", ret);

	usleep_range(2000, 4000);

	DRM_ERROR("reset gpio is %d\n", gpiod_get_raw_value(stdp->reset_gpio));
	gpiod_set_value(stdp->reset_gpio, 0);
	DRM_ERROR("reset gpio is %d\n", gpiod_get_raw_value(stdp->reset_gpio));

	ret = stdp25xx_reg_read(client, 0x1);
	DRM_ERROR("stdp read byte, ret=%d\n", ret);

	return 0;
}

static int stdp25xx_probe(struct i2c_client *client,
		const struct i2c_device_id *id)
{
	struct device *dev = &client->dev;
	struct stdp25xx *stdp;
	int ret;

	stdp = devm_kzalloc(dev, sizeof(*stdp), GFP_KERNEL);
	if (!stdp) {
		DRM_ERROR("Failed to allocate stdp25xx data\n");
		return -ENOMEM;
	}

	stdp->avdd12 = devm_regulator_get(dev, "avdd12-supply");
	if (IS_ERR(stdp->avdd12)) {
		ret = PTR_ERR(stdp->avdd12);
		DRM_ERROR("Failed to get regulator avdd12, ret=%d\n", ret);
		return ret;
	}
	stdp->avdd33 = devm_regulator_get(dev, "avdd33-supply");
	if (IS_ERR(stdp->avdd33)) {
		ret = PTR_ERR(stdp->avdd33);
		DRM_ERROR("Failed to get regulator avdd33, ret=%d\n", ret);
		return ret;
	}

	stdp->reset_gpio = gpiod_get_index(dev, "reset", 0);
	if (IS_ERR(stdp->reset_gpio)) {
		DRM_ERROR("reset gpio failed: %d\n", PTR_ERR(stdp->reset_gpio));
		return PTR_ERR(stdp->reset_gpio);
	}

	ret = gpiod_direction_output(stdp->reset_gpio, 1);
	if (ret) {
		DRM_ERROR("could not set reset gpio as output: %d\n", ret);
		goto err;
	}

	i2c_set_clientdata(client, stdp);

	return stdp25xx_test(client);;

err:
	gpiod_put(stdp->reset_gpio);

	return ret;
}

static int stdp25xx_remove(struct i2c_client *client)
{
	struct stdp25xx *stdp = i2c_get_clientdata(client);

	gpiod_put(stdp->reset_gpio);
	return 0;
}

static const struct of_device_id stdp25xx_dt_ids[] = {
	{ .compatible = "megachips,stdp25xx", },
	{ }
};
MODULE_DEVICE_TABLE(of, stdp25xx_dt_ids);

static const struct i2c_device_id stdp25xx_ids[] = {
	{"stdp25xx", 0},
	{ }
};
MODULE_DEVICE_TABLE(i2c, stdp25xx_ids);

static struct i2c_driver stdp25xx_driver = {
	.driver = {
		.name = "stdp25xx",
		.of_match_table = of_match_ptr(stdp25xx_dt_ids),
	},
	.probe = stdp25xx_probe,
	.remove = stdp25xx_remove,
	.id_table = stdp25xx_ids,
};
module_i2c_driver(stdp25xx_driver);

MODULE_DESCRIPTION("MegaChips STDP25XX HDMI/DP Bridge driver");
MODULE_AUTHOR("Sean Paul <seanpaul@chromium.org>");
MODULE_LICENSE("GPL and additional rights");
