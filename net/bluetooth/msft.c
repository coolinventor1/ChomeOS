// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (C) 2020 Google Corporation
 */

#include <net/bluetooth/bluetooth.h>
#include <net/bluetooth/hci_core.h>
#include <net/bluetooth/mgmt.h>

#include "hci_request.h"
#include "mgmt_util.h"
#include "msft.h"

#define MSFT_OP_READ_SUPPORTED_FEATURES		0x00
struct msft_cp_read_supported_features {
	__u8   sub_opcode;
} __packed;
struct msft_rp_read_supported_features {
	__u8   status;
	__u8   sub_opcode;
	__le64 features;
	__u8   evt_prefix_len;
	__u8   evt_prefix[0];
} __packed;

#define MSFT_OP_LE_MONITOR_ADVERTISEMENT	0x03
#define MSFT_MONITOR_ADVERTISEMENT_TYPE_PATTERN	0x01
struct msft_le_monitor_advertisement_pattern {
	__u8 length;
	__u8 data_type;
	__u8 start_byte;
	__u8 pattern[0];
};

struct msft_le_monitor_advertisement_pattern_data {
	__u8 count;
	__u8 data[0];
};

struct msft_cp_le_monitor_advertisement {
	__u8 sub_opcode;
	__s8 rssi_high;
	__s8 rssi_low;
	__u8 rssi_low_interval;
	__u8 rssi_sampling_period;
	__u8 cond_type;
	__u8 data[0];
} __packed;
struct msft_rp_le_monitor_advertisement {
	__u8 status;
	__u8 sub_opcode;
	__u8 handle;
} __packed;

#define MSFT_OP_LE_CANCEL_MONITOR_ADVERTISEMENT	0x04
struct msft_cp_le_cancel_monitor_advertisement {
	__u8 sub_opcode;
	__u8 handle;
} __packed;
struct msft_rp_le_cancel_monitor_advertisement {
	__u8 status;
	__u8 sub_opcode;
} __packed;

struct msft_monitor_advertisement_handle_data {
	__u8  msft_handle;
	__u16 mgmt_handle;
	struct list_head list;
};

struct msft_data {
	__u64 features;
	__u8  evt_prefix_len;
	__u8  *evt_prefix;
	struct adv_monitor *pending_remove_monitor;
	struct list_head handles;
};

bool msft_check_opcode(struct hci_dev *hdev, u16 op)
{
	return hdev->msft_opcode == op;
}

static bool read_supported_features(struct hci_dev *hdev,
				    struct msft_data *msft)
{
	struct msft_cp_read_supported_features cp;
	struct msft_rp_read_supported_features *rp;
	struct sk_buff *skb;

	cp.sub_opcode = MSFT_OP_READ_SUPPORTED_FEATURES;

	skb = __hci_cmd_sync(hdev, hdev->msft_opcode, sizeof(cp), &cp,
			     HCI_CMD_TIMEOUT);
	if (IS_ERR(skb)) {
		bt_dev_err(hdev, "Failed to read MSFT supported features (%ld)",
			   PTR_ERR(skb));
		return false;
	}

	if (skb->len < sizeof(*rp)) {
		bt_dev_err(hdev, "MSFT supported features length mismatch");
		goto failed;
	}

	rp = (struct msft_rp_read_supported_features *)skb->data;

	if (rp->sub_opcode != MSFT_OP_READ_SUPPORTED_FEATURES)
		goto failed;

	if (rp->evt_prefix_len > 0) {
		msft->evt_prefix = kmemdup(rp->evt_prefix, rp->evt_prefix_len,
					   GFP_KERNEL);
		if (!msft->evt_prefix)
			goto failed;
	}

	msft->evt_prefix_len = rp->evt_prefix_len;
	msft->features = __le64_to_cpu(rp->features);

	kfree_skb(skb);
	return true;

failed:
	kfree_skb(skb);
	return false;
}

void msft_do_open(struct hci_dev *hdev)
{
	struct msft_data *msft;

	if (hdev->msft_opcode == HCI_OP_NOP)
		return;

	bt_dev_dbg(hdev, "Initialize MSFT extension");

	msft = kzalloc(sizeof(*msft), GFP_KERNEL);
	if (!msft)
		return;

	if (!read_supported_features(hdev, msft)) {
		kfree(msft);
		return;
	}

	INIT_LIST_HEAD(&msft->handles);
	hdev->msft_data = msft;
}

void msft_do_close(struct hci_dev *hdev)
{
	struct msft_data *msft = hdev->msft_data;

	if (!msft)
		return;

	bt_dev_dbg(hdev, "Cleanup of MSFT extension");

	hdev->msft_data = NULL;

	kfree(msft->evt_prefix);
	kfree(msft);
}

