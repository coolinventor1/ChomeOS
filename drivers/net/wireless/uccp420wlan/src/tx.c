/*HEADER**********************************************************************
******************************************************************************
***
*** Copyright (c) 2011, 2012, 2013, Imagination Technologies Ltd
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
*** File Name  : tx.c
***
*** File Description:
*** This file contains the source functions UMAC TX logic
***
******************************************************************************
*END**************************************************************************/
#include "core.h"
#ifdef CONFIG_TX_DEBUG
#define UMACTX_DEBUG(fmt, args...) printk(KERN_DEBUG fmt, ##args)
#else
#define UMACTX_DEBUG(...) do { } while (0)
#endif

#define UMACTX_TO_MACDEV(x) ((struct mac80211_dev *)(container_of(x, struct mac80211_dev, tx)))

static void wait_for_tx_complete(struct tx_config *tx)
{
	int count;

	count = 0;

	/* find_last_bit: Returns the bit number of the first set bit, or size.*/
	while (find_last_bit(tx->tx_buff_pool_bmp, MAX_TX_BUFS) != MAX_TX_BUFS) {
		count++;

		if (count < TX_COMPLETE_TIMEOUT_TICKS) {
			current->state = TASK_INTERRUPTIBLE;
			schedule_timeout(1);
		} else {
			printk(KERN_DEBUG "%s-UMACTX: WARNING: TX complete didn't succeed after %ld timer "
					"ticks: bitmap is: 0x%lx\n", UMACTX_TO_MACDEV(tx)->name, TX_COMPLETE_TIMEOUT_TICKS, tx->tx_buff_pool_bmp[0]);

			break;
		}
	}

	if (count && (count < TX_COMPLETE_TIMEOUT_TICKS))
		UMACTX_DEBUG("TX complete after %d timer ticks\n", count);
}

static inline int tx_queue_map(int queue)
{
	unsigned int ac[4] = {WLAN_AC_VO, WLAN_AC_VI, WLAN_AC_BE, WLAN_AC_BK};

	if (queue < 4)
		return ac[queue];

	return WLAN_AC_VO;
}

static inline int tx_queue_unmap(int queue)
{
	unsigned int ac[4] = {3, 2, 1, 0};

	return ac[queue];
}

int uccp420wlan_tx_alloc_buff_req(struct mac80211_dev *dev, int queue, unsigned int *id, struct sk_buff *skb)
{
#if 0
	int cnt = 0;
	struct tx_config *tx = &dev->tx;
	unsigned long flags;

	spin_lock_irqsave(&tx->lock, flags);

	UMACTX_DEBUG("%s: Alloc buf Req q = %d, \n", dev->name, queue);

	*id = MAX_TX_BUFS;

	if (!test_and_set_bit(queue,&tx->tx_buff_pool_bmp[0]))
		*id = queue;
	else if (!test_and_set_bit(queue + WLAN_AC_MAX_CNT,&tx->tx_buff_pool_bmp[0])) /*Spare for the AC*/
		*id = queue + WLAN_AC_MAX_CNT;
	else if (queue != WLAN_AC_BCN) {
		if (dev->params->production_test) {
			for (cnt = 2 * WLAN_AC_MAX_CNT ; cnt < MAX_TX_BUFS; cnt++) {
				if (!test_and_set_bit((cnt%TX_DESC_BUCKET_BOUNDARY), &tx->tx_buff_pool_bmp[(cnt/TX_DESC_BUCKET_BOUNDARY)])) {
					*id = cnt;
					break;
				}

			}
		}
	}

	if (*id == MAX_TX_BUFS) {
		skb_queue_tail(&tx->pending_pkt[queue], skb);
		if ((queue != WLAN_AC_BCN) && (skb_queue_len(&tx->pending_pkt[queue]) >= MAX_TX_QUEUE_LEN)) {
			ieee80211_stop_queue(dev->hw, skb->queue_mapping);
			tx->queue_stopped_bmp |= (1 << queue);
		}
	} else {
		/*To maintain uniformity, in tx and tx_status*/
		skb_queue_tail(&tx->tx_pkt[*id], skb);
	}
	UMACTX_DEBUG("%s: Alloc buf Result *id = %d\n", dev->name, *id);
	spin_unlock_irqrestore(&tx->lock, flags);
#endif
	return 0;
}

