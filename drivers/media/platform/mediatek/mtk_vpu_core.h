/*
* Copyright (c) 2014 MediaTek Inc.
* Author: Andrew-CT Chen <andrew-ct.chen@mediatek.com>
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

#ifndef _MT_VPU_CORE_H
#define _MT_VPU_CORE_H

#include "mtk_vcodec_drv.h"

enum ipi_id {
	IPI_LOGGER = 0,
	IPI_BUF_FULL,
	IPI_VDEC_H264,
	IPI_VPU_INIT,
	VPU_NR_IPI,
};

typedef void (*ipi_handler_t) (int id,
			       void *data,
			       unsigned int len,
			       void *priv);

int vpu_init(struct mtk_vcodec_dev *dev);

/**
 * vpu_ipi_registration - register a ipi function to receive
 *		ipi interrupt from VPU.
 *
 * @param id:       IPI ID
 * @param handler:  IPI handler
 * @param name:     IPI name
 * @param priv:     private data
 */
int vpu_ipi_registration(enum ipi_id id,
			 ipi_handler_t handler,
			 const char *name,
			 void *priv);

/**
 * vpu_ipi_send - send data to vpu.
 *
 * @param id:       IPI ID
 * @param buf:      the pointer of data
 * @param len:      data length
 * @param wait:     If true, wait (atomically) until
 *			    data have been gotten by Host
 */
int vpu_ipi_send(enum ipi_id id, void *buf,
		 unsigned int len,
		 unsigned int wait);

/* downloading VPU firmware and bootup VPU by other modules */
int vpu_load_firmware(struct mtk_vcodec_dev *dev, int force_load);

/*
 * vpu_mapping_dm_addr - Mapping the VPU's DTCM/DMEM address
 *		to kernel virtual address
 * @dmem_addr:	VPU's DTCM or DMEM address
 *
 * return ERR_PTR(-EINVAL) if mapping failed,
 * otherwise the mapped kernel virtual address
 *
 */
void *vpu_mapping_dm_addr(uintptr_t *dtcm_dmem_addr);

/*
 * vpu_mapping_ext_mem_addr - mapping VPU's extented kernel virtual
 *			memory address to physical address
 * @virt_ext_mem_addr:      the VPU's extented kernel virtual address
 *
 * return ERR_PTR(-EINVAL) if mapping failed,
 * otherwise the mapped physical address.
 */
void *vpu_mapping_ext_mem_addr(uintptr_t *virt_ext_mem_addr);
#endif /* _MT_VPU_CORE_H */
