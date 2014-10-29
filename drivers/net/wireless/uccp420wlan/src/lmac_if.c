/*HEADER**********************************************************************
******************************************************************************
***
*** Copyright (c) 2011, 2012, 2013, Imagination Technologies Ltd.
***
*** This program is free software; you can redistribute it and/or
*** modify it under the terms of the GNU General Public License
*** as published by the Free Software Foundation; either version 2
*** of the License, or (at your option) any later version.
***
*** This program is distributed in the hope that it will be useful,
*** but WITHOUT ANY WARRANTY; without even the implied warranty of
*** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
*** GNU General Public License for more details.
***
*** You should have received a copy of the GNU General Public License
*** along with this program; if not, write to the Free Software
*** Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301,
*** USA.
***
*** File Name  : lmac_if.c
***
*** File Description:
*** This file contains the defintions of helper functions for LMAC comms
***
******************************************************************************
*END**************************************************************************/
#include <linux/spinlock.h>
#include <linux/rcupdate.h>
#include <linux/slab.h>
#include <linux/netdevice.h>

#include "lmac_if.h"
#include "core.h"

#ifdef CONFIG_LMACIF_DEBUG
#define LMACIF_DEBUG(fmt, args...) printk(KERN_DEBUG fmt, ##args)
#else
#define LMACIF_DEBUG(...) do { } while (0)
#endif

struct cmd_send_recv_cnt cmd_info;

struct lmac_if_data {
	char      *name;
	void      *context;
};

static struct lmac_if_data __rcu *lmac_if;

static int uccp420wlan_send_cmd(unsigned char  *buf,
		unsigned int   len)
{
	struct umac_lmac_msg_hdr  *hdr = (struct umac_lmac_msg_hdr *)buf;
	struct sk_buff       *nbuf;
	unsigned char        *data;
	struct lmac_if_data *p;

	rcu_read_lock();
	p = (struct lmac_if_data *)(rcu_dereference(lmac_if));
	if (!p) {
		WARN_ON(1);
		rcu_read_unlock();
		return -1;
	}

	 printk("%s-LMACIF: uccp420wlan_send_cmd hdr->id:%d and len 0x%x\n", p->name, hdr->id, len); 
	nbuf = alloc_skb(len, GFP_ATOMIC);
	if (!nbuf) {
		rcu_read_unlock();
		return -1;
	}
	 /*LMACIF_DEBUG ("%s-LMACIF: Sending command:%d\n", p->name, hdr->id); */
	 printk("%s-LMACIF: Sending command:%d len 0x%x\n", p->name, hdr->id, len); 

	hdr->length = len;
        if (hdr->id != CMD_TX) {
                hdr->descriptor_id = 0;
                hdr->descriptor_id |= 0x0000ffff;
        }

	data = skb_put(nbuf, len);
	memcpy(data, buf, len);
	if (hdr->id != CMD_TX && hdr->id != CMD_RESET) {	
		if (cmd_info.outstanding_ctrl_req < MAX_OUTSTANDING_CTRL_REQ)
			hal_ops.send((void *)nbuf, HOST_MOD_ID, LMAC_MOD_ID, 0);
		else 
			skb_queue_tail(&cmd_info.outstanding_cmd, nbuf);
		cmd_info.outstanding_ctrl_req++;
	} else  
		hal_ops.send((void *)nbuf, HOST_MOD_ID, LMAC_MOD_ID, 0);

	rcu_read_unlock();
	return 0;
}

int uccp420wlan_prog_reset(unsigned int reset_type)
{
	struct umac_cmd_reset  reset;
	struct lmac_if_data *p;
        struct mac80211_dev *dev;

	rcu_read_lock();
        p = (struct lmac_if_data *)(rcu_dereference(lmac_if));
        if (!p) {
                WARN_ON(1);
                rcu_read_unlock();
                return -1;
        }
	rcu_read_unlock();
	dev = p->context;
	reset.hdr.id = CMD_RESET;
	reset.reset_type = reset_type;
	memcpy(reset.rf_params, dev->params->rf_params, 175);
	return uccp420wlan_send_cmd((unsigned char *) &reset,
			sizeof(struct umac_cmd_reset));
}

