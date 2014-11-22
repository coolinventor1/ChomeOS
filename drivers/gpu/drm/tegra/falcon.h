/*
 * Copyright (c) 2015, NVIDIA Corporation.  All rights reserved.
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 *
 * This program is distributed in the hope it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef _FALCON_H_
#define _FALCON_H_

#include <linux/types.h>
#include <linux/dma-attrs.h>
#include <linux/firmware.h>
#include <linux/platform_device.h>

struct falcon_ucode_bin_header_v1 {
	u32 bin_magic;		/* 0x10de */
	u32 bin_ver;		/* cya, versioning of bin format (1) */
	u32 bin_size;		/* entire image size including this header */
	u32 os_bin_header_offset;
	u32 os_bin_data_offset;
	u32 os_bin_size;
	u32 fce_bin_header_offset;
	u32 fce_bin_data_offset;
	u32 fce_bin_size;
};

struct falcon_ucode_os_app_v1 {
	u32 offset;
	u32 size;
};

struct falcon_ucode_os_header_v1 {
	u32 os_code_offset;
	u32 os_code_size;
	u32 os_data_offset;
	u32 os_data_size;
	u32 num_apps;
	struct falcon_ucode_os_app_v1 *app_code;
	struct falcon_ucode_os_app_v1 *app_data;
	u32 *os_ovl_offset;
	u32 *os_ovl_size;
};

struct falcon_ucode_fce_header_v1 {
	u32 fce_ucode_offset;
	u32 fce_ucode_buffer_size;
	u32 fce_ucode_size;
};

struct falcon_ucode_v1 {
	struct falcon_ucode_bin_header_v1 *bin_header;
	struct falcon_ucode_os_header_v1  *os_header;
	struct falcon_ucode_fce_header_v1 *fce_header;
};

struct falcon;

struct falcon_ops {
	void *(*alloc)(struct falcon *falcon, size_t size,
		       dma_addr_t *paddr);
	void (*free)(struct falcon *falcon, size_t size,
		     dma_addr_t paddr, void *vaddr);
};

struct falcon {
	/* Set by falcon client */
	struct device *dev;
	void __iomem *regs;
	struct falcon_ops ops;

	/* Internal to falcon client */
	struct {
		u32 bin_data_offset;
		u32 data_offset;
		u32 data_size;
		u32 code_offset;
		u32 code_size;
		u32 size;
	} os, fce;

	dma_addr_t ucode_paddr;
	u32 *ucode_vaddr;
	bool ucode_valid;
	size_t ucode_size;
	bool booted;
};

enum falcon_memory {
	FALCON_MEMORY_IMEM,
	FALCON_MEMORY_DATA,
};

u32 falcon_readl(struct falcon *falcon, u32 offset);
void falcon_writel(struct falcon *falcon, u32 value, u32 offset);
int falcon_read_module_regs(struct falcon *falcon, u32 offset, int count,
			    u32 *values);
int falcon_write_module_regs(struct falcon *falcon, u32 offset, int count,
			     const u32 *values);
int falcon_init(struct falcon *falcon);
void falcon_exit(struct falcon *falcon);
int falcon_boot(struct falcon *falcon, char *ucode_name);
int falcon_power_on(struct falcon *falcon);
int falcon_power_off(struct falcon *falcon);

#endif /* _FALCON_H_ */
