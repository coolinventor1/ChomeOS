// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright © 2020-2022 Intel Corporation
 */

#include "vpu_drv.h"
#include "vpu_ipc.h"
#include "vpu_jsm_msg.h"

const char *vpu_jsm_msg_type_to_str(enum vpu_ipc_msg_type type)
{
	switch (type) {
	case VPU_JSM_MSG_ENGINE_RESET:
		return "VPU_JSM_MSG_ENGINE_RESET";
	case VPU_JSM_MSG_ENGINE_PREEMPT:
		return "VPU_JSM_MSG_ENGINE_PREEMPT";
	case VPU_JSM_MSG_REGISTER_DB:
		return "VPU_JSM_MSG_REGISTER_DB";
	case VPU_JSM_MSG_UNREGISTER_DB:
		return "VPU_JSM_MSG_UNREGISTER_DB";
	case VPU_JSM_MSG_QUERY_ENGINE_HB:
		return "VPU_JSM_MSG_QUERY_ENGINE_HB";
	case VPU_JSM_MSG_TRACE_SET_CONFIG:
		return "VPU_JSM_MSG_TRACE_SET_CONFIG";
	case VPU_JSM_MSG_TRACE_GET_CONFIG:
		return "VPU_JSM_MSG_TRACE_GET_CONFIG";
	case VPU_JSM_MSG_TRACE_GET_CAPABILITY:
		return "VPU_JSM_MSG_TRACE_GET_CAPABILITY";
	case VPU_JSM_MSG_BLOB_DEINIT:
		return "VPU_JSM_MSG_BLOB_DEINIT";
	case VPU_JSM_MSG_DYNDBG_CONTROL:
		return "VPU_JSM_MSG_DYNDBG_CONTROL";
	case VPU_JSM_MSG_JOB_DONE:
		return "VPU_JSM_MSG_JOB_DONE";
	case VPU_JSM_MSG_ENGINE_RESET_DONE:
		return "VPU_JSM_MSG_ENGINE_RESET_DONE";
	case VPU_JSM_MSG_ENGINE_PREEMPT_DONE:
		return "VPU_JSM_MSG_ENGINE_PREEMPT_DONE";
	case VPU_JSM_MSG_REGISTER_DB_DONE:
		return "VPU_JSM_MSG_REGISTER_DB_DONE";
	case VPU_JSM_MSG_UNREGISTER_DB_DONE:
		return "VPU_JSM_MSG_UNREGISTER_DB_DONE";
	case VPU_JSM_MSG_QUERY_ENGINE_HB_DONE:
		return "VPU_JSM_MSG_QUERY_ENGINE_HB_DONE";
	case VPU_JSM_MSG_TRACE_SET_CONFIG_RSP:
		return "VPU_JSM_MSG_TRACE_SET_CONFIG_RSP";
	case VPU_JSM_MSG_TRACE_GET_CONFIG_RSP:
		return "VPU_JSM_MSG_TRACE_GET_CONFIG_RSP";
	case VPU_JSM_MSG_TRACE_GET_CAPABILITY_RSP:
		return "VPU_JSM_MSG_TRACE_GET_CAPABILITY_RSP";
	case VPU_JSM_MSG_BLOB_DEINIT_DONE:
		return "VPU_JSM_MSG_BLOB_DEINIT_DONE";
	case VPU_JSM_MSG_DYNDBG_CONTROL_RSP:
		return "VPU_JSM_MSG_DYNDBG_CONTROL_RSP";
	default:
		return "Unknown JSM message type";
	}
}

int vpu_jsm_register_db(struct vpu_device *vdev, u32 ctx_id, u32 db_id,
			u64 jobq_base, u32 jobq_size)
{
	struct vpu_jsm_msg req = { .type = VPU_JSM_MSG_REGISTER_DB };
	struct vpu_jsm_msg resp;
	int ret = 0;

	req.payload.register_db.db_idx = db_id;
	req.payload.register_db.jobq_base = jobq_base;
	req.payload.register_db.jobq_size = jobq_size;
	req.payload.register_db.host_ssid = ctx_id;

	ret = vpu_ipc_send_receive(vdev, &req, VPU_JSM_MSG_REGISTER_DB_DONE, &resp,
				   VPU_IPC_CHAN_ASYNC_CMD, vdev->timeout.jsm);
	if (ret) {
		vpu_err(vdev, "Failed to register doorbell %d: %d\n", db_id, ret);
		return ret;
	}

	vpu_dbg(JSM, "Doorbell %d registered to context %d\n", db_id, ctx_id);

	return 0;
}

int vpu_jsm_unregister_db(struct vpu_device *vdev, u32 db_id)
{
	struct vpu_jsm_msg req = { .type = VPU_JSM_MSG_UNREGISTER_DB };
	struct vpu_jsm_msg resp;
	int ret = 0;

	req.payload.unregister_db.db_idx = db_id;

	ret = vpu_ipc_send_receive(vdev, &req, VPU_JSM_MSG_UNREGISTER_DB_DONE, &resp,
				   VPU_IPC_CHAN_ASYNC_CMD, vdev->timeout.jsm);
	if (ret) {
		vpu_warn(vdev, "Failed to unregister doorbell %d: %d\n", db_id, ret);
		return ret;
	}

	vpu_dbg(JSM, "Doorbell %d unregistered\n", db_id);

	return 0;
}