int uccp420wlan_prog_vif_ctrl(int index,
		unsigned char *mac_addr,
		unsigned int  vif_type,
		unsigned int  op)
{
	struct umac_cmd_vif_ctrl  vif_ctrl;

	vif_ctrl.hdr.id = CMD_VIF_CTRL;
	vif_ctrl.if_mode = vif_type;
	memcpy(vif_ctrl.mac_addr, mac_addr, 6);
	vif_ctrl.if_index = index;
	vif_ctrl.if_ctrl = op;

	return uccp420wlan_send_cmd((unsigned char *) &vif_ctrl,
			sizeof(struct umac_cmd_vif_ctrl));
}

int uccp420wlan_prog_vif_basic_rates(int index,
		unsigned char *vif_addr,
		unsigned int basic_rate_set)
{
	struct umac_cmd_vif_cfg   vif_cfg;

	vif_cfg.hdr.id = CMD_VIF_CFG;

	vif_cfg.changed_bitmap = BASICRATES_CHANGED;
	vif_cfg.basic_rate_set = basic_rate_set;
	vif_cfg.if_index = index;
	memcpy(vif_cfg.vif_addr, vif_addr, 6);

	return uccp420wlan_send_cmd((unsigned char *)&vif_cfg,
			sizeof(struct umac_cmd_vif_cfg));
}
int uccp420wlan_prog_vif_short_slot(int index,
		unsigned char *vif_addr,
		unsigned int use_short_slot)
{
	struct umac_cmd_vif_cfg   vif_cfg;

	vif_cfg.hdr.id = CMD_VIF_CFG;

	vif_cfg.changed_bitmap = SHORTSLOT_CHANGED;
	vif_cfg.use_short_slot = use_short_slot;
	vif_cfg.if_index = index;
	memcpy(vif_cfg.vif_addr, vif_addr, 6);

	return uccp420wlan_send_cmd((unsigned char *)&vif_cfg,
			sizeof(struct umac_cmd_vif_cfg));
}

int uccp420wlan_prog_vif_atim_window(int index,
		unsigned char *vif_addr,
		unsigned int atim_window)
{
	struct umac_cmd_vif_cfg   vif_cfg;

	vif_cfg.hdr.id = CMD_VIF_CFG;

	vif_cfg.changed_bitmap = ATIMWINDOW_CHANGED;
	vif_cfg.atim_window = atim_window;
	vif_cfg.if_index = index;
	memcpy(vif_cfg.vif_addr, vif_addr, 6);

	return uccp420wlan_send_cmd((unsigned char *)&vif_cfg,
			sizeof(struct umac_cmd_vif_cfg));
}
int uccp420wlan_prog_vif_aid(int index,
		unsigned char *vif_addr,
		unsigned int aid)
{
	struct umac_cmd_vif_cfg   vif_cfg;

	vif_cfg.hdr.id = CMD_VIF_CFG;

	vif_cfg.changed_bitmap = AID_CHANGED;
	vif_cfg.aid = aid;
	vif_cfg.if_index = index;
	memcpy(vif_cfg.vif_addr, vif_addr, 6);

	return uccp420wlan_send_cmd((unsigned char *)&vif_cfg,
			sizeof(struct umac_cmd_vif_cfg));
}

int uccp420wlan_prog_vif_assoc_cap(int index,
		unsigned char *vif_addr,
		unsigned int caps)
{
	struct umac_cmd_vif_cfg   vif_cfg;

	vif_cfg.hdr.id = CMD_VIF_CFG;

	vif_cfg.changed_bitmap = CAPABILITY_CHANGED;
	vif_cfg.capability = caps;
	vif_cfg.if_index = index;
	memcpy(vif_cfg.vif_addr, vif_addr, 6);

	return uccp420wlan_send_cmd((unsigned char *)&vif_cfg,
			sizeof(struct umac_cmd_vif_cfg));
}

int uccp420wlan_prog_vif_beacon_int(int index,
		unsigned char *vif_addr,
		unsigned int bcn_int)
{
	struct umac_cmd_vif_cfg   vif_cfg;

	vif_cfg.hdr.id = CMD_VIF_CFG;

	vif_cfg.changed_bitmap = BCN_INT_CHANGED;
	vif_cfg.beacon_interval = bcn_int;
	vif_cfg.if_index = index;
	memcpy(vif_cfg.vif_addr, vif_addr, 6);

	return uccp420wlan_send_cmd((unsigned char *)&vif_cfg,
			sizeof(struct umac_cmd_vif_cfg));
}

