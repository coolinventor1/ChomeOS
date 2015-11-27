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

#ifndef __CMDQ_SUBSYS_H__
#define __CMDQ_SUBSYS_H__

int32_t cmdq_subsys_base_addr_to_id(uint32_t base_addr);
uint32_t cmdq_subsys_id_to_base_addr(int32_t id);
const char *cmdq_subsys_base_addr_to_grp_name(uint32_t base_addr);

#endif /* __CMDQ_SUBSYS_H__ */
