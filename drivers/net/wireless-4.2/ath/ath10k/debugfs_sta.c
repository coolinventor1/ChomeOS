/*
 * Copyright (c) 2014 Qualcomm Atheros, Inc.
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

#include "core.h"
#include "wmi-ops.h"
#include "wmi.h"
#include "debug.h"

static char ath10k_map_rate_code_number(u8 rate, u8 pream)
{
	u8 i;
	u8 legacy_rates[] = {TX_CCK_RATE_1_MBPS, TX_CCK_RATE_2_MBPS,
			     TX_CCK_RATE_5_5_MBPS, TX_CCK_RATE_11_MBPS,
			     TX_OFDM_RATE_6_MBPS, TX_OFDM_RATE_9_MBPS,
			     TX_OFDM_RATE_12_MBPS, TX_OFDM_RATE_18_MBPS,
			     TX_OFDM_RATE_24_MBPS, TX_OFDM_RATE_36_MBPS,
			     TX_OFDM_RATE_48_MBPS, TX_OFDM_RATE_54_MBPS};

	/* For CCK 5.5Mbps firmware sends rate as 6 */
	if (pream == WMI_RATE_PREAMBLE_CCK && rate == 6)
		rate = TX_CCK_RATE_5_5_MBPS;

	for (i = 0; i < LEGACY_RATE_NUM; i++) {
		if (rate == legacy_rates[i])
			break;
	}

	return i;
}

void ath10k_update_peer_tx_stats(struct ath10k *ar,
				 struct ath10k_sta *arsta,
				 struct ath10k_per_peer_tx_stats *peer_stats)
{
	u8 pream, bw, mcs, nss, rate, pkts;
	int i;
	struct ath10k_tx_stats *tx_stats;
	bool legacy_rate;

	spin_lock_bh(&ar->data_lock);
	tx_stats = &arsta->tx_stats;
	pkts = peer_stats->tx_ppdu_cnt;

