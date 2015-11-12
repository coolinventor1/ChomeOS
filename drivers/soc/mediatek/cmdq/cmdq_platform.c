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

#include <linux/seq_file.h>
#include <linux/vmalloc.h>

#include "cmdq_core.h"
#include "cmdq_platform.h"

struct cmdq_event_name {
	enum cmdq_event	event;
	char		*name;
};

struct cmdq_subsys {
	u32	base_addr;
	int	id;
	char	*grp_name;
};

struct reg_def {
	int offset;
	const char *name;
};

static const struct cmdq_event_name g_event_name[] = {
	/* Display start of frame(SOF) events */
	{CMDQ_EVENT_DISP_OVL0_SOF, "CMDQ_EVENT_DISP_OVL0_SOF",},
	{CMDQ_EVENT_DISP_OVL1_SOF, "CMDQ_EVENT_DISP_OVL1_SOF",},
	{CMDQ_EVENT_DISP_RDMA0_SOF, "CMDQ_EVENT_DISP_RDMA0_SOF",},
	{CMDQ_EVENT_DISP_RDMA1_SOF, "CMDQ_EVENT_DISP_RDMA1_SOF",},
	{CMDQ_EVENT_DISP_RDMA2_SOF, "CMDQ_EVENT_DISP_RDMA2_SOF",},
	{CMDQ_EVENT_DISP_WDMA0_SOF, "CMDQ_EVENT_DISP_WDMA0_SOF",},
	{CMDQ_EVENT_DISP_WDMA1_SOF, "CMDQ_EVENT_DISP_WDMA1_SOF",},
	/* Display end of frame(EOF) events */
	{CMDQ_EVENT_DISP_OVL0_EOF, "CMDQ_EVENT_DISP_OVL0_EOF",},
	{CMDQ_EVENT_DISP_OVL1_EOF, "CMDQ_EVENT_DISP_OVL1_EOF",},
	{CMDQ_EVENT_DISP_RDMA0_EOF, "CMDQ_EVENT_DISP_RDMA0_EOF",},
	{CMDQ_EVENT_DISP_RDMA1_EOF, "CMDQ_EVENT_DISP_RDMA1_EOF",},
	{CMDQ_EVENT_DISP_RDMA2_EOF, "CMDQ_EVENT_DISP_RDMA2_EOF",},
	{CMDQ_EVENT_DISP_WDMA0_EOF, "CMDQ_EVENT_DISP_WDMA0_EOF",},
	{CMDQ_EVENT_DISP_WDMA1_EOF, "CMDQ_EVENT_DISP_WDMA1_EOF",},
	/* Mutex end of frame(EOF) events */
	{CMDQ_EVENT_MUTEX0_STREAM_EOF, "CMDQ_EVENT_MUTEX0_STREAM_EOF",},
	{CMDQ_EVENT_MUTEX1_STREAM_EOF, "CMDQ_EVENT_MUTEX1_STREAM_EOF",},
	{CMDQ_EVENT_MUTEX2_STREAM_EOF, "CMDQ_EVENT_MUTEX2_STREAM_EOF",},
	{CMDQ_EVENT_MUTEX3_STREAM_EOF, "CMDQ_EVENT_MUTEX3_STREAM_EOF",},
	{CMDQ_EVENT_MUTEX4_STREAM_EOF, "CMDQ_EVENT_MUTEX4_STREAM_EOF",},
	/* Display underrun events */
	{CMDQ_EVENT_DISP_RDMA0_UNDERRUN, "CMDQ_EVENT_DISP_RDMA0_UNDERRUN",},
	{CMDQ_EVENT_DISP_RDMA1_UNDERRUN, "CMDQ_EVENT_DISP_RDMA1_UNDERRUN",},
	{CMDQ_EVENT_DISP_RDMA2_UNDERRUN, "CMDQ_EVENT_DISP_RDMA2_UNDERRUN",},
	/* Keep this at the end of HW events */
	{CMDQ_MAX_HW_EVENT_COUNT, "CMDQ_MAX_HW_EVENT_COUNT",},
	/* GPR events */
	{CMDQ_SYNC_TOKEN_GPR_SET_0, "CMDQ_SYNC_TOKEN_GPR_SET_0",},
	{CMDQ_SYNC_TOKEN_GPR_SET_1, "CMDQ_SYNC_TOKEN_GPR_SET_1",},
	{CMDQ_SYNC_TOKEN_GPR_SET_2, "CMDQ_SYNC_TOKEN_GPR_SET_2",},
	{CMDQ_SYNC_TOKEN_GPR_SET_3, "CMDQ_SYNC_TOKEN_GPR_SET_3",},
	{CMDQ_SYNC_TOKEN_GPR_SET_4, "CMDQ_SYNC_TOKEN_GPR_SET_4",},
	/* This is max event and also can be used as mask. */
	{CMDQ_SYNC_TOKEN_MAX, "CMDQ_SYNC_TOKEN_MAX",},
	/* Invalid event */
	{CMDQ_SYNC_TOKEN_INVALID, "CMDQ_SYNC_TOKEN_INVALID",},
};

