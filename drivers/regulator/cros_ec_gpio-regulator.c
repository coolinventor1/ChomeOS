/*
 *  Copyright (C) 2017 Google, Inc
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *
 * Expose the ChromeOS EC regulator information.
 */
#include <linux/module.h>
#include <linux/init.h>
#include <linux/slab.h>
#include <linux/err.h>
#include <linux/mfd/cros_ec.h>
#include <linux/mfd/cros_ec_commands.h>
#include <linux/platform_device.h>
#include <linux/regulator/driver.h>
#include <linux/regulator/machine.h>
#include <linux/regulator/of_regulator.h>
#include <linux/of.h>

#define MAX_REGULATORS		10

struct ec_gpio_regulator {
	struct cros_ec_device *ec;
	struct regulator_desc	   desc;
	struct regulator_dev	  *rdev;
	int active_high;
	char *gpio_name;
};

struct ec_gpio_data {
	struct ec_gpio_regulator *regulators[MAX_REGULATORS];
};

static int ec_gpio_get_cmd_supported(struct cros_ec_device *ec)
{
	struct ec_params_get_cmd_versions_v1 *params;
	struct ec_response_get_cmd_versions *response;
	int ret;

	struct cros_ec_command *msg;

	msg = kzalloc(sizeof(*msg) + max(sizeof(*params), sizeof(*response)),
		GFP_KERNEL);
	if (!msg)
		return 0;

	msg->command = EC_CMD_GET_CMD_VERSIONS;
	msg->outsize = sizeof(*params);
	msg->insize = sizeof(*response);

	params = (struct ec_params_get_cmd_versions_v1 *)msg->data;
	params->cmd = EC_CMD_GPIO_GET;
	response = (struct ec_response_get_cmd_versions *)msg->data;

	ret = cros_ec_cmd_xfer(ec, msg) >= 0 &&
		msg->result == EC_RES_SUCCESS &&
		(response->version_mask & EC_VER_MASK(1));

	kfree(msg);

	return ret;
}

static int ec_gpio_get(struct cros_ec_device *ec, const char *gpio_name)
{
	struct cros_ec_command *msg;
	int ret;

	if (ec_gpio_get_cmd_supported(ec)) {
		struct ec_params_gpio_get *ec_data;
		struct ec_response_gpio_get *ec_info;

		msg = kzalloc(sizeof(*msg) + max(sizeof(*ec_data),
			      sizeof(*ec_info)), GFP_KERNEL);
		if (!msg)
			return -ENOMEM;

		ec_data = (struct ec_params_gpio_get *)msg->data;
		strcpy(ec_data->name, gpio_name);
		msg->version = 0;
		msg->command = EC_CMD_GPIO_GET;
		msg->outsize = sizeof(*ec_data);
		msg->insize = sizeof(*ec_info);
		ret = cros_ec_cmd_xfer_status(ec, msg);
		if (ret < 0)
			return ret;

		ec_info = (struct ec_response_gpio_get *)msg->data;
		ret = ec_info->val;
	} else {
		struct ec_params_gpio_get_v1 *ec_data;
		struct ec_response_gpio_get_v1 *ec_info;

		msg = kzalloc(sizeof(*msg) + max(sizeof(*ec_data),
			      sizeof(*ec_info)), GFP_KERNEL);
		if (!msg)
			return -ENOMEM;

		ec_data->subcmd = EC_GPIO_GET_BY_NAME;
		strcpy(ec_data->get_value_by_name.name, gpio_name);

		msg->version = 1;
		msg->command = EC_CMD_GPIO_GET;
		msg->outsize = sizeof(*ec_data);
		msg->insize = sizeof(*ec_info);
		ret = cros_ec_cmd_xfer_status(ec, msg);
		if (ret < 0)
			return ret;

	        ec_info = (struct ec_response_gpio_get_v1 *)msg->data;
		ret = ec_info->get_value_by_name.val;
	}

	kfree(msg);
	printk("%s: GPIO %s = %d\n", __func__, gpio_name, ret);
	return ret;
}

