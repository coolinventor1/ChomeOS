// SPDX-License-Identifier: GPL-2.0
/*
 * Block multiqueue stall watchdog.
 *
 * Each blk-mq request_queue schedules a periodic delayed work (q->stall_work)
 * at half the hung-task timeout (typically 60s), so stalled I/O is logged
 * before khungtaskd panics the device.
 *
 * On each tick we scan requests that currently hold a driver tag, snapshot
 * the oldest stalled ones, and print a compact summary bounded for small
 * crash logs such as console-ramoops.
 */
#include <linux/blkdev.h>
#include <linux/blk-mq.h>
#include <linux/jiffies.h>
#include <linux/ktime.h>
#include <linux/math64.h>
#include <linux/part_stat.h>
#include <linux/percpu-refcount.h>
#include <linux/rcupdate.h>
#include <linux/sched.h>
#include <linux/sched/debug.h>
#include <linux/sched/task.h>
#include <linux/sched/sysctl.h>
#include <linux/stacktrace.h>
#include <linux/workqueue.h>

#include "blk.h"
#include "blk-mq.h"
#include "blk-mq-sched.h"

/* Bound per-report request lines to avoid overflowing console-ramoops. */
#define BLK_STALL_MAX_RQS	8
#define BLK_STALL_STACK_DEPTH	10

static unsigned int blk_stall_warn_timeout(struct request_queue *q)
{
	return sysctl_hung_task_timeout_secs * HZ / 2;
}

/*
 * Snapshot of fields to print for a single request. Copied during the tag
 * scan so task lookups and printk() happen afterward without holding tag
 * references or racing against request completion.
 */
struct blk_stall_rq {
	u64		age_ms;
	sector_t	sector;
	unsigned int	len;
	unsigned int	hctx;
	int		tag;
	pid_t		pid;
	enum req_op	op;
	bool		complete;
	bool		timed_out;
};

struct blk_stall_info {
	u64		now;
	u64		min_age_ms;
	u64		max_age_ms;
	unsigned int	nr_inflight;
	unsigned int	nr_matched;
	unsigned int	nr_timed_out;
	unsigned int	nr_rqs;
	/* The oldest requests of at least min_age_ms, oldest first. */
	struct blk_stall_rq rqs[BLK_STALL_MAX_RQS];
};

/*
 * Total requests/bios currently accounted to @disk across all partitions.
 *
 * Unlike info->nr_inflight (which only counts driver-dispatched blk-mq tags),
 * part_in_flight() is incremented when I/O enters the block layer, before an
 * I/O scheduler dispatches it to the driver. Comparing "queued" (this value)
 * against "inflight" reveals whether work is piling up in the I/O scheduler
 * rather than stuck inside the hardware driver.
 */
static unsigned int blk_stall_disk_inflight(struct gendisk *disk)
{
	struct block_device *part;
	unsigned int inflight = 0;
	unsigned long idx;

	if (!disk)
		return 0;

	rcu_read_lock();
	xa_for_each(&disk->part_tbl, idx, part)
		inflight += part_in_flight(part);
	rcu_read_unlock();

	return inflight;
}

/*
 * Cumulative completed I/Os on @disk by op group (read/write/discard/flush).
 * Comparing these across two stall reports shows whether a disk is completely
 * wedged (0 completions), crawling at low IOPS, or flooded with discards/I/O.
 */
static void blk_stall_done_ios(struct gendisk *disk,
			       unsigned long done[NR_STAT_GROUPS])
{
	int i;

	memset(done, 0, sizeof(unsigned long) * NR_STAT_GROUPS);
	if (!disk || !disk->part0)
		return;

	for (i = 0; i < NR_STAT_GROUPS; i++)
		done[i] = part_stat_read(disk->part0, ios[i]);
}

/* Total driver tag capacity for @q (caller must hold q_usage_counter). */
static unsigned int blk_stall_queue_depth(struct request_queue *q)
{
	struct blk_mq_tag_set *set = q->tag_set;

	if (blk_mq_is_shared_tags(set->flags))
		return set->queue_depth;
	return set->queue_depth * q->nr_hw_queues;
}

