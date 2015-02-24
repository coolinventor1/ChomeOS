/*
 * drivers/misc/bluedroid_pm.c
 *
 * Copyright (c) 2014, NVIDIA Corporation. All rights reserved.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 */

#include <linux/err.h>
#include <linux/types.h>
#include <linux/uaccess.h>
#include <linux/fs.h>
#include <linux/gpio.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/regulator/consumer.h>
#include <linux/rfkill.h>
#include <linux/platform_device.h>
#include <linux/interrupt.h>
#include <linux/wakelock.h>
#include <linux/slab.h>
#include <linux/pm_qos.h>
#include <linux/delay.h>
#include <linux/of.h>
#include <linux/of_device.h>
#include <linux/of_gpio.h>
#include <linux/serial_core.h>
#include <linux/tty.h>

#define BCM_SHARED_UART_MAGIC	0x80
#define TIO_ASSERT_BT_WAKE	_IO(BCM_SHARED_UART_MAGIC, 3)
#define TIO_DEASSERT_BT_WAKE	_IO(BCM_SHARED_UART_MAGIC, 4)
#define TIO_GET_BT_WAKE_STATE	_IO(BCM_SHARED_UART_MAGIC, 5)

/* BT may not be ready to sleep, these parameters configure retries */
#define TX_RETRY_INTERVAL 5
#define MAX_SLEEP_RETRIES 5

struct bluedroid_pm_data {
	int gpio_reset;
	int gpio_shutdown;
	int host_wake;
	int ext_wake;
	int is_blocked;
	unsigned host_wake_irq;
	int retries;
	struct regulator *vdd_3v3;
	struct regulator *vdd_1v8;
	struct rfkill *rfkill;
	struct wake_lock wake_lock;
	struct device *dev;
	struct delayed_work retry_work;
};

static struct tty_ldisc_ops bluedroid_pm_ldisc_ops;

static void bluedroid_pm_free_res(struct bluedroid_pm_data *bluedroid_pm);

static irqreturn_t bluedroid_pm_hostwake_isr(int irq, void *dev_id)
{
	/* This handler is empty, but allows us to register with pm_suspend */
	return IRQ_HANDLED;
}

/**
 * Handles bluedroid_pm retries
 * @param data: bluedroid_pm delayed work structure.
 */
static void bluedroid_pm_work(struct work_struct *work)
{
	struct bluedroid_pm_data *bluedroid_pm =
		container_of(work, struct bluedroid_pm_data, retry_work.work);

	if (!bluedroid_pm)
		return;

	bluedroid_pm->retries = bluedroid_pm->retries + 1;

	if (bluedroid_pm->retries >= MAX_SLEEP_RETRIES)
		dev_err(bluedroid_pm->dev, "Couldn't sleep after %d tries",
			bluedroid_pm->retries);

	if (!gpio_get_value_cansleep(bluedroid_pm->host_wake)) {
		/* BT can sleep */
		dev_dbg(bluedroid_pm->dev, "Tx and Rx are idle, BT sleeping");
		gpio_set_value_cansleep(bluedroid_pm->ext_wake, 0);
		wake_unlock(&bluedroid_pm->wake_lock);
	} else {
		/* Try again later */
		dev_dbg(bluedroid_pm->dev, "Rx is busy, try again later");
		schedule_delayed_work(&bluedroid_pm->retry_work,
			(TX_RETRY_INTERVAL * HZ));
	}
}

static int bluedroid_pm_tty_ioctl(struct tty_struct *tty, struct file *file,
				unsigned int cmd, unsigned long arg)
{
	struct bluedroid_pm_data *bluedroid_pm;

	if (!tty || tty->magic != TTY_MAGIC)
		return -ENODEV;

	bluedroid_pm = tty->driver_data;
	if (!bluedroid_pm)
		return -ENODEV;

	switch (cmd) {
	case TIO_ASSERT_BT_WAKE:
		pr_err("TIO_ASSERT_BT_WAKE\n");
		gpio_set_value(bluedroid_pm->ext_wake, 1);
		wake_lock(&bluedroid_pm->wake_lock);
		cancel_delayed_work_sync(&bluedroid_pm->retry_work);
		return 0;
		break;

	case TIO_DEASSERT_BT_WAKE:
		pr_err("TIO_DEASSERT_BT_WAKE\n");
		bluedroid_pm->retries = 0;
		schedule_delayed_work(&bluedroid_pm->retry_work, 0);
		return 0;
		break;

	case TIO_GET_BT_WAKE_STATE:
		pr_err("TIO_GET_BT_WAKE_STATE\n");
		return gpio_get_value(bluedroid_pm->ext_wake);
		break;
	default:
		return n_tty_ioctl_helper(tty, file, cmd, arg);

	}
}

