/*
 *  Atu Clock Maintainer
 *
 * Copyright (C) 2015 Imagination Technologies Ltd.
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 */

#include <linux/export.h>
#include <linux/module.h>
#include <linux/spinlock.h>

#include "atu_clk_maintainer.h"
#include "atu_clk_ntp.h"
#include "atu_chardev.h"

/* Structure holding internal clk managing values. */
/* TODO: move atu_time into struct atu_clk_mtner */
struct atu_clk_maintainer {
	struct	timecounter *atu_timecntr;
	int	shift;
	u32	mult;
	cycle_t clk_cycles_per_ntp_cycle;
	cycle_t	shifted_ns_per_ntp_cycle;
	s64	shifted_remain_ns_per_ntp_cycle;
	/* NTP_SCALE_SHIFT bit shfted error */
	s64	tm_error;
	/* error shift with respect to current clock's
	   shift(NTP_SCALE_SHIFT - clock shift) */
	int	tm_error_shift;
};

/* ATU wall clock variable */
static struct timespec  atu_time;


/* Lock variable used while access to critical code base */
spinlock_t atu_clk_lock;

static struct atu_clk_maintainer atu_clk_mtner;

static struct timecounter fake_timecntr;

static struct cyclecounter fake_cyclecntr;

/**
 * atuclock_cyc2ns - converts atu cycles to nanoseconds
 * @cycles:	cycles
 * @mult:	cycle to nanosecond multiplier
 * @shift:	cycle to nanosecond divisor (power of two)
 *
 * Converts cycles to nanoseconds, using the given mult and shift.
 *
 * XXX - This could use some mult_lxl_ll() asm optimization
 */
static inline s64 atuclock_cyc2ns(cycle_t cycles, u32 mult, u32 shift)
{
	return ((u64) cycles * mult) >> shift;
}

/* we have to be very cautious while rounding off the values
   in scaled calculations */
static inline u64 do_div_near_round_val(u64 numerator, u64 denominator)
{
	u64 result = 0;
	/* To acheive best nearest val we will add 0.5 to
	   (numerator/denominator), so that we will consider fraction's first
	    digit while rounding off */

	/* to make sure we wont loose fraction part data we will add some
	   value to the numerator before division, such that after dividing
	   the added result with denominator we will acheive above logic
	   (numerator/denominator) + 0.5 =
				(numerator + 0.5 * denominator) / denominator

	*/
	result = denominator >> 2;
	result += numerator;
	do_div(result, denominator);

	return result;
}


static void atu_clk_mtner_setup_internals(struct timecounter *patu_timecntr)
{
	cycle_t clk_cycle;
	u64 tmp, ntp_ns_per_cycle;

	if (!patu_timecntr) {
		pr_info("ATU Clock is not yet initialised\n");
		return;
	}

	atu_clk_mtner.atu_timecntr = patu_timecntr;

	/* clear the error */
	atu_clk_mtner.tm_error = 0;
	atu_clk_mtner.tm_error_shift = NTP_SCALE_SHIFT -
					patu_timecntr->cc->shift;

	tmp = NTP_INTERVAL_LENGTH;
	tmp <<= patu_timecntr->cc->shift;
	ntp_ns_per_cycle = tmp;

	tmp = do_div_near_round_val(tmp, patu_timecntr->cc->mult);
	if (tmp == 0)
		tmp = 1;

	clk_cycle = (cycle_t) tmp;
	atu_clk_mtner.clk_cycles_per_ntp_cycle = clk_cycle;

	atu_clk_mtner.shifted_ns_per_ntp_cycle =
		(u64) clk_cycle * patu_timecntr->cc->mult;
	atu_clk_mtner.shifted_remain_ns_per_ntp_cycle =
		ntp_ns_per_cycle - atu_clk_mtner.shifted_ns_per_ntp_cycle;

	atu_clk_mtner.shift = patu_timecntr->cc->shift;

	atu_clk_mtner.mult = patu_timecntr->cc->mult;

	/* Update cycle_last with current read value */
	patu_timecntr->cycle_last = patu_timecntr->cc->read(patu_timecntr->cc);

}

