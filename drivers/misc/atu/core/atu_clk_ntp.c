/*
 *  Atu Clock NTP handler
 *
 * Copyright (C) 2015 Imagination Technologies Ltd.
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 */

#include <linux/export.h>
#include <linux/spinlock.h>
#include <linux/jiffies.h>
#include <linux/module.h>

#include "atu_clk_ntp.h"
#include "atu_clk_maintainer.h"

struct ntp_s {
int	 time_state;
int	time_status;
unsigned long cycle_period_usec;
unsigned long nsec_per_cycle;
u64	 shifted_nsecs_per_cycle;
u64	 shifted_nsecs_per_cycle_ref;
s64	time_offset;
long	time_constant;
s64	time_freq;
long	time_maxerror;
long	time_esterror;
long	time_reftime;
long	time_adjust;
s64	ntp_tick_adj;
};

#define ATU_NTP_MAX_TICK_ADJ		(500LL)		/* usecs */
#define ATU_NTP_MAX_TICK_ADJ_SCALED \
	(((ATU_NTP_MAX_TICK_ADJ * NSEC_PER_USEC) << \
	NTP_SCALE_SHIFT) / NTP_INTERVAL_FREQ)


/* Initialise with default values */
static struct ntp_s atu_ntp = {
			 TIME_OK,
			 STA_UNSYNC,
			 TICK_USEC,
			 0,
			 0,
			 0,
			 0,
			 2,
			 NTP_PHASE_LIMIT,
			 NTP_PHASE_LIMIT,
			 0,
			 0,
			 0,
			 0
			};


static s64 inrange_val(s64 posminval, s64 val, s64 negmaxval)
{
	/* update positive side low value */
	if (val > posminval)
		val = posminval;

	/* update negative side max value */
	if (val < negmaxval)
		val = negmaxval;

	return val;
}


u64 get_ntp_shifted_nsecs_per_cycle(void)
{
return atu_ntp.shifted_nsecs_per_cycle;
}


static void atu_ntp_shifted_nsecs_per_cycle_update(void)
{
	u64 num_ticks_per_second;
	u64 new_base;
	s32 remainder;

	num_ticks_per_second = (u64)(atu_ntp.cycle_period_usec *
			NSEC_PER_USEC * USER_HZ) << NTP_SCALE_SHIFT;

	num_ticks_per_second += atu_ntp.ntp_tick_adj;

	num_ticks_per_second += atu_ntp.time_freq;

	atu_ntp.nsec_per_cycle = div_u64_rem(num_ticks_per_second,
					 HZ, &remainder) >> NTP_SCALE_SHIFT;
	new_base = div_u64_rem(num_ticks_per_second, NTP_INTERVAL_FREQ,
								&remainder);

	/* update shifted_nsecs_per_cycle */
	atu_ntp.shifted_nsecs_per_cycle += new_base -
					atu_ntp.shifted_nsecs_per_cycle_ref;

	atu_ntp.shifted_nsecs_per_cycle_ref = new_base;
}

static inline s64 atu_calc_freq_adj(s64 offset, long secs)
{
	s32 remainder;
	/* check lapsed seconds with in perimitted range of update intervals */
	if (secs < MINSEC || secs > MAXSEC)
		return 0;

	/* If it is in not in FLL mode, we won't adjust frequency */
	if (!(atu_ntp.time_status & STA_FLL))
		return 0;

	return div_s64_rem(offset << (NTP_SCALE_SHIFT - SHIFT_FLL),
							secs, &remainder);
}

static void atu_ntp_offset_update(s64 offset)
{
	s32 remainder;
	/* check offset is with in allowed range */
	offset = inrange_val(MAXPHASE, offset, -MAXPHASE);
	atu_ntp.time_offset = div_s64_rem(offset << NTP_SCALE_SHIFT,
				NTP_INTERVAL_FREQ, &remainder);
}

static void atu_ntp_offset_freq_adjust(s64 offset)
{
	s64 freq_adj;
	long secs;

	/* get the update interval time and update ref time */
	secs = atu_get_seconds() - atu_ntp.time_reftime;
	atu_ntp.time_reftime = secs + atu_ntp.time_reftime;

	/* If freq is in locked state, then we wont do freq adjustments */
	if (atu_ntp.time_status & STA_FREQHOLD)
		secs = 0;

	freq_adj = atu_calc_freq_adj(offset, secs);

	/* if update interval is long then clamp to some value,
	   such that it won't mess PLL adjustments too much */
	if (secs > (1 << (SHIFT_PLL + 1 + atu_ntp.time_constant)))
		secs = 1 << (SHIFT_PLL + 1 + atu_ntp.time_constant);

	freq_adj += (offset * secs) <<
			(NTP_SCALE_SHIFT - 2 *
			 (SHIFT_PLL + 2 + atu_ntp.time_constant));

	atu_ntp.time_freq = inrange_val(MAXFREQ_SCALED,
			(freq_adj + atu_ntp.time_freq), -MAXFREQ_SCALED);

}


