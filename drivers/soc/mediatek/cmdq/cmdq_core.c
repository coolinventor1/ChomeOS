/*
 * Copyright (c) 2015 MediaTek Inc.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/uaccess.h>
#include <linux/sched.h>
#include <linux/dma-mapping.h>
#include <linux/errno.h>
#include <linux/spinlock.h>
#include <linux/mutex.h>
#include <linux/vmalloc.h>
#include <linux/atomic.h>
#include <linux/slab.h>
#include <linux/workqueue.h>
#include <linux/memory.h>
#include <linux/ftrace.h>
#include <linux/seq_file.h>
#include <linux/kthread.h>
#include <linux/delay.h>
#include <linux/clk.h>
#include <linux/clk-provider.h>
#include <linux/of.h>
#include <linux/of_platform.h>

#include "cmdq_core.h"
#include "cmdq_reg.h"
#include "cmdq_device.h"
#include "cmdq_platform.h"
#include "cmdq_subsys.h"

static void cmdq_core_handle_error(struct cmdq_context *cqctx,
				   int32_t thread,
				   int32_t value);

static void cmdq_core_handle_done(struct cmdq_context *cqctx,
				  int32_t thread,
				  int32_t value);

static void cmdq_core_consume_waiting_list(struct work_struct *work);

static bool cmdq_core_verfiy_command_end(const struct cmdq_task *task);

static void cmdq_core_invalidate_hw_fetched_buffer(void __iomem *gce_base_va,
						   int32_t thread);

static uint32_t cmdq_get_cookie_cnt(void __iomem *gce_base_va, uint32_t tid)
{
	uint32_t cnt;

	cnt = cmdq_reg_read1_calc_offset(gce_base_va, CMDQ_THR_EXEC_CNT_OFFSET,
					 CMDQ_THR_SHIFT, tid);
	cnt &= CMDQ_MAX_COOKIE_VALUE;
	return cnt;
}

static void *cmdq_core_alloc_hw_buffer(struct cmdq_context *cqctx, size_t size,
				       dma_addr_t *dma_handle, const gfp_t flag)
{
	void *va;
	dma_addr_t pa;
	struct device *dev = &cqctx->pdev->dev;

	va = dma_alloc_coherent(dev, size, &pa, flag);
	*dma_handle = pa;
	return va;
}

static void cmdq_core_free_hw_buffer(struct device *dev, size_t size,
				     void *cpu_addr, dma_addr_t dma_handle)
{
	dma_free_coherent(dev, size, cpu_addr, dma_handle);
}

static bool cmdq_core_init_emergency_buffer(struct cmdq_context *cqctx)
{
	int i;

	memset(&cqctx->emergency_buf[0], 0, sizeof(cqctx->emergency_buf));

	for (i = 0; i < CMDQ_EMERGENCY_BLOCK_NUM; ++i) {
		struct cmdq_emergency_buffer *buf = &cqctx->emergency_buf[i];

		buf->va = cmdq_core_alloc_hw_buffer(cqctx,
						    CMDQ_EMERGENCY_BLOCK_SIZE,
						    &buf->pa,
						    GFP_KERNEL);
		buf->size = CMDQ_EMERGENCY_BLOCK_SIZE;
		buf->used = false;
	}

	return true;
}

static bool cmdq_core_uninit_emergency_buffer(struct cmdq_context *cqctx)
{
	int i;
	struct device *dev = &cqctx->pdev->dev;

	for (i = 0; i < CMDQ_EMERGENCY_BLOCK_NUM; ++i) {
		struct cmdq_emergency_buffer *buf = &cqctx->emergency_buf[i];

		cmdq_core_free_hw_buffer(&cqctx->pdev->dev,
					 CMDQ_EMERGENCY_BLOCK_SIZE,
					 buf->va,
					 buf->pa);
		if (buf->used)
			dev_err(dev,
				"emergency buffer %d, 0x%p, 0x%p still using\n",
				i, buf->va, &buf->pa);
	}

	memset(&cqctx->emergency_buf[0], 0, sizeof(cqctx->emergency_buf));

	return true;
}

/* allocate from emergency buffer */
static bool cmdq_core_alloc_emergency_buffer(struct cmdq_context *cqctx,
					     void **va,
					     dma_addr_t *pa)
{
	int i;
	bool ret = false;

	spin_lock(&cqctx->emergency_lock);
	for (i = 0; i < CMDQ_EMERGENCY_BLOCK_NUM; ++i) {
		/* find a free emergency buffer */
		if (!cqctx->emergency_buf[i].used &&
		    cqctx->emergency_buf[i].va) {
			cqctx->emergency_buf[i].used = true;
			*va = cqctx->emergency_buf[i].va;
			*pa = cqctx->emergency_buf[i].pa;
			ret = true;
			break;
		}
	}
	spin_unlock(&cqctx->emergency_lock);

	return ret;
}

/* free to emergency buffer */
static void cmdq_core_free_emergency_buffer(struct cmdq_context *cqctx,
					    void *va,
					    dma_addr_t pa)
{
	int i;

	spin_lock(&cqctx->emergency_lock);
	for (i = 0; i < CMDQ_EMERGENCY_BLOCK_NUM; ++i) {
		if (cqctx->emergency_buf[i].used &&
		    va == cqctx->emergency_buf[i].va) {
			cqctx->emergency_buf[i].used = false;
			break;
		}
	}
	spin_unlock(&cqctx->emergency_lock);
}

int32_t cmdq_subsys_from_phys_addr(struct cmdq_context *cqctx,
				   uint32_t phys_addr)
{
	const uint32_t msb = (phys_addr & 0x0ffff0000) >> 16;
	int32_t subsys_id = cmdq_subsys_base_addr_to_id(msb);
	struct device *dev = &cqctx->pdev->dev;

	if (subsys_id == -1)
		dev_err(dev,
			"unrecognized subsys, msb=0x%04x, phys_addr:0x%08x\n",
			msb, phys_addr);

	return subsys_id;
}

/* for kmemcache, initialize variables of struct cmdq_task (without buffers) */
static void cmdq_core_task_ctor(void *param)
{
	struct cmdq_task *task = (struct cmdq_task *)param;

	memset(task, 0, sizeof(struct cmdq_task));
	INIT_LIST_HEAD(&task->list_entry);
	task->task_state = TASK_STATE_IDLE;
	task->thread = CMDQ_INVALID_THREAD;
}

static void cmdq_task_free_task_command_buffer(struct cmdq_task *task)
{
	struct cmdq_context *cqctx = task->cqctx;
	struct device *dev = &cqctx->pdev->dev;

	if (task->va_base) {
		if (task->use_emergency_buf)
			cmdq_core_free_emergency_buffer(cqctx,
							task->va_base,
							task->mva_base);
		else
			cmdq_core_free_hw_buffer(dev,
						 task->buf_size,
						 task->va_base,
						 task->mva_base);

		task->va_base = NULL;
		task->mva_base = 0;
		task->buf_size = 0;
		task->command_size = 0;
		task->cmd_end = NULL;
	}
}

/*
 * Ensures size of command buffer of the given task
 * Existing buffer will be copied to new buffer.
 * This buffer is guranteed to be physically continuous.
 * returns -ENOMEM if cannot allocate new buffer
 */
static int32_t cmdq_core_task_realloc_buffer_size(struct cmdq_task *task,
						  uint32_t size)
{
	void *new_buf;
	dma_addr_t new_mva_base;
	int32_t cmd_size;
	uint32_t *cmd_end;
	struct cmdq_context *cqctx = task->cqctx;
	struct device *dev = &cqctx->pdev->dev;

	if (task->va_base && task->buf_size >= size) {
		/* buffer size is already good, do nothing. */
		return 0;
	}

	do {
		/* allocate new buffer, try if we can alloc without reclaim */
		new_buf = cmdq_core_alloc_hw_buffer(cqctx,
						    size, &new_mva_base,
						    GFP_KERNEL |
						    __GFP_NO_KSWAPD);

		if (new_buf) {
			task->use_emergency_buf = false;
			break;
		}

		/* failed, try emergency buffer */
		if (size <= CMDQ_EMERGENCY_BLOCK_SIZE)
			cmdq_core_alloc_emergency_buffer(cqctx,
							 &new_buf,
							 &new_mva_base);

		if (new_buf) {
			task->use_emergency_buf = true;
			break;
		}

		/* finally try reclaim */
		new_buf = cmdq_core_alloc_hw_buffer(cqctx, size,
						    &new_mva_base, GFP_KERNEL);
		if (new_buf) {
			task->use_emergency_buf = false;
			break;
		}
	} while (0);

	if (NULL == new_buf) {
		dev_err(dev, "realloc cmd buffer of size %d failed\n", size);
		return -ENOMEM;
	}

	memset(new_buf, 0, size);

	/* copy and release old buffer */
	if (task->va_base)
		memcpy(new_buf, task->va_base, task->buf_size);

	/*
	 * we should keep track of cmd_end and cmd_size
	 * since they are cleared in free command buffer
	 */
	cmd_end = task->cmd_end;
	cmd_size = task->command_size;
	cmdq_task_free_task_command_buffer(task);

	/* attach the new buffer */
	task->va_base = (uint32_t *)new_buf;
	task->mva_base = new_mva_base;
	task->buf_size = size;
	task->cmd_end = cmd_end;
	task->command_size = cmd_size;

	return 0;
}

/* allocate and initialize struct cmdq_task and its command buffer */
static struct cmdq_task *cmdq_core_task_create(struct cmdq_context *cqctx)
{
	struct cmdq_task *task;
	int32_t status;
	struct device *dev = &cqctx->pdev->dev;

	task = (struct cmdq_task *)kmem_cache_alloc(cqctx->task_cache,
						    GFP_KERNEL);
	task->cqctx = cqctx;
	status = cmdq_core_task_realloc_buffer_size
			(task, CMDQ_INITIAL_CMD_BLOCK_SIZE);
	if (status < 0) {
		dev_err(dev, "allocate command buffer failed\n");
		kmem_cache_free(cqctx->task_cache, task);
		task = NULL;
		return NULL;
	}
	return task;
}

static void cmdq_core_reset_cmdq_engine(struct cmdq_context *cqctx)
{
	struct cmdq_engine *cqe;
	int index;

	/* reset engine status */
	cqe = cqctx->engine;
	for (index = 0; index < CMDQ_MAX_ENGINE_COUNT; index++)
		cqe[index].curr_owner = CMDQ_INVALID_THREAD;
}

static void cmdq_core_reset_cmdq_thread(struct cmdq_context *cqctx)
{
	struct cmdq_thread *cqtd;
	int index;

	/* reset thread status */
	cqtd = &cqctx->thread[0];
	for (index = 0; index < CMDQ_MAX_THREAD_COUNT; index++)
		cqtd[index].allow_dispatch = 1;
}

struct cmdq_context *cmdq_core_initialize(struct platform_device *pdev)
{
	int32_t index;
	struct cmdq_context *cqctx;

	cqctx = devm_kzalloc(&pdev->dev, sizeof(*cqctx), GFP_KERNEL);

	/* save pdev */
	cqctx->pdev = pdev;

	/* initial cmdq device related data */
	cmdq_dev_init(cqctx);

	/* initial mutex, spinlock, atomic */
	mutex_init(&cqctx->task_mutex);
	mutex_init(&cqctx->clock_mutex);
	spin_lock_init(&cqctx->thread_lock);
	atomic_set(&cqctx->thread_usage, 0);
	BUG_ON(0 != atomic_read(&cqctx->thread_usage));
	spin_lock_init(&cqctx->exec_lock);
	spin_lock_init(&cqctx->emergency_lock);

