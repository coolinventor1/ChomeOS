/* SPDX-License-Identifier: GPL-2.0+ */

#ifndef I2C_HID_CORE_H
#define I2C_HID_CORE_H

#include <linux/i2c.h>

int i2c_hid_probe(struct i2c_client *client,
		  const struct i2c_device_id *dev_id);
int i2c_hid_remove(struct i2c_client *client);

void i2c_hid_shutdown(struct i2c_client *client);

#ifdef CONFIG_PM_SLEEP
int i2c_hid_suspend(struct device *dev);
int i2c_hid_resume(struct device *dev);
#endif

#endif