int uccp420wlan_prog_vif_dtim_period(int index,
		unsigned char *vif_addr,
		unsigned int dtim_period)
{
	struct umac_cmd_vif_cfg   vif_cfg;

	vif_cfg.hdr.id = CMD_VIF_CFG;

	vif_cfg.changed_bitmap = DTIM_PERIOD_CHANGED;
	vif_cfg.beacon_interval = dtim_period;
	vif_cfg.if_index = index;
	memcpy(vif_cfg.vif_addr, vif_addr, 6);

	return uccp420wlan_send_cmd((unsigned char *)&vif_cfg,
			sizeof(struct umac_cmd_vif_cfg));
}

int uccp420wlan_prog_vif_long_retry(int index,
		unsigned char *vif_addr,
		unsigned int long_retry)
{
	struct umac_cmd_vif_cfg   vif_cfg;

	vif_cfg.hdr.id = CMD_VIF_CFG;

	vif_cfg.changed_bitmap = LONGRETRY_CHANGED;
	vif_cfg.long_retry = long_retry;
	vif_cfg.if_index = index;
	memcpy(vif_cfg.vif_addr, vif_addr, 6);

	return uccp420wlan_send_cmd((unsigned char *)&vif_cfg,
			sizeof(struct umac_cmd_vif_cfg));
}
int uccp420wlan_prog_vif_short_retry(int index,
		unsigned char *vif_addr,
		unsigned int short_retry)
{
	struct umac_cmd_vif_cfg   vif_cfg;

	vif_cfg.hdr.id = CMD_VIF_CFG;

	vif_cfg.changed_bitmap = SHORTRETRY_CHANGED;
	vif_cfg.short_retry = short_retry;
	vif_cfg.if_index = index;
	memcpy(vif_cfg.vif_addr, vif_addr, 6);

	return uccp420wlan_send_cmd((unsigned char *)&vif_cfg,
			sizeof(struct umac_cmd_vif_cfg));
}

int uccp420wlan_prog_vif_bssid(int index,
		unsigned char *vif_addr,
		unsigned char *bssid)
{
	struct umac_cmd_vif_cfg   vif_cfg;

	vif_cfg.hdr.id = CMD_VIF_CFG;

	vif_cfg.changed_bitmap = BSSID_CHANGED;
	memcpy(vif_cfg.bssid, bssid, 6);
	memcpy(vif_cfg.vif_addr, vif_addr, 6);
	vif_cfg.if_index = index;
	return uccp420wlan_send_cmd((unsigned char *)&vif_cfg,
			sizeof(struct umac_cmd_vif_cfg));
}


int uccp420wlan_prog_vif_smps(int index,
		unsigned char *vif_addr,
		unsigned char smps_mode)
{
	struct umac_cmd_vif_cfg   vif_cfg;

	vif_cfg.hdr.id = CMD_VIF_CFG;

	vif_cfg.changed_bitmap = SMPS_CHANGED;
	vif_cfg.if_index = index;

	switch (smps_mode) {
		case IEEE80211_SMPS_STATIC:
			vif_cfg.smps_info |= SMPS_ENABLED;
			break;
		case IEEE80211_SMPS_DYNAMIC:
			vif_cfg.smps_info |= SMPS_ENABLED;
			vif_cfg.smps_info |= SMPS_MODE;
			break;
		case IEEE80211_SMPS_AUTOMATIC:/* will be one of the above*/
		case IEEE80211_SMPS_OFF:
			break;
		default:
			WARN(1, "Invalid SMPS Mode: %d \n", smps_mode);
	}
	return uccp420wlan_send_cmd((unsigned char *)&vif_cfg,
			sizeof(struct umac_cmd_vif_cfg));


}

int uccp420wlan_prog_powersave_state(int index,
		unsigned char *vif_addr,
		unsigned int powersave_state)
{
	struct umac_cmd_ps_cfg   ps_cfg;

	ps_cfg.hdr.id = CMD_PS_CFG;

	ps_cfg.powersave_state = powersave_state;
	ps_cfg.if_index = index;
	memcpy(ps_cfg.vif_addr, vif_addr, 6);

	return uccp420wlan_send_cmd((unsigned char *)&ps_cfg,
			sizeof(struct umac_cmd_ps_cfg));
}

