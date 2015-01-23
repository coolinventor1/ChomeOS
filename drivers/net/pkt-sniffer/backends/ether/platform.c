/*
 * Ethernet Mii packet sniffer driver
 *
 * Copyright (C) 2015 Linn Products Ltd
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2
 * as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * Written by:
 * Stathis Voukelatos <stathis.voukelatos@linn.co.uk>
 */
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/interrupt.h>
#include <linux/of_device.h>
#include <linux/platform_device.h>
#include <linux/clk.h>
#include "../../core/snf_core.h"
#include "hw.h"
#include "channel.h"

static const char esnf_driver_name[] = "eth-sniffer";

/* Names for the TX and RX channel.
 * User space will used these names to access the channels
 * through the generic netlink interface
 */
static const char tx_channel_name[] = "snf_ether_tx";
static const char rx_channel_name[] = "snf_ether_rx";

struct ether_snf {
	u8 __iomem *regs;
	int irq;
	struct clk *sys_clk;
	struct ether_snf_chan txc;
	struct ether_snf_chan rxc;
};

/* Interrupt thread function */
static irqreturn_t esnf_irq_thread(int irq, void *dev_id)
{
	struct platform_device *pdev = (struct platform_device *)dev_id;
	struct ether_snf *esnf = (struct ether_snf *)platform_get_drvdata(pdev);
	u32 irq_status;

	if (unlikely(esnf->irq != irq))
		return IRQ_NONE;

	irq_status = ioread32(esnf->regs + INTERRUPT_STATUS) &
				 ioread32(esnf->regs + INTERRUPT_ENABLE);

	dev_dbg(&pdev->dev, "irq: 0x%08x\n", irq_status);

	/* TX FIFO full */
	if (unlikely(irq_status & TX_FULL_IRQ_BIT))
		dev_notice(&pdev->dev, "TX FIFO full");

	/* RX FIFO full */
	if (unlikely(irq_status & RX_FULL_IRQ_BIT))
		dev_notice(&pdev->dev, "RX FIFO full");

	/* TX match data available */
	if (irq_status & TX_DATA_IRQ_BIT) {
		dev_dbg(&pdev->dev, "TX data");
		channel_data_available(&esnf->txc);
	}

	/* RX match data available */
	if (irq_status & RX_DATA_IRQ_BIT) {
		dev_dbg(&pdev->dev, "RX data");
		channel_data_available(&esnf->rxc);
	}

	/* Clear interrupts */
	iowrite32(irq_status, esnf->regs + INTERRUPT_STATUS);

	return IRQ_HANDLED;
}

/* Called when the packet sniffer device is bound with the driver */
static int esnf_driver_probe(struct platform_device *pdev)
{
	struct ether_snf *esnf;
	struct resource *res;
	int ret, irq;
	u32 fifo_blk_words;
	void __iomem *regs;
	struct device_node *ofn = pdev->dev.of_node;

	/* Allocate the device data structure */
	esnf = devm_kzalloc(&pdev->dev, sizeof(*esnf), GFP_KERNEL);
	if (!esnf)
		return -ENOMEM;

	/* Retrieve and remap register memory space */
	res = platform_get_resource_byname(pdev, IORESOURCE_MEM, "regs");
	if (!res)
		return -ENODEV;

	regs = devm_ioremap_resource(&pdev->dev, res);
	if (IS_ERR(regs))
		return PTR_ERR(regs);

	esnf->regs = regs;

	/* Read the FIFO block size from the DT */
	if (!ofn)
		return -ENODEV;

	ret = of_property_read_u32(
				ofn,
				"fifo-block-words",
				&fifo_blk_words);
	if (ret < 0)
		return ret;

	if (((fifo_blk_words - 1)*4) > MAX_MATCH_BYTES) {
		dev_err(&pdev->dev,
			"Invalid FIFO block size entry in device tree\n");
		return -EINVAL;
	}

	esnf->sys_clk = devm_clk_get(&pdev->dev, "sys");
	if (IS_ERR(esnf->sys_clk)) {
		ret = PTR_ERR(esnf->sys_clk);
		return ret;
	}
	ret = clk_prepare_enable(esnf->sys_clk);
	if (ret < 0)
		return ret;

	/* Initialise the TX and RX channels */
	ret = channel_init(&esnf->txc, pdev, regs, fifo_blk_words, 1);
	if (ret < 0) {
		dev_err(&pdev->dev, "Failed to init TX channel (%d)\n", ret);
		goto fail1;
	}
	ret = channel_init(&esnf->rxc, pdev, regs, fifo_blk_words, 0);
	if (ret < 0) {
		dev_err(&pdev->dev, "Failed to init RX channel (%d)\n", ret);
		goto fail1;
	}

	/* Register the channels with the sniffer core module */
	ret = channel_register(&esnf->txc, tx_channel_name);
	if (ret < 0) {
		dev_err(&pdev->dev, "Failed to register TX chan (%d)\n", ret);
		goto fail1;
	}
	ret = channel_register(&esnf->rxc, rx_channel_name);
	if (ret < 0) {
		dev_err(&pdev->dev, "Failed to register RX chan (%d)\n", ret);
		goto fail2;
	}

	platform_set_drvdata(pdev, esnf);

	/* Register the interrupt handler */
	irq = platform_get_irq(pdev, 0);
	if (irq < 0)
		goto fail3;
	esnf->irq = irq;
	ret = devm_request_threaded_irq(
				&pdev->dev,
				irq,
				NULL,
				esnf_irq_thread,
				IRQF_ONESHOT,
				esnf_driver_name,
				pdev);
	if (ret < 0)
		goto fail3;

	return 0;

fail3:
	channel_unregister(&esnf->rxc);
fail2:
	channel_unregister(&esnf->txc);
fail1:
	clk_disable_unprepare(esnf->sys_clk);
	return ret;
}

/* Called when the packet sniffer device unregisters with the driver */
static int esnf_driver_remove(struct platform_device *pdev)
{
	struct ether_snf *esnf = (struct ether_snf *)platform_get_drvdata(pdev);
	int ret;

	ret = channel_unregister(&esnf->txc);
	if (ret < 0) {
		dev_err(&pdev->dev, "Failed to unregister TX chan (%d)\n", ret);
		return ret;
	}
	ret = channel_unregister(&esnf->rxc);
	if (ret < 0) {
		dev_err(&pdev->dev, "Failed to unregister RX chan (%d)\n", ret);
		return ret;
	}
	clk_disable_unprepare(esnf->sys_clk);
	return 0;
}

static const struct of_device_id esnf_of_match_table[] = {
	{ .compatible = "linn,eth-sniffer", .data = NULL },
	{},
};
MODULE_DEVICE_TABLE(of, esnf_of_match_table);

static struct platform_driver esnf_platform_driver = {
	.driver = {
		.name = esnf_driver_name,
		.of_match_table = esnf_of_match_table,
	},
	.probe = esnf_driver_probe,
	.remove = esnf_driver_remove,
};

module_platform_driver(esnf_platform_driver);

MODULE_DESCRIPTION("Linn Ethernet Packet Sniffer");
MODULE_AUTHOR("Linn Products Ltd");
MODULE_LICENSE("GPL v2");