	for (i = 0; i < pkts; i++) {
		bw = ATH10K_HW_BW(peer_stats->flags[i]);
		pream = ATH10K_HW_PREAMBLE(peer_stats->ratecode[i]);
		nss = ATH10K_HW_NSS(peer_stats->ratecode[i]) - 1;
		tx_stats->ba_fails += ATH10K_HW_BA_FAIL(peer_stats->flags[i]);
		legacy_rate = ((pream == WMI_RATE_PREAMBLE_CCK) ||
			       (pream == WMI_RATE_PREAMBLE_OFDM));

		if (legacy_rate) {
			rate = ATH10K_HW_LEGACY_RATE(peer_stats->ratecode[i]);
			mcs = ath10k_map_rate_code_number(rate, pream);
			if (mcs == LEGACY_RATE_NUM)
				continue;
		} else {
			mcs = ATH10K_HW_MCS_RATE(peer_stats->ratecode[i]);
		}

		if (ATH10K_HW_AMPDU(peer_stats->flags[i])) {
			tx_stats->ampdu_bytes_bw[bw] +=
				__le16_to_cpu(peer_stats->success_bytes[i]) +
				__le16_to_cpu(peer_stats->retry_bytes[i]);
			tx_stats->ampdu_bytes_nss[nss] +=
				__le16_to_cpu(peer_stats->success_bytes[i]) +
				__le16_to_cpu(peer_stats->retry_bytes[i]);
			tx_stats->ampdu_pkts_bw[bw] +=
					(peer_stats->success_pkts[i] +
					 peer_stats->retry_pkts[i]);
			tx_stats->ampdu_pkts_nss[nss] +=
					(peer_stats->success_pkts[i] +
					 peer_stats->retry_pkts[i]);
			if (legacy_rate) {
				tx_stats->ampdu_bytes_legacy_rates[mcs] +=
				__le16_to_cpu(peer_stats->success_bytes[i]) +
				__le16_to_cpu(peer_stats->retry_bytes[i]);
				tx_stats->ampdu_pkts_legacy_rates[mcs] +=
						(peer_stats->success_pkts[i] +
						 peer_stats->retry_pkts[i]);
			} else {
				tx_stats->ampdu_bytes_mcs[mcs] +=
				__le16_to_cpu(peer_stats->success_bytes[i]) +
				__le16_to_cpu(peer_stats->retry_bytes[i]);
				tx_stats->ampdu_pkts_mcs[mcs] +=
						(peer_stats->success_pkts[i] +
						 peer_stats->retry_pkts[i]);
			}
		} else {
			tx_stats->succ_bytes_bw[bw] +=
				__le16_to_cpu(peer_stats->success_bytes[i]);
			tx_stats->succ_bytes_nss[nss] +=
				__le16_to_cpu(peer_stats->success_bytes[i]);
			tx_stats->succ_pkts_bw[bw] +=
					(peer_stats->success_pkts[i]);
			tx_stats->succ_pkts_nss[nss] +=
					(peer_stats->success_pkts[i]);
			tx_stats->fail_bytes_bw[bw] +=
				__le16_to_cpu(peer_stats->failed_bytes[i]);
			tx_stats->fail_bytes_nss[nss] +=
				__le16_to_cpu(peer_stats->failed_bytes[i]);
			tx_stats->fail_pkts_bw[bw] +=
					(peer_stats->failed_pkts[i]);
			tx_stats->fail_pkts_nss[nss] +=
					(peer_stats->failed_pkts[i]);
			tx_stats->retry_bytes_bw[bw] +=
				__le16_to_cpu(peer_stats->retry_bytes[i]);
			tx_stats->retry_bytes_nss[nss] +=
				__le16_to_cpu(peer_stats->retry_bytes[i]);
			tx_stats->retry_pkts_bw[bw] +=
					(peer_stats->retry_pkts[i]);
			tx_stats->retry_pkts_nss[nss] +=
					(peer_stats->retry_pkts[i]);
			tx_stats->total_bytes_bw[bw] +=
				__le16_to_cpu(peer_stats->success_bytes[i]) +
				__le16_to_cpu(peer_stats->failed_bytes[i]) +
				__le16_to_cpu(peer_stats->retry_bytes[i]);
			tx_stats->total_bytes_nss[nss] +=
				__le16_to_cpu(peer_stats->success_bytes[i]) +
				__le16_to_cpu(peer_stats->failed_bytes[i]) +
				__le16_to_cpu(peer_stats->retry_bytes[i]);
			tx_stats->total_pkts_bw[bw] +=
					(peer_stats->success_pkts[i] +
					peer_stats->failed_pkts[i] +
					peer_stats->retry_pkts[i]);
			tx_stats->total_pkts_nss[nss] +=
					(peer_stats->success_pkts[i] +
					peer_stats->failed_pkts[i] +
					peer_stats->retry_pkts[i]);
			if (legacy_rate) {
				tx_stats->succ_bytes_legacy_rates[mcs] +=
					__le16_to_cpu(peer_stats->success_bytes[i]);
				tx_stats->succ_pkts_legacy_rates[mcs] +=
					(peer_stats->success_pkts[i]);
				tx_stats->fail_bytes_legacy_rates[mcs] +=
					__le16_to_cpu(peer_stats->failed_bytes[i]);
				tx_stats->fail_pkts_legacy_rates[mcs] +=
					(peer_stats->failed_pkts[i]);
				tx_stats->retry_bytes_legacy_rates[mcs] +=
					__le16_to_cpu(peer_stats->retry_bytes[i]);
				tx_stats->retry_pkts_legacy_rates[mcs] +=
					(peer_stats->retry_pkts[i]);
				tx_stats->total_bytes_legacy_rates[mcs] +=
					__le16_to_cpu(peer_stats->success_bytes[i]) +
					__le16_to_cpu(peer_stats->failed_bytes[i]) +
					__le16_to_cpu(peer_stats->retry_bytes[i]);
				tx_stats->total_pkts_legacy_rates[mcs] +=
					(peer_stats->success_pkts[i] +
					peer_stats->failed_pkts[i] +
					peer_stats->retry_pkts[i]);
			} else {
				tx_stats->succ_bytes_mcs[mcs] +=
				__le16_to_cpu(peer_stats->success_bytes[i]);
				tx_stats->succ_pkts_mcs[mcs] +=
					(peer_stats->success_pkts[i]);
				tx_stats->fail_bytes_mcs[mcs] +=
					__le16_to_cpu(peer_stats->failed_bytes[i]);
				tx_stats->fail_pkts_mcs[mcs] +=
					(peer_stats->failed_pkts[i]);
				tx_stats->retry_bytes_mcs[mcs] +=
					__le16_to_cpu(peer_stats->retry_bytes[i]);
				tx_stats->retry_pkts_mcs[mcs] +=
					(peer_stats->retry_pkts[i]);
				tx_stats->total_bytes_mcs[mcs] +=
					__le16_to_cpu(peer_stats->success_bytes[i]) +
					__le16_to_cpu(peer_stats->failed_bytes[i]) +
					__le16_to_cpu(peer_stats->retry_bytes[i]);
				tx_stats->total_pkts_mcs[mcs] +=
					(peer_stats->success_pkts[i] +
					peer_stats->failed_pkts[i] +
					peer_stats->retry_pkts[i]);
			}
		}
	}
	tx_stats->tx_duration += __le32_to_cpu(peer_stats->tx_duration);
	spin_unlock_bh(&ar->data_lock);
}

