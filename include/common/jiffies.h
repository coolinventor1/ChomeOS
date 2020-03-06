/* SPDX-License-Identifier: GPL-2.0 */
#ifndef __COMMON_JIFFIES_H
#define __COMMON_JIFFIES_H

#include <asm/param.h>			/* for HZ */
#include <common/time64.h>

/* TICK_NSEC is the time between ticks in nsec assuming SHIFTED_HZ */
#define TICK_NSEC ((NSEC_PER_SEC+HZ/2)/HZ)

#endif /* __COMMON_JIFFIES_H */
