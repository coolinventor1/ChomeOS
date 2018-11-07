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

#define EC_COMMAND_EC_INFO		0x38
#define EC_INFO_SIZE			9
#define EC_COMMAND_STEALTH_MODE		0xfc

#define VERSION_INDEX_LABEL		0
#define VERSION_INDEX_SVN_REVISION	1
#define VERSION_INDEX_MODEL_NUMBER	2
#define VERSION_INDEX_BUILD_DATE	3

static ssize_t get_info(struct device *dev, char *buf, u8 index)
{
	struct wilco_ec_device *ec = dev_get_drvdata(dev);
	char result[EC_INFO_SIZE];
	struct wilco_ec_message msg = {
		.type = WILCO_EC_MSG_LEGACY,
		.command = EC_COMMAND_EC_INFO,
		.request_data = &index,
		.request_size = sizeof(index),
		.response_data = result,
		.response_size = EC_INFO_SIZE,
	};
	int ret;

	ret = wilco_ec_mailbox(ec, &msg);
	if (ret < 0)
		return ret;
	if (ret != EC_INFO_SIZE)
		return -EBADMSG;

	return scnprintf(buf, PAGE_SIZE, "%s\n", result);
}

ssize_t wilco_ec_version_label_show(struct device *dev,
				    struct device_attribute *attr,
				    char *buf)
{
	return get_info(dev, buf, VERSION_INDEX_LABEL);
}

ssize_t wilco_ec_version_svn_revision_show(struct device *dev,
					   struct device_attribute *attr,
					   char *buf)
{
	return get_info(dev, buf, VERSION_INDEX_SVN_REVISION);
}

ssize_t wilco_ec_version_model_number_show(struct device *dev,
					   struct device_attribute *attr,
					   char *buf)
{
	return get_info(dev, buf, VERSION_INDEX_MODEL_NUMBER);
}

ssize_t wilco_ec_version_build_date_show(struct device *dev,
					 struct device_attribute *attr,
					 char *buf)
{
	return get_info(dev, buf, VERSION_INDEX_BUILD_DATE);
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
