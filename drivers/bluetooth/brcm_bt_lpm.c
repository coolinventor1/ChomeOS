/*
 * Broadcom LPM (Low Power Management) driver - Control via GPIO
 *
 * Copyright (C) 2015 Broadcom Corporation.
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
 */

#include <linux/module.h>
#include <linux/errno.h>
#include <linux/spinlock.h>
#include <linux/timer.h>
#include <linux/version.h>
#include <linux/gpio/consumer.h>
#include <linux/of_gpio.h>
#include <linux/of_platform.h>
#include <net/bluetooth/bluetooth.h>
#include <linux/broadcom/brcm_bt_lpm.h>

/*
 * Defines
 */

#define VERSION		"1.0"
#define LPM_TIMER_DELAY_PERIOD 2 /* in sec */
#define BRCM_BT_LPM_DEBUG

#define POLARITY_LOW  0
#define POLARITY_HIGH 1

#ifdef BRCM_BT_LPM_DEBUG
#undef BT_DBG
#define BT_DBG(fmt, ...)	printk(KERN_ERR fmt "\n", ##__VA_ARGS__)
#undef BT_INFO
#define BT_INFO(fmt, ...)	printk(KERN_ERR fmt "\n", ##__VA_ARGS__)
#else
#undef BT_DBG
#define BT_DBG(fmt, ...)	printk(KERN_DEBUG fmt "\n", ##__VA_ARGS__)
#undef BT_INFO
#define BT_INFO(fmt, ...)	printk(KERN_DEBUG fmt "\n", ##__VA_ARGS__)
#endif

struct brcm_lpm_cb {
	struct gpio_desc *host_wake_gpio;
	struct gpio_desc *dev_wake_gpio;
	int host_wake_irq, host_wake_polarity;
	struct wakeup_source *host_wake_ws;

	struct hrtimer lpm_timer;
	ktime_t lpm_delay;
	struct uart_port *uport;
	spinlock_t lpm_lock, lpm_irq_lock;

	wake_host_device wake_cb;
};

static struct brcm_lpm_cb *p_lpm_data;

static struct of_device_id brcm_bt_lpm_match_table[] = {
	{ .compatible = "bcm,lpm" },
	{}
};

static irqreturn_t brcm_bt_lpm_wake_isr(int irq, void *dev)
{
	unsigned int host_wake;
	unsigned long flags;
	struct brcm_lpm_cb *p_data = (struct brcm_lpm_cb *) dev;

	if (p_data == NULL) {
		BT_ERR("brcm_bt_lpm_wake_isr() data s null");
		return IRQ_HANDLED;
	}
	if (p_data->wake_cb == NULL) {
		BT_ERR("brcm_bt_lpm_wake_isr() wake callback not yet registered");
		return IRQ_HANDLED;
	}
	spin_lock_irqsave(&p_data->lpm_irq_lock, flags);
	host_wake = gpiod_get_value(p_data->host_wake_gpio);
	BT_DBG("brcm_bt_lpm_wake_isr() host_wake:%d polarity:%d",
		host_wake, p_data->host_wake_polarity);
	if (p_data->wake_cb)
		(*p_data->wake_cb)(host_wake, p_data->host_wake_polarity, \
			p_data->host_wake_ws);
	spin_unlock_irqrestore(&p_data->lpm_irq_lock, flags);

	return IRQ_HANDLED;
}

static enum hrtimer_restart enter_lpm(struct hrtimer *timer)
{
	unsigned long flags;
	spin_lock_irqsave(&p_lpm_data->lpm_lock, flags);
	gpiod_set_value(p_lpm_data->dev_wake_gpio, 0);
	spin_unlock_irqrestore(&p_lpm_data->lpm_lock, flags);
	BT_DBG("enter_lpm() toggled dev_wake to 0");

	return HRTIMER_NORESTART;
}

