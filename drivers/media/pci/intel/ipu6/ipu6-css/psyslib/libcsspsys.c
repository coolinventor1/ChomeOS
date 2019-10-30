/*
 * Copyright (c) 2015--2018 Intel Corporation. All Rights Reserved.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License version
 * 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include <linux/delay.h>
#include <linux/module.h>

#include <uapi/linux/ipu-psys.h>

#include "ipu.h"
#include "ipu-mmu.h"
#include "ipu-psys.h"
#include "ipu-fw-psys.h"
#include "ipu-wrapper.h"
#include "libcsspsys.h"

#include <vied_nci_psys_resource_model.h>
#include <ia_css_psys_device.h>
#include <ipu_device_cell_properties_func.h>
#include <ia_css_psys_program_group_private.h>
#include <ia_css_psys_process_group_cmd_impl.h>
#include <ia_css_psys_process_private_types.h>
#include <regmem_access.h>
#include <vied_nci_tunit_config_dep.h>
#include <vied_nci_tunit_global.h>

int ipu_fw_psys_pg_start(struct ipu_psys_kcmd *kcmd)
{
	return -ia_css_process_group_start((ia_css_process_group_t *)
					   kcmd->kpg->pg);
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_pg_start);

int ipu_fw_psys_pg_disown(struct ipu_psys_kcmd *kcmd)
{
	return -ia_css_process_group_disown((ia_css_process_group_t *)
					    kcmd->kpg->pg);
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_pg_disown);

int ipu_fw_psys_ppg_suspend(struct ipu_psys_kcmd *kcmd)
{
	int rval;

	rval = ia_css_process_group_suspend((ia_css_process_group_t *)
					 kcmd->kpg->pg);
	if (rval) {
		dev_err(&kcmd->fh->psys->adev->dev,
			"failed to suspend kcmd!\n");
		kcmd->pg_user = NULL;
		rval = -EIO;
		/* TODO: need to reset PSYS by power cycling it */
	}
	return rval;
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_ppg_suspend);

int ipu_fw_psys_ppg_resume(struct ipu_psys_kcmd *kcmd)
{
	int rval;

	rval = ia_css_process_group_resume((ia_css_process_group_t *)
					 kcmd->kpg->pg);
	if (rval) {
		dev_err(&kcmd->fh->psys->adev->dev,
			"failed to resume kcmd!\n");
		kcmd->pg_user = NULL;
		rval = -EIO;
		/* TODO: need to reset PSYS by power cycling it */
	}
	return rval;
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_ppg_resume);

int ipu_fw_psys_pg_abort(struct ipu_psys_kcmd *kcmd)
{
	int rval;

	rval = ia_css_process_group_stop((ia_css_process_group_t *)
					 kcmd->kpg->pg);
	if (rval) {
		dev_err(&kcmd->fh->psys->adev->dev,
			"failed to abort kcmd!\n");
		kcmd->pg_user = NULL;
		rval = -EIO;
		/* TODO: need to reset PSYS by power cycling it */
	}
	return rval;
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_pg_abort);

int ipu_fw_psys_pg_submit(struct ipu_psys_kcmd *kcmd)
{
	return -ia_css_process_group_submit((ia_css_process_group_t *)
					    kcmd->kpg->pg);
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_pg_submit);

static void *syscom_buffer;
static struct ia_css_syscom_config *syscom_config;
static struct ia_css_psys_server_init *server_init;

int ipu_fw_psys_rcv_event(struct ipu_psys *psys,
	struct ipu_fw_psys_event *event)
{
	return ia_css_psys_event_queue_receive(psys_syscom,
		IA_CSS_PSYS_EVENT_QUEUE_MAIN_ID,
		(struct ia_css_psys_event_s *)event);
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_rcv_event);

