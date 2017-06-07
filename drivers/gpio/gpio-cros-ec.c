/*
 * GPIO driver for Chrome OS Embedded Controller
 *
 * Copyright (c) 2017 Rockchip Electronics Co., Ltd.
 *	Jeffy Chen <jeffy.chen@rock-chips.com>
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 *
 * This program is distributed in the hope it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 */
#include <linux/err.h>
#include <linux/gpio.h>
#include <linux/init.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/slab.h>
#include <linux/mfd/cros_ec.h>
#include <linux/mfd/cros_ec_commands.h>

#define CROS_EC_GPIO_INPUT		(1 << 4)  /* Input */
#define CROS_EC_GPIO_OUTPUT		(1 << 5)  /* Output */
#define CROS_EC_GPIO_MAX_NAME		32

struct cros_ec_gpio_info {
	char name[CROS_EC_GPIO_MAX_NAME];
	int index;
	int val;
	int flags;
};

struct cros_ec_gpio {
	struct cros_ec_device *ec;
	struct gpio_chip gc;
};

static int gpio_get_cmd_version_mask(struct cros_ec_device *ec)
{
	struct cros_ec_command *msg;
	struct ec_params_get_cmd_versions_v1 *ec_data;
	struct ec_response_get_cmd_versions *ec_info;
	int ret;

	msg = kzalloc(sizeof(*msg) + max(sizeof(*ec_data),
		      sizeof(*ec_info)), GFP_KERNEL);
	if (!msg)
		return 0;

	ec_data = (struct ec_params_get_cmd_versions_v1 *)msg->data;
	ec_data->cmd = EC_CMD_GPIO_GET;
	ec_info = (struct ec_response_get_cmd_versions *)msg->data;

	msg->command = EC_CMD_GET_CMD_VERSIONS;
	msg->version = 0;
	msg->outsize = sizeof(*ec_data);
	msg->insize = sizeof(*ec_info);
	ret = cros_ec_cmd_xfer_status(ec, msg);
	if (ret < 0)
		goto err;

	ret = ec_info->version_mask;

err:
	kfree(msg);
	return ret;
}

static int cros_ec_gpio_get_count(struct cros_ec_device *ec)
{
	struct cros_ec_command *msg;
	struct ec_params_gpio_get_v1 *ec_data;
	struct ec_response_gpio_get_v1 *ec_info;
	int ret;

	msg = kzalloc(sizeof(*msg) + max(sizeof(*ec_data),
		      sizeof(*ec_info)), GFP_KERNEL);
	if (!msg)
		return -ENOMEM;

	ec_data = (struct ec_params_gpio_get_v1 *)msg->data;
	ec_data->subcmd = EC_GPIO_GET_COUNT;

	msg->version = 1;
	msg->command = EC_CMD_GPIO_GET;
	msg->outsize = sizeof(*ec_data);
	msg->insize = sizeof(*ec_info);
	ret = cros_ec_cmd_xfer_status(ec, msg);
	if (ret < 0)
		goto err;

	ec_info = (struct ec_response_gpio_get_v1 *)msg->data;
	ret = ec_info->get_count.val;

err:
	kfree(msg);
	return ret;
}

static int cros_ec_gpio_get_info(struct cros_ec_device *ec, int index,
				 struct cros_ec_gpio_info *info)
{
	struct cros_ec_command *msg;
	struct ec_params_gpio_get_v1 *ec_data;
	struct ec_response_gpio_get_v1 *ec_info;
	int ret;

	msg = kzalloc(sizeof(*msg) + max(sizeof(*ec_data),
		      sizeof(*ec_info)), GFP_KERNEL);
	if (!msg)
		return -ENOMEM;

	ec_data = (struct ec_params_gpio_get_v1 *)msg->data;
	ec_data->subcmd = EC_GPIO_GET_INFO;
	ec_data->get_info.index = index;

	msg->version = 1;
	msg->command = EC_CMD_GPIO_GET;
	msg->outsize = sizeof(*ec_data);
	msg->insize = sizeof(*ec_info);
	ret = cros_ec_cmd_xfer_status(ec, msg);
	if (ret < 0)
		goto err;

	ec_info = (struct ec_response_gpio_get_v1 *)msg->data;
	strncpy(info->name, ec_info->get_info.name,
		CROS_EC_GPIO_MAX_NAME);
	info->index = index;
	info->val = ec_info->get_info.val;
	info->flags = ec_info->get_info.flags;
	pr_debug("cros_ec_gpio: get info(%d %s(%d) 0x%04x)\n",
		 info->val, info->name, info->index, info->flags);

err:
	kfree(msg);
	return ret;
}

static int cros_ec_gpio_get(struct gpio_chip *gc, unsigned index)
{
	struct cros_ec_gpio *data = gpiochip_get_data(gc);
	struct cros_ec_gpio_info info;
	struct cros_ec_device *ec = data->ec;
	int ret;

	ret = cros_ec_gpio_get_info(ec, index, &info);
	if (ret < 0)
		return ret;

	return info.val;
}

