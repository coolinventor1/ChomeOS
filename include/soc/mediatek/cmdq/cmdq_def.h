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

#ifndef __CMDQ_DEF_H__
#define __CMDQ_DEF_H__

enum cmdq_scenario {
	CMDQ_SCENARIO_PRIMARY_DISP,
	CMDQ_SCENARIO_SUB_DISP,
	CMDQ_MAX_SCENARIO_COUNT
};

enum cmdq_hw_thread_priority {
	CMDQ_THR_PRIO_NORMAL = 0, /* nomral (low) priority */
	CMDQ_THR_PRIO_DISPLAY_CONFIG = 3, /* display config (high) priority */
	CMDQ_THR_PRIO_MAX = 7, /* maximum possible priority */
};

/* events for CMDQ and display */
enum cmdq_event {
	/* Display start of frame(SOF) events */
	CMDQ_EVENT_DISP_OVL0_SOF = 11,
	CMDQ_EVENT_DISP_OVL1_SOF = 12,
	CMDQ_EVENT_DISP_RDMA0_SOF = 13,
	CMDQ_EVENT_DISP_RDMA1_SOF = 14,
	CMDQ_EVENT_DISP_RDMA2_SOF = 15,
	CMDQ_EVENT_DISP_WDMA0_SOF = 16,
	CMDQ_EVENT_DISP_WDMA1_SOF = 17,
	/* Display end of frame(EOF) events */
	CMDQ_EVENT_DISP_OVL0_EOF = 39,
	CMDQ_EVENT_DISP_OVL1_EOF = 40,
	CMDQ_EVENT_DISP_RDMA0_EOF = 41,
	CMDQ_EVENT_DISP_RDMA1_EOF = 42,
	CMDQ_EVENT_DISP_RDMA2_EOF = 43,
	CMDQ_EVENT_DISP_WDMA0_EOF = 44,
	CMDQ_EVENT_DISP_WDMA1_EOF = 45,
	/* Mutex end of frame(EOF) events */
	CMDQ_EVENT_MUTEX0_STREAM_EOF = 53,
	CMDQ_EVENT_MUTEX1_STREAM_EOF = 54,
	CMDQ_EVENT_MUTEX2_STREAM_EOF = 55,
	CMDQ_EVENT_MUTEX3_STREAM_EOF = 56,
	CMDQ_EVENT_MUTEX4_STREAM_EOF = 57,
	/* Display underrun events */
	CMDQ_EVENT_DISP_RDMA0_UNDERRUN = 63,
	CMDQ_EVENT_DISP_RDMA1_UNDERRUN = 64,
	CMDQ_EVENT_DISP_RDMA2_UNDERRUN = 65,
	/* Keep this at the end of HW events */
	CMDQ_MAX_HW_EVENT_COUNT = 260,
	/* GPR events */
	CMDQ_SYNC_TOKEN_GPR_SET_0 = 400,
	CMDQ_SYNC_TOKEN_GPR_SET_1 = 401,
	CMDQ_SYNC_TOKEN_GPR_SET_2 = 402,
	CMDQ_SYNC_TOKEN_GPR_SET_3 = 403,
	CMDQ_SYNC_TOKEN_GPR_SET_4 = 404,
	/* This is max event and also can be used as mask. */
	CMDQ_SYNC_TOKEN_MAX = (0x1ff),
	/* Invalid event */
	CMDQ_SYNC_TOKEN_INVALID = (-1),
};

/* called after task done */
typedef int (*cmdq_async_flush_cb)(void *data);

#endif	/* __CMDQ_DEF_H__ */