/*
 * Tag-iterator callback invoked for each busy driver tag on a queue.
 * Counts all active requests and keeps the oldest matching ones in
 * info->rqs[] for printing after the scan completes.
 */
static bool blk_stall_check_rq(struct request *rq, void *priv)
{
	enum mq_rq_state rq_state = blk_mq_rq_state(rq);
	u64 start_ns = READ_ONCE(rq->start_time_ns);
	struct blk_stall_info *info = priv;
	struct blk_stall_rq *slot;
	unsigned int i, j;
	u64 age_ms = 0;

	/*
	 * Include both MQ_RQ_IN_FLIGHT (still in driver/hardware) and
	 * MQ_RQ_COMPLETE (finished by driver, waiting on completion/softirq).
	 */
	if (rq_state == MQ_RQ_IDLE)
		return true;

	info->nr_inflight++;
	if (rq->rq_flags & RQF_TIMED_OUT)
		info->nr_timed_out++;

	if (start_ns && start_ns < info->now)
		age_ms = div_u64(info->now - start_ns, NSEC_PER_MSEC);
	if (age_ms > info->max_age_ms)
		info->max_age_ms = age_ms;
	if (age_ms < info->min_age_ms)
		return true;

	info->nr_matched++;

	/* Insert into rqs[]; once it is full the youngest entry falls off. */
	i = info->nr_rqs;
	while (i > 0 && info->rqs[i - 1].age_ms < age_ms)
		i--;
	if (i == ARRAY_SIZE(info->rqs))
		return true;
	if (info->nr_rqs < ARRAY_SIZE(info->rqs))
		info->nr_rqs++;
	for (j = info->nr_rqs - 1; j > i; j--)
		info->rqs[j] = info->rqs[j - 1];

	slot = &info->rqs[i];
	slot->age_ms = age_ms;
	slot->sector = blk_rq_pos(rq);
	slot->len = blk_rq_bytes(rq);
	slot->hctx = rq->mq_hctx ? rq->mq_hctx->queue_num : 0;
	slot->tag = rq->tag;
	slot->pid = rq->alloc_pid;
	slot->op = req_op(rq);
	slot->complete = rq_state == MQ_RQ_COMPLETE;
	slot->timed_out = !!(rq->rq_flags & RQF_TIMED_OUT);

	return true;
}

/*
 * Save up to @max_entries non-scheduler stack frames for a blocked task.
 * Mirrors get_wchan()'s pi_lock + off-CPU check so we never unwind a stack
 * that is actively running on another CPU.
 */
static unsigned int blk_stall_save_stack(struct task_struct *task,
					 unsigned long *entries,
					 unsigned int max_entries)
{
#ifdef CONFIG_STACKTRACE
	unsigned int nr = 0;
	unsigned long flags;
	unsigned int state;

	if (task == current)
		return 0;

	raw_spin_lock_irqsave(&task->pi_lock, flags);
	state = READ_ONCE(task->__state);
	smp_rmb(); /* pairs with try_to_wake_up() */
	if (state != TASK_RUNNING && state != TASK_WAKING && !task->on_rq)
		nr = stack_trace_save_tsk(task, entries, max_entries, 0);
	raw_spin_unlock_irqrestore(&task->pi_lock, flags);

	return nr;
#else
	unsigned long wchan = get_wchan(task);

	if (!wchan)
		return 0;
	entries[0] = wchan;
	return 1;
#endif
}

static bool blk_stall_pid_seen(pid_t *seen, unsigned int *nr_seen, pid_t pid)
{
	unsigned int i;

	for (i = 0; i < *nr_seen; i++) {
		if (seen[i] == pid)
			return true;
	}
	if (*nr_seen < BLK_STALL_MAX_RQS)
		seen[(*nr_seen)++] = pid;
	return false;
}

static void blk_stall_print_stack(const char *indent, struct task_struct *task,
				  pid_t pid)
{
	unsigned long entries[BLK_STALL_STACK_DEPTH];
	char buf[384];
	unsigned int i, nr;
	int off = 0;

	nr = blk_stall_save_stack(task, entries, ARRAY_SIZE(entries));
	if (!nr)
		return;

	for (i = 0; i < nr && off < sizeof(buf) - 1; i++)
		off += scnprintf(buf + off, sizeof(buf) - off, "%s%ps",
				 i ? " <- " : "", (void *)entries[i]);

	pr_warn("blk:%s  stack[%d]: %s\n", indent, pid, buf);
}

