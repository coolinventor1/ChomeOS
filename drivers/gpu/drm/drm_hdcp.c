// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (C) 2019 Intel Corporation.
 *
 * Authors:
 * Ramalingam C <ramalingam.c@intel.com>
 */

#include <linux/delay.h>
#include <linux/device.h>
#include <linux/err.h>
#include <linux/gfp.h>
#include <linux/export.h>
#include <linux/slab.h>
#include <linux/firmware.h>

#include <drm/drm_atomic.h>
#include <drm/drm_connector.h>
#include <drm/drm_hdcp.h>
#include <drm/drm_sysfs.h>
#include <drm/drm_print.h>
#include <drm/drm_device.h>
#include <drm/drm_property.h>
#include <drm/drm_mode_object.h>

#include "drm_internal.h"

#define NUM_R0_MATCH_TRIES	3

static struct hdcp_srm {
	u32 revoked_ksv_cnt;
	u8 *revoked_ksv_list;

	/* Mutex to protect above struct member */
	struct mutex mutex;
} *srm_data;

static inline void drm_hdcp_print_ksv(const u8 *ksv)
{
	DRM_DEBUG("\t%#02x, %#02x, %#02x, %#02x, %#02x\n",
		  ksv[0], ksv[1], ksv[2], ksv[3], ksv[4]);
}

static u32 drm_hdcp_get_revoked_ksv_count(const u8 *buf, u32 vrls_length)
{
	u32 parsed_bytes = 0, ksv_count = 0, vrl_ksv_cnt, vrl_sz;

	while (parsed_bytes < vrls_length) {
		vrl_ksv_cnt = *buf;
		ksv_count += vrl_ksv_cnt;

		vrl_sz = (vrl_ksv_cnt * DRM_HDCP_KSV_LEN) + 1;
		buf += vrl_sz;
		parsed_bytes += vrl_sz;
	}

	/*
	 * When vrls are not valid, ksvs are not considered.
	 * Hence SRM will be discarded.
	 */
	if (parsed_bytes != vrls_length)
		ksv_count = 0;

	return ksv_count;
}

static u32 drm_hdcp_get_revoked_ksvs(const u8 *buf, u8 *revoked_ksv_list,
				     u32 vrls_length)
{
	u32 parsed_bytes = 0, ksv_count = 0;
	u32 vrl_ksv_cnt, vrl_ksv_sz, vrl_idx = 0;

	do {
		vrl_ksv_cnt = *buf;
		vrl_ksv_sz = vrl_ksv_cnt * DRM_HDCP_KSV_LEN;

		buf++;

		DRM_DEBUG("vrl: %d, Revoked KSVs: %d\n", vrl_idx++,
			  vrl_ksv_cnt);
		memcpy(revoked_ksv_list, buf, vrl_ksv_sz);

		ksv_count += vrl_ksv_cnt;
		revoked_ksv_list += vrl_ksv_sz;
		buf += vrl_ksv_sz;

		parsed_bytes += (vrl_ksv_sz + 1);
	} while (parsed_bytes < vrls_length);

	return ksv_count;
}

static inline u32 get_vrl_length(const u8 *buf)
{
	return drm_hdcp_be24_to_cpu(buf);
}