	/* initial wait queue for notification */
	for (index = 0; index < CMDQ_MAX_THREAD_COUNT; index++)
		init_waitqueue_head(&cqctx->wait_queue[index]);
	init_waitqueue_head(&cqctx->thread_dispatch_queue);

	/* some fields has non-zero initial value */
	cmdq_core_reset_cmdq_engine(cqctx);
	cmdq_core_reset_cmdq_thread(cqctx);

	/* create task pool */
	cqctx->task_cache =
		kmem_cache_create(CMDQ_DRIVER_DEVICE_NAME "_task",
				  sizeof(struct cmdq_task),
				  __alignof__(struct cmdq_task),
				  SLAB_POISON | SLAB_HWCACHE_ALIGN |
				  SLAB_RED_ZONE,
				  &cmdq_core_task_ctor);

	/* initialize task lists */
	INIT_LIST_HEAD(&cqctx->task_free_list);
	INIT_LIST_HEAD(&cqctx->task_active_list);
	INIT_LIST_HEAD(&cqctx->task_wait_list);
	INIT_WORK(&cqctx->task_consume_wait_queue_item,
		  cmdq_core_consume_waiting_list);

	/* initialize emergency buffer */
	cmdq_core_init_emergency_buffer(cqctx);

	cqctx->task_auto_release_wq =
		alloc_ordered_workqueue("%s", WQ_MEM_RECLAIM | WQ_HIGHPRI,
					"cmdq_auto_release");
	cqctx->task_consume_wq =
		alloc_ordered_workqueue("%s", WQ_MEM_RECLAIM | WQ_HIGHPRI,
					"cmdq_task");

	/* pre-allocate free tasks */
	for (index = 0; index < CMDQ_INIT_FREE_TASK_COUNT; index++) {
		struct cmdq_task *task;

		task = cmdq_core_task_create(cqctx);
		if (task) {
			mutex_lock(&cqctx->task_mutex);
			list_add_tail(&task->list_entry,
				      &cqctx->task_free_list);
			mutex_unlock(&cqctx->task_mutex);
		}
	}

	return cqctx;
}

static inline uint32_t
cmdq_core_get_task_timeout_cycle(struct cmdq_thread *cqtd)
{
	return 0;	/* Currectly, we disable hw timeout. */
}

static void cmdq_core_release_task_unlocked(struct cmdq_task *task)
{
	struct cmdq_context *cqctx = task->cqctx;

	task->task_state = TASK_STATE_IDLE;
	task->thread = CMDQ_INVALID_THREAD;

	cmdq_task_free_task_command_buffer(task);

	/* remove from active/waiting list */
	list_del_init(&task->list_entry);
	/* insert into free list. Currently we don't shrink free list. */
	list_add_tail(&task->list_entry, &cqctx->task_free_list);
}

static void cmdq_core_release_task_internal(struct cmdq_task *task)
{
	struct cmdq_context *cqctx = task->cqctx;

	mutex_lock(&cqctx->task_mutex);
	cmdq_core_release_task_unlocked(task);
	mutex_unlock(&cqctx->task_mutex);
}

static struct cmdq_task *cmdq_core_find_free_task(struct cmdq_context *cqctx)
{
	struct cmdq_task *task;

	mutex_lock(&cqctx->task_mutex);

	/*
	 * Pick from free list first;
	 * create one if there is no free entry.
	 */
	if (list_empty(&cqctx->task_free_list)) {
		task = cmdq_core_task_create(cqctx);
	} else {
		task = list_first_entry(&cqctx->task_free_list,
					struct cmdq_task, list_entry);
		/* remove from free list */
		list_del_init(&task->list_entry);
	}

	mutex_unlock(&cqctx->task_mutex);

	return task;
}

static void cmdq_core_reorder_task_array(struct cmdq_thread *cq_td,
					 int32_t prev_id)
{
	int loop, next_id, search_loop, search_id;
	int reorder_count = 0;

	next_id = prev_id + 1;
	for (loop = 1; loop < (CMDQ_MAX_TASK_IN_THREAD - 1);
	     loop++, next_id++) {
		if (next_id >= CMDQ_MAX_TASK_IN_THREAD)
			next_id = 0;

		if (NULL != cq_td->cur_task[next_id])
			break;

		search_id = next_id + 1;
		for (search_loop = (loop + 1);
		     search_loop < CMDQ_MAX_TASK_IN_THREAD;
		     search_loop++, search_id++) {
			if (search_id >= CMDQ_MAX_TASK_IN_THREAD)
				search_id = 0;

			if (NULL != cq_td->cur_task[search_id]) {
				cq_td->cur_task[next_id] =
					cq_td->cur_task[search_id];
				cq_td->cur_task[search_id] = NULL;
				if ((search_loop - loop) > reorder_count)
					reorder_count = search_loop - loop;

				break;
			}
		}

		if ((0x10000000 == cq_td->cur_task[next_id]->cmd_end[0]) &&
		    (0x00000008 == cq_td->cur_task[next_id]->cmd_end[-1])) {
			/* We reached the last task */
			break;
		}
	}

	cq_td->next_cookie -= reorder_count;
}

static int32_t cmdq_core_sync_command(struct cmdq_task *task,
				      struct cmdq_command *cmd_desc)
{
	int32_t status = 0;
	void *src, *dst;
	const uint32_t reserved_append_buf_size = 1 * CMDQ_INST_SIZE;
	struct cmdq_context *cqctx = task->cqctx;
	struct device *dev = &cqctx->pdev->dev;
	uint32_t size_u;
	int32_t size_i;

	size_u = task->command_size + reserved_append_buf_size;
	status = cmdq_core_task_realloc_buffer_size(task, size_u);
	if (status < 0) {
		dev_err(dev, "fail to realloc command buffer\n");
		dev_err(dev, "task=0x%p, request size=%d\n", task, size_u);
		return status;
	}

	/*
	 * cmd_end start from beginning.
	 * Note it is out-of-sync with task->command_size.
	 */
	task->cmd_end = task->va_base - 1;

	/* copy the commands to our DMA buffer */
	size_u = cmd_desc->block_size;
	src = CMDQ_U32_PTR(cmd_desc->va_base);
	dst = task->cmd_end + 1;
	memcpy(dst, src, size_u);

	/* re-adjust cmd_end according to command_size */
	size_i = task->command_size / sizeof(task->va_base[0]);
	task->cmd_end = task->va_base + size_i - 1;

	return status;
}

static struct cmdq_task *cmdq_core_acquire_task(struct cmdq_command *cmd_desc)
{
	struct cmdq_task *task;
	struct cmdq_context *cqctx = cmd_desc->cqctx;
	struct device *dev = &cqctx->pdev->dev;

	task = cmdq_core_find_free_task(cqctx);
	do {
		int32_t status;

		if (NULL == task) {
			dev_err(dev, "can't acquire task info\n");
			break;
		}

		/* initialize field values */
		task->scenario = cmd_desc->scenario;
		task->priority = cmd_desc->priority;
		task->engine_flag = cmd_desc->engine_flag;
		task->task_state = TASK_STATE_WAITING;
		task->reorder = 0;
		task->thread = CMDQ_INVALID_THREAD;
		task->irq_flag = 0x0;

		task->command_size = cmd_desc->block_size;

		/* store caller info for debug */
		if (current) {
			task->caller_pid = current->pid;
			memcpy(task->caller_name, current->comm,
			       sizeof(current->comm));
		}

		status = cmdq_core_sync_command(task, cmd_desc);
		if (0 > status) {
			dev_err(dev, "fail to sync command\n");
			cmdq_core_release_task_internal(task);
			task = NULL;
		}
	} while (0);

	/* insert into waiting list to process */
	mutex_lock(&cqctx->task_mutex);
	if (task) {
		struct list_head *in_item = &cqctx->task_wait_list;
		struct cmdq_task *cq_tsk = NULL;
		struct list_head *p = NULL;

		task->submit = sched_clock();

		/*
		 * add to waiting list, keep it sorted by priority
		 * so that we add high-priority tasks first.
		 */
		list_for_each(p, &cqctx->task_wait_list) {
			cq_tsk = list_entry(p, struct cmdq_task, list_entry);
			/*
			 * keep the list sorted.
			 * higher priority tasks are inserted
			 * in front of the queue
			 */
			if (cq_tsk->priority < task->priority)
				break;

			in_item = p;
		}

		list_add(&task->list_entry, in_item);
	}
	mutex_unlock(&cqctx->task_mutex);

	return task;
}

static void cmdq_core_enable_common_clock_locked(struct cmdq_context *cqctx,
						 const bool enable,
						 const uint64_t engine_flag,
						 enum cmdq_scenario scenario)
{
	/* CMDQ(GCE) clock */
	if (enable) {
		if (0 == atomic_read(&cqctx->thread_usage)) {
			/*
			 * CMDQ init flow:
			 * 1. clock-on
			 * 2. reset all events
			 */
			cmdq_core_enable_gce_clock_locked_impl(cqctx, enable);
			cmdq_core_reset_hw_events(cqctx);
		}
		atomic_inc(&cqctx->thread_usage);
	} else {
		atomic_dec(&cqctx->thread_usage);
		if (0 >= atomic_read(&cqctx->thread_usage))
			cmdq_core_enable_gce_clock_locked_impl(cqctx, enable);
	}
}

static void cmdq_core_enable_clock(struct cmdq_context *cqctx,
				   uint64_t engine_flag,
				   int32_t thread,
				   enum cmdq_scenario scenario)
{
	cmdq_core_enable_common_clock_locked(cqctx, true,
					     engine_flag, scenario);
}

static int32_t
cmdq_core_find_a_free_hw_thread(struct cmdq_context *cqctx,
				uint64_t engine_flag,
				enum cmdq_hw_thread_priority thread_prio,
				enum cmdq_scenario scenario,
				bool force_log)
{
	struct cmdq_thread *cqtd;
	int32_t tid;
	uint32_t next_cookie;

	cqtd = cqctx->thread;

	do {
		tid = cmdq_core_get_thread_index_from_scenario(scenario);

		 /* try to find a free thread */
		if (CMDQ_INVALID_THREAD == tid) {
			/*
			 * thread 0 ~ CMDQ_MAX_HIGH_PRIORITY_THREAD_COUNT
			 * are preserved for DISPSYS for high-prio threads
			 */
			const bool is_disp =
				CMDQ_THR_PRIO_DISPLAY_CONFIG <= thread_prio;
			int start = is_disp ? 0 :
				    CMDQ_MAX_HIGH_PRIORITY_THREAD_COUNT;
			int end = is_disp ?  CMDQ_MAX_HIGH_PRIORITY_THREAD_COUNT
				  : CMDQ_MAX_THREAD_COUNT;
			int idx;

			for (idx = start; idx < end; ++idx) {
				unsigned long flags;

				spin_lock_irqsave(&cqctx->exec_lock, flags);

				if ((0 == cqtd[idx].task_count) &&
				    (1 == cqtd[idx].allow_dispatch)) {
					tid = idx;
					cqtd[idx].allow_dispatch = 0;
					spin_unlock_irqrestore
						(&cqctx->exec_lock, flags);
					break;
				}

				spin_unlock_irqrestore(&cqctx->exec_lock,
						       flags);
			}
		}

		/* no thread available now, wait for it */
		if (CMDQ_INVALID_THREAD == tid)
			break;

		/*
		 * make sure the found thread has enough space for the task;
		 * cmdq_thread->cur_task has size limitation.
		 */
		if (CMDQ_MAX_TASK_IN_THREAD <= cqtd[tid].task_count)
			tid = CMDQ_INVALID_THREAD;

		next_cookie = cqtd[tid].next_cookie % CMDQ_MAX_TASK_IN_THREAD;
		if (cqtd[tid].cur_task[next_cookie] != NULL)
			tid = CMDQ_INVALID_THREAD;

	} while (0);

	return tid;
}

