// SPDX-License-Identifier: GPL-2.0
/*
 * wilco_ec_sysfs - Sysfs attributes for Wilco Embedded Controller
 *
 * Copyright 2018 Google LLC
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include <linux/sysfs.h>
#include "wilco_ec.h"
#include "wilco_ec_legacy.h"
#include "wilco_ec_properties.h"
#include "wilco_ec_adv_power.h"

/* Make top-level attributes, which will live inside GOOG000C:00/ */

static DEVICE_ATTR_RO(wilco_ec_version);
static DEVICE_ATTR_WO(wilco_ec_stealth_mode);
#ifdef CONFIG_WILCO_EC_SYSFS_RAW
static DEVICE_ATTR_RW(wilco_ec_raw);
#endif

static struct attribute *wilco_ec_toplevel_attrs[] = {
	&dev_attr_wilco_ec_version.attr,
	&dev_attr_wilco_ec_stealth_mode.attr,
#ifdef CONFIG_WILCO_EC_SYSFS_RAW
	&dev_attr_wilco_ec_raw.attr,
#endif
	NULL
};

static struct bin_attribute telem_attr = {
	.attr = {
		.name = "telemetry",
		.mode = 0644,
	},
	.private = 0, /* Levels below device dir this attr is stored */
	.size = EC_MAILBOX_DATA_SIZE_EXTENDED,
	.read = wilco_ec_telem_read,
	.write = wilco_ec_telem_write,
};

static struct bin_attribute *telem_attrs[] = {
	&telem_attr,
	NULL
};

static const struct attribute_group wilco_ec_toplevel_group = {
	.attrs = wilco_ec_toplevel_attrs,
	.bin_attrs = telem_attrs,
};

static const struct attribute_group *wilco_ec_toplevel_groups[] = {
	&wilco_ec_toplevel_group,
	NULL,
};

/* Make property attributes, which will live inside GOOG000C:00/properties/  */

BOOLEAN_PROPERTY_RW_ATTRIBUTE(OP_SET, 1, bool_prop_attr_global_mic_mute_led,
			      global_mic_mute_led, PID_GLOBAL_MIC_MUTE_LED);
BOOLEAN_PROPERTY_RW_ATTRIBUTE(OP_SET, 1, bool_prop_attr_fn_lock, fn_lock,
			      PID_FN_LOCK);
BOOLEAN_PROPERTY_RW_ATTRIBUTE(OP_SET, 1, bool_prop_attr_nic, nic, PID_NIC);
BOOLEAN_PROPERTY_RW_ATTRIBUTE(OP_SET, 1, bool_prop_attr_ext_usb_port_en,
			      ext_usb_port_en, PID_EXT_USB_PORT_EN);
BOOLEAN_PROPERTY_WO_ATTRIBUTE(OP_SYNC, 1, bool_prop_attr_wireless_sw_wlan,
			      wireless_sw_wlan, PID_WIRELESS_SW_WLAN);
BOOLEAN_PROPERTY_RW_ATTRIBUTE(OP_SET, 1,
			      bool_prop_attr_auto_boot_on_trinity_dock_attach,
			      auto_boot_on_trinity_dock_attach,
			      PID_AUTO_BOOT_ON_TRINITY_DOCK_ATTACH);
BOOLEAN_PROPERTY_RW_ATTRIBUTE(OP_SET, 1, bool_prop_attr_ich_azalia_en,
			      ich_azalia_en, PID_ICH_AZALIA_EN);
BOOLEAN_PROPERTY_RW_ATTRIBUTE(OP_SET, 1, bool_prop_attr_sign_of_life_kbbl,
			      sign_of_life_kbbl, PID_SIGN_OF_LIFE_KBBL);

struct attribute *wilco_ec_property_attrs[] = {
	&bool_prop_attr_global_mic_mute_led.kobj_attr.attr,
	&bool_prop_attr_fn_lock.kobj_attr.attr,
	&bool_prop_attr_nic.kobj_attr.attr,
	&bool_prop_attr_ext_usb_port_en.kobj_attr.attr,
	&bool_prop_attr_wireless_sw_wlan.kobj_attr.attr,
	&bool_prop_attr_auto_boot_on_trinity_dock_attach.kobj_attr.attr,
	&bool_prop_attr_ich_azalia_en.kobj_attr.attr,
	&bool_prop_attr_sign_of_life_kbbl.kobj_attr.attr,
	NULL
};

