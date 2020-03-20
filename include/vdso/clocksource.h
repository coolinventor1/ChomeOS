/* SPDX-License-Identifier: GPL-2.0 */
#ifndef __VDSO_CLOCKSOURCE_H
#define __VDSO_CLOCKSOURCE_H

#include <vdso/limits.h>

#if defined(CONFIG_ARCH_CLOCKSOURCE_DATA) || \
	defined(CONFIG_GENERIC_GETTIMEOFDAY)
#include <asm/vdso/clocksource.h>
#endif /* CONFIG_ARCH_CLOCKSOURCE_DATA || CONFIG_GENERIC_GETTIMEOFDAY */

#endif /* __VDSO_CLOCKSOURCE_H */