static int bluedroid_pm_tty_init(void)
{
	int err;

	/* Inherit the N_TTY's ops */
	n_tty_inherit_ops(&bluedroid_pm_ldisc_ops);

	bluedroid_pm_ldisc_ops.owner = THIS_MODULE;
	bluedroid_pm_ldisc_ops.name = "bluedroid_pm_tty";
	bluedroid_pm_ldisc_ops.ioctl = bluedroid_pm_tty_ioctl;

	err = tty_register_ldisc(N_BRCM_HCI, &bluedroid_pm_ldisc_ops);
	if (err)
		pr_err("can't register N_BRCM_HCI line discipline\n");
	else
		pr_info("N_BRCM_HCI line discipline registered\n");

	return err;
}

static void bluedroid_pm_tty_cleanup(void)
{
	int err;

	err = tty_unregister_ldisc(N_BRCM_HCI);
	if (err)
		pr_err("can't unregister N_BRCM_HCI line discipline\n");
	else
		pr_info("N_BRCM_HCI line discipline removed\n");
}

static int bluedroid_pm_rfkill_set_power(void *data, bool blocked)
{
	struct bluedroid_pm_data *bluedroid_pm = data;
	/*
	 * check if BT gpio_shutdown line status and current request are same.
	 * If same, then return, else perform requested operation.
	 */
	if (gpio_get_value(bluedroid_pm->gpio_shutdown) == !blocked)
		return 0;

	if (blocked) {
		if (gpio_is_valid(bluedroid_pm->gpio_shutdown))
			gpio_set_value_cansleep(bluedroid_pm->gpio_shutdown, 0);
		if (gpio_is_valid(bluedroid_pm->gpio_reset))
			gpio_set_value_cansleep(bluedroid_pm->gpio_reset, 0);
		if (!IS_ERR(bluedroid_pm->vdd_3v3))
			regulator_disable(bluedroid_pm->vdd_3v3);
		if (!IS_ERR(bluedroid_pm->vdd_1v8))
			regulator_disable(bluedroid_pm->vdd_1v8);
		if (gpio_is_valid(bluedroid_pm->ext_wake))
			wake_unlock(&bluedroid_pm->wake_lock);
	} else {
		int ret = 0, ret2 = 0;
		if (!IS_ERR(bluedroid_pm->vdd_3v3))
			ret = regulator_enable(bluedroid_pm->vdd_3v3);
		if (!IS_ERR(bluedroid_pm->vdd_1v8))
			ret2 = regulator_enable(bluedroid_pm->vdd_1v8);
		if (gpio_is_valid(bluedroid_pm->gpio_shutdown))
			gpio_set_value(bluedroid_pm->gpio_shutdown, 1);
		if (gpio_is_valid(bluedroid_pm->gpio_reset))
			gpio_set_value(bluedroid_pm->gpio_reset, 1);
		if (ret)
			return ret;
		if (ret2)
			return ret2;
	}
	bluedroid_pm->is_blocked = blocked;

	return 0;
}

static const struct rfkill_ops bluedroid_pm_rfkill_ops = {
	.set_block = bluedroid_pm_rfkill_set_power,
};

static const struct of_device_id bluedroid_match[] = {
	{ .compatible = "bcm,bt-bcm4354", .data = "bluedroid_pm" },
	{}
};
MODULE_DEVICE_TABLE(of, bluedroid_match);