static inline s64 atu_tm_get_ns(void)
{
	cycle_t ticks_now, ticks_delta;

	/* read present clock ticks */
	ticks_now =
	atu_clk_mtner.atu_timecntr->cc->read(atu_clk_mtner.atu_timecntr->cc);

	/* calculate the ticks delta since the last atu_update_clk_time: */
	ticks_delta = (ticks_now - atu_clk_mtner.atu_timecntr->cycle_last) &
			atu_clk_mtner.atu_timecntr->cc->mask;

	/* convert to nanoseconds */
	return atuclock_cyc2ns(ticks_delta, atu_clk_mtner.mult,
				  atu_clk_mtner.shift);
}


int atu_get_mult_shift_val(__u32 *pmult, __u32 *pshift)
{
	spin_lock(&atu_clk_lock);
	*pmult = atu_clk_mtner.mult;
	*pshift = atu_clk_mtner.shift;
	spin_unlock(&atu_clk_lock);

	return 0;
}


/* It will update the latest clock's tick to the clk time */
static void atu_time_refresh(void)
{
	cycle_t cycle_now, cycle_delta;
	s64 nsec;

	if (!atu_clk_mtner.atu_timecntr) {
		pr_debug("ATU clock is NULL\n");
		return;
	}

	cycle_now =
	atu_clk_mtner.atu_timecntr->cc->read(atu_clk_mtner.atu_timecntr->cc);

	cycle_delta = (cycle_now - atu_clk_mtner.atu_timecntr->cycle_last) &
			atu_clk_mtner.atu_timecntr->cc->mask;
	atu_clk_mtner.atu_timecntr->cycle_last = cycle_now;

	nsec = atuclock_cyc2ns(cycle_delta, atu_clk_mtner.mult,
				  atu_clk_mtner.shift);

	timespec_add_ns(&atu_time, nsec);
}

void atu_getnstimeofday(struct timespec *ts)
{
	s64 nsecs;

	spin_lock(&atu_clk_lock);
	*ts = atu_time;
	nsecs = atu_tm_get_ns();
	spin_unlock(&atu_clk_lock);

	timespec_add_ns(ts, nsecs);
}

__u64 get_current_atu_time(void)
{
	__u64 nsecs;
	struct timespec ts;

	spin_lock(&atu_clk_lock);
	ts = atu_time;
	nsecs = atu_tm_get_ns();
	spin_unlock(&atu_clk_lock);

	nsecs += (ts.tv_sec * NSEC_PER_SEC) + (ts.tv_nsec);

	/* convert nsecs to atu units */
	nsecs = nsecs * (ATU_UNIT/NSEC_PER_SEC);

	return nsecs;
}
EXPORT_SYMBOL(get_current_atu_time);


int do_atu_settimeofday(const struct timespec *ts)
{

	if ((unsigned long)ts->tv_nsec >= NSEC_PER_SEC)
		return -EINVAL;

	spin_lock(&atu_clk_lock);

	/* refresh the time so that it will update
	   clock's last cycle to present value */
	atu_time_refresh();

	atu_time = *ts;

	atu_clk_mtner.tm_error = 0;
	atu_ntp_reset();

	spin_unlock(&atu_clk_lock);

	return 0;
}


int atu_tm_add_offset(struct timespec *ts)
{

	if ((unsigned long)ts->tv_nsec >= NSEC_PER_SEC)
		return -EINVAL;

	spin_lock(&atu_clk_lock);

	atu_time_refresh();

	atu_time = timespec_add(atu_time, *ts);

	atu_clk_mtner.tm_error = 0;
	atu_ntp_reset();

	spin_unlock(&atu_clk_lock);

	return 0;
}


