// SPDX-License-Identifier: GPL-2.0
//
// Copyright (c) 2018 MediaTek Inc.

#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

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
#include <linux/timer.h>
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

/* packet dump: limits per dumped thread, and bits of cmdq_dump.flags */
#define CMDQ_DUMP_MAX_TASKS		8
#define CMDQ_DUMP_MAX_INSTS		1024
#define CMDQ_DUMP_MAX_THREADS		32
#define CMDQ_DUMP_NAME_LEN		32
#define CMDQ_DUMP_LINE_LEN		256
#define CMDQ_DUMP_RATELIMIT_INTERVAL	(5 * HZ)
#define CMDQ_DUMP_RATELIMIT_BURST	3
#define CMDQ_DUMP_SNAP_BUSY		0
#define CMDQ_DUMP_EXITING		1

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
 * Packet dump
 *
 * The thread registers and the packets of a GCE thread are copied under the
 * channel lock and printed as raw 64-bit instructions after the lock is
 * released. Nothing here suspends, resets or aborts a thread.
 *
 * Everything is off until the "enable" parameter is set. Then a dump is
 * taken when:
 *  - debugfs is read (cmdq/<gce>/{summary,dump,threadN}),
 *  - a thread raises an instruction error IRQ (error_dump),
 *  - the head task of a thread makes no progress for stall_ms.
 */
static bool cmdq_dump_enable;
module_param_named(enable, cmdq_dump_enable, bool, 0644);
MODULE_PARM_DESC(enable, "Enable GCE packet dump: debugfs, error and stall dumps (default: N)");

static unsigned int cmdq_stall_ms = 3000;
module_param_named(stall_ms, cmdq_stall_ms, uint, 0644);
MODULE_PARM_DESC(stall_ms,
		 "Dump a GCE thread whose head task makes no progress for this many ms (0: off)");

static bool cmdq_error_dump = true;
module_param_named(error_dump, cmdq_error_dump, bool, 0644);
MODULE_PARM_DESC(error_dump, "Dump a GCE thread that raises an instruction error IRQ");

/* Stall threshold in ms, 0 if stall detection is off */
static unsigned int cmdq_stall_threshold(void)
{
	return READ_ONCE(cmdq_dump_enable) ? READ_ONCE(cmdq_stall_ms) : 0;
}

enum cmdq_dump_reason {
	CMDQ_DUMP_MANUAL,
	CMDQ_DUMP_ERROR,
	CMDQ_DUMP_STALL,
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

struct cmdq_dump_task {
	dma_addr_t		pa;
	size_t			size;
	u32			inst_first;	/* index into cmdq_dump_snap.inst */
	u32			inst_nr;	/* recorded instructions */
	bool			loop;
};

/* Copy of a GCE thread and its packets */
struct cmdq_dump_snap {
	enum cmdq_dump_reason	reason;
	u32			reason_arg;	/* irq flag or stalled ms */
	u32			dropped;	/* error dumps dropped before */
	struct cmdq_dump_brief	thr;
	u32			task_nr;	/* recorded tasks */
	struct cmdq_dump_task	task[CMDQ_DUMP_MAX_TASKS];
	u32			inst_nr;
	u64			inst[CMDQ_DUMP_MAX_INSTS];
	u32			other_nr;
	struct cmdq_dump_brief	other[CMDQ_DUMP_MAX_THREADS];
};

struct cmdq_dump_thread {
	struct cmdq		*cmdq;
	struct cmdq_thread	*thread;
	struct timer_list	stall_timer;
	unsigned long		stall_start;	/* protected by chan->lock */
	bool			stall_reported;	/* protected by chan->lock */
};

struct cmdq_dump {
	struct cmdq		*cmdq;
	char			name[CMDQ_DUMP_NAME_LEN];
	struct dentry		*dir;
	struct work_struct	work;		/* prints @snap */
	unsigned long		flags;
	/*
	 * Separate limits, so stall reports from a low stall_ms cannot use up
	 * the budget of error dumps, which happen only once and are not retried.
	 */
	struct ratelimit_state	rs_error;
	struct ratelimit_state	rs_stall;
	atomic_t		dropped;
	struct cmdq_dump_snap	snap;		/* for automatic dumps */
	struct cmdq_dump_thread	thr[];
};

static struct dentry *cmdq_dbg_root;
static DEFINE_MUTEX(cmdq_dbg_root_lock);

/* Print one line to debugfs if @s is set, or to the kernel log */
static __printf(2, 3) void cmdq_dump_out(struct seq_file *s, const char *fmt, ...)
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
		pr_info("%pV\n", &vaf);
	}
	va_end(args);
}

