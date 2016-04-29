/*
 * ChromeOS EC General Input Event Driver
 *
 * Copyright 2016 Google, Inc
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
 * This driver uses the Chrome OS EC byte-level message-based protocol for
 * sending simulated input event. An example usage is some newer board doesn't
 * have lid switch connected to AP, so we can't use the gpio-key driver to
 * convert it into a input event. Instead, we have the EC send the input event
 * to AP, then the cros_ec_input driver relay the input event.
 */

#include <linux/bitops.h>
#include <linux/hashtable.h>
#include <linux/input.h>
#include <linux/interrupt.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/notifier.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/slab.h>
#include <linux/mfd/cros_ec.h>
#include <linux/mfd/cros_ec_commands.h>
#include <linux/mfd/cros_ec_dev.h>


/*
 * @type: linux input type
 * @code: input code
 * @press_host_event: the host event number which maps to key press event
 * @release_host_event: the host event number which maps to key release event
 */
struct cros_ec_input_mapping {
	uint32_t type;
	uint32_t code;
	uint32_t press_host_event;
	uint32_t release_host_event;

	struct hlist_node node;
};

/*
 * @input_mappings: array of all input mappings parsed from DT
 * @dev: Device pointer
 * @input: Input device
 * @ec: Top level ChromeOS device to use to talk to EC
 * @event_notifier: interrupt event notifier for transport devices
 */
struct cros_ec_input {
	struct cros_ec_input_mapping *input_mappings;
	DECLARE_HASHTABLE(event_to_key, 8);

	struct device *dev;
	struct input_dev *input;
	struct cros_ec_device *ec;
	struct notifier_block notifier;
};

/*
 * Parse all possible input event type/code they can be sent by EC.
 */
static int cros_ec_input_parse_of_params(struct device *dev,
			struct cros_ec_input *indev, struct input_dev *input)
{
	struct device_node *node, *child;
	struct cros_ec_input_mapping *mapping;
	int nmappings;

	node = dev->of_node;
	if (!node)
		return -ENODEV;

	nmappings = of_get_available_child_count(node);
	if (nmappings == 0)
		return -ENODEV;

	indev->input_mappings = devm_kzalloc(dev,
			sizeof(struct cros_ec_input_mapping) * nmappings,
			GFP_KERNEL);

	if (!indev->input_mappings) {
		dev_err(dev, "failed to allocate input_mapping\n");
		return -ENOMEM;
	}
	mapping = indev->input_mappings;

	for_each_available_child_of_node(node, child) {
		INIT_HLIST_NODE(&mapping->node);

		if (of_property_read_u32(child, "linux,input-type",
				&mapping->type)) {
			dev_err(dev, "found mapping without input-type\n");
			continue;
		}

		if (of_property_read_u32(child, "linux,code",
				&mapping->code)) {
			dev_err(dev, "found mapping without key code\n");
			continue;
		}

		if (of_property_read_u32(child, "press_host_event",
				&mapping->press_host_event)) {
			dev_err(dev, "found mapping without press event\n");
			continue;
		}

		if (of_property_read_u32(child, "release_host_event",
				&mapping->release_host_event)) {
			dev_err(dev, "found mapping without release event\n");
			continue;
		}

		input_set_capability(input, mapping->type, mapping->code);

		hash_add(indev->event_to_key, &mapping->node,
				mapping->press_host_event);
		hash_add(indev->event_to_key, &mapping->node,
				mapping->release_host_event);

		++mapping;
	};

	if (mapping == indev->input_mappings)
		return -ENODEV;

	return 0;
}

static int cros_ec_input_open(struct input_dev *dev)
{
	struct cros_ec_input *indev = input_get_drvdata(dev);

	return blocking_notifier_chain_register(&indev->ec->event_notifier,
						&indev->notifier);
	return 0;
}

static void cros_ec_input_close(struct input_dev *dev)
{
	struct cros_ec_input *indev = input_get_drvdata(dev);

	blocking_notifier_chain_unregister(&indev->ec->event_notifier,
					   &indev->notifier);
}

static int cros_ec_input_work(struct notifier_block *nb,
		unsigned long queued_during_suspend, void *_notify)
{
	struct cros_ec_input_mapping* obj;
	struct cros_ec_input *indev = container_of(nb, struct cros_ec_input,
						  notifier);
	u32 event;

	event = cros_ec_get_host_event(indev->ec);
	if (event == 0) {
		return NOTIFY_DONE;
	}

	hash_for_each_possible(indev->event_to_key, obj, node, event) {
		if (obj->press_host_event == event ||
		    obj->release_host_event == event) {
			input_event(indev->input, obj->type, obj->code,
					obj->press_host_event == event? 1: 0);
			input_sync(indev->input);
			return NOTIFY_OK;
		}
	}

	return NOTIFY_BAD;
}

static int cros_ec_input_probe(struct platform_device *pdev)
{
	struct cros_ec_device *ec = dev_get_drvdata(pdev->dev.parent);
	struct device *dev = ec->dev;
	struct cros_ec_input *indev;
	struct input_dev *input;
	int err;

	indev = devm_kzalloc(&pdev->dev, sizeof(*indev), GFP_KERNEL);
	if (!indev)
		return -ENOMEM;

	hash_init(indev->event_to_key);

	input = devm_input_allocate_device(&pdev->dev);
	if (!input)
		return -ENOMEM;

	err = cros_ec_input_parse_of_params(&pdev->dev, indev, input);
	if (err)
		return err;

	indev->ec = ec;
	indev->notifier.notifier_call = cros_ec_input_work;
	indev->dev = dev;
	dev_set_drvdata(&pdev->dev, indev);

	input->name = "cros_ec_input";
	input->phys = ec->phys_name;

	input->id.bustype = BUS_VIRTUAL;
	input->id.version = 1;
	input->id.product = 0;
	input->dev.parent = &pdev->dev;
	input->open = cros_ec_input_open;
	input->close = cros_ec_input_close;

	input_set_drvdata(input, indev);
	indev->input = input;

	err = input_register_device(indev->input);
	if (err) {
		dev_err(dev, "cannot register input device\n");
		return err;
	}

	return 0;
}

#ifdef CONFIG_OF
static const struct of_device_id cros_ec_input_of_match[] = {
	{ .compatible = "google,cros-ec-input" },
	{},
};
MODULE_DEVICE_TABLE(of, cros_ec_input_of_match);
#endif

static struct platform_driver cros_ec_input_driver = {
	.probe = cros_ec_input_probe,
	.driver = {
		.name = "cros-ec-input",
		.of_match_table = of_match_ptr(cros_ec_input_of_match),
	},
};

module_platform_driver(cros_ec_input_driver);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("ChromeOS EC General Input Event Driver");
MODULE_ALIAS("platform:cros-ec-input");
