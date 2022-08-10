// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (C) 2022 - Semihalf
 * Author: Grzegorz Jaszczyk <jaz@semihalf.com>
 */

#include <linux/acpi.h>
#include <linux/manatee.h>
#include <linux/pm_domain.h>
#include <linux/types.h>
#include <linux/virtio_pm_coordinated.h>

#include <uapi/linux/virtio_pipe.h>

static int acpi_pm_coord_send_op(struct device *dev, int op_call)
{
	pr_debug("%s: devname %s op_call %d, bus_type %s\n", __func__,
		 dev_name(dev), op_call, dev->bus->name);

	return virtio_acpi_pm_coord_send_op(dev_name(dev), op_call,
					    device_can_wakeup(dev),
					    device_may_wakeup(dev));
}

static int manatee_acpi_pm_prepare(struct device *dev)
{
	int ret_call, ret;

	if (!acpi_general_pm_domain.ops.prepare)
		return -EINVAL;

	ret_call = acpi_general_pm_domain.ops.prepare(dev);
	if (ret_call < 0)
		return ret_call;

	ret = acpi_pm_coord_send_op(dev, VIRTIO_PIPE_PM_OP_PREPARE);

	return ret ?: ret_call;
}

#define ACPI_PM_MANATEE(pm_call, pre_code, post_code)			\
static int manatee_acpi_pm_##pm_call(struct device *dev)		\
{									\
	int ret;							\
	if (!acpi_general_pm_domain.ops.pm_call)			\
		return -EINVAL;						\
	ret = pre_code != VIRTIO_PIPE_PM_OP_NONE ?			\
		acpi_pm_coord_send_op(dev, pre_code) : 0;		\
	if (ret)							\
		return ret;						\
	ret = acpi_general_pm_domain.ops.pm_call(dev);			\
	if (ret)							\
		return ret;						\
	if (post_code != VIRTIO_PIPE_PM_OP_NONE)			\
		ret = acpi_pm_coord_send_op(dev, post_code);		\
	return ret;							\
}

static void manatee_acpi_pm_complete(struct device *dev)
{
	int ret;

	if (!acpi_general_pm_domain.ops.complete)
		return;

	ret = acpi_pm_coord_send_op(dev, VIRTIO_PIPE_PM_OP_COMPLETE);
	if (ret)
		return;

	acpi_general_pm_domain.ops.complete(dev);
}

#define ACPI_PM_MANATEE_POSTFIX(pm_call, code)				\
	ACPI_PM_MANATEE(pm_call, VIRTIO_PIPE_PM_OP_NONE, code)
#define ACPI_PM_MANATEE_PREFIX(pm_call, code)				\
	ACPI_PM_MANATEE(pm_call, code, VIRTIO_PIPE_PM_OP_NONE)

ACPI_PM_MANATEE_POSTFIX(suspend_noirq, VIRTIO_PIPE_PM_OP_SUSPEND_NOIRQ)
ACPI_PM_MANATEE_POSTFIX(suspend_late, VIRTIO_PIPE_PM_OP_SUSPEND_LATE)
ACPI_PM_MANATEE_POSTFIX(suspend, VIRTIO_PIPE_PM_OP_SUSPEND)
ACPI_PM_MANATEE_PREFIX(resume_noirq, VIRTIO_PIPE_PM_OP_RESUME_NOIRQ)
ACPI_PM_MANATEE_PREFIX(resume_early, VIRTIO_PIPE_PM_OP_RESUME_EARLY)
ACPI_PM_MANATEE_PREFIX(resume, VIRTIO_PIPE_PM_OP_RESUME)
ACPI_PM_MANATEE_POSTFIX(runtime_suspend, VIRTIO_PIPE_PM_OP_RPM_SUSPEND)
ACPI_PM_MANATEE_PREFIX(runtime_resume, VIRTIO_PIPE_PM_OP_RPM_RESUME)

static struct dev_pm_domain manatee_chromeos_acpi_pm_domain = {
	.ops = {
		.runtime_suspend = manatee_acpi_pm_runtime_suspend,
		.runtime_resume = manatee_acpi_pm_runtime_resume,
#ifdef CONFIG_SUSPEND
		.prepare = manatee_acpi_pm_prepare,
		.complete = manatee_acpi_pm_complete,
		.suspend = manatee_acpi_pm_suspend,
		.resume = manatee_acpi_pm_resume,
		.suspend_late = manatee_acpi_pm_suspend_late,
		.suspend_noirq = manatee_acpi_pm_suspend_noirq,
		.resume_early = manatee_acpi_pm_resume_early,
		.resume_noirq = manatee_acpi_pm_resume_noirq,
#endif
		/* .runtime_idle not implemented: in symmetry with acpi_general_pm_domain */
	},
};

static void acpi_pm_coord_pm_detach(struct device *dev, bool power_off)
{
	dev_pm_domain_set(dev, NULL);
}

int acpi_pm_coord_probe_chromeos(struct device *dev)
{
	if (!manatee_chromeos_domain())
		return -ENXIO;

	pr_debug("%s: dev %s bus %s\n", __func__, dev_name(dev), dev->bus->name);

	dev_pm_domain_set(dev, &manatee_chromeos_acpi_pm_domain);
	dev->pm_domain->detach = acpi_pm_coord_pm_detach;

	return 0;
}
