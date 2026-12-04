// SPDX-License-Identifier: GPL-2.0
//
// Copyright (c) 2018 MediaTek Inc.

#include <linux/bitops.h>
#include <linux/clk-provider.h>
#include <linux/debugfs.h>
#include <linux/dma-mapping.h>
#include <linux/errno.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/iopoll.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/pm_runtime.h>
#include <linux/ratelimit.h>
#include <linux/seq_file.h>
#include <linux/workqueue.h>
#include <linux/mailbox_client.h>
#include <linux/mailbox_controller.h>
#include <linux/mailbox/mtk-cmdq-mailbox.h>
#include <linux/mailbox/mtk-cmdq-sec-mailbox.h>
#include <linux/of_device.h>

#define CMDQ_MBOX_AUTOSUSPEND_DELAY_MS	100

#define CMDQ_OP_CODE_MASK		(0xff << CMDQ_OP_CODE_SHIFT)
#define CMDQ_NUM_CMD(t)			(t->cmd_buf_size / CMDQ_INST_SIZE)

#define CMDQ_CURR_IRQ_STATUS		0x10
#define CMDQ_SYNC_TOKEN_UPDATE		0x68
#define CMDQ_THR_SLOT_CYCLES		0x30
#define CMDQ_THR_WARM_RESET		0x00
#define CMDQ_THR_ENABLE_TASK		0x04
#define CMDQ_THR_SUSPEND_TASK		0x08
#define CMDQ_THR_CURR_STATUS		0x0c
#define CMDQ_THR_IRQ_STATUS		0x10
#define CMDQ_THR_IRQ_ENABLE		0x14
#define CMDQ_THR_CURR_ADDR		0x20
#define CMDQ_THR_END_ADDR		0x24
#define CMDQ_THR_WAIT_TOKEN		0x30
#define CMDQ_THR_PRIORITY		0x40

#define GCE_GCTL_VALUE			0x48
#define GCE_CTRL_BY_SW				GENMASK(2, 0)
#define GCE_DDR_EN				GENMASK(18, 16)

#define GCE_VM_ID_MAP0			0x5018
#define GCE_VM_MAP0_ALL_HOST			GENMASK(29, 0)
#define GCE_VM_ID_MAP1			0x501c
#define GCE_VM_MAP1_ALL_HOST			GENMASK(29, 0)
#define GCE_VM_ID_MAP2			0x5020
#define GCE_VM_MAP2_ALL_HOST			GENMASK(29, 0)
#define GCE_VM_ID_MAP3			0x5024
#define GCE_VM_MAP3_ALL_HOST			GENMASK(5, 0)
#define GCE_VM_CPR_GSIZE		0x50c4
#define GCE_VM_CPR_GSIZE_HSOT			GENMASK(3, 0)

#define CMDQ_THR_ACTIVE_SLOT_CYCLES	0x3200
#define CMDQ_THR_ENABLED		0x1
#define CMDQ_THR_DISABLED		0x0
#define CMDQ_THR_SUSPEND		0x1
#define CMDQ_THR_RESUME			0x0
#define CMDQ_THR_STATUS_SUSPENDED	BIT(1)
#define CMDQ_THR_DO_WARM_RESET		BIT(0)
#define CMDQ_THR_IRQ_DONE		0x1
#define CMDQ_THR_IRQ_ERROR		0x12
#define CMDQ_THR_IRQ_EN			(CMDQ_THR_IRQ_ERROR | CMDQ_THR_IRQ_DONE)
#define CMDQ_THR_IS_WAITING		BIT(31)

#define CMDQ_JUMP_BY_OFFSET		0x10000000
#define CMDQ_JUMP_BY_PA			0x10000001

/* GCE thread dump */
#define CMDQ_DUMP_MAX_TASKS		8
#define CMDQ_DUMP_AUTO_INSTS		33	/* window around PC in dmesg */
#define CMDQ_DUMP_DEBUGFS_INSTS		1024	/* per thread in debugfs */
#define CMDQ_DUMP_NAME_LEN		32
#define CMDQ_DUMP_LINE_LEN		256
#define CMDQ_DUMP_RATELIMIT_INTERVAL	(5 * HZ)
#define CMDQ_DUMP_RATELIMIT_BURST	3
#define CMDQ_DUMP_SNAP_BUSY		0	/* bit of cmdq_dump.flags */

#define CMDQ_THR_IDX(thread, cmdq)	(((thread)->base - (cmdq)->base - CMDQ_THR_BASE) \
					 / CMDQ_THR_SIZE)

#define CMDQ_IS_SECURE_THREAD(idx, cmdq) ((idx) >= (cmdq)->pdata->secure_thread_min && \
					  (idx) < (cmdq)->pdata->secure_thread_min + \
					  (cmdq)->pdata->secure_thread_nr)

struct gce_plat {
	u32 thread_nr;
	u8 shift;
	dma_addr_t mminfra_offset;
	bool control_by_sw;
	bool sw_ddr_en;
	bool gce_vm;
	u32 dma_mask_bit;
	u32 secure_thread_nr;
	u32 secure_thread_min;
	u32 gce_num;
};

static inline u32 cmdq_reg_shift_addr(u32 addr, const struct gce_plat *pdata)
{
	return ((addr + pdata->mminfra_offset) >> pdata->shift);
}

static inline dma_addr_t cmdq_reg_revert_addr(u32 addr, const struct gce_plat *pdata)
{
	return ((dma_addr_t)addr << pdata->shift) - pdata->mminfra_offset;
}

static void cmdq_vm_toggle(struct cmdq *cmdq, bool enable)
{
	u32 vm_cpr_gsize = 0, vm_map0 = 0, vm_map1 = 0, vm_map2 = 0, vm_map3 = 0;

	if (!cmdq->pdata->gce_vm)
		return;

	if (enable) {
		/* set all thread mapping to host vm currently */
		vm_cpr_gsize = GCE_VM_CPR_GSIZE_HSOT;
		vm_map0 = GCE_VM_MAP0_ALL_HOST;
		vm_map1 = GCE_VM_MAP1_ALL_HOST;
		vm_map2 = GCE_VM_MAP2_ALL_HOST;
		vm_map3 = GCE_VM_MAP3_ALL_HOST;
	}

	/* config cpr size for vm */
	writel(vm_cpr_gsize, cmdq->base + GCE_VM_CPR_GSIZE);
	/* config CPR_GSIZE before setting VM_ID_MAP to avoid data leakage */
	writel(vm_map0, cmdq->base + GCE_VM_ID_MAP0);
	writel(vm_map1, cmdq->base + GCE_VM_ID_MAP1);
	writel(vm_map2, cmdq->base + GCE_VM_ID_MAP2);
	writel(vm_map3, cmdq->base + GCE_VM_ID_MAP3);
}

static void cmdq_gctl_value_toggle(struct cmdq *cmdq, bool ddr_enable)
{
	u32 val = (cmdq->pdata->control_by_sw) ? GCE_CTRL_BY_SW : 0;

	if (!cmdq->pdata->control_by_sw && !cmdq->pdata->sw_ddr_en)
		return;

	if (cmdq->pdata->sw_ddr_en && ddr_enable)
		val |= GCE_DDR_EN;

	writel(val, cmdq->base + GCE_GCTL_VALUE);
}

u8 cmdq_get_shift_pa(struct mbox_chan *chan)
{
	struct cmdq *cmdq = container_of(chan->mbox, struct cmdq, mbox);

	return cmdq->pdata->shift;
}
EXPORT_SYMBOL(cmdq_get_shift_pa);

dma_addr_t cmdq_get_offset_pa(struct mbox_chan *chan)
{
	struct cmdq *cmdq = container_of(chan->mbox, struct cmdq, mbox);

	return cmdq->pdata->mminfra_offset;
}
EXPORT_SYMBOL(cmdq_get_offset_pa);

