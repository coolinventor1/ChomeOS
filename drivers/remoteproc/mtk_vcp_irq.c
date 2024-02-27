// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (C) 2024 MediaTek Inc.
 */

#include <linux/interrupt.h>
#include <linux/io.h>

#include "mtk_vcp_reg.h"
#include "mtk_vcp_rproc.h"

static inline void vcp_wdt_clear(struct mtk_vcp_device *vcp,
				 enum vcp_core_id core_id)
{
	core_id == VCP_ID ?
		   writel(B_WDT_IRQ, vcp->vcp_cluster->cfg_core + R_CORE0_WDT_IRQ) :
		   writel(B_WDT_IRQ, vcp->vcp_cluster->cfg_core + R_CORE1_WDT_IRQ);
}

/*
 * handler for wdt irq for vcp
 */
static void vcp_A_wdt_handler(struct mtk_vcp_device *vcp)
{
	unsigned int reg0;
	unsigned int reg1;

	reg0 = readl(vcp->vcp_cluster->cfg_core + R_CORE0_WDT_IRQ);
	reg1 = vcp->vcp_cluster->core_nums > VCP_ID ?
	       readl(vcp->vcp_cluster->cfg_core + R_CORE1_WDT_IRQ) : false;

	if (reg0)
		vcp_wdt_clear(vcp, VCP_ID);
	if (reg1)
		vcp_wdt_clear(vcp, MMUP_ID);
}

/*
 * dispatch vcp irq
 * reset vcp and generate exception if needed
 * @param irq:   irq id
 * @param pri:   struct mtk_vcp_device
 */
irqreturn_t vcp_A_irq_handler(int irq, void *priv)
{
	struct mtk_vcp_device *vcp = priv;

	disable_irq_nosync(irq);
	vcp_A_wdt_handler(vcp);

	return IRQ_HANDLED;
}

int vcp_wdt_irq_init(struct mtk_vcp_device *vcp)
{
	int ret;

	ret = devm_request_threaded_irq(vcp->dev, platform_get_irq_byname(vcp->pdev, "wdt"),
					NULL, vcp_A_irq_handler, IRQF_ONESHOT,
					vcp->pdev->name, vcp);
	if (ret) {
		dev_err(vcp->dev, "failed to request wdt irq\n");
		return ret;
	}

	return ret;
}