static int change_timecounter(void *data)
{
	struct timecounter *new;
	new = (struct timecounter *) data;

	atu_time_refresh();

	atu_clk_mtner_setup_internals(new);

	atu_ntp_reset();
	return 0;
}


void atu_tm_notify(struct timecounter *patu_timecntr)
{
	spin_lock(&atu_clk_lock);

	if (atu_clk_mtner.atu_timecntr == patu_timecntr)
		return;

	if (patu_timecntr == 0x0)
		patu_timecntr = &fake_timecntr;

	change_timecounter((void *)patu_timecntr);

	spin_unlock(&atu_clk_lock);
}


unsigned long atu_get_seconds(void)
{
	return atu_time.tv_sec;
}


__s32 frc_cnt_to_atu(__u32 frccnt, __u64 *patu)
{
	if (patu == 0x0)
		return -1;

	if (frccnt > atu_clk_mtner.atu_timecntr->cc->mask)
		return -1;

	spin_lock(&atu_clk_lock);

	*patu = ((((__u64)frccnt * atu_clk_mtner.mult) >> atu_clk_mtner.shift) *
		(ATU_UNIT/ATU_NSEC));

	spin_unlock(&atu_clk_lock);

	return 0;
}
EXPORT_SYMBOL(frc_cnt_to_atu);


__s32 atu_to_frc_cnt(__u64 atu_val, __u32 *pfrc_cnt)
{
	__u64 frc_cnt = 0;

	if (pfrc_cnt == 0x0)
		return -1;

	spin_lock(&atu_clk_lock);

	frc_cnt = do_div_near_round_val(((atu_val * (ATU_NSEC/ATU_UNIT)) <<
			atu_clk_mtner.shift), atu_clk_mtner.mult);

	spin_unlock(&atu_clk_lock);

	if (frc_cnt > atu_clk_mtner.atu_timecntr->cc->mask)
		return -1;

	*pfrc_cnt = frc_cnt;

	return 0;
}
EXPORT_SYMBOL(atu_to_frc_cnt);

#if 0 /* FUTURE_ATU_API */
__s32 relative_atu_to_frc_cnt(__u64 atu, __u32 *pfrc)
{
	__s32 dir = 0;
	__u64 cur_atu = 0, frc_cnt = 0;
	__s64 atu_diff = 0;

	if (pfrc == 0x0)
		return 0;

	/* get current atu time */
	cur_atu = get_current_atu_time();

	if (atu < cur_atu) {
		atu_diff = cur_atu - atu;
		dir = -1;
	} else {
		atu_diff = atu - cur_atu;
		dir = 1;
	}

	spin_lock(&atu_clk_lock);

	frc_cnt  = do_div_near_round_val(((atu_diff * (ATU_NSEC/ATU_UNIT)) <<
			atu_clk_mtner.shift), atu_clk_mtner.mult);

	spin_unlock(&atu_clk_lock);

	if (frc_cnt > atu_clk_mtner.atu_timecntr->cc->mask)
		return 0;

	*pfrc = frc_cnt;

	return dir;
}
EXPORT_SYMBOL(relative_atu_to_frc_cnt);


static __s32 frc_cnt_to_relative_atu(__u32 frc, __u64 *patu, __s32 dir)
{
	__u64 frccnt = 0;
	__u64 frc_atu = 0;
	__u64 cur_atu = 0;

	if (patu == 0x0)
		return -1;

	if (frc > atu_clk_mtner.atu_timecntr->cc->mask)
		return -1;

	if (!(dir == 1 || dir == -1))
		return -1;

	/* get current atu time */
	cur_atu = get_current_atu_time();

	spin_lock(&atu_clk_lock);

	frc_atu = (((frccnt * atu_clk_mtner.mult) >> atu_clk_mtner.shift) *
		(ATU_UNIT/ATU_NSEC));

	spin_unlock(&atu_clk_lock);

	/* Check time won't go to negative value */
	if (dir == -1 && (frc_atu > cur_atu))
		return -1;

	*patu = cur_atu + (frc_atu * dir);

	return 0;
}
#endif /* FUTURE_ATU_API */