void ath10k_sta_update_rx_duration(struct ath10k *ar, struct list_head *head)
{	struct ieee80211_sta *sta;
	struct ath10k_fw_stats_peer *peer;
	struct ath10k_sta *arsta;

	rcu_read_lock();
	list_for_each_entry(peer, head, list) {
		sta = ieee80211_find_sta_by_ifaddr(ar->hw, peer->peer_macaddr,
						   NULL);
		if (!sta)
			continue;
		arsta = (struct ath10k_sta *)sta->drv_priv;
		arsta->rx_duration += (u64)peer->rx_duration;
	}
	rcu_read_unlock();
}

static ssize_t ath10k_dbg_sta_read_aggr_mode(struct file *file,
					     char __user *user_buf,
					     size_t count, loff_t *ppos)
{
	struct ieee80211_sta *sta = file->private_data;
	struct ath10k_sta *arsta = (struct ath10k_sta *)sta->drv_priv;
	struct ath10k *ar = arsta->arvif->ar;
	char buf[32];
	int len = 0;

	mutex_lock(&ar->conf_mutex);
	len = scnprintf(buf, sizeof(buf) - len, "aggregation mode: %s\n",
			(arsta->aggr_mode == ATH10K_DBG_AGGR_MODE_AUTO) ?
			"auto" : "manual");
	mutex_unlock(&ar->conf_mutex);

	return simple_read_from_buffer(user_buf, count, ppos, buf, len);
}

static ssize_t ath10k_dbg_sta_write_aggr_mode(struct file *file,
					      const char __user *user_buf,
					      size_t count, loff_t *ppos)
{
	struct ieee80211_sta *sta = file->private_data;
	struct ath10k_sta *arsta = (struct ath10k_sta *)sta->drv_priv;
	struct ath10k *ar = arsta->arvif->ar;
	u32 aggr_mode;
	int ret;

	if (kstrtouint_from_user(user_buf, count, 0, &aggr_mode))
		return -EINVAL;

	if (aggr_mode >= ATH10K_DBG_AGGR_MODE_MAX)
		return -EINVAL;

	mutex_lock(&ar->conf_mutex);
	if ((ar->state != ATH10K_STATE_ON) ||
	    (aggr_mode == arsta->aggr_mode)) {
		ret = count;
		goto out;
	}

	ret = ath10k_wmi_addba_clear_resp(ar, arsta->arvif->vdev_id, sta->addr);
	if (ret) {
		ath10k_warn(ar, "failed to clear addba session ret: %d\n", ret);
		goto out;
	}

	arsta->aggr_mode = aggr_mode;
out:
	mutex_unlock(&ar->conf_mutex);
	return ret;
}

static const struct file_operations fops_aggr_mode = {
	.read = ath10k_dbg_sta_read_aggr_mode,
	.write = ath10k_dbg_sta_write_aggr_mode,
	.open = simple_open,
	.owner = THIS_MODULE,
	.llseek = default_llseek,
};