int ipu_fw_psys_terminal_set(struct ipu_fw_psys_terminal *terminal,
				       int terminal_idx,
				       struct ipu_psys_kcmd *kcmd,
				       u32 buffer,
				       unsigned	size)
{
	ia_css_terminal_type_t type;
	u32 buffer_state;

	type = ia_css_terminal_get_type((ia_css_terminal_t *)terminal);

	switch (type) {
	case IA_CSS_TERMINAL_TYPE_PARAM_CACHED_IN:
	case IA_CSS_TERMINAL_TYPE_PARAM_CACHED_OUT:
	case IA_CSS_TERMINAL_TYPE_PARAM_SPATIAL_IN:
	case IA_CSS_TERMINAL_TYPE_PARAM_SPATIAL_OUT:
	case IA_CSS_TERMINAL_TYPE_PARAM_SLICED_IN:
	case IA_CSS_TERMINAL_TYPE_PARAM_SLICED_OUT:
	case IA_CSS_TERMINAL_TYPE_PROGRAM:
	case IA_CSS_TERMINAL_TYPE_PROGRAM_CONTROL_INIT:
		buffer_state = IA_CSS_BUFFER_UNDEFINED;
		break;
	case IA_CSS_TERMINAL_TYPE_PARAM_STREAM:
	case IA_CSS_TERMINAL_TYPE_DATA_IN:
	case IA_CSS_TERMINAL_TYPE_STATE_IN:
		buffer_state = IA_CSS_BUFFER_FULL;
		break;
	case IA_CSS_TERMINAL_TYPE_DATA_OUT:
	case IA_CSS_TERMINAL_TYPE_STATE_OUT:
		buffer_state = IA_CSS_BUFFER_EMPTY;
		break;
	default:
		dev_err(&kcmd->fh->psys->adev->dev,
			"unknown terminal type: 0x%x\n", type);
		return -EAGAIN;
	}

	if (type == IA_CSS_TERMINAL_TYPE_DATA_IN ||
	    type == IA_CSS_TERMINAL_TYPE_DATA_OUT) {
		ia_css_frame_t *frame;

		if (ia_css_data_terminal_set_connection_type(
			    (ia_css_data_terminal_t *)terminal,
			    IA_CSS_CONNECTION_MEMORY))
			return -EIO;
		frame = ia_css_data_terminal_get_frame(
			(ia_css_data_terminal_t *)terminal);
		if (!frame)
			return -EIO;

		if (ia_css_frame_set_data_bytes(frame, size))
			return -EIO;
	}

	return -ia_css_process_group_attach_buffer(
		(ia_css_process_group_t *)kcmd->kpg->pg, buffer,
		buffer_state, terminal_idx);
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_terminal_set);

void ipu_fw_psys_pg_dump(struct ipu_psys *psys,
				   struct ipu_psys_kcmd *kcmd,
				   const char *note)
{
	ia_css_process_group_t *pg = (ia_css_process_group_t *)kcmd->kpg->pg;
	ia_css_program_group_ID_t pgid =
		ia_css_process_group_get_program_group_ID(pg);
	uint8_t processes = ia_css_process_group_get_process_count(
		(ia_css_process_group_t *)kcmd->kpg->pg);
	unsigned int p;

	dev_dbg(&psys->adev->dev, "%s %s pgid %i processes %i\n",
		__func__, note, pgid, processes);
	for (p = 0; p < processes; p++) {
		ia_css_process_t *process =
			ia_css_process_group_get_process(pg, p);

		dev_dbg(&psys->adev->dev,
			"%s pgid %i process %i cell %d dev_chn: 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x, dfm 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x, ext_mem_offset 0x%x 0x%x 0x%x\n",
			__func__, pgid, p,
			process->cells[0],
			ia_css_process_get_dev_chn(process, 0),
			ia_css_process_get_dev_chn(process, 1),
			ia_css_process_get_dev_chn(process, 2),
			ia_css_process_get_dev_chn(process, 3),
			ia_css_process_get_dev_chn(process, 4),
			ia_css_process_get_dev_chn(process, 5),
			ia_css_process_get_dev_chn(process, 6),
			ia_css_process_get_dfm_port_bitmap(process, 0),
			ia_css_process_get_dfm_port_bitmap(process, 1),
			ia_css_process_get_dfm_port_bitmap(process, 2),
			ia_css_process_get_dfm_port_bitmap(process, 3),
			ia_css_process_get_dfm_port_bitmap(process, 4),
			ia_css_process_get_dfm_port_bitmap(process, 5),
			ia_css_process_get_ext_mem_offset(process, 0),
			ia_css_process_get_ext_mem_offset(process, 1),
			ia_css_process_get_ext_mem_offset(process, 2));
	}
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_pg_dump);

