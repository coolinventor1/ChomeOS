/* SPDX-License-Identifier: GPL-2.0 */
#ifndef __COMMON_TIME_H
#define __COMMON_TIME_H

#include <uapi/linux/types.h>

struct timens_offset {
	s64	sec;
	u64	nsec;
};

#endif /* __COMMON_TIME_H */