static int drm_hdcp_parse_hdcp1_srm(const u8 *buf, size_t count)
{
	struct hdcp_srm_header *header;
	u32 vrl_length, ksv_count;

	if (count < (sizeof(struct hdcp_srm_header) +
	    DRM_HDCP_1_4_VRL_LENGTH_SIZE + DRM_HDCP_1_4_DCP_SIG_SIZE)) {
		DRM_ERROR("Invalid blob length\n");
		return -EINVAL;
	}

	header = (struct hdcp_srm_header *)buf;
	DRM_DEBUG("SRM ID: 0x%x, SRM Ver: 0x%x, SRM Gen No: 0x%x\n",
		  header->srm_id,
		  be16_to_cpu(header->srm_version), header->srm_gen_no);

	WARN_ON(header->reserved);

	buf = buf + sizeof(*header);
	vrl_length = get_vrl_length(buf);
	if (count < (sizeof(struct hdcp_srm_header) + vrl_length) ||
	    vrl_length < (DRM_HDCP_1_4_VRL_LENGTH_SIZE +
			  DRM_HDCP_1_4_DCP_SIG_SIZE)) {
		DRM_ERROR("Invalid blob length or vrl length\n");
		return -EINVAL;
	}

	/* Length of the all vrls combined */
	vrl_length -= (DRM_HDCP_1_4_VRL_LENGTH_SIZE +
		       DRM_HDCP_1_4_DCP_SIG_SIZE);

	if (!vrl_length) {
		DRM_ERROR("No vrl found\n");
		return -EINVAL;
	}

	buf += DRM_HDCP_1_4_VRL_LENGTH_SIZE;
	ksv_count = drm_hdcp_get_revoked_ksv_count(buf, vrl_length);
	if (!ksv_count) {
		DRM_DEBUG("Revoked KSV count is 0\n");
		return count;
	}

	kfree(srm_data->revoked_ksv_list);
	srm_data->revoked_ksv_list = kcalloc(ksv_count, DRM_HDCP_KSV_LEN,
					     GFP_KERNEL);
	if (!srm_data->revoked_ksv_list) {
		DRM_ERROR("Out of Memory\n");
		return -ENOMEM;
	}

	if (drm_hdcp_get_revoked_ksvs(buf, srm_data->revoked_ksv_list,
				      vrl_length) != ksv_count) {
		srm_data->revoked_ksv_cnt = 0;
		kfree(srm_data->revoked_ksv_list);
		return -EINVAL;
	}

	srm_data->revoked_ksv_cnt = ksv_count;
	return count;
}

static int drm_hdcp_parse_hdcp2_srm(const u8 *buf, size_t count)
{
	struct hdcp_srm_header *header;
	u32 vrl_length, ksv_count, ksv_sz;

	if (count < (sizeof(struct hdcp_srm_header) +
	    DRM_HDCP_2_VRL_LENGTH_SIZE + DRM_HDCP_2_DCP_SIG_SIZE)) {
		DRM_ERROR("Invalid blob length\n");
		return -EINVAL;
	}

	header = (struct hdcp_srm_header *)buf;
	DRM_DEBUG("SRM ID: 0x%x, SRM Ver: 0x%x, SRM Gen No: 0x%x\n",
		  header->srm_id & DRM_HDCP_SRM_ID_MASK,
		  be16_to_cpu(header->srm_version), header->srm_gen_no);

	if (header->reserved)
		return -EINVAL;

	buf = buf + sizeof(*header);
	vrl_length = get_vrl_length(buf);

	if (count < (sizeof(struct hdcp_srm_header) + vrl_length) ||
	    vrl_length < (DRM_HDCP_2_VRL_LENGTH_SIZE +
	    DRM_HDCP_2_DCP_SIG_SIZE)) {
		DRM_ERROR("Invalid blob length or vrl length\n");
		return -EINVAL;
	}

	/* Length of the all vrls combined */
	vrl_length -= (DRM_HDCP_2_VRL_LENGTH_SIZE +
		       DRM_HDCP_2_DCP_SIG_SIZE);

	if (!vrl_length) {
		DRM_ERROR("No vrl found\n");
		return -EINVAL;
	}

	buf += DRM_HDCP_2_VRL_LENGTH_SIZE;
	ksv_count = (*buf << 2) | DRM_HDCP_2_KSV_COUNT_2_LSBITS(*(buf + 1));
	if (!ksv_count) {
		DRM_DEBUG("Revoked KSV count is 0\n");
		return count;
	}

	kfree(srm_data->revoked_ksv_list);
	srm_data->revoked_ksv_list = kcalloc(ksv_count, DRM_HDCP_KSV_LEN,
					     GFP_KERNEL);
	if (!srm_data->revoked_ksv_list) {
		DRM_ERROR("Out of Memory\n");
		return -ENOMEM;
	}

	ksv_sz = ksv_count * DRM_HDCP_KSV_LEN;
	buf += DRM_HDCP_2_NO_OF_DEV_PLUS_RESERVED_SZ;

	DRM_DEBUG("Revoked KSVs: %d\n", ksv_count);
	memcpy(srm_data->revoked_ksv_list, buf, ksv_sz);

	srm_data->revoked_ksv_cnt = ksv_count;
	return count;
}