static bool cmdq_dump_pm_get(struct cmdq *cmdq)
{
	if (!IS_ENABLED(CONFIG_PM))
		return true;

	/* Never power up the GCE, only read it while someone keeps it on */
	if (READ_ONCE(cmdq->suspended))
		return false;

	return pm_runtime_get_if_in_use(cmdq->mbox.dev) > 0;
}

static void cmdq_dump_pm_put(struct cmdq *cmdq)
{
	if (IS_ENABLED(CONFIG_PM))
		pm_runtime_put_autosuspend(cmdq->mbox.dev);
}

static bool cmdq_dump_read_regs(struct cmdq *cmdq, struct cmdq_thread *thread,
				struct cmdq_dump_regs *regs)
{
	if (!cmdq_dump_pm_get(cmdq))
		return false;

	regs->enable = readl(thread->base + CMDQ_THR_ENABLE_TASK);
	regs->status = readl(thread->base + CMDQ_THR_CURR_STATUS);
	regs->pc = readl(thread->base + CMDQ_THR_CURR_ADDR);
	regs->end = readl(thread->base + CMDQ_THR_END_ADDR);
	regs->wait = readl(thread->base + CMDQ_THR_WAIT_TOKEN);

	cmdq_dump_pm_put(cmdq);
	return true;
}

/*
 * A packet that never completes: pkt->loop is set, or its last instruction
 * is an absolute jump back into itself (e.g. the DRM CRC packet).
 */
static bool cmdq_task_is_loop(struct cmdq *cmdq, struct cmdq_task *task)
{
	struct cmdq_pkt *pkt = task->pkt;
	dma_addr_t start = task->pa_base, end = start + pkt->cmd_buf_size;
	dma_addr_t target;
	u64 inst;

	if (pkt->loop)
		return true;

	if (!pkt->va_base || pkt->cmd_buf_size < CMDQ_INST_SIZE)
		return false;

	inst = ((u64 *)pkt->va_base)[CMDQ_NUM_CMD(pkt) - 1];
	if (upper_32_bits(inst) != CMDQ_JUMP_BY_PA)
		return false;

	/* the jump target may or may not include mminfra_offset */
	target = cmdq_reg_revert_addr(lower_32_bits(inst), cmdq->pdata);
	if (target >= start && target < end)
		return true;

	target = (dma_addr_t)lower_32_bits(inst) << cmdq->pdata->shift;
	return target >= start && target < end;
}

/* Caller holds thread->chan->lock */
static void cmdq_dump_client_name(struct cmdq_thread *thread, char *buf,
				  size_t len)
{
	struct mbox_client *cl = thread->chan->cl;

	strscpy(buf, cl && cl->dev ? dev_name(cl->dev) : "-", len);
}

/* Caller holds thread->chan->lock */
static void cmdq_dump_snapshot(struct cmdq *cmdq, struct cmdq_thread *thread,
			       struct cmdq_dump_snap *snap)
{
	struct cmdq_task *task;

	memset(&snap->thr, 0, sizeof(snap->thr));
	snap->thr.idx = thread - cmdq->thread;
	snap->thr.list_read = true;
	cmdq_dump_client_name(thread, snap->thr.client, sizeof(snap->thr.client));
	snap->thr.regs_valid = cmdq_dump_read_regs(cmdq, thread, &snap->thr.regs);
	snap->task_nr = 0;
	snap->inst_nr = 0;
	snap->other_nr = 0;