static const struct cmdq_subsys g_subsys[] = {
	{0x1400, 1, "MMSYS"},
	{0x1401, 2, "DISP"},
	{0x1402, 3, "DISP"},
};

const char *cmdq_event_get_name(enum cmdq_event event)
{
	int i;

	for (i = 0; i < ARRAY_SIZE(g_event_name); i++)
		if (g_event_name[i].event == event)
			return g_event_name[i].name;

	return "CMDQ_EVENT_UNKNOWN";
}

static void cmdq_event_set(void __iomem *gce_base_va, enum cmdq_event event)
{
	writel((1 << 16) | event, gce_base_va + CMDQ_SYNC_TOKEN_UPD_OFFSET);
}

void cmdq_event_reset(struct cmdq_context *cqctx)
{
	int i;
	u32 val;
	void __iomem *gce_base_va = cqctx->cqdev.base_va;

	/* set all defined events to 0 */
	for (i = 0; i < ARRAY_SIZE(g_event_name); i++) {
		if (g_event_name[i].event >= CMDQ_MAX_HW_EVENT_COUNT)
			break;

		val = CMDQ_SYNC_TOKEN_MAX & g_event_name[i].event;
		writel(val, gce_base_va + CMDQ_SYNC_TOKEN_UPD_OFFSET);
	}

	/* set GPR(resource flags) to 1 */
	cmdq_event_set(gce_base_va, CMDQ_SYNC_TOKEN_GPR_SET_0);
	cmdq_event_set(gce_base_va, CMDQ_SYNC_TOKEN_GPR_SET_1);
	cmdq_event_set(gce_base_va, CMDQ_SYNC_TOKEN_GPR_SET_2);
	cmdq_event_set(gce_base_va, CMDQ_SYNC_TOKEN_GPR_SET_3);
	cmdq_event_set(gce_base_va, CMDQ_SYNC_TOKEN_GPR_SET_4);
}

int cmdq_subsys_base_addr_to_id(u32 base_addr)
{
	int i;
	int id = -EFAULT;

	for (i = 0; i < ARRAY_SIZE(g_subsys); i++) {
		if (g_subsys[i].base_addr == base_addr) {
			id = g_subsys[i].id;
			break;
		}
	}

	return id;
}

u32 cmdq_subsys_id_to_base_addr(int id)
{
	int i;
	u32 base_addr = 0;

	for (i = 0; i < ARRAY_SIZE(g_subsys); i++) {
		if (g_subsys[i].id == id) {
			base_addr = g_subsys[i].base_addr;
			break;
		}
	}

	return base_addr;
}

const char *cmdq_subsys_base_addr_to_grp_name(u32 base_addr)
{
	int i;

	for (i = 0; i < ARRAY_SIZE(g_subsys); i++)
		if (g_subsys[i].base_addr == base_addr)
			return g_subsys[i].grp_name;

	return NULL;
}