static int32_t cmdq_core_acquire_thread(struct cmdq_context *cqctx,
					uint64_t engine_flag,
					enum cmdq_hw_thread_priority prio,
					enum cmdq_scenario scenario,
					bool force_log)
{
	unsigned long flags;
	int32_t tid;

	do {
		mutex_lock(&cqctx->clock_mutex);
		spin_lock_irqsave(&cqctx->thread_lock, flags);

		tid = cmdq_core_find_a_free_hw_thread(cqctx,
						      engine_flag,
						      prio,
						      scenario,
						      force_log);

		spin_unlock_irqrestore(&cqctx->thread_lock, flags);

		if (CMDQ_INVALID_THREAD != tid)
			cmdq_core_enable_clock(cqctx,
					       engine_flag,
					       tid,
					       scenario);

		mutex_unlock(&cqctx->clock_mutex);
	} while (0);

	return tid;
}

static void cmdq_core_disable_clock(struct cmdq_context *cqctx,
				    uint64_t engine_flag,
				    enum cmdq_scenario scenario)
{
	cmdq_core_enable_common_clock_locked(cqctx, false,
					     engine_flag, scenario);
}

void cmdq_core_add_consume_task(struct cmdq_context *cqctx)
{
	if (!work_pending(&cqctx->task_consume_wait_queue_item))
		queue_work(cqctx->task_consume_wq,
			   &cqctx->task_consume_wait_queue_item);
}

static void cmdq_core_release_thread(struct cmdq_task *task)
{
	unsigned long flags;
	const int32_t thread = task->thread;
	const uint64_t engine_flag = task->engine_flag;
	struct cmdq_context *cqctx = task->cqctx;

	if (thread == CMDQ_INVALID_THREAD)
		return;

	mutex_lock(&cqctx->clock_mutex);

	spin_lock_irqsave(&cqctx->thread_lock, flags);
	task->thread = CMDQ_INVALID_THREAD;
	spin_unlock_irqrestore(&cqctx->thread_lock, flags);

	cmdq_core_disable_clock(cqctx, engine_flag, task->scenario);

	mutex_unlock(&cqctx->clock_mutex);
}

static int32_t cmdq_core_suspend_hw_thread(struct cmdq_context *cqctx,
					   int32_t thread)
{
	int32_t loop;
	uint32_t enabled;
	void __iomem *gce_base_va = cqctx->cqdev.base_va;
	struct device *dev = &cqctx->pdev->dev;

	if (CMDQ_INVALID_THREAD == thread) {
		dev_err(dev, "suspend invalid thread\n");
		return -EFAULT;
	}

	/* write suspend bit */
	cmdq_reg_writel_calc_offset(0x01,
				    gce_base_va,
				    CMDQ_THR_SUSPEND_TASK_OFFSET,
				    CMDQ_THR_SHIFT,
				    thread);

	/* If already disabled, treat as suspend successful. */
	enabled = cmdq_reg_read1_calc_offset(gce_base_va,
					     CMDQ_THR_ENABLE_TASK_OFFSET,
					     CMDQ_THR_SHIFT,
					     thread);
	if (0 == (0x01 & enabled))
		return 0;

	loop = 0;
	while (1) {
		uint32_t t_status;

		t_status = cmdq_reg_read1_calc_offset
				(gce_base_va, CMDQ_THR_CURR_STATUS_OFFSET,
				 CMDQ_THR_SHIFT, thread);
		t_status &= 0x2;
		if (0x0 != t_status)
			break;

		if (loop > CMDQ_MAX_LOOP_COUNT) {
			dev_err(dev, "Suspend HW thread %d failed\n", thread);
			return -EFAULT;
		}
		loop++;
	}

	return 0;
}

static void cmdq_core_resume_hw_thread(void __iomem *gce_base_va,
				       int32_t thread)
{
	smp_mb();	/* keep order */
	cmdq_reg_writel_calc_offset(0x00,
				    gce_base_va,
				    CMDQ_THR_SUSPEND_TASK_OFFSET,
				    CMDQ_THR_SHIFT,
				    thread);
}

static int32_t cmdq_core_reset_hw_thread(struct cmdq_context *cqctx,
					 int32_t thread)
{
	int32_t loop = 0;
	void __iomem *gce_base_va = cqctx->cqdev.base_va;
	struct device *dev = &cqctx->pdev->dev;

	cmdq_reg_writel_calc_offset(0x01,
				    gce_base_va,
				    CMDQ_THR_WARM_RESET_OFFSET,
				    CMDQ_THR_SHIFT,
				    thread);
	while (1) {
		uint32_t wr;

		wr = cmdq_reg_read1_calc_offset(gce_base_va,
						CMDQ_THR_WARM_RESET_OFFSET,
						CMDQ_THR_SHIFT,
						thread);
		if (0x1 != wr)
			break;

		if (loop > CMDQ_MAX_LOOP_COUNT) {
			dev_err(dev, "Reset HW thread %d failed\n", thread);
			return -EFAULT;
		}
		loop++;
	}

	cmdq_reg_writel_offset(0x3200,
			       gce_base_va,
			       CMDQ_THR_SLOT_CYCLES_OFFSET);
	return 0;
}

static int32_t cmdq_core_disable_hw_thread(struct cmdq_context *cqctx,
					   int32_t thread)
{
	void __iomem *gce_base_va = cqctx->cqdev.base_va;

	cmdq_core_reset_hw_thread(cqctx, thread);
	cmdq_reg_writel_calc_offset(0x00,
				    gce_base_va,
				    CMDQ_THR_ENABLE_TASK_OFFSET,
				    CMDQ_THR_SHIFT,
				    thread);
	return 0;
}

static uint32_t *cmdq_core_get_pc(const struct cmdq_task *task,
				  uint32_t thread, uint32_t insts[4])
{
	unsigned long pc_pa;
	uint8_t *pc_va;
	struct cmdq_context *cqctx;
	void __iomem *gce_base_va;

	insts[0] = 0;
	insts[1] = 0;
	insts[2] = 0;
	insts[3] = 0;

	if ((NULL == task) ||
	    (NULL == task->va_base) ||
	    (CMDQ_INVALID_THREAD == thread)) {
		pr_err("cmdq get pc failed since invalid param, task 0x%p, task->va_base:0x%p, thread:%d\n",
		       task, task->va_base, thread);
		return NULL;
	}

	cqctx = task->cqctx;
	gce_base_va = cqctx->cqdev.base_va;

	pc_pa = cmdq_reg_read1_calc_offset(gce_base_va,
					   CMDQ_THR_CURR_ADDR_OFFSET,
					   CMDQ_THR_SHIFT,
					   thread) | 0L;
	pc_va = (uint8_t *)task->va_base + (pc_pa - task->mva_base);

	if (((uint8_t *)task->va_base <= pc_va) &&
	    (pc_va <= (uint8_t *)task->cmd_end)) {
		if (pc_va != (uint8_t *)task->cmd_end) {
			/*
			 * If PC points to start of CMD,
			 * - 8 causes access violation
			 */
			/* insts[0] = cmdq_reg_readl_offset(pc_va, -8); */
			/* insts[1] = cmdq_reg_readl_offset(pc_va, -4); */
			insts[2] = cmdq_reg_readl_offset(pc_va, 0);
			insts[3] = cmdq_reg_readl_offset(pc_va, 4);
		} else {
			/* insts[0] = cmdq_reg_readl_offset(pc_va, -16); */
			/* insts[1] = cmdq_reg_readl_offset(pc_va, -12); */
			insts[2] = cmdq_reg_readl_offset(pc_va, -8);
			insts[3] = cmdq_reg_readl_offset(pc_va, -4);
		}
	} else {
		/* invalid PC address */
		return NULL;
	}

	return (uint32_t *)pc_va;
}

static uint32_t cmdq_core_subsys_to_reg_addr(uint32_t arg_a)
{
	const uint32_t bit = cmdq_core_get_subsys_lsb_in_arg_a();
	const int32_t id = (arg_a & CMDQ_ARG_A_SUBSYS_MASK) >> bit;
	const uint32_t offset = (arg_a & 0xffff);
	uint32_t ba = cmdq_subsys_id_to_base_addr(id);

	return (ba << bit) | offset;
}

static const char *cmdq_core_parse_op(uint32_t op_code)
{
	switch (op_code) {
	case CMDQ_CODE_WRITE:
		return "WRIT";
	case CMDQ_CODE_WFE:
		return "SYNC";
	case CMDQ_CODE_MOVE:
		return "MASK";
	case CMDQ_CODE_JUMP:
		return "JUMP";
	case CMDQ_CODE_EOC:
		return "MARK";
	}
	return NULL;
}

static bool cmdq_core_verfiy_command_desc_end(struct cmdq_command *cmd_desc)
{
	uint32_t *cmd_end;
	bool valid = true;
	struct device *dev = &cmd_desc->cqctx->pdev->dev;

	/* make sure we have sufficient command to parse */
	if (!CMDQ_U32_PTR(cmd_desc->va_base) ||
	    cmd_desc->block_size < (2 * CMDQ_INST_SIZE))
		return false;

	cmd_end = CMDQ_U32_PTR(cmd_desc->va_base) +
		  (cmd_desc->block_size / sizeof(uint32_t)) - 1;

	/* make sure the command is ended by EOC + JUMP */
	if ((cmd_end[-3] & 0x1) != 1) {
		dev_err(dev,
			"[CMD] command desc 0x%p does not throw IRQ (%08x:%08x), pEnd:0x%p(0x%p, %d)\n",
			cmd_desc, cmd_end[-3], cmd_end[-2], cmd_end,
			CMDQ_U32_PTR(cmd_desc->va_base), cmd_desc->block_size);
		valid = false;
	}
	if (((cmd_end[-2] & 0xff000000) >> 24) != CMDQ_CODE_EOC ||
	    ((cmd_end[0] & 0xff000000) >> 24) != CMDQ_CODE_JUMP) {
		dev_err(dev, "[CMD] command desc 0x%p does not end in EOC+JUMP",
			cmd_desc);
		dev_err(dev, " (%08x:%08x, %08x:%08x), pEnd:0x%p(0x%p, %d)\n",
			cmd_end[-3], cmd_end[-2], cmd_end[-1], cmd_end[0],
			cmd_end, CMDQ_U32_PTR(cmd_desc->va_base),
			cmd_desc->block_size);
		valid = false;
	}

	if (!valid)
		dev_err(dev, "INVALID command desc 0x%p\n", cmd_desc);

	return valid;
}

static bool cmdq_core_verfiy_command_end(const struct cmdq_task *task)
{
	bool valid = true;
	struct device *dev = &task->cqctx->pdev->dev;

	/* make sure we have sufficient command to parse */
	if (!task->va_base || task->command_size < (2 * CMDQ_INST_SIZE))
		return false;

	/* make sure the command is ended by EOC + JUMP */
	if ((task->cmd_end[-3] & 0x1) != 1) {
		dev_err(dev,
			"[CMD] task 0x%p does not throw IRQ (%08x:%08x)\n",
			task, task->cmd_end[-3], task->cmd_end[-2]);
		valid = false;
	}
	if (((task->cmd_end[-2] & 0xFF000000) >> 24) != CMDQ_CODE_EOC ||
	    ((task->cmd_end[0] & 0xFF000000) >> 24) != CMDQ_CODE_JUMP) {
		dev_err(dev,
			"[CMD] task 0x%p does not end in EOC+JUMP (%08x:%08x, %08x:%08x)\n",
			task, task->cmd_end[-3], task->cmd_end[-2],
			task->cmd_end[-1], task->cmd_end[0]);
		valid = false;
	}

	if (!valid)
		dev_err(dev, "INVALID task 0x%p\n", task);

	return valid;
}