void msft_vendor_evt(struct hci_dev *hdev, struct sk_buff *skb)
{
	struct msft_data *msft = hdev->msft_data;
	u8 event;

	if (!msft)
		return;

	/* When the extension has defined an event prefix, check that it
	 * matches, and otherwise just return.
	 */
	if (msft->evt_prefix_len > 0) {
		if (skb->len < msft->evt_prefix_len)
			return;

		if (memcmp(skb->data, msft->evt_prefix, msft->evt_prefix_len))
			return;

		skb_pull(skb, msft->evt_prefix_len);
	}

	/* Every event starts at least with an event code and the rest of
	 * the data is variable and depends on the event code.
	 */
	if (skb->len < 1)
		return;

	event = *skb->data;
	skb_pull(skb, 1);

	bt_dev_dbg(hdev, "MSFT vendor event %u", event);
}

__u64 msft_get_features(struct hci_dev *hdev)
{
	struct msft_data *msft = hdev->msft_data;

	return  msft ? msft->features : 0;
}

/* This function requires the caller holds hdev->lock */
static struct mgmt_pending_cmd *find_pending_cmd(struct hci_dev *hdev,
						 u16 mgmt_opcode)
{
	return mgmt_pending_find(HCI_CHANNEL_CONTROL, mgmt_opcode, hdev);
}

/* This function requires the caller holds hdev->lock */
static struct msft_monitor_advertisement_handle_data *find_handle_data
					(struct hci_dev *hdev, u16 mgmt_handle)
{
	struct msft_monitor_advertisement_handle_data *entry;
	struct msft_data *msft = hdev->msft_data;

	list_for_each_entry(entry, &msft->handles, list) {
		if (entry->mgmt_handle == mgmt_handle)
			return entry;
	}

	return NULL;
}

static void msft_le_monitor_advertisement_cb(struct hci_dev *hdev,
					     struct sk_buff *skb)
{
	struct msft_rp_le_monitor_advertisement *rp;
	struct mgmt_pending_cmd *cmd = NULL;
	struct adv_monitor *monitor;
	struct msft_data *msft = hdev->msft_data;
	struct msft_monitor_advertisement_handle_data *handle_data;

	rp = (struct msft_rp_le_monitor_advertisement *)skb->data;
	if (skb->len < sizeof(*rp))
		return;

	hci_dev_lock(hdev);

	cmd = find_pending_cmd(hdev, MGMT_OP_ADD_ADV_PATTERNS_MONITOR);
	if (!cmd)
		goto done;

	monitor = cmd->user_data;

	if (rp->status) {
		hci_free_adv_monitor(hdev, monitor);
		goto done;
	}

	handle_data = kmalloc(sizeof(*handle_data), GFP_KERNEL);
	handle_data->mgmt_handle = monitor->handle;
	handle_data->msft_handle = rp->handle;
	INIT_LIST_HEAD(&handle_data->list);
	list_add(&handle_data->list, &msft->handles);

	monitor->active = true;
	hdev->adv_monitors_cnt++;
	hci_update_background_scan(hdev);

done:
	hci_dev_unlock(hdev);

	if (cmd) {
		if (cmd->cmd_complete)
			cmd->cmd_complete(cmd, rp->status);

		mgmt_pending_remove(cmd);
	}
}

static void msft_le_cancel_monitor_advertisement_cb(struct hci_dev *hdev,
						    struct sk_buff *skb)
{
	struct mgmt_cp_remove_adv_monitor *cp;
	struct msft_rp_le_cancel_monitor_advertisement *rp;
	struct mgmt_pending_cmd *cmd = NULL;
	struct adv_monitor *monitor;
	struct msft_data *msft = hdev->msft_data;
	struct msft_monitor_advertisement_handle_data *handle_data;
	u8 status;

	rp = (struct msft_rp_le_cancel_monitor_advertisement *)skb->data;
	if (skb->len < sizeof(*rp))
		return;

	status = rp->status;

	hci_dev_lock(hdev);

	cmd = find_pending_cmd(hdev, MGMT_OP_REMOVE_ADV_MONITOR);
	if (!cmd)
		goto done;

	if (status)
		goto done;

	monitor = msft->pending_remove_monitor;
	msft->pending_remove_monitor = NULL;

	handle_data = find_handle_data(hdev, monitor->handle);
	list_del(&handle_data->list);
	kfree(handle_data);

	mgmt_adv_monitor_removed(cmd->sk, hdev, monitor->handle);
	hci_free_adv_monitor(hdev, monitor);

	/* handle == 0 means remove all, so keep removing */
	cp = cmd->param;
	if (cp->monitor_handle == 0 && hdev->adv_monitors_cnt > 0) {
		if (!hci_remove_adv_monitor(hdev, 0)) {
			hci_dev_unlock(hdev);
			return;
		}
		status = HCI_ERROR_UNSPECIFIED;
	}

	hci_update_background_scan(hdev);

done:
	hci_dev_unlock(hdev);