static __always_inline int atu_tm_big_adj_clk(s64 *clk_cycle,
						 s64 *ticks)
{
	s64 ntp_error, error;
	u32 look_ahead, shift;
	s32 mult = 1;
	s64 tm_error;

	error = atu_clk_mtner.tm_error >> atu_clk_mtner.tm_error_shift;
	tm_error = error >> atu_clk_mtner.shift;

	tm_error = abs(tm_error);

	/* we will try to adjust around 1msec in one sec */
	/* tm_error / (1msec/1sec) <==>
	   tm_error / (10^6 usec / (NTP_INTERVAL_LENGTH)) */
	tm_error *= NTP_INTERVAL_LENGTH;
	tm_error = do_div_near_round_val(tm_error, USEC_PER_SEC);

	for (look_ahead = 0; tm_error > 0; look_ahead++)
		tm_error >>= 1;

	ntp_error = get_ntp_shifted_nsecs_per_cycle() >>
				(atu_clk_mtner.tm_error_shift);
	ntp_error -= atu_clk_mtner.shifted_ns_per_ntp_cycle;
	error = ((error - ntp_error) >> look_ahead) + ntp_error;

	if (error < 0) {
		error = -error;
		*clk_cycle = -*clk_cycle;
		*ticks = -*ticks;
		mult = -1;
	}
	for (shift = 0; error > atu_clk_mtner.clk_cycles_per_ntp_cycle; shift++)
		error >>= 1;

	*clk_cycle <<= shift;
	*ticks <<= shift;
	return mult << shift;

}


static void atu_tm_adj_clk(s64 ticks)
{
	s64 error, clk_cycle = atu_clk_mtner.clk_cycles_per_ntp_cycle;
	int mult;

	error = atu_clk_mtner.tm_error >> (atu_clk_mtner.tm_error_shift - 1);
	if (error > clk_cycle) {
		if (likely(error <= clk_cycle<<2))
			mult = 1;
		else
			mult = atu_tm_big_adj_clk(&clk_cycle, &ticks);
	} else if (error < -clk_cycle) {
		if (likely(error >= -clk_cycle<<2)) {
			mult = -1;
			clk_cycle = -clk_cycle;
			ticks = -ticks;
		} else
			mult = atu_tm_big_adj_clk(&clk_cycle, &ticks);
	} else
		return;

	atu_clk_mtner.mult += mult;
	atu_clk_mtner.shifted_ns_per_ntp_cycle += clk_cycle;
	atu_time.tv_nsec -= (ticks >> atu_clk_mtner.shift);
	atu_clk_mtner.tm_error -= (clk_cycle - ticks) <<
				atu_clk_mtner.tm_error_shift;
}



static cycle_t calculate_remainder_ticks(cycle_t ticks)
{
	u64 no_cycles = ticks;
	u64 clk_cycle = atu_clk_mtner.clk_cycles_per_ntp_cycle;
	s64 tick_error = 0;

	/* get the no clk cycles per ntp cycle in the given ticks */
	do_div(no_cycles, clk_cycle);

	/* subtract the no. of rounded cycles from ticks */
	ticks -= (no_cycles * atu_clk_mtner.clk_cycles_per_ntp_cycle);

	/* add the no. of clk cycles to the cycle_last */
	atu_clk_mtner.atu_timecntr->cycle_last +=
		(no_cycles * atu_clk_mtner.clk_cycles_per_ntp_cycle);

	/* add the no.of clk cycles to nano seconds */
	atu_time.tv_nsec += (no_cycles *
		atu_clk_mtner.shifted_ns_per_ntp_cycle) >> atu_clk_mtner.shift;

	/* if the calculated nano second overflows, update sec counter */
	/* if there is an overflow of nano seconds we will try to
	   update/sync ntp's params */
	while (atu_time.tv_nsec >= NSEC_PER_SEC) {
		atu_time.tv_nsec -= NSEC_PER_SEC;
		atu_time.tv_sec++;
		atu_ntp_param_update_per_second();
	}

	/* add the tick error deviation of whole ticks to ntp error */
	tick_error += get_ntp_shifted_nsecs_per_cycle();
	tick_error -=
		(atu_clk_mtner.shifted_ns_per_ntp_cycle +
		atu_clk_mtner.shifted_remain_ns_per_ntp_cycle) <<
				(atu_clk_mtner.tm_error_shift);

	atu_clk_mtner.tm_error = (no_cycles * tick_error);

	/* return the left over ticks count */
	return ticks;


}



