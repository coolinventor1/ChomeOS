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

#ifndef __CMDQ_RECORD_H__
#define __CMDQ_RECORD_H__

#include <linux/types.h>
#include <linux/platform_device.h>

#include "cmdq_event.h"
#include "cmdq_def.h"

struct cmdq_task;
struct cmdq_context;

struct cmdq_rec {
	struct cmdq_context	*cqctx;
	uint64_t		engine_flag;
	int32_t			scenario;
	uint32_t		block_size; /* command size */
	void			*buf_ptr;
	uint32_t		buf_size;
	/* running task after flush or start loop */
	struct cmdq_task	*running_task_ptr;
	/*
	 * HW thread priority
	 * high priority implies prefetch
	 */
	enum cmdq_hw_thread_priority	priority;
	bool			finalized;
	uint32_t		prefetch_count;
};

/**
 * Create command queue recorder handle
 * Parameter:
 *     pdev: platform device
 *     scenario: command queue scenario
 *     handle_ptr: command queue recorder handle pointer to retrieve cmdq_rec
 * Return:
 *     0 for success; else the error code is returned
 */
int32_t cmdq_rec_create(struct platform_device *pdev,
			enum cmdq_scenario scenario,
			struct cmdq_rec **handle_ptr);

/**
 * Reset command queue recorder commands
 * Parameter:
 *     handle: the command queue recorder handle
 * Return:
 *     0 for success; else the error code is returned
 */
int32_t cmdq_rec_reset(struct cmdq_rec *handle);

/**
 * Append mark command to disable prefetch on purpose
 * (Prefetch is decided automatically.)
 * Parameter:
 *     handle: the command queue recorder handle
 * Return:
 *     0 for success; else the error code is returned
 */
int32_t cmdq_rec_disable_prefetch(struct cmdq_rec *handle);

/**
 * Append write command to the recorder
 * Parameter: (follow the order of writel)
 *     handle: the command queue recorder handle
 *     value: the specified target register value
 *     addr: the specified target register physical address
 * Return:
 *     0 for success; else the error code is returned
 */
int32_t cmdq_rec_write(struct cmdq_rec *handle, uint32_t value, uint32_t addr);

/**
 * Append write command with mask to the recorder
 * Parameter:
 *     handle: the command queue recorder handle
 *     value: the specified target register value
 *     addr: the specified target register physical address
 *     mask: the specified target register mask
 * Return:
 *     0 for success; else the error code is returned
 */
int32_t cmdq_rec_write_mask(struct cmdq_rec *handle, uint32_t value,
			    uint32_t addr, uint32_t mask);

/**
 * Append wait command to the recorder
 * Parameter:
 *     handle: the command queue recorder handle
 *     event: the desired event type to "wait and CLEAR"
 * Return:
 *     0 for success; else the error code is returned
 */
int32_t cmdq_rec_wait(struct cmdq_rec *handle, enum cmdq_event event);

/**
 * Trigger CMDQ to execute the recorded commands
 * Parameter:
 *     handle: the command queue recorder handle
 * Return:
 *     0 for success; else the error code is returned
 * Note:
 *     This is a synchronous function. When the function
 *     returned, the recorded commands have been done.
 */
int32_t cmdq_rec_flush(struct cmdq_rec *handle);

/**
 * Trigger CMDQ to asynchronously execute the recorded commands
 * Parameter:
 *     handle: the command queue recorder handle
 * Return:
 *     0 for successfully start execution; else the error code is returned
 * Note:
 *     This is an ASYNC function. When the function
 *     returned, it may or may not be finished.
 *     There is no way to retrieve the result.
 */
int32_t cmdq_rec_flush_async(struct cmdq_rec *handle);

/**
 * Trigger CMDQ to asynchronously execute the recorded commands
 * Parameter:
 *     handle: the command queue recorder handle
 *     callback: called after each flush completion
 *     data: this data will pass back to callback
 * Return:
 *     0 for success; else the error code is returned
 * Note:
 *     This is an asynchronous function. When the function
 *     returned, it may or may not be finished.
 */
int32_t cmdq_rec_flush_async_callback(struct cmdq_rec *handle,
				      cmdq_async_flush_cb callback,
				      void *data);

/**
 * Trigger CMDQ to asynchronously execute the recorded commands
 * Parameter:
 *     handle: the command queue recorder handle
 *     isr_cb: called by ISR
 *     isr_data: data pass to isr_cb
 *     done_cb: called after each flush completion
 *     done_data: data pass to done_cb
 * Return:
 *     0 for success; else the error code is returned
 * Note:
 *     This is an asynchronous function. When the function
 *     returned, it may or may not be finished.
 */
int32_t cmdq_rec_flush_async_isr_cb(struct cmdq_rec *handle,
				    cmdq_async_flush_cb isr_cb,
				    void *isr_data,
				    cmdq_async_flush_cb done_cb,
				    void *done_data);

/**
 * Destroy command queue recorder handle
 * Parameter:
 *     handle: the command queue recorder handle
 */
void cmdq_rec_destroy(struct cmdq_rec *handle);

#endif	/* __CMDQ_RECORD_H__ */
