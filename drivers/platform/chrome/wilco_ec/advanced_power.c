// SPDX-License-Identifier: GPL-2.0
/*
 * Peak Shift and Advanced Battery Charging Power Policies
 *
 * Copyright 2018 Google LLC
 *
 * Peak Shift is power saving policy that minimizes AC usage during the
 * peak usage times during the day. For each weekday a start and end time
 * to run in Peak Shift mode can be set. During these times the system will
 * run from the battery even if the AC is attached as long as the battery
 * stays above the threshold specified. After the end time specified the
 * system will run from AC if attached but will not charge the battery. The
 * system will again function normally using AC and recharging the battery
 * after the specified Charge Start time.
 *
 * Advanced Charging Mode allows the user to maximize the battery health.
 * In Advanced Charging Mode the system will use standard charging
 * algorithm and other techniques during non-work hours to maximize battery
 * health. During work hours, an express charge is used. This express
 * charge allows the battery to be charged faster; therefore, the battery
 * is at full charge sooner. For each day the time in which the system will
 * be most heavily used is specified by the start time and the duration.

 */
#include <linux/platform_device.h>
#include <linux/power_supply.h>
#include <linux/module.h>
#include <linux/platform_data/wilco-ec.h>

#define DRV_NAME "wilco_adv_power"

static enum power_supply_property wilco_adv_power_props[] = {
	POWER_SUPPLY_PROP_PEAK_SHIFT_ENABLE,
	POWER_SUPPLY_PROP_PEAK_SHIFT_BATT_THRESHOLD,
	POWER_SUPPLY_PROP_PEAK_SHIFT_SCHED_SUNDAY,
	POWER_SUPPLY_PROP_PEAK_SHIFT_SCHED_MONDAY,
	POWER_SUPPLY_PROP_PEAK_SHIFT_SCHED_TUESDAY,
	POWER_SUPPLY_PROP_PEAK_SHIFT_SCHED_WEDNESDAY,
	POWER_SUPPLY_PROP_PEAK_SHIFT_SCHED_THURSDAY,
	POWER_SUPPLY_PROP_PEAK_SHIFT_SCHED_FRIDAY,
	POWER_SUPPLY_PROP_PEAK_SHIFT_SCHED_SATURDAY,

	POWER_SUPPLY_PROP_ADV_BATT_CHARGING_ENABLE,
	POWER_SUPPLY_PROP_ADV_BATT_CHARGING_SCHED_SUNDAY,
	POWER_SUPPLY_PROP_ADV_BATT_CHARGING_SCHED_MONDAY,
	POWER_SUPPLY_PROP_ADV_BATT_CHARGING_SCHED_TUESDAY,
	POWER_SUPPLY_PROP_ADV_BATT_CHARGING_SCHED_WEDNESDAY,
	POWER_SUPPLY_PROP_ADV_BATT_CHARGING_SCHED_THURSDAY,
	POWER_SUPPLY_PROP_ADV_BATT_CHARGING_SCHED_FRIDAY,
	POWER_SUPPLY_PROP_ADV_BATT_CHARGING_SCHED_SATURDAY,
};

struct wilco_adv_power_data {
	struct wilco_ec_device *ec;
	struct power_supply *psy;
};

static int wilco_adv_power_get_property(struct power_supply *psy,
					 enum power_supply_property psp,
					 union power_supply_propval *val)
{
	// struct wilco_adv_power_data *data = power_supply_get_drvdata(psy);
	// This is a stub, really will use mailbox() on data->ec...
	int ret = 0;

	switch (psp) {
	case POWER_SUPPLY_PROP_PEAK_SHIFT_ENABLE:
		val->intval = 1;
		break;
	case POWER_SUPPLY_PROP_PEAK_SHIFT_BATT_THRESHOLD:
		val->intval = 42;
		break;
	case POWER_SUPPLY_PROP_PEAK_SHIFT_SCHED_SUNDAY ...
	     POWER_SUPPLY_PROP_PEAK_SHIFT_SCHED_SATURDAY:
		val->psval.start_hours = 23;
		val->psval.start_minutes = 0;
		val->psval.end_hours = 75;
		val->psval.end_minutes = 1;
		val->psval.charge_start_hours = 0;
		val->psval.charge_start_minutes = 59;
		break;
	case POWER_SUPPLY_PROP_ADV_BATT_CHARGING_ENABLE:
		val->intval = 0;
		break;
	case POWER_SUPPLY_PROP_ADV_BATT_CHARGING_SCHED_SUNDAY ...
	     POWER_SUPPLY_PROP_ADV_BATT_CHARGING_SCHED_SATURDAY:
		val->abcval.start_hours = 67;
		val->abcval.start_minutes = 13;
		val->abcval.duration_hours = 0;
		val->abcval.duration_minutes = 88;
		break;
	default:
		ret = -EINVAL;
		break;
	}

