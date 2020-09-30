// SPDX-License-Identifier: GPL-2.0-only

/*
 * Copyright (C) 2020 Google Corporation
 */

#include <net/bluetooth/bluetooth.h>
#include <net/bluetooth/hci_core.h>
#include <net/bluetooth/mgmt.h>

#include "mgmt_util.h"
#include "mgmt_config.h"

#define MGMT_TLV_SIG_PARAM_U16(_param_code_) \
	{ cpu_to_le16(_param_code_), sizeof(__u16) } \

#define MGMT_TLV_SIG_PARAM_U16_JIFFIES_TO_MSECS(_param_code_) \
	{ cpu_to_le16(_param_code_), sizeof(__u16) } \

#define TLV_SET_LE16(tlv, _param_name_) \
	(*(__le16 *)(tlv)->value = hdev->(_param_name_))

#define TLV_SET_LE16_JIFFIES_TO_MSECS(tlv, _param_name_) \
	(*(__le16 *)(tlv)->value = jiffies_to_msecs(hdev->(_param_name_)))

int read_def_system_config(struct sock *sk, struct hci_dev *hdev, void *data,
			   u16 data_len)
{
	int i, ret;
	u8 *buf, *cur;
	u16 total_size = 0, num_entries = 0;
	struct mgmt_rp_read_def_system_config *rp;
	struct mgmt_tlv *entry = NULL;
	struct mgmt_tlv param_signatures[] = {
		/* Please see mgmt-api.txt for documentation of these values */
		MGMT_TLV_SIG_PARAM_U16(0x0000),
		MGMT_TLV_SIG_PARAM_U16(0x0001),
		MGMT_TLV_SIG_PARAM_U16(0x0002),
		MGMT_TLV_SIG_PARAM_U16(0x0003),
		MGMT_TLV_SIG_PARAM_U16(0x0004),
		MGMT_TLV_SIG_PARAM_U16(0x0005),
		MGMT_TLV_SIG_PARAM_U16(0x0006),
		MGMT_TLV_SIG_PARAM_U16(0x0007),
		MGMT_TLV_SIG_PARAM_U16(0x0008),
		MGMT_TLV_SIG_PARAM_U16(0x0009),
		MGMT_TLV_SIG_PARAM_U16(0x000a),
		MGMT_TLV_SIG_PARAM_U16(0x000b),
		MGMT_TLV_SIG_PARAM_U16(0x000c),
		MGMT_TLV_SIG_PARAM_U16(0x000d),
		MGMT_TLV_SIG_PARAM_U16(0x000e),
		MGMT_TLV_SIG_PARAM_U16(0x000f),
		MGMT_TLV_SIG_PARAM_U16(0x0010),
		MGMT_TLV_SIG_PARAM_U16(0x0011),
		MGMT_TLV_SIG_PARAM_U16(0x0012),
		MGMT_TLV_SIG_PARAM_U16(0x0013),
		MGMT_TLV_SIG_PARAM_U16(0x0014),
		MGMT_TLV_SIG_PARAM_U16(0x0015),
		MGMT_TLV_SIG_PARAM_U16(0x0016),
		MGMT_TLV_SIG_PARAM_U16(0x0017),
		MGMT_TLV_SIG_PARAM_U16(0x0018),
		MGMT_TLV_SIG_PARAM_U16(0x0019),
		MGMT_TLV_SIG_PARAM_U16(0x001a),
		MGMT_TLV_SIG_PARAM_U16_JIFFIES_TO_MSECS(0x001b),
		MGMT_TLV_SIG_PARAM_U16(0x001c),
		MGMT_TLV_SIG_PARAM_U16(0x001d),
		MGMT_TLV_SIG_PARAM_U16(0x001e),
		MGMT_TLV_SIG_PARAM_U16(0x001f),
	};

	num_entries = sizeof(param_signatures) / sizeof(*param_signatures);

	for (i = 0; i < num_entries; i++)
		total_size += param_signatures[i].length;

	buf = kmalloc(sizeof(*entry) * num_entries + total_size, GFP_KERNEL);
	cur = buf;
	if (!buf)
		return -ENOMEM;

	for (i = 0; i < num_entries; i++) {
		entry = (struct mgmt_tlv *)cur;
		entry->type = param_signatures[i].type;
		entry->length = param_signatures[i].length;
		cur += sizeof(*entry) + entry->length;

		switch (entry->type) {
		case 0x0000:
			TLV_SET_LE16(entry, def_page_scan_type);
			break;
		case 0x0001:
			TLV_SET_LE16(entry, def_page_scan_int);
			break;
		case 0x0002:
			TLV_SET_LE16(entry, def_page_scan_window);
			break;
		case 0x0003:
			TLV_SET_LE16(entry, def_inq_scan_type);
			break;
		case 0x0004:
			TLV_SET_LE16(entry, def_inq_scan_int);
			break;
		case 0x0005:
			TLV_SET_LE16(entry, def_inq_scan_window);
			break;
		case 0x0006:
			TLV_SET_LE16(entry, def_br_lsto);
			break;
		case 0x0007:
			TLV_SET_LE16(entry, def_page_timeout);
			break;
		case 0x0008:
			TLV_SET_LE16(entry, sniff_min_interval);
			break;
		case 0x0009:
			TLV_SET_LE16(entry, sniff_max_interval);
			break;
		case 0x000a:
			TLV_SET_LE16(entry, le_adv_min_interval);
			break;
		case 0x000b:
			TLV_SET_LE16(entry, le_adv_max_interval);
			break;
		case 0x000c:
			TLV_SET_LE16(entry, def_multi_adv_rotation_duration);
			break;
		case 0x000d:
			TLV_SET_LE16(entry, le_scan_interval);
			break;
		case 0x000e:
			TLV_SET_LE16(entry, le_scan_window);
			break;
		case 0x000f:
			TLV_SET_LE16(entry, le_scan_int_suspend);
			break;
		case 0x0010:
			TLV_SET_LE16(entry, le_scan_window_suspend);
			break;
		case 0x0011:
			TLV_SET_LE16(entry, le_scan_int_discovery);
			break;
		case 0x0012:
			TLV_SET_LE16(entry, le_scan_window_discovery);
			break;
		case 0x0013:
			TLV_SET_LE16(entry, le_scan_int_adv_monitor);
			break;
		case 0x0014:
			TLV_SET_LE16(entry, le_scan_window_adv_monitor);
			break;
		case 0x0015:
			TLV_SET_LE16(entry, le_scan_int_connect);
			break;
		case 0x0016:
			TLV_SET_LE16(entry, le_scan_window_connect);
			break;
		case 0x0017:
			TLV_SET_LE16(entry, le_conn_min_interval);
			break;
		case 0x0018:
			TLV_SET_LE16(entry, le_conn_max_interval);
			break;
		case 0x0019:
			TLV_SET_LE16(entry, le_conn_latency);
			break;
		case 0x001a:
			TLV_SET_LE16(entry, le_supv_timeout);
			break;
		case 0x001b:
			TLV_SET_LE16_JIFFIES_TO_MSECS(entry,
						      def_le_autoconnect_timeout);
			break;
		case 0x001c:
			TLV_SET_LE16(entry, eir_max_name_len);
			break;
		case 0x001d:
			TLV_SET_LE16(entry, advmon_allowlist_duration);
			break;
		case 0x001e:
			TLV_SET_LE16(entry, advmon_no_filter_duration);
			break;
		case 0x001f:
			TLV_SET_LE16(entry, enable_advmon_interleave_scan);
			break;
		default:
			bt_dev_warn(hdev, "unsupported parameter %u",
				    entry->type);
			break;
		}
	};
	rp = (void *)buf;

	bt_dev_dbg(hdev, "sock %p", sk);

	ret = mgmt_cmd_complete(sk, hdev->id,
				MGMT_OP_READ_DEF_SYSTEM_CONFIG,
				0, rp, cur - buf);

	kfree(buf);

	return ret;
}