static void blk_stall_print_rqs(const char *indent,
				const struct blk_stall_info *info)
{
	pid_t seen_pids[BLK_STALL_MAX_RQS];
	unsigned int i, nr_seen = 0;

	for (i = 0; i < info->nr_rqs; i++) {
		char comm[TASK_COMM_LEN + WORKER_DESC_LEN + 2] = "(exited)";
		const struct blk_stall_rq *r = &info->rqs[i];
		struct task_struct *task = NULL;
		char tstate = '?';

		/*
		 * Resolve the submitting task best-effort: wq_worker_comm()
		 * appends the workqueue name to kworker threads (e.g.
		 * "+dmcrypt_write"), and for D-state tasks we print a compact
		 * stack trace once per unique PID so generic helpers like
		 * blk_mq_get_tag/submit_bio_wait show their caller chain.
		 */
		if (r->pid > 0)
			task = find_get_task_by_vpid(r->pid);
		if (task) {
			wq_worker_comm(comm, sizeof(comm), task);
			tstate = task_state_to_char(task);
		}

		pr_warn("blk:%srq: tag=%d hctx=%u state=%s op=%s sector=%lld len=%u age=%llums timed_out=%d pid=%d comm=%s tstate=%c\n",
			indent, r->tag, r->hctx,
			r->complete ? "complete" : "inflight",
			blk_op_str(r->op), (long long)r->sector, r->len,
			r->age_ms, r->timed_out, r->pid, comm, tstate);

		if (task) {
			if (tstate == 'D' &&
			    !blk_stall_pid_seen(seen_pids, &nr_seen, r->pid))
				blk_stall_print_stack(indent, task, r->pid);
			put_task_struct(task);
		}
	}
}

static void blk_stall_watchdog(struct work_struct *work)
{
	struct request_queue *q =
		container_of(work, struct request_queue, stall_work.work);
	const char *disk_name = "?";
	struct blk_stall_info info = {};
	unsigned int timeout;

	if (blk_queue_dying(q))
		return;

	timeout = blk_stall_warn_timeout(q);
	if (!timeout)
		goto resched;

	/*
	 * Pin the queue against freeze/teardown while scanning tags without
	 * blocking (matching blk_mq_timeout_work()). We intentionally do not
	 * skip quiesced queues: a queue stuck in quiesce during error
	 * recovery or suspend is itself a stall worth reporting.
	 */
	if (!percpu_ref_tryget(&q->q_usage_counter))
		goto resched;

	info.now = ktime_get_ns();
	info.min_age_ms = jiffies_to_msecs(timeout);

	blk_mq_queue_tag_busy_iter(q, blk_stall_check_rq, &info);

	if (info.nr_matched) {
		unsigned long done[NR_STAT_GROUPS];

		if (q->disk)
			disk_name = q->disk->disk_name;
		blk_stall_done_ios(q->disk, done);

		pr_warn("blk: -------- stall report begin (%s) --------\n",
			disk_name);
		pr_warn("blk: queue stall on %s (%s): inflight=%u/%u queued=%u stalled=%u (shown=%u max_age=%llums timed_out=%u thr=%ums) done=r%lu/w%lu/d%lu/f%lu quiesced=%d freeze=%d pm_only=%d\n",
			disk_name,
			q->elevator ? q->elevator->type->elevator_name : "none",
			info.nr_inflight, blk_stall_queue_depth(q),
			blk_stall_disk_inflight(q->disk),
			info.nr_matched, info.nr_rqs, info.max_age_ms,
			info.nr_timed_out, jiffies_to_msecs(timeout),
			done[STAT_READ], done[STAT_WRITE],
			done[STAT_DISCARD], done[STAT_FLUSH],
			blk_queue_quiesced(q), READ_ONCE(q->mq_freeze_depth),
			atomic_read(&q->pm_only));
		blk_stall_print_rqs("   ", &info);
		pr_warn("blk: -------- stall report end (%s) --------\n",
			disk_name);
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
	 * blk_stall_watchdog() won't do anything.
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