int vpu_jsm_get_heartbeat(struct vpu_device *vdev, u32 engine, u64 *heartbeat)
{
	struct vpu_jsm_msg req = { .type = VPU_JSM_MSG_QUERY_ENGINE_HB };
	struct vpu_jsm_msg resp;
	int ret;

	if (engine > VPU_ENGINE_COPY)
		return -EINVAL;

	req.payload.query_engine_hb.engine_idx = engine;

	ret = vpu_ipc_send_receive(vdev, &req, VPU_JSM_MSG_QUERY_ENGINE_HB_DONE, &resp,
				   VPU_IPC_CHAN_ASYNC_CMD, vdev->timeout.jsm);
	if (ret) {
		vpu_err(vdev, "Failed to get heartbeat from engine %d: %d\n", engine, ret);
		goto rpm_put;
	}

	*heartbeat = resp.payload.query_engine_hb_done.heartbeat;
rpm_put:
	return ret;
}

int vpu_jsm_reset_engine(struct vpu_device *vdev, u32 engine)
{
	struct vpu_jsm_msg req = { .type = VPU_JSM_MSG_ENGINE_RESET };
	struct vpu_jsm_msg resp;
	int ret;

	if (engine > VPU_ENGINE_COPY)
		return -EINVAL;

	req.payload.engine_reset.engine_idx = engine;

	ret = vpu_ipc_send_receive(vdev, &req, VPU_JSM_MSG_ENGINE_RESET_DONE, &resp,
				   VPU_IPC_CHAN_ASYNC_CMD, vdev->timeout.jsm);
	if (ret)
		vpu_err(vdev, "Failed to reset engine %d: %d\n", engine, ret);

	return ret;
}

int vpu_jsm_preempt_engine(struct vpu_device *vdev, u32 engine, u32 preempt_id)
{
	struct vpu_jsm_msg req = { .type = VPU_JSM_MSG_ENGINE_PREEMPT };
	struct vpu_jsm_msg resp;
	int ret;

	if (engine > VPU_ENGINE_COPY)
		return -EINVAL;

	req.payload.engine_preempt.engine_idx = engine;
	req.payload.engine_preempt.preempt_id = preempt_id;

	ret = vpu_ipc_send_receive(vdev, &req, VPU_JSM_MSG_ENGINE_PREEMPT_DONE, &resp,
				   VPU_IPC_CHAN_ASYNC_CMD, vdev->timeout.jsm);
	if (ret)
		vpu_err(vdev, "Failed to preempt engine %d: %d\n", engine, ret);

	return ret;
}

int vpu_jsm_dyndbg_control(struct vpu_device *vdev, char *command, size_t size)
{
	struct vpu_jsm_msg req = { .type = VPU_JSM_MSG_DYNDBG_CONTROL };
	struct vpu_jsm_msg resp;
	int ret;

	if (!strncpy(req.payload.dyndbg_control.dyndbg_cmd, command, VPU_DYNDBG_CMD_MAX_LEN - 1))
		return -ENOMEM;

	ret = vpu_ipc_send_receive(vdev, &req, VPU_JSM_MSG_DYNDBG_CONTROL_RSP, &resp,
				   VPU_IPC_CHAN_ASYNC_CMD, vdev->timeout.jsm);
	if (ret)
		vpu_warn(vdev, "Failed to send command \"%s\": ret %d\n", command, ret);

	return ret;
}

int vpu_jsm_trace_get_capability(struct vpu_device *vdev, u32 *trace_destination_mask,
				 u64 *trace_hw_component_mask)
{
	struct vpu_jsm_msg req = { .type = VPU_JSM_MSG_TRACE_GET_CAPABILITY };
	struct vpu_jsm_msg resp;
	int ret;

	ret = vpu_ipc_send_receive(vdev, &req, VPU_JSM_MSG_TRACE_GET_CAPABILITY_RSP, &resp,
				   VPU_IPC_CHAN_ASYNC_CMD, vdev->timeout.jsm);
	if (ret) {
		vpu_warn(vdev, "Failed to get trace capability: %d\n", ret);
		return ret;
	}

	*trace_destination_mask = resp.payload.trace_capability.trace_destination_mask;
	*trace_hw_component_mask = resp.payload.trace_capability.trace_hw_component_mask;

	return ret;
}

int vpu_jsm_trace_set_config(struct vpu_device *vdev, u32 trace_level, u32 trace_destination_mask,
			     u64 trace_hw_component_mask)
{
	struct vpu_jsm_msg req = { .type = VPU_JSM_MSG_TRACE_SET_CONFIG };
	struct vpu_jsm_msg resp;
	int ret;

	req.payload.trace_config.trace_level = trace_level;
	req.payload.trace_config.trace_destination_mask = trace_destination_mask;
	req.payload.trace_config.trace_hw_component_mask = trace_hw_component_mask;

	ret = vpu_ipc_send_receive(vdev, &req, VPU_JSM_MSG_TRACE_SET_CONFIG_RSP, &resp,
				   VPU_IPC_CHAN_ASYNC_CMD, vdev->timeout.jsm);
	if (ret)
		vpu_warn(vdev, "Failed to set config: %d\n", ret);

	return ret;
}