	list_for_each_entry(task, &thread->task_busy_list, list_entry) {
		struct cmdq_dump_task *t;
		size_t n;

		snap->thr.task_nr++;
		if (snap->task_nr >= CMDQ_DUMP_MAX_TASKS)
			continue;

		t = &snap->task[snap->task_nr++];
		t->pa = task->pa_base;
		t->size = task->pkt->cmd_buf_size;
		t->loop = cmdq_task_is_loop(cmdq, task);
		t->inst_first = snap->inst_nr;

		n = min_t(size_t, t->size / CMDQ_INST_SIZE,
			  CMDQ_DUMP_MAX_INSTS - snap->inst_nr);
		if (!task->pkt->va_base)
			n = 0;
		if (n)
			memcpy(&snap->inst[snap->inst_nr], task->pkt->va_base,
			       n * CMDQ_INST_SIZE);
		t->inst_nr = n;
		snap->inst_nr += n;
	}
}

/*
 * Called with the channel lock of @self held, so the locks of the other
 * threads are only tried to avoid a deadlock.
 */
static void cmdq_dump_collect_others(struct cmdq *cmdq,
				     struct cmdq_thread *self,
				     struct cmdq_dump_snap *snap)
{
	u32 i;

	snap->other_nr = 0;
	for (i = 0; i < cmdq->pdata->thread_nr; i++) {
		struct cmdq_thread *thread = &cmdq->thread[i];
		struct cmdq_dump_brief *b;
		unsigned long flags;

		if (snap->other_nr >= CMDQ_DUMP_MAX_THREADS)
			break;
		if (thread == self || !thread->chan ||
		    CMDQ_IS_SECURE_THREAD(i, cmdq))
			continue;

		b = &snap->other[snap->other_nr];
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

		b->regs_valid = cmdq_dump_read_regs(cmdq, thread, &b->regs);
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

static void cmdq_dump_print_snap(struct cmdq *cmdq,
				 const struct cmdq_dump_snap *snap,
				 struct seq_file *s)
{
	const struct cmdq_dump_brief *thr = &snap->thr;
	const char *name = cmdq->dump->name;
	char *line;
	dma_addr_t pc = 0;
	bool pc_found = false;
	u32 idx = thr->idx;
	u32 i, j;

	switch (snap->reason) {
	case CMDQ_DUMP_ERROR:
		cmdq_dump_out(s, "%s thr%u: ===== dump begin: instruction error irq_flag:%#x =====",
			      name, idx, snap->reason_arg);
		break;
	case CMDQ_DUMP_STALL:
		cmdq_dump_out(s, "%s thr%u: ===== dump begin: no progress for %u ms =====",
			      name, idx, snap->reason_arg);
		break;
	default:
		cmdq_dump_out(s, "%s thr%u: ===== dump begin: debugfs =====",
			      name, idx);
		break;
	}

	line = kmalloc(CMDQ_DUMP_LINE_LEN, GFP_KERNEL);
	if (line) {
		cmdq_dump_format_brief(cmdq, thr, line, CMDQ_DUMP_LINE_LEN);
		cmdq_dump_out(s, "%s thr%u: %s", name, idx, line);
	}
	cmdq_dump_out(s, "%s thr%u: shift:%u mminfra_offset:%pad",
		      name, idx, cmdq->pdata->shift, &cmdq->pdata->mminfra_offset);

	if (thr->regs_valid)
		pc = cmdq_reg_revert_addr(thr->regs.pc, cmdq->pdata);

	for (i = 0; i < snap->task_nr; i++) {
		const struct cmdq_dump_task *t = &snap->task[i];
		size_t total = t->size / CMDQ_INST_SIZE;

		cmdq_dump_out(s, "%s thr%u: task[%u] pa:%pad size:%zu inst:%zu%s",
			      name, idx, i, &t->pa, t->size, total,
			      t->loop ? " loop" : "");

		for (j = 0; j < t->inst_nr; j++) {
			dma_addr_t pa = t->pa + (dma_addr_t)j * CMDQ_INST_SIZE;
			bool cur = thr->regs_valid && pa == pc;

			pc_found |= cur;
			cmdq_dump_out(s, "%s thr%u: %s[%03u] pa:%pad inst:%#018llx",
				      name, idx, cur ? ">>" : "  ", j, &pa,
				      snap->inst[t->inst_first + j]);
		}

		if (t->inst_nr < total)
			cmdq_dump_out(s, "%s thr%u: task[%u] truncated: %u/%zu inst recorded",
				      name, idx, i, t->inst_nr, total);
	}

	if (snap->task_nr < thr->task_nr)
		cmdq_dump_out(s, "%s thr%u: %u more task(s) not recorded",
			      name, idx, thr->task_nr - snap->task_nr);
	if (thr->regs_valid && thr->task_nr && !pc_found)
		cmdq_dump_out(s, "%s thr%u: pc is not on any recorded instruction",
			      name, idx);

	for (i = 0; line && i < snap->other_nr; i++) {
		cmdq_dump_format_brief(cmdq, &snap->other[i], line,
				       CMDQ_DUMP_LINE_LEN);
		cmdq_dump_out(s, "%s thr%u: other thr%u %s",
			      name, idx, snap->other[i].idx, line);
	}

	if (snap->dropped)
		cmdq_dump_out(s, "%s thr%u: %u error dump(s) dropped before this one",
			      name, idx, snap->dropped);

	cmdq_dump_out(s, "%s thr%u: ===== dump end =====", name, idx);
	kfree(line);
}

static void cmdq_dump_work_fn(struct work_struct *work)
{
	struct cmdq_dump *dump = container_of(work, struct cmdq_dump, work);

	cmdq_dump_print_snap(dump->cmdq, &dump->snap, NULL);
	clear_bit_unlock(CMDQ_DUMP_SNAP_BUSY, &dump->flags);
}

/*
 * Copy @thread into the shared snapshot and print it from a worker, so it
 * can be used in IRQ and timer context. Caller holds thread->chan->lock.
 * Returns false if the dump was dropped (busy or rate limited).
 */
static bool cmdq_dump_auto(struct cmdq *cmdq, struct cmdq_thread *thread,
			   enum cmdq_dump_reason reason, u32 arg)
{
	struct cmdq_dump *dump = cmdq->dump;
	struct cmdq_dump_snap *snap;
	struct ratelimit_state *rs;

	if (!dump || !READ_ONCE(cmdq_dump_enable) ||
	    test_bit(CMDQ_DUMP_EXITING, &dump->flags))
		return false;

	if (test_and_set_bit_lock(CMDQ_DUMP_SNAP_BUSY, &dump->flags))
		return false;

	rs = reason == CMDQ_DUMP_ERROR ? &dump->rs_error : &dump->rs_stall;
	if (!__ratelimit(rs)) {
		clear_bit_unlock(CMDQ_DUMP_SNAP_BUSY, &dump->flags);
		return false;
	}

	snap = &dump->snap;
	snap->reason = reason;
	snap->reason_arg = arg;
	snap->dropped = atomic_xchg(&dump->dropped, 0);
	cmdq_dump_snapshot(cmdq, thread, snap);
	cmdq_dump_collect_others(cmdq, thread, snap);
	schedule_work(&dump->work);

	return true;
}

/* Caller holds thread->chan->lock */
static void cmdq_dump_error(struct cmdq *cmdq, struct cmdq_thread *thread,
			    u32 irq_flag)
{
	if (!cmdq->dump || !READ_ONCE(cmdq_dump_enable) ||
	    !READ_ONCE(cmdq_error_dump))
		return;

	if (!cmdq_dump_auto(cmdq, thread, CMDQ_DUMP_ERROR, irq_flag))
		atomic_inc(&cmdq->dump->dropped);
}

/*
 * Re-arm the stall timer after the head task of @thread changed, or stop it
 * if the thread became idle. Caller holds thread->chan->lock.
 */
static void cmdq_stall_update(struct cmdq *cmdq, struct cmdq_thread *thread)
{
	unsigned int ms = cmdq_stall_threshold();
	struct cmdq_dump_thread *dt;
	struct cmdq_task *task;

	if (!cmdq->dump)
		return;

	dt = &cmdq->dump->thr[thread - cmdq->thread];
	task = list_first_entry_or_null(&thread->task_busy_list,
					struct cmdq_task, list_entry);
	if (!ms || !task || cmdq_task_is_loop(cmdq, task)) {
		timer_delete(&dt->stall_timer);
		return;
	}

	dt->stall_start = jiffies;
	dt->stall_reported = false;
	mod_timer(&dt->stall_timer, dt->stall_start + msecs_to_jiffies(ms));
}

static void cmdq_stall_timeout(struct timer_list *t)
{
	struct cmdq_dump_thread *dt = from_timer(dt, t, stall_timer);
	unsigned int ms = cmdq_stall_threshold();
	struct cmdq_thread *thread = dt->thread;
	struct cmdq_task *task;
	unsigned long flags, expire;

	if (!thread->chan)
		return;

	spin_lock_irqsave(&thread->chan->lock, flags);
	task = list_first_entry_or_null(&thread->task_busy_list,
					struct cmdq_task, list_entry);
	if (!ms || !task || dt->stall_reported ||
	    cmdq_task_is_loop(dt->cmdq, task))
		goto unlock;

	/* stall_ms may have been raised after the timer was armed */
	expire = dt->stall_start + msecs_to_jiffies(ms);
	if (time_before(jiffies, expire)) {
		mod_timer(&dt->stall_timer, expire);
		goto unlock;
	}

	if (cmdq_dump_auto(dt->cmdq, thread, CMDQ_DUMP_STALL,
			   jiffies_to_msecs(jiffies - dt->stall_start)))
		dt->stall_reported = true;
	else
		mod_timer(&dt->stall_timer, jiffies + HZ);

unlock:
	spin_unlock_irqrestore(&thread->chan->lock, flags);
}

static void cmdq_stall_stop_all(struct cmdq *cmdq)
{
	u32 i;

	if (!cmdq->dump)
		return;

	for (i = 0; i < cmdq->pdata->thread_nr; i++)
		timer_delete_sync(&cmdq->dump->thr[i].stall_timer);
}

static void cmdq_stall_restart_all(struct cmdq *cmdq)
{
	u32 i;

	if (!cmdq->dump)
		return;

	for (i = 0; i < cmdq->pdata->thread_nr; i++) {
		struct cmdq_thread *thread = &cmdq->thread[i];
		unsigned long flags;

		if (!thread->chan)
			continue;

		spin_lock_irqsave(&thread->chan->lock, flags);
		cmdq_stall_update(cmdq, thread);
		spin_unlock_irqrestore(&thread->chan->lock, flags);
	}
}

/* debugfs only prints a hint while the dump is disabled */
static bool cmdq_dbg_disabled(struct cmdq *cmdq, struct seq_file *s)
{
	if (READ_ONCE(cmdq_dump_enable))
		return false;

	seq_printf(s, "%s: packet dump disabled, echo Y > /sys/module/%s/parameters/enable\n",
		   cmdq->dump->name, KBUILD_MODNAME);
	return true;
}

/* Returns false if @thread is idle */
static bool cmdq_dbg_snapshot(struct cmdq *cmdq, struct cmdq_thread *thread,
			      struct cmdq_dump_snap *snap)
{
	unsigned long flags;
	bool busy;

	spin_lock_irqsave(&thread->chan->lock, flags);
	busy = !list_empty(&thread->task_busy_list);
	if (busy) {
		snap->reason = CMDQ_DUMP_MANUAL;
		snap->reason_arg = 0;
		snap->dropped = 0;
		cmdq_dump_snapshot(cmdq, thread, snap);
	}
	spin_unlock_irqrestore(&thread->chan->lock, flags);

	return busy;
}

static int cmdq_dbg_summary_show(struct seq_file *s, void *unused)
{
	struct cmdq *cmdq = s->private;
	struct cmdq_dump *dump = cmdq->dump;
	char *line;
	u32 i;

	if (cmdq_dbg_disabled(cmdq, s))
		return 0;

	line = kmalloc(CMDQ_DUMP_LINE_LEN, GFP_KERNEL);
	if (!line)
		return -ENOMEM;

	seq_printf(s, "%s: threads:%u shift:%u mminfra_offset:%pad stall_ms:%u error_dump:%d dropped:%d\n",
		   dump->name, cmdq->pdata->thread_nr, cmdq->pdata->shift,
		   &cmdq->pdata->mminfra_offset, READ_ONCE(cmdq_stall_ms),
		   READ_ONCE(cmdq_error_dump), atomic_read(&dump->dropped));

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
			seq_printf(s, "%s thr%u: client:%s secure, not dumped\n",
				   dump->name, i, b.client);
			continue;
		}

		if (b.task_nr)
			b.regs_valid = cmdq_dump_read_regs(cmdq, thread, &b.regs);
		cmdq_dump_format_brief(cmdq, &b, line, CMDQ_DUMP_LINE_LEN);
		seq_printf(s, "%s thr%u: %s\n", dump->name, i, line);
	}

