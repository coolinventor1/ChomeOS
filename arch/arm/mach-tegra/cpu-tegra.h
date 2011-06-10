/*
 * arch/arm/mach-tegra/include/mach/cpu-tegra.h
 *
 * Copyright (c) 2010 Google, Inc
 * Copyright (c) 2011 NVIDIA Corporation.
 *
 * Author:
 *	Colin Cross <ccross@google.com>
 *	Based on arch/arm/plat-omap/cpu-omap.c, (C) 2005 Nokia Corporation
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 */
#ifndef __CPU_TEGRA_H
#define __CPU_TEGRA_H

extern void tegra_throttling_enable(bool enable);
extern unsigned int tegra_getspeed(unsigned int cpu);

#endif /* __CPU_TEGRA_H */