static void cmdq_core_parse_error(struct cmdq_task *task, uint32_t thread,
				  const char **module_name, int32_t *flag,
				  uint32_t *inst_a, uint32_t *inst_b)
{
	uint32_t insts[4] = { 0 };
	const char *module;
	int32_t irq_flag = task->irq_flag;

	do {
		/*
		 * other cases, use instruction to judge
		 * because scenario / HW flag are not sufficient
		 */
		if (cmdq_core_get_pc(task, thread, insts)) {
			uint32_t op, arg_a, arg_b;
			uint32_t addr;

			op = (insts[3] & 0xff000000) >> 24;
			arg_a = insts[3] & (~0xff000000);
			arg_b = insts[2];

			switch (op) {
			case CMDQ_CODE_WRITE:
				addr = cmdq_core_subsys_to_reg_addr(arg_a);
				module = cmdq_core_parse_module_from_reg_addr(addr);
				break;
			case CMDQ_CODE_WFE:
				/* arg_a is the event id */
				module = cmdq_core_module_from_event_id
						((enum cmdq_event)arg_a,
						 arg_a, arg_b);
				break;
			case CMDQ_CODE_MOVE:
			case CMDQ_CODE_JUMP:
			case CMDQ_CODE_EOC:
			default:
				module = "CMDQ";
				break;
			}
			break;
		}

		module = "CMDQ";
		break;
	} while (0);

	/* fill output parameter */
	*module_name = module;
	*flag = irq_flag;
	*inst_a = insts[3];
	*inst_b = insts[2];
}

static int32_t
cmdq_core_insert_task_from_thread_array_by_cookie(struct cmdq_task *task,
						  struct cmdq_thread *cqtd,
						  const int32_t cookie,
						  const bool reset_hw_thread)
{
	if (NULL == task || NULL == cqtd) {
		pr_err("invalid param, task[0x%p], thread[0x%p], cookie[%d], reset[%d]\n",
		       task, cqtd, cookie, reset_hw_thread);
		return -EFAULT;
	}

	if (reset_hw_thread) {
		cqtd->wait_cookie = cookie;
		cqtd->next_cookie = cookie + 1;
		if (cqtd->next_cookie > CMDQ_MAX_COOKIE_VALUE)
			cqtd->next_cookie = 0;

		/*
		 * task_count must start from 0.
		 * if we are the first task, set to 1.
		 */
		cqtd->task_count = 1;
	} else {
		cqtd->next_cookie += 1;
		if (cqtd->next_cookie > CMDQ_MAX_COOKIE_VALUE)
			cqtd->next_cookie = 0;

		cqtd->task_count++;
	}

	/* genernal part */
	cqtd->cur_task[cookie % CMDQ_MAX_TASK_IN_THREAD] = task;
	cqtd->allow_dispatch = 1;

	return 0;
}

static int32_t
cmdq_core_remove_task_from_thread_array_by_cookie
	(struct cmdq_thread *cqtd, int32_t index,
	 enum cmdq_task_state new_state)
{
	struct cmdq_task *task;
	int32_t tid;
	struct device *dev;

	if ((NULL == cqtd) || (CMDQ_MAX_TASK_IN_THREAD <= index) ||
	    (0 > index)) {
		pr_err("remove task from thread array, invalid param. THR[0x%p], task_slot[%d], new_state[%d]\n",
		       cqtd, index, new_state);
		return -EINVAL;
	}

	task = cqtd->cur_task[index];
	if (NULL == task) {
		pr_err("remove fail, task_slot[%d] on thread[0x%p] is NULL\n",
		       index, cqtd);
		return -EINVAL;
	}
	dev = &task->cqctx->pdev->dev;

	/*
	 * note timing to switch a task to done_status(_ERROR, _KILLED, _DONE)
	 * is aligned with thread's taskcount change
	 * check task status to prevent double clean-up thread's taskcount
	 */
	if (TASK_STATE_BUSY != task->task_state) {
		dev_err(dev,
			"remove task, task_status err[%d]. THR[0x%p], task_slot[%d], target task state[%d]\n",
			task->task_state, cqtd, index, new_state);
		return -EINVAL;
	}

	tid = task->thread;
	task->task_state = new_state;
	task = NULL;
	cqtd->cur_task[index] = NULL;
	cqtd->task_count--;

	if (0 > (int32_t)cqtd->task_count) {
		dev_err(dev,
			"task count < 0 after cmdq_core_remove_task_from_thread_array_by_cookie\n");
		dev_err(dev, "thread[%d], index=%d\n", tid, index);
		/* for error handle */
		cqtd->task_count = 0;
	}

	return 0;
}

static int32_t cmdq_core_force_remove_task_from_thread(struct cmdq_task *task,
						       uint32_t tid)
{
	int32_t status;
	int32_t cookie;
	struct cmdq_task *exec_tsk;
	struct cmdq_context *cqctx = task->cqctx;
	struct cmdq_thread *cqtd = &cqctx->thread[tid];
	void __iomem *gce_base_va = cqctx->cqdev.base_va;

	status = cmdq_core_suspend_hw_thread(cqctx, tid);

	cmdq_reg_writel_calc_offset(cmdq_core_get_task_timeout_cycle(cqtd),
				    gce_base_va,
				    CMDQ_THR_INST_CYCLES_OFFSET,
				    CMDQ_THR_SHIFT,
				    tid);

	/* The cookie of the task currently being processed */
	cookie = cmdq_get_cookie_cnt(gce_base_va, tid) + 1;

	exec_tsk = cqtd->cur_task[cookie % CMDQ_MAX_TASK_IN_THREAD];
	if (NULL != exec_tsk && (exec_tsk == task)) {
		dma_addr_t eoc_pa = task->mva_base + task->command_size - 16;

		/* The task is executed now, set the PC to EOC for bypass */
		cmdq_reg_writel_calc_offset(eoc_pa,
					    gce_base_va,
					    CMDQ_THR_CURR_ADDR_OFFSET,
					    CMDQ_THR_SHIFT,
					    tid);

		cqtd->cur_task[cookie % CMDQ_MAX_TASK_IN_THREAD] = NULL;
		task->task_state = TASK_STATE_KILLED;
	} else {
		int index;
		int loop;

		loop = cqtd->task_count;
		for (index = (cookie % CMDQ_MAX_TASK_IN_THREAD); loop > 0;
		     loop--, index++) {
			if (index >= CMDQ_MAX_TASK_IN_THREAD)
				index = 0;

			exec_tsk = cqtd->cur_task[index];
			if (NULL == exec_tsk)
				continue;

			if ((0x10000000 == exec_tsk->cmd_end[0]) &&
			    (0x00000008 == exec_tsk->cmd_end[-1])) {
				/* reached the last task */
				break;
			} else if (exec_tsk->cmd_end[-1] == task->mva_base) {
				/* fake EOC command */
				exec_tsk->cmd_end[-1] = 0x00000001;
				exec_tsk->cmd_end[0] = 0x40000000;

				/* bypass the task */
				exec_tsk->cmd_end[1] = task->cmd_end[-1];
				exec_tsk->cmd_end[2] = task->cmd_end[0];

				index += 1;
				if (index >= CMDQ_MAX_TASK_IN_THREAD)
					index = 0;

				cqtd->cur_task[index] = NULL;
				task->task_state = TASK_STATE_KILLED;
				status = 0;
				break;
			}
		}
	}

	return status;
}

static struct cmdq_task *
cmdq_core_search_task_by_pc(uint32_t thread_pc,
			    const struct cmdq_thread *cqtd)
{
	struct cmdq_task *task;
	int i;

	for (i = 0; i < CMDQ_MAX_TASK_IN_THREAD; ++i) {
		task = cqtd->cur_task[i];
		if (task &&
		    thread_pc >= task->mva_base &&
		    thread_pc <= (task->mva_base + task->command_size)) {
			break;
		}
	}

	return task;
}

/*
 * Implementation of wait task done
 * Return:
 *     wait time of wait_event_timeout() kernel API
 *     . =0, for timeout elapsed,
 *     . >0, remain jiffies if condition passed
 *
 * Note process will go to sleep with state TASK_UNINTERRUPTIBLE until
 * the condition[task done] passed or timeout happened.
 */
static int32_t
cmdq_core_wait_task_done_with_timeout_impl(struct cmdq_task *task,
					   int32_t tid)
{
	int32_t wait_q;
	int32_t retry;
	const unsigned long out = msecs_to_jiffies(CMDQ_PREALARM_TIMEOUT_MS);
	struct cmdq_context *cqctx = task->cqctx;
	struct device *dev = &cqctx->pdev->dev;

	/*
	 * timeout wait & make sure this task is finished.
	 * task->task_state flag is updated in IRQ handlers
	 * (cmdq_core_handle_done)
	 */
	retry = 0;
	wait_q = wait_event_timeout(cqctx->wait_queue[tid],
				    (TASK_STATE_BUSY != task->task_state &&
				     TASK_STATE_WAITING != task->task_state),
				    out);

	/* if SW-timeout, pre-alarm hang instructions */
	while (0 == wait_q && retry < CMDQ_PREALARM_RETRY_COUNT) {
		dev_warn(dev, "timeout retry(%d), task[0x%p]\n", retry, task);
		++retry;
		/* wait again */
		wait_q = wait_event_timeout
				(cqctx->wait_queue[tid],
				 (TASK_STATE_BUSY != task->task_state &&
				  TASK_STATE_WAITING != task->task_state),
				 out);
	}

	return wait_q;
}

