/*
 * cros_ec_codec - Driver for Chrome OS Embedded Controller codec.
 *
 * Copyright 2018 Google, Inc
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * This driver uses the cros-ec interface to communicate with the Chrome OS
 * EC about audio data.
 */

#include <linux/delay.h>
#include <linux/device.h>
#include <linux/kernel.h>
#include <linux/mfd/cros_ec.h>
#include <linux/mfd/cros_ec_commands.h>
#include <linux/module.h>
#include <linux/platform_device.h>

#include "cros_ec_codec.h"

#define DRV_NAME "cros-ec-codec"

static int cros_ec_codec_probe(struct platform_device *pd)
{
	struct device *dev = &pd->dev;
	struct cros_ec_dev *ec_dev = dev_get_drvdata(pd->dev.parent);
	struct cros_ec_device *ec_device;
	struct codec_data *codec;
	int ret = -EINVAL;

	dev_dbg(dev, "cros_ec_codec_probe\n");
	if (!ec_dev) {
		dev_err(dev, "No EC dev found\n");
		return -EINVAL;
	}

	ec_device = ec_dev->ec_dev;
	if (!ec_device) {
		dev_err(dev, "No EC device found.\n");
		return -EINVAL;
	}

	codec = devm_kzalloc(dev, sizeof(struct codec_data),
				GFP_KERNEL);
	if (!codec)
		return -ENOMEM;

	codec->dev = dev;
	codec->ec_dev = ec_dev;
	codec->ec_device = ec_device;

	platform_set_drvdata(pd, codec);


	return 0;
}

#ifdef CONFIG_PM_SLEEP
static int cros_ec_codec_resume(struct device *dev)
{
	struct codec_data *codec = dev_get_drvdata(dev);
	int i;

	if (!codec)
		return 0;

	codec->suspended = false;

	dev_dbg(dev, "cros_ec_codec_resume\n");
	return 0;
}

static int cros_ec_codec_suspend(struct device *dev)
{
	struct codec_data *codec = dev_get_drvdata(dev);

	codec->suspended = true;

	dev_dbg(dev, "cros_ec_codec_suspend\n");
	return 0;
}
#endif

static SIMPLE_DEV_PM_OPS(cros_ec_codec_pm_ops,
	cros_ec_codec_suspend, cros_ec_codec_resume);

static struct platform_driver cros_ec_codec_driver = {
	.driver = {
		.name = DRV_NAME,
		.owner = THIS_MODULE,
		.pm = &cros_ec_codec_pm_ops,
	},
	.probe = cros_ec_codec_probe,
	.remove = cros_ec_codec_remove,
};

module_platform_driver(cros_ec_codec_driver);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Chrome EC codec driver");
MODULE_ALIAS("platform:" DRV_NAME);