#define TO_TLV(x)		((struct mgmt_tlv *)(x))
#define TLV_GET_LE16(tlv)	le16_to_cpu(*((__le16 *)(TO_TLV(tlv)->value)))

int set_def_system_config(struct sock *sk, struct hci_dev *hdev, void *data,
			  u16 data_len)
{
	u16 buffer_left = data_len;
	u8 *buffer = data;

	if (buffer_left < sizeof(struct mgmt_tlv)) {
		return mgmt_cmd_status(sk, hdev->id,
				       MGMT_OP_SET_DEF_SYSTEM_CONFIG,
				       MGMT_STATUS_INVALID_PARAMS);
	}

	/* First pass to validate the tlv */
	while (buffer_left >= sizeof(struct mgmt_tlv)) {
		const u8 len = TO_TLV(buffer)->length;
		const u16 exp_len = sizeof(struct mgmt_tlv) +
				    len;
		const u16 type = le16_to_cpu(TO_TLV(buffer)->type);

		if (buffer_left < exp_len) {
			bt_dev_warn(hdev, "invalid len left %d, exp >= %d",
				    buffer_left, exp_len);

			return mgmt_cmd_status(sk, hdev->id,
					MGMT_OP_SET_DEF_SYSTEM_CONFIG,
					MGMT_STATUS_INVALID_PARAMS);
		}

		/* Please see mgmt-api.txt for documentation of these values */
		switch (type) {
		case 0x0000:
		case 0x0001:
		case 0x0002:
		case 0x0003:
		case 0x0004:
		case 0x0005:
		case 0x0006:
		case 0x0007:
		case 0x0008:
		case 0x0009:
		case 0x000a:
		case 0x000b:
		case 0x000c:
		case 0x000d:
		case 0x000e:
		case 0x000f:
		case 0x0010:
		case 0x0011:
		case 0x0012:
		case 0x0013:
		case 0x0014:
		case 0x0015:
		case 0x0016:
		case 0x0017:
		case 0x0018:
		case 0x0019:
		case 0x001a:
		case 0x001b:
		case 0x001c:
		case 0x001d:
		case 0x001e:
		case 0x001f:
			if (len != sizeof(u16)) {
				bt_dev_warn(hdev, "invalid length %d, exp %zu for type %d",
					    len, sizeof(u16), type);

				return mgmt_cmd_status(sk, hdev->id,
					MGMT_OP_SET_DEF_SYSTEM_CONFIG,
					MGMT_STATUS_INVALID_PARAMS);
			}
			break;
		default:
			bt_dev_warn(hdev, "unsupported parameter %u", type);
			break;
		}

		buffer_left -= exp_len;
		buffer += exp_len;
	}

	buffer_left = data_len;
	buffer = data;
	while (buffer_left >= sizeof(struct mgmt_tlv)) {
		const u8 len = TO_TLV(buffer)->length;
		const u16 exp_len = sizeof(struct mgmt_tlv) +
				    len;
		const u16 type = le16_to_cpu(TO_TLV(buffer)->type);

		switch (type) {
		case 0x0000:
			hdev->def_page_scan_type = TLV_GET_LE16(buffer);
			break;
		case 0x0001:
			hdev->def_page_scan_int = TLV_GET_LE16(buffer);
			break;
		case 0x0002:
			hdev->def_page_scan_window = TLV_GET_LE16(buffer);
			break;
		case 0x0003:
			hdev->def_inq_scan_type = TLV_GET_LE16(buffer);
			break;
		case 0x0004:
			hdev->def_inq_scan_int = TLV_GET_LE16(buffer);
			break;
		case 0x0005:
			hdev->def_inq_scan_window = TLV_GET_LE16(buffer);
			break;
		case 0x0006:
			hdev->def_br_lsto = TLV_GET_LE16(buffer);
			break;
		case 0x0007:
			hdev->def_page_timeout = TLV_GET_LE16(buffer);
			break;
		case 0x0008:
			hdev->sniff_min_interval = TLV_GET_LE16(buffer);
			break;
		case 0x0009:
			hdev->sniff_max_interval = TLV_GET_LE16(buffer);
			break;
		case 0x000a:
			hdev->le_adv_min_interval = TLV_GET_LE16(buffer);
			break;
		case 0x000b:
			hdev->le_adv_max_interval = TLV_GET_LE16(buffer);
			break;
		case 0x000c:
			hdev->def_multi_adv_rotation_duration =
							   TLV_GET_LE16(buffer);
			break;
		case 0x000d:
			hdev->le_scan_interval = TLV_GET_LE16(buffer);
			break;
		case 0x000e:
			hdev->le_scan_window = TLV_GET_LE16(buffer);
			break;
		case 0x000f:
			hdev->le_scan_int_suspend = TLV_GET_LE16(buffer);
			break;
		case 0x0010:
			hdev->le_scan_window_suspend = TLV_GET_LE16(buffer);
			break;
		case 0x0011:
			hdev->le_scan_int_discovery = TLV_GET_LE16(buffer);
			break;
		case 0x00012:
			hdev->le_scan_window_discovery = TLV_GET_LE16(buffer);
			break;
		case 0x00013:
			hdev->le_scan_int_adv_monitor = TLV_GET_LE16(buffer);
			break;
		case 0x00014:
			hdev->le_scan_window_adv_monitor = TLV_GET_LE16(buffer);
			break;
		case 0x00015:
			hdev->le_scan_int_connect = TLV_GET_LE16(buffer);
			break;
		case 0x00016:
			hdev->le_scan_window_connect = TLV_GET_LE16(buffer);
			break;
		case 0x00017:
			hdev->le_conn_min_interval = TLV_GET_LE16(buffer);
			break;
		case 0x00018:
			hdev->le_conn_max_interval = TLV_GET_LE16(buffer);
			break;
		case 0x00019:
			hdev->le_conn_latency = TLV_GET_LE16(buffer);
			break;
		case 0x0001a:
			hdev->le_supv_timeout = TLV_GET_LE16(buffer);
			break;
		case 0x0001b:
			hdev->def_le_autoconnect_timeout =
					msecs_to_jiffies(TLV_GET_LE16(buffer));
			break;
		case 0x0001c:
			hdev->eir_max_name_len = TLV_GET_LE16(buffer);
			break;
		case 0x0001d:
			hdev->advmon_allowlist_duration =
							TLV_GET_LE16(buffer);
			break;
		case 0x0001e:
			hdev->advmon_no_filter_duration =
							TLV_GET_LE16(buffer);
			break;
		case 0x0001f:
			hdev->enable_advmon_interleave_scan =
							TLV_GET_LE16(buffer);
			break;
		default:
			bt_dev_warn(hdev, "unsupported parameter %u", type);
			break;
		}

		buffer_left -= exp_len;
		buffer += exp_len;
	}

	return mgmt_cmd_status(sk, hdev->id,
			       MGMT_OP_SET_DEF_SYSTEM_CONFIG,
			       MGMT_STATUS_SUCCESS);
}

int read_def_runtime_config(struct sock *sk, struct hci_dev *hdev, void *data,
			    u16 data_len)
{
	bt_dev_dbg(hdev, "sock %p", sk);

	return mgmt_cmd_complete(sk, hdev->id,
				 MGMT_OP_READ_DEF_RUNTIME_CONFIG, 0, NULL, 0);
}

int set_def_runtime_config(struct sock *sk, struct hci_dev *hdev, void *data,
			   u16 data_len)
{
	bt_dev_dbg(hdev, "sock %p", sk);

	return mgmt_cmd_status(sk, hdev->id, MGMT_OP_SET_DEF_SYSTEM_CONFIG,
			       MGMT_STATUS_INVALID_PARAMS);
}
