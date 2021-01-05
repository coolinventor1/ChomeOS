// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright(C) 2020 Arm Limited. All rights reserved.
 * Author: Daniel Kiss <daniel.kiss@arm.com>
 */

#include <linux/coresight.h>
#include <linux/coresight-pmu.h>
#include <linux/cpumask.h>
#include <linux/device.h>
#include <linux/init.h>
#include <linux/list.h>
#include <linux/percpu-defs.h>
#include <linux/perf_event.h>
#include <linux/slab.h>
#include <linux/stringhash.h>
#include <linux/types.h>
#include <linux/workqueue.h>

#include "coresight-etm-perf-polling.h"

struct polling_event_list {
	struct perf_event *perf_event;
	struct etm_event_data *etm_event_data;
	struct perf_output_handle *ctx_handle;
	struct list_head list;
};

struct polling {
	int cpu;
	atomic64_t jitter;
	atomic64_t starttime;
	atomic64_t wakeup;
	struct list_head polled_events;
	struct delayed_work delayed_work;
};

static atomic_t period;
static spinlock_t spinlock_re;
static struct list_head registered_events;

static DEFINE_PER_CPU(struct polling, Polling);

static ssize_t period_show(struct device *dev, struct device_attribute *attr,
			   char *buf)
{
	int temp;
	temp = atomic_read(&period);
	return sprintf(buf, "%i\n", temp);
}

static ssize_t period_store(struct device *dev, struct device_attribute *attr,
			    const char *buf, size_t count)
{
	int temp = 0;
	if ((1 == sscanf(buf, "%i", &temp)) && (temp >= 0)) {
		atomic_set(&period, temp);
	}
	return count;
}

static ssize_t jitter_show(struct device *dev, struct device_attribute *attr,
			   char *buf)
{
	int cpu, ret;
	ret = sprintf(buf, "cpu\tjitter[ms]\n");
	for_each_possible_cpu (cpu) {
		s64 temp;
		struct polling *p = per_cpu_ptr(&Polling, cpu);
		temp = atomic64_read(&p->jitter);
		ret += sprintf(buf + ret, "%i\t%li\n", cpu, temp);
	}
	return ret;
}

static ssize_t jitter_store(struct device *dev, struct device_attribute *attr,
			    const char *buf, size_t count)
{
	int cpu;
	for_each_possible_cpu (cpu) {
		struct polling *p = per_cpu_ptr(&Polling, cpu);
		atomic64_set(&p->jitter, 0);
	}
	return count;
}

static ssize_t wakeup_show(struct device *dev, struct device_attribute *attr,
			   char *buf)
{
	int cpu, ret;
	ret = sprintf(buf, "cpu\twakeup count\n");
	for_each_possible_cpu (cpu) {
		s64 temp;
		struct polling *p = per_cpu_ptr(&Polling, cpu);
		temp = atomic64_read(&p->wakeup);
		ret += sprintf(buf + ret, "%i\t%li\n", cpu, temp);
	}
	return ret;
}

static ssize_t wakeup_store(struct device *dev, struct device_attribute *attr,
			    const char *buf, size_t count)
{
	int cpu;
	for_each_possible_cpu (cpu) {
		struct polling *p = per_cpu_ptr(&Polling, cpu);
		atomic64_set(&p->wakeup, 0);
	}
	return count;
}

static struct device_attribute polling_attributes[] = {
	{ { "period", 0644 }, &period_show, &period_store },
	{ { "jitter", 0644 }, &jitter_show, &jitter_store },
	{ { "wakeup", 0644 }, &wakeup_show, &wakeup_store },
};

static struct attribute *polling_attrs[] = {
	&polling_attributes[0].attr,
	&polling_attributes[1].attr,
	&polling_attributes[2].attr,
	NULL,
};

ATTRIBUTE_GROUPS(polling);

// clang-format off
struct coresight_device polling_device = {
	.dev = {
		.init_name = "polling",
		.bus = &coresight_bustype,
		.groups = polling_groups,
	}
};
// clang-format on

static inline void polling_sched_worker(struct polling *p)
{
	int tickrate = atomic_read(&period);
	if (!list_empty(&p->polled_events) && (tickrate > 0)) {
		schedule_delayed_work_on(p->cpu, &p->delayed_work,
					 msecs_to_jiffies(tickrate));
		atomic64_set(&p->starttime, ktime_get_ns());
	}
}

static inline void polling_update_jitter(struct polling *p, u64 now)
{
	s64 delta, jitter, start;
	int tickrate = atomic_read(&period);
	if (tickrate == 0)
		return;
	start = atomic64_read(&p->starttime);
	WARN_ON(now <= start);
	delta = (now - start) / 1000 / 1000;
	jitter = abs(delta - tickrate);
	if (atomic64_read(&p->jitter) < jitter)
		atomic64_set(&p->jitter, jitter);
}

/*
 * Adds the event to the polled events list.
 */
void etm_perf_polling_event_start(struct perf_event *event,
				  struct etm_event_data *etm_event_data,
				  struct perf_output_handle *ctx_handle)
{
	int cpu = smp_processor_id();
	struct polling *p = per_cpu_ptr(&Polling, cpu);
	struct polling_event_list *element;
	struct list_head *i, *tmp;
	WARN_ON(p->cpu != cpu);

