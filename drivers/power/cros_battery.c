/*
 * Copyright (c) 2018 Google, Inc
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * Power supply driver for ChromeOS EC based battery, whose data is fetched
 * using EC_CMD_BATTERY_GET_STATIC/DYNAMIC host commands.
 */

#include <linux/fs.h>
#include <linux/ktime.h>
#include <linux/module.h>
#include <linux/mfd/cros_ec.h>
#include <linux/mfd/cros_ec_commands.h>
#include <linux/platform_device.h>
#include <linux/power_supply.h>
#include <linux/slab.h>

#include <linux/mfd/cros_ec.h>
#include <linux/mfd/cros_ec_commands.h>

#define CROS_BATTERY_CACHE_UPDATE_DELAY msecs_to_jiffies(500)

#define BATTERY_DIR_NAME		"CROS_BATTERY%d"
#define BATTERY_DIR_NAME_LENGTH		sizeof(BATTERY_DIR_NAME)
#define DRV_NAME "cros-battery"

#define EC_MAX_BATTERIES 4

struct battery_data {
	int index;
	char name[BATTERY_DIR_NAME_LENGTH];
	struct power_supply *psy;
	struct power_supply_desc bat_desc;
	struct ec_response_battery_static_info static_info;
	struct ec_response_battery_dynamic_info dynamic_info;
	struct system_data *system;
	unsigned long last_update;
};

struct system_data {
	struct device *dev;
	struct cros_ec_dev *ec_dev;
	struct cros_ec_device *ec_device;
	int num_registered_bat;
	struct battery_data *batteries[EC_MAX_BATTERIES];
};

static enum power_supply_property cros_battery_props[] = {
	/* Static information */
	POWER_SUPPLY_PROP_CHARGE_FULL_DESIGN,
	POWER_SUPPLY_PROP_VOLTAGE_MIN_DESIGN,
	POWER_SUPPLY_PROP_MANUFACTURER,
	POWER_SUPPLY_PROP_MODEL_NAME,
	POWER_SUPPLY_PROP_SERIAL_NUMBER,
	POWER_SUPPLY_PROP_TECHNOLOGY,
	POWER_SUPPLY_PROP_CYCLE_COUNT,
	/* Dynamic information  */
	POWER_SUPPLY_PROP_VOLTAGE_NOW,
	POWER_SUPPLY_PROP_CURRENT_NOW,
	POWER_SUPPLY_PROP_CHARGE_NOW,
	POWER_SUPPLY_PROP_CHARGE_FULL,
	POWER_SUPPLY_PROP_PRESENT,
	POWER_SUPPLY_PROP_STATUS,
	/*
	 * There are 2 more fields for desired voltage and current, but they do
	 * not really map into anything in POWER_SUPPLY_PROP_*, and we do not
	 * really care about them.
	 */
};

static int ec_command(struct system_data *system, int version, int command,
		      uint8_t *outdata, int outsize, uint8_t *indata,
		      int insize)
{
	struct cros_ec_device *ec_device = system->ec_device;
	struct cros_ec_dev *ec_dev = system->ec_dev;
	struct cros_ec_command *msg;
	int ret;

	msg = kzalloc(sizeof(*msg) + max(insize, outsize), GFP_KERNEL);
	if (!msg)
		return -ENOMEM;

	msg->version = version;
	msg->command = ec_dev->cmd_offset + command;
	msg->outsize = outsize;
	msg->insize = insize;

	if (outsize)
		memcpy(msg->data, outdata, outsize);

	ret = cros_ec_cmd_xfer_status(ec_device, msg);
	if (ret > 0 && insize)
		memcpy(indata, msg->data, insize);

	kfree(msg);
	return ret;
}

