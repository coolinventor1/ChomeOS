/*
 * Driver for throttling triggered by EC events.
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

#include <linux/kernel.h>
#include <linux/mfd/cros_ec.h>
#include <linux/module.h>
#include <linux/notifier.h>
#include <linux/of.h>
#include <linux/platform_device.h>

#include "chromeos_throttling.h"

struct chromeos_throttling_ec {
	struct chromeos_throttling ct;
	struct cros_ec_device *ec;
	struct notifier_block notifier;
};

static int chromeos_throttling_ec_event(struct notifier_block *nb,
	unsigned long queued_during_suspend, void *_notify)
{
	struct chromeos_throttling_ec *cte =
		container_of(nb, struct chromeos_throttling_ec, notifier);
	u32 host_event;

	host_event = cros_ec_get_host_event(cte->ec);
	if (host_event & EC_HOST_EVENT_MASK(EC_HOST_EVENT_THROTTLE_START)) {
		chromeos_throttling_set_level(&cte->ct, 1);

		return NOTIFY_OK;
	} else if (host_event & EC_HOST_EVENT_MASK(EC_HOST_EVENT_THROTTLE_STOP)) {
		chromeos_throttling_set_level(&cte->ct, 0);

		return NOTIFY_OK;
	}

	return NOTIFY_DONE;
}

static int chromeos_throttling_ec_probe(struct platform_device *pdev)
{
	struct chromeos_throttling_ec *cte;
	struct device *dev = &pdev->dev;
	int ret;

	cte = devm_kzalloc(dev, sizeof(*cte), GFP_KERNEL);
	if (!cte)
		return -ENOMEM;

	cte->ct.dev = dev;
	cte->ec = dev_get_drvdata(pdev->dev.parent);

	ret = chromeos_throttling_init(&cte->ct);
	if (ret < 0)
		return ret;

	platform_set_drvdata(pdev, cte);

	cte->notifier.notifier_call = chromeos_throttling_ec_event;
	ret = blocking_notifier_chain_register(&cte->ec->event_notifier,
					       &cte->notifier);
	if (ret < 0) {
		dev_err(dev, "failed to register notifier\n");
		return ret;
	}

	return 0;
}

static int chromeos_throttling_ec_remove(struct platform_device *pdev)
{
	struct chromeos_throttling_ec *cte = platform_get_drvdata(pdev);

	blocking_notifier_chain_unregister(&cte->ec->event_notifier,
					   &cte->notifier);

	return 0;
}

#ifdef CONFIG_OF
static const struct of_device_id chromeos_throttling_ec_of_match[] = {
        { .compatible = "google,chromeos-throttling-ec" },
        { /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, chromeos_throttling_ec_of_match);
#endif /* CONFIG_OF */

static struct platform_driver chromeos_throttling_ec_driver = {
	.driver = {
		.name = "chromeos-throttling-ec",
		.of_match_table = of_match_ptr(chromeos_throttling_ec_of_match),
	},
	.probe		= chromeos_throttling_ec_probe,
	.remove		= chromeos_throttling_ec_remove,
};

module_platform_driver(chromeos_throttling_ec_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Matthias Kaehlcke <mka@chromium.org>");
MODULE_DESCRIPTION("Chrome OS Throttling driver (EC)");