	kfree(line);
	return 0;
}
DEFINE_SHOW_ATTRIBUTE(cmdq_dbg_summary);

static int cmdq_dbg_dump_show(struct seq_file *s, void *unused)
{
	struct cmdq *cmdq = s->private;
	struct cmdq_dump_snap *snap;
	u32 i, busy = 0;

	if (cmdq_dbg_disabled(cmdq, s))
		return 0;

	snap = kvzalloc(sizeof(*snap), GFP_KERNEL);
	if (!snap)
		return -ENOMEM;

	for (i = 0; i < cmdq->pdata->thread_nr; i++) {
		struct cmdq_thread *thread = &cmdq->thread[i];

		if (!thread->chan || CMDQ_IS_SECURE_THREAD(i, cmdq))
			continue;

		if (cmdq_dbg_snapshot(cmdq, thread, snap)) {
			cmdq_dump_print_snap(cmdq, snap, s);
			busy++;
		}
	}

	if (!busy)
		seq_printf(s, "%s: no busy thread\n", cmdq->dump->name);

	kvfree(snap);
	return 0;
}
DEFINE_SHOW_ATTRIBUTE(cmdq_dbg_dump);

static int cmdq_dbg_thread_show(struct seq_file *s, void *unused)
{
	struct cmdq_dump_thread *dt = s->private;
	struct cmdq *cmdq = dt->cmdq;
	struct cmdq_thread *thread = dt->thread;
	u32 idx = thread - cmdq->thread;
	struct cmdq_dump_snap *snap;

	if (cmdq_dbg_disabled(cmdq, s))
		return 0;

	if (!thread->chan) {
		seq_printf(s, "%s thr%u: not requested by any client\n",
			   cmdq->dump->name, idx);
		return 0;
	}

	snap = kvzalloc(sizeof(*snap), GFP_KERNEL);
	if (!snap)
		return -ENOMEM;

	if (cmdq_dbg_snapshot(cmdq, thread, snap))
		cmdq_dump_print_snap(cmdq, snap, s);
	else
		seq_printf(s, "%s thr%u: idle\n", cmdq->dump->name, idx);

	kvfree(snap);
	return 0;
}
DEFINE_SHOW_ATTRIBUTE(cmdq_dbg_thread);

