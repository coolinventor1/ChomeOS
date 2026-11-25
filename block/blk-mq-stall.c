// SPDX-License-Identifier: GPL-2.0
/*
 * Block multiqueue stall watchdog
 */
#include <linux/blkdev.h>
#include <linux/blk-mq.h>
#include <linux/jiffies.h>
#include <linux/ktime.h>
#include <linux/math64.h>
#include <linux/percpu-refcount.h>
#include <linux/rcupdate.h>
#include <linux/sched.h>
#include <linux/sched/sysctl.h>
#include <linux/workqueue.h>

#include "blk.h"
#include "blk-mq.h"

static unsigned int blk_stall_warn_timeout(struct request_queue *q)
{
	return sysctl_hung_task_timeout_secs * HZ / 2;
}

struct blk_stall_info {
	u64		now;
	unsigned int	nr_inflight;
	unsigned int	nr_stalled;
};

static bool blk_stall_check_rq(struct request *rq, void *priv)
{
	struct blk_stall_info *info = priv;
	struct task_struct *task;
	unsigned int timeout;
	u64 age_ms;

	if (blk_mq_rq_state(rq) != MQ_RQ_IN_FLIGHT)
		return true;

	info->nr_inflight++;

	timeout = blk_stall_warn_timeout(rq->q);
	if (!timeout)
		return true;

	/* ->start_time_ns == 0 isn't really needed, but gotta keep LLM happy */
	if (rq->start_time_ns == 0 || rq->start_time_ns >= info->now)
		return true;

	age_ms = div_u64(info->now - rq->start_time_ns, NSEC_PER_MSEC);
	if (age_ms < jiffies_to_msecs(timeout))
		return true;

	info->nr_stalled++;

	rcu_read_lock();
	task = find_task_by_vpid(rq->alloc_pid);
	pr_warn("  rq: tag=%d hctx=%u op=%s sector=%llu len=%u age=%llu ms pid=%d comm=%s state=%c\n",
		rq->tag, rq->mq_hctx->queue_num,
		blk_op_str(req_op(rq)),
		(unsigned long long)blk_rq_pos(rq),
		blk_rq_bytes(rq),
		age_ms, rq->alloc_pid,
		task ? task->comm : "(exited)",
		task ? task_state_to_char(task) : '?');
	rcu_read_unlock();

	return true;
}

static void blk_stall_watchdog(struct work_struct *work)
{
	struct request_queue *q =
		container_of(work, struct request_queue, stall_work.work);
	const char *disk_name = "?";
	struct blk_stall_info info = {};

	if (blk_queue_dying(q))
		return;

	if (blk_queue_quiesced(q))
		goto resched;

	if (!percpu_ref_tryget(&q->q_usage_counter))
		goto resched;

	info.now = ktime_get_ns();

	blk_mq_queue_tag_busy_iter(q, blk_stall_check_rq, &info);

	if (info.nr_stalled) {
		if (q->disk)
			disk_name = q->disk->disk_name;

		pr_warn("blk: queue stall on %s: %u inflight, %u stalled (threshold %u ms)\n",
			disk_name, info.nr_inflight, info.nr_stalled,
			jiffies_to_msecs(blk_stall_warn_timeout(q)));
	}
	blk_queue_exit(q);

resched:
	blk_mq_start_stall_watchdog(q);
}

void blk_mq_start_stall_watchdog(struct request_queue *q)
{
	unsigned int timeout = blk_stall_warn_timeout(q);

	/*
	 * Just keep it active, if we have hung-watchdog disabled then
	 * blk_stall_check_rq() won't do anything.
	 */
	if (!timeout)
		timeout = 30 * HZ;
	kblockd_mod_delayed_work_on(WORK_CPU_UNBOUND, &q->stall_work, timeout);
}

void blk_mq_init_stall_watchdog(struct request_queue *q)
{
	INIT_DELAYED_WORK(&q->stall_work, blk_stall_watchdog);
	blk_mq_start_stall_watchdog(q);
}

void blk_mq_exit_stall_watchdog(struct request_queue *q)
{
	cancel_delayed_work_sync(&q->stall_work);
}
