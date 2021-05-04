// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2021 MediaTek Inc.
 */

#include "mdw_cmn.h"
//#include "mdw_ap.h"
#include "mdw_import.h"
#ifndef AI_SIM
#include "reviser_export.h"
#include "mnoc_api.h"
#include "apusys_power.h"
#endif

bool mdw_pwr_check(void)
{
#ifndef AI_SIM
	return apusys_power_check();
#else
	return true;
#endif
}

int mdw_rvs_set_ctx(int type, int idx, uint8_t ctx)
{
#ifdef MDW_UP_POC_SUPPORT
	return 0;
#else
	return reviser_set_context(type, idx, ctx);
#endif
}

int mdw_rvs_free_vlm(uint32_t ctx)
{
#ifdef MDW_UP_POC_SUPPORT
	return 0;
#else
	return reviser_free_vlm(ctx);
#endif
}

int mdw_rvs_get_vlm(uint32_t req_size, bool force,
		uint32_t *id, uint32_t *tcm_size)
{
#ifdef MDW_UP_POC_SUPPORT
	return 0;
#else
	return reviser_get_vlm(req_size, force, (unsigned long *)id, tcm_size);
#endif
}

int mdw_rvs_get_vlm_property(uint64_t *start, uint32_t *size)
{
#ifndef AI_SIM
	return reviser_get_resource_vlm((unsigned int *)start,
		(unsigned int *)size);
#else
	return 0;
#endif
}

int mdw_qos_cmd_start(uint64_t cmd_id, uint64_t sc_id,
		int type, int core, uint32_t boost)
{
#ifdef MDW_UP_POC_SUPPORT
#ifndef AI_SIM
	return apu_cmd_qos_start(cmd_id, sc_id, type, core);
#else
	return 0;
#endif
#else
	return apu_cmd_qos_start(cmd_id, sc_id, type, core, boost);
#endif
}

int mdw_qos_cmd_end(uint64_t cmd_id, uint64_t sc_id,
		int type, int core)
{
#ifndef AI_SIM
	return apu_cmd_qos_end(cmd_id, sc_id, type, core);
#else
	return 0;
#endif
}
