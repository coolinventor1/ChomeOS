// SPDX-License-Identifier: GPL-2.0 OR BSD-3-Clause
/* Copyright(c) 2018-2019  Realtek Corporation
 */

#include "main.h"
#include "fw.h"
#include "wow.h"
#include "reg.h"
#include "debug.h"
#include "mac.h"
#include "ps.h"

void rtw_gate_bb(struct rtw_dev *rtwdev, bool stop, u8 *txpause)
{
	if (stop) {
		if (!check_hw_ready(rtwdev, REG_BCNQ_INFO, BIT_MGQ_CPU_EMPTY,
				    1))
			rtw_err(rtwdev, "Polling MGQ_CPU empty fail!\n");

		*txpause = rtw_read8(rtwdev, REG_TXPAUSE);
		rtw_write8(rtwdev, REG_TXPAUSE, 0xff);
		rtw_write8_clr(rtwdev, REG_SYS_FUNC_EN, BIT_FEN_BB_RSTB);

		rtw_dbg(rtwdev, RTW_DBG_FW, "BB gated: 0x%02x, store TXPAUSE: %02x\n",
			rtw_read8(rtwdev, REG_SYS_FUNC_EN), *txpause);

	} else {
		rtw_write8_set(rtwdev, REG_SYS_FUNC_EN, BIT_FEN_BB_RSTB);
		rtw_write8(rtwdev, REG_TXPAUSE, *txpause);

		rtw_dbg(rtwdev, RTW_DBG_FW, "BB release: 0x%02x, recover TXPAUSE:%02x\n",
			rtw_read8(rtwdev, 0x2), *txpause);
	}
}

void rtw_config_rx_dma(struct rtw_dev *rtwdev, bool pause)
{
	bool res;

	if (pause) {
		rtw_write32_set(rtwdev, REG_RXPKT_NUM, BIT_RW_RELEASE_EN);
		res = check_hw_ready(rtwdev, REG_RXPKT_NUM, BIT_RXDMA_IDLE, 1);
		if (!res)
			rtw_err(rtwdev, "pause rx dma error, RXPKT_NUM %x\n",
				rtw_read16(rtwdev, REG_RXPKTNUM));
	} else {
		rtw_write32_clr(rtwdev, REG_RXPKT_NUM, BIT_RW_RELEASE_EN);
	}
}

bool rtw_check_wow_ctrl(struct rtw_dev *rtwdev, bool enable)
{
	bool res = false;
	bool chk_fe1, chk_rxpkt_num;
	int i = 0;

	if (enable) {
		for (i = 0; i < 5 ; i++) {
			res = check_hw_ready(rtwdev, REG_MCUTST_II, 0xff000000,
					     0);
			if (res)
				break;
		}
	} else {
		chk_fe1 = check_hw_ready(rtwdev, REG_FE1IMR,
					 BIT_FS_RXDONE_INT_EN, 0);
		chk_rxpkt_num = check_hw_ready(rtwdev, REG_RXPKT_NUM,
					       BIT_RW_RELEASE_EN, 0);
		if (chk_fe1 && chk_rxpkt_num)
			res = true;
	}
	if (!res)
		rtw_err(rtwdev, "check_wow_ctrl %s fail\n",
			enable ? "enable" : "disable");

	return res;
}

void rtw_wake_up_reason(struct rtw_dev *rtwdev)
{
	u8 reason;

	reason = rtw_read8(rtwdev, REG_WOWLAN_WAKE_REASON);

	rtw_dbg(rtwdev, RTW_DBG_FW, "Wakeup Reason %x\n", reason);

	if (reason == RTW_WOW_RSN_RX_GTK)
		rtw_dbg(rtwdev, RTW_DBG_FW, "Rx GTK\n");
	else if (reason == RTW_WOW_RSN_RX_DISASSOC)
		rtw_dbg(rtwdev, RTW_DBG_FW, "Rx disassoc\n");
	else if (reason == RTW_WOW_RSN_RX_DEAUTH)
		rtw_dbg(rtwdev, RTW_DBG_FW, "Rx deauth\n");
	else if (reason == RTW_WOW_RSN_RX_MAGIC_PKT)
		rtw_dbg(rtwdev, RTW_DBG_FW, "Rx magic packet\n");
	else if (reason == RTW_WOW_RSN_RX_UNICAST_PKT)
		rtw_dbg(rtwdev, RTW_DBG_FW, "Rx unicast packet\n");
	else
		rtw_err(rtwdev, "Unknown reason %x\n", reason);
}

void rtw_wow_fw_media_status_iter(void *data, struct ieee80211_sta *sta)
{
	struct rtw_sta_info *si = (struct rtw_sta_info *)sta->drv_priv;
	struct rtw_fw_media_status_iter_data *iter_data = data;
	struct rtw_dev *rtwdev = iter_data->rtwdev;

	rtw_fw_media_status_report(rtwdev, si->mac_id, iter_data->connect);
}

void rtw_wow_fw_media_status(struct rtw_dev *rtwdev, bool connect)
{
	struct rtw_fw_media_status_iter_data data = {};

	data.rtwdev = rtwdev;
	data.connect = connect;

	rtw_iterate_stas_atomic(rtwdev, rtw_wow_fw_media_status_iter,
				&data);
}

void rtw_wow_suspend_linked(struct rtw_dev *rtwdev, struct ieee80211_vif *vif,
			    struct cfg80211_wowlan *wowlan)
{
	struct rtw_vif *rtwvif = (struct rtw_vif *)vif->drv_priv;
	struct rtw_fw_state *fw = &rtwdev->wow_fw;
	struct rtw_fw_wow_keep_alive_para keep_alive_para = {
		.enable = true,
		.adopt = true,
		.pkt_type = 0,
		.period = 5,
	};
	u8 txpause_status;
	int ret;

