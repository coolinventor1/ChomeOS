/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Legacy (non-Chrome-specific) sysfs attributes for Wilco EC
 *
 * Copyright 2018 Google LLC
 */

#ifndef WILCO_EC_LEGACY_H
#define WILCO_EC_LEGACY_H

#include <linux/device.h>

#define EC_COMMAND_EC_INFO		0x38
#define EC_INFO_SIZE			9
#define EC_COMMAND_STEALTH_MODE		0xfc

/**
 * wilco_ec_version_show() - Display Wilco Embedded Controller version info
 *
 * Output will be similar to the example below:
 * Label        : 95.00.06
 * SVN Revision : 5960a.06
 * Model Number : 08;8
 * Build Date   : 11/29/18
 *
 * Although this contains multiple pieces of data in a single sysfs attribute
 * (inconsistent with normal sysfs conventions), this format was chosen to be
 * consistent with the version attribute in ../cros_ec_sysfs.c
 */
ssize_t wilco_ec_version_show(struct device *dev, struct device_attribute *attr,
			      char *buf);

/**
 * wilco_ec_stealth_mode_store() - Turn stealth_mode on or off on EC
 * @dev: Device representing the EC
 * @attr: The attribute in question
 * @buf: Input buffer, should be parseable by kstrtobool(). Anything parsed to
 *	 True means enable stealth mode (turn off screen, etc)
 * @count: Number of bytes in input buffer
 *
 * Return: Number of bytes consumed from input, negative error code on failure
 */
ssize_t wilco_ec_stealth_mode_store(struct device *dev,
				    struct device_attribute *attr,
				    const char *buf, size_t count);

#endif /* WILCO_EC_LEGACY_H */