int ipu_fw_psys_pg_get_id(struct ipu_psys_kcmd *kcmd)
{
	return ia_css_process_group_get_program_group_ID(
		(ia_css_process_group_t *)kcmd->kpg->pg);
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_pg_get_id);

int ipu_fw_psys_pg_get_terminal_count(struct ipu_psys_kcmd *kcmd)
{
	return ia_css_process_group_get_terminal_count(
		(ia_css_process_group_t *)kcmd->kpg->pg);
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_pg_get_terminal_count);

int ipu_fw_psys_pg_get_size(struct ipu_psys_kcmd *kcmd)
{
	return ia_css_process_group_get_size((ia_css_process_group_t *)
					     kcmd->kpg->pg);
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_pg_get_size);

int ipu_fw_psys_pg_set_ipu_vaddress(struct ipu_psys_kcmd *kcmd,
				       dma_addr_t vaddress)
{
	return ia_css_process_group_set_ipu_vaddress((ia_css_process_group_t *)
						     kcmd->kpg->pg, vaddress);
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_pg_set_ipu_vaddress);

int ipu_fw_psys_pg_load_cycles(struct ipu_psys_kcmd *kcmd)
{
	return ia_css_process_group_get_pg_load_cycles(
		(ia_css_process_group_t *)kcmd->kpg->pg);
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_pg_load_cycles);

int ipu_fw_psys_pg_init_cycles(struct ipu_psys_kcmd *kcmd)
{
	return ia_css_process_group_get_pg_init_cycles(
		(ia_css_process_group_t *)kcmd->kpg->pg);
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_pg_init_cycles);

int ipu_fw_psys_pg_processing_cycles(struct ipu_psys_kcmd *kcmd)
{
	return ia_css_process_group_get_pg_processing_cycles(
		(ia_css_process_group_t *)kcmd->kpg->pg);
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_pg_processing_cycles);

int ipu_fw_psys_pg_server_init_cycles(struct ipu_psys_kcmd *kcmd)
{
	return ia_css_process_group_get_psys_server_init_cycles(
		(ia_css_process_group_t *)kcmd->kpg->pg);
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_pg_server_init_cycles);

int ipu_fw_psys_pg_next_frame_init_cycles(struct ipu_psys_kcmd *kcmd)
{
	return ia_css_process_group_get_pg_next_frame_init_cycles(
		(ia_css_process_group_t *)kcmd->kpg->pg);
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_pg_next_frame_init_cycles);

int ipu_fw_psys_pg_complete_cycles(struct ipu_psys_kcmd *kcmd)
{
	return ia_css_process_group_get_pg_complete_cycles(
		(ia_css_process_group_t *)kcmd->kpg->pg);
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_pg_complete_cycles);

struct ipu_fw_psys_terminal *
ipu_fw_psys_pg_get_terminal(struct ipu_psys_kcmd *kcmd, int index)
{
	return (struct ipu_fw_psys_terminal *)ia_css_process_group_get_terminal(
			(ia_css_process_group_t *)kcmd->kpg->pg, index);
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_pg_get_terminal);

void ipu_fw_psys_pg_set_token(struct ipu_psys_kcmd *kcmd, u64 token)
{
	ia_css_process_group_set_token((ia_css_process_group_t *)kcmd->kpg->pg,
				       token);
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_pg_set_token);

