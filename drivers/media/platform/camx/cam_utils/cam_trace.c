// SPDX-License-Identifier: GPL-2.0-only
/* Copyright (c) 2017-2018, The Linux Foundation. All rights reserved.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 and
 * only version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 */

#include <linux/kernel.h>

/* Instantiate tracepoints */
#define CREATE_TRACE_POINTS
#include "cam_trace.h"

EXPORT_TRACEPOINT_SYMBOL(cam_apply_req);
EXPORT_TRACEPOINT_SYMBOL(cam_buf_done);
EXPORT_TRACEPOINT_SYMBOL(cam_icp_fw_dbg);
EXPORT_TRACEPOINT_SYMBOL(cam_isp_activated_irq);
EXPORT_TRACEPOINT_SYMBOL(cam_isp_irq_delay_detect);
EXPORT_TRACEPOINT_SYMBOL(cam_context_state);
EXPORT_TRACEPOINT_SYMBOL(cam_req_mgr_apply_request);
EXPORT_TRACEPOINT_SYMBOL(cam_req_mgr_add_req);
EXPORT_TRACEPOINT_SYMBOL(cam_req_mgr_connect_device);
EXPORT_TRACEPOINT_SYMBOL(cam_flush_req);

MODULE_DESCRIPTION("CAMX events");
MODULE_LICENSE("GPL v2");