bool cmdq_addr_need_offset(struct mbox_chan *chan, dma_addr_t addr)
{
	struct cmdq *cmdq = container_of(chan->mbox, struct cmdq, mbox);

	if (cmdq->pdata->mminfra_offset == 0)
		return false;

	/*
	 * mminfra will recognize the addr that greater than the mminfra_offset
	 * as a transaction to DRAM.
	 * So the caller needs to append mminfra_offset for the true case.
	 */
	return (addr >= cmdq->pdata->mminfra_offset);
}
EXPORT_SYMBOL(cmdq_addr_need_offset);

/*
 * GCE thread dump
 *
 * When a thread raises an instruction error IRQ or does not stop in time
 * for mbox_flush(), its registers and the instructions around its PC are
 * copied under the channel lock and printed from a worker. Instructions
 * are printed as raw 64-bit values. The GCE is never powered up for a dump.
 *
 * With CONFIG_DEBUG_FS, cmdq/<gce>/{summary,dump,threadN} dump the threads
 * on demand, with whole packets instead of a window around PC.
 */
enum cmdq_dump_reason {
	CMDQ_DUMP_DEBUGFS,
	CMDQ_DUMP_ERROR,
	CMDQ_DUMP_FLUSH_TIMEOUT,
};

struct cmdq_dump_regs {
	u32 enable;
	u32 status;
	u32 pc;
	u32 end;
	u32 wait;
};

/* One-line state of a GCE thread */
struct cmdq_dump_brief {
	u32			idx;
	bool			list_read;	/* task list read under its lock */
	bool			regs_valid;	/* GCE was powered, regs were read */
	u32			task_nr;
	struct cmdq_dump_regs	regs;
	char			client[CMDQ_DUMP_NAME_LEN];
};

/*
 * Recorded instructions of a task: [0, head_nr) and
 * [win_first, win_first + win_nr), stored from cmdq_dump_snap.inst[inst_first].
 */
struct cmdq_dump_task {
	dma_addr_t		pa;
	size_t			size;
	bool			loop;
	u32			inst_first;
	u32			head_nr;
	u32			win_first;
	u32			win_nr;
};

struct cmdq_dump_snap {
	enum cmdq_dump_reason	reason;
	u32			reason_arg;
	u32			dropped;	/* dumps dropped before this one */
	struct cmdq_dump_brief	thr;
	u32			task_nr;	/* recorded tasks */
	struct cmdq_dump_task	task[CMDQ_DUMP_MAX_TASKS];
	u32			other_nr;
	struct cmdq_dump_brief	*other;		/* other busy threads */
	u32			inst_max;
	u32			inst_nr;
	u64			inst[];
};

struct cmdq_dump {
	struct cmdq		*cmdq;
	struct work_struct	work;		/* prints @snap */
	unsigned long		flags;
	struct ratelimit_state	rs;
	atomic_t		dropped;
	struct cmdq_dump_snap	*snap;
#ifdef CONFIG_DEBUG_FS
	struct dentry		*dir;
	struct cmdq_dbg_thread {
		struct cmdq	*cmdq;
		u32		idx;
	}			*dbg_thr;	/* data of the threadN files */
#endif
};

/* Print one line of a dump to debugfs if @s is set, or to the kernel log */
static __printf(3, 4) void cmdq_dump_out(struct cmdq *cmdq, struct seq_file *s,
					 const char *fmt, ...)
{
	struct va_format vaf;
	va_list args;

	va_start(args, fmt);
	if (s) {
		seq_vprintf(s, fmt, args);
		seq_putc(s, '\n');
	} else {
		vaf.fmt = fmt;
		vaf.va = &args;
		dev_info(cmdq->mbox.dev, "%pV\n", &vaf);
	}
	va_end(args);
}

/* Only read the GCE while someone else keeps it powered */
static bool cmdq_dump_pm_get(struct cmdq *cmdq)
{
	if (!IS_ENABLED(CONFIG_PM))
		return true;

	if (READ_ONCE(cmdq->suspended))
		return false;

	return pm_runtime_get_if_in_use(cmdq->mbox.dev) > 0;
}

static void cmdq_dump_pm_put(struct cmdq *cmdq)
{
	if (IS_ENABLED(CONFIG_PM))
		pm_runtime_put_autosuspend(cmdq->mbox.dev);
}

static void cmdq_dump_read_regs(struct cmdq_thread *thread,
				struct cmdq_dump_regs *regs)
{
	regs->enable = readl(thread->base + CMDQ_THR_ENABLE_TASK);
	regs->status = readl(thread->base + CMDQ_THR_CURR_STATUS);
	regs->pc = readl(thread->base + CMDQ_THR_CURR_ADDR);
	regs->end = readl(thread->base + CMDQ_THR_END_ADDR);
	regs->wait = readl(thread->base + CMDQ_THR_WAIT_TOKEN);
}

/* Caller holds thread->chan->lock */
static void cmdq_dump_client_name(struct cmdq_thread *thread, char *buf,
				  size_t len)
{
	struct mbox_client *cl = thread->chan->cl;

	strscpy(buf, cl && cl->dev ? dev_name(cl->dev) : "-", len);
}

static bool cmdq_dump_pc_in_task(const struct cmdq_dump_task *t, dma_addr_t pc)
{
	return pc >= t->pa && pc < t->pa + t->size;
}

/*
 * Pick at most @max of the @total instructions of @t: all of them if they
 * fit, otherwise a window around @pc if it is in the task, otherwise the
 * head and the tail of the task.
 */
static void cmdq_dump_pick(struct cmdq_dump_task *t, u32 total, u32 max,
			   bool pc_valid, dma_addr_t pc)
{
	u32 cur;

	t->head_nr = 0;
	t->win_first = 0;
	t->win_nr = min(total, max);
	if (total <= max)
		return;

	if (pc_valid && cmdq_dump_pc_in_task(t, pc)) {
		cur = (pc - t->pa) / CMDQ_INST_SIZE;
		t->win_first = cur > max / 2 ? cur - max / 2 : 0;
		t->win_first = min(t->win_first, total - max);
		return;
	}

	t->head_nr = max / 2;
	t->win_nr = max - t->head_nr;
	t->win_first = total - t->win_nr;
}

/*
 * Copy @thread into @snap: with @full, the instructions of all tasks up to
 * snap->inst_max, otherwise only the ones around PC of the task that PC is
 * in, or the head and tail of the first task if PC is in none of them.
 * Caller holds thread->chan->lock, and keeps the GCE powered if @powered.
 */
static void cmdq_dump_snapshot(struct cmdq *cmdq, struct cmdq_thread *thread,
			       struct cmdq_dump_snap *snap, bool powered,
			       bool full)
{
	struct cmdq_dump_brief *thr = &snap->thr;
	struct cmdq_task *task;
	dma_addr_t pc = 0;
	u32 i, target = 0;

	memset(thr, 0, sizeof(*thr));
	thr->idx = thread - cmdq->thread;
	thr->list_read = true;
	cmdq_dump_client_name(thread, thr->client, sizeof(thr->client));
	if (powered) {
		cmdq_dump_read_regs(thread, &thr->regs);
		thr->regs_valid = true;
		pc = cmdq_reg_revert_addr(thr->regs.pc, cmdq->pdata);
	}

	snap->task_nr = 0;
	list_for_each_entry(task, &thread->task_busy_list, list_entry) {
		struct cmdq_dump_task *t;

		thr->task_nr++;
		if (snap->task_nr >= CMDQ_DUMP_MAX_TASKS)
			continue;

		t = &snap->task[snap->task_nr];
		t->pa = task->pa_base;
		t->size = task->pkt->cmd_buf_size;
		t->loop = task->pkt->loop;
		if (thr->regs_valid && cmdq_dump_pc_in_task(t, pc))
			target = snap->task_nr;
		snap->task_nr++;
	}

	snap->inst_nr = 0;
	i = 0;
	list_for_each_entry(task, &thread->task_busy_list, list_entry) {
		struct cmdq_pkt *pkt = task->pkt;
		struct cmdq_dump_task *t;
		const u64 *va = pkt->va_base;
		u32 total = 0, max = 0;

		if (i >= snap->task_nr)
			break;

		t = &snap->task[i];
		/* cmd_buf_size may exceed buf_size, see cmdq_pkt_append_command() */
		if (va)
			total = min(pkt->cmd_buf_size, pkt->buf_size) / CMDQ_INST_SIZE;
		if (full || i == target)
			max = snap->inst_max - snap->inst_nr;
		i++;
		cmdq_dump_pick(t, total, max, thr->regs_valid, pc);

		t->inst_first = snap->inst_nr;
		if (!total)
			continue;

		memcpy(&snap->inst[snap->inst_nr], va, t->head_nr * CMDQ_INST_SIZE);
		snap->inst_nr += t->head_nr;
		memcpy(&snap->inst[snap->inst_nr], va + t->win_first,
		       t->win_nr * CMDQ_INST_SIZE);
		snap->inst_nr += t->win_nr;
	}
}

