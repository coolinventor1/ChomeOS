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

#ifndef __CMDQ_PLATFORM_H__
#define __CMDQ_PLATFORM_H__

#include "cmdq_event.h"
#include "cmdq_def.h"
#include "cmdq_core.h"

/* get lsb for subsys encoding in arg_a (range: 0 - 31) */
const uint32_t cmdq_core_get_subsys_lsb_in_arg_a(void);

/* scenario related functions */
bool cmdq_core_should_enable_prefetch(enum cmdq_scenario scenario);
int cmdq_core_get_thread_index_from_scenario(enum cmdq_scenario scenario);
enum cmdq_hw_thread_priority cmdq_core_priority_from_scenario(enum cmdq_scenario
							      scenario);

/* module related functions */
const char *cmdq_core_module_from_event_id(enum cmdq_event event,
					   uint32_t inst_a, uint32_t inst_b);
const char *cmdq_core_parse_module_from_reg_addr(uint32_t reg_addr);

/* clock related functions */
void cmdq_core_enable_gce_clock_locked_impl(struct cmdq_context *cqctx,
					    bool enable);

/* cmdq_rec related functions */
uint64_t cmdq_rec_flag_from_scenario(struct cmdq_context *cqctx,
				     enum cmdq_scenario scn);

#endif	/* __CMDQ_PLATFORM_H__ */
