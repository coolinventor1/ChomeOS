/*
 * Copyright (c) 2019, The Linux Foundation. All rights reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
 * ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
 * ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
 * OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 */

#include <net/netlink.h>

#include "core.h"
#include "debug.h"

static const struct nla_policy
ath10k_vendor_dynamic_sar_attr_policy
[QCA_WLAN_VENDOR_ATTR_DYNAMIC_SAR_CONFIGURE_MAX + 1] = {
	[QCA_WLAN_VENDOR_ATTR_DYNAMIC_SAR_CONFIGURE_24G] = { .type = NLA_U32 },
	[QCA_WLAN_VENDOR_ATTR_DYNAMIC_SAR_CONFIGURE_5G_1] = { .type = NLA_U32 },
	[QCA_WLAN_VENDOR_ATTR_DYNAMIC_SAR_CONFIGURE_5G_2] = { .type = NLA_U32 },
	[QCA_WLAN_VENDOR_ATTR_DYNAMIC_SAR_CONFIGURE_5G_3] = { .type = NLA_U32 },
	[QCA_WLAN_VENDOR_ATTR_DYNAMIC_SAR_CONFIGURE_5G_4] = { .type = NLA_U32 }
};

static inline int ath10k_nla_parse(struct nlattr **tb,
				   int maxtype,
				   const struct nlattr *head,
				   int len,
				   const struct nla_policy *policy)
{
	return nla_parse(tb, maxtype, head, len, policy, NULL);
}

static int ath10k_vendor_set_dynamic_sar_power_limits(struct wiphy *wiphy,
						      struct wireless_dev *wdev,
						      const void *data,
						      int data_len)
{
	int ret = 0;
	struct ieee80211_hw *hw = wiphy_to_ieee80211_hw(wiphy);
	struct ath10k *ar = hw->priv;
	struct nlattr *tb[QCA_WLAN_VENDOR_ATTR_DYNAMIC_SAR_CONFIGURE_MAX + 1];

	if (ath10k_nla_parse(tb, QCA_WLAN_VENDOR_ATTR_DYNAMIC_SAR_CONFIGURE_MAX,
			     data, data_len,
			     ath10k_vendor_dynamic_sar_attr_policy)) {
		ath10k_warn(ar, "invalid attr\n");
		return -EINVAL;
	}

	if (tb[QCA_WLAN_VENDOR_ATTR_DYNAMIC_SAR_CONFIGURE_24G]) {
		u32 txp =
			nla_get_u32(tb[QCA_WLAN_VENDOR_ATTR_DYNAMIC_SAR_CONFIGURE_24G]);

		if (txp > ar->hw_max_tx_power)
			return -EINVAL;
		ar->tx_power_2g_limit = txp;
	}

	if (tb[QCA_WLAN_VENDOR_ATTR_DYNAMIC_SAR_CONFIGURE_5G_1]) {
		u32 txp =
			nla_get_u32(tb[QCA_WLAN_VENDOR_ATTR_DYNAMIC_SAR_CONFIGURE_5G_1]);

		if (txp > ar->hw_max_tx_power)
			return -EINVAL;
		ar->tx_power_5g_limit[0] = txp;
	}

	if (tb[QCA_WLAN_VENDOR_ATTR_DYNAMIC_SAR_CONFIGURE_5G_2]) {
		u32 txp =
			nla_get_u32(tb[QCA_WLAN_VENDOR_ATTR_DYNAMIC_SAR_CONFIGURE_5G_2]);

		if (txp > ar->hw_max_tx_power)
			return -EINVAL;
		ar->tx_power_5g_limit[1] = txp;
	}

	if (tb[QCA_WLAN_VENDOR_ATTR_DYNAMIC_SAR_CONFIGURE_5G_3]) {
		u32 txp =
			nla_get_u32(tb[QCA_WLAN_VENDOR_ATTR_DYNAMIC_SAR_CONFIGURE_5G_3]);

		if (txp > ar->hw_max_tx_power)
			return -EINVAL;
		ar->tx_power_5g_limit[2] = txp;
	}

	if (tb[QCA_WLAN_VENDOR_ATTR_DYNAMIC_SAR_CONFIGURE_5G_4]) {
		u32 txp =
			nla_get_u32(tb[QCA_WLAN_VENDOR_ATTR_DYNAMIC_SAR_CONFIGURE_5G_4]);

		if (txp > ar->hw_max_tx_power)
			return -EINVAL;
		ar->tx_power_5g_limit[3] = txp;
	}

	ar->tx_power_valid = true;
	ath10k_core_set_sar_power_limit(ar);

	ath10k_dbg(ar, ATH10K_DBG_BOOT, "vendor sar power: max:%d,min:%d,2g:%d 5g_1:%d 5g_2:%d 5g_3:%d 5g_4:%d\n",
		   ar->hw_max_tx_power,
		   ar->hw_min_tx_power,
		   ar->tx_power_2g_limit,
		   ar->tx_power_5g_limit[0],
		   ar->tx_power_5g_limit[1],
		   ar->tx_power_5g_limit[2],
		   ar->tx_power_5g_limit[3]);

	return ret;
}

static const struct wiphy_vendor_command ath10k_vendor_commands[] = {
	{
		.info = {
			.vendor_id = OUI_QCA,
			.subcmd = QCA_NL80211_VENDOR_SUBCMD_DYNAMIC_SAR_CONFIGURE,
		},
		.flags = WIPHY_VENDOR_CMD_NEED_NETDEV |
			 WIPHY_VENDOR_CMD_NEED_WDEV |
			 WIPHY_VENDOR_CMD_NEED_RUNNING,
		.doit = ath10k_vendor_set_dynamic_sar_power_limits,
	}
};

void ath10k_vendor_register(struct ath10k *ar)
{
	ar->hw->wiphy->vendor_commands = ath10k_vendor_commands;
	ar->hw->wiphy->n_vendor_commands = ARRAY_SIZE(ath10k_vendor_commands);
}