/*
 * Brief state of the other busy threads, to see whether a thread waits for
 * an event that another one should set. Called with the channel lock of
 * @self held, so the locks of the other threads are only tried.
 */
static void cmdq_dump_collect_others(struct cmdq *cmdq,
				     struct cmdq_thread *self,
				     struct cmdq_dump_snap *snap, bool powered)
{
	u32 i;

	snap->other_nr = 0;
	for (i = 0; i < cmdq->pdata->thread_nr; i++) {
		struct cmdq_thread *thread = &cmdq->thread[i];
		struct cmdq_dump_brief *b = &snap->other[snap->other_nr];
		unsigned long flags;

		if (thread == self || !thread->chan ||
		    CMDQ_IS_SECURE_THREAD(i, cmdq))
			continue;

		memset(b, 0, sizeof(*b));
		b->idx = i;
		if (spin_trylock_irqsave(&thread->chan->lock, flags)) {
			b->list_read = true;
			b->task_nr = list_count_nodes(&thread->task_busy_list);
			cmdq_dump_client_name(thread, b->client,
					      sizeof(b->client));
			spin_unlock_irqrestore(&thread->chan->lock, flags);
			if (!b->task_nr)
				continue;
		} else {
			strscpy(b->client, "?", sizeof(b->client));
		}

		if (powered) {
			cmdq_dump_read_regs(thread, &b->regs);
			b->regs_valid = true;
		}
		if (!b->list_read &&
		    !(b->regs_valid && (b->regs.enable & CMDQ_THR_ENABLED)))
			continue;

		snap->other_nr++;
	}
}

static void cmdq_dump_format_brief(struct cmdq *cmdq,
				   const struct cmdq_dump_brief *b,
				   char *buf, size_t len)
{
	int n;

	n = scnprintf(buf, len, "client:%s tasks:", b->client);
	if (b->list_read)
		n += scnprintf(buf + n, len - n, "%u", b->task_nr);
	else
		n += scnprintf(buf + n, len - n, "?");

	if (b->regs_valid) {
		dma_addr_t pc = cmdq_reg_revert_addr(b->regs.pc, cmdq->pdata);
		dma_addr_t end = cmdq_reg_revert_addr(b->regs.end, cmdq->pdata);

		scnprintf(buf + n, len - n,
			  " enable:%#x status:%#x pc:%pad(raw:%#010x) end:%pad(raw:%#010x) wait_token:%#010x",
			  b->regs.enable, b->regs.status, &pc, b->regs.pc,
			  &end, b->regs.end, b->regs.wait);
	} else if (!b->list_read || b->task_nr) {
		scnprintf(buf + n, len - n, " regs:not-read(GCE not powered)");
	}
}

static void cmdq_dump_print_task(struct cmdq *cmdq, struct seq_file *s,
				 const struct cmdq_dump_snap *snap, u32 i,
				 dma_addr_t pc, bool *pc_found)
{
	const struct cmdq_dump_task *t = &snap->task[i];
	const u64 *inst = &snap->inst[t->inst_first];
	u32 total = t->size / CMDQ_INST_SIZE;
	u32 idx = snap->thr.idx;
	u32 j, n, next = 0;

	cmdq_dump_out(cmdq, s, "thr%u: task[%u] pa:%pad size:%zu inst:%u%s",
		      idx, i, &t->pa, t->size, total, t->loop ? " loop" : "");

	for (j = 0; j < t->head_nr + t->win_nr; j++) {
		dma_addr_t pa;
		bool cur;

		n = j < t->head_nr ? j : t->win_first + j - t->head_nr;
		if (n > next)
			cmdq_dump_out(cmdq, s, "thr%u:   ... %u inst not shown",
				      idx, n - next);

		pa = t->pa + (dma_addr_t)n * CMDQ_INST_SIZE;
		cur = snap->thr.regs_valid && pa == pc;
		*pc_found |= cur;
		cmdq_dump_out(cmdq, s, "thr%u: %s[%03u] pa:%pad inst:%#018llx",
			      idx, cur ? ">>" : "  ", n, &pa, inst[j]);
		next = n + 1;
	}

	if (j && total > next)
		cmdq_dump_out(cmdq, s, "thr%u:   ... %u inst not shown",
			      idx, total - next);
}

static void cmdq_dump_print_snap(struct cmdq *cmdq, struct seq_file *s,
				 const struct cmdq_dump_snap *snap)
{
	const struct cmdq_dump_brief *thr = &snap->thr;
	bool pc_found = false;
	dma_addr_t pc = 0;
	u32 idx = thr->idx;
	char *line;
	u32 i;

	switch (snap->reason) {
	case CMDQ_DUMP_DEBUGFS:
		cmdq_dump_out(cmdq, s, "thr%u: ===== dump begin: debugfs =====",
			      idx);
		break;
	case CMDQ_DUMP_ERROR:
		cmdq_dump_out(cmdq, s,
			      "thr%u: ===== dump begin: instruction error irq_flag:%#x =====",
			      idx, snap->reason_arg);
		break;
	case CMDQ_DUMP_FLUSH_TIMEOUT:
		cmdq_dump_out(cmdq, s, "thr%u: ===== dump begin: flush timeout =====",
			      idx);
		break;
	}

	line = kmalloc(CMDQ_DUMP_LINE_LEN, GFP_KERNEL);
	if (line) {
		cmdq_dump_format_brief(cmdq, thr, line, CMDQ_DUMP_LINE_LEN);
		cmdq_dump_out(cmdq, s, "thr%u: %s", idx, line);
	}
	cmdq_dump_out(cmdq, s, "thr%u: shift:%u mminfra_offset:%pad",
		      idx, cmdq->pdata->shift, &cmdq->pdata->mminfra_offset);

	if (thr->regs_valid)
		pc = cmdq_reg_revert_addr(thr->regs.pc, cmdq->pdata);

	for (i = 0; i < snap->task_nr; i++)
		cmdq_dump_print_task(cmdq, s, snap, i, pc, &pc_found);

	if (snap->task_nr < thr->task_nr)
		cmdq_dump_out(cmdq, s, "thr%u: %u more task(s) not shown",
			      idx, thr->task_nr - snap->task_nr);
	if (thr->regs_valid && thr->task_nr && !pc_found)
		cmdq_dump_out(cmdq, s, "thr%u: pc is not on any shown instruction",
			      idx);

	for (i = 0; line && i < snap->other_nr; i++) {
		cmdq_dump_format_brief(cmdq, &snap->other[i], line,
				       CMDQ_DUMP_LINE_LEN);
		cmdq_dump_out(cmdq, s, "thr%u: other thr%u %s",
			      idx, snap->other[i].idx, line);
	}

	if (snap->dropped)
		cmdq_dump_out(cmdq, s, "thr%u: %u dump(s) dropped before this one",
			      idx, snap->dropped);

	cmdq_dump_out(cmdq, s, "thr%u: ===== dump end =====", idx);
	kfree(line);
}

static void cmdq_dump_work_fn(struct work_struct *work)
{
	struct cmdq_dump *dump = container_of(work, struct cmdq_dump, work);

	cmdq_dump_print_snap(dump->cmdq, NULL, dump->snap);
	clear_bit_unlock(CMDQ_DUMP_SNAP_BUSY, &dump->flags);
}

/*
 * Copy @thread and print it from a worker, so this can be called in IRQ
 * context. Caller holds thread->chan->lock.
 */