static void cros_ec_gpio_set(struct gpio_chip *gc, unsigned index, int value)
{
	struct cros_ec_gpio *data = gpiochip_get_data(gc);
	struct cros_ec_gpio_info info;
	struct cros_ec_device *ec = data->ec;
	struct cros_ec_command *msg;
	struct ec_params_gpio_set *ec_data;
	int ret;

	ret = cros_ec_gpio_get_info(ec, index, &info);
	if (ret < 0)
		return;

	msg = kzalloc(sizeof(*msg) + sizeof(*ec_data), GFP_KERNEL);
	if (!msg)
		return;

	ec_data = (struct ec_params_gpio_set *)msg->data;
	strcpy(ec_data->name, info.name);
	ec_data->val = value;

	msg->version = 0;
	msg->command = EC_CMD_GPIO_SET;
	msg->outsize = sizeof(*ec_data);
	cros_ec_cmd_xfer_status(ec, msg);

	kfree(msg);
}

static int cros_ec_gpio_get_direction(struct gpio_chip *gc, unsigned index)
{
	struct cros_ec_gpio *data = gpiochip_get_data(gc);
	struct cros_ec_gpio_info info;
	int ret;

	ret = cros_ec_gpio_get_info(data->ec, index, &info);
	if (ret < 0)
		return ret;

	if (info.flags & CROS_EC_GPIO_INPUT)
		return 1;
	if (info.flags & CROS_EC_GPIO_OUTPUT)
		return 0;

	return -EINVAL;
}

static int cros_ec_gpio_direction_input(struct gpio_chip *gc, unsigned index)
{
	int ret;

	/*
	 * The EC host command doesn't support changing flags.
	 * So return error if the gpio is not input.
	 */
	ret = cros_ec_gpio_get_direction(gc, index);
	if (ret <= 0)
		return ret < 0 ? ret : -EINVAL;

	return 0;
}

static int cros_ec_gpio_direction_output(struct gpio_chip *gc, unsigned index,
					 int val)
{
	int ret;

	/*
	 * The EC host command doesn't support changing flags.
	 * So return error if the gpio is not output.
	 */
	ret = cros_ec_gpio_get_direction(gc, index);
	if (ret)
		return ret < 0 ? ret : -EINVAL;

	cros_ec_gpio_set(gc, index, val);
	return 0;
}

static int cros_ec_gpio_probe(struct platform_device *pdev)
{
	struct cros_ec_device *ec = dev_get_drvdata(pdev->dev.parent);
	struct cros_ec_gpio *data;
	struct device *dev = &pdev->dev;
	struct gpio_chip *gc;
	int ret;

	data = devm_kzalloc(dev, sizeof(struct cros_ec_gpio), GFP_KERNEL);
	if (!data)
		return -ENOMEM;

	data->ec = ec;
	gc = &data->gc;

	/*
	 * The EC host command EC_CMD_GPIO_GET(v0) doesn't support using
	 * index as arg. 
	 * So check for supported cmd version mask here.
	 */
	ret = gpio_get_cmd_version_mask(ec);
	if (ret < 0 || !(ret & EC_VER_MASK(1))) {
		dev_err(dev, "EC doesn't support EC_CMD_GPIO_GET v1\n");
		return ret < 0 ? ret : -ENODEV;
	}

	ret = cros_ec_gpio_get_count(ec);
	if (ret <= 0) {
		dev_err(dev, "EC doesn't provide any gpio\n");
		return ret < 0 ? ret : -ENODEV;
	}
	gc->ngpio = ret;

	gc->label = devm_kstrdup(dev, dev->of_node->full_name, GFP_KERNEL);
	gc->base = -1;
	gc->of_gpio_n_cells = 2;
	gc->of_node = pdev->dev.of_node;
	gc->set = cros_ec_gpio_set;
	gc->get = cros_ec_gpio_get;
	gc->get_direction = cros_ec_gpio_get_direction;
	gc->direction_input = cros_ec_gpio_direction_input;
	gc->direction_output = cros_ec_gpio_direction_output;

	ret = gpiochip_add_data(gc, data);
	if (ret < 0)
		return ret;

	platform_set_drvdata(pdev, data);
	return 0;
}

static int cros_ec_gpio_remove(struct platform_device *pdev)
{
	struct cros_ec_gpio *data = platform_get_drvdata(pdev);

	gpiochip_remove(&data->gc);
	return 0;
}

#if defined(CONFIG_OF)
static const struct of_device_id cros_ec_gpio_of_match[] = {
	{ .compatible = "google,cros-ec-gpio", },
	{},
};
MODULE_DEVICE_TABLE(of, cros_ec_gpio_of_match);
#endif

static struct platform_driver cros_ec_gpio_driver = {
	.probe = cros_ec_gpio_probe,
	.remove = cros_ec_gpio_remove,
	.driver = {
		.name = "cros-ec-gpio",
		.of_match_table = of_match_ptr(cros_ec_gpio_of_match),
	},
};

static int __init cros_ec_gpio_init(void)
{
        return platform_driver_register(&cros_ec_gpio_driver);
}
subsys_initcall(cros_ec_gpio_init);

static void __exit cros_ec_gpio_exit(void)
{
        platform_driver_unregister(&cros_ec_gpio_driver);
}
module_exit(cros_ec_gpio_exit);

MODULE_AUTHOR("Jeffy Chen <jeffy.chen@rock-chips.com>");
MODULE_DESCRIPTION("ChromeOS EC GPIO Driver");
MODULE_LICENSE("GPL");
MODULE_ALIAS("platform:cros-ec-gpio");
