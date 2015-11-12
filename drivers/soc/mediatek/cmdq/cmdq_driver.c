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

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/pm.h>
#include <linux/debugfs.h>
#include <linux/seq_file.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/interrupt.h>
#include <linux/uaccess.h>
#include <linux/errno.h>
#include <linux/slab.h>
#include <linux/spinlock.h>
#include <linux/sched.h>
#include <linux/pm.h>
#include <linux/suspend.h>

#include "cmdq_core.h"
#include "cmdq_reg.h"

static const struct of_device_id cmdq_of_ids[] = {
	{.compatible = "mediatek,mt8173-gce",},
	{}
};

static int cmdq_pm_notifier_cb(struct notifier_block *nb, unsigned long event,
			       void *ptr)
{
	switch (event) {
	case PM_SUSPEND_PREPARE:
		/*
		 * Going to suspend the system
		 * The next stage is freeze process.
		 * We will queue all request in suspend callback,
		 * so don't care this stage
		 */
		return NOTIFY_DONE;
	case PM_POST_SUSPEND:
		/*
		 * processes had resumed in previous stage
		 * (system resume callback)
		 * resume CMDQ driver to execute.
		 */
		cmdq_core_resumed_notifier();
		return NOTIFY_OK;
	default:
		return NOTIFY_DONE;
	}
	return NOTIFY_DONE;
}

/* hibernation and suspend events */
static struct notifier_block cmdq_pm_notifier_block = {
	.notifier_call = cmdq_pm_notifier_cb,
	.priority = 5,
};

static irqreturn_t cmdq_irq_handler(int irq, void *dev)
{
	int index;
	uint32_t irq_status;
	bool handled = false;
	struct cmdq_context *cqctx = (struct cmdq_context *)dev;

	/*
	 * we share IRQ bit with CQ-DMA,
	 * so it is possible that this handler
	 * is called but GCE does not have IRQ flag.
	 */
	if (cqctx->cqdev.irq == irq) {
		irq_status = cmdq_reg_readl_offset(cqctx->cqdev.base_va,
						   CMDQ_CURR_IRQ_STATUS_OFFSET);
		irq_status &= 0xffff;
		for (index = 0;
		     (irq_status != 0xffff) && index < CMDQ_MAX_THREAD_COUNT;
		     index++) {
			/* STATUS bit set to 0 means IRQ asserted */
			if (irq_status & (1 << index))
				continue;

			/*
			 * We mark irq_status to 1 to denote finished
			 * processing, and we can early-exit if no more
			 * threads being asserted.
			 */
			irq_status |= (1 << index);

			cmdq_core_handle_irq(cqctx, index);
			handled = true;
		}
	}

	if (handled) {
		cmdq_core_add_consume_task(cqctx);
		return IRQ_HANDLED;
	}
	/* allow CQ-DMA to process this IRQ bit */
	return IRQ_NONE;
}

static int cmdq_probe(struct platform_device *pdev)
{
	int status;
	struct cmdq_context *cqctx;

	/* init cmdq context, and save it */
	cqctx = cmdq_core_initialize(pdev);
	platform_set_drvdata(pdev, cqctx);

	status = request_irq(cqctx->cqdev.irq,
			     cmdq_irq_handler,
			     IRQF_TRIGGER_LOW,
			     CMDQ_DRIVER_DEVICE_NAME,
			     cqctx);
	if (status != 0) {
		dev_err(&pdev->dev,
			"register cmdq driver irq handler failed(%d)\n",
			status);
		return -EFAULT;
	}

	cmdq_core_get_clk_map(cqctx);
	return 0;
}

static int cmdq_remove(struct platform_device *pdev)
{
	struct cmdq_context *cqctx =
		(struct cmdq_context *)platform_get_drvdata(pdev);

	disable_irq(cqctx->cqdev.irq);
	cmdq_core_deinitialize(pdev);
	return 0;
}

static int cmdq_suspend(struct device *dev)
{
	return cmdq_core_suspend(dev);
}

static int cmdq_resume(struct device *dev)
{
	return cmdq_core_resume();
}

static int cmdq_pm_restore_noirq(struct device *dev)
{
	return 0;
}

static const struct dev_pm_ops cmdq_pm_ops = {
	.suspend = cmdq_suspend,
	.resume = cmdq_resume,
	.freeze = NULL,
	.thaw = NULL,
	.poweroff = NULL,
	.restore = NULL,
	.restore_noirq = cmdq_pm_restore_noirq,
};

static struct platform_driver cmdq_driver = {
	.probe = cmdq_probe,
	.remove = cmdq_remove,
	.driver = {
		   .name = CMDQ_DRIVER_DEVICE_NAME,
		   .owner = THIS_MODULE,
		   .pm = &cmdq_pm_ops,
		   .of_match_table = cmdq_of_ids,
		   }
};

static int __init cmdq_init(void)
{
	int status;

	status = platform_driver_register(&cmdq_driver);
	if (0 != status) {
		pr_err("register cmdq driver failed(%d)\n", status);
		return -ENODEV;
	}

	status = register_pm_notifier(&cmdq_pm_notifier_block);
	if (0 != status) {
		pr_err("register cmdq pm notifier failed(%d)\n", status);
		return -ENODEV;
	}

	return 0;
}

static void __exit cmdq_exit(void)
{
	int32_t status;

	platform_driver_unregister(&cmdq_driver);

	/* register pm notifier */
	status = unregister_pm_notifier(&cmdq_pm_notifier_block);
	if (0 != status)
		pr_err("unregister pm notifier failed(%d)\n", status);
}

subsys_initcall(cmdq_init);
module_exit(cmdq_exit);

MODULE_DESCRIPTION("Mediatek CMDQ driver");
MODULE_AUTHOR("HS Liao <hs.liao@mediatek.com>");
MODULE_LICENSE("GPL");
