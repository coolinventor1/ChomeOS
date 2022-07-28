/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright © 2020-2022 Intel Corporation
 */

#ifndef __VPU_JSM_MSG_H__
#define __VPU_JSM_MSG_H__

#include "vpu_jsm_api.h"

const char *vpu_jsm_msg_type_to_str(enum vpu_ipc_msg_type type);

int vpu_jsm_register_db(struct vpu_device *vdev, u32 ctx_id, u32 db_id,
			u64 jobq_base, u32 jobq_size);
int vpu_jsm_unregister_db(struct vpu_device *vdev, u32 db_id);
int vpu_jsm_get_heartbeat(struct vpu_device *vdev, u32 engine, u64 *heartbeat);
int vpu_jsm_reset_engine(struct vpu_device *vdev, u32 engine);
int vpu_jsm_preempt_engine(struct vpu_device *vdev, u32 engine, u32 preempt_id);
int vpu_jsm_dyndbg_control(struct vpu_device *vdev, char *command, size_t size);
int vpu_jsm_trace_get_capability(struct vpu_device *vdev, u32 *trace_destination_mask,
				 u64 *trace_hw_component_mask);
int vpu_jsm_trace_set_config(struct vpu_device *vdev, u32 trace_level, u32 trace_destination_mask,
			     u64 trace_hw_component_mask);

#endif
