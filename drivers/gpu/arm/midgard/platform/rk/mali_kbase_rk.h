/*
 * Rockchip SoC Mali-T764 platform-dependent codes
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software FoundatIon.
 */

#ifndef _KBASE_PLATFORM_H_
#define _KBASE_PLATFORM_H_

#include <mali_kbase.h>

#define KBASE_RK_GPU_FREQ_KHZ_MAX               600000
#define KBASE_RK_GPU_FREQ_KHZ_MIN               100000

struct kbase_rk {
	struct kbase_device *kbdev;
	bool is_powered;
};

#endif				/* _KBASE_PLATFORM_H_ */
