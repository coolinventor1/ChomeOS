/*
 * Copyright (c) 2015 MediaTek Inc.
 * Author: Ming Hsiu Tsai <minghsiu.tsai@mediatek.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include <linux/err.h>
#include <linux/gpio.h>
#include <linux/gfp.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_gpio.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>
#include <linux/pm_runtime.h>
#include <linux/slab.h>

#define MTK_WIFI_WAKE_NAME	"mtk-wifi-wake"

struct mtk_wifi_wake_dev {
	struct device	*dev;
	int		irq_wifi;
	int		irq_bt;
};

static irqreturn_t mtk_wifi_wake_irq_wifi(int irq, void *priv)
{
	return IRQ_HANDLED;
}

static irqreturn_t mtk_wifi_wake_irq_bt(int irq, void *priv)
{
	return IRQ_HANDLED;
}

static int mtk_wifi_wake_probe(struct platform_device *pdev)
{
	int ret;
	struct mtk_wifi_wake_dev *wifi;
	int gpio;

	wifi = devm_kzalloc(&pdev->dev, sizeof(*wifi), GFP_KERNEL);
	if (!wifi)
		return -ENOMEM;

	wifi->dev = &pdev->dev;
	wifi->irq_wifi = platform_get_irq(pdev, 0);
	if (wifi->irq_wifi < 0)
		dev_err(&pdev->dev, "Failed to get irq_wifi\n");

	wifi->irq_bt = platform_get_irq(pdev, 1);
	if (wifi->irq_bt < 0)
		dev_err(&pdev->dev, "Failed to get irq_bt\n");

	gpio = of_get_gpio(pdev->dev.of_node, 0);
	if (gpio_is_valid(gpio))
		gpio_direction_input(gpio);
	else
		dev_err(&pdev->dev, "gpio wifi is invalid\n");

	gpio = of_get_gpio(pdev->dev.of_node, 1);
	if (gpio_is_valid(gpio))
		gpio_direction_input(gpio);
	else
		dev_err(&pdev->dev, "gpio bt is invalid\n");

	if (wifi->irq_wifi >= 0) {
		ret = devm_request_irq(&pdev->dev, wifi->irq_wifi,
				       mtk_wifi_wake_irq_wifi, 0,
				       "wifi_wake", NULL);
		if (ret) {
			dev_err(&pdev->dev,
				"Failed to request irq_wifi %d (%d)\n",
				wifi->irq_wifi, ret);
			return -EINVAL;
		}
		disable_irq(wifi->irq_wifi);
	}
	if (wifi->irq_bt >= 0) {
		ret = devm_request_irq(&pdev->dev, wifi->irq_bt,
				       mtk_wifi_wake_irq_bt, 0,
				       "bt_wake", NULL);
		if (ret) {
			dev_err(&pdev->dev,
				"Failed to request irq_bt %d (%d)\n",
				wifi->irq_bt, ret);
			return -EINVAL;
		}
		disable_irq(wifi->irq_bt);
	}

	platform_set_drvdata(pdev, wifi);

	return 0;
}

static int mtk_wifi_wake_remove(struct platform_device *pdev)
{
	return 0;
}

#ifdef CONFIG_PM_SLEEP
static int mtk_wifi_wake_suspend(struct device *dev)
{
	struct mtk_wifi_wake_dev *wifi = dev_get_drvdata(dev);
	int ret;

	if (wifi->irq_wifi >= 0) {
		enable_irq(wifi->irq_wifi);
		ret = enable_irq_wake(wifi->irq_wifi);
		if (ret)
			return ret;
	}
	if (wifi->irq_bt >= 0) {
		enable_irq(wifi->irq_bt);
		ret = enable_irq_wake(wifi->irq_bt);
		if (ret)
			return ret;
	}

	return 0;
}

static int mtk_wifi_wake_resume(struct device *dev)
{
	struct mtk_wifi_wake_dev *wifi = dev_get_drvdata(dev);
	int ret;

	if (wifi->irq_wifi >= 0) {
		ret = disable_irq_wake(wifi->irq_wifi);
		disable_irq(wifi->irq_wifi);
		if (ret)
			return ret;
	}
	if (wifi->irq_bt >= 0) {
		ret = disable_irq_wake(wifi->irq_bt);
		disable_irq(wifi->irq_bt);
		if (ret)
			return ret;
	}
	return 0;
}

static const struct dev_pm_ops mtk_wifi_wake_pm_ops = {
	SET_SYSTEM_SLEEP_PM_OPS(mtk_wifi_wake_suspend, mtk_wifi_wake_resume)
};
#endif /* CONFIG_PM_SLEEP */

static const struct of_device_id mtk_wifi_wake_match[] = {
	{
		.compatible = "mediatek,wifi_wake-eint",
	},
	{},
};

MODULE_DEVICE_TABLE(of, mtk_wifi_wake_match);

static struct platform_driver mtk_wifi_wake_driver = {
	.probe		= mtk_wifi_wake_probe,
	.remove		= mtk_wifi_wake_remove,
	.driver = {
		.name	= MTK_WIFI_WAKE_NAME,
		.of_match_table = mtk_wifi_wake_match,
		.pm             = &mtk_wifi_wake_pm_ops,
	}
};

module_platform_driver(mtk_wifi_wake_driver);

MODULE_AUTHOR("Ming Hsiu Tsai <minghsiu.tsai@mediatek.com>");
MODULE_DESCRIPTION("Mediatek WiFi Wake driver");
MODULE_LICENSE("GPL");
