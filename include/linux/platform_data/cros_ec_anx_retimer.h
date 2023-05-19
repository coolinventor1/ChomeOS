/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright(c) 2023, Analogix Semiconductor.
 *
 * This driver provides the ability to view and manage analogix anx7452
 * retimer through the Chrome OS EC.
 */

#ifndef _CROS_EC_ANX_RETIMER_H_
#define _CROS_EC_ANX_RETIMER_H_

#define DRV_NAME "cros-ec-anx-update"

#define EC_RETIMER_MAX_NUM	8
#define RETIMER_NAME_MAX	64

struct retimer_private {
	struct cros_ec_dev *ec;
	struct device *dev;
	struct cdev cdev;
	u32 retimer_on_usbc_port; /* USBC port */
	u32 retimer_slave_addr;   /* retimer I2C slave 7bit address */
	u8 retimer_node_name[RETIMER_NAME_MAX];
	bool registered;
	bool used;
};

/* Platform-specific data for the Chrome OS EC EC Retimer controller */
struct cros_ec_retimer_data {
	struct device *dev;
	struct cros_ec_dev *ec;
	dev_t dev_id;
	int major_id;
	u8 user;
	dev_t d;
	u32 retimer_count;
	struct retimer_private rt[EC_RETIMER_MAX_NUM];
};

#endif /* _CROS_EC_ANX_RETIMER_H_ */
