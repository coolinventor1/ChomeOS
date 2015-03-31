/*
 *  Copyright (C) 2015, Imagnination Technologies <www.imgtec.org>
 *  Driver for BQ24617 standalone chargers chip
 *
 *  This program is free software; you can redistribute it and/or modify it
 *  under  the terms of the GNU General  Public License as published by the
 *  Free Software Foundation;  either version 2 of the License, or (at your
 *  option) any later version.
 *
 *  You should have received a copy of the GNU General Public License along
 *  with this program; if not, write to the Free Software Foundation, Inc.,
 *  675 Mass Ave, Cambridge, MA 02139, USA.
 *
 */

#include <linux/power_supply.h>
#include <linux/types.h>
#include <linux/device.h>
#include <linux/gpio.h>
#include <linux/init.h>
#include <linux/interrupt.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/slab.h>
#include <linux/of_gpio.h>
#include <linux/timer.h>
#include <linux/jiffies.h>

struct bq24617_charger_config {
	const char *name;
	int stat1_gpio;
	int stat2_gpio;
};

struct bq24617_charger {
	const struct bq24617_charger_config *config;

	unsigned int stat1_irq;
	unsigned int stat2_irq;
	int charger_status;
	int dc_supply_online;

	int debounce_interval;
	struct timer_list read_delay_timer;
	struct power_supply charger;
};

static inline struct bq24617_charger *psy_to_bq24617_charger
	(struct power_supply *psy)
{
	return container_of(psy, struct bq24617_charger, charger);
}

/*STAT1 and STAT2 lines are open drain active low lines*/
/*Hence;*/
/*ON = 0 (gpio pin level) */
/*OFF= 1 (gpio pin level) */
/*------------------------------------------------*/
/* DC Online  |  STAT1  |  STAT2  |  CHG_STATUS   */
/*------------------------------------------------*/
/*  Plugged       0         0        NOT_CHARGING */
/*  Plugged       0         1        CHARGING     */
/*  Plugged       1         0	     FULL         */
/*  Plugged       1         1        UNKNOWN      */
/*------------------------------------------------*/
/*  Unplugged     0         0        NOT_CHARGING */
/*  Unplugged     0         1        NOT_CHARGING */
/*  Unplugged     1         0        NOT_CHARGING */
/*  Unplugged     1         1        NOT_CHARGING */
/*------------------------------------------------*/
static int get_chg_status(int stat1_pin, int stat2_pin, int dc_supply_online)
{
	if (dc_supply_online) {
		if ((stat1_pin == 0) && (stat2_pin == 1))
			return POWER_SUPPLY_STATUS_CHARGING;
		else if ((stat1_pin == 1) && (stat2_pin == 0))
			return POWER_SUPPLY_STATUS_FULL;
		else if ((stat1_pin == 1) && (stat2_pin == 1))
			return POWER_SUPPLY_STATUS_UNKNOWN;
	}
	return POWER_SUPPLY_STATUS_NOT_CHARGING;
}

static void external_power_changed_callback(struct power_supply *psy)
{
	struct bq24617_charger *bq_charger = psy_to_bq24617_charger(psy);

	bq_charger->dc_supply_online = power_supply_am_i_supplied(psy);
	mod_timer(&bq_charger->read_delay_timer,
		jiffies + bq_charger->debounce_interval);
}

static irqreturn_t bq24617_charger_irq(int irq, void *devid)
{
	struct power_supply *charger = devid;
	struct bq24617_charger *bq_charger = psy_to_bq24617_charger(charger);

	mod_timer(&bq_charger->read_delay_timer,
		jiffies + bq_charger->debounce_interval);
	return IRQ_HANDLED;
}

static void read_delay_timer_callback(unsigned long data)
{
	struct bq24617_charger *bq_charger = (struct bq24617_charger *) data;
	int stat1_pin = !!gpio_get_value(bq_charger->config->stat1_gpio);
	int stat2_pin = !!gpio_get_value(bq_charger->config->stat2_gpio);
	int curr_charger_status = bq_charger->charger_status;

	bq_charger->charger_status = get_chg_status(stat1_pin, stat2_pin,
		bq_charger->dc_supply_online);

	if (curr_charger_status != bq_charger->charger_status) {
		dev_info(bq_charger->charger.dev,
		"online:[%d], stat1:[%d], stat2:[%d], charger status:[%d]\n",
		bq_charger->dc_supply_online, stat1_pin, stat2_pin,
		bq_charger->charger_status);
		power_supply_changed(&bq_charger->charger);
	}
}