static void cmdq_dump_auto(struct cmdq *cmdq, struct cmdq_thread *thread,
			   enum cmdq_dump_reason reason, u32 arg)
{
	struct cmdq_dump *dump = cmdq->dump;
	struct cmdq_dump_snap *snap;
	bool powered;

	if (!dump)
		return;

	if (test_and_set_bit_lock(CMDQ_DUMP_SNAP_BUSY, &dump->flags)) {
		atomic_inc(&dump->dropped);
		return;
	}

	if (!__ratelimit(&dump->rs)) {
		clear_bit_unlock(CMDQ_DUMP_SNAP_BUSY, &dump->flags);
		atomic_inc(&dump->dropped);
		return;
	}

	snap = dump->snap;
	snap->reason = reason;
	snap->reason_arg = arg;
	snap->dropped = atomic_xchg(&dump->dropped, 0);

	powered = cmdq_dump_pm_get(cmdq);
	cmdq_dump_snapshot(cmdq, thread, snap, powered, false);
	cmdq_dump_collect_others(cmdq, thread, snap, powered);
	if (powered)
		cmdq_dump_pm_put(cmdq);

	schedule_work(&dump->work);
}

static void cmdq_dump_exit(void *data)
{
	struct cmdq_dump *dump = data;

	cancel_work_sync(&dump->work);
}

/*
 * The dump is optional: on failure cmdq->dump stays NULL and the driver
 * works without it.
 */
static void cmdq_dump_init(struct cmdq *cmdq)
{
	struct device *dev = cmdq->mbox.dev;
	struct cmdq_dump *dump;
	struct cmdq_dump_snap *snap;

	dump = devm_kzalloc(dev, sizeof(*dump), GFP_KERNEL);
	snap = devm_kzalloc(dev, struct_size(snap, inst, CMDQ_DUMP_AUTO_INSTS),
			    GFP_KERNEL);
	if (!dump || !snap)
		return;

	snap->inst_max = CMDQ_DUMP_AUTO_INSTS;
	snap->other = devm_kcalloc(dev, cmdq->pdata->thread_nr,
				   sizeof(*snap->other), GFP_KERNEL);
	if (!snap->other)
		return;

	dump->cmdq = cmdq;
	dump->snap = snap;
	INIT_WORK(&dump->work, cmdq_dump_work_fn);
	atomic_set(&dump->dropped, 0);
	ratelimit_state_init(&dump->rs, CMDQ_DUMP_RATELIMIT_INTERVAL,
			     CMDQ_DUMP_RATELIMIT_BURST);
	ratelimit_set_flags(&dump->rs, RATELIMIT_MSG_ON_RELEASE);

	if (devm_add_action_or_reset(dev, cmdq_dump_exit, dump))
		return;

	cmdq->dump = dump;
}

#ifdef CONFIG_DEBUG_FS
static struct dentry *cmdq_dbg_root;

static struct cmdq_dump_snap *cmdq_dbg_snap_alloc(void)
{
	struct cmdq_dump_snap *snap;

	snap = kvzalloc(struct_size(snap, inst, CMDQ_DUMP_DEBUGFS_INSTS),
			GFP_KERNEL);
	if (snap)
		snap->inst_max = CMDQ_DUMP_DEBUGFS_INSTS;

	return snap;
}

/* Returns false if @thread is idle */
static bool cmdq_dbg_snapshot(struct cmdq *cmdq, struct cmdq_thread *thread,
			      struct cmdq_dump_snap *snap, bool powered)
{
	unsigned long flags;
	bool busy;

	spin_lock_irqsave(&thread->chan->lock, flags);
	busy = !list_empty(&thread->task_busy_list);
	if (busy) {
		snap->reason = CMDQ_DUMP_DEBUGFS;
		cmdq_dump_snapshot(cmdq, thread, snap, powered, true);
	}
	spin_unlock_irqrestore(&thread->chan->lock, flags);

	return busy;
}

static int cmdq_dbg_summary_show(struct seq_file *s, void *unused)
{
	struct cmdq *cmdq = s->private;
	bool powered;
	char *line;
	u32 i;

	line = kmalloc(CMDQ_DUMP_LINE_LEN, GFP_KERNEL);
	if (!line)
		return -ENOMEM;

	seq_printf(s, "threads:%u shift:%u mminfra_offset:%pad dropped:%d\n",
		   cmdq->pdata->thread_nr, cmdq->pdata->shift,
		   &cmdq->pdata->mminfra_offset,
		   atomic_read(&cmdq->dump->dropped));

	powered = cmdq_dump_pm_get(cmdq);
	for (i = 0; i < cmdq->pdata->thread_nr; i++) {
		struct cmdq_thread *thread = &cmdq->thread[i];
		struct cmdq_dump_brief b = { .idx = i, .list_read = true };
		unsigned long flags;

		if (!thread->chan)
			continue;

		spin_lock_irqsave(&thread->chan->lock, flags);
		b.task_nr = list_count_nodes(&thread->task_busy_list);
		cmdq_dump_client_name(thread, b.client, sizeof(b.client));
		spin_unlock_irqrestore(&thread->chan->lock, flags);

		if (CMDQ_IS_SECURE_THREAD(i, cmdq)) {
			seq_printf(s, "thr%u: client:%s secure, not dumped\n",
				   i, b.client);
			continue;
		}

		if (b.task_nr && powered) {
			cmdq_dump_read_regs(thread, &b.regs);
			b.regs_valid = true;
		}
		cmdq_dump_format_brief(cmdq, &b, line, CMDQ_DUMP_LINE_LEN);
		seq_printf(s, "thr%u: %s\n", i, line);
	}
	if (powered)
		cmdq_dump_pm_put(cmdq);

	kfree(line);
	return 0;
}
DEFINE_SHOW_ATTRIBUTE(cmdq_dbg_summary);

static int cmdq_dbg_dump_show(struct seq_file *s, void *unused)
{
	struct cmdq *cmdq = s->private;
	struct cmdq_dump_snap *snap;
	u32 i, busy = 0;
	bool powered;

	snap = cmdq_dbg_snap_alloc();
	if (!snap)
		return -ENOMEM;

	powered = cmdq_dump_pm_get(cmdq);
	for (i = 0; i < cmdq->pdata->thread_nr; i++) {
		struct cmdq_thread *thread = &cmdq->thread[i];

		if (!thread->chan || CMDQ_IS_SECURE_THREAD(i, cmdq))
			continue;

		if (cmdq_dbg_snapshot(cmdq, thread, snap, powered)) {
			cmdq_dump_print_snap(cmdq, s, snap);
			busy++;
		}
	}
	if (powered)
		cmdq_dump_pm_put(cmdq);

	if (!busy)
		seq_puts(s, "no busy thread\n");

	kvfree(snap);
	return 0;
}
DEFINE_SHOW_ATTRIBUTE(cmdq_dbg_dump);

static int cmdq_dbg_thread_show(struct seq_file *s, void *unused)
{
	struct cmdq_dbg_thread *dt = s->private;
	struct cmdq *cmdq = dt->cmdq;
	struct cmdq_thread *thread = &cmdq->thread[dt->idx];
	struct cmdq_dump_snap *snap;
	bool powered;

	if (!thread->chan) {
		seq_printf(s, "thr%u: not requested by any client\n", dt->idx);
		return 0;
	}

	snap = cmdq_dbg_snap_alloc();
	if (!snap)
		return -ENOMEM;

	powered = cmdq_dump_pm_get(cmdq);
	if (cmdq_dbg_snapshot(cmdq, thread, snap, powered))
		cmdq_dump_print_snap(cmdq, s, snap);
	else
		seq_printf(s, "thr%u: idle\n", dt->idx);
	if (powered)
		cmdq_dump_pm_put(cmdq);

	kvfree(snap);
	return 0;
}
DEFINE_SHOW_ATTRIBUTE(cmdq_dbg_thread);