int uccp420wlan_prog_global_cfg(unsigned int rx_msdu_lifetime,
		unsigned int tx_msdu_lifetime,
		unsigned int sensitivity,
		unsigned int dyn_ed_enable,
		unsigned char *rf_params)
{
	struct umac_cmd_global_cfg  gbl_config;

	gbl_config.hdr.id = CMD_GLOBAL_CFG;

	gbl_config.rx_msdu_lifetime = rx_msdu_lifetime;
	gbl_config.tx_msdu_lifetime = tx_msdu_lifetime;
	gbl_config.ed_sensitivity = sensitivity;
	gbl_config.dynamic_ed_enable = dyn_ed_enable;

	return uccp420wlan_send_cmd((unsigned char *) &gbl_config,
			sizeof(struct umac_cmd_global_cfg));
}

int uccp420wlan_prog_txpower(unsigned int txpower)
{
	struct umac_cmd_txpower  power;

	power.hdr.id = CMD_TX_POWER;

	power.txpower = txpower;

	return uccp420wlan_send_cmd((unsigned char *) &power,
			sizeof(struct umac_cmd_txpower));
}

int uccp420wlan_prog_mcast_addr_cfg(unsigned char  *mcast_addr,
		unsigned int   op)
{
	struct umac_cmd_mcst_filter_cfg    mcast_config;

	mcast_config.hdr.id = CMD_MCST_FILTER_CFG;
	mcast_config.mcst_ctrl = op;
	memcpy(mcast_config.addr, mcast_addr, 6);

	return uccp420wlan_send_cmd((unsigned char *) &mcast_config,
			sizeof(struct umac_cmd_mcst_filter_cfg));
}

int uccp420wlan_prog_mcast_filter_control(unsigned int mcast_filter_enable)
{
	struct umac_cmd_mcst_filter_ctrl  mcast_ctrl;

	mcast_ctrl.hdr.id = CMD_MCST_FILTER_CTRL;
	mcast_ctrl.ctrl = mcast_filter_enable;

	return uccp420wlan_send_cmd((unsigned char *) &mcast_ctrl,
			sizeof(struct umac_cmd_mcst_filter_ctrl));
}

int uccp420wlan_prog_rcv_bcn_mode(unsigned int  bcn_rcv_mode)
{
	struct umac_cmd_rcv_bcn_mode  rcv_bcn_mode;

	rcv_bcn_mode.hdr.id = CMD_RCV_BCN_MODE;
	rcv_bcn_mode.mode = bcn_rcv_mode;

	return uccp420wlan_send_cmd((unsigned char *) &rcv_bcn_mode,
			sizeof(struct umac_cmd_rcv_bcn_mode));
}

int uccp420wlan_prog_txq_params(int index,
		unsigned char *addr,
		unsigned int queue,
		unsigned int aifs,
		unsigned int txop,
		unsigned int cwmin,
		unsigned int cwmax,
		unsigned int uapsd)
{
	struct umac_cmd_txq_params    params;

	params.hdr.id = CMD_TXQ_PARAMS;

	params.if_index = index;
	memcpy(params.vif_addr, addr, ETH_ALEN);
	params.queue_num = queue;
	params.aifsn = aifs;
	params.txop = txop;
	params.cwmin = cwmin;
	params.cwmax = cwmax;
	params.uapsd = uapsd;

	return uccp420wlan_send_cmd((unsigned char *) &params,
			sizeof(struct umac_cmd_txq_params));
}

int uccp420wlan_prog_channel(unsigned int prim_ch, unsigned int ch_no1,
			     unsigned int ch_no2, unsigned int ch_width,
			     unsigned int freq_band)
{
	struct umac_cmd_channel    channel;

	channel.hdr.id = CMD_CHANNEL;
	channel.primary_ch_number = prim_ch;
	channel.channel_number1 = ch_no1;
	channel.channel_number2 = ch_no2;
	switch(ch_width) 
	{
		case 0:
		case 1:
			channel.channel_bw = 0;
			break;
		case 2:
			channel.channel_bw = 1;
			break;
		case 3:
			channel.channel_bw = 2;
			break;
		case 4:
		case 5:
			channel.channel_bw = 3;
			break;
		default:
			break;
	}

	channel.freq_band = freq_band;
	return uccp420wlan_send_cmd((unsigned char *) &channel,
			sizeof(struct umac_cmd_channel));
}