static inline bool is_srm_version_hdcp1(const u8 *buf)
{
	return *buf == (u8)(DRM_HDCP_1_4_SRM_ID << 4);
}

static inline bool is_srm_version_hdcp2(const u8 *buf)
{
	return *buf == (u8)(DRM_HDCP_2_SRM_ID << 4 | DRM_HDCP_2_INDICATOR);
}

static void drm_hdcp_srm_update(const u8 *buf, size_t count)
{
	if (count < sizeof(struct hdcp_srm_header))
		return;

	if (is_srm_version_hdcp1(buf))
		drm_hdcp_parse_hdcp1_srm(buf, count);
	else if (is_srm_version_hdcp2(buf))
		drm_hdcp_parse_hdcp2_srm(buf, count);
}

static void drm_hdcp_request_srm(struct drm_device *drm_dev)
{
	char fw_name[36] = "display_hdcp_srm.bin";
	const struct firmware *fw;

	int ret;

	ret = request_firmware_direct(&fw, (const char *)fw_name,
				      drm_dev->dev);
	if (ret < 0)
		goto exit;

	if (fw->size && fw->data)
		drm_hdcp_srm_update(fw->data, fw->size);

exit:
	release_firmware(fw);
}

/**
 * drm_hdcp_check_ksvs_revoked - Check the revoked status of the IDs
 *
 * @drm_dev: drm_device for which HDCP revocation check is requested
 * @ksvs: List of KSVs (HDCP receiver IDs)
 * @ksv_count: KSV count passed in through @ksvs
 *
 * This function reads the HDCP System renewability Message(SRM Table)
 * from userspace as a firmware and parses it for the revoked HDCP
 * KSVs(Receiver IDs) detected by DCP LLC. Once the revoked KSVs are known,
 * revoked state of the KSVs in the list passed in by display drivers are
 * decided and response is sent.
 *
 * SRM should be presented in the name of "display_hdcp_srm.bin".
 *
 * Format of the SRM table, that userspace needs to write into the binary file,
 * is defined at:
 * 1. Renewability chapter on 55th page of HDCP 1.4 specification
 * https://www.digital-cp.com/sites/default/files/specifications/HDCP%20Specification%20Rev1_4_Secure.pdf
 * 2. Renewability chapter on 63rd page of HDCP 2.2 specification
 * https://www.digital-cp.com/sites/default/files/specifications/HDCP%20on%20HDMI%20Specification%20Rev2_2_Final1.pdf
 *
 * Returns:
 * TRUE on any of the KSV is revoked, else FALSE.
 */