/* Called last in probe, so the files only appear once the GCE is set up */
static void cmdq_dump_debugfs_init(struct cmdq *cmdq)
{
	struct cmdq_dump *dump = cmdq->dump;
	struct device *dev = cmdq->mbox.dev;
	char name[16];
	u32 i;

	if (!dump)
		return;

	dump->dbg_thr = devm_kcalloc(dev, cmdq->pdata->thread_nr,
				     sizeof(*dump->dbg_thr), GFP_KERNEL);
	if (!dump->dbg_thr)
		return;

	dump->dir = debugfs_create_dir(dev_name(dev), cmdq_dbg_root);
	debugfs_create_file("summary", 0444, dump->dir, cmdq,
			    &cmdq_dbg_summary_fops);
	debugfs_create_file("dump", 0444, dump->dir, cmdq, &cmdq_dbg_dump_fops);

	for (i = 0; i < cmdq->pdata->thread_nr; i++) {
		if (CMDQ_IS_SECURE_THREAD(i, cmdq))
			continue;

		dump->dbg_thr[i].cmdq = cmdq;
		dump->dbg_thr[i].idx = i;
		snprintf(name, sizeof(name), "thread%u", i);
		debugfs_create_file(name, 0444, dump->dir, &dump->dbg_thr[i],
				    &cmdq_dbg_thread_fops);
	}
}

/* Waits for the readers, so it must run before the clocks are turned off */
static void cmdq_dump_debugfs_exit(struct cmdq *cmdq)
{
	if (cmdq->dump)
		debugfs_remove_recursive(cmdq->dump->dir);
}

static void cmdq_debugfs_root_init(void)
{
	cmdq_dbg_root = debugfs_create_dir("cmdq", NULL);
}

static void cmdq_debugfs_root_exit(void)
{
	debugfs_remove_recursive(cmdq_dbg_root);
}
#else
static inline void cmdq_dump_debugfs_init(struct cmdq *cmdq) {}
static inline void cmdq_dump_debugfs_exit(struct cmdq *cmdq) {}
static inline void cmdq_debugfs_root_init(void) {}
static inline void cmdq_debugfs_root_exit(void) {}
#endif /* CONFIG_DEBUG_FS */

static int cmdq_thread_suspend(struct cmdq *cmdq, struct cmdq_thread *thread)
{
	u32 status;

	writel(CMDQ_THR_SUSPEND, thread->base + CMDQ_THR_SUSPEND_TASK);

	/* If already disabled, treat as suspended successful. */
	if (!(readl(thread->base + CMDQ_THR_ENABLE_TASK) & CMDQ_THR_ENABLED))
		return 0;

	if (readl_poll_timeout_atomic(thread->base + CMDQ_THR_CURR_STATUS,
			status, status & CMDQ_THR_STATUS_SUSPENDED, 0, 10)) {
		dev_err(cmdq->mbox.dev, "suspend GCE thread 0x%x failed\n",
			(u32)(thread->base - cmdq->base));
		return -EFAULT;
	}

	return 0;
}

static void cmdq_thread_resume(struct cmdq_thread *thread)
{
	writel(CMDQ_THR_RESUME, thread->base + CMDQ_THR_SUSPEND_TASK);
}

static void cmdq_init(struct cmdq *cmdq)
{
	int i;

	WARN_ON(clk_bulk_prepare_enable(cmdq->pdata->gce_num, cmdq->clocks));

	cmdq_vm_toggle(cmdq, true);
	cmdq_gctl_value_toggle(cmdq, true);

	writel(CMDQ_THR_ACTIVE_SLOT_CYCLES, cmdq->base + CMDQ_THR_SLOT_CYCLES);
	for (i = 0; i <= CMDQ_MAX_EVENT; i++)
		writel(i, cmdq->base + CMDQ_SYNC_TOKEN_UPDATE);
	clk_bulk_disable_unprepare(cmdq->pdata->gce_num, cmdq->clocks);
}

static int cmdq_thread_reset(struct cmdq *cmdq, struct cmdq_thread *thread)
{
	u32 warm_reset;

	writel(CMDQ_THR_DO_WARM_RESET, thread->base + CMDQ_THR_WARM_RESET);
	if (readl_poll_timeout_atomic(thread->base + CMDQ_THR_WARM_RESET,
			warm_reset, !(warm_reset & CMDQ_THR_DO_WARM_RESET),
			0, 10)) {
		dev_err(cmdq->mbox.dev, "reset GCE thread 0x%x failed\n",
			(u32)(thread->base - cmdq->base));
		return -EFAULT;
	}

	return 0;
}

static void cmdq_thread_disable(struct cmdq *cmdq, struct cmdq_thread *thread)
{
	cmdq_thread_reset(cmdq, thread);
	writel(CMDQ_THR_DISABLED, thread->base + CMDQ_THR_ENABLE_TASK);
}

/* notify GCE to re-fetch commands by setting GCE thread PC */
static void cmdq_thread_invalidate_fetched_data(struct cmdq_thread *thread)
{
	writel(readl(thread->base + CMDQ_THR_CURR_ADDR),
	       thread->base + CMDQ_THR_CURR_ADDR);
}

static void cmdq_task_insert_into_thread(struct cmdq_task *task)
{
	struct device *dev = task->cmdq->mbox.dev;
	struct cmdq_thread *thread = task->thread;
	struct cmdq_task *prev_task = list_last_entry(
			&thread->task_busy_list, typeof(*task), list_entry);
	u64 *prev_task_base = prev_task->pkt->va_base;

	/* let previous task jump to this task */
	dma_sync_single_for_cpu(dev, prev_task->pa_base,
				prev_task->pkt->cmd_buf_size, DMA_TO_DEVICE);
	prev_task_base[CMDQ_NUM_CMD(prev_task->pkt) - 1] =
		(u64)CMDQ_JUMP_BY_PA << 32 |
		cmdq_reg_shift_addr(task->pa_base, task->cmdq->pdata);
	dma_sync_single_for_device(dev, prev_task->pa_base,
				   prev_task->pkt->cmd_buf_size, DMA_TO_DEVICE);

	cmdq_thread_invalidate_fetched_data(thread);
}

static bool cmdq_thread_is_in_wfe(struct cmdq_thread *thread)
{
	return readl(thread->base + CMDQ_THR_WAIT_TOKEN) & CMDQ_THR_IS_WAITING;
}

static void cmdq_task_exec_done(struct cmdq_task *task, int sta)
{
	struct cmdq_cb_data data;

	data.sta = sta;
	data.pkt = task->pkt;
	mbox_chan_received_data(task->thread->chan, &data);

	list_del(&task->list_entry);
}

static void cmdq_task_handle_error(struct cmdq_task *task)
{
	struct cmdq_thread *thread = task->thread;
	struct cmdq_task *next_task;
	struct cmdq *cmdq = task->cmdq;

	dev_err(cmdq->mbox.dev, "task 0x%p error\n", task);
	WARN_ON(cmdq_thread_suspend(cmdq, thread) < 0);
	next_task = list_first_entry_or_null(&thread->task_busy_list,
			struct cmdq_task, list_entry);
	if (next_task)
		writel(next_task->pa_base >> cmdq->pdata->shift,
		       thread->base + CMDQ_THR_CURR_ADDR);
	cmdq_thread_resume(thread);
}

static void cmdq_thread_irq_handler(struct cmdq *cmdq,
				    struct cmdq_thread *thread)
{
	struct cmdq_task *task, *tmp, *curr_task = NULL;
	u32 curr_pa, irq_flag, task_end_pa;
	bool err;

	irq_flag = readl(thread->base + CMDQ_THR_IRQ_STATUS);
	writel(~irq_flag, thread->base + CMDQ_THR_IRQ_STATUS);

	/*
	 * When ISR call this function, another CPU core could run
	 * "release task" right before we acquire the spin lock, and thus
	 * reset / disable this GCE thread, so we need to check the enable
	 * bit of this GCE thread.
	 */
	if (!(readl(thread->base + CMDQ_THR_ENABLE_TASK) & CMDQ_THR_ENABLED))
		return;

	if (irq_flag & CMDQ_THR_IRQ_ERROR)
		err = true;
	else if (irq_flag & CMDQ_THR_IRQ_DONE)
		err = false;
	else
		return;

