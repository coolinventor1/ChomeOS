/* linux/arch/arm/mach-exynos4/include/mach/pm_domain.h
 *
 * Copyright (c) 2011 Samsung Electronics Co., Ltd.
 *		http://www.samsung.com/
 *
 * EXYNOS - PM DOMAIN support
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
*/

#ifndef __ASM_ARCH_PM_DOMAIN_H
#define __ASM_ARCH_PM_DOMAIN_H __FILE__

#include <linux/device.h>

#ifdef CONFIG_OF
extern int exynos_device_add_to_genpd(struct device *);
#else
static inline void exynos_device_add_to_genpd(struct device *)
{
	return 0;
}
#endif

#endif /* __ASM_ARCH_PM_DOMAIN_H */