static int ec_gpio_is_enabled(struct regulator_dev *rdev)
{
	struct ec_gpio_regulator *reg = rdev_get_drvdata(rdev);
	struct cros_ec_device *ec = reg->ec;
	int ret;

	ret = ec_gpio_get(ec, reg->gpio_name);
	if (ret < 0)
		return 0;

	return ret == reg->active_high;
}

static int ec_gpio_set(struct cros_ec_device *ec,
		       const char *gpio_name, int val)
{
	struct ec_params_gpio_set *ec_data;
	struct cros_ec_command *msg;
	int ret;

	printk("%s: GPIO %s = %d\n", __func__, gpio_name, val);

	msg = kzalloc(sizeof(*msg) + sizeof(*ec_data), GFP_KERNEL);
	if (!msg)
		return -ENOMEM;

	ec_data = (struct ec_params_gpio_set *)msg->data;
	strcpy(ec_data->name, gpio_name);
	ec_data->val = val;
	msg->version = 0;
	msg->command = EC_CMD_GPIO_SET;
	msg->outsize = sizeof(*ec_data);
	ret = cros_ec_cmd_xfer_status(ec, msg);
	kfree(msg);

	return ret;
}

static int ec_gpio_enable(struct regulator_dev *rdev)
{
	struct ec_gpio_regulator *reg = rdev_get_drvdata(rdev);
	struct cros_ec_device *ec = reg->ec;

	return ec_gpio_set(ec, reg->gpio_name, reg->active_high);
}

static int ec_gpio_disable(struct regulator_dev *rdev)
{
	struct ec_gpio_regulator *reg = rdev_get_drvdata(rdev);
	struct cros_ec_device *ec = reg->ec;

	return ec_gpio_set(ec, reg->gpio_name, !reg->active_high);
}

static int ec_gpio_set_voltage(struct regulator_dev *rdev, int min,
				   int max, unsigned *sel)
{
	/*
	 * Only needed for the core code to set constraints; the voltage
	 * isn't actually adjustable on gpio.
	 */
	return 0;
}

static struct regulator_ops ec_gpio_ops = {
	.is_enabled	= ec_gpio_is_enabled,
	.enable		= ec_gpio_enable,
	.disable	= ec_gpio_disable,
	.set_voltage	= ec_gpio_set_voltage,
	.set_suspend_enable	= ec_gpio_enable,
	.set_suspend_disable	= ec_gpio_disable,
};

static void ec_gpio_unregister_regs(struct ec_gpio_regulator *regs[])
{
	int i;

	for (i = 0; i < MAX_REGULATORS; i++)
		if (regs[i]) {
			regulator_unregister(regs[i]->rdev);
			kfree(regs[i]->gpio_name);
			kfree(regs[i]->rdev->desc->name);
			kfree(regs[i]->rdev);
		}
}

