/*
 * Copyright (c) 2014, NVIDIA Corporation. All rights reserved.
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 *
 * This program is distributed in the hope it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <linux/init.h>
#include <linux/linkage.h>

#include <soc/tegra/flowctrl.h>
#include <soc/tegra/iomap.h>
#include <soc/tegra/sleep.h>

#define CNTFRQ	12000000
#define GIC_DIST_BASE	0x50041000
#define GIC_CPU_BASE	0x50042000

#ifdef CONFIG_PM_SLEEP
	__HEAD
/*
 *	tegra_resume
 *
 *	  CPU reset vector when restarting the CPU following
 *	  an LP0 transition.
 */
ENTRY(tegra_resume)
	/*
	 * EL3 initialisation
	 */
	mrs	x0, CurrentEL
	cmp	x0, #0xC			// EL3?
	b.ne	start_ns			// skip EL3 initialisation

	mov	x0, #0x30			// RES1
	orr	x0, x0, #(1 << 10)		// 64-bit EL1 (skip EL2)
	msr	scr_el3, x0

	msr	cptr_el3, xzr			// Disable copro. traps to EL3
	msr	sctlr_el2, xzr

	ldr	x0, =CNTFRQ
	msr	cntfrq_el0, x0

	/*
	 * Check for the primary CPU to avoid a race on the distributor
	 * registers.
	 */
	mrs	x0, mpidr_el1
	tst	x0, #15
	b.ne	1f				// secondary CPU

	ldr	x1, =GIC_DIST_BASE		// GICD_CTLR
	mov	w0, #3				// EnableGrp0 | EnableGrp1
	str	w0, [x1]

1:	ldr	x1, =GIC_DIST_BASE + 0x80	// GICD_IGROUPR
	mov	w0, #0				// Grp0 (secure) interrupts
	str	w0, [x1], #4			// SGI and PPI (#0~31)
	b.ne	2f				// Only local irq for slave CPU
	str	w0, [x1], #4			// SPI (#32~191)
	str	w0, [x1], #4
	str	w0, [x1], #4
	str	w0, [x1], #4
	str	w0, [x1], #4

2:	ldr	x1, =GIC_CPU_BASE		// GICC_CTLR
	ldr	w0, [x1]
	mov	w0, #3				// EnableGrp0 | EnableGrp1
	str	w0, [x1]

	mov	w0, #1 << 7			// allow NS access to GICC_PMR
	str	w0, [x1, #4]			// GICC_PMR

	msr	sctlr_el2, xzr

	/*
	 * Prepare the switch to the secure EL1_SP1 mode from EL3
	 */
	adr	x0, start_ns			// Return after mode switch
	mov	x1, #0x3c5			// EL1_SP1 | D | A | I | F
	msr	elr_el3, x0
	msr	spsr_el3, x1
	eret

start_ns:
	mrs	x0, mpidr_el1
	ands 	x0, x0, #15
	b.ne	secondary_holding_pen		// for slave CPU start up

	/* Clear the flow controller flags for this CPU. */
	cpu_to_csr_reg	x1, x0
	ldr	x2, =TEGRA_FLOW_CTRL_BASE
	ldr	x3, [x2, x1]

	/* Clear event & intr flag */
	orr	x3, x3, #FLOW_CTRL_CSR_INTR_FLAG | FLOW_CTRL_CSR_EVENT_FLAG

	/* enable, cluster_switch, immed, & bitmaps */
	movz	x0, #0x3ffd

	bic	x3, x3, x0
	str	x3, [x2, x1]

done:
	b	cpu_resume
ENDPROC(tegra_resume)
#endif