/* TODO: These 2 functions are mostly copies from ACPI battery... */
static int ec_battery_technology(struct battery_data *battery)
{
	if (!strcasecmp("NiCd", battery->static_info.type))
		return POWER_SUPPLY_TECHNOLOGY_NiCd;
	if (!strcasecmp("NiMH", battery->static_info.type))
		return POWER_SUPPLY_TECHNOLOGY_NiMH;
	if (!strcasecmp("LION", battery->static_info.type))
		return POWER_SUPPLY_TECHNOLOGY_LION;
	if (!strncasecmp("LI-ION", battery->static_info.type, 6))
		return POWER_SUPPLY_TECHNOLOGY_LION;
	if (!strcasecmp("LiP", battery->static_info.type))
		return POWER_SUPPLY_TECHNOLOGY_LIPO;
	return POWER_SUPPLY_TECHNOLOGY_UNKNOWN;
}

static int ec_battery_is_charged(struct battery_data *battery)
{
	/* charging, discharging or critical low */
	if ((battery->dynamic_info.flags &
			(EC_BATT_FLAG_DISCHARGING |
			EC_BATT_FLAG_CHARGING |
			EC_BATT_FLAG_LEVEL_CRITICAL)) != 0)
		return 0;

	/* battery not reporting charge */
	if (battery->dynamic_info.remaining_capacity == 0)
		return 0;

	/* good batteries update full_charge as the batteries degrade */
	if (battery->dynamic_info.full_capacity ==
			battery->dynamic_info.remaining_capacity)
		return 1;

	/* fallback to using design values for broken batteries */
	if (battery->static_info.design_capacity ==
			battery->dynamic_info.remaining_capacity)
		return 1;

	/* we don't do any sort of metric based on percentages */
	return 0;
}

static int get_ec_battery_static_info(struct battery_data *battery)
{
	struct system_data *system = battery->system;
	struct device *dev = system->dev;
	struct ec_params_battery_static_info req;
	struct ec_response_battery_static_info resp;
	int ret;

	req.index = battery->index;
	ret = ec_command(system, 0, EC_CMD_BATTERY_GET_STATIC,
			 (uint8_t *)&req, sizeof(req),
			 (uint8_t *)&resp, sizeof(resp));
	if (ret < 0) {
		dev_err(dev, "Unable to query battery info (err:0x%x)\n", ret);
		return -EINVAL;
	}

	memcpy(&battery->static_info, &resp, sizeof(battery->static_info));

	return 0;
}

static int get_ec_battery_dynamic_info(struct battery_data *battery, bool init)
{
	struct system_data *system = battery->system;
	struct device *dev = system->dev;
	struct ec_params_battery_dynamic_info req;
	struct ec_response_battery_dynamic_info resp;
	int ret;

	req.index = battery->index;
	ret = ec_command(system, 0, EC_CMD_BATTERY_GET_DYNAMIC,
			 (uint8_t *)&req, sizeof(req),
			 (uint8_t *)&resp, sizeof(resp));
	if (ret < 0) {
		if (!init)
			dev_err(dev,
				"Unable to query battery info (err:0x%x)\n",
				ret);
		return -EINVAL;
	}

	memcpy(&battery->dynamic_info, &resp, sizeof(battery->dynamic_info));

	return 0;
}

static int get_ec_battery_info(struct battery_data *battery, bool init)
{
	int ret;
	int old_flags = battery->dynamic_info.flags;

	if (!init &&
	    time_is_after_jiffies(battery->last_update +
				  CROS_BATTERY_CACHE_UPDATE_DELAY))
		return 0;

	ret = get_ec_battery_dynamic_info(battery, init);
	if (ret < 0)
		return ret;

	/* If flags changed, fetch static information. */
	if (init || old_flags != battery->dynamic_info.flags) {
		ret = get_ec_battery_static_info(battery);
		if (ret < 0)
			return ret;
	}

	battery->last_update = jiffies;

	return ret;
}

static int cros_battery_get_prop(struct power_supply *psy,
				 enum power_supply_property psp,
				 union power_supply_propval *val)
{
	struct battery_data *battery = power_supply_get_drvdata(psy);
	struct system_data *system = battery->system;
	struct device *dev = system->dev;
	int ret;