u64 ipu_fw_psys_pg_get_token(struct ipu_psys_kcmd *kcmd)
{
	return ia_css_process_group_get_token(
		(ia_css_process_group_t *)kcmd->kpg->pg);
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_pg_get_token);

int ipu_fw_psys_ppg_set_buffer_set(struct ipu_psys_kcmd *kcmd,
				    struct ipu_fw_psys_terminal *terminal,
				    int terminal_idx,
				    u32 buffer)
{
	struct ipu_fw_psys_buffer_set *buf_set = kcmd->kbuf_set->buf_set;
	ia_css_terminal_type_t type;
	u32 buffer_state;

	type = ia_css_terminal_get_type((ia_css_terminal_t *)terminal);

	switch (type) {
	case IA_CSS_TERMINAL_TYPE_PARAM_CACHED_IN:
	case IA_CSS_TERMINAL_TYPE_PARAM_CACHED_OUT:
	case IA_CSS_TERMINAL_TYPE_PARAM_SPATIAL_IN:
	case IA_CSS_TERMINAL_TYPE_PARAM_SPATIAL_OUT:
	case IA_CSS_TERMINAL_TYPE_PARAM_SLICED_IN:
	case IA_CSS_TERMINAL_TYPE_PARAM_SLICED_OUT:
	case IA_CSS_TERMINAL_TYPE_PROGRAM:
	case IA_CSS_TERMINAL_TYPE_PROGRAM_CONTROL_INIT:
		buffer_state = IA_CSS_BUFFER_UNDEFINED;
		break;
	case IA_CSS_TERMINAL_TYPE_PARAM_STREAM:
	case IA_CSS_TERMINAL_TYPE_DATA_IN:
	case IA_CSS_TERMINAL_TYPE_STATE_IN:
		buffer_state = IA_CSS_BUFFER_FULL;
		break;
	case IA_CSS_TERMINAL_TYPE_DATA_OUT:
	case IA_CSS_TERMINAL_TYPE_STATE_OUT:
		buffer_state = IA_CSS_BUFFER_EMPTY;
		break;
	default:
		dev_err(&kcmd->fh->psys->adev->dev,
			"unknown terminal type: 0x%x\n", type);
		return -EAGAIN;
	}

	if (ia_css_buffer_set_set_buffer((ia_css_buffer_set_t *)buf_set,
		terminal_idx, buffer))
		return -EIO;

	if (type == IA_CSS_TERMINAL_TYPE_DATA_IN ||
	    type == IA_CSS_TERMINAL_TYPE_DATA_OUT) {
		ia_css_frame_t *frame;

		frame = ia_css_data_terminal_get_frame(
			(ia_css_data_terminal_t *)terminal);
		if (!frame)
			return -EIO;

		if (ia_css_frame_set_buffer_state(frame, buffer_state))
			return -EIO;
	}
	return 0;
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_ppg_set_buffer_set);

size_t ipu_fw_psys_ppg_get_buffer_set_size(
	struct ipu_psys_kcmd *kcmd)
{
	return ia_css_sizeof_buffer_set(
		(ia_css_process_group_t *)kcmd->kpg->pg);
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_ppg_get_buffer_set_size);

int ipu_fw_psys_ppg_buffer_set_vaddress(
	struct ipu_fw_psys_buffer_set *buf_set, u32 vaddress)
{
	return ia_css_buffer_set_set_ipu_address((ia_css_buffer_set_t *)buf_set,
					     vaddress);
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_ppg_buffer_set_vaddress);

int ipu_fw_psys_ppg_buffer_set_set_kernel_enable_bitmap(
	struct ipu_fw_psys_buffer_set *buf_set, u32 *kernel_enable_bitmap)
{
	ia_css_kernel_bitmap_t bit_map;

