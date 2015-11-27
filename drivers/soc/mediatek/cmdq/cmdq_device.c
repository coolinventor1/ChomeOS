/*
 * Copyright (c) 2015 MediaTek Inc.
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

#include <linux/of.h>
#include <linux/of_irq.h>
#include <linux/of_address.h>
#include <linux/io.h>

#include "cmdq_device.h"
#include "cmdq_core.h"

static const long of_get_pa(struct device_node *dev, int index)
{
	struct resource res;

	if (of_address_to_resource(dev, index, &res))
		return 0;
	return res.start;
}

void cmdq_dev_init(struct cmdq_context *cqctx)
{
	struct device *dev = &cqctx->pdev->dev;
	struct device_node *node = dev->of_node;
	struct cmdq_device *cqdev = &cqctx->cqdev;

	cqdev->base_va = of_iomap(node, 0);
	cqdev->base_pa = of_get_pa(node, 0);
	if (0 == cqdev->base_pa)
		dev_err(dev, "fail to get gce pa: %lx\n", cqdev->base_pa);
	cqdev->irq = irq_of_parse_and_map(node, 0);
	dev_info(dev, "cmdq device: addr:0x%p, pa:0x%lx, va:0x%p, irq:%d\n",
		 dev, cqdev->base_pa, cqdev->base_va, cqdev->irq);
}

void cmdq_dev_deinit(struct cmdq_context *cqctx)
{
	iounmap(cqctx->cqdev.base_va);
	cqctx->cqdev.base_va = NULL;
}
