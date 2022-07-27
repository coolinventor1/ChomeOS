// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (C) 2022 - Semihalf
 * Author: Tomasz Nowicki <tn@semihalf.com>
 */

#include <linux/manatee.h>
#include <linux/pci.h>
#include <linux/pm_domain.h>
#include <linux/types.h>

#include "pci.h"

/*
 * Bit 0 - 5 are reserved for PM op call ID
 * Bit 6 is reserved for device_may_wakeup
 * Bit 7 is reserved for device_can_wakeup
 */
static void pci_pm_op_hyp_call(struct pci_dev *pci_dev, u8 id)
{
	id |= device_can_wakeup(&pci_dev->dev) << 7;
	id |= device_may_wakeup(&pci_dev->dev) << 6;
	pci_write_config_byte(pci_dev, PCI_REVISION_ID, id);
}

static int pci_pm_coord_send_op(struct device *dev, int op_call)
{
	struct pci_dev *pci_dev = to_pci_dev(dev);

	pci_pm_op_hyp_call(pci_dev, op_call);
	return 0;
}

#define PCI_PM_MANATEE_POS(pm_call, pre_code, post_code)		\
static int manatee_pci_pm_##pm_call(struct device *dev)			\
{									\
	int ret_call, ret;						\
	if (!dev->bus || !dev->bus->pm || !dev->bus->pm->pm_call)	\
		return -EINVAL;						\
	ret = pre_code != PM_OP_CALL_NONE ?				\
		pci_pm_coord_send_op(dev, pre_code) : 0;		\
	if (ret)							\
		return ret;						\
	ret_call = dev->bus->pm->pm_call(dev);				\
	if (ret_call < 0)						\
		return ret_call;					\
	if (post_code != PM_OP_CALL_NONE)				\
		ret = pci_pm_coord_send_op(dev, post_code);		\
	return ret ?: ret_call;						\
}

#define PCI_PM_MANATEE(pm_call, pre_code, post_code)			\
static int manatee_pci_pm_##pm_call(struct device *dev)			\
{									\
	int ret;							\
	if (!dev->bus || !dev->bus->pm || !dev->bus->pm->pm_call)	\
		return -EINVAL;						\
	ret = pre_code != PM_OP_CALL_NONE ?				\
		pci_pm_coord_send_op(dev, pre_code) : 0;		\
	if (ret)							\
		return ret;						\
	ret = dev->bus->pm->pm_call(dev);				\
	if (ret)							\
		return ret;						\
	if (post_code != PM_OP_CALL_NONE)				\
		ret = pci_pm_coord_send_op(dev, post_code);		\
	if (!ret && post_code == PM_OP_CALL_RPM_SUSPEND)		\
		to_pci_dev(dev)->runtime_d3cold =			\
		   pci_pm_current_state(to_pci_dev(dev)) == PCI_D3cold;	\
	return ret;							\
}

#define PCI_PM_MANATEE_VOID(pm_call, pre_code, post_code)		\
static void manatee_pci_pm_##pm_call(struct device *dev)		\
{									\
	int ret;							\
	if (!dev->bus || !dev->bus->pm || !dev->bus->pm->pm_call)	\
		return;							\
	ret = pre_code != PM_OP_CALL_NONE ?				\
		pci_pm_coord_send_op(dev, pre_code) : 0;		\
	if (ret)							\
		return;							\
	dev->bus->pm->pm_call(dev);					\
	if (post_code != PM_OP_CALL_NONE)				\
		pci_pm_coord_send_op(dev, post_code);			\
	return;								\
}

#define PCI_PM_MANATEE_POSTFIX(pm_call, code)				\
	PCI_PM_MANATEE(pm_call, PM_OP_CALL_NONE, code)
#define PCI_PM_MANATEE_POSTFIX_POS(pm_call, code)			\
	PCI_PM_MANATEE_POS(pm_call, PM_OP_CALL_NONE, code)
#define PCI_PM_MANATEE_PREFIX(pm_call, code)				\
	PCI_PM_MANATEE(pm_call, code, PM_OP_CALL_NONE)
#define PCI_PM_MANATEE_PREFIX_VOID(pm_call, code)			\
	PCI_PM_MANATEE_VOID(pm_call, code, PM_OP_CALL_NONE)

PCI_PM_MANATEE_POSTFIX_POS(prepare, PM_OP_CALL_PREPARE)
PCI_PM_MANATEE_POSTFIX(suspend_noirq, PM_OP_CALL_SUSPEND_NOIRQ)
PCI_PM_MANATEE_POSTFIX(suspend_late, PM_OP_CALL_SUSPEND_LATE)
PCI_PM_MANATEE_POSTFIX(suspend, PM_OP_CALL_SUSPEND)
PCI_PM_MANATEE_PREFIX(resume_noirq, PM_OP_CALL_RESUME_NOIRQ)
PCI_PM_MANATEE_PREFIX(resume_early, PM_OP_CALL_RESUME_EARLY)
PCI_PM_MANATEE_PREFIX(resume, PM_OP_CALL_RESUME)
PCI_PM_MANATEE_PREFIX_VOID(complete, PM_OP_CALL_COMPLETE)
PCI_PM_MANATEE_POSTFIX(runtime_suspend, PM_OP_CALL_RPM_SUSPEND)
PCI_PM_MANATEE_PREFIX(runtime_resume, PM_OP_CALL_RPM_RESUME)
PCI_PM_MANATEE_POSTFIX(runtime_idle, PM_OP_CALL_RPM_IDLE)

static struct dev_pm_domain manatee_chromeos_pci_dev_pm_ops = {
	.ops = {
		.prepare = manatee_pci_pm_prepare,
		.complete = manatee_pci_pm_complete,
		.suspend = manatee_pci_pm_suspend,
		.suspend_late = manatee_pci_pm_suspend_late,
		.resume = manatee_pci_pm_resume,
		.resume_early = manatee_pci_pm_resume_early,
		.suspend_noirq = manatee_pci_pm_suspend_noirq,
		.resume_noirq = manatee_pci_pm_resume_noirq,
		.runtime_suspend = manatee_pci_pm_runtime_suspend,
		.runtime_resume = manatee_pci_pm_runtime_resume,
		.runtime_idle = manatee_pci_pm_runtime_idle,
	},
};

static void pci_pm_coord_pm_detach(struct device *dev, bool power_off)
{
	dev_pm_domain_set(dev, NULL);
}

int pci_pm_coord_probe_chromeos(struct device *dev, struct pci_driver *drv)
{
	if (!manatee_chromeos_domain())
		return -ENXIO;

	dev_pm_domain_set(dev, &manatee_chromeos_pci_dev_pm_ops);
	dev->pm_domain->detach = pci_pm_coord_pm_detach;
	return 0;
}