	memcpy(&bit_map, (u8 *)kernel_enable_bitmap,
		sizeof(ia_css_kernel_bitmap_t));
	return ia_css_buffer_set_set_kernel_enable_bitmap((ia_css_buffer_set_t *)buf_set,
		bit_map);
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_ppg_buffer_set_set_kernel_enable_bitmap);

struct ipu_fw_psys_buffer_set *ipu_fw_psys_ppg_create_buffer_set(
	struct ipu_psys_kcmd *kcmd, void *kaddr, u32 frame_counter)
{
	return (struct ipu_fw_psys_buffer_set *)ia_css_buffer_set_create(kaddr,
		(ia_css_process_group_t *)kcmd->kpg->pg, frame_counter);
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_ppg_create_buffer_set);

int ipu_fw_psys_ppg_enqueue_bufs(
	struct ipu_psys_kcmd *kcmd, unsigned int queue_offset)
{
	bool can_enqueue = false;

	can_enqueue = ia_css_can_enqueue_buffer_set((ia_css_process_group_t *)
			kcmd->kpg->pg,
			(ia_css_buffer_set_t *)kcmd->kbuf_set->buf_set);
	if (!can_enqueue) {
		dev_err(&kcmd->fh->psys->adev->dev,
			"Could not enqueue buffer set\n");
		return -EINVAL;
	}
	return -ia_css_enqueue_buffer_set(
		(ia_css_process_group_t *)kcmd->kpg->pg,
		(ia_css_buffer_set_t *)kcmd->kbuf_set->buf_set,
		queue_offset);
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_ppg_enqueue_bufs);

u8 ipu_fw_psys_ppg_get_base_queue_id(struct ipu_psys_kcmd *kcmd)
{
	return ia_css_process_group_get_base_queue_id(
			(ia_css_process_group_t *)kcmd->kpg->pg);
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_ppg_get_base_queue_id);

void ipu_fw_psys_ppg_set_base_queue_id(struct ipu_psys_kcmd *kcmd, u8 queue_id)
{
	ia_css_process_group_set_base_queue_id(
			(ia_css_process_group_t *)kcmd->kpg->pg, queue_id);
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_ppg_set_base_queue_id);

int ipu_fw_psys_pg_get_protocol(
	struct ipu_psys_kcmd *kcmd)
{
	return ia_css_process_group_get_protocol_version(
		(ia_css_process_group_t *)kcmd->kpg->pg);
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_pg_get_protocol);

int ipu_fw_psys_open(struct ipu_psys *psys)
{
	bool opened;
	int retry = IPU_PSYS_OPEN_RETRY;

	ipu_wrapper_init(BUTTRESS_MMID, &psys->adev->dev,
				psys->adev->isp->base);

	ipu_wrapper_init(PSYS_MMID, &psys->adev->dev,
				psys->pdata->base);

	server_init->icache_prefetch_sp = psys->icache_prefetch_sp;
	server_init->icache_prefetch_isp = psys->icache_prefetch_isp;

	/*
	 * Disable tunit configuration by FW.
	 * This feature is used to configure tunit in secure mode.
	 */
	regmem_store_32(syscom_config->dmem_addr, TUNIT_CFG_DWR_REG,
			TUNIT_MAGIC_PATTERN, syscom_config->ssid);
	psys_syscom = ia_css_psys_open(syscom_buffer, syscom_config);
	if (!psys_syscom) {
		dev_err(&psys->adev->dev,
			"psys library open failed\n");
		return -ENODEV;
	}
	do {
		opened = ia_css_psys_open_is_ready(psys_syscom);
		if (opened)
			break;
		usleep_range(IPU_PSYS_OPEN_TIMEOUT_US,
			     IPU_PSYS_OPEN_TIMEOUT_US + 10);
		retry--;
	} while (retry > 0);

	if (!retry && !opened) {
		dev_err(&psys->adev->dev,
			"psys library open ready failed\n");
		ia_css_psys_close(psys_syscom);
		ia_css_psys_release(psys_syscom, 1);
		psys_syscom = NULL;
		return -ENODEV;
	}

	return 0;
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_open);

