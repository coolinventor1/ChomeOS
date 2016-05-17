/*
 * Freeze timer interface
 *
 * Creates functionality similar to RTC alarms, but only for freeze and with low
 * overhead. Does not wake up userspace or cause the resume code to be run.
 *
 * Author: Derek Basehore <dbasehore@chromium.org>
 *
 * Copyright (C) 2016 Google, Inc.
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include <linux/freeze_timer.h>
#include <linux/ktime.h>
#include <linux/spinlock.h>
#include <linux/suspend.h>
#include <linux/timekeeping.h>

static LIST_HEAD(ft_list);
static DEFINE_SPINLOCK(ft_lock);

/* Total time in freeze since the freeze operation started. */
static struct timespec64 freeze_time;
static struct timespec64 next_freeze_event;

static void __add_freeze_timer(struct freeze_timer *ft,
			       bool update_freeze_event)
{
	unsigned long flags;

	if (update_freeze_event)
		ft->expires = timespec64_add(freeze_time, ft->delta);

	spin_lock_irqsave(&ft_lock, flags);
	if (list_empty(&ft_list) ||
	    timespec64_compare(&next_freeze_event, &ft->expires) > 0)
		next_freeze_event = ft->expires;
	list_add_tail(&ft->entry, &ft_list);
	spin_unlock_irqrestore(&ft_lock, flags);
}

static void __del_freeze_timer(struct freeze_timer *ft,
			       bool update_freeze_event)
{
	struct freeze_timer *tmp;
	unsigned long flags;

	spin_lock_irqsave(&ft_lock, flags);
	list_del_init(&ft->entry);
	if (!update_freeze_event) {
		spin_unlock_irqrestore(&ft_lock, flags);
		return;
	}

	if (!list_empty(&ft_list)) {
		tmp = list_first_entry(&ft_list, struct freeze_timer, entry);
		next_freeze_event = tmp->expires;
		list_for_each_entry(tmp, &ft_list, entry) {
			if (timespec64_compare(&next_freeze_event,
					       &tmp->expires) > 0)
				next_freeze_event = tmp->expires;
		}
	}

	spin_unlock_irqrestore(&ft_lock, flags);
}

static void update_freeze_events(void)
{
	struct freeze_timer *tmp;
	unsigned long flags;

	if (list_empty(&ft_list))
		return;


	tmp = list_first_entry(&ft_list, struct freeze_timer, entry);
	next_freeze_event = timespec64_add(freeze_time, tmp->delta);

	spin_lock_irqsave(&ft_lock, flags);
	list_for_each_entry(tmp, &ft_list, entry) {
		tmp->expires = timespec64_add(freeze_time, tmp->delta);
		if (timespec64_compare(&next_freeze_event, &tmp->expires) > 0)
			next_freeze_event = tmp->expires;
	}
	spin_unlock_irqrestore(&ft_lock, flags);
}

bool get_next_freeze_event(struct timespec64 *delta)
{
	if (list_empty(&ft_list))
		return false;

	*delta = next_freeze_event;
	return true;
}
EXPORT_SYMBOL_GPL(next_freeze_event);

void run_freeze_timers(struct timespec64 ts)
{
	struct list_head tmp_list;
	struct freeze_timer *ft, *tmp;
	unsigned long flags;

	WARN_ON_ONCE(!timekeeping_suspended);

	freeze_time = timespec64_add(freeze_time, ts);
	spin_lock_irqsave(&ft_lock, flags);
	list_replace_init(&ft_list, &tmp_list);
	spin_unlock_irqrestore(&ft_lock, flags);

	/* Run the callback for each of the expired timers. */
	list_for_each_entry_safe(ft, tmp, &tmp_list, entry) {
		if (timespec64_compare(&ft->expires, &freeze_time)) {
			ft->function(ft->data);
			/*
			* If the timer wasn't removed in the callback and is
			* periodic, add it back. There's a constant added
			* overhead of calling mod_freeze_timer in the callback,
			* but it works.
			*/
			if (!list_empty(&ft->entry) && ft->periodic) {
				list_del_init(&ft->entry);
				__add_freeze_timer(ft, true);
			}
		} else {
			list_del_init(&ft->entry);
			__add_freeze_timer(ft, false);
		}
	}
}
EXPORT_SYMBOL_GPL(run_freeze_timers);

void init_freeze_timer(struct freeze_timer *ft, void (*fn)(void *), void *data,
		       struct timespec64 delta, bool periodic)
{
	INIT_LIST_HEAD(&ft->entry);
	ft->function = fn;
	ft->data = data;
	ft->delta = delta;
	ft->periodic = periodic;
}
EXPORT_SYMBOL_GPL(init_freeze_timer);

void mod_freeze_timer(struct freeze_timer *ft, struct timespec64 delta,
		     bool periodic)
{
	if (!list_empty(&ft->entry))
		__del_freeze_timer(ft, false);

	ft->delta = delta;
	ft->periodic = periodic;
	__add_freeze_timer(ft, true);
}
EXPORT_SYMBOL_GPL(mod_freeze_timer);

void add_freeze_timer(struct freeze_timer *ft)
{
	BUG_ON(!list_empty(&ft->entry));
	__add_freeze_timer(ft, true);
}
EXPORT_SYMBOL_GPL(add_freeze_timer);

int del_freeze_timer(struct freeze_timer *ft)
{
	if (list_empty(&ft->entry))
		return 1;	

	__del_freeze_timer(ft, true);
	return 0;
}
EXPORT_SYMBOL_GPL(del_freeze_timer);

static int clear_freeze_time(struct notifier_block *nb, unsigned long pm_event,
			     void *unused)
{
	if (pm_event == PM_SUSPEND_PREPARE) {
		freeze_time = (struct timespec64){0, 0};
		next_freeze_event = freeze_time;
		update_freeze_events();
	}

	return NOTIFY_DONE;
}

static struct notifier_block freeze_time_nb = {
	.notifier_call = clear_freeze_time,
};

int __init freeze_timer_init(void)
{
	int ret = register_pm_notifier(&freeze_time_nb);

	if (ret)
		pr_warn("[%s] failed to register PM notifier %d\n", __func__,
			ret);

	return ret;
}

late_initcall(freeze_timer_init);
