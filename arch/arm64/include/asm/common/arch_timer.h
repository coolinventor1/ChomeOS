/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright (C) 2020 ARM Ltd.
 */
#ifndef __ASM_COMMON_ARCH_TIMER_H
#define __ASM_COMMON_ARCH_TIMER_H

#include <uapi/linux/types.h>

/*
 * Ensure that reads of the counter are treated the same as memory reads
 * for the purposes of ordering by subsequent memory barriers.
 *
 * This insanity brought to you by speculative system register reads,
 * out-of-order memory accesses, sequence locks and Thomas Gleixner.
 *
 * http://lists.infradead.org/pipermail/linux-arm-kernel/2019-February/631195.html
 *
 */
static u64 arch_counter_enforce_ordering(u64 val)
{
	u64 tmp, _val = (val);

	asm volatile(
	"	eor	%0, %1, %1\n"
	"	add	%0, sp, %0\n"
	"	ldr	xzr, [%0]"
	: "=r" (tmp) : "r" (_val));

	return _val;
}

#endif /* __ASM_COMMON_ARCH_TIMER_H */
