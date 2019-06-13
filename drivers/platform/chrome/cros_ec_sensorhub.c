// SPDX-License-Identifier: GPL-2.0
/*
 * SensorHub: driver that discover sensors behind
 * a ChromeOS Embedded controller.
 *
 * Copyright 2019 Google LLC
 */

#include <linux/init.h>
#include <linux/device.h>
#include <linux/module.h>
#include <linux/mfd/cros_ec.h>
#include <linux/platform_data/cros_ec_commands.h>
#include <linux/platform_data/cros_ec_proto.h>
#include <linux/platform_data/cros_ec_sensorhub.h>
#include <linux/platform_device.h>
#include <linux/slab.h>

#define DRV_NAME		"cros-ec-sensorhub"

static struct platform_device *cros_ec_sensorhub_allocate_single_sensor(
		struct device *parent,
		char *sensor_name,
		int sensor_num)
{
	struct cros_ec_sensor_platform sensor_platforms = {
		.sensor_num = sensor_num,
	};

	return platform_device_register_data(parent, sensor_name,
				PLATFORM_DEVID_AUTO,
				&sensor_platforms,
				sizeof(sensor_platforms));
}

static int cros_ec_sensorhub_register(struct device *dev,
				      struct cros_ec_sensorhub *sensorhub)
{
	int ret, i, id, sensor_num;
	struct cros_ec_dev *ec = sensorhub->ec;
	int sensor_type[MOTIONSENSE_TYPE_MAX] = { 0 };
	struct ec_params_motion_sense *params;
	struct ec_response_motion_sense *resp;
	struct cros_ec_command *msg;
	struct platform_device *pdev;
	char *name;

	sensor_num = cros_ec_get_sensor_count(ec);
	if (sensor_num < 0) {
		dev_err(dev,
			"Unable to retrieve sensor information (err:%d)\n",
			sensor_num);
		return sensor_num;
	}

	if (sensor_num == 0) {
		dev_err(dev, "Zero sensors reported.\n");
		return -EINVAL;
	}

	/* Prepare a message to send INFO command to each sensor. */
	msg = kzalloc(sizeof(*msg) + max(sizeof(*params), sizeof(*resp)),
		      GFP_KERNEL);
	if (!msg)
		return -ENOMEM;

	msg->version = 1;
	msg->command = EC_CMD_MOTION_SENSE_CMD + ec->cmd_offset;
	msg->outsize = sizeof(*params);
	msg->insize = sizeof(*resp);
	params = (struct ec_params_motion_sense *)msg->data;
	resp = (struct ec_response_motion_sense *)msg->data;

	id = 0;
	for (i = 0; i < sensor_num; i++) {
		params->cmd = MOTIONSENSE_CMD_INFO;
		params->info.sensor_num = i;
		ret = cros_ec_cmd_xfer_status(ec->ec_dev, msg);
		if (ret < 0) {
			dev_warn(dev, "no info for EC sensor %d : %d/%d\n",
				 i, ret, msg->result);
			continue;
		}
		switch (resp->info.type) {
		case MOTIONSENSE_TYPE_ACCEL:
			name = "cros-ec-accel";
			break;
		case MOTIONSENSE_TYPE_BARO:
			name = "cros-ec-baro";
			break;
		case MOTIONSENSE_TYPE_GYRO:
			name = "cros-ec-gyro";
			break;
		case MOTIONSENSE_TYPE_MAG:
			name = "cros-ec-mag";
			break;
		case MOTIONSENSE_TYPE_PROX:
			name = "cros-ec-prox";
			break;
		case MOTIONSENSE_TYPE_LIGHT:
			name = "cros-ec-light";
			break;
		case MOTIONSENSE_TYPE_LIGHT_RGB:
			/* Processed with cros-ec-light. */
			continue;
		case MOTIONSENSE_TYPE_ACTIVITY:
			name = "cros-ec-activity";
			break;
		case MOTIONSENSE_TYPE_SYNC:
			name = "cros-ec-sync";
			break;
		default:
			dev_warn(dev, "unknown type %d\n", resp->info.type);
			continue;
		}
		pdev = cros_ec_sensorhub_allocate_single_sensor(dev, name, i);
		if (IS_ERR(pdev)) {
			ret = IS_ERR(pdev);
			goto error;
		}
		sensorhub->sensor_pdev[id++] = pdev;
		sensor_type[resp->info.type]++;
	}

