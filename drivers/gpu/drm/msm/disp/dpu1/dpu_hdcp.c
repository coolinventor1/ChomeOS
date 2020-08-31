// SPDX-License-Identifier: MIT
/*
 * Copyright (C) 2019 Google, Inc.
 *
 * Authors:
 * Sean Paul <seanpaul@chromium.org>
 */

#include "dpu_hdcp.h"

#include <drm/drm_connector.h>
#include <drm/drm_device.h>
#include <drm/drm_hdcp.h>
#include <drm/drm_print.h>

#include <linux/slab.h>

struct dpu_hdcp {
};

void dpu_hdcp_enable(struct dpu_hdcp *hdcp)
{
}

struct dpu_hdcp *dpu_hdcp_init(struct drm_connector *connector)
{
	struct dpu_hdcp *dpu_hdcp;
	int ret;

	dpu_hdcp = kzalloc(sizeof(*dpu_hdcp), GFP_KERNEL);
	if (!dpu_hdcp)
		return ERR_PTR(-ENOMEM);

	ret = drm_connector_attach_content_protection_property(connector, false);
	if (ret) {
		drm_err(connector->dev,
			"Failed to attach content protection prop %d\n", ret);
		kfree(dpu_hdcp);
		return ERR_PTR(ret);
	}

	return dpu_hdcp;
}

void dpu_hdcp_cleanup(struct dpu_hdcp *hdcp)
{
	kfree(hdcp);
}