static int32_t cmdq_core_handle_wait_task_result_impl(struct cmdq_task *task,
						      int32_t tid,
						      const int32_t wait_q)
{
	int32_t status = 0;
	int32_t index;
	unsigned long flags;
	bool is_err = false;
	bool throw_err = false;
	const char *module = NULL;
	uint32_t inst_a = 0, inst_b = 0;
	uint32_t irq_flag;
	struct cmdq_context *cqctx = task->cqctx;
	void __iomem *gce_base_va = cqctx->cqdev.base_va;
	struct device *dev = &cqctx->pdev->dev;
	struct cmdq_thread *cqtd = &cqctx->thread[tid];

	/*
	 * Note that although we disable IRQ, HW continues to execute
	 * so it's possible to have pending IRQ
	 */
	spin_lock_irqsave(&cqctx->exec_lock, flags);

	do {
		struct cmdq_task *next_tsk;
		struct cmdq_task *prev_tsk;
		int32_t cookie;
		unsigned long thread_pc;

		if (TASK_STATE_DONE == task->task_state)
			break;

		dev_err(dev,
			"task(0x%p) state is not TASK_STATE_DONE, but %d.\n",
			task, task->task_state);

		/*
		 * Oops, tha tasks is not done.
		 * We have several possible error scenario:
		 * 1. task still running (hang / timeout)
		 * 2. IRQ pending (done or error/timeout IRQ)
		 * 3. task's SW thread has been signaled (e.g. SIGKILL)
		 */

		/*
		 * suspend HW thread first,
		 * so that we work in a consistent state
		 */
		status = cmdq_core_suspend_hw_thread(cqctx, tid);
		if (0 > status)
			throw_err = true;

		/* The cookie of the task currently being processed */
		cookie = cmdq_get_cookie_cnt(gce_base_va, tid) + 1;
		thread_pc = cmdq_reg_read1_calc_offset
				(gce_base_va, CMDQ_THR_CURR_ADDR_OFFSET,
				 CMDQ_THR_SHIFT, tid) | 0L;

		/* process any pending IRQ */
		irq_flag = cmdq_reg_read1_calc_offset
				(gce_base_va, CMDQ_THR_IRQ_STATUS_OFFSET,
				 CMDQ_THR_SHIFT, tid);
		if (irq_flag & 0x12)
			cmdq_core_handle_error(cqctx,
					       tid,
					       irq_flag);
		else if (irq_flag & 0x01)
			cmdq_core_handle_done(cqctx,
					      tid,
					      irq_flag);

		cmdq_reg_writel_calc_offset(~irq_flag,
					    gce_base_va,
					    CMDQ_THR_IRQ_STATUS_OFFSET,
					    CMDQ_THR_SHIFT,
					    tid);

		/* check if this task has finished after handling pending IRQ */
		if (TASK_STATE_DONE == task->task_state)
			break;

		/* Then decide we are SW timeout or SIGNALed (not an error) */
		if (0 == wait_q) {
			/* SW timeout and no IRQ received */
			is_err = true;
			dev_err(dev, "SW timeout of task 0x%p on tid %d\n",
				task, tid);
			throw_err = true;
			cmdq_core_parse_error(task, tid, &module, &irq_flag,
					      &inst_a, &inst_b);
			status = -ETIMEDOUT;
		} else if (0 > wait_q) {
			/*
			 * Task is killed.
			 * Not an error, but still need to remove.
			 */
			is_err = false;

			if (-ERESTARTSYS == wait_q)
				dev_err(dev,
					"Task 0x%p KILLED by wait_q = -ERESTARTSYS\n",
					task);
			else if (-EINTR == wait_q)
				dev_err(dev,
					"Task 0x%p KILLED by wait_q = -EINTR\n",
					task);
			else
				dev_err(dev,
					"Task 0x%p KILLED by wait_q = %d\n",
					task, wait_q);

			status = wait_q;
		}

		if (TASK_STATE_ERROR == task->task_state) {
			/* do nothing */
		} else if (TASK_STATE_BUSY == task->task_state) {
			/*
			 * if task_state is BUSY,
			 * this means we did not reach EOC,
			 * did not have error IRQ.
			 * - remove the task from thread.cur_task[]
			 * - and decrease thread.task_count
			 * NOTE: after this,
			 * the cur_task will not contain link to task anymore.
			 * and task should become TASK_STATE_ERROR
			 */

			/* we find our place in cqtd->cur_task[]. */
			for (index = 0; index < CMDQ_MAX_TASK_IN_THREAD;
			     ++index) {
				if (cqtd->cur_task[index] == task) {
					/* update task_count and cur_task[] */
					cmdq_core_remove_task_from_thread_array_by_cookie
						(cqtd, index, is_err ?
						 TASK_STATE_ERROR :
						 TASK_STATE_KILLED);
					break;
				}
			}
		}

		next_tsk = NULL;

		/* find task's jump destination or no next task*/
		if (0x10000001 == task->cmd_end[0])
			next_tsk = cmdq_core_search_task_by_pc
					(task->cmd_end[-1], cqtd);

		/*
		 * Then, we try remove task from the chain of cqtd->cur_task.
		 * . if HW PC falls in task range
		 * . HW EXEC_CNT += 1
		 * . thread.wait_cookie += 1
		 * . set HW PC to next task head
		 * . if not, find previous task
		 *                (whose jump address is task->mva_base)
		 * . check if HW PC points is not at the EOC/JUMP end
		 * . change jump to fake EOC(no IRQ)
		 * . insert jump to next task head and increase cmd buffer size
		 * . if there is no next task, set HW End Address
		 */
		if (task->cmd_end && thread_pc >= task->mva_base &&
		    thread_pc <= (task->mva_base + task->command_size)) {
			if (next_tsk) {
				/* cookie already +1 */
				cmdq_reg_writel_calc_offset
					(cookie, gce_base_va,
					 CMDQ_THR_EXEC_CNT_OFFSET,
					 CMDQ_THR_SHIFT, tid);
				cqtd->wait_cookie = cookie + 1;
				cmdq_reg_writel_calc_offset
					(next_tsk->mva_base,
					 gce_base_va,
					 CMDQ_THR_CURR_ADDR_OFFSET,
					 CMDQ_THR_SHIFT, tid);
			}
		} else {
			prev_tsk = NULL;
			for (index = 0; index < CMDQ_MAX_TASK_IN_THREAD;
			     ++index) {
				prev_tsk = cqtd->cur_task[index];

				/* find which task JUMP into task */
				if (prev_tsk && prev_tsk->cmd_end &&
				    /* task command */
				    prev_tsk->cmd_end[-1] == task->mva_base &&
				    /* JUMP */
				    prev_tsk->cmd_end[0] == 0x10000001) {
					/* Copy Jump instruction */
					prev_tsk->cmd_end[-1] =
						task->cmd_end[-1];
					prev_tsk->cmd_end[0] =
						task->cmd_end[0];

					if (next_tsk)
						cmdq_core_reorder_task_array
							(cqtd, index);

					/*
					 * Give up fetched command,
					 * invoke CMDQ HW to re-fetch command.
					 */
					cmdq_core_invalidate_hw_fetched_buffer
						(gce_base_va, tid);

					break;
				}
			}
		}
	} while (0);

	if (cqtd->task_count <= 0)
		cmdq_core_disable_hw_thread(cqctx, tid);
	else
		cmdq_core_resume_hw_thread(gce_base_va, tid);

	spin_unlock_irqrestore(&cqctx->exec_lock, flags);

	if (throw_err) {
		const uint32_t op = (inst_a & 0xff000000) >> 24;

		switch (op) {
		case CMDQ_CODE_WFE:
			dev_err(dev,
				"%s in CMDQ IRQ:0x%02x, INST:(0x%08x, 0x%08x), OP:WAIT EVENT:%s\n",
				module, irq_flag, inst_a, inst_b,
				cmdq_core_get_event_name
					(inst_a & (~0xff000000)));
			break;
		default:
			dev_err(dev,
				"%s in CMDQ IRQ:0x%02x, INST:(0x%08x, 0x%08x), OP:%s\n",
				module, irq_flag, inst_a, inst_b,
				cmdq_core_parse_op(op));
			break;
		}
	}

	return status;
}

/*
 * Re-fetch thread's command buffer
 * Usage:
 *     If SW motifies command buffer content after SW configed command to GCE,
 *     SW should notify GCE to re-fetch command in order to
 *     ensure inconsistent command buffer content between DRAM and GCE's SRAM.
 */
static void cmdq_core_invalidate_hw_fetched_buffer(void __iomem *gce_base_va,
						   int32_t tid)
{
	/*
	 * Setting HW thread PC will invoke that
	 * GCE (CMDQ HW) gives up fetched command buffer,
	 * and fetch command from DRAM to GCE's SRAM again.
	 */
	const uint32_t pc = cmdq_reg_read1_calc_offset
				(gce_base_va, CMDQ_THR_CURR_ADDR_OFFSET,
				 CMDQ_THR_SHIFT, tid);

	cmdq_reg_writel_calc_offset(pc, gce_base_va,
				    CMDQ_THR_CURR_ADDR_OFFSET,
				    CMDQ_THR_SHIFT, tid);
}

static int32_t cmdq_core_wait_task_done(struct cmdq_task *task,
					long timeout_jiffies)
{
	int32_t wait_q;
	int32_t status;
	uint32_t tid;
	const unsigned long timeout =
		msecs_to_jiffies(CMDQ_ACQUIRE_THREAD_TIMEOUT_MS);
	struct cmdq_context *cqctx = task->cqctx;
	struct device *dev = &cqctx->pdev->dev;

	status = 0;
	tid = task->thread;
	if (CMDQ_INVALID_THREAD == tid) {
		/*
		 * wait for acquire thread
		 * (this is done by cmdq_core_consume_waiting_list);
		 */
		wait_q = wait_event_timeout
				(cqctx->thread_dispatch_queue,
				 (CMDQ_INVALID_THREAD != task->thread),
				 timeout);

		if (0 == wait_q || CMDQ_INVALID_THREAD == task->thread) {
			mutex_lock(&cqctx->task_mutex);

			/*
			 * it's possible that the task was just consumed now.
			 * so check again.
			 */
			if (CMDQ_INVALID_THREAD == task->thread) {
				/*
				 * Task may have released,
				 * or starved to death.
				 */
				dev_err(dev,
					"task(0x%p) timeout with invalid thread\n",
					task);

				/*
				 * remove from waiting list,
				 * so that it won't be consumed in the future
				 */
				list_del_init(&task->list_entry);

				mutex_unlock(&cqctx->task_mutex);
				return -EINVAL;
			}

			/* valid thread, so we keep going */
			mutex_unlock(&cqctx->task_mutex);
		}
	}

	tid = task->thread;
	if ((0 > tid) || (CMDQ_MAX_THREAD_COUNT <= tid)) {
		dev_err(dev, "invalid thread %d in %s\n", tid, __func__);
		return -EINVAL;
	}

	/* start to wait */
	wait_q = cmdq_core_wait_task_done_with_timeout_impl(task, tid);
	if (wait_q == 0)
		dev_err(dev, "timeout!\n");
	/* wake up and continue */
	status = cmdq_core_handle_wait_task_result_impl(task, tid, wait_q);
	return status;
}

static int32_t cmdq_core_exec_find_task_slot(struct cmdq_task *last,
					     struct cmdq_task *task,
					     int32_t tid, int32_t loop)
{
	int32_t status = 0;
	struct cmdq_thread *cqtd;
	struct cmdq_task *prev_tsk;
	int32_t index;
	int32_t prev;
	int32_t cookie;
	struct cmdq_context *cqctx = task->cqctx;
	void __iomem *gce_base_va = cqctx->cqdev.base_va;
	struct device *dev = &cqctx->pdev->dev;

	cqtd = &cqctx->thread[tid];
	cookie = cqtd->next_cookie;

	/*
	 * Traverse forward to adjust tasks' order
	 * according to their priorities.
	 */
	for (prev = (cookie % CMDQ_MAX_TASK_IN_THREAD); loop > 0; loop--) {
		index = prev;
		if (index < 0)
			index = CMDQ_MAX_TASK_IN_THREAD - 1;

		prev = index - 1;
		if (prev < 0)
			prev = CMDQ_MAX_TASK_IN_THREAD - 1;

		prev_tsk = cqtd->cur_task[prev];

		/* maybe the job is killed, search a new one */
		while ((NULL == prev_tsk) && (loop > 1)) {
			dev_err(dev,
				"prev_tsk is NULL, prev:%d, loop:%d, index:%d\n",
				prev, loop, index);

			prev = prev - 1;
			if (prev < 0)
				prev = CMDQ_MAX_TASK_IN_THREAD - 1;

			prev_tsk = cqtd->cur_task[prev];
			loop--;
		}

		if (NULL == prev_tsk) {
			dev_err(dev,
				"invalid task state for reorder %d %d\n",
				index, loop);
			status = -EFAULT;
			break;
		}

		/* insert this task */
		if (loop <= 1) {
			cqtd->cur_task[index] = task;
			/* Jump: Absolute */
			prev_tsk->cmd_end[0] = 0x10000001;
			/* Jump to here */
			prev_tsk->cmd_end[-1] = task->mva_base;

			/* re-fetch command buffer again. */
			cmdq_core_invalidate_hw_fetched_buffer
				(gce_base_va, tid);

			break;
		}

		if (prev_tsk->priority < task->priority) {
			/* new task has higher priority */

			cqtd->cur_task[index] = prev_tsk;
			prev_tsk->cmd_end[0] = task->cmd_end[0];
			prev_tsk->cmd_end[-1] = task->cmd_end[-1];

			/* Boot priority for the task */
			prev_tsk->priority += CMDQ_MIN_AGE_VALUE;
			prev_tsk->reorder++;

			cqtd->cur_task[prev] = task;
			/* Jump: Absolute */
			task->cmd_end[0] = 0x10000001;
			/* Jump to here */
			task->cmd_end[-1] = prev_tsk->mva_base;

			/* re-fetch command buffer again. */
			cmdq_core_invalidate_hw_fetched_buffer
				(gce_base_va, tid);

			if (last == task)
				last = prev_tsk;
		} else {
			/* previous task has higher priority */

			cqtd->cur_task[index] = task;
			/* Jump: Absolute */
			prev_tsk->cmd_end[0] = 0x10000001;
			/* Jump to here */
			prev_tsk->cmd_end[-1] = task->mva_base;

			/* re-fetch command buffer again. */
			cmdq_core_invalidate_hw_fetched_buffer
				(gce_base_va, tid);

			break;
		}
	}

	return status;
}