static enum power_supply_property bq24617_charger_properties[] = {
	POWER_SUPPLY_PROP_ONLINE,
	POWER_SUPPLY_PROP_STATUS,
};

static int bq24617_charger_get_property(struct power_supply *psy,
	enum power_supply_property psp, union power_supply_propval *val)
{
	struct bq24617_charger *bq_charger = psy_to_bq24617_charger(psy);

	switch (psp) {
	case POWER_SUPPLY_PROP_ONLINE:
		val->intval = bq_charger->dc_supply_online;
		break;
	case POWER_SUPPLY_PROP_STATUS:
		val->intval = bq_charger->charger_status;
		break;
	default:
		return -EINVAL;
	}

	return 0;
}

static struct bq24617_charger_config *bq_charger_parse_dt(struct device *dev)
{
	struct device_node *np = dev->of_node;
	struct bq24617_charger_config *config;
	int ret;

	if (!np)
		return ERR_PTR(-ENOENT);

	config = devm_kzalloc(dev, sizeof(*config), GFP_KERNEL);
	if (!config)
		return ERR_PTR(-ENOMEM);

	config->name = np->name;

	ret = of_property_read_u32(np, "stat1-gpio", &config->stat1_gpio);
	if (ret < 0)
		return ERR_PTR(config->stat1_gpio);

	ret = of_property_read_u32(np, "stat2-gpio", &config->stat2_gpio);
	if (ret < 0)
		return ERR_PTR(config->stat2_gpio);

	return config;
}

static int setup_gpio(struct platform_device *pdev,
	struct power_supply *charger, int gpio)
{
	int ret;
	int irq;

	ret = gpio_request(gpio, dev_name(&pdev->dev));
	if (ret) {
		dev_err(&pdev->dev, "Failed to request gpio pin: %d\n", ret);
		return ret;
	}

	ret = gpio_direction_input(gpio);
	if (ret) {
		dev_err(&pdev->dev, "Failed to set gpio to input: %d\n", ret);
		return ret;
	}

	irq = gpio_to_irq(gpio);
	if (irq > 0) {
		ret = request_any_context_irq(irq, bq24617_charger_irq,
				IRQF_TRIGGER_RISING | IRQF_TRIGGER_FALLING,
				dev_name(&pdev->dev), charger);

		if (ret < 0) {
			dev_warn(&pdev->dev, "Failed irq request: %d\n", ret);
			return ret;
		}
	}

	return irq;
}