int uccp420wlan_prog_peer_key(int              vif_index,
		unsigned char    *vif_addr,
		unsigned int     op,
		unsigned int     key_id,
		unsigned int     key_type,
		unsigned int     cipher_type,
		struct umac_key  *key)
{
	struct umac_cmd_peer_key_cfg  peer_key;

	peer_key.hdr.id = CMD_PEER_KEY_CFG;

	peer_key.if_index = vif_index;
	memcpy(peer_key.vif_addr, vif_addr, ETH_ALEN);
	peer_key.op = op;
	peer_key.key_id = key_id;
	memcpy(peer_key.peer_mac, key->peer_mac, ETH_ALEN);

	peer_key.key_type = key_type;
	peer_key.cipher_type = cipher_type;
	memcpy(peer_key.key, key->key, MAX_KEY_LEN);

	if (key->tx_mic)
		memcpy(peer_key.tx_mic, key->tx_mic, TKIP_MIC_LEN);
	if (key->rx_mic)
		memcpy(peer_key.rx_mic, key->rx_mic, TKIP_MIC_LEN);

	return uccp420wlan_send_cmd((unsigned char *) &peer_key,
			sizeof(struct umac_cmd_peer_key_cfg));
}

int uccp420wlan_prog_if_key(int             vif_index,
		unsigned char   *vif_addr,
		unsigned int    op,
		unsigned int    key_id,
		unsigned int    cipher_type,
		struct umac_key     *key)
{
	struct umac_cmd_if_key_cfg  if_key;

	if_key.hdr.id = CMD_IF_KEY_CFG;

	if_key.if_index = vif_index;
	memcpy(if_key.vif_addr, vif_addr, 6);
	if_key.key_id = key_id;
	if_key.add_or_del_key = op;

	if (op == KEY_CTRL_ADD) {
		if_key.cipher_type = cipher_type;
		if (cipher_type == CIPHER_TYPE_TKIP ||	cipher_type == CIPHER_TYPE_CCMP) {
			memcpy(if_key.key.rsn_grp_key.key, key->key, MAX_KEY_LEN);
			if (key->tx_mic)
				memcpy(if_key.key.rsn_grp_key.mic_key, key->tx_mic, TKIP_MIC_LEN);
		} else {
			if_key.key.wep_key.key_len =
				(cipher_type == CIPHER_TYPE_WEP40) ? 5 : 13;
			memcpy(if_key.key.wep_key.wep_key, key->key,
					if_key.key.wep_key.key_len);
		}
	}
	return uccp420wlan_send_cmd((unsigned char *) &if_key,
			sizeof(struct umac_cmd_if_key_cfg));
}

int uccp420wlan_prog_tx(struct sk_buff  *nbuff, struct sk_buff *skb)
{
	struct umac_cmd_tx    *tx_cmd;
	struct lmac_if_data *p;
        struct mac80211_dev *dev;

	tx_cmd = (struct umac_cmd_tx *)nbuff->data;
        /* Fill the HAL HDR in CMD_TX*/
	tx_cmd->hdr.id = CMD_TX;
	/*Keep the queue num and pool id in descriptor id*/
        tx_cmd->hdr.descriptor_id = 0;
        tx_cmd->hdr.descriptor_id |=  ((tx_cmd->queue_num & 0x0000FFFF) << 16);
        tx_cmd->hdr.descriptor_id  |=  (tx_cmd->buff_pool_id & 0x0000FFFF);
	tx_cmd->hdr.payload_length =  skb->len - tx_cmd->pkt_gram_payload_length;/* only payload*/
	tx_cmd->hdr.length = sizeof(struct umac_cmd_tx);/* Not used anywhere currently*/

	rcu_read_lock();

	p = (struct lmac_if_data *)(rcu_dereference(lmac_if));

	if (!p) {
		WARN_ON(1);
		rcu_read_unlock();
		return -1;
	}
        dev = p->context;
#ifndef LOOPBACK
        /* GRAM Payload is already copied to the CMD_TX*/
        skb_pull(skb,tx_cmd->pkt_gram_payload_length);
#endif
 	if (hal_ops.map_tx_buf(tx_cmd->buff_pool_id, skb->data, skb->len)) {
                 rcu_read_unlock();
                 return -1;
 	}
 
	hal_ops.send((void *)nbuff, HOST_MOD_ID, LMAC_MOD_ID, (void *)skb);
	rcu_read_unlock();
	return 0;
}