static ssize_t ath10k_dbg_sta_write_addba(struct file *file,
					  const char __user *user_buf,
					  size_t count, loff_t *ppos)
{
	struct ieee80211_sta *sta = file->private_data;
	struct ath10k_sta *arsta = (struct ath10k_sta *)sta->drv_priv;
	struct ath10k *ar = arsta->arvif->ar;
	u32 tid, buf_size;
	int ret;
	char buf[64];

	simple_write_to_buffer(buf, sizeof(buf) - 1, ppos, user_buf, count);

	/* make sure that buf is null terminated */
	buf[sizeof(buf) - 1] = '\0';

	ret = sscanf(buf, "%u %u", &tid, &buf_size);
	if (ret != 2)
		return -EINVAL;

	/* Valid TID values are 0 through 15 */
	if (tid > HTT_DATA_TX_EXT_TID_MGMT - 2)
		return -EINVAL;

	mutex_lock(&ar->conf_mutex);
	if ((ar->state != ATH10K_STATE_ON) ||
	    (arsta->aggr_mode != ATH10K_DBG_AGGR_MODE_MANUAL)) {
		ret = count;
		goto out;
	}

	ret = ath10k_wmi_addba_send(ar, arsta->arvif->vdev_id, sta->addr,
				    tid, buf_size);
	if (ret) {
		ath10k_warn(ar, "failed to send addba request: vdev_id %u peer %pM tid %u buf_size %u\n",
			    arsta->arvif->vdev_id, sta->addr, tid, buf_size);
	}

	ret = count;
out:
	mutex_unlock(&ar->conf_mutex);
	return ret;
}

static const struct file_operations fops_addba = {
	.write = ath10k_dbg_sta_write_addba,
	.open = simple_open,
	.owner = THIS_MODULE,
	.llseek = default_llseek,
};

static ssize_t ath10k_dbg_sta_write_addba_resp(struct file *file,
					       const char __user *user_buf,
					       size_t count, loff_t *ppos)
{
	struct ieee80211_sta *sta = file->private_data;
	struct ath10k_sta *arsta = (struct ath10k_sta *)sta->drv_priv;
	struct ath10k *ar = arsta->arvif->ar;
	u32 tid, status;
	int ret;
	char buf[64];

	simple_write_to_buffer(buf, sizeof(buf) - 1, ppos, user_buf, count);

	/* make sure that buf is null terminated */
	buf[sizeof(buf) - 1] = '\0';

	ret = sscanf(buf, "%u %u", &tid, &status);
	if (ret != 2)
		return -EINVAL;

	/* Valid TID values are 0 through 15 */
	if (tid > HTT_DATA_TX_EXT_TID_MGMT - 2)
		return -EINVAL;

	mutex_lock(&ar->conf_mutex);
	if ((ar->state != ATH10K_STATE_ON) ||
	    (arsta->aggr_mode != ATH10K_DBG_AGGR_MODE_MANUAL)) {
		ret = count;
		goto out;
	}

	ret = ath10k_wmi_addba_set_resp(ar, arsta->arvif->vdev_id, sta->addr,
					tid, status);
	if (ret) {
		ath10k_warn(ar, "failed to send addba response: vdev_id %u peer %pM tid %u status%u\n",
			    arsta->arvif->vdev_id, sta->addr, tid, status);
	}
	ret = count;
out:
	mutex_unlock(&ar->conf_mutex);
	return ret;
}

static const struct file_operations fops_addba_resp = {
	.write = ath10k_dbg_sta_write_addba_resp,
	.open = simple_open,
	.owner = THIS_MODULE,
	.llseek = default_llseek,
};

