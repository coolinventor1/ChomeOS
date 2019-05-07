/*
 * Copyright (c) 2019 The Linux Foundation. All rights reserved.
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

#ifndef _VENDOR_H_
#define _VENDOR_H_

#include <linux/kernel.h>

void ath10k_vendor_register(struct ath10k *ar);

/*
 * This file is a registry of identifier assignments from the Qualcomm Atheros
 * OUI 00:13:74 for purposes other than MAC address assignment. New identifiers
 * can be assigned through normal review process for changes to the upstream
 * hostap.git repository.
 */

#define OUI_QCA 0x001374

/**
 * enum qca_nl80211_vendor_subcmds - QCA nl80211 vendor command identifiers
 *
 * @QCA_NL80211_VENDOR_SUBCMD_UNSPEC: Reserved value 0
 *
 * @QCA_NL80211_VENDOR_SUBCMD_TEST: Test command/event
 *
 * @QCA_NL80211_VENDOR_SUBCMD_DYNAMIC_SAR_CONFIGURE: Set the Specific
 *      Absorption Rate (SAR) power limits.
 *      enum qca_vendor_attr_dynamic_sar_configure
 *      attributes are used with this command.
 *
 */
enum qca_nl80211_vendor_subcmds {
	QCA_NL80211_VENDOR_SUBCMD_UNSPEC = 0,
	QCA_NL80211_VENDOR_SUBCMD_TEST = 1,
	QCA_NL80211_VENDOR_SUBCMD_DYNAMIC_SAR_CONFIGURE = 181,
};

/**
 * enum qca_vendor_attr_dynamic_sar_configure - Attributes for dynamic SAR power limits
 *
 * @QCA_WLAN_VENDOR_ATTR_DYNAMIC_SAR_CONFIGURE_2G:
 *	which specifies the number of SAR power limit specifications
 *	of 2.4G band (u32)
 *
 * @QCA_WLAN_VENDOR_ATTR_DYNAMIC_SAR_CONFIGURE_5G_1:
 *	which specifies the number of SAR power limit specifications
 *	of 5G band 1(5150 ~ 5250) (u32)
 *
 * @QCA_WLAN_VENDOR_ATTR_DYNAMIC_SAR_CONFIGURE_5G_2:
 *	which specifies the number of SAR power limit specifications
 *	of 5G band 2(5250 ~ 5725) (u32)
 *
 * @QCA_WLAN_VENDOR_ATTR_DYNAMIC_SAR_CONFIGURE_5G_3:
 *	which specifies the number of SAR power limit specifications
 *	of 5G band 3(5725 ~ 5850) (u32)
 *
 * @QCA_WLAN_VENDOR_ATTR_DYNAMIC_SAR_CONFIGURE_5G_4:
 *	which specifies the number of SAR power limit specifications
 *	of 5G band 4(5850 ~ 5925) (u32)
 *
 */
enum qca_vendor_attr_dynamic_sar_configure {
	QCA_WLAN_VENDOR_ATTR_DYNAMIC_SAR_CONFIGURE_INVALID = 0,
	QCA_WLAN_VENDOR_ATTR_DYNAMIC_SAR_CONFIGURE_24G = 1,
	QCA_WLAN_VENDOR_ATTR_DYNAMIC_SAR_CONFIGURE_5G_1 = 2,
	QCA_WLAN_VENDOR_ATTR_DYNAMIC_SAR_CONFIGURE_5G_2 = 3,
	QCA_WLAN_VENDOR_ATTR_DYNAMIC_SAR_CONFIGURE_5G_3 = 4,
	QCA_WLAN_VENDOR_ATTR_DYNAMIC_SAR_CONFIGURE_5G_4 = 5,

	QCA_WLAN_VENDOR_ATTR_DYNAMIC_SAR_CONFIGURE_AFTER_LAST,
	QCA_WLAN_VENDOR_ATTR_DYNAMIC_SAR_CONFIGURE_MAX =
		QCA_WLAN_VENDOR_ATTR_DYNAMIC_SAR_CONFIGURE_AFTER_LAST - 1
};

#endif /* _VENDOR_H_ */