void atu_ntp_reset(void)
{
	atu_ntp.time_adjust = 0;
	atu_ntp.time_status |= STA_UNSYNC;
	atu_ntp.time_maxerror = NTP_PHASE_LIMIT;
	atu_ntp.time_esterror = NTP_PHASE_LIMIT;

	atu_ntp_shifted_nsecs_per_cycle_update();

	/* update shifted_nsecs_per_cycle to last update value */
	atu_ntp.shifted_nsecs_per_cycle	= atu_ntp.shifted_nsecs_per_cycle_ref;
	atu_ntp.time_offset = 0;

}


void atu_ntp_param_update_per_second(void)
{
	s64 delta;

	atu_ntp.time_maxerror += MAXFREQ / NSEC_PER_USEC;

	if (atu_ntp.time_maxerror > NTP_PHASE_LIMIT) {
		atu_ntp.time_maxerror = NTP_PHASE_LIMIT;
		atu_ntp.time_status |= STA_UNSYNC;
	}

	atu_ntp.shifted_nsecs_per_cycle = atu_ntp.shifted_nsecs_per_cycle_ref;

	delta = shift_right(atu_ntp.time_offset,
			SHIFT_PLL + atu_ntp.time_constant);
	atu_ntp.time_offset -= delta;
	atu_ntp.shifted_nsecs_per_cycle += delta;


	if (!atu_ntp.time_adjust)
		return;

	if (atu_ntp.time_adjust > ATU_NTP_MAX_TICK_ADJ) {
		atu_ntp.time_adjust -= ATU_NTP_MAX_TICK_ADJ;
		atu_ntp.shifted_nsecs_per_cycle += ATU_NTP_MAX_TICK_ADJ_SCALED;
		return;
	}

	if (atu_ntp.time_adjust < -ATU_NTP_MAX_TICK_ADJ) {
		atu_ntp.time_adjust += ATU_NTP_MAX_TICK_ADJ;
		atu_ntp.shifted_nsecs_per_cycle -= ATU_NTP_MAX_TICK_ADJ_SCALED;
		return;
	}

	atu_ntp.shifted_nsecs_per_cycle += (s64)(atu_ntp.time_adjust *
	     NSEC_PER_USEC / NTP_INTERVAL_FREQ) << NTP_SCALE_SHIFT;

	atu_ntp.time_adjust = 0;
}


static inline void atu_ntp_status_update(struct timex *txc)
{

	/* If local time status is PLL and ntp's time status FLL,
	   then update status as not in sync */
	if ((atu_ntp.time_status & STA_PLL) && !(txc->status & STA_PLL)) {
		atu_ntp.time_state = TIME_OK;
		atu_ntp.time_status = STA_UNSYNC;
	}

	/* If PLL is just selected then we have to update the reference time */
	if (!(atu_ntp.time_status & STA_PLL) && (txc->status & STA_PLL))
		atu_ntp.time_reftime = atu_get_seconds();

	/* we intrested only in related status bits */
	atu_ntp.time_status &= STA_RONLY;
	atu_ntp.time_status |= txc->status & ~STA_RONLY;

}

