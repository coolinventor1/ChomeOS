/*
 * This module is the driver for the Linn Ethernet Mii packet sniffer
 * H/W module. It allows incoming and outoing Ethernet packets to be
 * parsed, matched against a user-defined pattern and timestamped.
 * It sits between an Ethernet MAC and PHY and is completely passive
 * with respect to Ethernet frames.
 *
 * Packet filtering is driven by a user-supplied command string
 * which consists of a series of interleaved command and data bytes.
 * ie. the command string has the following format:
 *  --------------------------------
 *  | CMD | DATA | CMD | DATA | ....
 *  --------------------------------
 * The following commands are supported:
 * 0 - Don't care
 * 1 - Match: packet data must match command string byte
 * 2 - Copy: packet data will be copied to FIFO
 * 3 - Match/Stamp: if packet data matches string byte, a timestamp
 *                  is copied into the FIFO
 * 4 - Copy/Done: packet data will be copied into the FIFO.
 *                This command terminates the command string.
 * Example:
 *   0x00, 0x00, 0x01, 0xDE, 0x03, 0x20, 0x04, 0x00
 *   The above string will match Ethernet packets where the 2nd and 3rd
 *   bytes of the destination MAC address are 0xDE and 0x22.
 *   For each matched packet a timestamp and the 4th byte of the destination
 *   MAC will be copied to the FIFO
 *
 * - An IRQ is triggered for every packet match event
 * - The modules includes a H/W block based FIFO where matched packet data
 *   and timestamp values are placed
 * - The FIFO is accessed through a single register
 * - An IRQ is also generated if all FIFO blocks are filled.
 * - Timestamps are Gray encoded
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
#include <linux/clk.h>
#include <linux/interrupt.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/of_device.h>
#include <linux/platform_device.h>
#include "../../core/snf_core.h"
#include "channel.h"
#include "hw.h"

/* Names for the TX and RX channel net interfaces */
static const char tx_channel_name[] = "snfethtx%d";
static const char rx_channel_name[] = "snfethrx%d";

struct ether_snf {
	u8 __iomem *regs;
	int irq;
	struct clk *sys_clk;
	struct clk *rmii_clk;
	struct clk *ts_clk;
	struct ether_snf_chan txc;
	struct ether_snf_chan rxc;
};

/* Interrupt handler */
static irqreturn_t esnf_interrupt(int irq, void *dev_id)
{
	struct platform_device *pdev = (struct platform_device *)dev_id;
	struct ether_snf *esnf = (struct ether_snf *)platform_get_drvdata(pdev);
	u32 irq_status;

	irq_status = readl(esnf->regs + INTERRUPT_STATUS) &
				 readl(esnf->regs + INTERRUPT_ENABLE);

	dev_dbg(&pdev->dev, "irq: 0x%08x\n", irq_status);

	/* TX FIFO full */
	if (unlikely(irq_status & TX_FULL_IRQ_BIT))
		dev_notice(&pdev->dev, "TX FIFO full\n");

	/* RX FIFO full */
	if (unlikely(irq_status & RX_FULL_IRQ_BIT))
		dev_notice(&pdev->dev, "RX FIFO full\n");

	/* TX match data available */
	if (irq_status & TX_DATA_IRQ_BIT) {
		dev_dbg(&pdev->dev, "TX data\n");
		channel_data_available(&esnf->txc);
	}

	/* RX match data available */
	if (irq_status & RX_DATA_IRQ_BIT) {
		dev_dbg(&pdev->dev, "RX data\n");
		channel_data_available(&esnf->rxc);
	}

	/* Clear interrupts */
	writel(irq_status, esnf->regs + INTERRUPT_STATUS);

	return IRQ_HANDLED;
}