static int32_t cmdq_core_exec_task_async_impl(struct cmdq_task *task,
					      int32_t tid)
{
	int32_t status;
	struct cmdq_thread *cqtd;
	struct cmdq_task *last_tsk;
	unsigned long flags;
	int32_t loop;
	int32_t minimum;
	int32_t cookie;
	int thread_prio;
	struct cmdq_context *cqctx = task->cqctx;
	void __iomem *gce_base_va = cqctx->cqdev.base_va;
	struct device *dev = &cqctx->pdev->dev;

	status = 0;
	cqtd = &cqctx->thread[tid];

	spin_lock_irqsave(&cqctx->exec_lock, flags);

	/* update task's thread info */
	task->thread = tid;
	task->irq_flag = 0;
	task->task_state = TASK_STATE_BUSY;

	if (cqtd->task_count <= 0) {
		bool is_prefetch;

		if (cmdq_core_reset_hw_thread(cqctx, tid) < 0) {
			spin_unlock_irqrestore(&cqctx->exec_lock, flags);
			return -EFAULT;
		}

		cmdq_reg_writel_calc_offset
			(cmdq_core_get_task_timeout_cycle(cqtd),
			 gce_base_va, CMDQ_THR_INST_CYCLES_OFFSET,
			 CMDQ_THR_SHIFT, tid);

		is_prefetch = cmdq_core_should_enable_prefetch(task->scenario);
		if (is_prefetch) {
			cmdq_reg_writel_calc_offset
				(0x1, gce_base_va, CMDQ_THR_PREFETCH_OFFSET,
				 CMDQ_THR_SHIFT, tid);
		}

		thread_prio = cmdq_core_priority_from_scenario(task->scenario);
		cmdq_reg_writel_calc_offset(task->mva_base,
					    gce_base_va,
					    CMDQ_THR_CURR_ADDR_OFFSET,
					    CMDQ_THR_SHIFT,
					    tid);
		cmdq_reg_writel_calc_offset(task->mva_base + task->command_size,
					    gce_base_va,
					    CMDQ_THR_END_ADDR_OFFSET,
					    CMDQ_THR_SHIFT,
					    tid);
		cmdq_reg_writel_calc_offset(thread_prio & 0x7,
					    gce_base_va,
					    CMDQ_THR_CFG_OFFSET,
					    CMDQ_THR_SHIFT,
					    tid);

		/* enable timeout */
		cmdq_reg_writel_calc_offset(0x013,
					    gce_base_va,
					    CMDQ_THR_IRQ_ENABLE_OFFSET,
					    CMDQ_THR_SHIFT,
					    tid);

		minimum = cmdq_get_cookie_cnt(gce_base_va, tid);
		cmdq_core_insert_task_from_thread_array_by_cookie
			(task, cqtd, (minimum + 1), true);

		/* verify that we don't corrupt EOC + JUMP pattern */
		cmdq_core_verfiy_command_end(task);

		/* enable HW thread */
		cmdq_reg_writel_calc_offset(0x01,
					    gce_base_va,
					    CMDQ_THR_ENABLE_TASK_OFFSET,
					    CMDQ_THR_SHIFT,
					    tid);
	} else {
		long curr_pa, end_pa;

		status = cmdq_core_suspend_hw_thread(cqctx, tid);
		if (status < 0) {
			spin_unlock_irqrestore(&cqctx->exec_lock, flags);
			return status;
		}

		cmdq_reg_writel_calc_offset
			(cmdq_core_get_task_timeout_cycle(cqtd),
			 gce_base_va, CMDQ_THR_INST_CYCLES_OFFSET,
			 CMDQ_THR_SHIFT, tid);

		cookie = cqtd->next_cookie;

		/*
		 * Boundary case tested: EOC have been executed,
		 *                       but JUMP is not executed
		 * Thread PC: 0x9edc0dd8, End: 0x9edc0de0,
		 * Curr Cookie: 1, Next Cookie: 2
		 * PC = END - 8, EOC is executed
		 * PC = END - 0, All CMDs are executed
		 */

		curr_pa = cmdq_reg_read1_calc_offset(gce_base_va,
						     CMDQ_THR_CURR_ADDR_OFFSET,
						     CMDQ_THR_SHIFT,
						     tid) | 0L;
		end_pa = cmdq_reg_read1_calc_offset(gce_base_va,
						    CMDQ_THR_END_ADDR_OFFSET,
						    CMDQ_THR_SHIFT,
						    tid) | 0L;
		if ((curr_pa == end_pa - 8) || (curr_pa == end_pa - 0)) {
			/* set to task directly */
			cmdq_reg_writel_calc_offset
				(task->mva_base, gce_base_va,
				 CMDQ_THR_CURR_ADDR_OFFSET,
				 CMDQ_THR_SHIFT, tid);
			cmdq_reg_writel_calc_offset
				(task->mva_base + task->command_size,
				 gce_base_va, CMDQ_THR_END_ADDR_OFFSET,
				 CMDQ_THR_SHIFT, tid);
			cqtd->cur_task[cookie % CMDQ_MAX_TASK_IN_THREAD] = task;
			cqtd->task_count++;
			cqtd->allow_dispatch = 1;
		} else {
			/* Current task that shuld be processed */
			minimum = cmdq_get_cookie_cnt(gce_base_va, tid) + 1;
			if (minimum > CMDQ_MAX_COOKIE_VALUE)
				minimum = 0;

			/* Calculate loop count to adjust the tasks' order */
			if (minimum <= cookie)
				loop = cookie - minimum;
			else
				/* Counter wrapped */
				loop = (CMDQ_MAX_COOKIE_VALUE - minimum + 1) +
				       cookie;

			if (loop < 0) {
				dev_err(dev, "reorder fail:\n");
				dev_err(dev, "  task count=%d\n", loop);
				dev_err(dev, "  thread=%d\n", tid);
				dev_err(dev, "  next cookie=%d\n",
					cqtd->next_cookie);
				dev_err(dev, "  (HW) next cookie=%d\n",
					minimum);
				dev_err(dev, "  task=0x%p\n", task);

				spin_unlock_irqrestore(&cqctx->exec_lock,
						       flags);
				return -EFAULT;
			}

			if (loop > CMDQ_MAX_TASK_IN_THREAD)
				loop = loop % CMDQ_MAX_TASK_IN_THREAD;

			/*
			 * By default, task is the last task,
			 * and insert [cookie % CMDQ_MAX_TASK_IN_THREAD]
			 */
			last_tsk = task;	/* Default last task */

			status = cmdq_core_exec_find_task_slot
					(last_tsk, task, tid, loop);
			if (status < 0) {
				spin_unlock_irqrestore(&cqctx->exec_lock,
						       flags);
				dev_err(dev,
					"invalid task state for reorder.\n");
				return status;
			}

			smp_mb(); /* modify jump before enable thread */

			cmdq_reg_writel_calc_offset
				(task->mva_base + task->command_size,
				 gce_base_va, CMDQ_THR_END_ADDR_OFFSET,
				 CMDQ_THR_SHIFT, tid);
			cqtd->task_count++;
			cqtd->allow_dispatch = 1;
		}

		cqtd->next_cookie += 1;
		if (cqtd->next_cookie > CMDQ_MAX_COOKIE_VALUE)
			cqtd->next_cookie = 0;

		/* verify that we don't corrupt EOC + JUMP pattern */
		cmdq_core_verfiy_command_end(task);

		/* resume HW thread */
		cmdq_core_resume_hw_thread(gce_base_va, tid);
	}

	spin_unlock_irqrestore(&cqctx->exec_lock, flags);

	return status;
}

static void cmdq_core_handle_done_with_cookie_impl(struct cmdq_context *cqctx,
						   int32_t tid,
						   int32_t value,
						   const uint32_t cookie)
{
	struct cmdq_thread *cqtd = &cqctx->thread[tid];
	int32_t count;
	int32_t inner;
	struct device *dev = &cqctx->pdev->dev;

	if (cqtd->wait_cookie <= cookie) {
		count = cookie - cqtd->wait_cookie + 1;
	} else if ((cookie+1) % CMDQ_MAX_COOKIE_VALUE == cqtd->wait_cookie) {
		count = 0;
	} else {
		/* counter wrapped */
		count = (CMDQ_MAX_COOKIE_VALUE - cqtd->wait_cookie + 1) +
			(cookie + 1);
		dev_err(dev,
			"IRQ: counter wrapped: wait cookie:%d, hw cookie:%d, count=%d",
			cqtd->wait_cookie, cookie, count);
	}

	for (inner = (cqtd->wait_cookie % CMDQ_MAX_TASK_IN_THREAD); count > 0;
	     count--, inner++) {
		if (inner >= CMDQ_MAX_TASK_IN_THREAD)
			inner = 0;

		if (NULL != cqtd->cur_task[inner]) {
			struct cmdq_task *task = cqtd->cur_task[inner];

			task->irq_flag = value;
			if (NULL != task->isr_cb)
				task->isr_cb(task->isr_data);
			cmdq_core_remove_task_from_thread_array_by_cookie
				(cqtd, inner, TASK_STATE_DONE);
		}
	}

	cqtd->wait_cookie = cookie + 1;
	if (cqtd->wait_cookie > CMDQ_MAX_COOKIE_VALUE)
		cqtd->wait_cookie -= (CMDQ_MAX_COOKIE_VALUE + 1);
			/* min cookie value is 0 */

	wake_up(&cqctx->wait_queue[tid]);
}

