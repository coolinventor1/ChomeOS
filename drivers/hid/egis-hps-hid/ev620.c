// SPDX-License-Identifier: GPL-2.0+
/*
 * I2C driver for EgisVision EV620.
 *
 * Copyright (c) 2024 EgisVision Inc.
 * Author: Eddie Lee <eddie.lee@egisvision.com>
 */

#include <linux/device.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/delay.h>
#include <linux/init.h>

#include <linux/interrupt.h>
#include <linux/gpio.h>

#include <linux/i2c.h>

#include <linux/firmware.h>

#include <linux/hid.h>
#include <linux/string.h>
#include "ev620.h"

#define DRIVER_AUTHOR	"Eddie Lee <eddie.lee@egisvision.com>"
#define DRIVER_DESC	"EV620 I2C HPD-ALS Test"

#ifdef CONFIG_ACPI
static const struct acpi_device_id ev620_acpi_match[] = {
        { "EV620", 0 },
        { }
};
MODULE_DEVICE_TABLE(acpi, ev620_acpi_match);
#endif

#ifdef CONFIG_OF
static const struct of_device_id ev620_of_match[] = {
        { .compatible = "egisVision,ev620" },
	{ .compatible = "hid-over-i2c" },
	{},
};
MODULE_DEVICE_TABLE(of, ev620_of_match);
#endif

static const struct i2c_device_id ev620_idtable[] = {
      { "ev620", 0 },
      { },
};
MODULE_DEVICE_TABLE(i2c, ev620_idtable);

static const struct i2c_board_info ev620_i2c_board_info = {
        I2C_BOARD_INFO("ev620", 0x48)
};

#define FW "flashless_128k_EV706_v1.5.1.0100_ACR2.4.bin"

static int ev620_probe(struct i2c_client *client,
                       const struct i2c_device_id *id)
{
        int ret = 0;
	const struct firmware *firmware;
	struct ev620_hid_data *hid_data;

	hid_data = devm_kzalloc(&client->dev, sizeof(*hid_data), GFP_KERNEL);

	printk("%s Client: %s, Addr: 0x%X\n", __func__, client->name, client->addr);
	printk("%s init_irq: %d, irq: %d\n", __func__, client->init_irq, client->irq);

	ret = request_firmware(&firmware, FW, &client->dev);
	printk(KERN_NOTICE "request firmware ret: %d, size: %u\n",ret, firmware->size);

	release_firmware(firmware);

	hid_data->client = client;
	i2c_set_clientdata(client, hid_data);

	return ret;
}

static int ev620_remove(struct i2c_client *client)
{
	struct ev620_hid_data *hid_data = i2c_get_clientdata(client);

	devm_kfree(&client->dev, hid_data);

	return 0;
}

static struct i2c_driver ev620_driver = {
        .driver = {
		.name = "ev620",
		.owner = THIS_MODULE,
		.acpi_match_table = ACPI_PTR(ev620_acpi_match),
                .of_match_table = of_match_ptr(ev620_of_match),
        },

        .probe = ev620_probe,
	.remove = ev620_remove,
        .id_table = ev620_idtable,
};

module_i2c_driver(ev620_driver);

/****************************************************************************/
/* Module licensing/description block.                                      */
/****************************************************************************/
MODULE_LICENSE("GPL");
MODULE_AUTHOR(DRIVER_AUTHOR);
MODULE_DESCRIPTION(DRIVER_DESC);