static int bq24617_charger_probe(struct platform_device *pdev)
{
	struct bq24617_charger_config *config;
	struct bq24617_charger *bq_charger;
	struct power_supply *charger;
	int ret;

	config = bq_charger_parse_dt(&pdev->dev);
	if (IS_ERR(config)) {
		ret = PTR_ERR(config);

		if (ret != -EPROBE_DEFER)
			dev_err(&pdev->dev, "No platform data\n");

		return ret;
	}

	if (!gpio_is_valid(config->stat1_gpio) ||
		!gpio_is_valid(config->stat2_gpio)) {
		dev_err(&pdev->dev, "Invalid gpio pin\n");
		return -EINVAL;
	}


	bq_charger = kzalloc(sizeof(*bq_charger), GFP_KERNEL);
	if (!bq_charger)
		return -ENOMEM;

	charger = &bq_charger->charger;
	charger->name = config->name ? config->name : "bq24617-charger";
	charger->type = POWER_SUPPLY_TYPE_MAINS;
	charger->properties = bq24617_charger_properties;
	charger->num_properties = ARRAY_SIZE(bq24617_charger_properties);
	charger->get_property = bq24617_charger_get_property;
	charger->of_node = pdev->dev.of_node;
	charger->external_power_changed = external_power_changed_callback;

	bq_charger->debounce_interval = msecs_to_jiffies(100);

	setup_timer(&bq_charger->read_delay_timer, read_delay_timer_callback,
		(unsigned long)bq_charger);

	ret = power_supply_register(&pdev->dev, charger);
	if (ret < 0) {
		dev_err(&pdev->dev, "Failed to register power supply: %d\n",
			ret);
		goto err_free;
	}

	bq_charger->config = config;

	bq_charger->stat1_irq = setup_gpio(pdev, charger, config->stat1_gpio);
	if (bq_charger->stat1_irq < 0) {
		ret = bq_charger->stat1_irq;
		goto err_free;
	}

	dev_info(&pdev->dev, "STAT1 GPIO: [%d], IRQ:[%d]\n",
		config->stat1_gpio, bq_charger->stat1_irq);


	bq_charger->stat2_irq = setup_gpio(pdev, charger, config->stat2_gpio);
	if (bq_charger->stat2_irq < 0) {
		ret = bq_charger->stat2_irq;
		goto err_free;
	}

	dev_info(&pdev->dev, "STAT2 GPIO: [%d], IRQ:[%d]\n",
		config->stat2_gpio, bq_charger->stat2_irq);


	platform_set_drvdata(pdev, bq_charger);
	device_init_wakeup(&pdev->dev, 1);
	bq_charger->dc_supply_online = power_supply_am_i_supplied(charger);

	mod_timer(&bq_charger->read_delay_timer,
		jiffies + bq_charger->debounce_interval);

	return 0;

err_free:
	if (config->stat1_gpio > 0)
		gpio_free(config->stat1_gpio);

	if (config->stat2_gpio > 0)
		gpio_free(config->stat2_gpio);

	if (bq_charger->stat1_irq > 0)
		free_irq(bq_charger->stat1_irq, &bq_charger->charger);

	if (bq_charger->stat2_irq > 0)
		free_irq(bq_charger->stat2_irq, &bq_charger->charger);

	platform_set_drvdata(pdev, NULL);
	kfree(bq_charger);
	return ret;
}

static int bq24617_charger_remove(struct platform_device *pdev)
{
	struct bq24617_charger *bq24617_charger = platform_get_drvdata(pdev);

	if (bq24617_charger->stat1_irq)
		free_irq(bq24617_charger->stat1_irq, &bq24617_charger->charger);

	if (bq24617_charger->stat2_irq)
		free_irq(bq24617_charger->stat2_irq, &bq24617_charger->charger);


	power_supply_unregister(&bq24617_charger->charger);

	gpio_free(bq24617_charger->config->stat1_gpio);
	gpio_free(bq24617_charger->config->stat2_gpio);

	platform_set_drvdata(pdev, NULL);
	kfree(bq24617_charger);

	return 0;
}

#ifdef CONFIG_PM_SLEEP
static int bq24617_charger_resume(struct device *dev)
{
	struct platform_device *pdev = to_platform_device(dev);
	struct bq24617_charger *bq_charger = platform_get_drvdata(pdev);
	int stat1_pin = !!gpio_get_value(bq_charger->config->stat1_gpio);
	int stat2_pin = !!gpio_get_value(bq_charger->config->stat2_gpio);

	bq_charger->dc_supply_online =
		power_supply_am_i_supplied(&bq_charger->charger);
	bq_charger->charger_status = get_chg_status(stat1_pin, stat2_pin,
		bq_charger->dc_supply_online);

	power_supply_changed(&bq_charger->charger);
	return 0;
}
#endif

static SIMPLE_DEV_PM_OPS(bq24617_charger_pm_ops, NULL, bq24617_charger_resume);

static const struct of_device_id bq24617_charger_match[] = {
	{ .compatible = "bq24617-charger" },
	{ }
};

MODULE_DEVICE_TABLE(of, bq24617_charger_match);

static struct platform_driver bq24617_charger_driver = {
	.probe = bq24617_charger_probe,
	.remove = bq24617_charger_remove,
	.driver = {
		.name = "bq24617-charger",
		.owner = THIS_MODULE,
		.pm = &bq24617_charger_pm_ops,
		.of_match_table = bq24617_charger_match,
	},
};

module_platform_driver(bq24617_charger_driver);

MODULE_AUTHOR("Imagination Technologies <www.imgtec.com>");
MODULE_DESCRIPTION("bq24617 Standalone charger driver");
MODULE_LICENSE("GPL");
MODULE_ALIAS("platform:bq24617-charger");