static void atu_update_clk_time(void)
{
	cycle_t ticks;
	cycle_t curticks;

	if (!atu_clk_mtner.atu_timecntr) {
		pr_debug("ATU CLOCK not yet Initialised\n");
		return;
	}

	curticks =
	atu_clk_mtner.atu_timecntr->cc->read(atu_clk_mtner.atu_timecntr->cc);

	ticks = (curticks - atu_clk_mtner.atu_timecntr->cycle_last) &
					atu_clk_mtner.atu_timecntr->cc->mask;

	ticks = calculate_remainder_ticks(ticks);

	/* correct the clock */
	atu_tm_adj_clk(ticks);

	/* if tv_nsec is -ve we will adjust that as error */
	if (unlikely((s64)atu_time.tv_nsec < 0)) {
		s64 neg = -(s64)atu_time.tv_nsec;
		atu_time.tv_nsec = 0;
		atu_clk_mtner.tm_error += neg << atu_clk_mtner.tm_error_shift;
	}

	/* This won't happen but as a precaution */
	if (unlikely(atu_time.tv_nsec >= NSEC_PER_SEC)) {
		atu_time.tv_nsec -= NSEC_PER_SEC;
		atu_time.tv_sec++;
		atu_ntp_param_update_per_second();
	}

}



void atu_time_update(unsigned long ticks)
{
	spin_lock(&atu_clk_lock);
	atu_update_clk_time();
	spin_unlock(&atu_clk_lock);
}

static
cycle_t fake_cyclecntr_read(const struct cyclecounter *patu_cycle_counter)
{
	return 0;
}

static void fake_timecounter_init(void)
{
	fake_cyclecntr.mask = 0xFFFFFF;
	fake_cyclecntr.read = fake_cyclecntr_read;
	fake_cyclecntr.mult = 0x1;
	fake_cyclecntr.shift = 0x0;

	timecounter_init(&fake_timecntr, &fake_cyclecntr, 0x0);

	return;
}

static int __init atu_tm_init(void)
{
	struct timecounter *patu_time_cntr = 0x0;

	/* initialise the spin lock */
	spin_lock_init(&atu_clk_lock);

	spin_lock(&atu_clk_lock);

	atu_chardev_init();

	fake_timecounter_init();

	if (patu_time_counter)
		patu_time_cntr = patu_time_counter;
	else
		patu_time_cntr = &fake_timecntr;

	atu_ntp_init();

	atu_clk_mtner_setup_internals(patu_time_cntr);

	atu_time.tv_sec = 0;
	atu_time.tv_nsec = 0;

	spin_unlock(&atu_clk_lock);

	return 0;
}

static void __exit atu_tm_exit(void)
{
	atu_chardev_remove();
}


module_init(atu_tm_init);
module_exit(atu_tm_exit);

MODULE_DESCRIPTION("ATU Clock Maintainer");
MODULE_AUTHOR("Krishna.Badam@imgtec.com");
MODULE_LICENSE("GPL v2");
