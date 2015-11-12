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
#include "cmdq_reg.h"
#include "cmdq_subsys.h"

struct reg_def {
	int offset;
	const char *name;
};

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
