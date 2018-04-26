/*
 * Common code for non-thermal throttling
 *
 * Copyright (C) 2018 Google, Inc.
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
 */

#include <linux/hwmon.h>
#include <linux/kernel.h>
#include <linux/thermal.h>

#include "chromeos_throttling.h"

/*
 * Non-thermal throttling can be triggered by events like a high
 * battery discharge current or a low battery level. Even though this
 * driver reacts to non-thermal events it uses the thermal framework
 * for throttling. The main reason is that non-thermal throttling can
 * use the same mechanisms for throttling (e.g. CPU or GPU frequency)
 * as thermal throttling, which might lead to conflicts if both
 * throttling methods are active independently at the same time.
 *
 * The interaction with the thermal framework is done through a pseudo
 * thermal zone (configured in the DT). The actions of the thermal zone
 * are driven by a pseudo temperature sensor, whose temperature is set
 * depending on the level of throttling. The zone should use the
 * 'step_wise' throttling policy and have one or more trip points at the
 * temperatures corresponding to the throttling levels in use (level 1:
 * 100°C, level 2: 110°C, ...).
 */

#define TEMP_NO_THROTTLING 20000
#define TEMP_FIRST_TRIP_POINT 100000
#define DELTA_BETWEEN_TRIP_POINTS 10000
#define MAX_COOLING_STEPS 20

void chromeos_throttling_set_level(struct chromeos_throttling *ct, int level)
{
	if (level < 0) {
		dev_err(ct->dev, "Invalid throttling level: %d\n", level);
		return;
	}

	if (level == ct->cur_level)
		return;

	ct->prev_level = ct->cur_level;
	ct->cur_level = level;

	if (level > ct->prev_level)
		ct->temp_offset = 0;
	else
		ct->temp_offset = MAX_COOLING_STEPS;
}

static int chromeos_throttling_read_temp(void *data, int *temp)
{
	struct chromeos_throttling *ct = data;

	if (ct->cur_level > 0)
		*temp = TEMP_FIRST_TRIP_POINT +
			(DELTA_BETWEEN_TRIP_POINTS * (ct->cur_level - 1));
	else
		*temp = TEMP_NO_THROTTLING;

	/*
	 * The 'step_wise' governor adjusts throttling step-by-step, based
	 * on temperature trends. To avoid getting stuck at an intermediate
	 * step we keep increasing/decreasing the temperature slightly after
	 * a change of the throttling level to generate this trend.
	 */

	*temp += ct->temp_offset;

	if ((ct->cur_level > ct->prev_level) &&
	    (ct->temp_offset < MAX_COOLING_STEPS))
		ct->temp_offset++;
	else if ((ct->cur_level < ct->prev_level) &&
		 (ct->temp_offset > 0))
		ct->temp_offset--;

	return 0;
}

static const struct thermal_zone_of_device_ops chromeos_throttling_of_thermal_ops = {
	.get_temp = chromeos_throttling_read_temp,
};

int chromeos_throttling_init(struct chromeos_throttling *ct)
{
	ct->hwmon_dev = devm_hwmon_device_register_with_groups(
		ct->dev, "chromeos_throttling", ct, NULL);
	if (IS_ERR(ct->hwmon_dev)) {
		dev_err(ct->dev, "unable to register hwmon device.\n");
		return PTR_ERR(ct->hwmon_dev);
	}

	ct->tz = devm_thermal_zone_of_sensor_register(ct->dev, 0, ct,
						       &chromeos_throttling_of_thermal_ops);
	if (IS_ERR(ct->tz)) {
		dev_err(ct->dev, "Failed to register to thermal zone sensor.\n");
		return PTR_ERR(ct->tz);
	}

	return 0;
}