int ipu_fw_psys_close(struct ipu_psys *psys)
{
	int rval;
	unsigned int retry = IPU_PSYS_CLOSE_TIMEOUT;

	if (!psys_syscom)
		return 0;

	if (ia_css_psys_close(psys_syscom)) {
		dev_err(&psys->adev->dev,
			"psys library close ready failed\n");
		return 0;
	}

	do {
		rval = ia_css_psys_release(psys_syscom, 0);
		if (rval && rval != -EBUSY) {
			dev_dbg(&psys->adev->dev, "psys library release failed\n");
			break;
		}
		usleep_range(IPU_PSYS_CLOSE_TIMEOUT_US,
			     IPU_PSYS_CLOSE_TIMEOUT_US + 10);
	} while (rval && --retry);

	psys_syscom = NULL;

	return 0;
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_close);


static const struct ipu_fw_resource_definitions default_defs = {
	.cells = (u8 *)vied_nci_cell_type,
	.num_cells = VIED_NCI_N_CELL_ID,
	.num_cells_type = VIED_NCI_N_CELL_TYPE_ID,
	.dev_channels = vied_nci_dev_chn_size,
	.num_dev_channels = VIED_NCI_N_DEV_CHN_ID,

	.num_ext_mem_types = VIED_NCI_N_DATA_MEM_TYPE_ID,
	.num_ext_mem_ids = VIED_NCI_N_MEM_ID,
	.ext_mem_ids = vied_nci_mem_size,

	.num_dfm_ids = VIED_NCI_N_DEV_DFM_ID,
	.dfms = vied_nci_dfm_port_size,

	.cell_mem_row = VIED_NCI_N_MEM_TYPE_ID,
	.cell_mem = (u8 *)vied_nci_cell_mem,
};

const struct ipu_fw_resource_definitions *res_defs = &default_defs;
EXPORT_SYMBOL_GPL(res_defs);

int ipu_fw_psys_set_process_cell_id(struct ipu_fw_psys_process *ptr, u8 index,
				    u8 value)
{
	return ia_css_process_set_cell((ia_css_process_t *)ptr,
				       (vied_nci_cell_ID_t)value);
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_set_process_cell_id);

u8 ipu_fw_psys_get_process_cell_id(struct ipu_fw_psys_process *ptr, u8 index)
{
	return ia_css_process_get_cell((ia_css_process_t *)ptr);
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_get_process_cell_id);

int ipu_fw_psys_clear_process_cell(struct ipu_fw_psys_process *ptr)
{
	return ia_css_process_clear_cell((ia_css_process_t *)ptr);
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_clear_process_cell);

int ipu_fw_psys_set_process_dev_chn_offset(struct ipu_fw_psys_process *ptr,
					   u16 offset, u16 value)
{
	return ia_css_process_set_dev_chn((ia_css_process_t *)ptr,
					  (vied_nci_dev_chn_ID_t)offset,
					  (vied_nci_resource_size_t)value);
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_set_process_dev_chn_offset);

int ipu_fw_psys_set_process_dfm_port_bitmap(struct ipu_fw_psys_process *ptr,
					    u16 id, u32 bitmap, u32 active_bitmap)
{
	int ret;

	ret = ia_css_process_set_dfm_port_bitmap((ia_css_process_t *)ptr,
						 (vied_nci_dev_dfm_id_t)id, bitmap);
	if (ret)
		return ret;
	return ia_css_process_set_dfm_active_port_bitmap(
				(ia_css_process_t *)ptr,
				(vied_nci_dev_dfm_id_t)id,
				active_bitmap);
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_set_process_dfm_port_bitmap);

int ipu_fw_psys_set_process_ext_mem(struct ipu_fw_psys_process *ptr,
				    u16 type_id, u16 mem_id, u16 offset)
{
	return ia_css_process_set_ext_mem((ia_css_process_t *)ptr, mem_id, offset);
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_set_process_ext_mem);