static int esnf_driver_probe(struct platform_device *pdev)
{
	struct ether_snf *esnf;
	struct resource *res;
	int ret, irq;
	u32 fifo_blk_words, ts_hz, ts_bits;
	void __iomem *regs;
	struct device_node *ofn = pdev->dev.of_node;

	/* Allocate the device data structure */
	esnf = devm_kzalloc(&pdev->dev, sizeof(*esnf), GFP_KERNEL);
	if (!esnf)
		return -ENOMEM;

	/* Retrieve and remap register memory space */
	res = platform_get_resource_byname(pdev, IORESOURCE_MEM, "regs");
	regs = devm_ioremap_resource(&pdev->dev, res);
	if (IS_ERR(regs))
		return PTR_ERR(regs);
	esnf->regs = regs;

	/* Read requirede properties from the device tree node */
	ret = of_property_read_u32(
				ofn,
				"fifo-block-words",
				&fifo_blk_words);
	if (ret < 0)
		return ret;

	if (((fifo_blk_words - 1) * 4) > MAX_MATCH_BYTES) {
		dev_err(&pdev->dev,
			"Invalid FIFO block size entry in device tree\n");
		return -EINVAL;
	}

	ret = of_property_read_u32(
				ofn,
				"tstamp-bits",
				&ts_bits);
	if (ret < 0)
		return ret;

	/* Enable peripheral bus and timestamp clocks */
	esnf->sys_clk = devm_clk_get(&pdev->dev, "sys");
	if (IS_ERR(esnf->sys_clk)) {
		ret = PTR_ERR(esnf->sys_clk);
		return ret;
	}
	ret = clk_prepare_enable(esnf->sys_clk);
	if (ret < 0)
		return ret;

	esnf->rmii_clk = devm_clk_get(&pdev->dev, "rmii");
	if (IS_ERR(esnf->rmii_clk)) {
		ret = PTR_ERR(esnf->rmii_clk);
		goto fail1;
	}
	ret = clk_prepare_enable(esnf->rmii_clk);
	if (ret < 0)
		goto fail1;

	esnf->ts_clk = devm_clk_get(&pdev->dev, "tstamp");
	if (IS_ERR(esnf->ts_clk)) {
		ret = PTR_ERR(esnf->ts_clk);
		goto fail2;
	}
	ret = clk_prepare_enable(esnf->ts_clk);
	if (ret < 0)
		goto fail2;

	/* Initialise the TX and RX channels */
	ts_hz = clk_get_rate(esnf->ts_clk);
	ret = channel_init(
			&esnf->txc,
			pdev,
			regs,
			fifo_blk_words,
			ts_hz,
			ts_bits,
			1);
	if (ret < 0) {
		dev_err(&pdev->dev, "Failed to init TX channel (%d)\n", ret);
		goto fail3;
	}
	ret = channel_init(
			&esnf->rxc,
			pdev,
			regs,
			fifo_blk_words,
			ts_hz,
			ts_bits,
			0);
	if (ret < 0) {
		dev_err(&pdev->dev, "Failed to init RX channel (%d)\n", ret);
		goto fail3;
	}

	/* Register the channels with the sniffer core module */
	ret = channel_register(&esnf->txc, tx_channel_name);
	if (ret < 0) {
		dev_err(&pdev->dev, "Failed to register TX chan (%d)\n", ret);
		goto fail3;
	}
	ret = channel_register(&esnf->rxc, rx_channel_name);
	if (ret < 0) {
		dev_err(&pdev->dev, "Failed to register RX chan (%d)\n", ret);
		goto fail4;
	}

	platform_set_drvdata(pdev, esnf);

	/* Register the interrupt handler */
	irq = platform_get_irq(pdev, 0);
	if (irq < 0)
		goto fail5;
	esnf->irq = irq;
	ret = devm_request_irq(
			&pdev->dev,
			irq,
			esnf_interrupt,
			0,
			KBUILD_MODNAME,
			pdev);
	if (ret < 0)
		goto fail5;

	return 0;

fail5:
	channel_unregister(&esnf->rxc);
fail4:
	channel_unregister(&esnf->txc);
fail3:
	clk_disable_unprepare(esnf->ts_clk);
fail2:
	clk_disable_unprepare(esnf->rmii_clk);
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
	clk_disable_unprepare(esnf->ts_clk);
	clk_disable_unprepare(esnf->sys_clk);
	clk_disable_unprepare(esnf->rmii_clk);
	return 0;
}

/* Driver suspend method */
static int esnf_driver_suspend(struct device *dev)
{
	struct platform_device *pdev = to_platform_device(dev);
	struct ether_snf *esnf = (struct ether_snf *)platform_get_drvdata(pdev);

	channel_suspend(&esnf->txc);
	channel_suspend(&esnf->rxc);
	clk_disable_unprepare(esnf->ts_clk);
	clk_disable_unprepare(esnf->rmii_clk);
	clk_disable_unprepare(esnf->sys_clk);
	return 0;
}

/* Driver resume method */
static int esnf_driver_resume(struct device *dev)
{
	int ret;

	struct platform_device *pdev = to_platform_device(dev);
	struct ether_snf *esnf = (struct ether_snf *)platform_get_drvdata(pdev);

	ret = clk_prepare_enable(esnf->sys_clk);
	if (ret < 0)
		return ret;
	ret = clk_prepare_enable(esnf->rmii_clk);
	if (ret < 0)
		goto fail1;
	ret = clk_prepare_enable(esnf->ts_clk);
	if (ret < 0)
		goto fail2;
	channel_resume(&esnf->txc);
	channel_resume(&esnf->rxc);
	return 0;

fail2:
	clk_disable_unprepare(esnf->rmii_clk);
fail1:
	clk_disable_unprepare(esnf->sys_clk);
	return ret;
}

static SIMPLE_DEV_PM_OPS(esnf_pm_ops, esnf_driver_suspend, esnf_driver_resume);

static const struct of_device_id esnf_of_match_table[] = {
	{ .compatible = "linn,eth-packet-sniffer" },
	{},
};
MODULE_DEVICE_TABLE(of, esnf_of_match_table);

static struct platform_driver esnf_platform_driver = {
	.driver = {
		.name           = KBUILD_MODNAME,
		.pm	        = &esnf_pm_ops,
		.of_match_table = esnf_of_match_table,
	},
	.probe = esnf_driver_probe,
	.remove = esnf_driver_remove,
};
module_platform_driver(esnf_platform_driver);

MODULE_DESCRIPTION("Linn Ethernet Packet Sniffer");
MODULE_AUTHOR("Linn Products Ltd");
MODULE_LICENSE("GPL v2");