static int bluedroid_pm_probe(struct platform_device *pdev)
{
	static struct bluedroid_pm_data *bluedroid_pm;
	struct rfkill *rfkill;
	const struct of_device_id *match;
	struct device_node *np;
	int ret;
	bool enable = false;  /* off */

	match = of_match_device(bluedroid_match, &pdev->dev);
	if (!match)
		return -EINVAL;

	bluedroid_pm = kzalloc(sizeof(*bluedroid_pm), GFP_KERNEL);
	if (!bluedroid_pm)
		return -ENOMEM;

	np = (&pdev->dev)->of_node;

	bluedroid_pm->dev = &pdev->dev;

	bluedroid_pm->vdd_3v3 = regulator_get(&pdev->dev, "avdd");
	if (IS_ERR(bluedroid_pm->vdd_3v3))
		dev_warn(bluedroid_pm->dev, "regulator avdd not available\n");

	bluedroid_pm->vdd_1v8 = regulator_get(&pdev->dev, "dvdd");
	if (IS_ERR(bluedroid_pm->vdd_1v8))
		dev_warn(bluedroid_pm->dev, "regulator dvdd not available\n");

	bluedroid_pm->gpio_reset = of_get_named_gpio(np, "bt_reset_on", 0);
	if (gpio_is_valid(bluedroid_pm->gpio_reset)) {
		if (gpio_request(bluedroid_pm->gpio_reset, "reset_gpio")) {
			dev_err(bluedroid_pm->dev,
				"Failed to get reset gpio\n");
			goto free_res;
		}
		gpio_direction_output(bluedroid_pm->gpio_reset, enable);
	} else {
		dev_dbg(bluedroid_pm->dev, "Reset gpio not registered.\n");
	}

	bluedroid_pm->gpio_shutdown = of_get_named_gpio(np, "bt_reg_on", 0);
	if (gpio_is_valid(bluedroid_pm->gpio_shutdown)) {
		if (gpio_request(bluedroid_pm->gpio_shutdown,
				"shutdown_gpio")) {
			dev_err(bluedroid_pm->dev,
				"Failed to get shutdown gpio\n");
			goto free_res;
		}
		gpio_direction_output(bluedroid_pm->gpio_shutdown, enable);
	} else {
		dev_dbg(bluedroid_pm->dev, "shutdown gpio not registered\n");
	}

	/*
	 * make sure at-least one of the GPIO or regulators avaiable to
	 * register with rfkill is defined
	 */
	if (gpio_is_valid(bluedroid_pm->gpio_reset) ||
			gpio_is_valid(bluedroid_pm->gpio_shutdown) ||
			!IS_ERR(bluedroid_pm->vdd_1v8) ||
			!IS_ERR(bluedroid_pm->vdd_3v3)) {
		rfkill = rfkill_alloc(match->data, &pdev->dev,
				RFKILL_TYPE_BLUETOOTH, &bluedroid_pm_rfkill_ops,
				bluedroid_pm);

		if (unlikely(!rfkill))
			goto free_res;

		bluedroid_pm->is_blocked = !enable;
		rfkill_set_states(rfkill, bluedroid_pm->is_blocked, false);

		ret = rfkill_register(rfkill);

		if (unlikely(ret)) {
			rfkill_destroy(rfkill);
			kfree(rfkill);
			goto free_res;
		}
		bluedroid_pm->rfkill = rfkill;
	}

	bluedroid_pm->host_wake = of_get_named_gpio(np, "bt_host_wake", 0);
	if (gpio_is_valid(bluedroid_pm->host_wake)) {
		if (gpio_request(bluedroid_pm->host_wake, "bt_host_wake")) {
			dev_err(bluedroid_pm->dev,
				"Failed to get host_wake gpio\n");
			goto free_res;
		}
		/* configure host_wake as input */
		gpio_direction_input(bluedroid_pm->host_wake);

		dev_dbg(bluedroid_pm->dev, "found host_wake irq\n");
		bluedroid_pm->host_wake_irq =
			gpio_to_irq(bluedroid_pm->host_wake);
		ret = request_irq(bluedroid_pm->host_wake_irq,
					bluedroid_pm_hostwake_isr,
					IRQF_TRIGGER_RISING,
					"bluetooth hostwake", bluedroid_pm);
		if (ret) {
			dev_err(bluedroid_pm->dev,
				"Failed to get host_wake irq\n");
			goto free_res;
		}
	} else {
		dev_dbg(bluedroid_pm->dev, "host_wake not registered\n");
	}

	bluedroid_pm->ext_wake = of_get_named_gpio(np, "bt_ext_wake", 0);
	if (gpio_is_valid(bluedroid_pm->ext_wake)) {
		if (gpio_request(bluedroid_pm->ext_wake, "bt_ext_wake")) {
			dev_err(bluedroid_pm->dev,
				"Failed to get ext_wake gpio\n");
			goto free_res;
		}
		/* configure ext_wake as output mode*/
		gpio_direction_output(bluedroid_pm->ext_wake, 1);
		/* initialize wake lock */
		wake_lock_init(&bluedroid_pm->wake_lock, WAKE_LOCK_SUSPEND,
								"bluedroid_pm");
		/* Initialize work queue */
		INIT_DELAYED_WORK(&bluedroid_pm->retry_work, bluedroid_pm_work);
	} else {
		dev_dbg(bluedroid_pm->dev, "gpio_ext_wake not registered\n");
	}

	ret = bluedroid_pm_tty_init();
	if (ret) {
		dev_err(bluedroid_pm->dev, "tty_init failed");
		goto free_res;
	}


	platform_set_drvdata(pdev, bluedroid_pm);
	dev_dbg(bluedroid_pm->dev, "driver successfully registered");
	return 0;

free_res:
	bluedroid_pm_free_res(bluedroid_pm);
	return -ENODEV;
}

