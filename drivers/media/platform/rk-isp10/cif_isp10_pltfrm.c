/*
 * Rockchip driver for CIF ISP 1.0
 * (Based on Intel driver for sofiaxxx)
 *
 * Copyright (C) 2015 Intel Mobile Communications GmbH
 * Copyright (C) 2017 Fuzhou Rockchip Electronics Co., Ltd.
 *
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <linux/clk.h>
#include <linux/i2c.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/jiffies.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/platform_data/rk_isp10_platform.h>

#include "cif_isp10.h"
#include "cif_isp10_regs.h"

struct cif_isp10_pltfrm_data {
	void __iomem *base_addr;
	int irq;
};

static irqreturn_t cif_isp10_pltfrm_irq_handler(int irq, void *cntxt)
{
	unsigned int mis_val;
	struct device *dev = cntxt;
	struct cif_isp10_pltfrm_data *pdata = dev_get_platdata(dev);
	struct rkisp1_device *rkisp1_dev = dev_get_drvdata(dev);

	if (irq != pdata->irq)
		return IRQ_NONE;

	mis_val = ioread32(pdata->base_addr + CIF_ISP_MIS);
	if (mis_val) {
		cif_isp10_isp_isr(mis_val, (void *)rkisp1_dev);
		return IRQ_HANDLED;
	}

	mis_val = ioread32(pdata->base_addr + CIF_MIPI_MIS);
	if (mis_val) {
		cif_isp10_mipi_isr(mis_val, (void *)rkisp1_dev);
		return IRQ_HANDLED;
	}

	mis_val = ioread32(pdata->base_addr + CIF_MI_MIS);
	if (mis_val) {
		cif_isp10_mi_isr(mis_val, (void *)rkisp1_dev);
		return IRQ_HANDLED;
	}

	return IRQ_NONE;
}

int cif_isp10_pltfrm_dev_init(struct rkisp1_device *rkisp1_dev,
			      struct device *dev,
			      void __iomem ** reg_base_addr)
{
	struct cif_isp10_pltfrm_data *pdata;
	struct platform_device *pdev = to_platform_device(dev);
	struct resource *res;
	void __iomem *base_addr;
	int irq, ret;

	dev_set_drvdata(dev, rkisp1_dev);
	rkisp1_dev->dev = dev;

	pdata = devm_kzalloc(dev, sizeof(*pdata), GFP_KERNEL);
	if (!pdata) {
		v4l2_err(&rkisp1_dev->v4l2_dev,
			 "could not allocate memory for platform data\n");
		return -ENOMEM;
	}

	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	if (!res) {
		v4l2_err(&rkisp1_dev->v4l2_dev,
			 "platform_get_resource(IO) failed\n");
		return -ENODEV;
	}
	base_addr = devm_ioremap_resource(&pdev->dev, res);
	if (IS_ERR(base_addr)) {
		v4l2_err(&rkisp1_dev->v4l2_dev,
			 "devm_ioremap_resource failed\n");
		return PTR_ERR(base_addr);
	}
	*reg_base_addr = base_addr;
	pdata->base_addr = base_addr;

	irq = platform_get_irq(pdev, 0);
	if (irq < 0) {
		v4l2_err(&rkisp1_dev->v4l2_dev,
			 "platform_get_irq(IRQ) failed\n");
		return irq;
	}

	ret = devm_request_threaded_irq(dev,
					irq,
					cif_isp10_pltfrm_irq_handler,
					NULL, 0, dev_driver_string(dev), dev);
	if (ret < 0) {
		v4l2_err(&rkisp1_dev->v4l2_dev,
			 "devm_request_threaded_irq failed\n");
		return ret;
	}
	pdata->irq = irq;

	dev->platform_data = pdata;
	return 0;
}

int cif_isp10_pltfrm_soc_init(struct rkisp1_device *rkisp1_dev)
{
	struct device *dev = rkisp1_dev->dev;
	int i, ret = 0;

	rkisp1_dev->isp_clk = devm_clk_get(dev, "clk-isp");
	if (IS_ERR(rkisp1_dev->isp_clk)) {
		v4l2_err(&rkisp1_dev->v4l2_dev, "failed to get clk-isp\n");
		return PTR_ERR(rkisp1_dev->isp_clk);
	}
	/* Assuming clk-isp be the first clock in dt */
	for (i = 0; i < RKISP1_MAX_BUS_CLK; i++) {
		struct clk *clk;
		clk = of_clk_get(dev->of_node, i + 1);
		if (IS_ERR(clk)) {
			rkisp1_dev->bus_clk[i] = ERR_PTR(-EINVAL);
			break;
		} else {
			rkisp1_dev->bus_clk[i] = clk;
		}
	}

	return ret;
}

int cif_isp10_disable_sys_clk(struct rkisp1_device *rkisp1_dev)
{
	struct clk *clk;
	int i;

	clk_disable_unprepare(rkisp1_dev->isp_clk);

	/* TODO(bug?): Revert disable sequence.
	 * That is disable hclk before aclk, or system would hung.
	 * See dtsi for the clk order.
	 */
	for (i = RKISP1_MAX_BUS_CLK - 1; i >= 0; i--) {
		clk = rkisp1_dev->bus_clk[i];

		if (IS_ERR(clk))
			break;
		clk_disable_unprepare(clk);
	}

	return 0;
}

int cif_isp10_enable_sys_clk(struct rkisp1_device *rkisp1_dev)
{
	struct clk *clk;
	int i, ret;

	/* Enable all bus clk for ISP */
	for (i = 0; i < RKISP1_MAX_BUS_CLK; i++) {
		clk = rkisp1_dev->bus_clk[i];
		if (IS_ERR(clk))
			break;

		ret = clk_prepare_enable(clk);
		if (ret < 0)
			goto disable_clk;
	}

	/* Enable ISP clk */
	ret = clk_prepare_enable(rkisp1_dev->isp_clk);
	if (ret < 0)
		goto disable_clk;

	return 0;
disable_clk:
	v4l2_err(&rkisp1_dev->v4l2_dev, "failed to enable clk, %d\n", ret);
	cif_isp10_disable_sys_clk(rkisp1_dev);
	return ret;
}