	/* copy the thread before its tasks are completed below */
	if (err)
		cmdq_dump_auto(cmdq, thread, CMDQ_DUMP_ERROR, irq_flag);

	curr_pa = cmdq_reg_shift_addr(readl(thread->base + CMDQ_THR_CURR_ADDR), cmdq->pdata);

	task = list_first_entry_or_null(&thread->task_busy_list,
					struct cmdq_task, list_entry);
	if (task && task->pkt->loop) {
		struct cmdq_cb_data data;

		data.sta = err;
		data.pkt = task->pkt;
		mbox_chan_received_data(task->thread->chan, &data);
		return;
	}

	list_for_each_entry_safe(task, tmp, &thread->task_busy_list,
				 list_entry) {
		task_end_pa = task->pa_base + task->pkt->cmd_buf_size;
		if (curr_pa >= task->pa_base && curr_pa < task_end_pa)
			curr_task = task;

		if (!curr_task || curr_pa == task_end_pa - CMDQ_INST_SIZE) {
			cmdq_task_exec_done(task, 0);
			kfree(task);
		} else if (err) {
			cmdq_task_exec_done(task, -ENOEXEC);
			cmdq_task_handle_error(curr_task);
			kfree(task);
		}

		if (curr_task)
			break;
	}

	if (list_empty(&thread->task_busy_list))
		cmdq_thread_disable(cmdq, thread);
}

static irqreturn_t cmdq_irq_handler(int irq, void *dev)
{
	struct cmdq *cmdq = dev;
	unsigned long irq_status, flags = 0L;
	int bit;

	irq_status = readl(cmdq->base + CMDQ_CURR_IRQ_STATUS) & cmdq->irq_mask;
	if (!(irq_status ^ cmdq->irq_mask))
		return IRQ_NONE;

	for_each_clear_bit(bit, &irq_status, cmdq->pdata->thread_nr) {
		struct cmdq_thread *thread = &cmdq->thread[bit];

		spin_lock_irqsave(&thread->chan->lock, flags);
		cmdq_thread_irq_handler(cmdq, thread);
		spin_unlock_irqrestore(&thread->chan->lock, flags);
	}

	pm_runtime_mark_last_busy(cmdq->mbox.dev);

	return IRQ_HANDLED;
}

static int cmdq_runtime_resume(struct device *dev)
{
	struct cmdq *cmdq = dev_get_drvdata(dev);
	int ret;

	ret = clk_bulk_prepare_enable(cmdq->pdata->gce_num, cmdq->clocks);
	if (ret)
		return ret;

	cmdq_vm_toggle(cmdq, true);
	cmdq_gctl_value_toggle(cmdq, true);
	return 0;
}

static int cmdq_runtime_suspend(struct device *dev)
{
	struct cmdq *cmdq = dev_get_drvdata(dev);

	cmdq_gctl_value_toggle(cmdq, false);
	cmdq_vm_toggle(cmdq, false);
	clk_bulk_disable_unprepare(cmdq->pdata->gce_num, cmdq->clocks);
	return 0;
}

static int cmdq_suspend(struct device *dev)
{
	struct cmdq *cmdq = dev_get_drvdata(dev);
	struct cmdq_thread *thread;
	int i;
	bool task_running = false;

	cmdq->suspended = true;

	for (i = 0; i < cmdq->pdata->thread_nr; i++) {
		thread = &cmdq->thread[i];
		if (!list_empty(&thread->task_busy_list)) {
			task_running = true;
			break;
		}
	}

	if (task_running)
		dev_warn(dev, "exist running task(s) in suspend\n");

	return pm_runtime_force_suspend(dev);
}

static int cmdq_resume(struct device *dev)
{
	struct cmdq *cmdq = dev_get_drvdata(dev);

	WARN_ON(pm_runtime_force_resume(dev));
	cmdq->suspended = false;

	return 0;
}

static int cmdq_remove(struct platform_device *pdev)
{
	cmdq_dump_debugfs_exit(platform_get_drvdata(pdev));

	if (!IS_ENABLED(CONFIG_PM))
		cmdq_runtime_suspend(&pdev->dev);

	return 0;
}

static int cmdq_mbox_send_data(struct mbox_chan *chan, void *data)
{
	struct cmdq_pkt *pkt = (struct cmdq_pkt *)data;
	struct cmdq_thread *thread = (struct cmdq_thread *)chan->con_priv;
	struct cmdq *cmdq = dev_get_drvdata(chan->mbox->dev);
	struct cmdq_task *task;
	dma_addr_t curr_pa, end_pa;
	u32 idx = CMDQ_THR_IDX(thread, cmdq);
	int ret;

	/* Client should not flush new tasks if suspended. */
	WARN_ON(cmdq->suspended);

	ret = pm_runtime_get_sync(cmdq->mbox.dev);
	if (ret < 0)
		return ret;

	if (CMDQ_IS_SECURE_THREAD(idx, cmdq)) {
		ret = cmdq_sec_mbox.ops->send_data(chan, data);
		pm_runtime_mark_last_busy(cmdq->mbox.dev);
		pm_runtime_put_autosuspend(cmdq->mbox.dev);
		return ret;
	}

	task = kzalloc(sizeof(*task), GFP_ATOMIC);
	if (!task)
		return -ENOMEM;

	task->cmdq = cmdq;
	INIT_LIST_HEAD(&task->list_entry);
	task->pa_base = pkt->pa_base;
	task->thread = thread;
	task->pkt = pkt;

	if (list_empty(&thread->task_busy_list)) {
		/*
		 * The thread reset will clear thread related register to 0,
		 * including pc, end, priority, irq, suspend and enable. Thus
		 * set CMDQ_THR_ENABLED to CMDQ_THR_ENABLE_TASK will enable
		 * thread and make it running.
		 */
		WARN_ON(cmdq_thread_reset(cmdq, thread) < 0);

		writel(cmdq_reg_shift_addr(task->pa_base, cmdq->pdata),
		       thread->base + CMDQ_THR_CURR_ADDR);
		writel(cmdq_reg_shift_addr(task->pa_base + pkt->cmd_buf_size, cmdq->pdata),
		       thread->base + CMDQ_THR_END_ADDR);

		writel(thread->priority, thread->base + CMDQ_THR_PRIORITY);
		writel(CMDQ_THR_IRQ_EN, thread->base + CMDQ_THR_IRQ_ENABLE);
		writel(CMDQ_THR_ENABLED, thread->base + CMDQ_THR_ENABLE_TASK);
	} else {
		WARN_ON(cmdq_thread_suspend(cmdq, thread) < 0);
		curr_pa = cmdq_reg_revert_addr(readl(thread->base + CMDQ_THR_CURR_ADDR),
					       cmdq->pdata);
		end_pa = cmdq_reg_revert_addr(readl(thread->base + CMDQ_THR_END_ADDR),
					      cmdq->pdata);
		/* check boundary */
		if (curr_pa == end_pa - CMDQ_INST_SIZE ||
		    curr_pa == end_pa) {
			/* set to this task directly */
			writel(task->pa_base >> cmdq->pdata->shift,
			       thread->base + CMDQ_THR_CURR_ADDR);
		} else {
			cmdq_task_insert_into_thread(task);
			smp_mb(); /* modify jump before enable thread */
		}
		writel((task->pa_base + pkt->cmd_buf_size) >> cmdq->pdata->shift,
		       thread->base + CMDQ_THR_END_ADDR);
		cmdq_thread_resume(thread);
	}
	list_move_tail(&task->list_entry, &thread->task_busy_list);

	pm_runtime_mark_last_busy(cmdq->mbox.dev);

	return 0;
}

static int cmdq_mbox_startup(struct mbox_chan *chan)
{
	struct cmdq *cmdq = dev_get_drvdata(chan->mbox->dev);
	struct cmdq_thread *thread = (struct cmdq_thread *)chan->con_priv;
	u32 idx = CMDQ_THR_IDX(thread, cmdq);

	if (CMDQ_IS_SECURE_THREAD(idx, cmdq))
		cmdq_sec_mbox.ops->startup(chan);

	return 0;
}

