
// SPDX-License-Identifier: MIT
/*
 * Copyright (C) 2019 Google, Inc.
 *
 * Authors:
 * Sean Paul <seanpaul@chromium.org>
 */

#ifndef DPU_HDCP_H_
#define DPU_HDCP_H_

struct dpu_hdcp;

struct drm_connector;

struct dpu_hdcp *dpu_hdcp_init(struct drm_connector *connector);
void dpu_hdcp_enable(struct dpu_hdcp *hdcp);
void dpu_hdcp_cleanup(struct dpu_hdcp *hdcp);

#endif