ATTRIBUTE_GROUPS(wilco_ec_property);
struct kobject *prop_dir_kobj;

/* Make peakshift attrs, which live inside GOOG000C:00/properties/peakshift */

BOOLEAN_PROPERTY_RW_ATTRIBUTE(OP_SET, 2, prop_attr_peakshift, enable,
			      PID_PEAKSHIFT);
struct property_attribute prop_attr_peakshift_battery_threshold = {
	.kobj_attr = __ATTR(battery_threshold, 0644,
			    peakshift_battery_threshold_show,
			    peakshift_battery_threshold_store),
	.levels_deep = 2,
};
PEAKSHIFT_ATTRIBUTE(2, prop_attr_peakshift_sunday, sunday,
		    PID_PEAKSHIFT_SUNDAY_HOURS);
PEAKSHIFT_ATTRIBUTE(2, prop_attr_peakshift_monday, monday,
		    PID_PEAKSHIFT_MONDAY_HOURS);
PEAKSHIFT_ATTRIBUTE(2, prop_attr_peakshift_tuesday, tuesday,
		    PID_PEAKSHIFT_TUESDAY_HOURS);
PEAKSHIFT_ATTRIBUTE(2, prop_attr_peakshift_wednesday, wednesday,
		    PID_PEAKSHIFT_WEDNESDAY_HOURS);
PEAKSHIFT_ATTRIBUTE(2, prop_attr_peakshift_thursday, thursday,
		    PID_PEAKSHIFT_THURSDAY_HOURS);
PEAKSHIFT_ATTRIBUTE(2, prop_attr_peakshift_friday, friday,
		    PID_PEAKSHIFT_FRIDAY_HOURS);
PEAKSHIFT_ATTRIBUTE(2, prop_attr_peakshift_saturday, saturday,
		    PID_PEAKSHIFT_SATURDAY_HOURS);

struct attribute *wilco_ec_peakshift_attrs[] = {
	&prop_attr_peakshift.kobj_attr.attr,
	&prop_attr_peakshift_battery_threshold.kobj_attr.attr,
	&prop_attr_peakshift_sunday.kobj_attr.attr,
	&prop_attr_peakshift_monday.kobj_attr.attr,
	&prop_attr_peakshift_tuesday.kobj_attr.attr,
	&prop_attr_peakshift_wednesday.kobj_attr.attr,
	&prop_attr_peakshift_thursday.kobj_attr.attr,
	&prop_attr_peakshift_friday.kobj_attr.attr,
	&prop_attr_peakshift_saturday.kobj_attr.attr,
	NULL
};
ATTRIBUTE_GROUPS(wilco_ec_peakshift);
struct kobject *peakshift_dir_kobj;

/**
 * Make peakshift attrs, which live inside
 * GOOG000C:00/properties/advanced_battery_charging
 */

BOOLEAN_PROPERTY_RW_ATTRIBUTE(OP_SET, 2, prop_attr_abc, enable, PID_ABC_MODE);
ABC_ATTRIBUTE(2, prop_attr_abc_sunday, sunday, PID_ABC_SUNDAY_HOURS);
ABC_ATTRIBUTE(2, prop_attr_abc_monday, monday, PID_ABC_MONDAY_HOURS);
ABC_ATTRIBUTE(2, prop_attr_abc_tuesday, tuesday, PID_ABC_TUESDAY_HOURS);
ABC_ATTRIBUTE(2, prop_attr_abc_wednesday, wednesday, PID_ABC_WEDNESDAY_HOURS);
ABC_ATTRIBUTE(2, prop_attr_abc_thursday, thursday, PID_ABC_THURSDAY_HOURS);
ABC_ATTRIBUTE(2, prop_attr_abc_friday, friday, PID_ABC_FRIDAY_HOURS);
ABC_ATTRIBUTE(2, prop_attr_abc_saturday, saturday, PID_ABC_SATURDAY_HOURS);