int uccp420wlan_prog_mib_stats(void)
{
	struct umac_cmd_mib_stats    mib_stats;

	mib_stats.hdr.id = CMD_MIB_STATS;

	return uccp420wlan_send_cmd((unsigned char *) &mib_stats,
			sizeof(struct umac_cmd_mib_stats));
}

int uccp420wlan_prog_phy_stats(void)
{
	struct umac_cmd_phy_stats  phy_stats;

	phy_stats.hdr.id = CMD_PHY_STATS;

	return uccp420wlan_send_cmd((unsigned char *) &phy_stats,
			sizeof(struct umac_cmd_phy_stats));
}

int uccp420wlan_prog_ba_session_data(unsigned int    op,
				     unsigned short  tid,
				     unsigned short  *ssn,
				     unsigned short  ba_policy,
				     unsigned char   *vif_addr,
				     unsigned char   *peer_addr)
{
	struct umac_cmd_ht_ba ba_cmd;
	ba_cmd.hdr.id = CMD_BA_SESSION_INFO;
	ba_cmd.op = op;
	ba_cmd.policy = ba_policy;
	ba_cmd.tid = tid;
	ba_cmd.ssn = *ssn;
	memcpy(ba_cmd.vif_addr, vif_addr, ETH_ALEN);
	memcpy(ba_cmd.peer_addr, peer_addr, ETH_ALEN);

	return uccp420wlan_send_cmd((unsigned char *) &ba_cmd,
			sizeof(struct umac_cmd_ht_ba));
}

#ifdef DFS_SUPPORT
int uccp420wlan_prog_radar_detect(unsigned int op_code)
{
        struct umac_cmd_detect_radar dfs_op;

        dfs_op.hdr.id = CMD_DETECT_RADAR;
	dfs_op.radar_detect_op = op_code;

        return uccp420wlan_send_cmd((unsigned char *) &dfs_op,
                        sizeof(struct umac_cmd_detect_radar));
}	
#endif

#ifdef CONFIG_PM
 int uccp420wlan_prog_econ_ps_state(int if_index, unsigned int ps_state)
 {
	struct umac_cmd_ps_cfg ps_cfg;

	memset(&ps_cfg, 0, sizeof(struct umac_cmd_ps_cfg));
	ps_cfg.hdr.id = CMD_PS_ECON_CFG;
	ps_cfg.powersave_state = ps_state;
	ps_cfg.if_index = if_index;

	return uccp420wlan_send_cmd((unsigned char *)&ps_cfg,
 				     sizeof(struct umac_cmd_ps_cfg));
 }
 #endif