static void cmdq_mbox_shutdown(struct mbox_chan *chan)
{
	struct cmdq_thread *thread = (struct cmdq_thread *)chan->con_priv;
	struct cmdq *cmdq = dev_get_drvdata(chan->mbox->dev);
	struct cmdq_task *task, *tmp;
	unsigned long flags;
	u32 idx = CMDQ_THR_IDX(thread, cmdq);

	WARN_ON(pm_runtime_get_sync(cmdq->mbox.dev) < 0);

	if (CMDQ_IS_SECURE_THREAD(idx, cmdq)) {
		cmdq_sec_mbox.ops->shutdown(chan);
		pm_runtime_mark_last_busy(cmdq->mbox.dev);
		pm_runtime_put_autosuspend(cmdq->mbox.dev);
		return;
	}

	spin_lock_irqsave(&thread->chan->lock, flags);
	if (list_empty(&thread->task_busy_list))
		goto done;

	WARN_ON(cmdq_thread_suspend(cmdq, thread) < 0);

	/* make sure executed tasks have success callback */
	cmdq_thread_irq_handler(cmdq, thread);
	if (list_empty(&thread->task_busy_list))
		goto done;

	list_for_each_entry_safe(task, tmp, &thread->task_busy_list,
				 list_entry) {
		cmdq_task_exec_done(task, -ECONNABORTED);
		kfree(task);
	}

	cmdq_thread_disable(cmdq, thread);

done:
	/*
	 * The thread->task_busy_list empty means thread already disable. The
	 * cmdq_mbox_send_data() always reset thread which clear disable and
	 * suspend statue when first pkt send to channel, so there is no need
	 * to do any operation here, only unlock and leave.
	 */
	spin_unlock_irqrestore(&thread->chan->lock, flags);

	pm_runtime_mark_last_busy(cmdq->mbox.dev);
}

static int cmdq_mbox_flush(struct mbox_chan *chan, unsigned long timeout)
{
	struct cmdq_thread *thread = (struct cmdq_thread *)chan->con_priv;
	struct cmdq_cb_data data;
	struct cmdq *cmdq = dev_get_drvdata(chan->mbox->dev);
	struct cmdq_task *task, *tmp;
	unsigned long flags;
	u32 enable;
	u32 idx = CMDQ_THR_IDX(thread, cmdq);
	int ret;

	if (CMDQ_IS_SECURE_THREAD(idx, cmdq)) {
		/*
		 * secure mbox_flush will be called inside the
		 * cmdq_sec_mbox.ops->send_data(chan);
		 */
		return 0;
	}

	ret = pm_runtime_get_sync(cmdq->mbox.dev);
	if (ret < 0)
		return ret;

	spin_lock_irqsave(&thread->chan->lock, flags);
	if (list_empty(&thread->task_busy_list))
		goto out;

	WARN_ON(cmdq_thread_suspend(cmdq, thread) < 0);
	while (!cmdq_thread_is_in_wfe(thread)) {
		cmdq_thread_resume(thread);
		spin_unlock_irqrestore(&thread->chan->lock, flags);
		if (readl_poll_timeout_atomic(thread->base + CMDQ_THR_ENABLE_TASK,
					      enable,
					      enable == 0 || cmdq_thread_is_in_wfe(thread),
					      1, timeout)) {
			dev_err(cmdq->mbox.dev, "Fail to wait GCE thread 0x%x done\n",
				(u32)(thread->base - cmdq->base));

			spin_lock_irqsave(&thread->chan->lock, flags);
			cmdq_dump_auto(cmdq, thread, CMDQ_DUMP_FLUSH_TIMEOUT, 0);
			spin_unlock_irqrestore(&thread->chan->lock, flags);

			return -EFAULT;
		}
		if (enable == 0) {
			pm_runtime_mark_last_busy(cmdq->mbox.dev);

			return 0;
		}

		spin_lock_irqsave(&thread->chan->lock, flags);
		if (list_empty(&thread->task_busy_list))
			goto out;

		WARN_ON(cmdq_thread_suspend(cmdq, thread) < 0);
	}

	list_for_each_entry_safe(task, tmp, &thread->task_busy_list,
				 list_entry) {
		data.sta = -ECONNABORTED;
		data.pkt = task->pkt;
		mbox_chan_received_data(task->thread->chan, &data);
		list_del(&task->list_entry);
		kfree(task);
	}

	cmdq_thread_disable(cmdq, thread);

out:
	spin_unlock_irqrestore(&thread->chan->lock, flags);
	pm_runtime_mark_last_busy(cmdq->mbox.dev);

	return 0;
}

static int cmdq_mbox_pm_resume(struct mbox_chan *chan)
{
	struct cmdq *cmdq = dev_get_drvdata(chan->mbox->dev);

	return pm_runtime_get_sync(cmdq->mbox.dev);
}

static void cmdq_mbox_pm_susepnd(struct mbox_chan *chan)
{
	struct cmdq *cmdq = dev_get_drvdata(chan->mbox->dev);

	pm_runtime_put_autosuspend(cmdq->mbox.dev);
}

static const struct mbox_chan_ops cmdq_mbox_chan_ops = {
	.send_data = cmdq_mbox_send_data,
	.startup = cmdq_mbox_startup,
	.shutdown = cmdq_mbox_shutdown,
	.flush = cmdq_mbox_flush,
	.power_get = cmdq_mbox_pm_resume,
	.power_put = cmdq_mbox_pm_susepnd,
};

static struct mbox_chan *cmdq_xlate(struct mbox_controller *mbox,
		const struct of_phandle_args *sp)
{
	int ind = sp->args[0];
	struct cmdq_thread *thread;

	if (ind >= mbox->num_chans)
		return ERR_PTR(-EINVAL);

	thread = (struct cmdq_thread *)mbox->chans[ind].con_priv;
	thread->priority = sp->args[1];
	thread->chan = &mbox->chans[ind];

	return &mbox->chans[ind];
}

