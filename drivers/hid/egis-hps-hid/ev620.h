// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * I2C driver for EgisVision EV620.
 *
 * Copyright 2024 EgisVision Inc.
 * Author: Eddie Lee <eddie.lee@egisvision.com>
 */

#ifndef __EV620_I2C_H__
#define __EV620_I2C_H__

struct ev620_hid_data {
	struct i2c_client *client;
};

#endif /* __EV610_I2C_H__ */
