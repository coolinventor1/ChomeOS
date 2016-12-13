/*
 * ACPI helpers for regulator framework
 *
 * Copyright (C) 2011 Texas Instruments, Inc
 * Copyright (C) 2016 Google Inc.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <linux/device.h>
#include <linux/export.h>
#include <linux/property.h>
#include <linux/regulator/driver.h>
#include <linux/regulator/machine.h>

/**
 * device_get_regulation_constraints - extract regulation_constraints info
 * @dev: device requesting for regulation_constraints
 * @init_data: regulator_init_data structure containing regulation_constraints
 * @desc: regulator description
 *
 * Populates regulation_constraints structure by extracting data from device
 * tree or ACPI node.
 */
void device_get_regulation_constraints(struct device *dev,
				struct regulator_init_data *init_data,
				const struct regulator_desc *desc)
{
	struct regulation_constraints *constraints = &init_data->constraints;
	int ret;
	u32 pval;

	device_property_read_string(dev, "regulator-name", &constraints->name);

	if (!device_property_read_u32(dev, "regulator-min-microvolt", &pval))
		constraints->min_uV = pval;

	if (!device_property_read_u32(dev, "regulator-max-microvolt", &pval))
		constraints->max_uV = pval;

	/* Voltage change possible? */
	if (constraints->min_uV != constraints->max_uV)
		constraints->valid_ops_mask |= REGULATOR_CHANGE_VOLTAGE;

	/* Do we have a voltage range, if so try to apply it? */
	if (constraints->min_uV && constraints->max_uV)
		constraints->apply_uV = true;

	if (!device_property_read_u32(dev, "regulator-microvolt-offset", &pval))
		constraints->uV_offset = pval;
	if (!device_property_read_u32(dev, "regulator-min-microamp", &pval))
		constraints->min_uA = pval;
	if (!device_property_read_u32(dev, "regulator-max-microamp", &pval))
		constraints->max_uA = pval;

	if (!device_property_read_u32(dev,
				"regulator-input-current-limit-microamp",
				&pval))
		constraints->ilim_uA = pval;

	/* Current change possible? */
	if (constraints->min_uA != constraints->max_uA)
		constraints->valid_ops_mask |= REGULATOR_CHANGE_CURRENT;

	constraints->boot_on = device_property_read_bool(dev,
							"regulator-boot-on");
	constraints->always_on = device_property_read_bool(dev,
							"regulator-always-on");
	if (!constraints->always_on) /* status change should be possible. */
		constraints->valid_ops_mask |= REGULATOR_CHANGE_STATUS;

	constraints->pull_down = device_property_read_bool(dev,
							"regulator-pull-down");

	if (device_property_read_bool(dev, "regulator-allow-bypass"))
		constraints->valid_ops_mask |= REGULATOR_CHANGE_BYPASS;

	if (device_property_read_bool(dev, "regulator-allow-set-load"))
		constraints->valid_ops_mask |= REGULATOR_CHANGE_DRMS;

	ret = device_property_read_u32(dev, "regulator-ramp-delay", &pval);
	if (!ret) {
		if (pval)
			constraints->ramp_delay = pval;
		else
			constraints->ramp_disable = true;
	}

	ret = device_property_read_u32(dev, "regulator-enable-ramp-delay",
				&pval);
	if (!ret)
		constraints->enable_time = pval;

	constraints->soft_start = device_property_read_bool(dev,
					"regulator-soft-start");
	ret = device_property_read_u32(dev, "regulator-active-discharge",
				&pval);
	if (!ret) {
		constraints->active_discharge =
				(pval) ? REGULATOR_ACTIVE_DISCHARGE_ENABLE :
					REGULATOR_ACTIVE_DISCHARGE_DISABLE;
	}

	if (!device_property_read_u32(dev, "regulator-system-load", &pval))
		constraints->system_load = pval;

	constraints->over_current_protection = device_property_read_bool(dev,
					"regulator-over-current-protection");
}
EXPORT_SYMBOL_GPL(device_get_regulation_constraints);