	if (sensor_type[MOTIONSENSE_TYPE_ACCEL] >= 2)
		ec->has_kb_wake_angle = true;

	if (cros_ec_check_features(ec,
				   EC_FEATURE_REFINED_TABLET_MODE_HYSTERESIS)) {
		pdev = cros_ec_sensorhub_allocate_single_sensor(dev,
							"cros-ec-lid-angle", 0);
		if (IS_ERR(pdev)) {
			ret = IS_ERR(pdev);
			goto error;
		}
		sensorhub->sensor_pdev[id++] = pdev;
	}

error:
	kfree(msg);
	return ret;
}

static int cros_ec_sensorhub_probe(struct platform_device *sensorhub_pdev)
{
	struct device *dev = &sensorhub_pdev->dev;
	struct cros_ec_dev *ec = dev_get_drvdata(dev->parent);
	int ret, i;
	struct platform_device *pdev;
	struct cros_ec_sensorhub *data =
		kzalloc(sizeof(struct cros_ec_sensorhub), GFP_KERNEL);

	if (!data)
		return -ENOMEM;

	data->ec = ec;
	dev_set_drvdata(dev, data);

	/* Check whether this EC is a sensor hub. */
	if (cros_ec_check_features(ec, EC_FEATURE_MOTION_SENSE)) {
		ret = cros_ec_sensorhub_register(dev, data);
		if (ret) {
			dev_err(dev, "Register failed %d\n", ret);
			goto unregister_sensors;
		}
	} else {
		/*
		 * If the device has sensors but does not claim to
		 * be a sensor hub, we are in legacy mode.
		 */
		for (i = 0; i < 2; i++) {
			pdev = cros_ec_sensorhub_allocate_single_sensor(dev,
						"cros-ec-accel-legacy", i);
			if (IS_ERR(pdev)) {
				ret = IS_ERR(pdev);
				dev_err(dev, "Legacy %d failed %d\n", i, ret);
				goto unregister_sensors;
			} else {
				data->sensor_pdev[i] = pdev;
			}
		}
	}

	return 0;

unregister_sensors:
	/*
	 * Given the probe has failed, we need to unregister all the sensors,
	 * not jutst the one that did not work: this device will be
	 * de-allocated.
	 */
	for (i = 0; i < CROS_EC_SENSOR_PDEV_MAX; i++) {
		pdev = data->sensor_pdev[i];
		if (pdev)
			platform_device_unregister(pdev);
	}
	return ret;
}

static int cros_ec_sensorhub_remove(struct platform_device *sensorhub_pdev)
{
	struct cros_ec_sensorhub *sensorhub =
		platform_get_drvdata(sensorhub_pdev);
	struct platform_device *pdev;
	int i;

	for (i = 0; i < CROS_EC_SENSOR_PDEV_MAX; i++) {
		pdev = sensorhub->sensor_pdev[i];
		if (pdev)
			platform_device_unregister(pdev);
	}

	return 0;
}

static struct platform_driver cros_ec_sensorhub_driver = {
	.driver = {
		.name = DRV_NAME,
	},
	.probe = cros_ec_sensorhub_probe,
	.remove = cros_ec_sensorhub_remove,
};

module_platform_driver(cros_ec_sensorhub_driver);

MODULE_ALIAS("platform:" DRV_NAME);
MODULE_AUTHOR("Gwendal Grignou <gwendal@chromium.org>");
MODULE_DESCRIPTION("ChromeOS EC MEMS Sensor Hub Driver");
MODULE_LICENSE("GPL");