int ipu_fw_psys_get_program_manifest_by_process(
	struct ipu_fw_generic_program_manifest *gen_pm,
	const struct ipu_fw_psys_program_group_manifest *pg_manifest,
	struct ipu_fw_psys_process *process)
{
	ia_css_program_manifest_t *pm;
	unsigned int prog_idx = ia_css_process_get_program_idx((const ia_css_process_t *)process);
	ia_css_program_manifest_ext_t *manifest_ext;

	pm = ia_css_program_group_manifest_get_prgrm_mnfst(
			(const ia_css_program_group_manifest_t *)
			pg_manifest, prog_idx);
	if (!pm) {
		dev_err(NULL, "error no pm\n");
		return -ENOENT;
	}

	manifest_ext = ia_css_program_manifest_get_extension(pm);
	if (manifest_ext) {
		gen_pm->dev_chn_size = (u16 *)manifest_ext->dev_chn_size;
		gen_pm->dev_chn_offset = (u16 *)manifest_ext->dev_chn_offset;
		gen_pm->ext_mem_size = (u16 *)manifest_ext->ext_mem_size;
		gen_pm->ext_mem_offset = (u16 *)manifest_ext->ext_mem_offset;
		gen_pm->is_dfm_relocatable = manifest_ext->is_dfm_relocatable;
		gen_pm->dfm_port_bitmap = (u32 *)manifest_ext->dfm_port_bitmap;
		gen_pm->dfm_active_port_bitmap = (u32 *)manifest_ext->dfm_active_port_bitmap;
	}
	memcpy(gen_pm->cells, pm->cells, sizeof(pm->cells));
	gen_pm->cell_id = pm->cells[0];
	gen_pm->cell_type_id = pm->cell_type_id;
	dev_dbg(NULL, "cells %d, cell_type_id %d\n",
		pm->cells[0], pm->cell_type_id);
	return 0;
}
EXPORT_SYMBOL_GPL(ipu_fw_psys_get_program_manifest_by_process);

static int __init libcsspsys2600_init(void)
{
	int rval;

	syscom_buffer = kzalloc(ia_css_sizeof_psys(NULL), GFP_KERNEL);
	if (!syscom_buffer)
		return -ENOMEM;

	syscom_config = kzalloc(sizeof(struct ia_css_syscom_config),
				GFP_KERNEL);
	if (!syscom_config) {
		rval = -ENOMEM;
		goto out_syscom_buffer_free;
	}

	server_init = kzalloc(sizeof(struct ia_css_psys_server_init),
			      GFP_KERNEL);
	if (!server_init) {
		rval = -ENOMEM;
		goto out_syscom_config_free;
	}

	server_init->ddr_pkg_dir_address = 0;
	server_init->host_ddr_pkg_dir = 0;
	server_init->pkg_dir_size = 0;

	*syscom_config = *ia_css_psys_specify();
	syscom_config->specific_addr = server_init;
	syscom_config->specific_size = sizeof(struct ia_css_psys_server_init);
	syscom_config->ssid = PSYS_SSID;
	syscom_config->mmid = PSYS_MMID;
	syscom_config->regs_addr = ipu_device_cell_memory_address(SPC0,
					IPU_DEVICE_SP2600_CONTROL_REGS);
	syscom_config->dmem_addr = ipu_device_cell_memory_address(SPC0,
					IPU_DEVICE_SP2600_CONTROL_DMEM);

	return 0;

out_syscom_config_free:
	kfree(syscom_config);
out_syscom_buffer_free:
	kfree(syscom_buffer);

	return rval;
}

static void __exit libcsspsys2600_exit(void)
{
	kfree(syscom_buffer);
	kfree(syscom_config);
	kfree(server_init);
}

module_init(libcsspsys2600_init);
module_exit(libcsspsys2600_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Intel ipu psys css library");