int uccp420wlan_tx_free_buff_req(struct mac80211_dev  *dev, struct umac_event_tx_done *tx_done, unsigned int *queue)
{

#if 0
	int i;
	unsigned long flags, pkts_pending = 0;
	struct tx_config *tx = &dev->tx;
	struct ieee80211_hdr * mac_hdr_first, *mac_hdr;
	struct ieee80211_tx_info *tx_info_first, *tx_info;
	struct sk_buff *skb, *tmp, *skb_first = NULL;
	struct sk_buff_head *skb_list, tx_done_list;
	int vif_index, vif_index_bitmap = 0;
	unsigned int pkt = 0, descriptor_id = tx_done->descriptor_id, max_tx_cmds = dev->params->max_tx_cmds;

	skb_queue_head_init(&tx_done_list);
	UMACTX_DEBUG("%s: Free buf Req q = %d, desc_id: %d\n", dev->name, *queue, descriptor_id);
	spin_lock_irqsave(&tx->lock, flags);

	for (i = 0; i < WLAN_AC_MAX_CNT; i++)
		if (skb_peek(&tx->pending_pkt[i]))
			break;
	if (i == WLAN_AC_MAX_CNT) {
		/* No pending packets */
		__clear_bit((descriptor_id % TX_DESC_BUCKET_BOUNDARY), &tx->tx_buff_pool_bmp[(descriptor_id / TX_DESC_BUCKET_BOUNDARY)]);
	} else if (descriptor_id < 2 * WLAN_AC_MAX_CNT) { /* Reserved token */
		if (descriptor_id < WLAN_AC_MAX_CNT)
			*queue = descriptor_id;
		else
			*queue = descriptor_id - WLAN_AC_MAX_CNT;
		pkts_pending = skb_queue_len(&tx->pending_pkt[*queue]);
		if (!pkts_pending)
			__clear_bit(descriptor_id, &tx->tx_buff_pool_bmp[0]);
	} else if (descriptor_id >= 2 * WLAN_AC_MAX_CNT) { /* Spare token */
		if (dev->params->production_test) {
			*queue = WLAN_AC_VO;
			pkts_pending = skb_queue_len(&tx->pending_pkt[*queue]);
			if (!pkts_pending) {
				*queue = WLAN_AC_VI;
				pkts_pending = skb_queue_len(&tx->pending_pkt[*queue]);
			}
			if (!pkts_pending) {
				*queue = WLAN_AC_BE;
				pkts_pending = skb_queue_len(&tx->pending_pkt[*queue]);
			}
			if (!pkts_pending) {
				*queue = WLAN_AC_BK;
				pkts_pending = skb_queue_len(&tx->pending_pkt[*queue]);
			}
			/* If beacon queue has pending and no other AC has pending*/
			if (!pkts_pending)
				__clear_bit((descriptor_id % TX_DESC_BUCKET_BOUNDARY), &tx->tx_buff_pool_bmp[(descriptor_id / TX_DESC_BUCKET_BOUNDARY)]);
		}
	}

	UMACTX_DEBUG("%s: Free buf Req q = %d, desc_id: %d pending: %d\n", dev->name, *queue, descriptor_id, pkts_pending);
	skb_list = &dev->tx.tx_pkt[descriptor_id];
	if (skb_queue_len(skb_list)) {
		skb_queue_splice_tail_init(skb_list, &tx_done_list);
	} else {
		UMACTX_DEBUG("%s-UMACTX: Got Empty List: list_addr: %p \n", dev->name, skb_list);
	}

	if (pkts_pending) {
		UMACTX_DEBUG("%s-UMACTX: Processing Pending packets \n", dev->name);
		skb_first = skb_peek(&tx->pending_pkt[*queue]);
		mac_hdr_first = (struct ieee80211_hdr *) skb_first->data;		
		tx_info_first = (struct ieee80211_tx_info *) IEEE80211_SKB_CB(skb_first);

		/*Temp Checks for Aggregation: Will be removed later*/
		if ((tx_info_first->control.rates[0].flags & IEEE80211_TX_RC_VHT_MCS) && max_tx_cmds > 24) 
			max_tx_cmds = 24;
		else if ((tx_info_first->control.rates[0].flags & IEEE80211_TX_RC_MCS) && max_tx_cmds > 16)
			max_tx_cmds = 16;

		skb_queue_walk_safe(&tx->pending_pkt[*queue], skb, tmp) {
			mac_hdr = (struct ieee80211_hdr *) skb->data;
			tx_info = (struct ieee80211_tx_info *) IEEE80211_SKB_CB(skb);

			/*Aggregate Only AMPDU's with same RA, same Rate, same Rate Falgs, same Tx info flags*/
			if (!ieee80211_is_data(mac_hdr->frame_control) || !(tx_info->flags & IEEE80211_TX_CTL_AMPDU) || 
				skb_queue_len(skb_list) >= max_tx_cmds || 
				(memcmp(mac_hdr->addr1, mac_hdr_first->addr1, ETH_ALEN) != 0) /*|| 
					(memcmp(&tx_info_first->control.rates[0], 
						&tx_info->control.rates[0], 
							sizeof(struct ieee80211_tx_rate) * IEEE80211_TX_MAX_RATES) != 0) || 
							tx_info_first->flags != tx_info->flags*/) 
			{
					break;	
			}
			/*Always queue the first skb*/
			__skb_unlink(skb, &tx->pending_pkt[*queue]);
			skb_queue_tail(skb_list, skb);
		}
		/*If our criterion rejects all pending frames, send only 1*/
		if (!skb_queue_len(skb_list)) {
			__skb_unlink(skb, &tx->pending_pkt[*queue]);
			skb_queue_tail(skb_list, skb);
		}
		UMACTX_DEBUG("%s-UMACTX: Processing Pending packets: Pending: %d Total: %d \n", dev->name, pkts_pending, skb_queue_len(skb_list));
	} else {
		UMACTX_DEBUG("%s-UMACTX: No Pending Packets\n", dev->name);
	}
        

	if ((*queue != WLAN_AC_BCN) &&  (tx->queue_stopped_bmp & (1 << *queue)) &&
			skb_queue_len(&tx->pending_pkt[*queue]) < (MAX_TX_QUEUE_LEN / 2)) {
		ieee80211_wake_queue(dev->hw, tx_queue_unmap(*queue));
		tx->queue_stopped_bmp &= ~(1 << (*queue));
	}
	UMACTX_DEBUG("%s: Free buf Req q = %d, desc_id: %d, pkts_pending: %ld \n", dev->name, *queue, descriptor_id, pkts_pending);
	spin_unlock_irqrestore(&tx->lock, flags);
	/*Unlock: Give a chance for Tx to add to pending lists*/
	 if (skb_queue_len(&tx_done_list)) {
		skb_queue_walk_safe(&tx_done_list, skb, tmp) {
			__skb_unlink(skb, &tx_done_list);
			hal_ops.unmap_tx_buf(tx_done->descriptor_id, pkt);
			UMACTX_DEBUG("%s-UMACTX: TX Done, pool_id = %d, status = %d, rate = %d, retries = %d\n",
				dev->name, tx_done->descriptor_id, tx_done->frm_status[pkt], tx_done->rate[pkt], tx_done->retries_num[pkt]);
#ifndef LOOPBACK
			/* In the Tx path we move the .11hdr from skb to CMD_TX
			 * Hence pushing it here, not required for loopback case
			 */
			skb_push(skb, dev->tx.tx_pkt_hdr_len[tx_done->descriptor_id]);
#endif                        
			if (!ieee80211_is_beacon(((struct ieee80211_hdr *)(skb->data))->frame_control)) {
				vif_index = vif_addr_to_index(((struct ieee80211_hdr *)(skb->data))->addr2, dev);
				if (vif_index > -1)
					vif_index_bitmap |= (1 << vif_index);
				tx_status(skb, tx_done, pkt, dev);
			} else {
				if (tx_done->frm_status[pkt] == UMAC_EVENT_TX_DONE_DISCARD_BCN)
					dev->tx_last_beacon = 0; /*We did not send beacon*/
				else if (tx_done->frm_status[pkt] == UMAC_EVENT_TX_DONE_SUCCESS)
					dev->tx_last_beacon = 1; /*We did send beacon*/
				dev_kfree_skb_any(skb);
			}

			pkt++;
		}
	}

	return pkts_pending;
#endif
    return 0;
}
#ifdef CONFIG_PERF_PROFILING_IPERF
static void print_persec_stats(unsigned long data) {
	struct mac80211_dev *dev = (struct mac80211_dev *)data;
	struct tx_config *tx = &dev->tx;

	//if (dev->stats->tx_cmds_from_stack != 0) 
	{
		printk("%s: %d The persec stats from stack: %d\n",__func__,__LINE__,dev->stats->tx_cmds_from_stack);
		dev->stats->tx_cmds_from_stack = 0;
	}
	mod_timer(&tx->persec_timer, jiffies + msecs_to_jiffies(1000));
}
#endif
void uccp420wlan_tx_init(struct mac80211_dev *dev)
{
	int cnt = 0;
	struct tx_config *tx = &dev->tx;

	memset(&tx->tx_buff_pool_bmp,0,sizeof(long)*MAX_TX_BUFS/TX_DESC_BUCKET_BOUNDARY);
	tx->queue_stopped_bmp = 0;
	tx->next_spare_token_ac = WLAN_AC_BE;

	for (cnt = 0; cnt < WLAN_AC_MAX_CNT; cnt++)
		skb_queue_head_init(&tx->pending_pkt[cnt]);

	for (cnt = 0; cnt < MAX_TX_BUFS; cnt++)
		skb_queue_head_init(&tx->tx_pkt[cnt]);
#ifdef CONFIG_PERF_PROFILING_IPERF
	init_timer(&tx->persec_timer);
	tx->persec_timer.data =(unsigned long) dev;
	tx->persec_timer.function = print_persec_stats;
        mod_timer(&tx->persec_timer, jiffies + msecs_to_jiffies(1000));
#endif
	spin_lock_init(&tx->lock);
	ieee80211_wake_queues(dev->hw);

	UMACTX_DEBUG("%s-UMACTX: initialization successful\n", UMACTX_TO_MACDEV(tx)->name);
}