	return ret;
}

static int wilco_adv_power_set_property(struct power_supply *psy,
					enum power_supply_property psp,
					const union power_supply_propval *val)
{
	// struct wilco_adv_power_data *data = power_supply_get_drvdata(psy);
	// This is a stub, really will use mailbox() on data->ec...

	switch (psp) {
	case POWER_SUPPLY_PROP_PEAK_SHIFT_ENABLE:
		dev_err(&psy->dev, "peak_shift_enable=%d", val->intval);
		break;
	case POWER_SUPPLY_PROP_PEAK_SHIFT_BATT_THRESHOLD:
		dev_err(&psy->dev, "peak_shift_batt_thresh=%d", val->intval);
		break;
	case POWER_SUPPLY_PROP_PEAK_SHIFT_SCHED_SUNDAY ...
	     POWER_SUPPLY_PROP_PEAK_SHIFT_SCHED_SATURDAY:
		dev_err(&psy->dev, "peak_shift_sched_%d=%d %d %d %d %d %d", psp,
			val->psval.start_hours,
			val->psval.start_minutes,
			val->psval.end_hours,
			val->psval.end_minutes,
			val->psval.charge_start_hours,
			val->psval.charge_start_minutes);
		break;
	case POWER_SUPPLY_PROP_ADV_BATT_CHARGING_ENABLE:
		dev_err(&psy->dev, "adv_batt_charging_enable=%d", val->intval);
		break;
	case POWER_SUPPLY_PROP_ADV_BATT_CHARGING_SCHED_SUNDAY ...
	     POWER_SUPPLY_PROP_ADV_BATT_CHARGING_SCHED_SATURDAY:
		dev_err(&psy->dev, "adv_batt_charging_sched_%d=%d %d %d %d", psp,
			val->abcval.start_hours,
			val->abcval.start_minutes,
			val->abcval.duration_hours,
			val->abcval.duration_minutes);
		break;
	default:
		return -EINVAL;
	}

	return 0;
}

static int wilco_adv_power_property_is_writeable(struct power_supply *psy,
						 enum power_supply_property psp)
{
	return 1;
}

static const struct power_supply_desc wps_desc = {
	.properties	= wilco_adv_power_props,
	.num_properties	= ARRAY_SIZE(wilco_adv_power_props),
	.get_property	= wilco_adv_power_get_property,
	.set_property	= wilco_adv_power_set_property,
	.property_is_writeable = wilco_adv_power_property_is_writeable,
	.name		= DRV_NAME,
	.type		= POWER_SUPPLY_TYPE_MAINS,
};

static int wilco_adv_power_probe(struct platform_device *pdev)
{
	struct wilco_ec_device *ec = dev_get_drvdata(pdev->dev.parent);
	struct power_supply_config psy_cfg = {};
	struct wilco_adv_power_data *data;

	data = devm_kzalloc(&pdev->dev, sizeof(*data), GFP_KERNEL);
	if (data == NULL)
		return -ENOMEM;

	data->ec = ec;
	psy_cfg.drv_data = data;
	platform_set_drvdata(pdev, data);

	data->psy = power_supply_register(&pdev->dev, &wps_desc, &psy_cfg);
	if (IS_ERR(data->psy))
		return PTR_ERR(data->psy);

	return 0;
}

static int wilco_adv_power_remove(struct platform_device *pdev)
{
	struct wilco_adv_power_data *data = platform_get_drvdata(pdev);

	power_supply_unregister(data->psy);
	return 0;
}

static struct platform_driver wilco_adv_power_driver = {
	.probe		= wilco_adv_power_probe,
	.remove		= wilco_adv_power_remove,
	.driver = {
		.name = DRV_NAME
	}
};
module_platform_driver(wilco_adv_power_driver);

MODULE_ALIAS("platform:" DRV_NAME);
MODULE_AUTHOR("Nick Crews <ncrews@chromium.org>");
MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("Wilco Peak Shift and Advanced Battery Charging driver");
