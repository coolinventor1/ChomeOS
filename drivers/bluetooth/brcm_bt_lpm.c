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
 
 #define pr_fmt(fmt)	"Bluetooth: %s: " fmt, __func__

#include <linux/module.h>
#include <linux/errno.h>
#include <linux/spinlock.h>
#include <linux/timer.h>
#include <linux/version.h>
#include <linux/platform_device.h>
#include <linux/gpio.h>
#include <linux/of_gpio.h>
#include <linux/serial_core.h>
#include <net/bluetooth/bluetooth.h>

/*
 * Defines
 */

#define VERSION		"1.0"
#define LPM_TIMER_DELAY_PERIOD 2 /* in sec */
#define BRCM_BT_LPM_DEBUG

#ifdef BRCM_BT_LPM_DEBUG
#undef BT_DBG
#define BT_DBG(fmt, ...)	bt_err(fmt "\n", ##__VA_ARGS__)
#undef BT_INFO
#define BT_INFO(fmt, ...)	bt_err(fmt "\n", ##__VA_ARGS__)
#endif

typedef struct _t_brcm_lpm_cb {
	unsigned host_wake;
	unsigned dev_wake;

	struct hrtimer lpm_timer;
	ktime_t lpm_delay;
	struct uart_port *uport;
} t_brcm_lpm_cb;

static t_brcm_lpm_cb *p_lpm_data;

static enum hrtimer_restart enter_lpm(struct hrtimer *timer)
{
	unsigned long flags;
	spin_lock_irqsave(&p_lpm_data->uport->lock, flags);
	gpio_set_value(p_lpm_data->dev_wake, 0);
	spin_unlock_irqrestore(&p_lpm_data->uport->lock, flags);
    BT_DBG("enter_lpm() toggled dev_wake to 0");

	return HRTIMER_NORESTART;
}

void brcm_bt_lpm_wake_locked(struct uart_port *uport)
{
	unsigned long flags;
	p_lpm_data->uport = uport;
    BT_DBG("bbrcm_bt_lpm_wake_device_locked");

	hrtimer_try_to_cancel(&p_lpm_data->lpm_timer);
	spin_lock_irqsave(&p_lpm_data->uport->lock, flags);
	gpio_set_value(p_lpm_data->dev_wake, 1);
	spin_lock_irqsave(&p_lpm_data->uport->lock, flags);
	hrtimer_start(&p_lpm_data->lpm_timer, p_lpm_data->lpm_delay,
		HRTIMER_MODE_REL);
}

EXPORT_SYMBOL(brcm_bt_lpm_wake_locked);

static int brcm_bluetooth_probe(struct platform_device *pdev)
{
	int tmp;
	struct device_node *np = pdev->dev.of_node;
    BT_DBG("brcm_bluetooth_probe()");

	p_lpm_data = kzalloc(sizeof(t_brcm_lpm_cb *), GFP_KERNEL);
	if (!p_lpm_data)
		return -ENOMEM;

	if (np)
    {
		tmp = of_get_named_gpio(np, "bt_host_wake", 0);
		if (tmp < 0)
        {
			BT_ERR("couldn't find host_wake gpio");
		}
        else
		    p_lpm_data->host_wake = tmp;

		tmp = of_get_named_gpio(np, "bt_dev_wake", 0);
		if (tmp > 0)
			p_lpm_data->dev_wake = tmp;
	}
	else
	{
		BT_ERR("couldn't find host_wake gpio");
		return -ENODEV;
	}
	

    BT_DBG("bt_dev_wake:%d bt_host_wake:%d", p_lpm_data->host_wake, p_lpm_data->dev_wake);

	gpio_direction_output(p_lpm_data->dev_wake, 0);
	/* TODO : Add support for Host wake IRQ here */
	/*gpio_direction_input(p_lpm_data->host_wake);*/

	hrtimer_init(&p_lpm_data->lpm_timer, CLOCK_MONOTONIC, HRTIMER_MODE_REL);
	p_lpm_data->lpm_delay = ktime_set(LPM_TIMER_DELAY_PERIOD, 0);
	p_lpm_data->lpm_timer.function = enter_lpm;
   return 0;
}

static int brcm_bluetooth_remove(struct platform_device *pdev)
{
	gpio_free(p_lpm_data->host_wake);
	gpio_free(p_lpm_data->dev_wake);
	kfree(p_lpm_data);
	return 0;
}

int brcm_bluetooth_resume(struct platform_device *pdev)
{
	/* TODO : Once Host wake is added, wake up UART from suspend state */
	return 0;
}

int brcm_bluetooth_suspend(struct platform_device *pdev, pm_message_t state)
{
	return 0;
}

static struct of_device_id brcm_bt_lpm_match_table[] =
{
	{ .compatible = "bcm,lpm" },
	{}
};
static struct platform_driver brcm_bluetooth_platform_driver =
{
	.probe = brcm_bluetooth_probe,
	.remove = brcm_bluetooth_remove,
	.suspend = brcm_bluetooth_suspend,
	.resume = brcm_bluetooth_resume,
	.driver = {
		.name = "brcm_bluetooth_lpm",
		.owner = THIS_MODULE,
		.of_match_table = brcm_bt_lpm_match_table,
	},
};

static int __init brcm_bluetooth_init(void)
{
	return platform_driver_register(&brcm_bluetooth_platform_driver);
}

static void __exit brcm_bluetooth_exit(void)
{
	platform_driver_unregister(&brcm_bluetooth_platform_driver);
}


module_init(brcm_bluetooth_init);
module_exit(brcm_bluetooth_exit);

MODULE_DESCRIPTION("BRCM Bluetooth Sleep Mode Driver ver %s " VERSION);
MODULE_AUTHOR("Syed Ibrahim Moosa (Broadcom Corporation)");
MODULE_LICENSE("GPL");