struct attribute *wilco_ec_adv_batt_charging_attrs[] = {
	&prop_attr_abc.kobj_attr.attr,
	&prop_attr_abc_sunday.kobj_attr.attr,
	&prop_attr_abc_monday.kobj_attr.attr,
	&prop_attr_abc_tuesday.kobj_attr.attr,
	&prop_attr_abc_wednesday.kobj_attr.attr,
	&prop_attr_abc_thursday.kobj_attr.attr,
	&prop_attr_abc_friday.kobj_attr.attr,
	&prop_attr_abc_saturday.kobj_attr.attr,
	NULL
};
ATTRIBUTE_GROUPS(wilco_ec_adv_batt_charging);
struct kobject *adv_batt_charging_dir_kobj;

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

	// add the top-level attributes
	ret = sysfs_create_groups(&dev->kobj, wilco_ec_toplevel_groups);
	if (ret)
		goto rm_toplevel_attrs;

	// add the directory for properties
	prop_dir_kobj = kobject_create_and_add("properties", &dev->kobj);
	if (!prop_dir_kobj)
		goto rm_properties_dir;

	// add the property attributes into the properties directory
	ret = sysfs_create_groups(prop_dir_kobj, wilco_ec_property_groups);
	if (ret)
		goto rm_properties_attrs;

	// add the directory for adv batt charging into the properties directory
	adv_batt_charging_dir_kobj = kobject_create_and_add(
					"advanced_battery_charging",
					prop_dir_kobj);
	if (!adv_batt_charging_dir_kobj)
		goto rm_abc_dir;

	// add the adv batt charging attributes into the abc directory
	ret = sysfs_create_groups(adv_batt_charging_dir_kobj,
				  wilco_ec_adv_batt_charging_groups);
	if (ret)
		goto rm_abc_attrs;

	// add the directory for peakshift into the properties directory
	peakshift_dir_kobj = kobject_create_and_add("peakshift", prop_dir_kobj);
	if (!peakshift_dir_kobj)
		goto rm_peakshift_dir;

	// add the peakshift attributes into the peakshift directory
	ret = sysfs_create_groups(peakshift_dir_kobj,
				  wilco_ec_peakshift_groups);
	if (ret)
		goto rm_peakshift_attrs;

	return 0;

/* Go upwards through the directory structure, cleaning up */
rm_peakshift_attrs:
	sysfs_remove_groups(peakshift_dir_kobj, wilco_ec_peakshift_groups);
rm_peakshift_dir:
	kobject_put(peakshift_dir_kobj);
rm_abc_attrs:
	sysfs_remove_groups(adv_batt_charging_dir_kobj,
			    wilco_ec_adv_batt_charging_groups);
rm_abc_dir:
	kobject_put(adv_batt_charging_dir_kobj);
rm_properties_attrs:
	sysfs_remove_groups(prop_dir_kobj, wilco_ec_property_groups);
rm_properties_dir:
	kobject_put(prop_dir_kobj);
rm_toplevel_attrs:
	sysfs_remove_groups(&dev->kobj, wilco_ec_toplevel_groups);
	dev_err(dev, "failed to create sysfs filesystem!");
	return -ENOMEM;
}

void wilco_ec_sysfs_remove(struct wilco_ec_device *ec)
{
	struct device *dev = ec->dev;

	/* go upwards through the directory structure */
	sysfs_remove_groups(peakshift_dir_kobj, wilco_ec_peakshift_groups);
	kobject_put(peakshift_dir_kobj);
	sysfs_remove_groups(adv_batt_charging_dir_kobj,
			    wilco_ec_adv_batt_charging_groups);
	kobject_put(adv_batt_charging_dir_kobj);
	sysfs_remove_groups(prop_dir_kobj, wilco_ec_property_groups);
	kobject_put(prop_dir_kobj);
	sysfs_remove_groups(&dev->kobj, wilco_ec_toplevel_groups);
}