void uccp420wlan_tx_deinit(struct mac80211_dev *dev)
{
	int  cnt = 0;
	struct tx_config  *tx = &dev->tx;

	ieee80211_stop_queues(dev->hw);

	wait_for_tx_complete(tx);

	for (cnt = 0; cnt < MAX_TX_BUFS; cnt++) 
		skb_queue_purge(&tx->tx_pkt[cnt]);

	for (cnt = 0; cnt < WLAN_AC_MAX_CNT; cnt++) 
		skb_queue_purge(&tx->pending_pkt[cnt]);

	UMACTX_DEBUG("%s-UMACTX: deinitialization successful\n", UMACTX_TO_MACDEV(tx)->name);
}


int __uccp420wlan_tx_frame(struct ieee80211_sta *sta, 
		unsigned int       queue,
		unsigned int       buff_pool_id,
		unsigned int       more_frames,
		struct mac80211_dev     *dev)
{
	return 0;
}

int uccp420wlan_tx_frame(struct sk_buff *skb, struct ieee80211_sta *sta,
		struct mac80211_dev *dev,
		bool bcast)
{
#if 0
	unsigned int queue, descriptor_id, pkt, more_frames;
	struct ieee80211_tx_info *tx_info_first;
#ifdef CONFIG_PERF_PROFILING_IPERF
	struct ieee80211_hdr *mac_hdr = (struct ieee80211_hdr *)skb->data;
#endif
	if (bcast == false) {
		queue = tx_queue_map(skb->queue_mapping);
		more_frames = 0;
	} else {
		queue = WLAN_AC_BCN;
		more_frames = skb->priority; /* Hack: skb->priority is used to indicate more frames */
	}
#ifdef CONFIG_PERF_PROFILING_IPERF
	dev->stats->tx_cmds_from_stack++;
#endif
	if (dev->params->production_test == 1) {
		/*TODO: Hard code for testing, so that it will pass the criterion*/
		tx_info_first = (struct ieee80211_tx_info *) IEEE80211_SKB_CB(skb);
		tx_info_first->flags |= IEEE80211_TX_CTL_AMPDU;
	}

	UMACTX_DEBUG("%s:%d Waiting for Allocation:\n",__func__,__LINE__);
	uccp420wlan_tx_alloc_buff_req(dev, queue, &descriptor_id, skb);

	if (descriptor_id == MAX_TX_BUFS) {
		UMACTX_DEBUG("%s:%d Token Busy Queued:\n",__func__,__LINE__);
		return NETDEV_TX_OK;
	}
	UMACTX_DEBUG("%s:%d Sending the Frame Single:\n",__func__,__LINE__);
	if (__uccp420wlan_tx_frame(sta, queue, descriptor_id, more_frames, dev) < 0) {
		struct umac_event_tx_done tx_done;
		printk(KERN_DEBUG "%s-UMACTX: Unable to send frame, dropping ..\n", dev->name);
		tx_done.descriptor_id = descriptor_id;
		for (pkt = 0; pkt < skb_queue_len(&dev->tx.tx_pkt[descriptor_id]); pkt++) {
			tx_done.frm_status[pkt] = UMAC_EVENT_TX_DONE_ERROR_RETRY_LIMIT;
			tx_done.rate[pkt] = 0;
		}
		uccp420wlan_tx_complete(&tx_done, dev);
	} 
#endif
	return NETDEV_TX_OK;
}