static ssize_t ath10k_dbg_sta_write_delba(struct file *file,
					  const char __user *user_buf,
					  size_t count, loff_t *ppos)
{
	struct ieee80211_sta *sta = file->private_data;
	struct ath10k_sta *arsta = (struct ath10k_sta *)sta->drv_priv;
	struct ath10k *ar = arsta->arvif->ar;
	u32 tid, initiator, reason;
	int ret;
	char buf[64];

	simple_write_to_buffer(buf, sizeof(buf) - 1, ppos, user_buf, count);

	/* make sure that buf is null terminated */
	buf[sizeof(buf) - 1] = '\0';

	ret = sscanf(buf, "%u %u %u", &tid, &initiator, &reason);
	if (ret != 3)
		return -EINVAL;

	/* Valid TID values are 0 through 15 */
	if (tid > HTT_DATA_TX_EXT_TID_MGMT - 2)
		return -EINVAL;

	mutex_lock(&ar->conf_mutex);
	if ((ar->state != ATH10K_STATE_ON) ||
	    (arsta->aggr_mode != ATH10K_DBG_AGGR_MODE_MANUAL)) {
		ret = count;
		goto out;
	}

	ret = ath10k_wmi_delba_send(ar, arsta->arvif->vdev_id, sta->addr,
				    tid, initiator, reason);
	if (ret) {
		ath10k_warn(ar, "failed to send delba: vdev_id %u peer %pM tid %u initiator %u reason %u\n",
			    arsta->arvif->vdev_id, sta->addr, tid, initiator,
			    reason);
	}
	ret = count;
out:
	mutex_unlock(&ar->conf_mutex);
	return ret;
}

static const struct file_operations fops_delba = {
	.write = ath10k_dbg_sta_write_delba,
	.open = simple_open,
	.owner = THIS_MODULE,
	.llseek = default_llseek,
};

static ssize_t ath10k_dbg_sta_read_rx_duration(struct file *file,
					       char __user *user_buf,
					       size_t count, loff_t *ppos)
{
	struct ieee80211_sta *sta = file->private_data;
	struct ath10k_sta *arsta = (struct ath10k_sta *)sta->drv_priv;
	char buf[100];
	int len = 0;

	len = scnprintf(buf, sizeof(buf),
			"%llu usecs\n", arsta->rx_duration);

	return simple_read_from_buffer(user_buf, count, ppos, buf, len);
}

static const struct file_operations fops_rx_duration = {
	.read = ath10k_dbg_sta_read_rx_duration,
	.open = simple_open,
	.owner = THIS_MODULE,
	.llseek = default_llseek,
};

