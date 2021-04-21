// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright(C) 2021 Arm Limited. All rights reserved.
 * Author: Daniel Kiss <daniel.kiss at arm.com>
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

#include "coresight-etr-perf-polling.h"
#include "coresight-priv.h"
#include "coresight-tmc.h"

#if defined(CONFIG_CORESIGHT_LINK_AND_SINK_TMC) || \
    defined(CONFIG_CORESIGHT_LINK_AND_SINK_TMC_MODULE)

struct polling_event_list {
	struct perf_event *perf_event;
	struct etm_event_data *etm_event_data;
	struct perf_output_handle *ctx_handle;
	void (*tmc_etr_reset_hw)(struct tmc_drvdata *);
	struct list_head list;
};

struct polling {
	int cpu;
	struct list_head polled_events;
	struct delayed_work delayed_work;
};

static atomic_t period;
static spinlock_t spinlock_re;
static struct list_head registered_events;

static DEFINE_PER_CPU(struct polling, polling);

static ssize_t period_show(struct device *dev, struct device_attribute *attr,
			   char *buf)
{
	int temp;
	struct tmc_drvdata *drvdata = dev_get_drvdata(dev->parent);

	if (drvdata->config_type != TMC_CONFIG_TYPE_ETR)
		return -EPERM;

	temp = atomic_read(&period);
	return sprintf(buf, "%i\n", temp);
}

static ssize_t period_store(struct device *dev, struct device_attribute *attr,
			    const char *buf, size_t count)
{
	int temp = 0;
	struct tmc_drvdata *drvdata = dev_get_drvdata(dev->parent);

	if (drvdata->config_type != TMC_CONFIG_TYPE_ETR)
		return -EPERM;

	if ((1 == sscanf(buf, "%i", &temp)) && (temp >= 0))
		atomic_set(&period, temp);
	return count;
}

static DEVICE_ATTR_RW(period);

static struct attribute *coresight_tmc_polling_attrs[] = {
	&dev_attr_period.attr,
	NULL,
};
const struct attribute_group coresight_tmc_polling_group = {
	.attrs = coresight_tmc_polling_attrs,
	.name = "polling",
};
EXPORT_SYMBOL_GPL(coresight_tmc_polling_group);

static inline void polling_sched_worker(struct polling *p)
{
	int tickrate = atomic_read(&period);
	if (!list_empty(&p->polled_events) && (tickrate > 0))
		schedule_delayed_work_on(p->cpu, &p->delayed_work,
					 msecs_to_jiffies(tickrate));
}

static inline bool is_etr_related(struct etm_event_data *etm_event_data, int cpu)
{
	struct list_head *path;
	struct coresight_device *sink;
	struct tmc_drvdata *drvdata;
	path = etm_event_cpu_path(etm_event_data, cpu);
	if (WARN_ON(!path))
		return false;
	sink = coresight_get_sink(path);
	if (WARN_ON(!sink))
		return false;
	drvdata = dev_get_drvdata(sink->dev.parent);
	if (drvdata->config_type != TMC_CONFIG_TYPE_ETR)
		return false;
	return true;
}

/*
 * Adds the event to the polled events list.
 */
void etr_perf_polling_event_start(struct perf_event *event,
				  struct etm_event_data *etm_event_data,
				  struct perf_output_handle *ctx_handle)
{
	int cpu = smp_processor_id();
	struct polling *p = per_cpu_ptr(&polling, cpu);
	struct polling_event_list *element;
	struct list_head *i, *tmp;

	if (!is_etr_related(etm_event_data, cpu))
		return;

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
EXPORT_SYMBOL_GPL(etr_perf_polling_event_start);

/*
 * Removes the event from the to be polled events list.
 */
void etr_perf_polling_event_stop(struct perf_event *event,
				 struct etm_event_data *etm_event_data)
{
	int cpu = smp_processor_id();
	struct list_head *i, *tmp;
	struct polling *p = per_cpu_ptr(&polling, cpu);

	if (!is_etr_related(etm_event_data, cpu))
		return;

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
			return;
		}
	}
}
EXPORT_SYMBOL_GPL(etr_perf_polling_event_stop);

/*
 * The polling worker is a workqueue job which is periodically
 * woken up to update the perf aux buffer from the etr shrink.
 */
static void etr_perf_polling_worker(struct work_struct *work)
{
	unsigned long flags;
	int cpu = smp_processor_id();
	struct polling *p = per_cpu_ptr(&polling, cpu);
	struct list_head *i, *tmp;

	if (!atomic_read(&period))
		return;

	/*
	 * Scheduling would do the same from the perf hooks,
	 * this should be done in one go.
	 */
	local_irq_save(flags);
	preempt_disable();
	/* Perf requires rcu lock. */
	rcu_read_lock();

	polling_sched_worker(p);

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
			int size, refcnt;
			struct tmc_drvdata *drvdata = dev_get_drvdata(sink->dev.parent);

			/*
			 * Act as now we are the only users of the sink. Due to the locks
			 * we are safe.
			 */
			refcnt = atomic_xchg(sink->refcnt, 1);
			size = sink_ops(sink)->update_buffer(
				sink, element->ctx_handle,
				element->etm_event_data->snk_config);
			refcnt = atomic_xchg(sink->refcnt, refcnt);
			/*
			 * Restart the trace.
			 */
			if (element->tmc_etr_reset_hw)
				element->tmc_etr_reset_hw(drvdata);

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

void etr_perf_polling_handle_register(struct perf_output_handle *handle,
				      void (*tmc_etr_reset_hw)(struct tmc_drvdata *drvdata))
{
	struct polling_event_list *element;

	element = kmalloc(sizeof(*element), GFP_KERNEL);
	if (WARN_ON(!element))
		return;
	memset(element, 0, sizeof(*element));
	element->ctx_handle = handle;
	element->tmc_etr_reset_hw = tmc_etr_reset_hw;
	spin_lock(&spinlock_re);
	list_add(&element->list, &registered_events);
	spin_unlock(&spinlock_re);
}
EXPORT_SYMBOL_GPL(etr_perf_polling_handle_register);

void etr_perf_polling_handle_deregister(struct perf_output_handle *handle)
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
EXPORT_SYMBOL_GPL(etr_perf_polling_handle_deregister);

void etr_perf_polling_init(void)
{
	int cpu;
	spin_lock_init(&spinlock_re);
	INIT_LIST_HEAD(&registered_events);
	atomic_set(&period, 0);
	for_each_possible_cpu (cpu) {
		struct polling *p = per_cpu_ptr(&polling, cpu);
		p->cpu = cpu;
		INIT_LIST_HEAD(&p->polled_events);
		INIT_DELAYED_WORK(&p->delayed_work, etr_perf_polling_worker);
	}
}
EXPORT_SYMBOL_GPL(etr_perf_polling_init);

void etr_perf_polling_exit(void)
{
	int cpu;
	for_each_possible_cpu (cpu) {
		struct polling *p = per_cpu_ptr(&polling, cpu);
		cancel_delayed_work_sync(&p->delayed_work);
		WARN_ON(!list_empty(&p->polled_events));
	}
	WARN_ON(!list_empty(&registered_events));
}
EXPORT_SYMBOL_GPL(etr_perf_polling_exit);

#endif