void brcm_bt_lpm_wake_locked(struct uart_port *uport)
{
	unsigned long flags;
	p_lpm_data->uport = uport;

	hrtimer_try_to_cancel(&p_lpm_data->lpm_timer);
	spin_lock_irqsave(&p_lpm_data->lpm_lock, flags);
	gpiod_set_value(p_lpm_data->dev_wake_gpio, 1);
	spin_unlock_irqrestore(&p_lpm_data->lpm_lock, flags);
	hrtimer_start(&p_lpm_data->lpm_timer, p_lpm_data->lpm_delay,
		HRTIMER_MODE_REL);
}

MODULE_DEVICE_TABLE(of, brcm_bt_lpm_match_table);

static int brcm_bluetooth_probe(struct platform_device *pdev)
{
	int err, ret, tmp_dev_wake, tmp_host_wake;
	const struct of_device_id *id;
	struct device_node *np = pdev->dev.of_node;
	BT_DBG("brcm_bluetooth_probe()");

	p_lpm_data = devm_kzalloc(&pdev->dev,
		sizeof(struct brcm_lpm_cb *), GFP_KERNEL);
	if (!p_lpm_data)
		return -ENOMEM;

	p_lpm_data->dev_wake_gpio = devm_kzalloc(&pdev->dev,
		sizeof(struct gpio_desc *), GFP_KERNEL);
	if (!p_lpm_data->dev_wake_gpio)
		return -ENOMEM;

	p_lpm_data->host_wake_gpio = devm_kzalloc(&pdev->dev,
		sizeof(struct gpio_desc *), GFP_KERNEL);
	if (!p_lpm_data->dev_wake_gpio)
		return -ENOMEM;

	p_lpm_data->host_wake_ws = devm_kzalloc(&pdev->dev,
		sizeof(struct wakeup_source *), GFP_KERNEL);
	if (!p_lpm_data->host_wake_ws)
		return -ENOMEM;

	if (np) {
		id = of_match_node(brcm_bt_lpm_match_table, np);
		if (!id) {
			BT_ERR("couldn't find BRCM LPM gpio in device tree");
			return -ENODEV;
		}
		tmp_dev_wake = of_get_named_gpio(np, "bt_dev_wake-gpios", 0);
		BT_DBG("bt_dev_wake GPIO : %d", tmp_dev_wake);
		p_lpm_data->dev_wake_gpio = gpiod_get(&pdev->dev, "bt_dev_wake");
		if (IS_ERR(p_lpm_data->dev_wake_gpio)) {
			err = PTR_ERR(p_lpm_data->dev_wake_gpio);
			if (err != -ENOENT) {
				dev_err(&pdev->dev, "failed to request bt_dev_wake GPIO: %d\n",
					err);
				return err;
			}
			p_lpm_data->dev_wake_gpio = NULL;
		} else {
			/* configure host_wake as input */
			err = gpiod_direction_output(p_lpm_data->dev_wake_gpio, 0);
			if (err < 0) {
				dev_err(&pdev->dev, "failed to setup dev_wake GPIO: %d\n", err);
				return err;
			}
		}
		tmp_host_wake = of_get_named_gpio(np, "bt_host_wake-gpios", 0);
		BT_DBG("bt_host_wake GPIO : %d", tmp_host_wake);
		p_lpm_data->host_wake_gpio = gpiod_get(&pdev->dev, "bt_host_wake");
		if (IS_ERR(p_lpm_data->host_wake_gpio)) {
			err = PTR_ERR(p_lpm_data->host_wake_gpio);
			if (err != -ENOENT) {
				dev_err(&pdev->dev,
					"failed to request bt_host_wake GPIO: %d\n", err);
				return err;
			}
			p_lpm_data->host_wake_gpio = NULL;
		} else {
			p_lpm_data->host_wake_polarity =
				(gpiod_is_active_low(p_lpm_data->host_wake_gpio) == 1) ? 0 : 1;
			/* configure host_wake as input */
			err = gpiod_direction_input(p_lpm_data->host_wake_gpio);
			if (err < 0) {
				dev_err(&pdev->dev, "failed to setup host_wake GPIO: %d\n", err);
				return err;
			}
			p_lpm_data->host_wake_irq = gpiod_to_irq(p_lpm_data->host_wake_gpio);
			if (p_lpm_data->host_wake_irq < 0) {
				dev_err(&pdev->dev, "Unable to setup HOST_WAKE IRQ: %d\n", err);
				p_lpm_data->host_wake_irq = -1;
				return err;
			}
			ret = request_irq(p_lpm_data->host_wake_irq,
				brcm_bt_lpm_wake_isr,
				(IRQF_TRIGGER_RISING|IRQF_TRIGGER_FALLING|IRQF_NO_SUSPEND),
				"bt_host_wake", p_lpm_data);
			if (ret < 0)
				dev_err(&pdev->dev,
					"failed to configure bt_host_wake IRQ: %d", err);
			BT_DBG("bt_host_wake IRQ : %d", p_lpm_data->host_wake_irq);
		}
	} else {
		BT_ERR("couldn't find host_wake gpio");
		return -ENODEV;
	}

#ifdef BRCM_BT_LPM_DEBUG
	gpiod_export(p_lpm_data->host_wake_gpio, false);
	gpiod_export(p_lpm_data->dev_wake_gpio, false);
	BT_DBG("bt_dev_wake:%d bt_host_wake:%d", gpiod_get_value(p_lpm_data->host_wake_gpio),
		gpiod_get_value(p_lpm_data->dev_wake_gpio));
#endif

	spin_lock_init(&p_lpm_data->lpm_lock);
	spin_lock_init(&p_lpm_data->lpm_irq_lock);

	p_lpm_data->host_wake_ws = wakeup_source_register("bcm-bt-lpm-host-wake");

	hrtimer_init(&p_lpm_data->lpm_timer, CLOCK_MONOTONIC, HRTIMER_MODE_REL);
	p_lpm_data->lpm_delay = ktime_set(LPM_TIMER_DELAY_PERIOD, 0);
	p_lpm_data->lpm_timer.function = enter_lpm;

	p_lpm_data->wake_cb = brcm_bt_lpm_register_driver(brcm_bt_lpm_wake_locked);
	return 0;
}