bool drm_hdcp_check_ksvs_revoked(struct drm_device *drm_dev, u8 *ksvs,
				 u32 ksv_count)
{
	u32 rev_ksv_cnt, cnt, i, j;
	u8 *rev_ksv_list;

	if (!srm_data)
		return false;

	mutex_lock(&srm_data->mutex);
	drm_hdcp_request_srm(drm_dev);

	rev_ksv_cnt = srm_data->revoked_ksv_cnt;
	rev_ksv_list = srm_data->revoked_ksv_list;

	/* If the Revoked ksv list is empty */
	if (!rev_ksv_cnt || !rev_ksv_list) {
		mutex_unlock(&srm_data->mutex);
		return false;
	}

	for  (cnt = 0; cnt < ksv_count; cnt++) {
		rev_ksv_list = srm_data->revoked_ksv_list;
		for (i = 0; i < rev_ksv_cnt; i++) {
			for (j = 0; j < DRM_HDCP_KSV_LEN; j++)
				if (ksvs[j] != rev_ksv_list[j]) {
					break;
				} else if (j == (DRM_HDCP_KSV_LEN - 1)) {
					DRM_DEBUG("Revoked KSV is ");
					drm_hdcp_print_ksv(ksvs);
					mutex_unlock(&srm_data->mutex);
					return true;
				}
			/* Move the offset to next KSV in the revoked list */
			rev_ksv_list += DRM_HDCP_KSV_LEN;
		}

		/* Iterate to next ksv_offset */
		ksvs += DRM_HDCP_KSV_LEN;
	}
	mutex_unlock(&srm_data->mutex);
	return false;
}
EXPORT_SYMBOL_GPL(drm_hdcp_check_ksvs_revoked);

int drm_setup_hdcp_srm(struct class *drm_class)
{
	srm_data = kzalloc(sizeof(*srm_data), GFP_KERNEL);
	if (!srm_data)
		return -ENOMEM;
	mutex_init(&srm_data->mutex);

	return 0;
}

void drm_teardown_hdcp_srm(struct class *drm_class)
{
	if (srm_data) {
		kfree(srm_data->revoked_ksv_list);
		kfree(srm_data);
	}
}

static struct drm_prop_enum_list drm_cp_enum_list[] = {
	{ DRM_MODE_CONTENT_PROTECTION_UNDESIRED, "Undesired" },
	{ DRM_MODE_CONTENT_PROTECTION_DESIRED, "Desired" },
	{ DRM_MODE_CONTENT_PROTECTION_ENABLED, "Enabled" },
};
DRM_ENUM_NAME_FN(drm_get_content_protection_name, drm_cp_enum_list)

static struct drm_prop_enum_list drm_hdcp_content_type_enum_list[] = {
	{ DRM_MODE_HDCP_CONTENT_TYPE0, "HDCP Type0" },
	{ DRM_MODE_HDCP_CONTENT_TYPE1, "HDCP Type1" },
};
DRM_ENUM_NAME_FN(drm_get_hdcp_content_type_name,
		 drm_hdcp_content_type_enum_list)

/**
 * drm_connector_attach_content_protection_property - attach content protection
 * property
 *
 * @connector: connector to attach CP property on.
 * @hdcp_content_type: is HDCP Content Type property needed for connector
 *
 * This is used to add support for content protection on select connectors.
 * Content Protection is intentionally vague to allow for different underlying
 * technologies, however it is most implemented by HDCP.
 *
 * When hdcp_content_type is true enum property called HDCP Content Type is
 * created (if it is not already) and attached to the connector.
 *
 * This property is used for sending the protected content's stream type
 * from userspace to kernel on selected connectors. Protected content provider
 * will decide their type of their content and declare the same to kernel.
 *
 * Content type will be used during the HDCP 2.2 authentication.
 * Content type will be set to &drm_connector_state.hdcp_content_type.
 *
 * The content protection will be set to &drm_connector_state.content_protection
 *
 * When kernel triggered content protection state change like DESIRED->ENABLED
 * and ENABLED->DESIRED, will use drm_hdcp_update_content_protection() to update
 * the content protection state of a connector.
 *
 * Returns:
 * Zero on success, negative errno on failure.
 */
int drm_connector_attach_content_protection_property(
		struct drm_connector *connector, bool hdcp_content_type)
{
	struct drm_device *dev = connector->dev;
	struct drm_property *prop =
			dev->mode_config.content_protection_property;

	if (!prop)
		prop = drm_property_create_enum(dev, 0, "Content Protection",
						drm_cp_enum_list,
						ARRAY_SIZE(drm_cp_enum_list));
	if (!prop)
		return -ENOMEM;

