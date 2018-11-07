// SPDX-License-Identifier: GPL-2.0
/*
 * Sysfs attributes for Wilco Embedded Controller
 *
 * Copyright 2018 Google LLC
 *
 * The sysfs attributes appear under /sys/bus/platform/devices/GOOG000C\:00/
 * To actually learn what each attribute does, read the corresponding _show() or
 * _store() function source.
 */

#include <linux/ctype.h>
#include <linux/platform_data/wilco-ec.h>
#include <linux/platform_device.h>
#include <linux/sysfs.h>

#include "legacy.h"

#define WILCO_EC_ATTR_RO(_name)						\
__ATTR(_name, 0444, wilco_ec_##_name##_show, NULL)

#define WILCO_EC_ATTR_WO(_name)						\
__ATTR(_name, 0200, NULL, wilco_ec_##_name##_store)

/* Make top-level attributes, which will live inside GOOG000C:00/ */
static struct device_attribute stealth_attr = WILCO_EC_ATTR_WO(stealth_mode);
static struct device_attribute version_label_attr =
					WILCO_EC_ATTR_RO(version_label);
static struct device_attribute version_svn_revision_attr =
					WILCO_EC_ATTR_RO(version_svn_revision);
static struct device_attribute version_model_number_attr =
					WILCO_EC_ATTR_RO(version_model_number);
static struct device_attribute version_build_date_attr =
					WILCO_EC_ATTR_RO(version_build_date);
static struct attribute *wilco_ec_toplevel_attrs[] = {
	&version_label_attr.attr,
	&version_svn_revision_attr.attr,
	&version_model_number_attr.attr,
	&version_build_date_attr.attr,
	&stealth_attr.attr,
	NULL
};
static const struct attribute_group wilco_ec_toplevel_group = {
	.attrs = wilco_ec_toplevel_attrs,
};
static const struct attribute_group *wilco_ec_toplevel_groups[] = {
	&wilco_ec_toplevel_group,
	NULL,
};

/**
 * wilco_ec_sysfs_init() - Initialize the sysfs directories and attributes
 * @dev: The device representing the EC
 *
 * Creates the sysfs directory structure and populates it with all attributes.
 * If there is a problem it will clean up the entire filesystem.
 *
 * Return 0 on success, -ENOMEM on failure creating directories or attibutes.
 */
int wilco_ec_sysfs_init(struct wilco_ec_device *ec)
{
	struct device *dev = ec->dev;
	int ret;

	/* add the top-level attributes */
	ret = sysfs_create_groups(&dev->kobj, wilco_ec_toplevel_groups);
	if (ret)
		return -ENOMEM;

	return 0;
}

void wilco_ec_sysfs_remove(struct wilco_ec_device *ec)
{
	struct device *dev = ec->dev;

	/* go upwards through the directory structure */
	sysfs_remove_groups(&dev->kobj, wilco_ec_toplevel_groups);
}