static inline void adjtimex_modes_handler(struct timex *txc)
{
	if (txc->modes & ADJ_STATUS)
		atu_ntp_status_update(txc);

	if (txc->modes & ADJ_NANO)
		atu_ntp.time_status |= STA_NANO;

	if (txc->modes & ADJ_MICRO)
		atu_ntp.time_status &= ~STA_NANO;

	if (txc->modes & ADJ_MAXERROR)
		atu_ntp.time_maxerror = txc->maxerror;

	if (txc->modes & ADJ_ESTERROR)
		atu_ntp.time_esterror = txc->esterror;

	if (txc->modes & ADJ_FREQUENCY) {
		atu_ntp.time_freq = txc->freq * PPM_SCALE;
		atu_ntp.time_freq = inrange_val(MAXFREQ_SCALED,
				atu_ntp.time_freq, -MAXFREQ_SCALED);
	}

	if (txc->modes & ADJ_TIMECONST) {
		atu_ntp.time_constant = txc->constant;
		if (!(atu_ntp.time_status & STA_NANO))
			atu_ntp.time_constant += 4;
		atu_ntp.time_constant = inrange_val((long)MAXTC,
					atu_ntp.time_constant, 0l);
	}


	if (txc->modes & ADJ_OFFSET) {
		s64 offset;
		if (!(atu_ntp.time_status & STA_PLL))
			return;

		offset = txc->offset;

		if (!(atu_ntp.time_status & STA_NANO))
			offset *= NSEC_PER_USEC;

		/* Adjust time_offset for the given offset */
		atu_ntp_offset_update(offset);

		/* Adjust time_freq for the given offset */
		atu_ntp_offset_freq_adjust(offset);
	}

	if (txc->modes & ADJ_TICK)
		atu_ntp.cycle_period_usec = txc->tick;

	/* we need to adjust shifted_nsecs_per_cycle in case of
	   ADJ_TICK, ADJ_FREQUENCY and ADJ_OFFSET modes */
	if (txc->modes & (ADJ_TICK|ADJ_FREQUENCY|ADJ_OFFSET))
		atu_ntp_shifted_nsecs_per_cycle_update();

}


static inline int atu_set_time_offset(struct timex *txc)
{
	int result;
	struct timespec offset_time;
	offset_time.tv_sec  = txc->time.tv_sec;
	offset_time.tv_nsec = txc->time.tv_usec;
	if (!(txc->modes & ADJ_NANO))
		offset_time.tv_nsec *= 1000;

	result = atu_tm_add_offset(&offset_time);

	return result;
}


int do_atu_adjtimex(struct timex *txc)
{
	struct timespec ts;
	int result;

	if (txc->modes & ADJ_ADJTIME) {
		/* ADJTIME's single shot must not be used
		   with any other mode bits */
		if (!(txc->modes & ADJ_OFFSET_SINGLESHOT))
			return -EINVAL;
	} else {
		/* ADJ_TIMEX mode */
		/* if the tick duaration is deveated more than
		 * 15% then treat it as invalid data */
		if (txc->modes & ADJ_TICK &&
		    (txc->tick <  850000/USER_HZ ||
		     txc->tick > 1150000/USER_HZ))
			return -EINVAL;
	}

	if (txc->modes & ADJ_SETOFFSET) {
		result = atu_set_time_offset(txc);
		/* If error occured then return */
		if (result)
			return result;
	}

	spin_lock(&atu_clk_lock);

	if (txc->modes & ADJ_ADJTIME) {
		long save_adjust = atu_ntp.time_adjust;

		/* This is not part of time adjust, it is a one and time
		   independent one. After this update will return back old
		   time_adjust */
		if (!(txc->modes & ADJ_OFFSET_READONLY))
			atu_ntp.time_adjust = txc->offset;

		txc->offset = save_adjust;
	} else {

		if (txc->modes)
			adjtimex_modes_handler(txc);

		txc->offset = shift_right(atu_ntp.time_offset *
				NTP_INTERVAL_FREQ, NTP_SCALE_SHIFT);

		if (!(atu_ntp.time_status & STA_NANO))
			txc->offset /= NSEC_PER_USEC;
	}

	if (atu_ntp.time_status & (STA_UNSYNC|STA_CLOCKERR))
		result = TIME_ERROR;
	else
		result = TIME_OK;

	/* fill txc with possible/available data */
	txc->freq = shift_right((atu_ntp.time_freq >> PPM_SCALE_INV_SHIFT) *
				 PPM_SCALE_INV, NTP_SCALE_SHIFT);
	txc->maxerror = atu_ntp.time_maxerror;
	txc->esterror = atu_ntp.time_esterror;
	txc->status = atu_ntp.time_status;
	txc->constant = atu_ntp.time_constant;
	txc->precision = 1;
	txc->tolerance = MAXFREQ_SCALED / PPM_SCALE;
	txc->tick = atu_ntp.cycle_period_usec;
	txc->tai = 0;

	txc->ppsfreq = 0;
	txc->jitter = 0;
	txc->shift = 0;
	txc->stabil = 0;
	txc->jitcnt = 0;
	txc->calcnt = 0;
	txc->errcnt = 0;
	txc->stbcnt = 0;

	/* update time */
	atu_getnstimeofday(&ts);
	txc->time.tv_sec = ts.tv_sec;
	txc->time.tv_usec = ts.tv_nsec;
	if (!(atu_ntp.time_status & STA_NANO))
		txc->time.tv_usec /= NSEC_PER_USEC;

	spin_unlock(&atu_clk_lock);

	return result;
}


void __init atu_ntp_init(void)
{
	atu_ntp_reset();
}