	drm_object_attach_property(&connector->base, prop,
				   DRM_MODE_CONTENT_PROTECTION_UNDESIRED);
	dev->mode_config.content_protection_property = prop;

	if (!hdcp_content_type)
		return 0;

	prop = dev->mode_config.hdcp_content_type_property;
	if (!prop)
		prop = drm_property_create_enum(dev, 0, "HDCP Content Type",
					drm_hdcp_content_type_enum_list,
					ARRAY_SIZE(
					drm_hdcp_content_type_enum_list));
	if (!prop)
		return -ENOMEM;

	drm_object_attach_property(&connector->base, prop,
				   DRM_MODE_HDCP_CONTENT_TYPE0);
	dev->mode_config.hdcp_content_type_property = prop;

	return 0;
}
EXPORT_SYMBOL(drm_connector_attach_content_protection_property);

/**
 * drm_hdcp_update_content_protection - Updates the content protection state
 * of a connector
 *
 * @connector: drm_connector on which content protection state needs an update
 * @val: New state of the content protection property
 *
 * This function can be used by display drivers, to update the kernel triggered
 * content protection state changes of a drm_connector such as DESIRED->ENABLED
 * and ENABLED->DESIRED. No uevent for DESIRED->UNDESIRED or ENABLED->UNDESIRED,
 * as userspace is triggering such state change and kernel performs it without
 * fail.This function update the new state of the property into the connector's
 * state and generate an uevent to notify the userspace.
 */
void drm_hdcp_update_content_protection(struct drm_connector *connector,
					u64 val)
{
	struct drm_device *dev = connector->dev;
	struct drm_connector_state *state = connector->state;

	WARN_ON(!drm_modeset_is_locked(&dev->mode_config.connection_mutex));
	if (state->content_protection == val)
		return;

	state->content_protection = val;
	drm_sysfs_connector_status_event(connector,
				 dev->mode_config.content_protection_property);
}
EXPORT_SYMBOL(drm_hdcp_update_content_protection);

/**
 * drm_hdcp_atomic_check - Helper for drivers to call during connector->atomic_check
 *
 * @state: pointer to the atomic state being checked
 * @connector: drm_connector on which content protection state needs an update
 *
 * This function can be used by display drivers to perform an atomic check on the
 * hdcp state elements. If hdcp state has changed in a manner which requires the
 * driver to enable or disable content protection, this function will return
 * true.
 *
 * Returns:
 * true if the driver must enable/disable hdcp, false otherwise
 */
bool drm_hdcp_atomic_check(struct drm_connector *connector,
			   struct drm_atomic_state *state)
{
	struct drm_connector_state *new_conn_state, *old_conn_state;
	u64 old_hdcp, new_hdcp;

	old_conn_state = drm_atomic_get_old_connector_state(state, connector);
	old_hdcp = old_conn_state->content_protection;

	new_conn_state = drm_atomic_get_new_connector_state(state, connector);
	new_hdcp = new_conn_state->content_protection;

	if (!new_conn_state->crtc) {
		/*
		 * If the connector is being disabled with CP enabled, mark it
		 * desired so it's re-enabled when the connector is brought back
		 */
		if (old_hdcp == DRM_MODE_CONTENT_PROTECTION_ENABLED) {
			new_conn_state->content_protection =
				DRM_MODE_CONTENT_PROTECTION_DESIRED;
			return true;
		}
		return false;
	}

	/*
	 * Coming back from disable or changing CRTC with DESIRED state requires
	 * that the driver try CP enable.
	 */
	if (new_hdcp == DRM_MODE_CONTENT_PROTECTION_DESIRED &&
	    new_conn_state->crtc != old_conn_state->crtc)
		return true;