static void cmdq_core_handle_error(struct cmdq_context *cqctx,
				   int32_t tid,
				   int32_t value)
{
	struct cmdq_thread *cqtd;
	struct cmdq_task *task;
	int32_t cookie;
	int32_t count;
	int32_t inner;
	int status;
	uint32_t curr_pa, end_pa;
	void __iomem *gce_base_va = cqctx->cqdev.base_va;
	struct device *dev = &cqctx->pdev->dev;

	curr_pa = cmdq_reg_read1_calc_offset(gce_base_va,
					     CMDQ_THR_CURR_ADDR_OFFSET,
					     CMDQ_THR_SHIFT,
					     tid);
	end_pa = cmdq_reg_read1_calc_offset(gce_base_va,
					    CMDQ_THR_END_ADDR_OFFSET,
					    CMDQ_THR_SHIFT,
					    tid);

	dev_err(dev, "IRQ: error thread=%d, irq_flag=0x%x\n", tid, value);
	dev_err(dev, "IRQ: Thread PC: 0x%08x, End PC:0x%08x\n",
		curr_pa, end_pa);

	cqtd = &cqctx->thread[tid];

	cookie = cmdq_get_cookie_cnt(gce_base_va, tid);

	/*
	 * we assume error happens BEFORE EOC
	 * because it wouldn't be error if this interrupt is issue by EOC.
	 * so we should inc by 1 to locate "current" task
	 */
	cookie += 1;

	/* set the issued task to error state */
	if (NULL != cqtd->cur_task[cookie % CMDQ_MAX_TASK_IN_THREAD]) {
		task = cqtd->cur_task[cookie % CMDQ_MAX_TASK_IN_THREAD];
		task->irq_flag = value;
		cmdq_core_remove_task_from_thread_array_by_cookie
			(cqtd, cookie % CMDQ_MAX_TASK_IN_THREAD,
			 TASK_STATE_ERROR);
	} else {
		dev_err(dev,
			"IRQ: can not find task in %s, pc:0x%08x, end_pc:0x%08x\n",
			__func__, curr_pa, end_pa);
		if (0 >= cqtd->task_count) {
			/*
			 * suspend HW thread first,
			 * so that we work in a consistent state
			 * outer function should acquire spinlock:
			 *   cqctx->exec_lock
			 */
			status = cmdq_core_suspend_hw_thread(cqctx, tid);
			if (0 > status)
				dev_err(dev, "IRQ: suspend HW thread failed!");

			cmdq_core_disable_hw_thread(cqctx, tid);
			dev_err(dev,
				"IRQ: there is no task for thread (%d) %s\n",
				tid, __func__);
		}
	}

	/* set the remain tasks to done state */
	if (cqtd->wait_cookie <= cookie) {
		count = cookie - cqtd->wait_cookie + 1;
	} else if ((cookie+1) % CMDQ_MAX_COOKIE_VALUE == cqtd->wait_cookie) {
		count = 0;
	} else {
		/* counter wrapped */
		count = (CMDQ_MAX_COOKIE_VALUE - cqtd->wait_cookie + 1) +
			(cookie + 1);
		dev_err(dev,
			"IRQ: counter wrapped: wait cookie:%d, hw cookie:%d, count=%d",
			cqtd->wait_cookie, cookie, count);
	}

	for (inner = (cqtd->wait_cookie % CMDQ_MAX_TASK_IN_THREAD); count > 0;
	     count--, inner++) {
		if (inner >= CMDQ_MAX_TASK_IN_THREAD)
			inner = 0;

		if (NULL != cqtd->cur_task[inner]) {
			task = cqtd->cur_task[inner];
			task->irq_flag = 0;	/* don't know irq flag */
			cmdq_core_remove_task_from_thread_array_by_cookie
				(cqtd, inner, TASK_STATE_DONE);
		}
	}

	cqtd->wait_cookie = cookie + 1;
	if (cqtd->wait_cookie > CMDQ_MAX_COOKIE_VALUE)
		cqtd->wait_cookie -= (CMDQ_MAX_COOKIE_VALUE + 1);
			/* min cookie value is 0 */

	wake_up(&cqctx->wait_queue[tid]);
}

static void cmdq_core_handle_done(struct cmdq_context *cqctx,
				  int32_t tid,
				  int32_t value)
{
	struct cmdq_thread *cqtd;
	int32_t cookie;
	int32_t loop_result = 0;
	void __iomem *gce_base_va = cqctx->cqdev.base_va;

	cqtd = &cqctx->thread[tid];

	if (loop_result < 0) {
		/* The loop CB failed, so stop HW thread now. */
		cmdq_core_disable_hw_thread(cqctx, tid);

		/*
		 * loop CB failed.
		 * the EXECUTION count should not be used as cookie,
		 * since it will increase by each loop iteration.
		 */
		cookie = cqtd->wait_cookie;
	} else {
		/* normal task cookie */
		cookie = cmdq_get_cookie_cnt(gce_base_va, tid);
	}

	cmdq_core_handle_done_with_cookie_impl(cqctx, tid, value, cookie);
}

void cmdq_core_handle_irq(struct cmdq_context *cqctx, int32_t tid)
{
	unsigned long flags = 0L;
	int value;
	int enabled;
	int32_t cookie;
	void __iomem *gce_base_va = cqctx->cqdev.base_va;
	struct device *dev = &cqctx->pdev->dev;

	/*
	 * normal execution, marks tasks done and remove from thread
	 * also, handle "loop CB fail" case
	 */
	spin_lock_irqsave(&cqctx->exec_lock, flags);

	/*
	 * it is possible for another CPU core
	 * to run "release task" right before we acquire the spin lock
	 * and thus reset / disable this HW thread
	 * so we check both the IRQ flag and the enable bit of this thread
	 */
	value = cmdq_reg_read1_calc_offset(gce_base_va,
					   CMDQ_THR_IRQ_STATUS_OFFSET,
					   CMDQ_THR_SHIFT,
					   tid);
	if (0 == (value & 0x13)) {
		dev_err(dev,
			"IRQ: thread %d got interrupt but IRQ flag is 0x%08x in NWd\n",
			tid, value);
		spin_unlock_irqrestore(&cqctx->exec_lock, flags);
		return;
	}

	enabled = cmdq_reg_read1_calc_offset(gce_base_va,
					     CMDQ_THR_ENABLE_TASK_OFFSET,
					     CMDQ_THR_SHIFT,
					     tid);
	if (0 == (enabled & 0x01)) {
		dev_err(dev,
			"IRQ: thread %d got interrupt already disabled 0x%08x\n",
			tid, enabled);
		spin_unlock_irqrestore(&cqctx->exec_lock, flags);
		return;
	}

	/* read HW cookie here for printing message */
	cookie = cmdq_get_cookie_cnt(gce_base_va, tid);

	/*
	 * Move the reset IRQ before read HW cookie
	 * to prevent race condition and save the cost of suspend
	 */
	cmdq_reg_writel_calc_offset(~value,
				    gce_base_va,
				    CMDQ_THR_IRQ_STATUS_OFFSET,
				    CMDQ_THR_SHIFT,
				    tid);

	if (value & 0x12)
		cmdq_core_handle_error(cqctx, tid, value);
	else if (value & 0x01)
		cmdq_core_handle_done(cqctx, tid, value);

	spin_unlock_irqrestore(&cqctx->exec_lock, flags);
}

int32_t cmdq_core_suspend(struct device *dev)
{
	unsigned long flags = 0L;
	struct cmdq_engine *cqe;
	uint32_t exec_threads;
	int ref_count;
	bool kill_tasks = false;
	struct cmdq_task *task;
	struct list_head *p;
	int i;
	struct cmdq_context *cqctx;
	void __iomem *gce_base_va;

	cqctx = (struct cmdq_context *)dev_get_drvdata(dev);
	cqe = cqctx->engine;
	gce_base_va = cqctx->cqdev.base_va;
	exec_threads = cmdq_reg_readl_offset(gce_base_va,
					     CMDQ_CURR_LOADED_THR_OFFSET);
	ref_count = atomic_read(&cqctx->thread_usage);

	if ((ref_count > 0) || (0x80000000 & exec_threads)) {
		dev_err(dev,
			"[SUSPEND] other running, kill tasks. threads:0x%08x, ref:%d\n",
			exec_threads, ref_count);
		kill_tasks = true;
	}

	/*
	 * We need to ensure the system is ready to suspend,
	 * so kill all running CMDQ tasks
	 * and release HW engines.
	 */
	if (kill_tasks) {
		/* remove all active task from thread */
		dev_err(dev, "[SUSPEND] remove all active tasks\n");
		list_for_each(p, &cqctx->task_active_list) {
			task = list_entry(p, struct cmdq_task, list_entry);
			if (task->thread != CMDQ_INVALID_THREAD) {
				spin_lock_irqsave(&cqctx->exec_lock, flags);
				cmdq_core_force_remove_task_from_thread
					(task, task->thread);
				task->task_state = TASK_STATE_KILLED;
				spin_unlock_irqrestore(&cqctx->exec_lock,
						       flags);

				/*
				 * release all thread and
				 * mark all active tasks as "KILLED"
				 * (so that thread won't release again)
				 */
				dev_err(dev,
					"[SUSPEND] release all threads and HW clocks\n");
				cmdq_core_release_thread(task);
			}
		}

		/* disable all HW thread */
		dev_err(dev, "[SUSPEND] disable all HW threads\n");
		for (i = 0; i < CMDQ_MAX_THREAD_COUNT; ++i)
			cmdq_core_disable_hw_thread(cqctx, i);

		/* reset all cmdq_thread */
		memset(&cqctx->thread[0], 0, sizeof(cqctx->thread));
		cmdq_core_reset_cmdq_thread(cqctx);

		/* reset all cmd_engine */
		memset(&cqctx->engine[0], 0, sizeof(cqctx->engine));
		cmdq_core_reset_cmdq_engine(cqctx);
	}

	spin_lock_irqsave(&cqctx->thread_lock, flags);
	cqctx->suspended = true;
	spin_unlock_irqrestore(&cqctx->thread_lock, flags);

	/* ALWAYS allow suspend */
	return 0;
}

static int32_t cmdq_core_reume_impl(const char *tag)
{
	unsigned long flags = 0L;
	int ref_count;
	struct device_node *node =
		of_find_compatible_node(NULL, NULL, "mediatek,mt8173-gce");
	struct platform_device *pdev = of_find_device_by_node(node);
	struct cmdq_context *cqctx =
		(struct cmdq_context *)platform_get_drvdata(pdev);

	spin_lock_irqsave(&cqctx->thread_lock, flags);
	ref_count = atomic_read(&cqctx->thread_usage);
	cqctx->suspended = false;

	/*
	 * during suspending, there may be queued tasks.
	 * we should process them if any.
	 */
	if (!work_pending(&cqctx->task_consume_wait_queue_item))
		/* we use system global work queue (kernel thread kworker/n) */
		queue_work(cqctx->task_consume_wq,
			   &cqctx->task_consume_wait_queue_item);

	spin_unlock_irqrestore(&cqctx->thread_lock, flags);
	return 0;
}

int32_t cmdq_core_resume(void)
{
	return 0;
}

int32_t cmdq_core_resumed_notifier(void)
{
	/*
	 * delay resume timing until process-unfreeze done in order to
	 * ensure M4U driver had restore M4U port setting
	 */
	return cmdq_core_reume_impl("RESUME_NOTIFIER");
}

static int32_t cmdq_core_exec_task_async_with_retry(struct cmdq_task *task,
						    int32_t tid)
{
	int32_t retry;
	int32_t status;
	struct device *dev = &task->cqctx->pdev->dev;

	retry = 0;
	status = -EFAULT;
	do {
		cmdq_core_verfiy_command_end(task);

		status = cmdq_core_exec_task_async_impl(task, tid);

		if (status >= 0)
			break;

		if ((TASK_STATE_KILLED == task->task_state) ||
		    (TASK_STATE_ERROR == task->task_state)) {
			dev_err(dev, "cmdq_core_exec_task_async_impl fail\n");
			status = -EFAULT;
			break;
		}

		++retry;
	} while (retry < CMDQ_MAX_RETRY_COUNT);

	return status;
}

static int32_t cmdq_get_time_in_ms(unsigned long long start,
				   unsigned long long end)
{
	unsigned long long _duration = end - start;

	do_div(_duration, 1000000);
	return (int32_t)_duration;
}