static ssize_t ath10k_dbg_sta_dump_tx_stats(struct file *file,
					       char __user *user_buf,
					       size_t count, loff_t *ppos)
{

	struct ieee80211_sta *sta = file->private_data;
	struct ath10k_sta *arsta = (struct ath10k_sta *)sta->drv_priv;
	char *buf;
	int len = 0, i, retval = 0, size = 2240;

	buf = kzalloc(size, GFP_KERNEL);
	if (buf == NULL)
		return -ENOMEM;

	len += scnprintf(buf + len, size - len, "LEGACY RATE PACKETS:\t");
	len += scnprintf(buf + len, size - len, "1Mbps\t2Mbps\t5.5Mbps\t11Mbps"
			"\t6Mbps\t9Mbps\t12Mbps\t18Mbps\t24Mbps\t36Mbps\t48Mbps"
			"\t54Mbps\n");
	len += scnprintf(buf + len, size - len, "Success packets:\t");
	for (i = 0; i < LEGACY_RATE_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.succ_pkts_legacy_rates[i]);
	len += scnprintf(buf + len, size - len, "\nRetry packets:  \t");
	for (i = 0; i < LEGACY_RATE_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.retry_pkts_legacy_rates[i]);
	len += scnprintf(buf + len, size - len, "\nFailed packets: \t");
	for (i = 0; i < LEGACY_RATE_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.fail_pkts_legacy_rates[i]);
	len += scnprintf(buf + len, size - len, "\nTotal packets:  \t");
	for (i = 0; i < LEGACY_RATE_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.total_pkts_legacy_rates[i]);
	len += scnprintf(buf + len, size - len, "\nAMPDU packets:  \t");
	for (i = 0; i < LEGACY_RATE_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.ampdu_pkts_legacy_rates[i]);

	len += scnprintf(buf + len, size - len, "\nLEGACY RATE BYTES:\n");
	len += scnprintf(buf + len, size - len, "Success bytes:\t\t");
	for (i = 0; i < LEGACY_RATE_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.succ_bytes_legacy_rates[i]);
	len += scnprintf(buf + len, size - len, "\nRetry bytes:  \t\t");
	for (i = 0; i < LEGACY_RATE_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.retry_bytes_legacy_rates[i]);
	len += scnprintf(buf + len, size - len, "\nFailed bytes: \t\t");
	for (i = 0; i < LEGACY_RATE_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.fail_bytes_legacy_rates[i]);
	len += scnprintf(buf + len, size - len, "\nTotal bytes:  \t\t");
	for (i = 0; i < LEGACY_RATE_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.total_bytes_legacy_rates[i]);
	len += scnprintf(buf + len, size - len, "\nAMPDU bytes:  \t\t");
	for (i = 0; i < LEGACY_RATE_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.ampdu_bytes_legacy_rates[i]);

	len += scnprintf(buf + len, size - len, "\nMCS RATE PACKETS: \t");
	len += scnprintf(buf + len, size - len, "MCS-0\tMCS-1\tMCS-2\tMCS-3"
			"\tMCS-4\tMCS-5\tMCS-6\tMCS-7\tMCS-8\tMCS-9\n");
	len += scnprintf(buf + len, size - len, "Success packets:\t");
	for (i = 0; i < VHT_MCS_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.succ_pkts_mcs[i]);
	len += scnprintf(buf + len, size - len, "\nRetry packets:  \t");
	for (i = 0; i < VHT_MCS_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.retry_pkts_mcs[i]);
	len += scnprintf(buf + len, size - len, "\nFailed packets: \t");
	for (i = 0; i < VHT_MCS_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.fail_pkts_mcs[i]);
	len += scnprintf(buf + len, size - len, "\nTotal packets:  \t");
	for (i = 0; i < VHT_MCS_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.total_pkts_mcs[i]);
	len += scnprintf(buf + len, size - len, "\nAMPDU packets:  \t");
	for (i = 0; i < VHT_MCS_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.ampdu_pkts_mcs[i]);

	len += scnprintf(buf + len, size - len, "\nMCS RATE BYTES: \n");
	len += scnprintf(buf + len, size - len, "Success bytes:\t\t");
	for (i = 0; i < VHT_MCS_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.succ_bytes_mcs[i]);
	len += scnprintf(buf + len, size - len, "\nRetry bytes:  \t\t");
	for (i = 0; i < VHT_MCS_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.retry_bytes_mcs[i]);
	len += scnprintf(buf + len, size - len, "\nFailed bytes: \t\t");
	for (i = 0; i < VHT_MCS_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.fail_bytes_mcs[i]);
	len += scnprintf(buf + len, size - len, "\nTotal bytes:  \t\t");
	for (i = 0; i < VHT_MCS_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.total_bytes_mcs[i]);
	len += scnprintf(buf + len, size - len, "\nAMPDU bytes:  \t\t");
	for (i = 0; i < VHT_MCS_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.ampdu_bytes_mcs[i]);

	len += scnprintf(buf + len, size - len,
			"\nBW PACKETS:  \t\t20Mhz \t40Mhz \t80Mhz \t160Mhz \n");
	len += scnprintf(buf + len, size - len, "Success packets:\t");
	for (i = 0; i < VHT_BW_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.succ_pkts_bw[i]);
	len += scnprintf(buf + len, size - len, "\nRetry packets:  \t");
	for (i = 0; i < VHT_BW_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.retry_pkts_bw[i]);
	len += scnprintf(buf + len, size - len, "\nFailed packets: \t");
	for (i = 0; i < VHT_BW_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.fail_pkts_bw[i]);
	len += scnprintf(buf + len, size - len, "\nTotal packets:  \t");
	for (i = 0; i < VHT_BW_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.total_pkts_bw[i]);
	len += scnprintf(buf + len, size - len, "\nAMPDU packets:  \t");
	for (i = 0; i < VHT_BW_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.ampdu_pkts_bw[i]);

	len += scnprintf(buf + len, size - len, "\nBW BYTES: \n");
	len += scnprintf(buf + len, size - len, "Success bytes:\t\t");
	for (i = 0; i < VHT_BW_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.succ_bytes_bw[i]);
	len += scnprintf(buf + len, size - len, "\nRetry bytes:  \t\t");
	for (i = 0; i < VHT_BW_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.retry_bytes_bw[i]);
	len += scnprintf(buf + len, size - len, "\nFailed bytes: \t\t");
	for (i = 0; i < VHT_BW_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.fail_bytes_bw[i]);
	len += scnprintf(buf + len, size - len, "\nTotal bytes:  \t\t");
	for (i = 0; i < VHT_BW_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.total_bytes_bw[i]);
	len += scnprintf(buf + len, size - len, "\nAMPDU bytes:  \t\t");
	for (i = 0; i < VHT_BW_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.ampdu_bytes_bw[i]);

	len += scnprintf(buf + len, size - len,
			"\nNSS PACKETS: \t\t1x1 \t2x2 \t3x3 \t 4x4\n");
	len += scnprintf(buf + len, size - len, "Success packets:\t");
	for (i = 0; i < VHT_NSS_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.succ_pkts_nss[i]);
	len += scnprintf(buf + len, size - len, "\nRetry packets:  \t");
	for (i = 0; i < VHT_NSS_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.retry_pkts_nss[i]);
	len += scnprintf(buf + len, size - len, "\nFailed packets: \t");
	for (i = 0; i < VHT_NSS_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.fail_pkts_nss[i]);
	len += scnprintf(buf + len, size - len, "\ntotal packets:  \t");
	for (i = 0; i < VHT_NSS_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.total_pkts_nss[i]);
	len += scnprintf(buf + len, size - len, "\nAMPDU packets:  \t");
	for (i = 0; i < VHT_NSS_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.ampdu_pkts_nss[i]);

	len += scnprintf(buf + len, size - len, "\nNSS BYTES: \n");
	len += scnprintf(buf + len, size - len, "Success bytes:\t\t");
	for (i = 0; i < VHT_NSS_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.succ_bytes_nss[i]);
	len += scnprintf(buf + len, size - len, "\nRetry bytes:  \t\t");
	for (i = 0; i < VHT_NSS_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.retry_bytes_nss[i]);
	len += scnprintf(buf + len, size - len, "\nFailed bytes: \t\t");
	for (i = 0; i < VHT_NSS_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.fail_bytes_nss[i]);
	len += scnprintf(buf + len, size - len, "\ntotal bytes:  \t\t");
	for (i = 0; i < VHT_NSS_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.total_bytes_nss[i]);
	len += scnprintf(buf + len, size - len, "\nAMPDU bytes:  \t\t");
	for (i = 0; i < VHT_NSS_NUM; i++)
		len += scnprintf(buf + len, size - len, "%llu\t",
				 arsta->tx_stats.ampdu_bytes_nss[i]);

	len += scnprintf(buf + len, size - len,
			 "\nTX duration:\t %llu usecs\n",
			 arsta->tx_stats.tx_duration);

	len += scnprintf(buf + len, size - len,
			"BA fails:\t %llu\n", arsta->tx_stats.ba_fails);

	if (len > size)
		len = size;
	retval = simple_read_from_buffer(user_buf, count, ppos, buf, len);
	kfree(buf);

	return retval;
}

static const struct file_operations fops_tx_stats = {
	.read = ath10k_dbg_sta_dump_tx_stats,
	.open = simple_open,
	.owner = THIS_MODULE,
	.llseek = default_llseek,
};

void ath10k_sta_add_debugfs(struct ieee80211_hw *hw, struct ieee80211_vif *vif,
			    struct ieee80211_sta *sta, struct dentry *dir)
{
	debugfs_create_file("aggr_mode", S_IRUGO | S_IWUSR, dir, sta,
			    &fops_aggr_mode);
	debugfs_create_file("addba", S_IWUSR, dir, sta, &fops_addba);
	debugfs_create_file("addba_resp", S_IWUSR, dir, sta, &fops_addba_resp);
	debugfs_create_file("delba", S_IWUSR, dir, sta, &fops_delba);
	debugfs_create_file("rx_duration", S_IRUGO, dir, sta,
			    &fops_rx_duration);
	debugfs_create_file("tx_stats", S_IRUGO, dir, sta,
			    &fops_tx_stats);
}