	cancel_delayed_work_sync(&rtwdev->watch_dog_work);
	cancel_work_sync(&rtwdev->c2h_work);

	rtw_leave_lps(rtwdev, rtwvif);

	rtw_hci_stop(rtwdev);

	rtw_flag_clear(rtwdev, RTW_FLAG_RUNNING);
	rtw_flag_clear(rtwdev, RTW_FLAG_FW_RUNNING);

	rtw_gate_bb(rtwdev, true, &txpause_status);

	rtw_hci_setup(rtwdev);

	if (!fw->firmware) {
		rtw_err(rtwdev, "failed to load wow firmware\n");
		return;
	}

	ret = rtw_download_firmware(rtwdev, fw);

	if (ret) {
		rtw_err(rtwdev, "failed to download wow firmware\n");
		return;
	}

	rtw_wow_fw_media_status(rtwdev, true);
	rtw_config_rx_dma(rtwdev, true);

	rtw_reset_rsvd_page(rtwdev);
	rtw_add_rsvd_page(rtwdev, RSVD_PS_POLL, true);
	rtw_add_rsvd_page(rtwdev, RSVD_QOS_NULL, true);
	rtw_add_rsvd_page(rtwdev, RSVD_NULL, true);
	ret = rtw_fw_download_rsvd_page(rtwdev, vif);

	if (ret) {
		rtw_err(rtwdev, "failed to download wow rsvd_page\n");
		return;
	}

	/* successs to set wow */
	rtwdev->wow_vif = vif;
	rtwdev->suspend_mode = RTW_SUSPEND_LINKED;

	rtw_send_rsvd_page_h2c(rtwdev);

	rtw_fw_set_wowlan_ctrl_cmd(rtwdev, true);
	rtw_fw_set_remote_wake_ctrl_cmd(rtwdev, true);
	rtw_fw_set_keep_alive_cmd(rtwdev, &keep_alive_para);

	rtw_check_wow_ctrl(rtwdev, true);

	/* Invoid SE0 reset MAC core */
	rtw_write8(rtwdev, REG_RSV_CTRL, BIT_WLOCK_1C_B6);
	rtw_write8(rtwdev, REG_RSV_CTRL, BIT_WLOCK_1C_B6 | BIT_R_DIS_PRST);
	rtw_gate_bb(rtwdev, false, &txpause_status);
}

void rtw_wow_suspend(void *data, u8 *mac, struct ieee80211_vif *vif)
{
	struct rtw_wow_iter_data *iter_data = data;
	struct rtw_dev *rtwdev = iter_data->rtwdev;
	struct cfg80211_wowlan *wowlan = iter_data->wowlan;
	struct rtw_vif *rtwvif = (struct rtw_vif *)vif->drv_priv;

	if (vif->type != NL80211_IFTYPE_STATION)
		return;

	if (rtwdev->suspend_mode != RTW_SUSPEND_IDLE)
		return;

	if (rtwvif->net_type == RTW_NET_MGD_LINKED)
		rtw_wow_suspend_linked(rtwdev, vif, wowlan);
}

int rtw_wow_resume_linked(struct rtw_dev *rtwdev, struct ieee80211_vif *vif)
{
	struct rtw_fw_state *fw = &rtwdev->fw;
	struct rtw_fw_wow_keep_alive_para keep_alive_para = {0};
	u8 txpause_status;
	int ret;

	rtw_wake_up_reason(rtwdev);

	rtw_fw_set_wowlan_ctrl_cmd(rtwdev, false);
	rtw_fw_set_remote_wake_ctrl_cmd(rtwdev, false);
	rtw_fw_set_keep_alive_cmd(rtwdev, &keep_alive_para);
	rtw_check_wow_ctrl(rtwdev, false);
	rtw_gate_bb(rtwdev, true, &txpause_status);

	rtw_config_rx_dma(rtwdev, false);

	rtw_hci_setup(rtwdev);

	ret = rtw_download_firmware(rtwdev, fw);

	if (ret) {
		rtw_warn(rtwdev, "download normal firmware fail\n");
		return -ENOTSUPP;
	}

	rtw_wow_fw_media_status(rtwdev, true);

	rtw_reset_rsvd_page(rtwdev);
	rtw_add_rsvd_page(rtwdev, RSVD_PS_POLL, true);
	rtw_add_rsvd_page(rtwdev, RSVD_QOS_NULL, true);
	rtw_add_rsvd_page(rtwdev, RSVD_NULL, true);

	rtw_fw_download_rsvd_page(rtwdev, vif);

	rtw_send_rsvd_page_h2c(rtwdev);

	rtw_gate_bb(rtwdev, false, &txpause_status);

	/* restore RCR Setting */
	rtw_write32(rtwdev, REG_RCR, rtwdev->hal.rcr);

	rtw_hci_start(rtwdev);

	rtw_flag_set(rtwdev, RTW_FLAG_RUNNING);

	ieee80211_queue_delayed_work(rtwdev->hw, &rtwdev->watch_dog_work,
				     RTW_WATCH_DOG_DELAY_TIME);

	return 0;
}

int rtw_wow_resume(struct rtw_dev *rtwdev, struct ieee80211_vif *vif)
{
	struct rtw_vif *rtwvif = (struct rtw_vif *)vif->drv_priv;
	int ret = 0;

	if (rtwvif->net_type == RTW_NET_MGD_LINKED)
		ret = rtw_wow_resume_linked(rtwdev, vif);

	return ret;
}
