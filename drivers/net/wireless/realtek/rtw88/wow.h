/* SPDX-License-Identifier: GPL-2.0 OR BSD-3-Clause */
/* Copyright(c) 2018-2019  Realtek Corporation
 */

#ifndef __RTW_WOW_H__
#define __RTW_WOW_H__

struct rtw_wow_iter_data {
	struct rtw_dev *rtwdev;
	struct cfg80211_wowlan *wowlan;
};

enum rtw_suspend_mode {
	RTW_SUSPEND_IDLE = 0x0,
	RTW_SUSPEND_LINKED = 0x01,
	RTW_SUSPEND_NO_LINK = 0x02,
};

enum rtw_wake_reason {
	RTW_WOW_RSN_RX_GTK = 0x2,
	RTW_WOW_RSN_RX_DISASSOC = 0x4,
	RTW_WOW_RSN_RX_DEAUTH = 0x8,
	RTW_WOW_RSN_RX_MAGIC_PKT = 0x21,
	RTW_WOW_RSN_RX_UNICAST_PKT = 0x22,
};

struct rtw_fw_media_status_iter_data {
	struct rtw_dev *rtwdev;
	u8 connect;
};

void rtw_wow_suspend(void *data, u8 *mac, struct ieee80211_vif *vif);
int rtw_wow_resume(struct rtw_dev *rtwdev, struct ieee80211_vif *vif);
#endif