bool cmdq_core_should_enable_prefetch(enum cmdq_scenario scenario)
{
	switch (scenario) {
	case CMDQ_SCENARIO_PRIMARY_DISP:
		/*
		 * Primary DISP HW should enable prefetch.
		 * Since thread 0/1 shares one prefetch buffer,
		 * we allow only PRIMARY path to use prefetch.
		 */
		return true;
	default:
		return false;
	}

	return false;
}

int cmdq_core_get_thread_index_from_scenario(enum cmdq_scenario scenario)
{
	if (cmdq_core_should_enable_prefetch(scenario))
		return 0;

	switch (scenario) {
	case CMDQ_SCENARIO_PRIMARY_DISP:
		/* primary display: thread 0 */
		return 0;
	case CMDQ_SCENARIO_SUB_DISP:
		/*
		 * When HW thread 0 enables pre-fetch,
		 * sub display need to use thread 5 instead of 1
		 */
		return 5;
	default:
		/* freely dispatch */
		return CMDQ_INVALID_THREAD;
	}

	/* freely dispatch */
	return CMDQ_INVALID_THREAD;
}

const char *cmdq_core_module_from_event_id(enum cmdq_event event)
{
	const char *module = "CMDQ";

	switch (event) {
	case CMDQ_EVENT_DISP_RDMA0_SOF:
	case CMDQ_EVENT_DISP_RDMA1_SOF:
	case CMDQ_EVENT_DISP_RDMA2_SOF:
	case CMDQ_EVENT_DISP_RDMA0_EOF:
	case CMDQ_EVENT_DISP_RDMA1_EOF:
	case CMDQ_EVENT_DISP_RDMA2_EOF:
	case CMDQ_EVENT_DISP_RDMA0_UNDERRUN:
	case CMDQ_EVENT_DISP_RDMA1_UNDERRUN:
	case CMDQ_EVENT_DISP_RDMA2_UNDERRUN:
		module = "DISP_RDMA";
		break;
	case CMDQ_EVENT_DISP_WDMA0_SOF:
	case CMDQ_EVENT_DISP_WDMA1_SOF:
	case CMDQ_EVENT_DISP_WDMA0_EOF:
	case CMDQ_EVENT_DISP_WDMA1_EOF:
		module = "DISP_WDMA";
		break;
	case CMDQ_EVENT_DISP_OVL0_SOF:
	case CMDQ_EVENT_DISP_OVL1_SOF:
	case CMDQ_EVENT_DISP_OVL0_EOF:
	case CMDQ_EVENT_DISP_OVL1_EOF:
		module = "DISP_OVL";
		break;
	case CMDQ_EVENT_MUTEX0_STREAM_EOF ... CMDQ_EVENT_MUTEX4_STREAM_EOF:
		module = "DISP";
		break;
	default:
		module = "CMDQ";
		break;
	}

	return module;
}

u64 cmdq_rec_flag_from_scenario(struct cmdq_context *cqctx,
				enum cmdq_scenario scn)
{
	struct device *dev = &cqctx->pdev->dev;
	u64 flag;

	switch (scn) {
	case CMDQ_SCENARIO_PRIMARY_DISP:
		flag = ((1LL << CMDQ_ENG_DISP_OVL0) |
			(1LL << CMDQ_ENG_DISP_COLOR0) |
			(1LL << CMDQ_ENG_DISP_AAL) |
			(1LL << CMDQ_ENG_DISP_RDMA0) |
			(1LL << CMDQ_ENG_DISP_UFOE) |
			(1LL << CMDQ_ENG_DISP_DSI0_CMD));
		break;
	case CMDQ_SCENARIO_SUB_DISP:
		flag = ((1LL << CMDQ_ENG_DISP_OVL1) |
			(1LL << CMDQ_ENG_DISP_COLOR1) |
			(1LL << CMDQ_ENG_DISP_GAMMA) |
			(1LL << CMDQ_ENG_DISP_RDMA1) |
			(1LL << CMDQ_ENG_DISP_DSI1_CMD));
		break;
	default:
		dev_err(dev, "unknown scenario type %d\n", scn);
		flag = 0LL;
		break;
	}

	return flag;
}
