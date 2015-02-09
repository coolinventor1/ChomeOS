/*
 * IMG Event Timer Driver interface
 *
 * Copyright (C) 2011  Imagination Technologies
 */
#ifndef ATU_TIMER_H_
#define ATU_TIMER_H_


#include <linux/types.h>

#define ATU_NSEC (1000000000ULL)
#define ATU_USEC (1000000ULL)
#define ATU_UNIT ATU_NSEC

struct atu_clock {
	__u32 src;
};

#define ATU_MAX_COUNTERS	(6)

struct atu_event {
	__u32 counter;
	__u32 source;
	__u32 timestamp;
	__u32 timestamp_counter;
	__u32 txtimer;
	__u32 timeofday_sec;
	__u32 timeofday_ns;
	__u32 timekeeping_shift;
	__u32 timekeeping_mult;
};

#define ATUIO	(0xF2)

/*get event timestamp*/
#define ATUIO_GETEVTS		_IOWR(ATUIO, 0x42, struct atu_event)
/*set timex adjustments*/
#define ATUIO_ADJTIMEX		_IOWR(ATUIO, 0x43, struct timex)
/*set timeofday*/
#define ATUIO_SETTIMEOFDAY	_IOWR(ATUIO, 0x44, struct timex)
/*get timespec of atu clock*/
#define ATUIO_GETTIMESPEC	_IOWR(ATUIO, 0x45, struct timex)

#endif /* ATU_TIMER_H_ */