	ret = get_ec_battery_info(battery, false);
	if (ret < 0) {
		dev_err(dev, "Failed to get battery info (err:0x%x)\n",
			ret);
			return -EINVAL;
	}

	if (battery->dynamic_info.flags & EC_BATT_FLAG_INVALID_DATA)
		return -ENODEV;

	switch (psp) {
	case POWER_SUPPLY_PROP_CHARGE_FULL_DESIGN:
		val->intval = battery->static_info.design_capacity;
		break;
	case POWER_SUPPLY_PROP_VOLTAGE_MIN_DESIGN:
		val->intval = battery->static_info.design_voltage;
		break;
	case POWER_SUPPLY_PROP_MANUFACTURER:
		val->strval = battery->static_info.manufacturer;
		break;
	case POWER_SUPPLY_PROP_MODEL_NAME:
		val->strval = battery->static_info.model;
		break;
	case POWER_SUPPLY_PROP_SERIAL_NUMBER:
		val->strval = battery->static_info.serial;
		break;
	case POWER_SUPPLY_PROP_TECHNOLOGY:
		val->intval = ec_battery_technology(battery);
		break;
	case POWER_SUPPLY_PROP_CYCLE_COUNT:
		val->intval = battery->static_info.cycle_count;
		break;
	case POWER_SUPPLY_PROP_VOLTAGE_NOW:
		val->intval = battery->dynamic_info.actual_voltage;
		break;
	case POWER_SUPPLY_PROP_CURRENT_NOW:
		val->intval = battery->dynamic_info.actual_current;
		break;
	case POWER_SUPPLY_PROP_CHARGE_NOW:
		val->intval = battery->dynamic_info.remaining_capacity;
		break;
	case POWER_SUPPLY_PROP_CHARGE_FULL:
		val->intval = battery->dynamic_info.full_capacity;
		break;
	case POWER_SUPPLY_PROP_PRESENT:
		val->intval = battery->dynamic_info.flags &
						EC_BATT_FLAG_BATT_PRESENT;
		break;
	case POWER_SUPPLY_PROP_STATUS:
		if (battery->dynamic_info.flags & EC_BATT_FLAG_DISCHARGING)
			val->intval = POWER_SUPPLY_STATUS_DISCHARGING;
		else if (battery->dynamic_info.flags & EC_BATT_FLAG_CHARGING)
			val->intval = POWER_SUPPLY_STATUS_CHARGING;
		else if (ec_battery_is_charged(battery))
			val->intval = POWER_SUPPLY_STATUS_FULL;
		else
			val->intval = POWER_SUPPLY_STATUS_UNKNOWN;
		break;
	default:
		return -EINVAL;
	}

	return 0;
}

