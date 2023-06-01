/* SPDX-License-Identifier: GPL-2.0 */
#ifndef __ASM_NMI_H
#define __ASM_NMI_H

#include <linux/cpumask.h>

void arm64_debug_ipi(cpumask_t *mask);

void set_smp_debug_ipi(int ipi);
void debug_ipi_setup(void);
void debug_ipi_teardown(void);

#endif