static void cmdq_dump_debugfs_init(struct cmdq *cmdq)
{
	struct cmdq_dump *dump = cmdq->dump;
	char name[16];
	u32 i;

	mutex_lock(&cmdq_dbg_root_lock);
	if (!cmdq_dbg_root)
		cmdq_dbg_root = debugfs_create_dir("cmdq", NULL);
	mutex_unlock(&cmdq_dbg_root_lock);

	dump->dir = debugfs_create_dir(dump->name, cmdq_dbg_root);
	debugfs_create_file("summary", 0444, dump->dir, cmdq,
			    &cmdq_dbg_summary_fops);
	debugfs_create_file("dump", 0444, dump->dir, cmdq, &cmdq_dbg_dump_fops);

	for (i = 0; i < cmdq->pdata->thread_nr; i++) {
		if (CMDQ_IS_SECURE_THREAD(i, cmdq))
			continue;

		snprintf(name, sizeof(name), "thread%u", i);
		debugfs_create_file(name, 0444, dump->dir, &dump->thr[i],
				    &cmdq_dbg_thread_fops);
	}
}

static void cmdq_dump_exit(void *data)
{
	struct cmdq *cmdq = data;
	struct cmdq_dump *dump = cmdq->dump;
	u32 i;

	set_bit(CMDQ_DUMP_EXITING, &dump->flags);
	debugfs_remove_recursive(dump->dir);
	for (i = 0; i < cmdq->pdata->thread_nr; i++)
		timer_shutdown_sync(&dump->thr[i].stall_timer);
	cancel_work_sync(&dump->work);
}

