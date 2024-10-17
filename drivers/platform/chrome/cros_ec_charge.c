// SPDX-License-Identifier: GPL-2.0
/*
 * Charge driver for ChromeOS Embedded Controller
 *
 * Copyright 2024 Google LLC
 *
 * This driver exports the charge chip controlled by EC, and registers that
 * charge chip as a thermal cooling device. As such, get and set charge current
 * limit methods are implemented, and the set/get current value are transferred
 * between the EC as a little endian uint32_t.
 * The cur_state in the thermal system would have the following mapping:
 * cur_state = 0 => no cooling, current limit = max_milliamp
 * cur_state = (max_milliamp - min_milliamp) => max cooling, current limit = min_milliamp
 */
#include <linux/of.h>
#include <linux/platform_data/cros_ec_commands.h>
#include <linux/platform_data/cros_ec_proto.h>
#include <linux/platform_device.h>
#include <linux/thermal.h>

#define DRV_NAME		"cros-ec-charge"
// change to CS_PARAM_CHG_CURRENT for limiting the battery input charging current
// CS_PARAM_CHG_INPUT_CURRENT is for limiting the whole input current to the device
#define CURRENT_TYPE		CS_PARAM_CHG_INPUT_CURRENT

struct cros_ec_charge_data {
	struct cros_ec_device *ec_dev;
	struct device *dev;
	uint32_t min_milliamp;
	uint32_t max_milliamp;
	struct thermal_cooling_device *cdev;
};

static int ec_get_charge_current_limit(struct cros_ec_device *ec_dev,
				       uint32_t *limit)
{
	struct cros_ec_command *msg;
	struct ec_params_charge_state *param;
	struct ec_response_charge_state *state;
	int ret;

	msg = kzalloc(sizeof(*msg) +
			      max(sizeof(struct ec_params_charge_state),
				  sizeof(struct ec_response_charge_state)),
		      GFP_KERNEL);
	if (!msg)
		return -ENOMEM;

	msg->command = EC_CMD_CHARGE_STATE;
	msg->insize = sizeof(struct ec_response_charge_state);
	msg->outsize = sizeof(struct ec_params_charge_state);

	param = (struct ec_params_charge_state *)msg->data;
	param->cmd = CHARGE_STATE_CMD_GET_PARAM;
	param->get_param.param = CURRENT_TYPE;

	ret = cros_ec_cmd_xfer_status(ec_dev, msg);
	if (ret < 0) {
		kfree(msg);
		return ret;
	}

	state = (struct ec_response_charge_state *)msg->data;
	*limit = cpu_to_le32(state->get_param.value);

	kfree(msg);
	return 0;
}

static int ec_set_charge_current_limit(struct cros_ec_device *ec_dev,
				       uint32_t limit)
{
	struct cros_ec_command *msg;
	struct ec_params_charge_state *param;
	int ret;

	msg = kzalloc(sizeof(*msg) +
			      max(sizeof(struct ec_params_charge_state),
				  sizeof(struct ec_response_charge_state)),
		      GFP_KERNEL);
	if (!msg)
		return -ENOMEM;

	msg->command = EC_CMD_CHARGE_STATE;
	msg->insize = sizeof(struct ec_response_charge_state);
	msg->outsize = sizeof(struct ec_params_charge_state);

	param = (struct ec_params_charge_state *)msg->data;
	param->cmd = CHARGE_STATE_CMD_SET_PARAM;
	param->set_param.param = CURRENT_TYPE;
	param->set_param.value = cpu_to_le32(limit);

	ret = cros_ec_cmd_xfer_status(ec_dev, msg);
	if (ret < 0) {
		kfree(msg);
		return ret;
	}

	kfree(msg);
	return 0;
}

static int get_max_state(struct thermal_cooling_device *cdev,
			 unsigned long *state)
{
	struct cros_ec_charge_data *data =
		(struct cros_ec_charge_data *)cdev->devdata;

	*state = data->max_milliamp - data->min_milliamp;

	return 0;
}

static int get_cur_state(struct thermal_cooling_device *cdev,
			 unsigned long *state)
{
	struct cros_ec_charge_data *data =
		(struct cros_ec_charge_data *)cdev->devdata;
	uint32_t current_limit;
	int ret;

	ret = ec_get_charge_current_limit(data->ec_dev, &current_limit);
	if (ret) {
		dev_err(data->dev, "failed to get current state: %d", ret);
		return ret;
	}

	*state = data->max_milliamp - current_limit;
	return 0;
}

static int set_cur_state(struct thermal_cooling_device *cdev,
			 unsigned long state)
{
	struct cros_ec_charge_data *data =
		(struct cros_ec_charge_data *)cdev->devdata;

	return ec_set_charge_current_limit(data->ec_dev,
					   data->max_milliamp - state);
}

static const struct thermal_cooling_device_ops cooling_device_ops = {
	.get_max_state = get_max_state,
	.get_cur_state = get_cur_state,
	.set_cur_state = set_cur_state,
};

static int cros_ec_chargedev_probe(struct platform_device *pdev)
{
	struct cros_ec_device *ec_dev = dev_get_drvdata(pdev->dev.parent);
	struct cros_ec_charge_data *data;
	int ret;

	data = devm_kzalloc(&pdev->dev, sizeof(*data), GFP_KERNEL);
	if (!data)
		return -ENOMEM;

	ret = of_property_read_u32(pdev->dev.of_node, "min-milliamp",
				   &data->min_milliamp);
	if (ret) {
		dev_err(&pdev->dev, "failed to get min-milliamp data: %d", ret);
		return ret;
	}
	ret = of_property_read_u32(pdev->dev.of_node, "max-milliamp",
				   &data->max_milliamp);
	if (ret) {
		dev_err(&pdev->dev, "failed to get max-milliamp data: %d", ret);
		return ret;
	}

	data->ec_dev = ec_dev;
	data->dev = &pdev->dev;
	data->cdev = devm_thermal_of_cooling_device_register(
		&pdev->dev, pdev->dev.of_node, (char *)pdev->dev.of_node->name,
		data, &cooling_device_ops);
	if (IS_ERR(data->cdev)) {
		ret = PTR_ERR(data->cdev);
		dev_err(&pdev->dev,
			"unable to register %s as cooling device: %d",
			(char *)pdev->dev.of_node->name, ret);

		return ret;
	}

	dev_set_drvdata(&pdev->dev, data);

	return 0;
}

static int cros_ec_chargedev_remove(struct platform_device *pdev)
{
	struct cros_ec_charge_data *data = dev_get_drvdata(&pdev->dev);

	thermal_cooling_device_unregister(data->cdev);

	return 0;
}

static struct platform_driver cros_ec_chargedev_driver = {
	.driver = {
		.name = DRV_NAME,
	},
	.probe = cros_ec_chargedev_probe,
	.remove = cros_ec_chargedev_remove,
};

module_platform_driver(cros_ec_chargedev_driver);

MODULE_ALIAS("platform:" DRV_NAME);
MODULE_AUTHOR("Sung-Chi, Li <lschyi@chromium.org>");
MODULE_DESCRIPTION("ChromeOS EC Charge Driver");
MODULE_LICENSE("GPL");