void uccp420wlan_tx_complete(struct umac_event_tx_done *tx_done, void *context)
{
#if 0
	struct mac80211_dev *dev = (struct mac80211_dev *)context;
	unsigned int queue, more_frames;
	int vif_index, vif_index_bitmap = 0;
	unsigned int pkt = 0, pkts_pending = 0;
	queue = 0;

	//for (i = 0; i < 32; i++) 
	{


	/* increment tx_done_recv_count to keep track of number of tx_done received 
	 * do not count tx dones from host.	
	 */
	dev->stats->tx_done_recv_count++;
	tx_complete:

		UMACTX_DEBUG("%s-UMACTX: TX Done Rx for desc_id: %d qlen: %d\n", dev->name, tx_done->descriptor_id, skb_queue_len(&dev->tx.tx_pkt[tx_done->descriptor_id]));
		pkts_pending = uccp420wlan_tx_free_buff_req(dev, tx_done, &queue);


		if (pkts_pending) {
			/*TODO...Do we need to check each skb for more_frames??*/
#if 0
			if ((queue == WLAN_AC_BCN) && (skb->priority == 1))
				more_frames = 1;
			else
				more_frames = 0;
#endif
			more_frames = 0;
			UMACTX_DEBUG("%s:%d Transmitting the Pending Frames:\n",__func__,__LINE__);
			if (__uccp420wlan_tx_frame(NULL, queue, tx_done->descriptor_id, more_frames, dev) < 0) {
				printk(KERN_DEBUG "%s-UMACTX: Unable to send pending frames, dropping ..\n", dev->name);
				tx_done->descriptor_id = tx_done->descriptor_id;
				for (pkt = 0; pkt < pkts_pending; pkt++) {
					tx_done->frm_status[pkt] = UMAC_EVENT_TX_DONE_ERROR_RETRY_LIMIT;
					tx_done->rate[pkt] = 0;
				}
				goto tx_complete;
			}
		} else {
			UMACTX_DEBUG("%s-UMACTX: No Pending Packets..\n", dev->name);
		}
	}
	for (vif_index = 0; vif_index < MAX_VIFS; vif_index++)
		if (vif_index_bitmap & (1 << vif_index))
			uccp420wlan_noa_event(FROM_TX_DONE, (void *)vif_index, (void *)dev, NULL);
#endif
}