	/*
	 * Nothing to do if content type is unchanged and one of:
	 *  - state didn't change
	 *  - HDCP was activated since the last commit
	 *  - attempting to set to desired while already enabled
	 */
	if (old_hdcp == new_hdcp ||
	    (old_hdcp == DRM_MODE_CONTENT_PROTECTION_DESIRED &&
	     new_hdcp == DRM_MODE_CONTENT_PROTECTION_ENABLED) ||
	    (old_hdcp == DRM_MODE_CONTENT_PROTECTION_ENABLED &&
	     new_hdcp == DRM_MODE_CONTENT_PROTECTION_DESIRED)) {
		if (old_conn_state->hdcp_content_type ==
				new_conn_state->hdcp_content_type)
			return false;
	}

	return true;
}
EXPORT_SYMBOL(drm_hdcp_atomic_check);

struct drm_hdcp_helper_data {
	struct drm_connector *connector;
	const struct drm_hdcp_helper_funcs *funcs;
	struct mutex mutex;
	u64 value;
	struct delayed_work check_work;
	struct work_struct prop_work;
};

static void drm_hdcp_update_value(struct drm_hdcp_helper_data *data,
				  u64 value, bool update_property)
{
	WARN_ON(!mutex_is_locked(&data->mutex));

	if (data->value == value)
		return;

	data->value = value;
	if (update_property)
		schedule_work(&data->prop_work);
}


static void drm_hdcp_helper_check_work(struct work_struct *work)
{
#if 0
	struct intel_hdcp *hdcp = container_of(to_delayed_work(work),
					       struct intel_hdcp,
					       check_work);
	struct intel_connector *connector = intel_hdcp_to_connector(hdcp);

	if (!intel_hdcp2_check_link(connector))
		schedule_delayed_work(&hdcp->check_work,
				      DRM_HDCP2_CHECK_PERIOD_MS);
	else if (!intel_hdcp_check_link(connector))
		schedule_delayed_work(&hdcp->check_work,
				      DRM_HDCP_CHECK_PERIOD_MS);
#endif
}

static void drm_hdcp_helper_prop_work(struct work_struct *work)
{
#if 0
	struct intel_hdcp *hdcp = container_of(work, struct intel_hdcp,
					       prop_work);
	struct intel_connector *connector = intel_hdcp_to_connector(hdcp);
	struct drm_i915_private *dev_priv = to_i915(connector->base.dev);

	drm_modeset_lock(&dev_priv->drm.mode_config.connection_mutex, NULL);
	mutex_lock(&hdcp->mutex);

	/*
	 * This worker is only used to flip between ENABLED/DESIRED. Either of
	 * those to UNDESIRED is handled by core. If value == UNDESIRED,
	 * we're running just after hdcp has been disabled, so just exit
	 */
	if (hdcp->value != DRM_MODE_CONTENT_PROTECTION_UNDESIRED)
		drm_hdcp_update_content_protection(&connector->base,
						   hdcp->value);

	mutex_unlock(&hdcp->mutex);
	drm_modeset_unlock(&dev_priv->drm.mode_config.connection_mutex);
#endif
}

static
bool drm_hdcp_is_ksv_valid(struct drm_hdcp_ksv *ksv)
{
	unsigned hweight = 0;

	hweight = hweight32(ksv->words[0]);
	hweight += hweight32(ksv->words[1]);

	/* Valid Ksv has 20 0's and 20 1's */
	return hweight == 20;
}

static
int drm_hdcp_read_valid_bksv(struct drm_hdcp_helper_data *data,
			     struct drm_hdcp_ksv *bksv)
{
	int ret, i, tries = 2;

	/* HDCP spec states that we must retry the bksv if it is invalid */
	for (i = 0; i < tries; i++) {
		ret = data->funcs->hdcp1_read_bksv(data->connector, bksv->bytes);
		if (ret)
			return ret;
		if (drm_hdcp_is_ksv_valid(bksv))
			break;
	}
	if (i == tries) {
		drm_dbg_kms(data->connector->dev, "Bksv is invalid %*ph\n",
			    DRM_HDCP_KSV_LEN, bksv->bytes);
		return -ENODEV;
	}

	return 0;
}