	if (cmd) {
		if (cmd->cmd_complete)
			cmd->cmd_complete(cmd, status);

		mgmt_pending_remove(cmd);
	}
}

void msft_handle_cmd_complete(struct hci_dev *hdev, struct sk_buff *skb)
{
	u8 sub_opcode;

	/* At least it contains status and sub_opcode */
	if (skb->len < 2)
		return;

	sub_opcode = *((u8 *)skb->data + 1);

	switch (sub_opcode) {
	case MSFT_OP_READ_SUPPORTED_FEATURES:
		break;
	case MSFT_OP_LE_MONITOR_ADVERTISEMENT:
		msft_le_monitor_advertisement_cb(hdev, skb);
		break;
	case MSFT_OP_LE_CANCEL_MONITOR_ADVERTISEMENT:
		msft_le_cancel_monitor_advertisement_cb(hdev, skb);
		break;
	default:
		bt_dev_err(hdev, "Unexpected MSFT sub-opcode %d", sub_opcode);
		break;
	}
}

/* This function requires the caller holds hdev->lock */
int msft_add_monitor_pattern(struct hci_dev *hdev, struct adv_monitor *monitor)
{
	struct msft_cp_le_monitor_advertisement *cp;
	struct msft_le_monitor_advertisement_pattern_data *pattern_data;
	struct msft_le_monitor_advertisement_pattern *pattern;
	struct adv_pattern *entry;
	size_t total_size = sizeof(*cp) + sizeof(*pattern_data);
	ptrdiff_t offset = 0;
	u8 pattern_count = 0;
	int err = 0;

	list_for_each_entry(entry, &monitor->patterns, list) {
		pattern_count++;
		total_size += sizeof(*pattern) + entry->length;
	}

	cp = kmalloc(total_size, GFP_KERNEL);
	if (!cp)
		return -ENOMEM;

	cp->sub_opcode = MSFT_OP_LE_MONITOR_ADVERTISEMENT;
	/* cp->rssi_high = monitor->rssi_thresholds->high_rssi_threshold;
	 * cp->rssi_low = monitor->rssi_thresholds->low_rssi_threshold;
	 * cp->rssi_low_interval =
	 *     monitor->rssi_thresholds->low_rssi_threshold_timeout;
	 * cp->rssi_sampling_period = monitor->rssi_sampling_period;
	 */
	cp->rssi_high = 0x8f;
	cp->rssi_low = 0x8f;
	cp->rssi_low_interval = 0x08;
	cp->rssi_sampling_period = 0xff;
	cp->cond_type = MSFT_MONITOR_ADVERTISEMENT_TYPE_PATTERN;

	pattern_data = (void *)cp->data;
	pattern_data->count = pattern_count;

	list_for_each_entry(entry, &monitor->patterns, list) {
		pattern = (void *)(pattern_data->data + offset);
		/* the length also includes data_type and offset */
		pattern->length = entry->length + 2;
		pattern->data_type = entry->ad_type;
		pattern->start_byte = entry->offset;
		memcpy(pattern->pattern, entry->value, entry->length);
		offset += sizeof(*pattern) + entry->length;
	}

	err = hci_send_cmd(hdev, hdev->msft_opcode, total_size, cp);
	kfree(cp);

	return err;
}

/* This function requires the caller holds hdev->lock */
int msft_remove_monitor(struct hci_dev *hdev, struct adv_monitor *monitor)
{
	struct msft_cp_le_cancel_monitor_advertisement cp;
	struct msft_monitor_advertisement_handle_data *handle_data;
	struct msft_data *msft = hdev->msft_data;

	handle_data = find_handle_data(hdev, monitor->handle);
	if (!handle_data)
		return -ENOENT;

	msft->pending_remove_monitor = monitor;
	cp.sub_opcode = MSFT_OP_LE_CANCEL_MONITOR_ADVERTISEMENT;
	cp.handle = handle_data->msft_handle;

	return hci_send_cmd(hdev, hdev->msft_opcode, sizeof(cp), &cp);
}

static bool msft_monitor_rssi_supported(struct adv_monitor *monitor)
{
	/* if (monitor->rssi_thresholds->high_rssi_threshold_timeout != 0 ||
	 *     monitor->rssi_thresholds->low_rssi_threshold_timeout < 0x01 ||
	 *     monitor->rssi_thresholds->low_rssi_threshold_timeout > 0x3C ||
	 *     monitor->rssi_thresholds->high_rssi_threshold < -127 ||
	 *     monitor->rssi_thresholds->high_rssi_threshold > 20 ||
	 *     monitor->rssi_thresholds->low_rssi_threshold < -127 ||
	 *     monitor->rssi_thresholds->low_rssi_threshold > 20)
	 *	return false;
	 */

	return true;
}

bool msft_monitor_pattern_supported(struct adv_monitor *monitor)
{
	return msft_monitor_rssi_supported(monitor);
	/* No additional check needed for pattern-based monitor */
}
