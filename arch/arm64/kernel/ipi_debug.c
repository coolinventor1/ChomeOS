// SPDX-License-Identifier: GPL-2.0-only
/*
 * Debug IPI support
 *
 * Copyright (C) 2020 Linaro Limited
 * Author: Sumit Garg <sumit.garg@linaro.org>
 */

#include <linux/interrupt.h>
#include <linux/irq.h>
#include <linux/smp.h>

#include "ipi_debug.h"

static struct irq_desc *ipi_debug_desc __read_mostly;
static int ipi_debug_id __read_mostly;
static bool is_nmi;

void arm64_debug_ipi(cpumask_t *mask)
{
	if (WARN_ON_ONCE(!ipi_debug_desc))
		return;

	__ipi_send_mask(ipi_debug_desc, mask);
}

static irqreturn_t ipi_debug_handler(int irq, void *data)
{
	/* nop, NMI handlers for special features can be added here. */

	return IRQ_NONE;
}

void debug_ipi_setup(void)
{
	if (!ipi_debug_desc)
		return;

	if (is_nmi) {
		if (!prepare_percpu_nmi(ipi_debug_id))
			enable_percpu_nmi(ipi_debug_id, IRQ_TYPE_NONE);
	} else {
		enable_percpu_irq(ipi_debug_id, IRQ_TYPE_NONE);
	}
}

void debug_ipi_teardown(void)
{
	if (!ipi_debug_desc)
		return;

	if (is_nmi) {
		disable_percpu_nmi(ipi_debug_id);
		teardown_percpu_nmi(ipi_debug_id);
	} else {
		disable_percpu_irq(ipi_debug_id);
	}
}

void __init set_smp_debug_ipi(int ipi)
{
	int err;

	if (!request_percpu_nmi(ipi, ipi_debug_handler, "IPI", &cpu_number)) {
		is_nmi = true;
	} else {
		err = request_percpu_irq(ipi, ipi_debug_handler, "IPI", &cpu_number);
		if (WARN_ON(err))
			return;

		irq_set_status_flags(ipi, IRQ_HIDDEN);
	}

	ipi_debug_desc = irq_to_desc(ipi);
	ipi_debug_id = ipi;
}
