/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2017 MediaTek Inc.
 */

#ifndef __ARCHCOUNTER_TIMESYNC__
#define __ARCHCOUNTER_TIMESYNC__

uint64_t mtk_cam_timesync_to_monotonic(uint64_t hwclock);
uint64_t mtk_cam_timesync_to_boot(uint64_t hwclock);

#endif