int uccp420wlan_msg_handler (void *nbuff,
		unsigned char sender_id)
{
	unsigned int              event;
	unsigned char             *buff;
	struct umac_lmac_msg_hdr  *hdr;
	struct lmac_if_data       *p;
	struct sk_buff            *skb = (struct sk_buff *)nbuff;
	struct sk_buff		  *pending_cmd;

	rcu_read_lock();

	p = (struct lmac_if_data *)(rcu_dereference(lmac_if));

	if (!p) {
		WARN_ON(1);
		dev_kfree_skb_any(skb);
		rcu_read_unlock();
		return 0;
	}

	buff = skb->data;
	hdr = (struct umac_lmac_msg_hdr *)buff;

	hdr->id &= 0x0000ffff;

	event = hdr->id;

	printk("%s-LMACIF: event %d received\n", p->name, event); 
	LMACIF_DEBUG("%s-LMACIF: event %d received\n", p->name, event); 
	if (event == EVENT_RESET_COMPLETE) {
		struct umac_event_reset_complete *r = (struct umac_event_reset_complete *)buff;
		uccp420wlan_reset_complete(r->version, p->context);
#ifdef CONFIG_PM
	 } else if (event == EVENT_PS_ECON_CFG_DONE) {
		struct mac80211_dev *dev = (struct mac80211_dev *)p->context;
		struct umac_event_ps_econ_cfg_complete *econ_cfg_complete_data = (struct umac_event_ps_econ_cfg_complete *)buff;  
		mutex_lock(&dev->mutex);
		dev->econ_ps_cfg_stats.completed = 1;
		dev->econ_ps_cfg_stats.result = econ_cfg_complete_data->status;
		mutex_unlock(&dev->mutex);
	} else if (event == EVENT_PS_ECON_WAKE) {
		struct mac80211_dev *dev = (struct mac80211_dev *)p->context;
		struct umac_event_ps_econ_wake *econ_wake_data = (struct umac_event_ps_econ_wake *)buff;
		mutex_lock(&dev->mutex);
		dev->econ_ps_cfg_stats.wake_trig = econ_wake_data->trigger;
		mutex_unlock(&dev->mutex);
#endif
	} else if (event == EVENT_RX /* || event == EVENT_RX_MIC_FAILURE*/) {
		uccp420wlan_rx_frame(nbuff, p->context);

	} else if (event == EVENT_TX_DONE) {
		uccp420wlan_tx_complete((struct umac_event_tx_done *)buff, p->context);
		cmd_info.tx_done_recv_count++;

	} else if (event == EVENT_MIB_STAT) {
		struct umac_event_mib_stats  *mib_stats = (struct umac_event_mib_stats *) buff;
		uccp420wlan_mib_stats(mib_stats, p->context);
	} else if (event == EVENT_MAC_STATS) {
		struct umac_event_mac_stats  *mac_stats = (struct umac_event_mac_stats *) buff;
		uccp420wlan_mac_stats(mac_stats, p->context);
	} else if (event == EVENT_NOA) {
		uccp420wlan_noa_event(2, (void *)buff, p->context, NULL);

	} else if (event == EVENT_COMMAND_PROC_DONE) { 
		/*struct umac_event_command_complete *cmd = (struct umac_event_command_complete*)buff;*/
		if (cmd_info.outstanding_ctrl_req > MAX_OUTSTANDING_CTRL_REQ) {
			pending_cmd = skb_dequeue(&cmd_info.outstanding_cmd);
			if (pending_cmd != NULL)  
				hal_ops.send((void *)pending_cmd, HOST_MOD_ID, LMAC_MOD_ID, 0);
		}	
		cmd_info.outstanding_ctrl_req--;
	} else if (event == EVENT_CH_PROG_DONE) {
		   uccp420wlan_ch_prog_complete(event,
                        (struct umac_event_ch_prog_complete *)buff, p->context);
#ifdef DFS_SUPPORT
        } else if (event == EVENT_RADAR_DETECTED) {
                struct mac80211_dev *dev = (struct mac80211_dev *)p->context;
                ieee80211_radar_detected(dev->hw);
#endif
	} else {
		/*
		 * TODO:: handle remaining events
		 */
	}

	if (event != EVENT_RX)
		dev_kfree_skb_any(skb);

	rcu_read_unlock();
	return 0;
}

int uccp420wlan_lmac_if_init(void *context, const char *name)
{
	struct lmac_if_data *p;
	LMACIF_DEBUG("%s-LMACIF: lmac_if init called\n", name);
	p = kzalloc(sizeof(struct lmac_if_data), GFP_KERNEL);

	if (!p)
		return -ENOMEM;

	p->name = (char *)name;
	p->context = context;
	hal_ops.register_callback(uccp420wlan_msg_handler, UMAC_MOD_ID);
	rcu_assign_pointer(lmac_if, p);
	cmd_info.outstanding_ctrl_req = 0; 
        skb_queue_head_init(&cmd_info.outstanding_cmd);
	return 0;
}

void uccp420wlan_lmac_if_deinit(void)
{
	struct lmac_if_data *p;
	LMACIF_DEBUG("%s-LMACIF: Deinit called\n", lmac_if->name);
#if 0
	p = rcu_dereference(lmac_if);
	rcu_assign_pointer(lmac_if, NULL);
	synchronize_rcu();
#endif
}
void uccp420_lmac_if_free_outstnding(void)
{

	struct sk_buff *skb;
       /* First free the outstanding commands, we are not sending
        * anymore commands to the FW except RESET.
        */
       while ((skb = __skb_dequeue(&cmd_info.outstanding_cmd)))
               dev_kfree_skb_any(skb);
       cmd_info.outstanding_ctrl_req = 0;
}