static int cros_battery_system_probe(struct platform_device *pd)
{
	struct device *dev = &pd->dev;
	struct cros_ec_dev *ec_dev = dev_get_drvdata(pd->dev.parent);
	struct cros_ec_device *ec_device;
	struct system_data *system;
	struct battery_data *battery;
	struct power_supply_desc *psy_desc;
	struct power_supply *psy;
	int i;
	int ret = -EINVAL;

	dev_dbg(dev, "cros_battery_probe\n");
	if (!ec_dev) {
		dev_err(dev, "No EC dev found\n");
		return -EINVAL;
	}

	ec_device = ec_dev->ec_dev;
	if (!ec_device) {
		dev_err(dev, "No EC device found.\n");
		return -EINVAL;
	}

	system = devm_kzalloc(dev, sizeof(struct system_data),
				    GFP_KERNEL);
	if (!system)
		return -ENOMEM;

	system->dev = dev;
	system->ec_dev = ec_dev;
	system->ec_device = ec_device;

	platform_set_drvdata(pd, system);

	for (i = 0; i < EC_MAX_BATTERIES; i++) {
		struct power_supply_config psy_cfg = {};

		battery = devm_kzalloc(dev, sizeof(struct battery_data),
				GFP_KERNEL);
		if (!battery) {
			ret = -ENOMEM;
			goto fail;
		}

		battery->system = system;
		battery->index = i;
		sprintf(battery->name, BATTERY_DIR_NAME, i);

		/*
		 * Do not add the device if we can't fetch battery information
		 * (the battery may not be present, but EC will not return an
		 * error).
		 */
		if (get_ec_battery_info(battery, true) != 0) {
			devm_kfree(dev, battery);

			/*
			 * Battery index 0 may not be present, but the rest of
			 * the indexes must be contiguous.
			 */
			if (i == 0)
				continue;

			break;
		}

		psy_desc = &battery->bat_desc;
		psy_desc->name = battery->name;
		psy_desc->type = POWER_SUPPLY_TYPE_BATTERY;
		psy_desc->get_property = cros_battery_get_prop;
		psy_desc->properties = cros_battery_props;
		psy_desc->num_properties = ARRAY_SIZE(cros_battery_props);

		psy_cfg.drv_data = battery;

		psy = power_supply_register_no_ws(dev, psy_desc, &psy_cfg);
		if (IS_ERR(psy)) {
			dev_err(dev, "Failed to register power supply\n");
			continue;
		}
		battery->psy = psy;

		system->batteries[system->num_registered_bat++] = battery;
	}

	if (!system->num_registered_bat) {
		ret = -ENODEV;
		dev_err(dev, "No batteries registered\n");
		goto fail_nowarn;
	}

	return 0;

fail:
	WARN(1, "%s: Failing probe (err:0x%x)\n", dev_name(dev), ret);

fail_nowarn:
	if (system) {
		for (i = 0; i < system->num_registered_bat; i++) {
			battery = system->batteries[i];
			power_supply_unregister(battery->psy);
			devm_kfree(dev, battery);
		}
		platform_set_drvdata(pd, NULL);
		devm_kfree(dev, system);
	}

	dev_info(dev, "Failing probe (err:0x%x)\n", ret);
	return ret;
}

static int cros_battery_system_remove(struct platform_device *pd)
{
	struct system_data *system = platform_get_drvdata(pd);
	struct device *dev = system->dev;
	struct battery_data *battery;
	int i;

	if (system) {
		for (i = 0; i < system->num_registered_bat; i++) {
			battery = system->batteries[i];
			power_supply_unregister(battery->psy);
			devm_kfree(dev, battery);
		}
		platform_set_drvdata(pd, NULL);
		devm_kfree(dev, system);
	}
	return 0;
}

#ifdef CONFIG_PM_SLEEP
static int cros_battery_system_resume(struct device *dev)
{
	struct system_data *system = dev_get_drvdata(dev);
	int i;

	if (!system)
		return 0;

	dev_dbg(dev, "cros_battery_system_resume: updating power supplies\n");
	for (i = 0; i < system->num_registered_bat; i++) {
		power_supply_changed(system->batteries[i]->psy);
		system->batteries[i]->last_update =
				jiffies - CROS_BATTERY_CACHE_UPDATE_DELAY;
	}

	return 0;
}

static int cros_battery_system_suspend(struct device *dev)
{
	return 0;
}
#endif

static SIMPLE_DEV_PM_OPS(cros_battery_system_pm_ops,
	cros_battery_system_suspend, cros_battery_system_resume);

static struct platform_driver cros_battery_system_driver = {
	.driver = {
		.name = DRV_NAME,
		.owner = THIS_MODULE,
		.pm = &cros_battery_system_pm_ops,
	},
	.probe = cros_battery_system_probe,
	.remove = cros_battery_system_remove,
};

module_platform_driver(cros_battery_system_driver);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Chrome OS battery");
MODULE_ALIAS("platform:" DRV_NAME);
