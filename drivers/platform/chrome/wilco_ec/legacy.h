/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Legacy (non-Chrome-specific) sysfs attributes for Wilco EC
 *
 * Copyright 2018 Google LLC
 */

#ifndef WILCO_EC_LEGACY_H
#define WILCO_EC_LEGACY_H

#include <linux/device.h>

/**
 * wilco_ec_version_label_show() - Display Wilco EC version label
 * @dev: The device underlying the struct wilco_ec_device
 * @attr: The attribute being read from
 * @buf: Output buffer to fill with the result
 *
 * Output will a version string be similar to the example below:
 * 95.00.06
 */
ssize_t wilco_ec_version_label_show(struct device *dev,
				    struct device_attribute *attr,
				    char *buf);

/**
 * wilco_ec_version_svn_revision_show() - Display Wilco EC SVN revision
 * @dev: The device underlying the struct wilco_ec_device
 * @attr: The attribute being read from
 * @buf: Output buffer to fill with the result
 *
 * Output will a version string be similar to the example below:
 * 5960a.06
 */
ssize_t wilco_ec_version_svn_revision_show(struct device *dev,
					   struct device_attribute *attr,
					   char *buf);

/**
 * wilco_ec_version_model_number_show() - Display Wilco EC model number
 * @dev: The device underlying the struct wilco_ec_device
 * @attr: The attribute being read from
 * @buf: Output buffer to fill with the result
 *
 * Output will a version string be similar to the example below:
 * 08;8
 */
ssize_t wilco_ec_version_model_number_show(struct device *dev,
					   struct device_attribute *attr,
					   char *buf);

/**
 * wilco_ec_version_build_date_show() - Display Wilco EC firmware build date
 * @dev: The device underlying the struct wilco_ec_device
 * @attr: The attribute being read from
 * @buf: Output buffer to fill with the result
 *
 * Output will a MM/DD/YY string.
 */
ssize_t wilco_ec_version_build_date_show(struct device *dev,
					 struct device_attribute *attr,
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
