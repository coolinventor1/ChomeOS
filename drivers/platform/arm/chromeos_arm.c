/*
 *  Copyright (C) 2011 The Chromium OS Authors
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

#define pr_fmt(fmt) "chromeos_arm: " fmt

#include <linux/dmi.h>
#include <linux/gpio.h>
#include <linux/i2c/atmel_mxt_ts.h>
#include <linux/i2c.h>
#include <linux/interrupt.h>
#include <linux/module.h>
#include <linux/of_gpio.h>
#include <linux/of.h>
#include <linux/platform_device.h>

#include "../chromeos.h"

#define ATMEL_TP_I2C_ADDR	0x4a
//static struct i2c_board_info __initdata atmel_336s_device = {
//	I2C_BOARD_INFO("atmel_mxt_ts", ATMEL_TP_I2C_ADDR),
//	.platform_data = NULL,
//	.flags		= I2C_CLIENT_WAKE,
//};

static int __devinit chromeos_arm_probe(struct platform_device *pdev)
{
	int gpio, err, active_low;
	enum of_gpio_flags flags;
	struct device_node *np = pdev->dev.of_node;

	if (!np) {
		err = -ENODEV;
		goto err;
	}

	gpio = of_get_named_gpio_flags(np, "write-protect-gpio", 0, &flags);
	if (!gpio_is_valid(gpio)) {
		dev_err(&pdev->dev, "invalid write-protect gpio descriptor\n");
		err = -EINVAL;
		goto err;
	}

	active_low = !!(flags & OF_GPIO_ACTIVE_LOW);

	err = gpio_request_one(gpio, GPIOF_DIR_IN, "firmware-write-protect");
	if (err)
		goto err;
	err = gpio_sysfs_set_active_low(gpio, active_low);
	if (err)
		goto err;
	gpio_export(gpio, 0);
	gpio_export_link(&pdev->dev, "write-protect", gpio);

	dev_info(&pdev->dev, "chromeos system detected\n");

	err = 0;
err:
	of_node_put(np);

	return err;
}

static struct platform_driver chromeos_arm_driver = {
	.probe = chromeos_arm_probe,
	.driver = {
		.name = "chromeos_arm",
	},
};

//static int __init __find_i2c_adap(struct device *dev, void *data)
//{
//	const char *name = data;
//	const char *prefix = "i2c-";
//	struct i2c_adapter *adapter;
//	if (strncmp(dev_name(dev), prefix, strlen(prefix)))
//		return 0;
//	adapter = to_i2c_adapter(dev);
//	return !strncmp(adapter->name, name, strlen(name));
//}

static int __init chromeos_arm_init(void)
{
	struct device_node *fw_dn;
	struct platform_device *pdev;
//    struct device* dev;
//    struct i2c_adapter* adapter;

	fw_dn = of_find_compatible_node(NULL, NULL, "chromeos-firmware");
	if (!fw_dn)
		return -ENODEV;

	pdev = platform_device_register_simple("chromeos_arm", -1, NULL, 0);
	pdev->dev.of_node = fw_dn;

	platform_driver_register(&chromeos_arm_driver);


    //dev = bus_find_device(&i2c_bus_type, NULL, (void *)"i915 gmbus vga", __find_i2c_adap);
    //adapter = to_i2c_adapter(dev);
    //i2c_new_device(adapter, &atmel_336s_device);

	return 0;
}
subsys_initcall(chromeos_arm_init);