static int ec_gpio_probe(struct platform_device *pdev)
{
	struct cros_ec_device *ec = dev_get_drvdata(pdev->dev.parent);
	struct device *dev = &pdev->dev;
	struct ec_gpio_data *data;
	struct ec_gpio_regulator *reg;
	struct device_node *reg_np, *np;
	struct regulator_init_data *ri;
	struct regulator_config config = { };
	u32 id;

	if (!ec) {
		dev_err(dev, "no EC device found\n");
		return -EINVAL;
	}

	if (!dev->of_node) {
		dev_err(dev, "no device tree data available\n");
		return -EINVAL;
	}

	reg_np = of_find_node_by_name(dev->of_node, "regulators");
	if (!reg_np) {
		dev_err(dev, "no OF regulator data found at %s\n",
			dev->of_node->full_name);
		return -EINVAL;
	}

	data = devm_kzalloc(dev, sizeof(struct ec_gpio_data), GFP_KERNEL);
	if (!data) {
		of_node_put(reg_np);
		return -ENOMEM;
	}

	id = 0;
	for_each_child_of_node(reg_np, np) {
		reg = devm_kzalloc(dev, sizeof(struct ec_gpio_regulator),
				   GFP_KERNEL);
		reg->desc.name = kstrdup(of_get_property(np, "regulator-name",
							 NULL), GFP_KERNEL);
		reg->ec = ec;
		if (!reg->desc.name) {
			dev_err(dev, "no regulator-name specified at %s\n",
				np->full_name);
			goto err;
		}
		reg->gpio_name = kstrdup(of_get_property(np, "ec-gpio-name",
							 NULL), GFP_KERNEL);
		if (!reg->gpio_name) {
			dev_err(dev, "no gpio-name specified at %s\n",
				np->full_name);
			goto err;
		}

		if (of_property_read_bool(np, "enable-active-high"))
			reg->active_high = true;

		of_property_read_u32(np, "startup-delay-us",
				     &reg->desc.enable_time);

		reg->desc.id = id;
		reg->desc.ops = &ec_gpio_ops;
		reg->desc.type = REGULATOR_VOLTAGE;
		reg->desc.owner = THIS_MODULE;

		ri = of_get_regulator_init_data(dev, np, &reg->desc);
		if (!ri) {
			dev_err(dev, "regulator_init_data failed for %s\n",
				np->full_name);
			goto err;
		}

		config.dev = pdev->dev.parent;
		config.driver_data = reg;
		config.of_node = np;
		config.init_data = ri;
		reg->rdev = regulator_register(&reg->desc, &config);
		dev_dbg(dev, "%s supply registered\n", reg->desc.name);
		data->regulators[id++] = reg;
	}

	platform_set_drvdata(pdev, data);
	of_node_put(reg_np);

	return 0;

err:
	dev_err(dev, "bad OF regulator data in %s\n", reg_np->full_name);
	ec_gpio_unregister_regs(data->regulators);
	of_node_put(reg_np);
	return -EINVAL;
}

static int ec_gpio_remove(struct platform_device *pdev)
{
	struct ec_gpio_data *data = platform_get_drvdata(pdev);
	ec_gpio_unregister_regs(data->regulators);
	return 0;
}

#ifdef CONFIG_PM_SLEEP
static int ec_gpio_suspend(struct device *dev)
{
	struct platform_device *pdev = to_platform_device(dev);
	struct ec_gpio_data *data = platform_get_drvdata(pdev);
	int i;

	for (i = 0; i < MAX_REGULATORS; i++)
		if (data->regulators[i]) {
			struct regulator_dev *rdev = data->regulators[i]->rdev;
			struct regulator_state *rstate =
				&rdev->constraints->state_mem;
			const struct regulator_ops *ops = rdev->desc->ops;

			if (rstate->disabled)
				ops->set_suspend_disable(rdev);
		}

	return 0;
}

static int ec_gpio_resume(struct device *dev)
{
	struct platform_device *pdev = to_platform_device(dev);
	struct ec_gpio_data *data = platform_get_drvdata(pdev);
	int i;

	for (i = 0; i < MAX_REGULATORS; i++)
		if (data->regulators[i]) {
			struct regulator_dev *rdev = data->regulators[i]->rdev;
			struct regulator_state *rstate =
				&rdev->constraints->state_mem;
			const struct regulator_ops *ops = rdev->desc->ops;

			if (rstate->disabled && (rdev->use_count > 0 ||
						 rdev->constraints->always_on))
				ops->enable(rdev);
		}

	return 0;
}
#endif

static SIMPLE_DEV_PM_OPS(ec_gpio_pm_ops, ec_gpio_suspend,
			 ec_gpio_resume);

#if defined(CONFIG_OF)
static const struct of_device_id ec_gpio_of_match[] = {
	{ .compatible = "google,regulator-cros-ec-gpio", },
	{},
};
MODULE_DEVICE_TABLE(of, ec_gpio_of_match);
#endif

static struct platform_driver ec_gpio_driver = {
	.probe = ec_gpio_probe,
	.remove = ec_gpio_remove,
	.driver = {
		.name = "regulator-cros-ec-gpio",
		.pm = &ec_gpio_pm_ops,
		.of_match_table = of_match_ptr(ec_gpio_of_match),
	},
};

module_platform_driver(ec_gpio_driver);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("ChromeOS EC GPIO Regulater");
MODULE_ALIAS("platform:cros-ec-gpio-regulator");
