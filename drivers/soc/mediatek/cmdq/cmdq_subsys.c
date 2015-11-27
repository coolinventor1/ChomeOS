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

#include <linux/types.h>

struct cmdq_subsys {
	uint32_t	base_addr;
	int32_t		id;
	char		*grp_name;
};

static struct cmdq_subsys g_subsys[] = {
	{0x1400, 1, "MMSYS"},
	{0x1401, 2, "DISP"},
	{0x1402, 3, "DISP"},
};

int32_t cmdq_subsys_base_addr_to_id(uint32_t base_addr)
{
	int i;
	int num = sizeof(g_subsys) / sizeof(g_subsys[0]);
	int32_t id = -1;

	for (i = 0; i < num; ++i) {
		if (g_subsys[i].base_addr == base_addr) {
			id = g_subsys[i].id;
			break;
		}
	}

	return id;
}

uint32_t cmdq_subsys_id_to_base_addr(int32_t id)
{
	int i;
	int num = sizeof(g_subsys) / sizeof(g_subsys[0]);
	uint32_t base_addr = 0;

	for (i = 0; i < num; ++i) {
		if (g_subsys[i].id == id) {
			base_addr = g_subsys[i].base_addr;
			break;
		}
	}

	return base_addr;
}

const char *cmdq_subsys_base_addr_to_grp_name(uint32_t base_addr)
{
	int i;
	int num = sizeof(g_subsys) / sizeof(g_subsys[0]);

	for (i = 0; i < num; ++i) {
		if (g_subsys[i].base_addr == base_addr)
			return g_subsys[i].grp_name;
	}

	return NULL;
}