struct drm_hdcp_helper_data *drm_hdcp_helper_initialize(struct drm_connector *connector,
							const struct drm_hdcp_helper_funcs *funcs)
{
	struct drm_hdcp_helper_data *out;

	drm_err(connector->dev, "sphdcp: helper_init %s:%d\n", connector->name,
		connector->base.id);

	out = kzalloc(sizeof(*out), GFP_KERNEL);
	if (!out)
		return ERR_PTR(-ENOMEM);

	out->connector = connector;
	out->funcs = funcs;

	mutex_init(&out->mutex);
	out->value = DRM_MODE_CONTENT_PROTECTION_UNDESIRED;

	INIT_DELAYED_WORK(&out->check_work, drm_hdcp_helper_check_work);
	INIT_WORK(&out->prop_work, drm_hdcp_helper_prop_work);

	return out;
}

void drm_hdcp_helper_destroy(struct drm_hdcp_helper_data *data)
{
	kfree(data);
}

static int
drm_hdcp_helper_hdcp1_authenticate_downstream(struct drm_hdcp_helper_data *data)
{
	return 0;
}

static int drm_hdcp_helper_hdcp1_authenticate(struct drm_hdcp_helper_data *data)
{
	const struct drm_hdcp_helper_funcs *funcs = data->funcs;
	struct drm_connector *connector = data->connector;
	struct drm_device *dev = connector->dev;
	unsigned long r0_prime_timeout, tmp_jiffies;
	struct drm_hdcp_ksv bksv;
	bool repeater_present;
	int ret, i;

	ret = funcs->hdcp1_write_an_aksv(connector);
	if (ret) {
		drm_err(dev, "Failed to write An/Aksv values, %d\n", ret);
		return ret;
	}

	/*
	 * Timeout for R0' to become available. The spec says 100ms from Aksv,
	 * but some monitors can take longer than this. We'll set the timeout at
	 * 300ms just to be sure.
	 */
	r0_prime_timeout = jiffies + msecs_to_jiffies(300);

	memset(&bksv, 0, sizeof(bksv));

	ret = drm_hdcp_read_valid_bksv(data, &bksv);
	if (ret < 0)
		return ret;

	if (drm_hdcp_check_ksvs_revoked(dev, bksv.bytes, 1)) {
		drm_err(dev, "BKSV is revoked\n");
		return -EPERM;
	}

	ret = funcs->hdcp1_store_bksv(connector, bksv.words);
	if (ret) {
		drm_err(dev, "Failed to store bksv, %d\n", ret);
		return ret;
	}

	ret = funcs->hdcp1_repeater_present(connector, &repeater_present);
	if (ret)
		return ret;

	ret = funcs->hdcp1_enable_encryption(connector);
	if (ret)
		return ret;

	ret = funcs->hdcp1_wait_for_r0(connector);
	if (ret)
		return ret;

	/*
	 * Wait for R0' to become available.
	 *
	 * On DP, there's an R0_READY bit available but no such bit
	 * exists on HDMI. Since the upper-bound is the same, we'll just do
	 * the stupid thing instead of polling on one and not the other.
	 */
	tmp_jiffies = jiffies;
	if (time_before(tmp_jiffies, r0_prime_timeout)) {
		unsigned long us = jiffies_to_usecs(r0_prime_timeout - tmp_jiffies);
		usleep_range(us, us + 1000);
		drm_err(dev, "sphdcp: %ld is after %ld, sleep for %ld us\n",
			tmp_jiffies, r0_prime_timeout, us);
	} else {
		drm_err(dev, "sphdcp: %ld is before %ld\n", tmp_jiffies, r0_prime_timeout);

	}

	/*
	 * DP HDCP Spec mandates the two more reattempt to read R0, incase
	 * of R0 mismatch.
	 */
	for (i = 0; i < NUM_R0_MATCH_TRIES; i++) {
		union {
			u32 word;
			u8 bytes[DRM_HDCP_RI_LEN];
		} r0_prime = { .word = 0 };

		ret = funcs->hdcp1_read_ri_prime(connector, r0_prime.bytes);
		if (ret)
			return ret;

		ret = funcs->hdcp1_match_ri(connector, r0_prime.word);
		if (!ret)
			break;
	}
	if (ret) {
		drm_err(dev, "Failed to match R0/R0', aborting HDCP %d\n", ret);
		return ret;
	}

	if (repeater_present)
		return drm_hdcp_helper_hdcp1_authenticate_downstream(data);

	drm_dbg_kms(dev, "HDCP is enabled (no repeater present)\n");
	return 0;
}