static void bluedroid_pm_free_res(struct bluedroid_pm_data *bluedroid_pm)
{
	if (!IS_ERR(bluedroid_pm->vdd_3v3))
		regulator_put(bluedroid_pm->vdd_3v3);
	if (!IS_ERR(bluedroid_pm->vdd_1v8))
		regulator_put(bluedroid_pm->vdd_1v8);
	if (gpio_is_valid(bluedroid_pm->gpio_shutdown))
		gpio_free(bluedroid_pm->gpio_shutdown);
	if (gpio_is_valid(bluedroid_pm->gpio_reset))
		gpio_free(bluedroid_pm->gpio_reset);
	if (gpio_is_valid(bluedroid_pm->ext_wake)) {
		wake_lock_destroy(&bluedroid_pm->wake_lock);
		gpio_free(bluedroid_pm->ext_wake);
		cancel_delayed_work_sync(&bluedroid_pm->retry_work);
	}
	if (gpio_is_valid(bluedroid_pm->host_wake)) {
		gpio_free(bluedroid_pm->host_wake);
		free_irq(bluedroid_pm->host_wake_irq, NULL);
	}
	if (bluedroid_pm->rfkill) {
		rfkill_unregister(bluedroid_pm->rfkill);
		rfkill_destroy(bluedroid_pm->rfkill);
		kfree(bluedroid_pm->rfkill);
	}
	bluedroid_pm_tty_cleanup();
	kfree(bluedroid_pm);
}

static int bluedroid_pm_remove(struct platform_device *pdev)
{
	struct bluedroid_pm_data *bluedroid_pm = platform_get_drvdata(pdev);

	bluedroid_pm_free_res(bluedroid_pm);
	return 0;
}

static int bluedroid_pm_suspend(struct device *dev)
{
	struct platform_device *pdev = to_platform_device(dev);
	struct bluedroid_pm_data *bluedroid_pm = platform_get_drvdata(pdev);
	if (bluedroid_pm->host_wake && !bluedroid_pm->is_blocked)
		enable_irq_wake(bluedroid_pm->host_wake_irq);

	return 0;
}

static int bluedroid_pm_resume(struct device *dev)
{
	struct platform_device *pdev = to_platform_device(dev);
	struct bluedroid_pm_data *bluedroid_pm = platform_get_drvdata(pdev);
	if (bluedroid_pm->host_wake && !bluedroid_pm->is_blocked)
		disable_irq_wake(bluedroid_pm->host_wake_irq);

	return 0;
}

static const struct dev_pm_ops bluedroid_pm_ops = {
	.suspend = bluedroid_pm_suspend,
	.resume = bluedroid_pm_resume,
};

static struct platform_driver bluedroid_pm_driver = {
	.probe = bluedroid_pm_probe,
	.remove = bluedroid_pm_remove,
	.driver = {
		.name = "bluedroid_pm",
		.pm = &bluedroid_pm_ops,
		.of_match_table = bluedroid_match,
	},
};

module_platform_driver(bluedroid_pm_driver);

MODULE_ALIAS_LDISC(N_BRCM_HCI);
MODULE_DESCRIPTION("bluedroid PM");
MODULE_AUTHOR("NVIDIA");
MODULE_LICENSE("GPL");
