// SPDX-License-Identifier: GPL-2.0
/*
 * rfkill interface for Embedded Controller on Wilco Chromebook
 *
 * Copyright (C) 2019 Google LLC
 *
 * This rfkill driver is created as a standalone module using regular driver
 * module _probe() and _remove() functions. These are not called directly by the
 * wilco_ec/core.c driver; instead, this core driver creates a
 * struct platform_device with .name="wilco-ec-rfkill", and then registers this.
 * The kernel is then responsible for pairing up this driver with that
 * registered device.
 */
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/platform_data/wilco-ec.h>
#include <linux/rfkill.h>

#define DRV_NAME "wilco-ec-rfkill"

#define EC_COMMAND_RFKILL 0x2b

static int rfkill_set_block(void *data, bool blocked)
{
	struct wilco_ec_device *ec = data;
	u8 *args = blocked ? (u8[4]) {0, 0, 2, 1} : (u8[4]) {0, 0, 2, 0};
	struct wilco_ec_message msg = {
		.type = WILCO_EC_MSG_LEGACY,
		.command = EC_COMMAND_RFKILL,
		.request_data = args,
		.request_size = 4,
	};

	int ret = wilco_ec_mailbox(ec, &msg);

	if (ret < 0)
		return ret;
	return 0;
}

static const struct rfkill_ops rfkill_ops = {
	.set_block = rfkill_set_block,
};

static int wilco_ec_rfkill_probe(struct platform_device *pdev)
{
	struct wilco_ec_device *ec = dev_get_drvdata((pdev->dev).parent);
	struct rfkill *rfk;
	int ret;

	rfk = rfkill_alloc(pdev->name, &pdev->dev, RFKILL_TYPE_WLAN,
			   &rfkill_ops, ec);
	if (!rfk)
		return -ENOMEM;

	ret = rfkill_register(rfk);
	if (ret) {
		rfkill_destroy(rfk);
		return ret;
	}

	platform_set_drvdata(pdev, rfk);
	return 0;
}

static int wilco_ec_rfkill_remove(struct platform_device *pdev)
{
	struct rfkill *rfk = platform_get_drvdata(pdev);

	rfkill_unregister(rfk);
	rfkill_destroy(rfk);
	return 0;
}

static struct platform_driver wilco_ec_rfkill_driver = {
	.driver = {
		.name = DRV_NAME,
	},
	.probe		= wilco_ec_rfkill_probe,
	.remove		= wilco_ec_rfkill_remove,
};

module_platform_driver(wilco_ec_rfkill_driver);

MODULE_ALIAS("platform:" DRV_NAME);
MODULE_AUTHOR("Nick Crews <ncrews@google.com>");
MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("Wilco embedded controller rfkill driver");