	spin_lock(&spinlock_re);
	list_for_each_safe (i, tmp, &registered_events) {
		element = list_entry(i, struct polling_event_list, list);
		if (element->ctx_handle == ctx_handle) {
			element->perf_event = event;
			element->etm_event_data = etm_event_data;
			list_del(&element->list);
			spin_unlock(&spinlock_re);
			list_add(&element->list, &p->polled_events);
			polling_sched_worker(p);
			return;
		}
	}
	spin_unlock(&spinlock_re);
}

/*
 * Removes the event from the to be polled events list.
 */
void etm_perf_polling_event_stop(struct perf_event *event)
{
	int cpu = smp_processor_id();
	struct list_head *i, *tmp;
	struct polling *p = per_cpu_ptr(&Polling, cpu);
	u64 now = ktime_get_ns();
	WARN_ON(p->cpu != cpu);

	list_for_each_safe (i, tmp, &p->polled_events) {
		struct polling_event_list *element =
			list_entry(i, struct polling_event_list, list);
		if (element->perf_event == event) {
			list_del(&element->list);
			element->perf_event = NULL;
			element->etm_event_data = NULL;
			spin_lock(&spinlock_re);
			list_add(&element->list, &registered_events);
			spin_unlock(&spinlock_re);
			if (list_empty(&p->polled_events)) {
				cancel_delayed_work(&p->delayed_work);
			}
			polling_update_jitter(p, now);
			return;
		}
	}
}

/*
 * The polling work process is a workqueue job which periodically
 * woken up to update the perf aux buffer from the etm shrink.
 */
static void etm_perf_polling_worker(struct work_struct *work)
{
	unsigned long flags;
	int cpu = smp_processor_id();
	struct polling *p = per_cpu_ptr(&Polling, cpu);
	struct list_head *i, *tmp;
	u64 now = ktime_get_ns();

	if (!atomic_read(&period))
		return;

	/* 
	 * Scheduling would do the same from the perf hooks,
	 * this should be done in one go.
	 */
	local_irq_save(flags);
	preempt_disable();
	/* perf structs requires rcu lock */
	rcu_read_lock();

	polling_update_jitter(p, now);
	polling_sched_worker(p);
	atomic64_inc(&p->wakeup);

	list_for_each_safe (i, tmp, &p->polled_events) {
		struct list_head *path;
		struct coresight_device *sink;
		struct polling_event_list *element =
			list_entry(i, struct polling_event_list, list);

		path = etm_event_cpu_path(element->etm_event_data, cpu);
		if (WARN_ON(!path))
			continue;
		sink = coresight_get_sink(path);
		if (WARN_ON(!sink))
			continue;
		if (sink_ops(sink)->update_buffer) {
			int size;
			size = sink_ops(sink)->update_buffer(
				sink, element->ctx_handle,
				element->etm_event_data->snk_config);
			WARN_ON(size < 0);
			if (size > 0) {
				struct etm_event_data *new_event_data;

				perf_aux_output_end(element->ctx_handle, size);
				new_event_data = perf_aux_output_begin(
					element->ctx_handle,
					element->perf_event);
				if (WARN_ON(new_event_data == NULL))
					continue;
				element->etm_event_data = new_event_data;
				WARN_ON(new_event_data->snk_config !=
					element->etm_event_data->snk_config);
			}
		}
	}

	rcu_read_unlock();
	preempt_enable();
	local_irq_restore(flags);
}

void etm_perf_polling_handle_register(struct perf_output_handle *handle)
{
	struct polling_event_list *element;

	element = kmalloc(sizeof(*element), GFP_KERNEL);
	if (WARN_ON(!element))
		return;
	memset(element, 0, sizeof(*element));
	element->ctx_handle = handle;
	spin_lock(&spinlock_re);
	list_add(&element->list, &registered_events);
	spin_unlock(&spinlock_re);
}
EXPORT_SYMBOL_GPL(etm_perf_polling_handle_register);

void etm_perf_polling_handle_deregister(struct perf_output_handle *handle)
{
	struct list_head *i, *tmp;

	spin_lock(&spinlock_re);
	list_for_each_safe (i, tmp, &registered_events) {
		struct polling_event_list *element =
			list_entry(i, struct polling_event_list, list);
		if (element->ctx_handle == handle) {
			list_del(&element->list);
			spin_unlock(&spinlock_re);
			kfree(element);
			return;
		}
	}
	spin_unlock(&spinlock_re);
}
EXPORT_SYMBOL_GPL(etm_perf_polling_handle_deregister);

void etm_perf_polling_init(void)
{
	int cpu;
	spin_lock_init(&spinlock_re);
	INIT_LIST_HEAD(&registered_events);
	atomic_set(&period, 0);
	for_each_possible_cpu (cpu) {
		struct polling *p = per_cpu_ptr(&Polling, cpu);
		p->cpu = cpu;
		atomic64_set(&p->jitter, 0);
		atomic64_set(&p->wakeup, 0);
		INIT_LIST_HEAD(&p->polled_events);
		INIT_DELAYED_WORK(&p->delayed_work, etm_perf_polling_worker);
	}

	WARN_ON(!device_register(&polling_device.dev));
}

void etm_perf_polling_exit(void)
{
	int cpu;
	for_each_possible_cpu (cpu) {
		struct polling *p = per_cpu_ptr(&Polling, cpu);
		cancel_delayed_work_sync(&p->delayed_work);
		WARN_ON(!list_empty(&p->polled_events));
	}
	WARN_ON(!list_empty(&registered_events));
}