static int cmdq_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct cmdq *cmdq;
	int err, i;
	struct device_node *phandle = dev->of_node;
	struct device_node *node;
	int alias_id = 0;
	static const char * const clk_name = "gce";
	static const char * const clk_names[] = { "gce0", "gce1" };
	static struct gce_sec_plat sec_plat = {0};
	u32 hwid = 0;

	cmdq = devm_kzalloc(dev, sizeof(*cmdq), GFP_KERNEL);
	if (!cmdq)
		return -ENOMEM;

	cmdq->base = devm_platform_ioremap_resource(pdev, 0);
	if (IS_ERR(cmdq->base))
		return PTR_ERR(cmdq->base);

	cmdq->irq = platform_get_irq(pdev, 0);
	if (cmdq->irq < 0)
		return cmdq->irq;

	cmdq->pdata = device_get_match_data(dev);
	if (!cmdq->pdata) {
		dev_err(dev, "failed to get match data\n");
		return -EINVAL;
	}

	cmdq->irq_mask = GENMASK(cmdq->pdata->thread_nr - 1, 0);

	dev_dbg(dev, "cmdq device: addr:0x%p, va:0x%p, irq:%d\n",
		dev, cmdq->base, cmdq->irq);

	if (cmdq->pdata->gce_num > 1) {
		hwid = of_alias_get_id(dev->of_node, clk_name);

		for_each_child_of_node(phandle->parent, node) {
			alias_id = of_alias_get_id(node, clk_name);
			if (alias_id >= 0 && alias_id < cmdq->pdata->gce_num) {
				cmdq->clocks[alias_id].id = clk_names[alias_id];
				cmdq->clocks[alias_id].clk = of_clk_get(node, 0);
				if (IS_ERR(cmdq->clocks[alias_id].clk)) {
					of_node_put(node);
					return dev_err_probe(dev,
							     PTR_ERR(cmdq->clocks[alias_id].clk),
							     "failed to get gce clk: %d\n",
							     alias_id);
				}
			}
		}
	} else {
		cmdq->clocks[alias_id].id = clk_name;
		cmdq->clocks[alias_id].clk = devm_clk_get(&pdev->dev, clk_name);
		if (IS_ERR(cmdq->clocks[alias_id].clk)) {
			return dev_err_probe(dev, PTR_ERR(cmdq->clocks[alias_id].clk),
					     "failed to get gce clk\n");
		}
	}

	if (cmdq->pdata->dma_mask_bit)
		dma_set_coherent_mask(dev, DMA_BIT_MASK(cmdq->pdata->dma_mask_bit));

	cmdq->mbox.dev = dev;
	cmdq->mbox.chans = devm_kcalloc(dev, cmdq->pdata->thread_nr,
					sizeof(*cmdq->mbox.chans), GFP_KERNEL);
	if (!cmdq->mbox.chans)
		return -ENOMEM;

	cmdq->mbox.num_chans = cmdq->pdata->thread_nr;
	cmdq->mbox.ops = &cmdq_mbox_chan_ops;
	cmdq->mbox.of_xlate = cmdq_xlate;

	/* make use of TXDONE_BY_ACK */
	cmdq->mbox.txdone_irq = false;
	cmdq->mbox.txdone_poll = false;

	cmdq->thread = devm_kcalloc(dev, cmdq->pdata->thread_nr,
					sizeof(*cmdq->thread), GFP_KERNEL);
	if (!cmdq->thread)
		return -ENOMEM;

	for (i = 0; i < cmdq->pdata->thread_nr; i++) {
		cmdq->thread[i].base = cmdq->base + CMDQ_THR_BASE +
				CMDQ_THR_SIZE * i;
		INIT_LIST_HEAD(&cmdq->thread[i].task_busy_list);
		cmdq->mbox.chans[i].con_priv = (void *)&cmdq->thread[i];
	}

	platform_set_drvdata(pdev, cmdq);

	/* before the IRQ, so devres frees the IRQ before stopping the dump */
	cmdq_dump_init(cmdq);
	cmdq_init(cmdq);

	err = devm_request_irq(dev, cmdq->irq, cmdq_irq_handler, IRQF_SHARED,
			       "mtk_cmdq", cmdq);
	if (err < 0) {
		dev_err(dev, "failed to register ISR (%d)\n", err);
		return err;
	}

	/* If Runtime PM is not available enable the clocks now. */
	if (!IS_ENABLED(CONFIG_PM)) {
		err = cmdq_runtime_resume(dev);
		if (err)
			return err;
	}

	err = devm_pm_runtime_enable(dev);
	if (err)
		return err;

	pm_runtime_set_autosuspend_delay(dev, CMDQ_MBOX_AUTOSUSPEND_DELAY_MS);
	pm_runtime_use_autosuspend(dev);

	err = devm_mbox_controller_register(dev, &cmdq->mbox);
	if (err < 0) {
		dev_err(dev, "failed to register mailbox: %d\n", err);
		return err;
	}

	if (of_property_read_u32_index(dev->of_node, "mediatek,gce-events", 0,
				       &sec_plat.cmdq_event) == 0) {
		struct platform_device *cmdq_sec;

		sec_plat.mbox = &cmdq->mbox;
		sec_plat.base = cmdq->base;
		sec_plat.hwid = hwid;
		sec_plat.secure_thread_nr = cmdq->pdata->secure_thread_nr;
		sec_plat.secure_thread_min = cmdq->pdata->secure_thread_min;
		sec_plat.shift = cmdq->pdata->shift;
		sec_plat.mminfra_offset = cmdq->pdata->mminfra_offset;

		cmdq_sec = platform_device_register_data(dev, "mtk-cmdq-sec",
							 PLATFORM_DEVID_AUTO,
							 &sec_plat,
							 sizeof(sec_plat));
		if (IS_ERR(cmdq_sec)) {
			dev_err(dev, "failed to register platform_device mtk-cmdq-sec\n");
			return PTR_ERR(cmdq_sec);
		}
	}

	cmdq_dump_debugfs_init(cmdq);

	return 0;
}

static const struct dev_pm_ops cmdq_pm_ops = {
	.suspend = cmdq_suspend,
	.resume = cmdq_resume,
	SET_RUNTIME_PM_OPS(cmdq_runtime_suspend,
			   cmdq_runtime_resume, NULL)
};

static const struct gce_plat gce_plat_mt6779 = {
	.thread_nr = 24,
	.shift = 3,
	.control_by_sw = false,
	.gce_num = 1
};

static const struct gce_plat gce_plat_mt8173 = {
	.thread_nr = 16,
	.shift = 0,
	.control_by_sw = false,
	.gce_num = 1
};

static const struct gce_plat gce_plat_mt8183 = {
	.thread_nr = 24,
	.shift = 0,
	.control_by_sw = false,
	.gce_num = 1
};

static const struct gce_plat gce_plat_mt8186 = {
	.thread_nr = 24,
	.shift = 3,
	.control_by_sw = true,
	.sw_ddr_en = true,
	.gce_num = 1
};

static const struct gce_plat gce_plat_mt8188 = {
	.thread_nr = 32,
	.shift = 3,
	.control_by_sw = true,
	.secure_thread_nr = 2,
	.secure_thread_min = 8,
	.gce_num = 2
};

static const struct gce_plat gce_plat_mt8189 = {
	.thread_nr = 32,
	.shift = 3,
	.mminfra_offset = 0x40000000, /* 1GB */
	.control_by_sw = false,
	.sw_ddr_en = true,
	.dma_mask_bit = 35,
	.secure_thread_nr = 2,
	.secure_thread_min = 8,
	.gce_num = 2
};

static const struct gce_plat gce_plat_mt8192 = {
	.thread_nr = 24,
	.shift = 3,
	.control_by_sw = true,
	.gce_num = 1
};

static const struct gce_plat gce_plat_mt8195 = {
	.thread_nr = 24,
	.shift = 3,
	.control_by_sw = true,
	.secure_thread_nr = 2,
	.secure_thread_min = 8,
	.gce_num = 2
};

static const struct gce_plat gce_plat_mt8196 = {
	.thread_nr = 32,
	.shift = 3,
	.mminfra_offset = 0x80000000, /* 2GB */
	.control_by_sw = true,
	.sw_ddr_en = true,
	.gce_vm = true,
	.dma_mask_bit = 35,
	.secure_thread_nr = 3,
	.secure_thread_min = 8,
	.gce_num = 2
};

static const struct of_device_id cmdq_of_ids[] = {
	{.compatible = "mediatek,mt6779-gce", .data = (void *)&gce_plat_mt6779},
	{.compatible = "mediatek,mt8173-gce", .data = (void *)&gce_plat_mt8173},
	{.compatible = "mediatek,mt8183-gce", .data = (void *)&gce_plat_mt8183},
	{.compatible = "mediatek,mt8186-gce", .data = (void *)&gce_plat_mt8186},
	{.compatible = "mediatek,mt8188-gce", .data = (void *)&gce_plat_mt8188},
	{.compatible = "mediatek,mt8189-gce", .data = (void *)&gce_plat_mt8189},
	{.compatible = "mediatek,mt8192-gce", .data = (void *)&gce_plat_mt8192},
	{.compatible = "mediatek,mt8195-gce", .data = (void *)&gce_plat_mt8195},
	{.compatible = "mediatek,mt8196-gce", .data = (void *)&gce_plat_mt8196},
	{}
};
MODULE_DEVICE_TABLE(of, cmdq_of_ids);

static struct platform_driver cmdq_drv = {
	.probe = cmdq_probe,
	.remove = cmdq_remove,
	.driver = {
		.name = "mtk_cmdq",
		.pm = &cmdq_pm_ops,
		.of_match_table = cmdq_of_ids,
	}
};

static int __init cmdq_drv_init(void)
{
	int ret;

	cmdq_debugfs_root_init();
	ret = platform_driver_register(&cmdq_drv);
	if (ret)
		cmdq_debugfs_root_exit();

	return ret;
}

static void __exit cmdq_drv_exit(void)
{
	platform_driver_unregister(&cmdq_drv);
	cmdq_debugfs_root_exit();
}

subsys_initcall(cmdq_drv_init);
module_exit(cmdq_drv_exit);

MODULE_LICENSE("GPL v2");