static void cmdq_core_consume_waiting_list(struct work_struct *work)
{
	struct list_head *p, *n = NULL;
	bool thread_acquired;
	unsigned long long consume_time;
	int32_t waiting_time_ms;
	bool need_log;
	struct cmdq_context *cqctx;
	struct device *dev;

	cqctx = container_of(work, struct cmdq_context,
			     task_consume_wait_queue_item);
	dev = &cqctx->pdev->dev;

	/*
	 * when we're suspending,
	 * do not execute any tasks. delay & hold them.
	 */
	if (cqctx->suspended)
		return;

	consume_time = sched_clock();

	mutex_lock(&cqctx->task_mutex);

	thread_acquired = false;

	/* scan and remove (if executed) waiting tasks */
	list_for_each_safe(p, n, &cqctx->task_wait_list) {
		struct cmdq_task *task;
		struct cmdq_thread *cqtd;
		int32_t tid;
		int32_t status;
		enum cmdq_hw_thread_priority thread_prio;

		task = list_entry(p, struct cmdq_task, list_entry);

		thread_prio = cmdq_core_priority_from_scenario(task->scenario);

		waiting_time_ms = cmdq_get_time_in_ms(task->submit,
						      consume_time);
		need_log = waiting_time_ms >= CMDQ_PREALARM_TIMEOUT_MS;
		/* allocate hw thread */
		tid = cmdq_core_acquire_thread(cqctx,
					       task->engine_flag,
					       thread_prio,
					       task->scenario,
					       need_log);
		cqtd = &cqctx->thread[tid];

		if (CMDQ_INVALID_THREAD == tid || NULL == cqtd) {
			/* have to wait, remain in wait list */
			dev_warn(dev, "acquire thread fail, need to wait\n");
			if (need_log) /* task wait too long */
				dev_warn(dev, "waiting:%dms, task:0x%p\n",
					 waiting_time_ms, task);
			continue;
		}

		/* some task is ready to run */
		thread_acquired = true;

		/*
		 * start execution
		 * remove from wait list and put into active list
		 */
		list_del_init(&task->list_entry);
		list_add_tail(&task->list_entry,
			      &cqctx->task_active_list);

		/* run task on thread */
		status = cmdq_core_exec_task_async_with_retry(task, tid);
		if (status < 0) {
			dev_err(dev, "%s fail, release task 0x%p\n",
				__func__, task);
			cmdq_core_release_thread(task);
			cmdq_core_release_task_unlocked(task);
			task = NULL;
		}
	}

	if (thread_acquired) {
		/*
		 * notify some task's sw thread to change their waiting state.
		 * (if they have already called
		 *  cmdq_core_wait_result_and_release_task())
		 */
		wake_up_all(&cqctx->thread_dispatch_queue);
	}

	mutex_unlock(&cqctx->task_mutex);
}

static int32_t
cmdq_core_submit_task_async_impl(struct cmdq_command *cmd_desc,
				 struct cmdq_task **task_out)
{
	struct cmdq_task *task;
	struct cmdq_context *cqctx = cmd_desc->cqctx;

	cmdq_core_verfiy_command_desc_end(cmd_desc);

	/*
	 * Allocate task.
	 * This creates a new task and put into tail of waiting list.
	 */
	task = cmdq_core_acquire_task(cmd_desc);

	if (NULL == task)
		return -EFAULT;

	if (NULL != task_out)
		*task_out = task;

	/*
	 * Consume the waiting list.
	 * This may or may not execute the task, depending on available threads.
	 */
	cmdq_core_consume_waiting_list(&cqctx->task_consume_wait_queue_item);

	return 0;
}

int32_t cmdq_core_submit_task_async(struct cmdq_command *cmd_desc,
				    struct cmdq_task **task_out)
{
	int32_t status;
	struct cmdq_task *task = NULL;

	status = cmdq_core_submit_task_async_impl(cmd_desc, &task);
	if (NULL != task_out)
		*task_out = task;

	return status;
}

int32_t cmdq_core_release_task(struct cmdq_task *task)
{
	unsigned long flags;
	int32_t status;
	struct cmdq_context *cqctx = task->cqctx;
	int32_t tid = task->thread;
	struct cmdq_thread *cqtd = &cqctx->thread[tid];
	void __iomem *gce_base_va = cqctx->cqdev.base_va;

	if (tid != CMDQ_INVALID_THREAD && NULL != cqtd) {
		/* this task is being executed (or queueed) on a hw thread */

		/* get sw lock first to ensure atomic access hw */
		spin_lock_irqsave(&cqctx->exec_lock, flags);
		smp_mb();	/* make sure atomic access hw */

		status = cmdq_core_force_remove_task_from_thread(task, tid);
		if (cqtd->task_count > 0)
			cmdq_core_resume_hw_thread(gce_base_va, tid);

		spin_unlock_irqrestore(&cqctx->exec_lock, flags);
		wake_up(&cqctx->wait_queue[tid]);
	}

	cmdq_core_release_thread(task);
	cmdq_core_release_task_internal(task);
	return 0;
}

static int32_t cmdq_core_wait_result_and_release_task(struct cmdq_task *task,
						      long timeout_jiffies)
{
	int32_t status;
	int32_t tid;
	struct cmdq_context *cqctx;

	if (NULL == task) {
		pr_err("%s err ptr=0x%p\n", __func__, task);
		return -EFAULT;
	}

	if (task->task_state == TASK_STATE_IDLE) {
		pr_err("%s task=0x%p is IDLE\n", __func__, task);
		return -EFAULT;
	}

	cqctx = task->cqctx;

	/* wait for task finish */
	tid = task->thread;
	status = cmdq_core_wait_task_done(task, timeout_jiffies);

	/* release */
	cmdq_core_release_thread(task);
	cmdq_core_release_task_internal(task);

	return status;
}

int32_t cmdq_core_wait_and_release_task(struct cmdq_task *task,
					long timeout_jiffies)
{
	return cmdq_core_wait_result_and_release_task(task, timeout_jiffies);
}

static void cmdq_core_auto_release_work(struct work_struct *work_item)
{
	struct cmdq_task *task;

	task = container_of(work_item, struct cmdq_task, auto_release_work);

	if (task) {
		int32_t status;
		cmdq_async_flush_cb finish_cb;
		void *user_data;
		long to; /* timeout jiffies */

		finish_cb = task->flush_cb;
		user_data = task->flush_data;

		to = msecs_to_jiffies(CMDQ_DEFAULT_TIMEOUT_MS);
		status = cmdq_core_wait_result_and_release_task(task, to);
		task = NULL;

		if (finish_cb)
			finish_cb(user_data);
	}
}

int32_t cmdq_core_auto_release_task(struct cmdq_task *task)
{
	struct cmdq_context *cqctx = task->cqctx;

	/*
	 * the work item is embeded in task already
	 * but we need to initialized it
	 */
	INIT_WORK(&task->auto_release_work, cmdq_core_auto_release_work);

	queue_work(cqctx->task_auto_release_wq,
		   &task->auto_release_work);
	return 0;
}

int32_t cmdq_core_submit_task(struct cmdq_command *cmd_desc)
{
	int32_t status;
	struct cmdq_task *task;
	struct device *dev = &cmd_desc->cqctx->pdev->dev;
	long to; /* timeout jiffies */

	status = cmdq_core_submit_task_async(cmd_desc, &task);

	if (status >= 0) {
		to = msecs_to_jiffies(CMDQ_DEFAULT_TIMEOUT_MS);
		status = cmdq_core_wait_result_and_release_task(task, to);
		if (status < 0)
			dev_err(dev, "task(0x%p) wait fail\n", task);
	} else {
		dev_err(dev, "cmdq_core_submit_task_async failed=%d", status);
	}

	return status;
}

void cmdq_core_deinitialize(struct platform_device *pdev)
{
	struct list_head *p;
	int index;
	struct cmdq_context *cqctx =
		(struct cmdq_context *)platform_get_drvdata(pdev);
	struct list_head *lists[] = {
		&cqctx->task_free_list,
		&cqctx->task_active_list,
		&cqctx->task_wait_list
	};

	/*
	 * Directly destroy the auto release WQ
	 * since we're going to release tasks anyway.
	 */
	destroy_workqueue(cqctx->task_auto_release_wq);
	cqctx->task_auto_release_wq = NULL;

	destroy_workqueue(cqctx->task_consume_wq);
	cqctx->task_consume_wq = NULL;

	/* release all tasks in both list */
	for (index = 0; index < (sizeof(lists) / sizeof(lists[0])); ++index) {
		list_for_each(p, lists[index]) {
			struct cmdq_task *task;

			mutex_lock(&cqctx->task_mutex);

			task = list_entry(p, struct cmdq_task, list_entry);

			/* free allocated DMA buffer */
			cmdq_task_free_task_command_buffer(task);
			kmem_cache_free(cqctx->task_cache, task);
			list_del(p);

			mutex_unlock(&cqctx->task_mutex);
		}
	}

	kmem_cache_destroy(cqctx->task_cache);
	cqctx->task_cache = NULL;

	/* release emergency buffer */
	cmdq_core_uninit_emergency_buffer(cqctx);

	/* de-initialize cmdq dev related data */
	cmdq_dev_deinit(cqctx);

	devm_kfree(&pdev->dev, cqctx);
}

void cmdq_core_set_event(void __iomem *gce_base_va,
			 enum cmdq_event event)
{
	cmdq_reg_writel_offset((1 << 16) | event,
			       gce_base_va, CMDQ_SYNC_TOKEN_UPD_OFFSET);
}

static char *cmdq_core_get_clk_name(enum cmdq_clk clk_enum)
{
	switch (clk_enum) {
	case CMDQ_CLK_INFRA_GCE:
		return "MT_CG_INFRA_GCE";
	default:
		return "UNKWON";
	}
}

void cmdq_core_get_clk_map(struct cmdq_context *cqctx)
{
	int i;
	struct device *dev = &cqctx->pdev->dev;

	for (i = 0; i < CMDQ_CLK_NUM; i++) {
		cqctx->clk_map[i] = devm_clk_get
					(dev, cmdq_core_get_clk_name(i));
		if (IS_ERR(cqctx->clk_map[i])) {
			dev_err(dev, "get clk:%s(id=%d) fail\n",
				cmdq_core_get_clk_name(i), i);
			BUG_ON(1);
		}
	}
}

int cmdq_core_enable_ccf_clk(struct cmdq_context *cqctx,
			     enum cmdq_clk clk_enum)
{
	int ret = 0;
	struct device *dev = &cqctx->pdev->dev;

	if (IS_ERR(cqctx->clk_map[clk_enum])) {
		dev_err(dev, "enable ccf clk:%s(id=%d) fail\n",
			cmdq_core_get_clk_name(clk_enum), clk_enum);
		ret = -1;
		BUG_ON(1);
	} else {
		ret += clk_prepare(cqctx->clk_map[clk_enum]);
		ret += clk_enable(cqctx->clk_map[clk_enum]);
		if (ret != 0)
			dev_err(dev, "prepare/enable ccf clk:%s(id=%d) fail\n",
				cmdq_core_get_clk_name(clk_enum), clk_enum);
	}

	return ret;
}

int cmdq_core_disable_ccf_clk(struct cmdq_context *cqctx,
			      enum cmdq_clk clk_enum)
{
	int ret = 0;
	struct device *dev = &cqctx->pdev->dev;

	if (IS_ERR(cqctx->clk_map[clk_enum])) {
		dev_err(dev, "disable ccf clock:%s(id=%d) fail\n",
			cmdq_core_get_clk_name(clk_enum), clk_enum);
		ret = -1;
		BUG_ON(1);
	} else {
		clk_disable(cqctx->clk_map[clk_enum]);
		clk_unprepare(cqctx->clk_map[clk_enum]);
	}

	return ret;
}
