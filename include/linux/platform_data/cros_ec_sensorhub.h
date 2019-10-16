/* SPDX-License-Identifier: GPL-2.0 */
/*
 * cros_ec_sensorhub- Chrome OS EC MEMS Sensor Hub driver.
 *
 * Copyright (C) 2019 Google, Inc
 */

#ifndef __LINUX_PLATFORM_DATA_CROS_EC_SENSORHUB_H
#define __LINUX_PLATFORM_DATA_CROS_EC_SENSORHUB_H

#include <linux/platform_data/cros_ec_commands.h>

/* Maximal number of sensors supported by the EC. */
#define CROS_EC_SENSOR_MAX 16

/*
 * Maximal number of sensors supported by the hub:
 * We add one for the lid angle inclinometer sensor.
 */
#define CROS_EC_SENSOR_PDEV_MAX (CROS_EC_SENSOR_MAX + 1)

/**
 * struct cros_ec_sensor_platform - ChromeOS EC sensor platform information.
 * @sensor_num: Id of the sensor, as reported by the EC.
 */
struct cros_ec_sensor_platform {
	u8 sensor_num;
};

/**
 * struct cros_ec_sensorhub - Sensor Hub device data.
 *
 * @ec:           Embedded Controller where the hub is located.
 * @sensor_pdev:  Array of platform_device, one per sensor.
 */
struct cros_ec_sensorhub {
	struct cros_ec_dev *ec;
	struct platform_device *sensor_pdev[CROS_EC_SENSOR_PDEV_MAX];
};

#endif   /* __LINUX_PLATFORM_DATA_CROS_EC_SENSORHUB_H */