static void cmdq_dump_init(struct cmdq *cmdq)
{
	struct device *dev = cmdq->mbox.dev;
	struct cmdq_dump *dump;
	int id;
	u32 i;

	dump = devm_kzalloc(dev, struct_size(dump, thr, cmdq->pdata->thread_nr),
			    GFP_KERNEL);
	if (!dump)
		return;

	dump->cmdq = cmdq;
	id = of_alias_get_id(dev->of_node, "gce");
	if (id >= 0)
		snprintf(dump->name, sizeof(dump->name), "gce%d", id);
	else
		strscpy(dump->name, dev_name(dev), sizeof(dump->name));

	INIT_WORK(&dump->work, cmdq_dump_work_fn);
	atomic_set(&dump->dropped, 0);
	ratelimit_state_init(&dump->rs_error, CMDQ_DUMP_RATELIMIT_INTERVAL,
			     CMDQ_DUMP_RATELIMIT_BURST);
	ratelimit_set_flags(&dump->rs_error, RATELIMIT_MSG_ON_RELEASE);
	ratelimit_state_init(&dump->rs_stall, CMDQ_DUMP_RATELIMIT_INTERVAL,
			     CMDQ_DUMP_RATELIMIT_BURST);
	ratelimit_set_flags(&dump->rs_stall, RATELIMIT_MSG_ON_RELEASE);

	for (i = 0; i < cmdq->pdata->thread_nr; i++) {
		dump->thr[i].cmdq = cmdq;
		dump->thr[i].thread = &cmdq->thread[i];
		timer_setup(&dump->thr[i].stall_timer, cmdq_stall_timeout, 0);
	}

	/*
	 * Registered after the devm allocation of @dump and before the IRQ and
	 * the mailbox controller, so it runs after both are gone and before
	 * @dump is freed, also when the probe fails later.
	 */
	cmdq->dump = dump;
	if (devm_add_action_or_reset(dev, cmdq_dump_exit, cmdq)) {
		cmdq->dump = NULL;
		return;
	}

	cmdq_dump_debugfs_init(cmdq);
}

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
	struct cmdq_task *task, *tmp, *curr_task = NULL, *first;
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

	/* snapshot before the tasks are completed and the thread is changed */
	if (err)
		cmdq_dump_error(cmdq, thread, irq_flag);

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
	first = task;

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

	/* the head task changed: the thread made progress */
	if (list_first_entry_or_null(&thread->task_busy_list,
				     struct cmdq_task, list_entry) != first)
		cmdq_stall_update(cmdq, thread);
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

	/* the stall timer must not read the GCE while it is powered off */
	cmdq_stall_stop_all(cmdq);

	return pm_runtime_force_suspend(dev);
}

static int cmdq_resume(struct device *dev)
{
	struct cmdq *cmdq = dev_get_drvdata(dev);

	WARN_ON(pm_runtime_force_resume(dev));
	cmdq->suspended = false;
	cmdq_stall_restart_all(cmdq);

	return 0;
}

static int cmdq_remove(struct platform_device *pdev)
{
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
	unsigned long curr_pa, end_pa;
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

	/* first task of an idle thread: start watching it */
	if (list_is_singular(&thread->task_busy_list))
		cmdq_stall_update(cmdq, thread);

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
	cmdq_stall_update(cmdq, thread);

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
	cmdq_stall_update(cmdq, thread);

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
	return platform_driver_register(&cmdq_drv);
}

static void __exit cmdq_drv_exit(void)
{
	platform_driver_unregister(&cmdq_drv);
	debugfs_remove_recursive(cmdq_dbg_root);
}

subsys_initcall(cmdq_drv_init);
module_exit(cmdq_drv_exit);

MODULE_LICENSE("GPL v2");