static int drm_hdcp_helper_hdcp1_disable(struct drm_hdcp_helper_data *data)
{
	return 0;
}

static int drm_hdcp_helper_hdcp1_enable(struct drm_hdcp_helper_data *data)
{
	struct drm_connector *connector = data->connector;
	struct drm_device *dev = connector->dev;
	int i, ret, tries = 3;

	drm_dbg_kms(dev, "[%s:%d] HDCP is being enabled...\n", connector->name,
		    connector->base.id);

	/* Incase of authentication failures, HDCP spec expects reauth. */
	for (i = 0; i < tries; i++) {
		ret = drm_hdcp_helper_hdcp1_authenticate(data);
		if (!ret)
			return 0;

		drm_dbg_kms(dev, "HDCP Auth failure (%d)\n", ret);

		/* Ensuring HDCP encryption and signalling are stopped. */
		drm_hdcp_helper_hdcp1_disable(data);
	}

	drm_err(dev, "HDCP authentication failed (%d tries/%d)\n", tries, ret);
	return ret;
}

int drm_hdcp_helper_enable_hdcp(struct drm_hdcp_helper_data *data,
				unsigned int content_type)
{
	struct drm_connector *connector = data->connector;
	struct drm_device *dev = connector->dev;
	unsigned long check_link_interval;
	bool capable;
	int ret;

	drm_err(connector->dev, "sphdcp: ENABLE %s:%d\n", connector->name,
		connector->base.id);

	mutex_lock(&data->mutex);
	drm_WARN_ON(dev, data->value == DRM_MODE_CONTENT_PROTECTION_ENABLED);

	if (!data->funcs->are_keys_valid(connector)) {
		ret = data->funcs->load_keys(connector);
		if (ret) {
			drm_err(dev, "Failed to load HDCP keys %d\n", ret);
			goto out;
		}
	}

	/*
	 * Considering that HDCP2.2 is more secure than HDCP1.4, If the setup
	 * is capable of HDCP2.2, it is preferred to use HDCP2.2.
	 */
	ret = data->funcs->hdcp2_capable(connector, &capable);
	if (ret) {
		drm_err(dev, "HDCP 2.x capability check failed %d\n", ret);
		goto out;
	}
	if (capable) {
		ret = data->funcs->hdcp2_enable(connector);
		if (!ret) {
			check_link_interval = DRM_HDCP2_CHECK_PERIOD_MS;
			goto out;
		}
	}

	/*
	 * When HDCP2.2 fails and Content Type is not Type1, HDCP1.4 will
	 * be attempted.
	 */
	ret = data->funcs->hdcp1_capable(connector, &capable);
	if (ret) {
		drm_err(dev, "HDCP 1.x capability check failed %d\n", ret);
		goto out;
	}
	if (capable && content_type != DRM_MODE_HDCP_CONTENT_TYPE1) {
		ret = drm_hdcp_helper_hdcp1_enable(data);
		if (!ret)
			check_link_interval = DRM_HDCP_CHECK_PERIOD_MS;
	}

out:
	if (!ret) {
		schedule_delayed_work(&data->check_work, check_link_interval);
		drm_hdcp_update_value(data, DRM_MODE_CONTENT_PROTECTION_ENABLED,
				      true);
	}

	mutex_unlock(&data->mutex);
	return ret;
}