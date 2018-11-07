// SPDX-License-Identifier: GPL-2.0
/*
 * Legacy (non-Chrome-specific) sysfs attributes for Wilco EC
 *
 * Copyright 2018 Google LLC
 */

#include <linux/ctype.h>
#include <linux/device.h>
#include <linux/platform_data/wilco-ec.h>

#include "legacy.h"

struct ec_info {
	u8 index;
	const char *label;
};

static ssize_t wilco_ec_show_info(struct wilco_ec_device *ec, char *buf,
				  ssize_t count, struct ec_info *info)
{
	char result[EC_INFO_SIZE];
	struct wilco_ec_message msg = {
		.type = WILCO_EC_MSG_LEGACY,
		.command = EC_COMMAND_EC_INFO,
		.request_data = &info->index,
		.request_size = sizeof(info->index),
		.response_data = result,
		.response_size = EC_INFO_SIZE,
	};
	int ret;

	ret = wilco_ec_mailbox(ec, &msg);
	if (ret != EC_INFO_SIZE)
		return scnprintf(buf + count, PAGE_SIZE - count,
				 "%-12s : ERROR %d\n", info->label, ret);

	return scnprintf(buf + count, PAGE_SIZE - count,
			 "%-12s : %s\n", info->label, result);
}

ssize_t wilco_ec_version_show(struct device *dev, struct device_attribute *attr,
			      char *buf)
{
	struct wilco_ec_device *ec = dev_get_drvdata(dev);
	struct ec_info wilco_ec_info[] = {
		{ 0, "Label" },
		{ 1, "SVN Revision" },
		{ 2, "Model Number" },
		{ 3, "Build Date" },
		{ 0xff, NULL },
	};
	struct ec_info *info = wilco_ec_info;
	ssize_t c = 0;

	for (info = wilco_ec_info; info->label; info++)
		c += wilco_ec_show_info(ec, buf, c, info);

	return c;
}

ssize_t wilco_ec_stealth_mode_store(struct device *dev,
				    struct device_attribute *attr,
				    const char *buf, size_t count)
{
	struct wilco_ec_device *ec = dev_get_drvdata(dev);
	u8 param;
	struct wilco_ec_message msg = {
		.type = WILCO_EC_MSG_LEGACY,
		.command = EC_COMMAND_STEALTH_MODE,
		.request_data = &param,
		.request_size = sizeof(param),
	};
	int ret;
	bool enable;

	ret = kstrtobool(buf, &enable);
	if (ret) {
		dev_err(dev, "Unable to parse '%s' to bool", buf);
		return ret;
	}

	/* Invert input parameter, EC expects 0=on and 1=off */
	param = !enable;

	ret = wilco_ec_mailbox(ec, &msg);
	if (ret < 0)
		return ret;

	return count;
}