static int brcm_bluetooth_remove(struct platform_device *pdev)
{
	wakeup_source_unregister(p_lpm_data->host_wake_ws);
	return 0;
}

int brcm_bluetooth_resume(struct platform_device *pdev)
{
	unsigned int host_wake;
	unsigned long flags;
	BT_DBG("brcm_bluetooth_resume()");
	spin_lock_irqsave(&p_lpm_data->lpm_irq_lock, flags);
	host_wake = gpiod_get_value(p_lpm_data->host_wake_gpio);
	if (host_wake == p_lpm_data->host_wake_polarity) {
		BT_DBG("brcm_bluetooth_resume() Waking UART on resume"
			" as host_wake is asserted");
		if (p_lpm_data->wake_cb) {
			(*p_lpm_data->wake_cb)(host_wake, p_lpm_data->host_wake_polarity,
				p_lpm_data->host_wake_ws);
		}
	}
	spin_unlock_irqrestore(&p_lpm_data->lpm_irq_lock, flags);
	return 0;
}

int brcm_bluetooth_suspend(struct platform_device *pdev, pm_message_t state)
{
	BT_DBG("brcm_bluetooth_suspend()");
	return 0;
}

static SIMPLE_DEV_PM_OPS(brcm_bt_lpm, brcm_bluetooth_suspend,
		brcm_bluetooth_resume);

static struct platform_driver brcm_bluetooth_platform_driver = {
	.probe = brcm_bluetooth_probe,
	.remove = brcm_bluetooth_remove,
	.driver = {
		.name = "brcm_bluetooth_lpm",
		.of_match_table = of_match_ptr(brcm_bt_lpm_match_table),
	},
};

module_platform_driver(brcm_bluetooth_platform_driver);
MODULE_DESCRIPTION("Broadcom Bluetooth Sleep Mode Driver ver %s " VERSION);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Syed Ibrahim Moosa (Broadcom Corporation)");

