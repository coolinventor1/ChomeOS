// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#define pr_fmt(fmt) KBUILD_MODNAME ":data:%s: " fmt, __func__
#define dev_fmt(fmt) "data: " fmt

#include <linux/kernel.h>
#include <linux/kthread.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/netdevice.h>
#include <linux/sched.h>
#include <linux/skbuff.h>
#include <linux/slab.h>
#include <linux/spinlock.h>
#include <linux/workqueue.h>

#include "ccci_hif_dpmaif.h"
#include "dpmaif.h"
#include "mhccif.h"
#include "../ccmni/ccmni.h"
#include "../ccci_core/ccci_common.h"
#include "../mtk_pci.h"

static unsigned int dpmaif_pcie_lock_res_try_wait_cnt = DPMF_PCIE_LOCK_RES_TRY_WAIT_CNT;
static unsigned int dpmaif_dl_workqueue_time_limit = DPMF_WORKQUEUE_TIME_LIMIT;
static unsigned int dpmaif_ul_workqueue_delay_time = DPMF_TX_REL_TIMEOUT;
static unsigned int dpmaif_bat_burst_release_cnt = DPMF_BAT_CNT_UPDATE_THRESHOLD;
static unsigned int dpmaif_pit_burst_release_cnt = DPMF_PIT_CNT_UPDATE_THRESHOLD;

#define DPMF_CUR_CPU_INVALID	(-1)

static struct dpmaif_skb_info *dpmaif_skb_dequeue(struct md_dpmaif_ctrl *dpmaif_ctrl,
						  unsigned int index);

static inline unsigned int nomal_pit_bid(struct dpmaifq_normal_pit *pit_info)
{
	return (pit_info->h_bid << 13) + pit_info->buffer_id;
}

static void dpmf_get_cur_cpu(int *cpu)
{
	*cpu = get_cpu();
	put_cpu();
}

static void dpmf_set_skb_cs_type(unsigned int cs_result, struct sk_buff *skb)
{
	if (cs_result == DPMF_CS_RESULT_PASS)
		skb->ip_summed = CHECKSUM_UNNECESSARY;
	else
		skb->ip_summed = CHECKSUM_NONE;
}

static unsigned int ring_buf_get_next_wrdx(unsigned int  buf_len,
					   unsigned int buf_idx);

static inline int dpmaif_find_reload_cpu(struct md_dpmaif_ctrl *dpmaif_ctrl)
{
	int cpu;
	int i;

	for_each_online_cpu(cpu) {
		for (i = 0; i < DPMAIF_RXQ_NUM; i++)
			if (cpu == dpmaif_ctrl->rxq[i].cur_irq_cpu ||
			    cpu == dpmaif_ctrl->rxq[i].cur_rx_thrd_cpu)
				break;
		if (i == DPMAIF_RXQ_NUM)
			return cpu;
	}

	dpmf_get_cur_cpu(&cpu);

	return cpu;
}

/* common part */
static void dpmaif_queue_broadcast_state(struct md_dpmaif_ctrl *dpmaif_ctrl,
					 enum HIF_STATE state, enum direction dir, char qno)
{
	dev_dbg(dpmaif_ctrl->dev, "queue_broadcast_state: %s sta(q%d) %d\n",
		((dir == MTK_IN) ? "RX" : "TX"), (int)qno, (int)state);

	ccmni_queue_state_notify(dpmaif_ctrl->ctlb, state, qno);
}

static unsigned int ring_buf_get_next_wrdx(unsigned int buf_len,
					   unsigned int buf_idx)
{
	buf_idx++;
	if (buf_idx >= buf_len)
		buf_idx -= buf_len;

	return buf_idx;
}

static unsigned int ring_buf_readable(unsigned int total_cnt,
				      unsigned int rd_idx,
				      unsigned int wrt_idx)
{
	unsigned int pkt_cnt;

	if (wrt_idx >= rd_idx)
		pkt_cnt = wrt_idx - rd_idx;
	else
		pkt_cnt = total_cnt + wrt_idx - rd_idx;

	return pkt_cnt;
}

static unsigned int ring_buf_writeable(unsigned int total_cnt,
				       unsigned int rel_idx,
				       unsigned int wrt_idx)
{
	unsigned int pkt_cnt;

	if (wrt_idx < rel_idx)
		pkt_cnt = rel_idx - wrt_idx - 1;
	else
		pkt_cnt = total_cnt + rel_idx - wrt_idx - 1;

	return pkt_cnt;
}

static unsigned int ring_buf_releasable(unsigned int total_cnt,
					unsigned int rel_idx,
					unsigned int rd_idx)
{
	unsigned int pkt_cnt;

	if (rel_idx <= rd_idx)
		pkt_cnt = rd_idx - rel_idx;
	else
		pkt_cnt = total_cnt + rd_idx - rel_idx;

	return pkt_cnt;
}

/* RX part start */
static inline bool dpmaif_rx_push_need_reschedule(struct dpmaif_rx_queue *rxq)
{
	return (DPMF_CUR_CPU_INVALID ==
		rxq->cur_rx_thrd_cpu ||
		rxq->cur_rx_thrd_cpu ==
		rxq->cur_irq_cpu);
}

static inline int dpmaif_find_rx_push_cpu(struct md_dpmaif_ctrl *dpmaif_ctrl)
{
	int cpu;
	int i;

	for_each_online_cpu(cpu) {
		for (i = 0; i < DPMAIF_RXQ_NUM; i++)
			if (cpu == dpmaif_ctrl->rxq[i].cur_irq_cpu)
				break;
		if (i == DPMAIF_RXQ_NUM)
			return cpu;
	}

	dpmf_get_cur_cpu(&cpu);

	return cpu;
}

static inline void dpmaif_rx_push_thrd_reschedule(struct dpmaif_rx_queue *rxq)
{
	int cpu;
	struct md_dpmaif_ctrl *dpmaif_ctrl = rxq->dpmaif_ctrl;

	if (!dpmaif_ctrl) {
		pr_err("invalid para!\n");
		return;
	}

	/* set cpu affinity */
	cpu = dpmaif_find_rx_push_cpu(dpmaif_ctrl);
	if (likely(!set_cpus_allowed_ptr(current, cpumask_of(cpu)))) {
		rxq->cur_rx_thrd_cpu = cpu;
		dev_dbg(dpmaif_ctrl->dev, "Re-schedule rxq%d push thread(pid:%d) to cpu:%d\n",
			rxq->index, current->pid, cpu);
	} else {
		dev_err(dpmaif_ctrl->dev,
			"Try to schedule rxq%d push thread(pid:%d) to cpu:%d failed!\n",
			rxq->index, current->pid, cpu);
	}
}

static int dpmaif_net_rx_push_thread(void *arg)
{
	struct sk_buff *skb;
	struct dpmaif_rx_queue *q = (struct dpmaif_rx_queue *)arg;
	struct md_dpmaif_ctrl *hif_ctrl = q->dpmaif_ctrl;
	int count = 0;
	int ret;
	int netif_id;

	while (1) {
		if (skb_queue_empty(&q->skb_list.skb_list)) {
			dpmaif_queue_broadcast_state(hif_ctrl, RX_FLUSH,
						     MTK_IN, q->index);
			count = 0;

			ret = wait_event_interruptible(q->rx_wq,
						       (!skb_queue_empty(&q->skb_list.skb_list) ||
							kthread_should_stop()));
			if (ret == -ERESTARTSYS)
				continue;	/* FIXME */
		}
		if (kthread_should_stop())
			break;

		if (dpmaif_rx_push_need_reschedule(q))
			dpmaif_rx_push_thrd_reschedule(q);

		skb = ccci_skb_dequeue(&q->skb_list);
		if (!skb)
			continue;

		netif_id = ((struct lhif_header *)skb->data)->netif;
		skb_pull(skb, sizeof(struct lhif_header));
		ccmni_rx_callback(hif_ctrl->ctlb, netif_id, skb, NULL);
		count++;

		/* avoid the rx thread soft lockup */
		if (need_resched())
			cond_resched();
	}
	return 0;
}

/* SW write, Update write index of ring buffer to HW */
static int dpmaifq_set_rx_bat(struct md_dpmaif_ctrl *dpmaif_ctrl,
			      unsigned char q_num, unsigned int bat_cnt)
{
	struct dpmaif_rx_queue *rxq = &dpmaif_ctrl->rxq[q_num];
	struct dpmaif_bat_request *bat_req = rxq->bat_req;
	int ret = 0;
	unsigned short old_sw_rl_idx, new_sw_wr_idx, old_sw_wr_idx;

	if (unlikely(!rxq->que_started ||
		     bat_cnt >= bat_req->bat_size_cnt)) {
		dev_err(dpmaif_ctrl->dev, "que_start is false, bat_cnt:%d\n", bat_cnt);
		return -EINVAL;
	}

	old_sw_rl_idx = bat_req->bat_rel_rd_idx;
	old_sw_wr_idx = bat_req->bat_wr_idx;
	new_sw_wr_idx = old_sw_wr_idx + bat_cnt;

	if (old_sw_rl_idx > old_sw_wr_idx) {
		if (new_sw_wr_idx >= old_sw_rl_idx) {
			dev_err(dpmaif_ctrl->dev,
				"Rx bat flow check fail: new_sw_wr_idx >= old_sw_rl_idx\n");
			ret = -EINVAL;
		}
	} else {
		if (new_sw_wr_idx >= bat_req->bat_size_cnt) {
			new_sw_wr_idx = new_sw_wr_idx - bat_req->bat_size_cnt;
			if (new_sw_wr_idx >= old_sw_rl_idx) {
				dev_err(dpmaif_ctrl->dev, "Rx bat flow check fail\n");
				ret = -EINVAL;
			}
		}
	}

	if (ret < 0)
		goto exit;

	bat_req->bat_wr_idx = new_sw_wr_idx;

	dev_dbg(dpmaif_ctrl->dev, "%s--bat_wr_idx: %d, bat_cnt: %d, ret: %d\n",
		__func__, bat_req->bat_wr_idx, bat_cnt, ret);

exit:
	dev_dbg(dpmaif_ctrl->dev, "bat_cnt:%d, ret:%d\n", bat_cnt, ret);
	return ret;
}

#define GET_SKB_BY_ENTRY(skb_entry)\
	list_entry(skb_entry, struct dpmaif_skb_info, entry)

static struct dpmaif_skb_info *dpmaif_skb_dma_map(struct md_dpmaif_ctrl *dpmaif_ctrl,
						  struct sk_buff *skb)
{
	struct dpmaif_skb_info *skb_info;
	unsigned long long data_bus_addr;
	size_t data_len;

	if (unlikely(!skb))
		return NULL;

	skb_info = kmalloc(sizeof(*skb_info), GFP_KERNEL);
	if (unlikely(!skb_info))
		return NULL;

	/* DMA mapping */
	data_len = skb_data_size(skb);
	data_bus_addr = dma_map_single(dpmaif_ctrl->dev, skb->data, data_len, DMA_FROM_DEVICE);
	if (unlikely(dma_mapping_error(dpmaif_ctrl->dev, data_bus_addr))) {
		dev_err(dpmaif_ctrl->dev, "dma mapping fail\n");
		kfree(skb_info);
		return NULL;
	}

	INIT_LIST_HEAD(&skb_info->entry);
	skb_info->skb = skb;
	skb_info->data_len = data_len;
	skb_info->data_bus_addr = data_bus_addr;

	return skb_info;
}

static void *dpmaif_alloc_skb(struct md_dpmaif_ctrl *dpmaif_ctrl,
			      unsigned int size, int blocking)
{
	struct sk_buff *skb;
	unsigned int index;
	struct dpmaif_skb_queue *queue;
	struct dpmaif_skb_info *skb_info = NULL;

	if (unlikely(size > DPMA_SKB_SIZE_MAX))
		goto from_kernel;

	for (index = 0; index < dpmaif_ctrl->skb_pool.queue_cnt; index++) {
		queue = &dpmaif_ctrl->skb_pool.queue[DPMA_SKB_QUEUE_CNT - 1 - index];
		if (size <= queue->size) {
			skb_info = dpmaif_skb_dequeue(dpmaif_ctrl,
						      DPMA_SKB_QUEUE_CNT - 1 - index);
			if (unlikely(!skb_info || !skb_info->skb)) {
				dev_dbg(dpmaif_ctrl->dev,
					"Dequeue from skb(%u) queue fail, try alloc form kernel\n",
					size);
				kfree(skb_info);
				skb_info = NULL;
				goto from_kernel;
			}

			break;
		}
	}

	return skb_info;

from_kernel:
	skb = __dev_alloc_skb(size, GFP_KERNEL);
	if (likely(skb)) {
		skb_info = dpmaif_skb_dma_map(dpmaif_ctrl, skb);
		if (unlikely(!skb_info)) {
			dev_err(dpmaif_ctrl->dev, "skb dma mapping fail\n");
			dev_kfree_skb_any(skb);
		}
	}

	return skb_info;
}

static int dpmaif_alloc_rx_buf(struct md_dpmaif_ctrl *dpmaif_ctrl,
			       struct dpmaif_bat_request *bat_req,
			       unsigned char q_num, unsigned int buf_cnt,
			       int blocking, bool first_time)
{
	struct sk_buff *new_skb = NULL;
	struct dpmaif_bat_t *cur_bat;
	struct dpmaif_bat_skb_t *cur_skb;
	struct dpmaif_skb_info *skb_info;
	int ret, ret_hw = 0;
	unsigned int alloc_cnt, i;
	unsigned int bat_cnt, bat_max_cnt;
	unsigned short bat_star_idx, cur_bat_idx;
	unsigned long long data_base_addr;
	size_t data_len;
	unsigned int hw_wr_idx;

	alloc_cnt = buf_cnt;
	if (alloc_cnt == 0 || alloc_cnt > bat_req->bat_size_cnt) {
		dev_err(dpmaif_ctrl->dev, "Alloc_cnt is invalid !\n");
		return 0;
	}

	/* check bat buffer space */
	bat_max_cnt = bat_req->bat_size_cnt;
	bat_cnt = ring_buf_writeable(bat_max_cnt, bat_req->bat_rel_rd_idx,
				     bat_req->bat_wr_idx);

	dev_dbg(dpmaif_ctrl->dev, "Alloc_cnt:%d, bat_size_cnt:%d, writeable bat_cnt: %d\n",
		alloc_cnt, bat_req->bat_size_cnt, bat_cnt);

	if (unlikely(alloc_cnt > bat_cnt)) {
		dev_err(dpmaif_ctrl->dev, "Alloc bat buf not enough(%d>%d)\n", alloc_cnt, bat_cnt);
		return -ENOMEM;
	}

	bat_star_idx = bat_req->bat_wr_idx;

	/* Set buffer to be used */
	for (i = 0; i < alloc_cnt; i++) {
		cur_bat_idx = bat_star_idx + i;
		if (cur_bat_idx >= bat_max_cnt)
			cur_bat_idx = cur_bat_idx - bat_max_cnt;

		/* re-init check */
		cur_skb = ((struct dpmaif_bat_skb_t *)bat_req->bat_skb_ptr +
			cur_bat_idx);
		if (!cur_skb->skb) {
			skb_info = dpmaif_alloc_skb(dpmaif_ctrl,
						    bat_req->pkt_buf_sz,
						    blocking);
			if (likely(skb_info)) {
				new_skb = skb_info->skb;
				data_base_addr = skb_info->data_bus_addr;
				data_len = skb_info->data_len;
				kfree(skb_info);
			} else {
				dev_err(dpmaif_ctrl->dev, "DPMAIF alloc skb fail\n");
				break;
			}

			if (unlikely(!new_skb)) {
				dev_err(dpmaif_ctrl->dev, "Alloc skb:%d fail on q%d!(%d/%d)\n",
					bat_req->pkt_buf_sz, q_num, cur_bat_idx, blocking);
				break;
			}

			cur_bat = (struct dpmaif_bat_t *)bat_req->bat_base + cur_bat_idx;

			cur_bat->buffer_addr_ext = (u32)(data_base_addr >> 32);
			cur_bat->p_buffer_addr = (u32)data_base_addr;

			cur_skb->skb = new_skb;
			cur_skb->data_bus_addr = data_base_addr;
			cur_skb->data_len = data_len;
		} else {
			data_base_addr = cur_skb->data_bus_addr;
			cur_bat = (struct dpmaif_bat_t *)bat_req->bat_base + cur_bat_idx;
			cur_bat->buffer_addr_ext = (u32)(data_base_addr >> 32);
			cur_bat->p_buffer_addr = (u32)data_base_addr;
		}
	}
	/* Ensure RX SKBs are allocated and BAT entries are updated done before
	 * we notify HW there are new available BAT entries
	 */
	wmb();
	if (unlikely(i == 0))
		return -ENOMEM;

	ret = dpmaifq_set_rx_bat(dpmaif_ctrl, q_num, i);
	if (unlikely(ret < 0))
		return ret;

	if (!first_time)
		ret_hw = dpmaif_dl_add_bat_cnt(&dpmaif_ctrl->hif_hw_info, q_num, i);

	hw_wr_idx = dpmaif_dl_get_bat_wridx(&dpmaif_ctrl->hif_hw_info, DPF_RX_QNO_DFT);

	if (!first_time &&
	    hw_wr_idx != bat_req->bat_wr_idx) {
		dev_err(dpmaif_ctrl->dev,
			"%s--err: wr_idx miss match! hw_wr_idx: %d, sw_wr_idx: %d\n",
			__func__, hw_wr_idx, bat_req->bat_wr_idx);
	}

	return ret_hw < 0 ? ret_hw : ret;
}

static int dpmaifq_rel_rx_pit_entry(struct dpmaif_rx_queue *rxq,
				    unsigned short rel_entry_num)
{
	unsigned short old_sw_rel_idx, new_sw_rel_idx, old_hw_wr_idx;
	int ret;

	if (unlikely(!rxq->que_started))
		return 0;

	if (unlikely(rel_entry_num >= rxq->pit_size_cnt)) {
		dev_err(rxq->dpmaif_ctrl->dev, "Release pit entry check fail\n");
		return -EINVAL;
	}

	dev_dbg(rxq->dpmaif_ctrl->dev, "old: pit-rel/w/r-%d,%d,%d, to rel_count%d\n",
		rxq->pit_rel_rd_idx, rxq->pit_wr_idx, rxq->pit_rd_idx, rel_entry_num);

	dev_dbg(rxq->dpmaif_ctrl->dev, "%s--index: %d, old: pit-rel/w/r-%d,%d,%d, to rel_count%d\n",
		__func__, rxq->index, rxq->pit_rel_rd_idx, rxq->pit_wr_idx,
		rxq->pit_rd_idx, rel_entry_num);

	old_sw_rel_idx = rxq->pit_rel_rd_idx;
	new_sw_rel_idx = old_sw_rel_idx + rel_entry_num;

	old_hw_wr_idx = rxq->pit_wr_idx;

	/* queue had empty and no need to release */
	if (old_hw_wr_idx == old_sw_rel_idx)
		dev_dbg(rxq->dpmaif_ctrl->dev, "(old_hw_wr_idx == old_sw_rel_idx)\n");

	if (old_hw_wr_idx > old_sw_rel_idx) {
		if (new_sw_rel_idx > old_hw_wr_idx)
			dev_dbg(rxq->dpmaif_ctrl->dev, "(new_rel_idx > old_hw_wr_idx)\n");
	} else if (old_hw_wr_idx < old_sw_rel_idx) {
		if (new_sw_rel_idx >= rxq->pit_size_cnt) {
			new_sw_rel_idx = new_sw_rel_idx - rxq->pit_size_cnt;
			if (new_sw_rel_idx > old_hw_wr_idx)
				dev_dbg(rxq->dpmaif_ctrl->dev, "new_rel_idx > old_wr_idx\n");
		}
	}

	ret = dpmaif_dl_add_dlq_pit_remain_cnt(&rxq->dpmaif_ctrl->hif_hw_info,
					       rxq->index, rel_entry_num);

	if (likely(ret == 0))
		rxq->pit_rel_rd_idx = new_sw_rel_idx;
	else
		dev_err(rxq->dpmaif_ctrl->dev,
			"Release pit fail, pit-r/w/rel-%d,%d%d; rel_entry_num = %d, ret=%d\n",
			rxq->pit_rd_idx, rxq->pit_wr_idx,
			rxq->pit_rel_rd_idx, rel_entry_num, ret);

	return ret;
}

static inline void dpmaif_set_frag_bat_mask(struct dpmaif_rx_queue *rxq,
					    unsigned int bat_idx)
{
	spinlock_t *spin_lock = &rxq->dpmaif_ctrl->frag_bat_release_lock;
	unsigned long flags = 0;

	spin_lock_irqsave(spin_lock, flags);
	if (likely(rxq->bat_frag->bat_mask[bat_idx] == 0))
		rxq->bat_frag->bat_mask[bat_idx] = 1;
	else
		dev_err(rxq->dpmaif_ctrl->dev,
			"Try to set a bat mask value which already has been 1!\n");

	spin_unlock_irqrestore(spin_lock, flags);
}

static inline void dpmaif_set_pkt_bat_mask(struct dpmaif_rx_queue *rxq,
					   unsigned int bat_idx)
{
	spinlock_t *spin_lock = &rxq->dpmaif_ctrl->bat_release_lock;
	unsigned long flags;

	spin_lock_irqsave(spin_lock, flags);
	if (likely(rxq->bat_req->bat_mask[bat_idx] == 0))
		rxq->bat_req->bat_mask[bat_idx] = 1;
	else
		dev_err(rxq->dpmaif_ctrl->dev,
			"Try to set a bat mask value which already has been 1!\n");

	spin_unlock_irqrestore(spin_lock, flags);
	dev_dbg(rxq->dpmaif_ctrl->dev, "bat_idx: %d, mask: %d\r\n",
		bat_idx, rxq->bat_req->bat_mask[bat_idx]);
}

static int frag_bat_cur_bid_check(struct dpmaif_rx_queue *rxq,
				  unsigned int cur_bid)
{
	struct dpmaif_bat_request *bat_frag = rxq->bat_frag;
	struct page *page;

	if (unlikely(cur_bid >= DPMAIF_DL_FRG_ENTRY_SIZE)) {
		dev_err(rxq->dpmaif_ctrl->dev, "cur_bid[%d] err\n", cur_bid);
		return -EINVAL;
	}

	page = ((struct dpmaif_bat_page_t *)bat_frag->bat_skb_ptr +
		cur_bid)->page;
	if (unlikely(!page)) {
		rxq->check_bid_fail_cnt++;
		return -EINVAL;
	}

	return 0;
}

static int dpmaif_alloc_rx_frag(struct md_dpmaif_ctrl *dpmaif_ctrl,
				struct dpmaif_bat_request *bat_req,
				unsigned char q_num, unsigned int buf_cnt,
				int blocking, bool first_time)
{
	struct dpmaif_bat_t *cur_bat;
	struct dpmaif_bat_page_t *cur_page;
	void *data;
	struct page *page;
	unsigned long long data_base_addr;
	unsigned long offset;
	int size = L1_CACHE_ALIGN(bat_req->pkt_buf_sz);
	unsigned short cur_bat_idx;
	int i, ret = 0;
	unsigned int buf_space;

	if (buf_cnt == 0 || buf_cnt > bat_req->bat_size_cnt) {
		dev_err(dpmaif_ctrl->dev, "frag alloc_cnt is invalid !\n");
		return 0;
	}

	/* check bat buffer space */
	buf_space = ring_buf_writeable(bat_req->bat_size_cnt,
				       bat_req->bat_rel_rd_idx,
				       bat_req->bat_wr_idx);

	dev_dbg(dpmaif_ctrl->dev, "alloc_cnt:%d, bat_size_cnt:%d, writeable bat_cnt: %d\n",
		buf_cnt, bat_req->bat_size_cnt, buf_space);

	if (buf_cnt > buf_space) {
		dev_err(dpmaif_ctrl->dev, "alloc rx frag not enough(%d>%d)\n", buf_cnt, buf_space);
		return -ENOMEM;
	}

	cur_bat_idx = bat_req->bat_wr_idx;

	for (i = 0; i < buf_cnt; i++) {
		cur_page = ((struct dpmaif_bat_page_t *)bat_req->bat_skb_ptr +
			cur_bat_idx);

		if (!cur_page->page) {
			/* allocates a frag from a page for receive buffer. */
			data = netdev_alloc_frag(size);
			if (!data) {
				ret = -ENOMEM;
				break;
			}

			page = virt_to_head_page(data);
			offset = data - page_address(page);

			/* Get physical address of the RB */
			data_base_addr = dma_map_page(dpmaif_ctrl->dev,
						      page, offset,
						      bat_req->pkt_buf_sz,
						      DMA_FROM_DEVICE);
			if (unlikely(dma_mapping_error(dpmaif_ctrl->dev,
						       data_base_addr))) {
				dev_err(dpmaif_ctrl->dev, "DMA mapping fail\n");
				put_page(virt_to_head_page(data));
				ret = -ENOMEM;
				break;
			}

			/* set to dpmaif HW */
			cur_bat = ((struct dpmaif_bat_t *)bat_req->bat_base +
				cur_bat_idx);
			cur_bat->buffer_addr_ext = (u32)(data_base_addr >> 32);
			cur_bat->p_buffer_addr = (u32)data_base_addr;

			/* record frag information */
			cur_page->page = page;
			cur_page->data_bus_addr = data_base_addr;
			cur_page->offset = offset;
			cur_page->data_len = bat_req->pkt_buf_sz;
		} else {
			data_base_addr = cur_page->data_bus_addr;

			/* set to dpmaif HW */
			cur_bat = ((struct dpmaif_bat_t *)bat_req->bat_base +
				cur_bat_idx);
			cur_bat->buffer_addr_ext = (u32)(data_base_addr >> 32);
			cur_bat->p_buffer_addr = (u32)data_base_addr;
		}

		cur_bat_idx = ring_buf_get_next_wrdx(bat_req->bat_size_cnt,
						     cur_bat_idx);
	}
	/* Ensure RX page fragments are allocated and FRAG BAT entries are
	 * updated done before notifying HW about new available FRAG BAT entries
	 */
	wmb();

	bat_req->bat_wr_idx = cur_bat_idx;

	/* all rxq share one frag_bat table */
	q_num = DPF_RX_QNO_DFT;

	/* notify to HW */
	if (!first_time)
		dpmaif_dl_add_frg_cnt(&dpmaif_ctrl->hif_hw_info, q_num, i);

	return ret;
}

static int dpmaif_set_rx_frag_to_skb(struct dpmaif_rx_queue *rxq,
				     struct dpmaifq_normal_pit *pkt_inf_t,
				     struct dpmaif_cur_rx_skb_info *rx_skb_info)
{
	struct md_dpmaif_ctrl *dpmaif_ctrl = rxq->dpmaif_ctrl;
	struct sk_buff *base_skb = rx_skb_info->cur_skb;
	struct dpmaif_bat_page_t *cur_page_info = ((struct dpmaif_bat_page_t *)
		rxq->bat_frag->bat_skb_ptr + nomal_pit_bid(pkt_inf_t));
	struct page *page = cur_page_info->page;

	unsigned long long data_bus_addr, data_base_addr;
	int data_offset;
	unsigned int data_len;

	/* rx current frag data unmapping */
	dma_unmap_page(dpmaif_ctrl->dev, cur_page_info->data_bus_addr,
		       cur_page_info->data_len, DMA_FROM_DEVICE);
	if (unlikely(!page)) {
		dev_err(dpmaif_ctrl->dev, "frag check fail-bid:%d",
			nomal_pit_bid(pkt_inf_t));
		return -EINVAL;
	}

	/* calculate data address && data len. */
	data_bus_addr = pkt_inf_t->data_addr_ext;
	data_bus_addr = (data_bus_addr << 32) + pkt_inf_t->p_data_addr;
	data_base_addr = (unsigned long long)cur_page_info->data_bus_addr;
	data_offset = (int)(data_bus_addr - data_base_addr);

	data_len = pkt_inf_t->data_len;

	/* record to skb for user: fragment data to nr_frags */
	skb_add_rx_frag(base_skb, skb_shinfo(base_skb)->nr_frags,
			page, cur_page_info->offset + data_offset,
			data_len, cur_page_info->data_len);

	dev_dbg(dpmaif_ctrl->dev, "frags[] nr_frags: %u len: %u + %u = %u => %u\n",
		skb_shinfo(base_skb)->nr_frags,
		skb_headlen(base_skb), base_skb->data_len,
		base_skb->len, base_skb->truesize);

	cur_page_info->page = NULL;
	cur_page_info->offset = 0;
	cur_page_info->data_len = 0;

	return 0;
}

static int dpmaif_get_rx_frag(struct dpmaif_rx_queue *rxq,
			      int blocking, struct dpmaifq_normal_pit *pkt_inf_t,
			      struct dpmaif_cur_rx_skb_info *rx_skb_info)
{
	int ret;
	unsigned int cur_bid;

	cur_bid = nomal_pit_bid(pkt_inf_t);
	dev_dbg(rxq->dpmaif_ctrl->dev, "frag cur_bid = %d\n", cur_bid);

	/* check frag bid */
	ret = frag_bat_cur_bid_check(rxq, cur_bid);
	if (unlikely(ret < 0)) {
		dev_dbg(rxq->dpmaif_ctrl->dev, "frag_bat_cur_bid_check returns %d\n", ret);
		return ret;
	}

	/* set frag data to cur_skb skb_shinfo->frags[] */
	ret = dpmaif_set_rx_frag_to_skb(rxq, pkt_inf_t, rx_skb_info);
	if (ret < 0) {
		dev_err(rxq->dpmaif_ctrl->dev, "dpmaif_set_rx_frag_to_skb fail, ret = %d\n", ret);
		return ret;
	}

	/* mask bat and update BAT and reallocate buffer if needed */
	dpmaif_set_frag_bat_mask(rxq, cur_bid);

	return 0;
}

static int bat_cur_bid_check(struct dpmaif_rx_queue *rxq,
			     unsigned int cur_bid)
{
	struct dpmaif_bat_request *bat_req = rxq->bat_req;
	struct sk_buff *skb =
		((struct dpmaif_bat_skb_t *)bat_req->bat_skb_ptr +
			cur_bid)->skb;

	if (unlikely(!skb || cur_bid >= DPMAIF_DL_BAT_ENTRY_SIZE)) {
		rxq->check_bid_fail_cnt++;
		if (skb) {
			dev_kfree_skb_any(skb);
			((struct dpmaif_bat_skb_t *)bat_req->bat_skb_ptr + cur_bid)->skb = NULL;
		}
		return -EINVAL;
	}

	return 0;
}

static int dpmaif_check_pit_seq(struct dpmaif_rx_queue *rxq,
				struct dpmaifq_normal_pit *pit)
{
	int ret = -1;
	unsigned int expect_pit_seq;
	unsigned int cur_pit_seq;
	unsigned int count = 0;

	if (unlikely(!pit)) {
		dev_err(rxq->dpmaif_ctrl->dev, "txq%d Invalid PIT pointer\n", rxq->index);
		goto exit;
	}

	expect_pit_seq = rxq->expect_pit_seq;

	while (count <= DPMF_POLL_PIT_CNT_MAX) {
		cur_pit_seq = pit->pit_seq;
		if (cur_pit_seq > DPMF_PIT_SEQ_MAX) {
			dev_err(rxq->dpmaif_ctrl->dev, "txq%d Invalid PIT SEQ: %u, max: %u\n",
				rxq->index, cur_pit_seq, DPMF_PIT_SEQ_MAX);
			ret = -1;
			break;
		}

		if (cur_pit_seq == expect_pit_seq) {
			/* Check result pass */
			rxq->expect_pit_seq++;
			if (rxq->expect_pit_seq >= DPMF_PIT_SEQ_MAX)
				rxq->expect_pit_seq = 0;

			rxq->pit_seq_fail_cnt = 0;
			ret = 0;

			goto exit;
		} else {
			count++;
		}

		udelay(DPMF_POLL_PIT_TIME);
	}

	rxq->pit_seq_fail_cnt++;
	if (rxq->pit_seq_fail_cnt >= DPMAIF_PIT_SEQ_CHECK_FAIL_CNT) {
		ret = -1;
		rxq->pit_seq_fail_cnt = 0;
	}

exit:
	return ret;
}

static unsigned int dpmaif_chk_avail_pkt_bat_cnt(struct dpmaif_rx_queue *rxq)
{
	unsigned int count = 0;
	unsigned int i;
	unsigned int index;
	unsigned char mask_val;
	spinlock_t *spin_lock = &rxq->dpmaif_ctrl->bat_release_lock;
	unsigned long flags;

	dev_dbg(rxq->dpmaif_ctrl->dev, "bat_rel_rd_idx = %u, bat_size_cnt = %u\n",
		rxq->bat_req->bat_rel_rd_idx, rxq->bat_req->bat_size_cnt);

	for (i = 0; i < rxq->bat_req->bat_size_cnt; i++) {
		index = rxq->bat_req->bat_rel_rd_idx + i;
		if (index >= rxq->bat_req->bat_size_cnt)
			index -= rxq->bat_req->bat_size_cnt;

		spin_lock_irqsave(spin_lock, flags);
		mask_val = rxq->bat_req->bat_mask[index];
		spin_unlock_irqrestore(spin_lock, flags);

		if (mask_val == 1)
			count++;
		else
			break;
	}

	if (unlikely(count > rxq->bat_req->bat_size_cnt)) {
		dev_err(rxq->dpmaif_ctrl->dev, "PKT_BAT count(%u) > total PKT_BAT count(%u)\n",
			count, rxq->bat_req->bat_size_cnt);
		return 0;
	}
	dev_dbg(rxq->dpmaif_ctrl->dev, "count = %u\n", count);

	return count;
}

static unsigned int dpmaif_chk_avail_frag_bat_cnt(struct dpmaif_rx_queue *rxq)
{
	unsigned int count = 0;
	unsigned int i;
	unsigned int index;
	unsigned char mask_val;
	spinlock_t *spin_lock = &rxq->dpmaif_ctrl->frag_bat_release_lock;
	unsigned long flags;

	dev_dbg(rxq->dpmaif_ctrl->dev, "frag_bat_rel_rd_idx = %u, frag_bat_size_cnt = %u\n",
		rxq->bat_frag->bat_rel_rd_idx, rxq->bat_frag->bat_size_cnt);

	for (i = 0; i < rxq->bat_frag->bat_size_cnt; i++) {
		index = rxq->bat_frag->bat_rel_rd_idx + i;
		if (index >= rxq->bat_frag->bat_size_cnt)
			index -= rxq->bat_frag->bat_size_cnt;

		spin_lock_irqsave(spin_lock, flags);
		mask_val = rxq->bat_frag->bat_mask[index];
		spin_unlock_irqrestore(spin_lock, flags);

		if (mask_val == 1)
			count++;
		else
			break;
	}

	if (unlikely(count > rxq->bat_frag->bat_size_cnt)) {
		dev_err(rxq->dpmaif_ctrl->dev, "FRAG_BAT count(%u) > total FRAG_BAT count(%u)\n",
			count, rxq->bat_frag->bat_size_cnt);
		return 0;
	}

	dev_dbg(rxq->dpmaif_ctrl->dev, "count = %u\n", count);
	return count;
}

static int dpmaif_rel_dl_bat_entry(struct dpmaif_rx_queue *rxq,
				   unsigned int rel_entry_num)
{
	unsigned char q_num = rxq->index;
	unsigned short old_sw_rel_idx, new_sw_rel_idx, hw_rd_idx;
	unsigned int i;
	unsigned int index;
	spinlock_t *spin_lock = &rxq->dpmaif_ctrl->bat_release_lock;
	unsigned long flags;

	if (unlikely(!rxq->que_started))
		goto error;

	if (unlikely(rel_entry_num >= rxq->bat_req->bat_size_cnt || rel_entry_num == 0))
		goto error;

	old_sw_rel_idx = rxq->bat_req->bat_rel_rd_idx;
	new_sw_rel_idx = old_sw_rel_idx + rel_entry_num;

	hw_rd_idx = dpmaif_dl_get_bat_ridx(&rxq->dpmaif_ctrl->hif_hw_info, q_num);
	rxq->bat_req->bat_rd_idx = hw_rd_idx;
	dev_dbg(rxq->dpmaif_ctrl->dev, "normal_bat_rel: bat_rd_idx = %u, old_sw_rel_idx = %u\n",
		rxq->bat_req->bat_rd_idx, old_sw_rel_idx);
	dev_dbg(rxq->dpmaif_ctrl->dev, "new_sw_rel_idx = %u, bat_size_cnt = %u\n",
		new_sw_rel_idx, rxq->bat_req->bat_size_cnt);

	dev_dbg(rxq->dpmaif_ctrl->dev,
		"%s--rel_cnt: %d, bat_rel_rd_idx: %d, bat_rd_idx: %d, bat_wr_idx: %d",
		__func__, rel_entry_num, rxq->bat_req->bat_rel_rd_idx, rxq->bat_req->bat_rd_idx,
		rxq->bat_req->bat_wr_idx);
	/* queue had empty and no need to release */
	if (rxq->bat_req->bat_wr_idx == old_sw_rel_idx)
		goto error;

	if (hw_rd_idx > old_sw_rel_idx) {
		if (new_sw_rel_idx > hw_rd_idx)
			goto error;
	} else if (hw_rd_idx < old_sw_rel_idx) {
		if (new_sw_rel_idx >= rxq->bat_req->bat_size_cnt) {
			new_sw_rel_idx = new_sw_rel_idx - rxq->bat_req->bat_size_cnt;
			if (new_sw_rel_idx > hw_rd_idx)
				goto error;
		}
	}

	/* reset bat mask value */
	for (i = 0; i < rel_entry_num; i++) {
		index = rxq->bat_req->bat_rel_rd_idx + i;
		if (index >= rxq->bat_req->bat_size_cnt)
			index -= rxq->bat_req->bat_size_cnt;

		spin_lock_irqsave(spin_lock, flags);
		rxq->bat_req->bat_mask[index] = 0;
		spin_unlock_irqrestore(spin_lock, flags);
	}

	rxq->bat_req->bat_rel_rd_idx = new_sw_rel_idx;

	return rel_entry_num;

error:
	return -1;
}

static int dpmaif_rel_dl_frag_bat_entry(struct dpmaif_rx_queue *rxq,
					unsigned int rel_entry_num)
{
	unsigned char q_num = rxq->index;
	unsigned short old_sw_rel_idx, new_sw_rel_idx, hw_rd_idx;
	unsigned int i;
	unsigned int index;
	spinlock_t *spin_lock = &rxq->dpmaif_ctrl->frag_bat_release_lock;
	unsigned long flags;

	if (unlikely(!rxq->que_started))
		return -1;

	if (unlikely(rel_entry_num >= rxq->bat_frag->bat_size_cnt ||
		     rel_entry_num == 0))
		goto err;

	old_sw_rel_idx = rxq->bat_frag->bat_rel_rd_idx;
	new_sw_rel_idx = old_sw_rel_idx + rel_entry_num;

	hw_rd_idx = dpmaif_dl_get_frg_ridx(&rxq->dpmaif_ctrl->hif_hw_info, q_num);
	rxq->bat_frag->bat_rd_idx = hw_rd_idx;
	dev_dbg(rxq->dpmaif_ctrl->dev, "frag_bat_rel: bat_rd_idx = %u, old_sw_rel_idx = %u\n",
		rxq->bat_frag->bat_rd_idx, old_sw_rel_idx);
	dev_dbg(rxq->dpmaif_ctrl->dev, "new_sw_rel_idx = %u, bat_size_cnt = %u",
		new_sw_rel_idx, rxq->bat_frag->bat_size_cnt);

	/* queue had empty and no need to release */
	if (rxq->bat_frag->bat_wr_idx == old_sw_rel_idx)
		goto err;

	if (hw_rd_idx > old_sw_rel_idx) {
		if (new_sw_rel_idx > hw_rd_idx)
			goto err;
	} else if (hw_rd_idx < old_sw_rel_idx) {
		if (new_sw_rel_idx >= rxq->bat_frag->bat_size_cnt) {
			new_sw_rel_idx = new_sw_rel_idx - rxq->bat_frag->bat_size_cnt;
			if (new_sw_rel_idx > hw_rd_idx)
				goto err;
		}
	}

	/* reset bat mask value */
	for (i = 0; i < rel_entry_num; i++) {
		index = rxq->bat_frag->bat_rel_rd_idx + i;
		if (index >= rxq->bat_frag->bat_size_cnt)
			index -= rxq->bat_frag->bat_size_cnt;

		spin_lock_irqsave(spin_lock, flags);
		rxq->bat_frag->bat_mask[index] = 0;
		spin_unlock_irqrestore(spin_lock, flags);
	}

	rxq->bat_frag->bat_rel_rd_idx = new_sw_rel_idx;
	return rel_entry_num;

err:
	return -1;
}

static int dpmaif_dl_pit_rel_and_add(struct dpmaif_rx_queue *rxq)
{
	int ret = 0;

	if (likely(rxq->pit_remain_rel_cnt)) {
		if (rxq->pit_remain_rel_cnt >= dpmaif_pit_burst_release_cnt) {
			ret = dpmaifq_rel_rx_pit_entry(rxq,
						       rxq->pit_remain_rel_cnt);
			if (likely(ret == 0))
				rxq->pit_remain_rel_cnt = 0;
			else
				dev_err(rxq->dpmaif_ctrl->dev,
					"release pit fail, ret:%d\n", ret);
		}
	}
	return ret;
}

static int dpmaif_dl_pkt_bat_rel_and_add(struct dpmaif_rx_queue *rxq,
					 int blocking)
{
	int ret = 0;
	unsigned int bid_cnt;

	bid_cnt = dpmaif_chk_avail_pkt_bat_cnt(rxq);
	if (bid_cnt == 0)
		goto exit;

	/* batch release: DPMF_BAT_CNT_UPDATE_THRESHOLD */
	if (bid_cnt < dpmaif_bat_burst_release_cnt)
		goto exit;

	ret = dpmaif_rel_dl_bat_entry(rxq, bid_cnt);
	if (unlikely(ret <= 0)) {
		dev_err(rxq->dpmaif_ctrl->dev, "Release PKT BAT failed!\n");
		goto exit;
	}

	ret = dpmaif_alloc_rx_buf(rxq->dpmaif_ctrl, rxq->bat_req,
				  rxq->index, bid_cnt, blocking, false);

	if (unlikely(ret < 0)) {
		dev_err(rxq->dpmaif_ctrl->dev, "Allocate new RX buffer failed! ret:%d\n", ret);
		goto exit;
	}

exit:
	return ret;
}

static int dpmaif_dl_frag_bat_rel_and_add(struct dpmaif_rx_queue *rxq,
					  int blocking)
{
	int ret = 0;
	unsigned int bid_cnt;

	bid_cnt = dpmaif_chk_avail_frag_bat_cnt(rxq);
	if (bid_cnt == 0)
		goto exit;

	/* Frag BAT batch release: DPMF_BAT_CNT_UPDATE_THRESHOLD */
	if (bid_cnt < dpmaif_bat_burst_release_cnt)
		goto exit;

	ret = dpmaif_rel_dl_frag_bat_entry(rxq, bid_cnt);
	if (unlikely(ret <= 0)) {
		dev_err(rxq->dpmaif_ctrl->dev, "Release PKT BAT failed!\n");
		goto exit;
	}

	ret = dpmaif_alloc_rx_frag(rxq->dpmaif_ctrl, rxq->bat_frag,
				   rxq->index, bid_cnt, blocking, false);
	if (unlikely(ret < 0)) {
		dev_dbg(rxq->dpmaif_ctrl->dev, "Allocate new RX buffer failed! ret:%d\n", ret);
		goto exit;
	}

exit:
	return ret;
}

static inline void dpmaif_rx_msg_pit(struct dpmaif_rx_queue *rxq,
				     struct dpmaifq_msg_pit *msg_pit,
				     struct dpmaif_cur_rx_skb_info *rx_skb_info)
{
	rx_skb_info->cur_chn_idx = msg_pit->channel_id;
	rx_skb_info->check_sum = msg_pit->check_sum;
	rx_skb_info->pit_dp = msg_pit->dp;

	dev_dbg(rxq->dpmaif_ctrl->dev,
		"rxq%d received a message pkt: channel=%d, checksum=%d, dp=%d\n",
		rxq->index, rx_skb_info->cur_chn_idx, rx_skb_info->check_sum,
		rx_skb_info->pit_dp);
}

static int dpmaif_rx_set_data_to_skb(struct dpmaif_rx_queue *rxq,
				     struct dpmaifq_normal_pit *pkt_inf_t,
				     struct dpmaif_cur_rx_skb_info *rx_skb_info)
{
	struct md_dpmaif_ctrl *dpmaif_ctrl = rxq->dpmaif_ctrl;
	struct sk_buff *new_skb;
	struct dpmaif_bat_skb_t *cur_bat_skb = ((struct dpmaif_bat_skb_t *)
		rxq->bat_req->bat_skb_ptr + nomal_pit_bid(pkt_inf_t));

	unsigned long long data_bus_addr, data_base_addr;
	int data_offset;
	unsigned int data_len;
	unsigned int *temp_u32;
	/* rx current skb data unmapping */
	dma_unmap_single(dpmaif_ctrl->dev, cur_bat_skb->data_bus_addr,
			 cur_bat_skb->data_len, DMA_FROM_DEVICE);

	/* calculate data address && data len. */
	/* cur pkt physical address(in a buffer bid pointed) */
	data_bus_addr = pkt_inf_t->data_addr_ext;
	data_bus_addr = (data_bus_addr << 32) + pkt_inf_t->p_data_addr;
	data_base_addr = (unsigned long long)cur_bat_skb->data_bus_addr;
	data_offset = (int)(data_bus_addr - data_base_addr);

	data_len = pkt_inf_t->data_len;
	/* cur pkt data len */
	/* record to skb for user: wapper, enqueue */
	/* get skb which data contained pkt data */
	new_skb = cur_bat_skb->skb;
	new_skb->len = 0;
	skb_reset_tail_pointer(new_skb);
	/* set data len, data pointer */
	skb_reserve(new_skb, data_offset);

	if (unlikely((new_skb->tail + data_len) > new_skb->end)) {
		dev_err(dpmaif_ctrl->dev, "rxq%d pkt(%d/%d): len = 0x%x, offset=0x%llx-0x%llx\n",
			rxq->index, rxq->pit_rd_idx, nomal_pit_bid(pkt_inf_t),
			data_len, data_bus_addr, data_base_addr);
		dev_err(dpmaif_ctrl->dev, "skb(%p, %p, 0x%x, 0x%x)\n",
			new_skb->head, new_skb->data,
			(unsigned int)new_skb->tail,
			(unsigned int)new_skb->end);
		if (rxq->pit_rd_idx > 2) {
			temp_u32 = (unsigned int *)
				((struct dpmaifq_normal_pit *)
				rxq->pit_base + rxq->pit_rd_idx - 2);
			dev_err(dpmaif_ctrl->dev,
				"pit:%d data(%x, %x, %x, %x, %x, %x, %x, %x, %x)\n",
				rxq->pit_rd_idx - 2, temp_u32[0], temp_u32[1],
				temp_u32[2], temp_u32[3], temp_u32[4],
				temp_u32[5], temp_u32[6],
				temp_u32[7], temp_u32[8]);
		}
		return -EINVAL;
	}

	dump_skb_info(new_skb, (const char *)__func__, (int)__LINE__);
	skb_put(new_skb, data_len);

	dev_dbg(dpmaif_ctrl->dev, "set_data_to_skb: rx_skb_info->cur_skb len: %u+%u = %u => %u\n",
		skb_headlen(new_skb), new_skb->data_len,
		new_skb->len, new_skb->truesize);

	rx_skb_info->cur_skb = new_skb;
	cur_bat_skb->skb = NULL;
	return 0;
}

static int dpmaif_get_rx_pkt(struct dpmaif_rx_queue *rxq,
			     int blocking, struct dpmaifq_normal_pit *pkt_inf_t,
			     struct dpmaif_cur_rx_skb_info *rx_skb_info)
{
	unsigned int cur_bid, cur_pit;
	int ret;
	struct sk_buff *skb = NULL;

	cur_pit = rxq->pit_rd_idx;
	/* cur BID in pit info */
	cur_bid = nomal_pit_bid(pkt_inf_t);
	dev_dbg(rxq->dpmaif_ctrl->dev, "normal cur_bid = %d\n", cur_bid);

	skb = ((struct dpmaif_bat_skb_t *)rxq->bat_req->bat_skb_ptr + cur_bid)->skb;

	dev_dbg(rxq->dpmaif_ctrl->dev, "%s--cur_pit: %u, cur_bid: %u, skb: %llx\r\n",
		__func__, cur_pit, cur_bid, (u64)skb);
	/* check bid */
	ret = bat_cur_bid_check(rxq, cur_bid);
	if (ret < 0) {
		dev_dbg(rxq->dpmaif_ctrl->dev, "bat_cur_bid_check returns %d\n", ret);
		return ret;
	}

	/* set data to skb->data. */
	ret = dpmaif_rx_set_data_to_skb(rxq, pkt_inf_t, rx_skb_info);
	if (ret < 0) {
		dev_err(rxq->dpmaif_ctrl->dev, "rx set data to skb failed! ret = %d\n", ret);
		return ret;
	}

	/* mask bat, update BAT and reallocate buffer if needed */
	dpmaif_set_pkt_bat_mask(rxq, cur_bid);

	return 0;
}

static int dpmaifq_rx_notify_hw(struct dpmaif_rx_queue *rxq, int blocking)
{
	int ret;
	struct md_dpmaif_ctrl *dpmaif_ctrl = rxq->dpmaif_ctrl;

	/* normal bat release and add */
	queue_work_on(dpmaif_find_reload_cpu(dpmaif_ctrl),
		      dpmaif_ctrl->bat_rel_work_queue, &dpmaif_ctrl->bat_rel_work);

	ret = dpmaif_dl_pit_rel_and_add(rxq);
	if (ret < 0)
		dev_err(dpmaif_ctrl->dev, "dlq%d update pit fail\n", rxq->index);

	dev_dbg(dpmaif_ctrl->dev, "%s--dlq%d pit-w/r/rel-%d,%d,%d\n",
		__func__, rxq->index, rxq->pit_wr_idx, rxq->pit_rd_idx, rxq->pit_rel_rd_idx);

	return ret;
}

static void dpmaif_rx_skb(struct dpmaif_rx_queue *rxq,
			  struct dpmaif_cur_rx_skb_info *rx_skb_info)
{
	struct md_dpmaif_ctrl *dpmaif_ctrl = rxq->dpmaif_ctrl;
	struct sk_buff *new_skb = rx_skb_info->cur_skb;
	struct lhif_header *lhif_h;

	if (rx_skb_info->pit_dp) {
		dev_dbg(dpmaif_ctrl->dev, "dpmaif HW notifies software to drop the packet\n");
		dev_kfree_skb_any(new_skb);
		goto err;
	}

	dpmf_set_skb_cs_type(rx_skb_info->check_sum, new_skb);

	dev_dbg(dpmaif_ctrl->dev, "checksum type = %d, netif index = %d\n",
		new_skb->ip_summed, rx_skb_info->cur_chn_idx);

	dev_dbg(dpmaif_ctrl->dev, "DL skb: nr_frags:%u, skb len: %u+%u = %u=> %u\n",
		skb_shinfo(new_skb)->nr_frags,
		skb_headlen(new_skb), new_skb->data_len,
		new_skb->len, new_skb->truesize);

	if (!dpmaif_ctrl->napi_enable) {
		/* md put the ccmni_index to the msg pkt,
		 * so we need push it by self. maybe no need
		 */
		lhif_h = (struct lhif_header *)(skb_push(new_skb,
				sizeof(struct lhif_header)));
		lhif_h->netif = rx_skb_info->cur_chn_idx;

		/* Add data to rx thread SKB list */
		ccci_skb_enqueue(&rxq->skb_list, new_skb);
	} else {
		ccmni_rx_callback(dpmaif_ctrl->ctlb,
				  rx_skb_info->cur_chn_idx, new_skb, NULL);
	}

err:
	rx_skb_info->cur_skb = NULL;
}

static int dpmaif_rx_start(struct dpmaif_rx_queue *rxq, unsigned short pit_cnt,
			   int blocking, unsigned long time_limit)
{
	struct dpmaifq_normal_pit *pkt_inf_t;
	struct md_dpmaif_ctrl *dpmaif_ctrl;
	unsigned short rx_cnt;
	unsigned int cur_pit, pit_len;
	unsigned short recv_skb_cnt = 0;
	struct dpmaif_cur_rx_skb_info *cur_rx_skb_info;
	int ret = 0, ret_hw = 0;

	if (unlikely(!rxq || !rxq->dpmaif_ctrl)) {
		pr_err("NULL pointer!\n");
		goto error;
	}

	pit_len = rxq->pit_size_cnt;
	cur_rx_skb_info = &rxq->rx_data_info;

	dpmaif_ctrl = rxq->dpmaif_ctrl;
	cur_pit = rxq->pit_rd_idx;

	for (rx_cnt = 0; rx_cnt < pit_cnt; rx_cnt++) {
		if (!cur_rx_skb_info->msg_pit_received) {
			if (!blocking && time_after_eq(jiffies, time_limit)) {
				dev_dbg(dpmaif_ctrl->dev, "dlq%u rx timeout, cnt = %d/%d\n",
					rxq->index, rx_cnt, pit_cnt);
				break;
			}
		}

		pkt_inf_t = (struct dpmaifq_normal_pit *)rxq->pit_base + cur_pit;

		if (unlikely(dpmaif_check_pit_seq(rxq, pkt_inf_t))) {
			pr_err_ratelimited("dlq%u checks PIT SEQ fail\n", rxq->index);
			goto error;
		}

		if (pkt_inf_t->packet_type == DES_PT_MSG) {
			if (cur_rx_skb_info->msg_pit_received)
				dev_err(dpmaif_ctrl->dev, "dlq%u receive repeat msg_pit err\n",
					rxq->index);
			cur_rx_skb_info->msg_pit_received = true;
			dpmaif_rx_msg_pit(rxq,
					  (struct dpmaifq_msg_pit *)pkt_inf_t,
					  cur_rx_skb_info);
		} else if (pkt_inf_t->packet_type == DES_PT_PD) {
			if (pkt_inf_t->buffer_type != PKT_BUF_FRAG) {
				/* skb->data: add to skb ptr && record ptr.*/
				ret = dpmaif_get_rx_pkt(rxq, blocking,
							pkt_inf_t, cur_rx_skb_info);
			} else if (!cur_rx_skb_info->cur_skb) {
				/* msg + frag pit, no data pkt received. */
				dev_err(dpmaif_ctrl->dev,
					"rxq%d skb_idx < 0 pit/bat = %d, %d; buf: %d; %d, %d\n",
					rxq->index, cur_pit, nomal_pit_bid(pkt_inf_t),
					pkt_inf_t->buffer_type, rx_cnt,
					pit_cnt);
				ret = -EINVAL;
			} else {
				/* skb->frags[]: add to frags[]*/
				ret = dpmaif_get_rx_frag(rxq, blocking,
							 pkt_inf_t, cur_rx_skb_info);
			}

			/* check rx status */
			if (ret < 0) {
				cur_rx_skb_info->err_payload = 1;
				pr_err_ratelimited("rxq%d error payload!\n", rxq->index);
			}

			if (pkt_inf_t->c_bit == 0) {
				if (cur_rx_skb_info->err_payload == 0) {
					dpmaif_rx_skb(rxq, cur_rx_skb_info);
				} else if (cur_rx_skb_info->cur_skb) {
					dev_kfree_skb_any(cur_rx_skb_info->cur_skb);
					cur_rx_skb_info->cur_skb = NULL;
				}

				/* reinit cur_rx_skb_info */
				memset(cur_rx_skb_info, 0x00,
				       sizeof(struct dpmaif_cur_rx_skb_info));
				cur_rx_skb_info->msg_pit_received = false;

				if (!dpmaif_ctrl->napi_enable) {
					recv_skb_cnt++;
					if ((recv_skb_cnt & DPMF_RX_PUSH_THRESHOLD_MASK) == 0) {
						wake_up_all(&rxq->rx_wq);
						recv_skb_cnt = 0;
					}
				}
			}
		}

		/* get next pointer to get pkt data */
		cur_pit = ring_buf_get_next_wrdx(pit_len, cur_pit);
		rxq->pit_rd_idx = cur_pit;

		/* notify HW++ */
		rxq->pit_remain_rel_cnt++;
		if (rx_cnt > 0 && (rx_cnt % DPMF_NOTIFY_RELEASE_COUNT) == 0) {
			ret_hw = dpmaifq_rx_notify_hw(rxq, blocking);
			if (ret_hw < 0)
				break;
		}
	}

	/* still need sync to SW/HW cnt */
	if (!dpmaif_ctrl->napi_enable) {
		if (recv_skb_cnt)
			wake_up_all(&rxq->rx_wq);
	}

	/* update to HW */
	if (ret_hw == 0)
		ret_hw = dpmaifq_rx_notify_hw(rxq, blocking);
	if (ret_hw < 0 && ret == 0)
		ret = ret_hw;

	dev_dbg(dpmaif_ctrl->dev, "dlq%u-ret: %d, rx_cnt:%d\n", rxq->index, ret, rx_cnt);

	return ret < 0 ? ret : rx_cnt;

error:
	return -EAGAIN;
}

static unsigned int dpmaifq_poll_rx_pit(struct dpmaif_rx_queue *rxq)
{
	unsigned int pit_cnt;
	unsigned short sw_rd_idx, hw_wr_idx;

	if (!rxq->que_started)
		return 0;

	sw_rd_idx = rxq->pit_rd_idx;
	hw_wr_idx = dpmaif_dl_dlq_pit_get_wridx(&rxq->dpmaif_ctrl->hif_hw_info, rxq->index);
	pit_cnt = ring_buf_readable(rxq->pit_size_cnt, sw_rd_idx, hw_wr_idx);
	rxq->pit_wr_idx = hw_wr_idx;
	dev_dbg(rxq->dpmaif_ctrl->dev, "%s--index: %d, hw_wr_idx: %d, rd_idx: %d, cnt: %d",
		__func__, rxq->index, hw_wr_idx, rxq->pit_rd_idx, pit_cnt);
	return pit_cnt;
}

struct napi_struct *dpmaif_get_napi(struct md_dpmaif_ctrl *dpmaif_ctrl,
				    int qno)
{
	struct dpmaif_rx_queue *rxq;

	if (!dpmaif_ctrl) {
		pr_err("dpmaif_ctrl is a NULL pointer!\n");
		goto error;
	}

	rxq = &dpmaif_ctrl->rxq[qno];
	if (!rxq) {
		pr_err("dpmaif queue is a NULL pointer!\n");
		goto error;
	}

	return &rxq->napi;

error:
	return NULL;
}

static int dpmaif_napi_rx_skb(struct dpmaif_rx_queue *rxq,
			      struct dpmaif_cur_rx_skb_info *rx_skb_info)
{
	struct md_dpmaif_ctrl *dpmaif_ctrl = rxq->dpmaif_ctrl;
	struct sk_buff *new_skb = rx_skb_info->cur_skb;
	int ret = 0;

	if (unlikely(rx_skb_info->pit_dp)) {
		dev_dbg(dpmaif_ctrl->dev, "dpmaif HW notifies software to drop the packet\n");
		dev_kfree_skb_any(new_skb);
		goto err;
	}

	dpmf_set_skb_cs_type(rx_skb_info->check_sum, new_skb);

	dev_dbg(dpmaif_ctrl->dev, "checksum type = %d, netif index = %d\n",
		new_skb->ip_summed, rx_skb_info->cur_chn_idx);

	dev_dbg(dpmaif_ctrl->dev, "skb len: %u+%u = %u=> %u\n", skb_headlen(new_skb),
		new_skb->data_len, new_skb->len, new_skb->truesize);

	/* upload to ccmni */
	ret = ccmni_rx_callback(dpmaif_ctrl->ctlb,
				rx_skb_info->cur_chn_idx, new_skb, &rxq->napi);

err:
	rx_skb_info->cur_skb = NULL;
	return ret;
}

static int dpmaif_napi_rx_start(struct dpmaif_rx_queue *rxq,
				unsigned short pit_cnt, int blocking,
				unsigned int budget, int *once_more)
{
	struct dpmaifq_normal_pit *pkt_inf_t;
	struct md_dpmaif_ctrl *dpmaif_ctrl;
	unsigned short rx_cnt;
	unsigned int cur_pit, pit_len;
	struct dpmaif_cur_rx_skb_info *cur_rx_skb_info;
	int ret = 0, ret_hw = 0;
	unsigned int packets_cnt = 0;

	if (unlikely(!rxq || !rxq->dpmaif_ctrl)) {
		pr_err("NULL pointer!\n");
		return -EINVAL;
	}

	pit_len = rxq->pit_size_cnt;
	cur_rx_skb_info = &rxq->rx_data_info;

	dpmaif_ctrl = rxq->dpmaif_ctrl;
	cur_pit = rxq->pit_rd_idx;

	for (rx_cnt = 0; rx_cnt < pit_cnt; rx_cnt++) {
		if (!cur_rx_skb_info->msg_pit_received) {
			if (packets_cnt >= budget)
				break;
		}

		pkt_inf_t = (struct dpmaifq_normal_pit *)rxq->pit_base + cur_pit;

		if (unlikely(dpmaif_check_pit_seq(rxq, pkt_inf_t))) {
			pr_err_ratelimited("dlq%u checks PIT SEQ fail\n", rxq->index);
			*once_more = 1;
			return packets_cnt;
		}

		if (pkt_inf_t->packet_type == DES_PT_MSG) {
			if (cur_rx_skb_info->msg_pit_received)
				dev_err(dpmaif_ctrl->dev, "dlq%u receive repeat msg_pit err\n",
					rxq->index);
			cur_rx_skb_info->msg_pit_received = true;
			dpmaif_rx_msg_pit(rxq,
					  (struct dpmaifq_msg_pit *)pkt_inf_t,
					  cur_rx_skb_info);
		} else if (pkt_inf_t->packet_type == DES_PT_PD) {
			if (pkt_inf_t->buffer_type != PKT_BUF_FRAG) {
				/* skb->data: add to skb ptr && record ptr.*/
				ret = dpmaif_get_rx_pkt(rxq, blocking,
							pkt_inf_t, cur_rx_skb_info);
			} else if (!cur_rx_skb_info->cur_skb) {
				/* msg+frag pit, no data pkt received. */
				dev_err(dpmaif_ctrl->dev,
					"rxq%d skb_idx < 0 pit/bat = %d, %d; buf: %d; %d, %d\n",
					rxq->index, cur_pit, nomal_pit_bid(pkt_inf_t),
					pkt_inf_t->buffer_type, rx_cnt,
					pit_cnt);
				ret = -EINVAL;
			} else {
				/* skb->frags[]: add to frags[]*/
				ret = dpmaif_get_rx_frag(rxq, blocking,
							 pkt_inf_t, cur_rx_skb_info);
			}

			if (ret < 0) {
				/* move on pit index to skip error data */
				cur_rx_skb_info->err_payload = 1;
				pr_err_ratelimited("rxq%d error payload!\n", rxq->index);
			}

			if (pkt_inf_t->c_bit == 0) {
				/* last one, not msg pit, && data had rx.*/
				if (cur_rx_skb_info->err_payload == 0) {
					ret = dpmaif_napi_rx_skb(rxq, cur_rx_skb_info);
				} else {
					if (cur_rx_skb_info->cur_skb) {
						dev_kfree_skb_any(cur_rx_skb_info->cur_skb);
						cur_rx_skb_info->cur_skb = NULL;
					}
				}
				/* reinit cur_rx_skb_info */
				memset(cur_rx_skb_info, 0x00,
				       sizeof(struct dpmaif_cur_rx_skb_info));
				cur_rx_skb_info->msg_pit_received = false;
				packets_cnt++;
			}
		}

		/* get next pointer to get pkt data */
		cur_pit = ring_buf_get_next_wrdx(pit_len, cur_pit);
		rxq->pit_rd_idx = cur_pit;

		/* notify HW++ */
		rxq->pit_remain_rel_cnt++;
		if (rx_cnt > 0 && (rx_cnt % DPMF_NOTIFY_RELEASE_COUNT) == 0) {
			ret_hw = dpmaifq_rx_notify_hw(rxq, blocking);
			if (ret_hw < 0)
				break;
		}
	}

	/* update to HW */
	if (ret_hw == 0)
		ret_hw = dpmaifq_rx_notify_hw(rxq, blocking);

	if (ret_hw < 0 && ret == 0)
		ret = ret_hw;

	dev_dbg(dpmaif_ctrl->dev, "dlq%u ret: %d, rx_cnt:%d\n", rxq->index, ret, rx_cnt);

	return ret < 0 ? ret : packets_cnt;
}

static int dpmaif_napi_rx_data_collect(struct md_dpmaif_ctrl *hif_ctrl,
				       unsigned char q_num, int budget, int *once_more)
{
	struct dpmaif_rx_queue *rxq = &hif_ctrl->rxq[q_num];
	unsigned int cnt;
	int ret = 0;

	cnt = dpmaifq_poll_rx_pit(rxq);
	dev_dbg(hif_ctrl->dev, "dlq%u poll rx pit return %d, budget=%d\n",
		rxq->index, cnt, budget);

	dev_dbg(hif_ctrl->dev, "%s--dlq%u poll rx pit return %d, budget = %d, blocking = %d\n",
		__func__, rxq->index, cnt, budget, false);

	if (cnt) {
		ret = dpmaif_napi_rx_start(rxq, cnt, false, budget, once_more);
		dev_dbg(hif_ctrl->dev, "dlq%u dpmaif_napi_rx_start return %d\n", rxq->index, ret);

		if (unlikely(ret  < 0 && ret != -EAGAIN))
			dev_err(hif_ctrl->dev, "dlq%u rx ERR:%d\n", rxq->index, ret);
	}

	return ret;
}

int dpmaif_napi_rx_poll(struct napi_struct *napi, int budget)
{
	int once_more = 0;
	int work_done = 0;
	int rx_cnt;
	int each_budget;
	bool wait_complete;
	unsigned short try_cnt = 0;
	struct dpmaif_rx_queue *rxq = container_of(napi, struct dpmaif_rx_queue, napi);

	atomic_set(&rxq->rx_processing, 1);
	/* Ensure rx_processing is changed to 1 before actually begin RX flow */
	smp_mb();

	/* RPM lock */
	mtk_pm_runtime_get(rxq->dpmaif_ctrl->mtk_dev);

	mtk_pci_l_resource_lock(rxq->dpmaif_ctrl->mtk_dev,
				rxq->dpmaif_ctrl->lock_user);

	/* We check the wait result with one or several "try wait"
	 * for not blocking in interrupt contex
	 */
	do {
		wait_complete = mtk_pci_l_resource_try_wait_complete(rxq->dpmaif_ctrl->mtk_dev,
								     rxq->dpmaif_ctrl->lock_user);

		if (wait_complete)
			break;

		udelay(DPMF_POLL_RX_TIME);

		try_cnt++;
	} while (try_cnt < dpmaif_pcie_lock_res_try_wait_cnt); /* try wait up to 200us */

	if (!wait_complete) {
		dev_dbg(rxq->dpmaif_ctrl->dev,
			"rxq%d NAPI: Resource lock failed after %d attempts\n",
			rxq->index, try_cnt);
		/* do not use NAPI this time */
		napi_complete_done(napi, work_done);

		/* it's better not to try more times in interrupt context */
		/* we defer it to workqueue */
		queue_work(rxq->worker, &rxq->dpmaif_rxq_work);

		dpmaif_clr_ip_busy_sts(&rxq->dpmaif_ctrl->hif_hw_info);
	} else if (likely(rxq->que_started)) {
		while (work_done < budget) {
			each_budget = budget - work_done;
			rx_cnt = dpmaif_napi_rx_data_collect(rxq->dpmaif_ctrl,
							     rxq->index, each_budget,
							     &once_more);
			if (rx_cnt > 0)
				work_done += rx_cnt;
			else
				break;
		}

		if (unlikely(once_more)) {
			napi_gro_flush(napi, false);
			work_done = budget;
			dpmaif_clr_ip_busy_sts(&rxq->dpmaif_ctrl->hif_hw_info);
		} else if (work_done < budget) {
			napi_complete_done(napi, work_done);
			dpmaif_clr_ip_busy_sts(&rxq->dpmaif_ctrl->hif_hw_info);
			dpmaif_hw_dl_dlq_unmask_rx_done_intr(&rxq->dpmaif_ctrl->hif_hw_info,
							     rxq->index);
			dev_dbg(rxq->dpmaif_ctrl->dev, "dlq%u complete napi: work_done:%d < budget:%d\n",
				rxq->index, work_done, budget);
		} else {
			dpmaif_clr_ip_busy_sts(&rxq->dpmaif_ctrl->hif_hw_info);
		}
	}

	mtk_pci_l_resource_unlock(rxq->dpmaif_ctrl->mtk_dev,
				  rxq->dpmaif_ctrl->lock_user);

	/* RPM unlock */
	mtk_pm_runtime_put(rxq->dpmaif_ctrl->mtk_dev);

	atomic_set(&rxq->rx_processing, 0);

	return work_done;
}

/* may be called from workqueue or tasklet context,
 * tasklet with blocking=false
 */
static int dpmaif_rx_data_collect(struct md_dpmaif_ctrl *dpmaif_ctrl,
				  unsigned char q_num, int budget,
				  int blocking)
{
	struct dpmaif_rx_queue *rxq = &dpmaif_ctrl->rxq[q_num];
	unsigned int cnt, rd_cnt;
	int real_cnt;
	unsigned long time_limit = jiffies + msecs_to_jiffies(dpmaif_dl_workqueue_time_limit);

	do {
		cnt = dpmaifq_poll_rx_pit(rxq);
		dev_dbg(dpmaif_ctrl->dev,
			"dlq%u poll rx pit return %d, budget = %d, blocking = %d\n",
			rxq->index, cnt, budget, blocking);

		if (cnt) {
			rd_cnt = (cnt > budget && !blocking) ? budget : cnt;
			real_cnt = dpmaif_rx_start(rxq, rd_cnt, blocking, time_limit);
			dev_dbg(dpmaif_ctrl->dev, "dlq%u dpmaif_rx_start return %d\n",
				rxq->index, real_cnt);

			if (real_cnt < 0) {
				if (real_cnt != -EAGAIN)
					dev_err(dpmaif_ctrl->dev, "dlq%u rx ERROR: %d\n",
						rxq->index, real_cnt);
				return real_cnt;
			} else if (real_cnt < cnt) {
				return -EAGAIN;
			}
		}
	} while (cnt);

	return 0;
}

static void dpmaif_rxq_work(struct work_struct *work)
{
	struct dpmaif_rx_queue *rxq =
		container_of(work, struct dpmaif_rx_queue, dpmaif_rxq_work);
	struct md_dpmaif_ctrl *dpmaif_ctrl = rxq->dpmaif_ctrl;
	int ret;

	atomic_set(&rxq->rx_processing, 1);
	 /* Ensure rx_processing is changed to 1 before actually begin RX flow */
	smp_mb();

	if (unlikely(!rxq->que_started)) {
		atomic_set(&rxq->rx_processing, 0);
		dev_err(dpmaif_ctrl->dev, "RXQ:%d has not been started.\n", rxq->index);
		return;
	}

	/* RPM lock */
	mtk_pm_runtime_get(dpmaif_ctrl->mtk_dev);

	mtk_pci_l_resource_lock(dpmaif_ctrl->mtk_dev, dpmaif_ctrl->lock_user);

	/* we can try blocking wait for lock resource here in process context */
	mtk_pci_l_resource_wait_complete(dpmaif_ctrl->mtk_dev,
					 dpmaif_ctrl->lock_user);

	/* blocking=0:
	 * because of data performance, we want to finish the workqueue and
	 * reschedule the NAPI/tasklet mode after time_limit.
	 */
	ret = dpmaif_rx_data_collect(dpmaif_ctrl, rxq->index, rxq->budget, 0);

	if (ret == -EAGAIN) {
		if (dpmaif_ctrl->napi_enable)
			napi_schedule(&rxq->napi);
		else
			tasklet_hi_schedule(&rxq->dpmaif_rxq_task);

		dpmaif_clr_ip_busy_sts(&dpmaif_ctrl->hif_hw_info);
	} else if (unlikely(ret < 0)) {
		/* Rx done and empty interrupt will be enabled in workqueue */
		/* maybe we can try one more time */
		queue_work(rxq->worker, &rxq->dpmaif_rxq_work);
		dpmaif_clr_ip_busy_sts(&dpmaif_ctrl->hif_hw_info);
	} else {
		dpmaif_clr_ip_busy_sts(&dpmaif_ctrl->hif_hw_info);
		dpmaif_hw_dl_dlq_unmask_rx_done_intr(&dpmaif_ctrl->hif_hw_info, rxq->index);
	}

	mtk_pci_l_resource_unlock(dpmaif_ctrl->mtk_dev, dpmaif_ctrl->lock_user);

	/* RPM unlock */
	mtk_pm_runtime_put(dpmaif_ctrl->mtk_dev);

	atomic_set(&rxq->rx_processing, 0);
}

static void dpmaif_rxq_tasklet(unsigned long data)
{
	struct dpmaif_rx_queue *rxq = (struct dpmaif_rx_queue *)data;
	struct md_dpmaif_ctrl *dpmaif_ctrl = rxq->dpmaif_ctrl;
	int ret = 0;
	unsigned short try_cnt = 0;
	bool wait_complete;

	atomic_set(&rxq->rx_processing, 1);
	 /* Ensure rx_processing is changed to 1 before actually begin RX flow */
	smp_mb();

	if (unlikely(!rxq->que_started)) {
		atomic_set(&rxq->rx_processing, 0);
		dev_err(dpmaif_ctrl->dev, "tasklet RXQ:%d has not been started.\n", rxq->index);
		return;
	}

	/* RPM lock */
	mtk_pm_runtime_get(dpmaif_ctrl->mtk_dev);

	mtk_pci_l_resource_lock(dpmaif_ctrl->mtk_dev, dpmaif_ctrl->lock_user);

	/* We check the wait result with one or several "try wait"
	 * for not blocking in interrupt contex
	 */
	do {
		wait_complete = mtk_pci_l_resource_try_wait_complete(dpmaif_ctrl->mtk_dev,
								     dpmaif_ctrl->lock_user);

		if (wait_complete)
			break;

		udelay(DPMF_POLL_RX_TIME);

		try_cnt++;
	} while (try_cnt < dpmaif_pcie_lock_res_try_wait_cnt); /* try wait up to 200us */

	if (!wait_complete) {
		dev_dbg(dpmaif_ctrl->dev,
			"rxq%d tasklet try wait complete fail after %d attempts\n",
			rxq->index, try_cnt);
		/* it's better not to try more times in interrupt context */
		/* we defer it to workqueue */
		queue_work(rxq->worker,
			   &rxq->dpmaif_rxq_work);

		dpmaif_clr_ip_busy_sts(&dpmaif_ctrl->hif_hw_info);
	} else {
		ret = dpmaif_rx_data_collect(dpmaif_ctrl, rxq->index, rxq->budget, 0);
		dev_dbg(dpmaif_ctrl->dev, "rxq%d tasklet- dpmaif_rx_data_collect return %d\n",
			rxq->index, ret);

		if (ret == -EAGAIN) {
			tasklet_hi_schedule(&rxq->dpmaif_rxq_task);
			dpmaif_clr_ip_busy_sts(&dpmaif_ctrl->hif_hw_info);
		} else if (unlikely(ret < 0)) {
			/* Rx done and empty interrupt will be enabled in workqueue */
			queue_work(rxq->worker, &rxq->dpmaif_rxq_work);
			dpmaif_clr_ip_busy_sts(&dpmaif_ctrl->hif_hw_info);
		} else {
			dpmaif_clr_ip_busy_sts(&dpmaif_ctrl->hif_hw_info);
			dpmaif_hw_dl_dlq_unmask_rx_done_intr(&dpmaif_ctrl->hif_hw_info,
							     rxq->index);
		}
	}

	mtk_pci_l_resource_unlock(dpmaif_ctrl->mtk_dev,
				  dpmaif_ctrl->lock_user);

	/* RPM unlock */
	mtk_pm_runtime_put(dpmaif_ctrl->mtk_dev);

	atomic_set(&rxq->rx_processing, 0);

	dev_dbg(dpmaif_ctrl->dev, "rxq%d tasklet result %d\n", rxq->index, ret);
}

/* TX part start */
static unsigned int dpmaifq_poll_tx_drb(struct md_dpmaif_ctrl *dpmaif_ctrl,
					unsigned char q_num)
{
	struct dpmaif_tx_queue *txq;
	unsigned int drb_cnt = 0;
	unsigned short old_sw_rd_idx, new_hw_rd_idx;
	unsigned int hw_read_idx;
	unsigned long flags;

	txq = &dpmaif_ctrl->txq[q_num];
	if (!txq->que_started)
		return drb_cnt;

	old_sw_rd_idx = txq->drb_rd_idx;

	hw_read_idx = dpmaif_ul_get_ridx(&dpmaif_ctrl->hif_hw_info, q_num);

	new_hw_rd_idx = hw_read_idx / DPMAIF_UL_DRB_ENTRY_WORD;
	dev_dbg(dpmaif_ctrl->dev, "txq%d: read index=%d, new_hw_rd_idx=%d, old_sw_rd_idx=%d\n",
		q_num, hw_read_idx, new_hw_rd_idx, old_sw_rd_idx);

	if (new_hw_rd_idx >= DPMAIF_UL_DRB_ENTRY_SIZE) {
		dev_err(dpmaif_ctrl->dev, "Out of range read index: %u\n", new_hw_rd_idx);
		return 0;
	}

	if (old_sw_rd_idx <= new_hw_rd_idx)
		drb_cnt = new_hw_rd_idx - old_sw_rd_idx;
	else
		drb_cnt = txq->drb_size_cnt - old_sw_rd_idx + new_hw_rd_idx;

	spin_lock_irqsave(&txq->tx_lock, flags);
	txq->drb_rd_idx = new_hw_rd_idx;
	spin_unlock_irqrestore(&txq->tx_lock, flags);

	dev_dbg(dpmaif_ctrl->dev, "txq%d: drb-w/r/rel-%u,%u,%u) drb_cnt=%u\n",
		q_num, txq->drb_wr_idx,
		txq->drb_rd_idx, txq->drb_rel_rd_idx, drb_cnt);

	return drb_cnt;
}

static unsigned short dpmaif_release_tx_buffer(struct md_dpmaif_ctrl *dpmaif_ctrl,
					       unsigned char q_num,
					       int release_cnt)
{
	unsigned int drb_entry_num, idx;
	unsigned short cur_idx;
	struct dpmaif_drb_pd *cur_drb, *drb_base =
		(struct dpmaif_drb_pd *)(dpmaif_ctrl->txq[q_num].drb_base);
	struct sk_buff *skb_free;
	struct dpmaif_tx_queue *txq = &dpmaif_ctrl->txq[q_num];
	struct dpmaif_drb_skb *cur_drb_skb;
	unsigned long flags;

	if (release_cnt <= 0)
		return 0;

	spin_lock_irqsave(&txq->tx_lock, flags);
	drb_entry_num = txq->drb_size_cnt;
	cur_idx = txq->drb_rel_rd_idx;
	spin_unlock_irqrestore(&txq->tx_lock, flags);
	dev_dbg(dpmaif_ctrl->dev, "cur_idx:%d, release_cnt:%d\n", cur_idx, release_cnt);

	for (idx = 0; idx < release_cnt; idx++) {
		cur_drb = drb_base + cur_idx;
		if (cur_drb->dtyp == DES_DTYP_PD) {
			dev_dbg(dpmaif_ctrl->dev, "txq%d release tx drb %d\n", q_num, cur_idx);
			cur_drb_skb =
				((struct dpmaif_drb_skb *)txq->drb_skb_base +
				cur_idx);
			dma_unmap_single(dpmaif_ctrl->dev,
					 cur_drb_skb->bus_addr, cur_drb_skb->data_len,
					 DMA_TO_DEVICE);

			if (cur_drb->c_bit == 0) {
				skb_free = cur_drb_skb->skb;
				dev_dbg(dpmaif_ctrl->dev,
					"txq%u drb_skb = 0x%llx, cur_idx = %u, skb = 0x%llx\n",
					q_num, (u64)cur_drb_skb, cur_idx, (u64)skb_free);
			}
			if (cur_drb->c_bit == 0 && !skb_free) {
				dev_err(dpmaif_ctrl->dev,
					"txq%u: pkt(%u): drb check fail, drb-w/r/rel-%u,%u,%u)\n",
					q_num, cur_idx, txq->drb_wr_idx,
					txq->drb_rd_idx,
					txq->drb_rel_rd_idx);
				dev_err(dpmaif_ctrl->dev,
					"release_cnt = %u, this time index = %u\n",
					release_cnt, idx);
				return -EINVAL;
			}
			if (cur_drb->c_bit == 0)
				dev_kfree_skb_any(skb_free);

			cur_drb_skb->skb = NULL;
		} else {
			txq->last_ch_id =
				((struct dpmaif_drb_msg *)cur_drb)->channel_id;
		}

		spin_lock_irqsave(&txq->tx_lock, flags);
		cur_idx = ring_buf_get_next_wrdx(drb_entry_num, cur_idx);
		txq->drb_rel_rd_idx = cur_idx;
		atomic_inc(&txq->tx_budget);
		spin_unlock_irqrestore(&txq->tx_lock, flags);

		if ((ccmni_get_nic_cap(dpmaif_ctrl->ctlb) &
		     NIC_CAP_TXBUSY_STOP) && (atomic_read(&txq->tx_budget) >
					      txq->drb_size_cnt / 8))
			dpmaif_queue_broadcast_state(dpmaif_ctrl, TX_IRQ,
						     MTK_OUT, txq->index);
	}
	if (cur_drb->c_bit)
		dev_err(dpmaif_ctrl->dev, "txq%d_done: last one: c_bit != 0 ???\n", q_num);

	return idx;
}

static int dpmaif_tx_release(struct md_dpmaif_ctrl *dpmaif_ctrl,
			     unsigned char q_num, unsigned short budget)
{
	unsigned int rel_cnt, hw_rd_cnt;
	int real_rel_cnt;
	struct dpmaif_tx_queue *txq = &dpmaif_ctrl->txq[q_num];

	/* update rd idx: from HW */
	hw_rd_cnt = dpmaifq_poll_tx_drb(dpmaif_ctrl, q_num);
	rel_cnt = ring_buf_releasable(txq->drb_size_cnt, txq->drb_rel_rd_idx,
				      txq->drb_rd_idx);

	if (budget && rel_cnt > budget)
		real_rel_cnt = budget;
	else
		real_rel_cnt = rel_cnt;

	dev_dbg(dpmaif_ctrl->dev, "txq%d: rel:%u,%u,%u\n",
		q_num, hw_rd_cnt, rel_cnt, real_rel_cnt);

	/* release data buff */
	if (real_rel_cnt)
		real_rel_cnt = dpmaif_release_tx_buffer(dpmaif_ctrl, q_num,
							real_rel_cnt);

	return ((real_rel_cnt < rel_cnt) ? -EAGAIN : 0);
}

/* check if it is spurious TX done interrupt */
/* return false indicates there are remaining spurious interrupt */
static inline bool dpmaif_no_remain_spurious_tx_done_intr(struct dpmaif_tx_queue *txq)
{
	return (dpmaifq_poll_tx_drb(txq->dpmaif_ctrl, txq->index) > 0);
}

/* tx done */
static void dpmaif_tx_done(struct work_struct *work)
{
	struct delayed_work *dwork = to_delayed_work(work);
	struct dpmaif_tx_queue *txq =
		container_of(dwork, struct dpmaif_tx_queue, dpmaif_tx_work);
	struct md_dpmaif_ctrl *dpmaif_ctrl;
	int ret;

	dpmaif_ctrl = txq->dpmaif_ctrl;
	if (unlikely(!dpmaif_ctrl)) {
		pr_err("hif_ctrl is a NULL pointer!\n");
		goto exit;
	}

	mtk_pm_runtime_get(dpmaif_ctrl->mtk_dev);

	/* lock deep sleep as early as possible */
	mtk_pci_l_resource_lock(dpmaif_ctrl->mtk_dev, dpmaif_ctrl->lock_user);

	dev_dbg(dpmaif_ctrl->dev, "tx release begin\n");

	/* ensure that we are not in deep sleep */
	mtk_pci_l_resource_wait_complete(dpmaif_ctrl->mtk_dev,
					 dpmaif_ctrl->lock_user);

	ret = dpmaif_tx_release(dpmaif_ctrl, txq->index, txq->drb_size_cnt);
	dev_dbg(dpmaif_ctrl->dev, "tx release done\n");

	if (ret == -EAGAIN ||
	    (dpmaif_hw_check_clr_ul_done_status(&dpmaif_ctrl->hif_hw_info, txq->index) &&
		dpmaif_no_remain_spurious_tx_done_intr(txq))) {
		queue_delayed_work(dpmaif_ctrl->txq[txq->index].worker,
				   &dpmaif_ctrl->txq[txq->index].dpmaif_tx_work,
				   msecs_to_jiffies(dpmaif_ul_workqueue_delay_time));
		/* clear IP busy to give the device time to enter the low power state */
		dpmaif_clr_ip_busy_sts(&dpmaif_ctrl->hif_hw_info);
	} else {
		dpmaif_clr_ip_busy_sts(&dpmaif_ctrl->hif_hw_info);
		dpmaif_unmask_ul_que_interrupt(&dpmaif_ctrl->hif_hw_info, txq->index);
	}

	mtk_pci_l_resource_unlock(dpmaif_ctrl->mtk_dev, dpmaif_ctrl->lock_user);

	mtk_pm_runtime_put(dpmaif_ctrl->mtk_dev);

exit:
	return;
}

static void set_drb_msg(struct md_dpmaif_ctrl *dpmaif_ctrl,
			unsigned char q_num, unsigned short cur_idx,
	unsigned int pkt_len, unsigned short count_l,
	unsigned char channel_id, __be16 network_type)
{
	struct dpmaif_drb_msg *drb =
		((struct dpmaif_drb_msg *)dpmaif_ctrl->txq[q_num].drb_base +
		cur_idx);
	unsigned int *temp;

	drb->dtyp = DES_DTYP_MSG;
	drb->c_bit = 1;
	drb->packet_len = pkt_len;
	drb->count_l = count_l;
	drb->channel_id = channel_id;
	drb->l4_chk = 1;
	drb->network_type = 0;

	temp = (unsigned int *)drb;
	dev_dbg(dpmaif_ctrl->dev, "txq%d 0x%llx: drb message:%d: 0x%x, 0x%x\n",
		q_num, (u64)drb, cur_idx, temp[0], temp[1]);
}

static void set_drb_payload(struct md_dpmaif_ctrl *dpmaif_ctrl,
			    unsigned char q_num, unsigned short cur_idx,
			    unsigned long long data_addr,
			    unsigned int pkt_size, char last_one)
{
	struct dpmaif_drb_pd *drb =
		((struct dpmaif_drb_pd *)dpmaif_ctrl->txq[q_num].drb_base +
		cur_idx);
	unsigned int *temp;

	drb->dtyp = DES_DTYP_PD;
	if (last_one)
		drb->c_bit = 0;
	else
		drb->c_bit = 1;
	drb->data_len = pkt_size;
	drb->p_data_addr = (u32)data_addr;
	drb->data_addr_ext = (u32)(data_addr >> 32);
	temp = (unsigned int *)drb;
	dev_dbg(dpmaif_ctrl->dev,
		"txq%d 0x%llx: drb payload:%d: 0x%x, 0x%x, 0x%x, 0x%x\n",
		q_num, (u64)drb, cur_idx, temp[0], temp[1], temp[2], temp[3]);
}

static void record_drb_skb(struct md_dpmaif_ctrl *dpmaif_ctrl,
			   unsigned char q_num, unsigned short cur_idx,
			   struct sk_buff *skb, unsigned short is_msg,
			   unsigned short is_frag, unsigned short is_last_one,
			   dma_addr_t bus_addr, unsigned int data_len)
{
	struct dpmaif_drb_skb *drb_skb =
		((struct dpmaif_drb_skb *)dpmaif_ctrl->txq[q_num].drb_skb_base +
		cur_idx);
	unsigned int *temp;

	drb_skb->skb = skb;
	drb_skb->bus_addr = bus_addr;
	drb_skb->data_len = data_len;
	drb_skb->drb_idx = cur_idx;
	drb_skb->is_msg = is_msg;
	drb_skb->is_frag = is_frag;
	drb_skb->is_last_one = is_last_one;

	temp = (unsigned int *)drb_skb;
	dev_dbg(dpmaif_ctrl->dev,
		"txq%d 0x%llx: drb skb:%d: 0x%x, 0x%x, 0x%x, 0x%x\n",
		q_num, (u64)drb_skb, cur_idx, temp[0], temp[1], temp[2], temp[3]);
}

static int dpmaif_tx_send_skb_on_tx_thread(struct md_dpmaif_ctrl *dpmaif_ctrl,
					   struct dpmaif_tx_event *event)
{
	struct sk_buff *skb = event->skb;
	int qno = event->qno;
	struct dpmaif_tx_queue *txq;
	struct skb_shared_info *info;
	void *data_addr;
	unsigned int data_len;
	int ret = 0;
	unsigned short cur_idx, is_frag, is_last_one;
	struct ccci_header ccci_h;
	unsigned int wt_cnt, send_cnt, payload_cnt;
	dma_addr_t bus_addr;
	unsigned long flags;
	bool skb_pulled = false;
	int drb_wr_idx_backup = -1;

	if (unlikely(!skb))
		return 0;

	txq = &dpmaif_ctrl->txq[qno];

	dev_dbg(dpmaif_ctrl->dev, "ulq%d, drb: size:%d, w/r/rel-%d,%d,%d\n",
		qno, txq->drb_size_cnt, txq->drb_wr_idx,
		txq->drb_rd_idx, txq->drb_rel_rd_idx);

	atomic_set(&txq->tx_processing, 1);

	 /* Ensure tx_processing is changed to 1 before actually begin TX flow */
	smp_mb();

	if (unlikely(!txq->que_started ||
		     dpmaif_ctrl->dpmaif_state != HIFDPMAIF_STATE_PWRON)) {
		ret = -ENODEV;
		goto exit;
	}

	info = skb_shinfo(skb);

	if (unlikely(info->frag_list))
		dev_err(dpmaif_ctrl->dev, "Attention:ulq%d skb frag_list not supported!\n", qno);

	payload_cnt = info->nr_frags + 1;
	/* nr_frags: frag cnt, 1: skb->data, 1: msg drb */
	send_cnt = payload_cnt + 1;

	dev_dbg(dpmaif_ctrl->dev, "send_cnt=%u, tx_budget=%d, que_started=%d, tx_processing=%d\n",
		send_cnt, (int)atomic_read(&txq->tx_budget),
		(int)txq->que_started, (int)atomic_read(&txq->tx_processing));

	ccci_h = *(struct ccci_header *)skb->data;
	skb_pull(skb, sizeof(struct ccci_header));
	skb_pulled = true;

	spin_lock_irqsave(&txq->tx_lock, flags);
	/* update the drb_wr_idx */
	cur_idx = txq->drb_wr_idx;
	drb_wr_idx_backup = cur_idx;
	txq->drb_wr_idx += send_cnt;
	if (txq->drb_wr_idx >= txq->drb_size_cnt)
		txq->drb_wr_idx -= txq->drb_size_cnt;

	/* 3 send data. */
	/* 3.1 a msg drb first, then payload drb. */
	set_drb_msg(dpmaif_ctrl, txq->index, cur_idx, skb->len, 0,
		    ccci_h.data[0], skb->protocol);
	record_drb_skb(dpmaif_ctrl, txq->index, cur_idx, skb, 1, 0, 0, 0, 0);
	spin_unlock_irqrestore(&txq->tx_lock, flags);

	cur_idx = ring_buf_get_next_wrdx(txq->drb_size_cnt, cur_idx);

	/* 3.2 payload drb: skb->data + frags[] */
	for (wt_cnt = 0; wt_cnt < payload_cnt; wt_cnt++) {
		/* get data_addr && data_len */
		if (wt_cnt == 0) {
			data_len = skb_headlen(skb);
			data_addr = skb->data;
			is_frag = 0;
		} else {
			skb_frag_t *frag = info->frags + wt_cnt - 1;

			data_len = skb_frag_size(frag);
			data_addr = skb_frag_address(frag);
			is_frag = 1;
		}
		if (wt_cnt == payload_cnt - 1) {
			is_last_one = 1;
		} else {
			/* set 0~(n-1) drb, maybe none */
			is_last_one = 0;
		}

		/* tx mapping */
		bus_addr = dma_map_single(dpmaif_ctrl->dev, data_addr, data_len, DMA_TO_DEVICE);
		if (dma_mapping_error(dpmaif_ctrl->dev, bus_addr)) {
			dev_err(dpmaif_ctrl->dev, "dma mapping fail\n");
			ret = -ENOMEM;
			goto exit;
		}

		spin_lock_irqsave(&txq->tx_lock, flags);
		set_drb_payload(dpmaif_ctrl, txq->index, cur_idx, bus_addr, data_len,
				is_last_one);
		record_drb_skb(dpmaif_ctrl, txq->index, cur_idx, skb, 0, is_frag,
			       is_last_one, bus_addr, data_len);
		spin_unlock_irqrestore(&txq->tx_lock, flags);

		cur_idx = ring_buf_get_next_wrdx(txq->drb_size_cnt, cur_idx);
	}

	atomic_sub(send_cnt, &txq->tx_budget);

exit:
	dev_dbg(dpmaif_ctrl->dev,
		"send_skb end: txq%d, ret=%d, size=%d, drb-w/r/rel-%d,%d,%d\n",
		qno, ret, txq->drb_size_cnt, txq->drb_wr_idx,
		txq->drb_rd_idx, txq->drb_rel_rd_idx);

	atomic_set(&txq->tx_processing, 0);

	if (ret < 0) {
		dev_err(dpmaif_ctrl->dev,
			"send fail: drb_wr_idx_backup:%d, ret:%d\n",
			drb_wr_idx_backup, ret);

		if (skb_pulled)
			skb_push(skb, sizeof(struct ccci_header));

		if (drb_wr_idx_backup >= 0) {
			spin_lock_irqsave(&txq->tx_lock, flags);
			txq->drb_wr_idx = drb_wr_idx_backup;
			spin_unlock_irqrestore(&txq->tx_lock, flags);
		}
	}

	return ret;
}

/* must be called within protection of event_lock */
static inline void dpmaif_finish_event(struct dpmaif_tx_event *event)
{
	list_del(&event->entry);
	kfree(event);
}

static inline bool all_tx_list_is_empty(struct md_dpmaif_ctrl *dpmaif_ctrl)
{
	int i;
	bool is_empty = true;

	for (i = 0; i < DPMAIF_TXQ_NUM; i++) {
		if (!list_empty(&dpmaif_ctrl->txq[i].tx_event_queue)) {
			is_empty = false;
			break;
		}
	}

	return is_empty;
}

static inline int select_tx_queue(struct md_dpmaif_ctrl *dpmaif_ctrl)
{
	unsigned char i;
	unsigned char txq_id;
	int ret = -1;
	unsigned char txq_prio[HIF_TXQ_IN_USE] = {HIF_ACK_QUEUE, HIF_NORMAL_QUEUE};

	for (i = 0; i < HIF_TXQ_IN_USE; i++) {
		txq_id = txq_prio[dpmaif_ctrl->txq_select_times % HIF_TXQ_IN_USE];
		if (unlikely(!dpmaif_ctrl->txq[txq_id].que_started))
			break;

		if (!list_empty(&dpmaif_ctrl->txq[txq_id].tx_event_queue)) {
			ret = txq_id;
			dpmaif_ctrl->txq_select_times++;
			break;
		}
		dpmaif_ctrl->txq_select_times++;
	}

	return ret;
}

static int txq_burst_send_skb(struct dpmaif_tx_queue *txq)
{
	int ret = -1;
	unsigned long flags;
	struct dpmaif_tx_event *event;
	int i;
	int drb_cnt = 0;
	int drb_remain_cnt;

	spin_lock_irqsave(&txq->tx_lock, flags);
	drb_remain_cnt = ring_buf_writeable(txq->drb_size_cnt,
					    txq->drb_rel_rd_idx, txq->drb_wr_idx);
	spin_unlock_irqrestore(&txq->tx_lock, flags);

	/* write DRB descriptor information */
	for (i = 0; i < DPMF_SKB_TX_BURST_CNT; i++) {
		if (list_empty(&txq->tx_event_queue)) {
			ret = 0;
			break;
		}

		spin_lock_irqsave(&txq->tx_event_lock, flags);
		event = list_first_entry(&txq->tx_event_queue,
					 struct dpmaif_tx_event, entry);
		spin_unlock_irqrestore(&txq->tx_event_lock, flags);

		if (drb_remain_cnt < event->drb_cnt) {
			spin_lock_irqsave(&txq->tx_lock, flags);
			drb_remain_cnt = ring_buf_writeable(txq->drb_size_cnt,
							    txq->drb_rel_rd_idx,
							    txq->drb_wr_idx);
			spin_unlock_irqrestore(&txq->tx_lock, flags);
			continue;
		}

		drb_remain_cnt -= event->drb_cnt;

		ret = dpmaif_tx_send_skb_on_tx_thread(txq->dpmaif_ctrl, event);

		if (unlikely(ret < 0)) {
			dev_crit(txq->dpmaif_ctrl->dev,
				 "txq%d send skb fail, ret=%d\n", event->qno, ret);
			break;
		}

		drb_cnt += event->drb_cnt;
		spin_lock_irqsave(&txq->tx_event_lock, flags);
		dpmaif_finish_event(event);
		txq->tx_submit_skb_cnt--;
		spin_unlock_irqrestore(&txq->tx_event_lock, flags);
	}

	/* check send result if success */
	if (drb_cnt > 0) {
		txq->drb_lack = false;
		ret = drb_cnt;
	} else {
		if (ret == -1) {
			txq->drb_lack = true;
			ret = -ENOMEM;
		}
	}

	return ret;
}

static inline bool check_all_txq_drb_lack(struct md_dpmaif_ctrl *dpmaif_ctrl)
{
	bool ret = true;
	unsigned char i;

	for (i = 0; i < DPMAIF_TXQ_NUM; i++) {
		if (!list_empty(&dpmaif_ctrl->txq[i].tx_event_queue) &&
		    !dpmaif_ctrl->txq[i].drb_lack) {
			ret = false;
			break;
		}
	}

	return ret;
}

static void do_tx_hw_push(struct md_dpmaif_ctrl *dpmaif_ctrl)
{
	bool first_time = true;
	unsigned char txq_id;
	struct dpmaif_tx_queue *txq;
	int drb_send_cnt;
	int ret;

	dpmaif_ctrl->txq_select_times = 0;
	do {
		ret = select_tx_queue(dpmaif_ctrl);
		if (ret >= 0) {
			txq_id = (unsigned char)ret;
			txq = &dpmaif_ctrl->txq[txq_id];
			ret = txq_burst_send_skb(txq);
			if (ret > 0) {
				/* wait for the pcie resource locked done */
				if (first_time)
					mtk_pci_l_resource_wait_complete(dpmaif_ctrl->mtk_dev,
									 dpmaif_ctrl->lock_user);

				/* notify the dpmaif HW */
				drb_send_cnt = ret;
				ret = dpmaif_ul_add_wcnt(&dpmaif_ctrl->hif_hw_info,
							 txq_id,
							 drb_send_cnt * DPMAIF_UL_DRB_ENTRY_WORD);
				if (ret < 0)
					dev_err(dpmaif_ctrl->dev,
						"txq%d: dpmaif_ul_add_wcnt fail!\n", txq_id);
			} else {
				/* all txq the lack of DRB count */
				if (check_all_txq_drb_lack(dpmaif_ctrl))
					usleep_range(10, 20);
			}
		}
		first_time = false;

		/* avoid the soft lockup */
		if (need_resched())
			cond_resched();
	} while (!all_tx_list_is_empty(dpmaif_ctrl) &&
		 !kthread_should_stop() &&
		 (dpmaif_ctrl->dpmaif_state == HIFDPMAIF_STATE_PWRON));
}

static int dpmaif_tx_hw_push_thread(void *arg)
{
	struct md_dpmaif_ctrl *dpmaif_ctrl = (struct md_dpmaif_ctrl *)arg;
	int ret;

	while (1) {
		if (all_tx_list_is_empty(dpmaif_ctrl) ||
		    dpmaif_ctrl->dpmaif_state != HIFDPMAIF_STATE_PWRON) {
			ret = wait_event_interruptible(dpmaif_ctrl->tx_wq,
						       ((!all_tx_list_is_empty(dpmaif_ctrl) &&
						       dpmaif_ctrl->dpmaif_state ==
						       HIFDPMAIF_STATE_PWRON) ||
						       kthread_should_stop()));

			if (ret == -ERESTARTSYS)
				continue;
		}

		if (kthread_should_stop())
			break;

		ret = mtk_pm_runtime_get_sync(dpmaif_ctrl->mtk_dev);
		if (ret < 0) {
			dev_err(dpmaif_ctrl->dev, "rpm lock fail, ret:%d\n", ret);
			continue;
		}

		mtk_pci_l_resource_lock(dpmaif_ctrl->mtk_dev, dpmaif_ctrl->lock_user);
		do_tx_hw_push(dpmaif_ctrl);
		mtk_pci_l_resource_unlock(dpmaif_ctrl->mtk_dev, dpmaif_ctrl->lock_user);
		mtk_pm_runtime_put_sync(dpmaif_ctrl->mtk_dev);
	}

	return 0;
}

static int dpmaif_tx_thread_init(struct md_dpmaif_ctrl *dpmaif_ctrl)
{
	init_waitqueue_head(&dpmaif_ctrl->tx_wq);
	dpmaif_ctrl->tx_thread = kthread_run(dpmaif_tx_hw_push_thread,
					     dpmaif_ctrl, "dpmaif_tx_hw_push");

	return 0;
}

static void dpmaif_tx_thread_uninit(struct md_dpmaif_ctrl *dpmaif_ctrl)
{
	if (dpmaif_ctrl->tx_thread)
		kthread_stop(dpmaif_ctrl->tx_thread);
}

static inline unsigned char get_drb_cnt_per_skb(struct sk_buff *skb)
{
	/* normal drb (frags data + skb linear data) + msg drb */
	return (skb_shinfo(skb)->nr_frags + 1 + 1);
}

static bool check_tx_queue_drb_available(struct dpmaif_tx_queue *txq,
					 int send_drb_cnt)
{
	bool ret = true;
	unsigned long flags;
	int drb_remain_cnt;

	spin_lock_irqsave(&txq->tx_lock, flags);
	drb_remain_cnt = ring_buf_writeable(txq->drb_size_cnt,
					    txq->drb_rel_rd_idx,
					    txq->drb_wr_idx);
	spin_unlock_irqrestore(&txq->tx_lock, flags);

	dev_dbg(txq->dpmaif_ctrl->dev, "Writeable drb count:%d\n", drb_remain_cnt);

	/* Check tx buffer full */
	if (unlikely(drb_remain_cnt < send_drb_cnt))
		ret = false;

	return ret;
}

int dpmaif_tx_send_skb(struct md_dpmaif_ctrl *dpmaif_ctrl,
		       int qno, struct sk_buff *skb, int blocking)
{
	int ret = 0;
	struct dpmaif_tx_event *event;
	unsigned long flags;
	bool tx_drb_available = true;
	struct dpmaif_tx_queue *txq;
	int send_drb_cnt = get_drb_cnt_per_skb(skb);

	if (unlikely(!dpmaif_ctrl)) {
		pr_err("dpmaif_ctrl is a NULL pointer!\n");
		return 0;
	}

	if (unlikely(qno >= DPMAIF_TXQ_NUM)) {
		dev_err(dpmaif_ctrl->dev, "txq%d > %d\n", qno, DPMAIF_TXQ_NUM);
		ret = -EINVAL;
		goto fail;
	}

	txq = &dpmaif_ctrl->txq[qno];

	/* check tx queue drb full */
	if ((txq->tx_skb_stat++ % DPMF_SKB_TX_BURST_CNT) == 0)
		tx_drb_available = check_tx_queue_drb_available(txq, send_drb_cnt);

	if (likely(txq->tx_submit_skb_cnt < txq->tx_list_max_len &&
		   tx_drb_available)) {
		event = kmalloc(sizeof(*event),
				in_interrupt() ? GFP_ATOMIC : GFP_KERNEL);
		if (unlikely(!event)) {
			ret = -EBUSY;
			goto fail;
		}

		INIT_LIST_HEAD(&event->entry);
		event->qno = qno;
		event->skb = skb;
		event->blocking = blocking;
		event->drb_cnt = send_drb_cnt;

		spin_lock_irqsave(&txq->tx_event_lock, flags);
		list_add_tail(&event->entry, &txq->tx_event_queue);
		txq->tx_submit_skb_cnt++;
		spin_unlock_irqrestore(&txq->tx_event_lock, flags);
	} else {
		/* notify to ccmni layer, ccmni should carry off the net device tx queue. */
		if (likely(ccmni_get_nic_cap(dpmaif_ctrl->ctlb)
				& NIC_CAP_TXBUSY_STOP)) {
			dpmaif_queue_broadcast_state(dpmaif_ctrl, TX_FULL,
						     MTK_OUT, qno);
			dev_crit(dpmaif_ctrl->dev, "TX FULL!\n");
		}
		ret = -EBUSY;
	}

	/* wake up the tx thread */
	wake_up(&dpmaif_ctrl->tx_wq);

fail:
	return ret;
}

static void dpmaif_enable_irq(struct md_dpmaif_ctrl *dpmaif_ctrl)
{
	int i;
	struct dpmaif_isr_para *isr_para;

	if (atomic_cmpxchg(&dpmaif_ctrl->dpmaif_irq_enabled, 0, 1) == 0) {
		for (i = 0; i < ARRAY_SIZE(dpmaif_ctrl->isr_para); i++) {
			isr_para = &dpmaif_ctrl->isr_para[i];
			if (pcie_clear_set_ext_int(dpmaif_ctrl->mtk_dev,
						   isr_para->pcie_ext_int, false))
				dev_err(dpmaif_ctrl->dev,
					"unmask DPMAIF interrupt%d failed!\n", i);
		}
	}
}

static void dpmaif_disable_irq(struct md_dpmaif_ctrl *dpmaif_ctrl)
{
	int i;
	struct dpmaif_isr_para *isr_para;

	if (atomic_cmpxchg(&dpmaif_ctrl->dpmaif_irq_enabled, 1, 0) == 1) {
		for (i = 0; i < ARRAY_SIZE(dpmaif_ctrl->isr_para); i++) {
			isr_para = &dpmaif_ctrl->isr_para[i];
			if (pcie_clear_set_ext_int(dpmaif_ctrl->mtk_dev,
						   isr_para->pcie_ext_int, true))
				dev_err(dpmaif_ctrl->dev,
					"mask DPMAIF interrupt%d failed!\n", i);
		}
	}
}

static void dpmaif_irq_rx_done(struct md_dpmaif_ctrl *dpmaif_ctrl,
			       unsigned int que_mask)
{
	struct dpmaif_rx_queue *rxq;
	int qno;

	/* get the queue id */
	qno = ffs(que_mask) - 1;
	if (qno < 0 || qno > DPMAIF_RXQ_NUM - 1) {
		dev_err(dpmaif_ctrl->dev, "rxq err, qno:%u\n", qno);
		return;
	}

	rxq = &dpmaif_ctrl->rxq[qno];

	if (dpmaif_ctrl->napi_enable)
		napi_schedule(&rxq->napi);
	else
		tasklet_hi_schedule(&dpmaif_ctrl->rxq[qno].dpmaif_rxq_task);

	dpmf_get_cur_cpu(&dpmaif_ctrl->rxq[qno].cur_irq_cpu);
}

static void dpmaif_irq_tx_done(struct md_dpmaif_ctrl *dpmaif_ctrl,
			       unsigned int que_mask)
{
	int i;
	unsigned int intr_ul_que_done;

	for (i = 0; i < DPMAIF_TXQ_NUM; i++) {
		intr_ul_que_done = que_mask & (1 << i);
		if (intr_ul_que_done) {
			queue_delayed_work(dpmaif_ctrl->txq[i].worker,
					   &dpmaif_ctrl->txq[i].dpmaif_tx_work,
					   msecs_to_jiffies(dpmaif_ul_workqueue_delay_time));
		}
	}
}

static void dpmaif_irq_cb(struct dpmaif_isr_para *isr_para)
{
	struct md_dpmaif_ctrl *dpmaif_ctrl = isr_para->dpmaif_ctrl;
	struct dpmaif_hw_intr_st_para intr_status;
	int index;
	int hw_ret;

	if (unlikely(!dpmaif_ctrl)) {
		pr_err("dpmaif_ctrl is a NULL pointer!\n");
		return;
	}

	memset(&intr_status, 0, sizeof(struct dpmaif_hw_intr_st_para));

	/* gets HW interrupt types */
	hw_ret = dpmaif_hw_get_interrupt_status(&dpmaif_ctrl->hif_hw_info,
						(void *)&intr_status,
						isr_para->dlq_id);
	if (hw_ret < 0) {
		dev_err(dpmaif_ctrl->dev, "Get HW interrupt status failed!\n");
		return;
	}

	/* Clear level 1 interrupt status */
	/* Clear level 2 DPMAIF interrupt status firstly,
	 * then clear level 1 PCIE interrupt status
	 * to avoid empty interrupt
	 */
	mtk_pcie_clr_ext_int_sts(dpmaif_ctrl->mtk_dev, isr_para->pcie_ext_int);

	/* handles interrupts */
	for (index = 0; index < intr_status.intr_cnt; index++) {
		switch (intr_status.intr_types[index]) {
		case DPF_INTR_UL_DONE:
			dev_dbg(dpmaif_ctrl->dev, "UL interrupt: queue_mask(0x%x) UL done\n",
				intr_status.intr_queues[index]);
			dpmaif_irq_tx_done(dpmaif_ctrl,
					   intr_status.intr_queues[index]);
			break;

		case DPF_INTR_UL_DRB_EMPTY:
			dev_dbg(dpmaif_ctrl->dev, "UL interrupt: queue_mask(0x%x) DRB empty!\n",
				intr_status.intr_queues[index]);
			break;

		case DPF_INTR_UL_MD_NOTREADY:
			dev_dbg(dpmaif_ctrl->dev, "UL interrupt: MD not ready!\n");
			break;

		case DPF_INTR_UL_MD_PWR_NOTREADY:
			dev_dbg(dpmaif_ctrl->dev, "UL interrupt: MD power not ready!\n");
			break;

		case DPF_INTR_UL_LEN_ERR:
			pr_err_ratelimited("UL interrupt: length error!\n");
			break;

		case DPF_INTR_DL_DONE:
			dev_dbg(dpmaif_ctrl->dev, "DL interrupt: queue_mask(0x%x) DL done\n",
				intr_status.intr_queues[index]);
			dpmaif_irq_rx_done(dpmaif_ctrl,
					   intr_status.intr_queues[index]);
			break;

		case DPF_INTR_DL_SKB_LEN_ERR:
			pr_err_ratelimited("DL interrupt: skb length error!\n");
			break;

		case DPF_INTR_DL_BATCNT_LEN_ERR:
			pr_err_ratelimited("DL interrupt: packet BAT count length error!\n");
			dpmaif_unmask_dl_batcnt_len_err_interrupt(&dpmaif_ctrl->hif_hw_info);
			break;

		case DPF_INTR_DL_PITCNT_LEN_ERR:
			pr_err_ratelimited("DL interrupt: PIT count length error!\n");
			dpmaif_unmask_dl_pitcnt_len_err_interrupt(&dpmaif_ctrl->hif_hw_info);
			break;

		case DPF_INTR_DL_PKT_EMPTY_SET:
			pr_err_ratelimited("DL interrupt: packet BAT buffer empty!\n");
			break;

		case DPF_INTR_DL_FRG_EMPTY_SET:
			pr_err_ratelimited("DL interrupt: fragment BAT buffer empty!\n");
			break;

		case DPF_INTR_DL_MTU_ERR:
			pr_err_ratelimited("DL interrupt: MTU size error!\n");
			break;

		case DPF_INTR_DL_FRGCNT_LEN_ERR:
			pr_err_ratelimited("DL interrupt: fragment BAT count length error!\n");
			break;

		case DPF_DL_INT_DLQ0_PITCNT_LEN_ERR:
			pr_err_ratelimited("DL interrupt: DLQ0 PIT count length error!\n");
			dpmaif_dlq_unmask_rx_pit_cnt_len_err_intr(&dpmaif_ctrl->hif_hw_info,
								  DPF_RX_QNO_DFT);
			break;

		case DPF_DL_INT_DLQ1_PITCNT_LEN_ERR:
			pr_err_ratelimited("DL interrupt: DLQ1 PIT count length error!\n");
			dpmaif_dlq_unmask_rx_pit_cnt_len_err_intr(&dpmaif_ctrl->hif_hw_info,
								  DPF_RX_QNO1);
			break;

		case DPF_DL_INT_HPC_ENT_TYPE_ERR:
			pr_err_ratelimited("DL interrupt: HPC ENT type error!\n");
			break;

		case DPF_INTR_DL_DLQ0_DONE:
			dev_dbg(dpmaif_ctrl->dev, "DL DLQ0 interrupt: queue_mask(0x%x) DL done\n",
				intr_status.intr_queues[index]);
			dpmaif_irq_rx_done(dpmaif_ctrl,
					   intr_status.intr_queues[index]);
			break;

		case DPF_INTR_DL_DLQ1_DONE:
			dev_dbg(dpmaif_ctrl->dev, "DL DLQ1 interrupt: queue_mask(0x%x) DL done\n",
				intr_status.intr_queues[index]);
			dpmaif_irq_rx_done(dpmaif_ctrl,
					   intr_status.intr_queues[index]);
			break;

		default:
			dev_dbg(dpmaif_ctrl->dev, "DL interrupt: unknown interrupt!\n");
		}
	}
}

static int dpmaif_isr(void *data)
{
	unsigned char ext_int;
	struct dpmaif_isr_para *isr_para = (struct dpmaif_isr_para *)data;
	struct md_dpmaif_ctrl *dpmaif_ctrl = isr_para->dpmaif_ctrl;

	if (dpmaif_ctrl->dpmaif_state != HIFDPMAIF_STATE_PWRON) {
		dev_err(dpmaif_ctrl->dev, "the unexpected dpmaif isr!");
		goto exit;
	}

	ext_int = isr_para->pcie_ext_int;
	pcie_clear_set_ext_int(dpmaif_ctrl->mtk_dev, ext_int, true);
	dpmaif_irq_cb(isr_para);
	pcie_clear_set_ext_int(dpmaif_ctrl->mtk_dev, ext_int, false);
exit:
	return IRQ_HANDLED;
}

static void dpmaif_base_rel(struct md_dpmaif_ctrl *dpmaif_ctrl,
			    struct dpmaif_bat_request *bat_req)
{
	if (bat_req->bat_base)
		dma_free_coherent(dpmaif_ctrl->dev,
				  (bat_req->bat_size_cnt * sizeof(struct dpmaif_bat_t)),
				  bat_req->bat_base,
				  bat_req->bat_bus_addr);
}

static int dpmaif_bat_init(struct md_dpmaif_ctrl *dpmaif_ctrl,
			   struct dpmaif_bat_request *bat_req,
			   enum bat_type buf_type)
{
	int sw_buf_size = (buf_type == FRAG_BUF) ?
		sizeof(struct dpmaif_bat_page_t) :
		sizeof(struct dpmaif_bat_skb_t);

	bat_req->bat_size_cnt = (buf_type == FRAG_BUF) ?
		DPMAIF_DL_FRG_ENTRY_SIZE :
		DPMAIF_DL_BAT_ENTRY_SIZE;

	bat_req->skb_pkt_cnt = bat_req->bat_size_cnt;
	bat_req->pkt_buf_sz = (buf_type == FRAG_BUF) ?
		DPMAIF_BUF_FRAG_SIZE :
		DPMAIF_BUF_PKT_SIZE;

	bat_req->bat_rd_idx = 0;
	bat_req->bat_wr_idx = 0;
	bat_req->bat_rel_rd_idx = 0;

	/* alloc buffer for HW && AP SW */
	 bat_req->bat_base = dma_alloc_coherent(dpmaif_ctrl->dev,
						(bat_req->bat_size_cnt *
						 sizeof(struct dpmaif_bat_t)),
						&bat_req->bat_bus_addr, GFP_KERNEL);

	if (!bat_req->bat_base)
		return -ENOMEM;

	/* alloc buffer for AP SW to record skb information */
	bat_req->bat_skb_ptr =
		kzalloc((bat_req->skb_pkt_cnt * sw_buf_size), GFP_KERNEL);

	if (!bat_req->bat_skb_ptr)
		goto err_base;

	memset(bat_req->bat_base, 0, (bat_req->bat_size_cnt * sizeof(struct dpmaif_bat_t)));

	/* alloc buffer for BAT mask */
	bat_req->bat_mask = kcalloc(bat_req->bat_size_cnt,
				    sizeof(unsigned char), GFP_KERNEL);
	if (!bat_req->bat_mask)
		goto err_all;

	atomic_set(&bat_req->refcnt, 0);

	return 0;

err_all:
	kfree(bat_req->bat_skb_ptr);
err_base:
	dpmaif_base_rel(dpmaif_ctrl, bat_req);
	return -ENOMEM;
}

static void dpmaif_bat_rel(struct md_dpmaif_ctrl *dpmaif_ctrl,
			   struct dpmaif_bat_request *bat_req)
{
	struct dpmaif_bat_skb_t *cur_skb;
	unsigned int index;

	if (unlikely(!bat_req || !dpmaif_ctrl))
		return;

	if (!atomic_dec_and_test(&bat_req->refcnt))
		return;

	kfree(bat_req->bat_mask);
	bat_req->bat_mask = NULL;

	if (bat_req->bat_skb_ptr) {
		for (index = 0; index < bat_req->bat_size_cnt; index++) {
			cur_skb = ((struct dpmaif_bat_skb_t *)
				  bat_req->bat_skb_ptr + index);

			if (cur_skb->skb) {
				dma_unmap_single(dpmaif_ctrl->dev,
						 cur_skb->data_bus_addr,
						 cur_skb->data_len,
						 DMA_FROM_DEVICE);
				kfree_skb(cur_skb->skb);
				cur_skb->skb = NULL;
			}
		}

		kfree(bat_req->bat_skb_ptr);
		bat_req->bat_skb_ptr = NULL;
	}

	dpmaif_base_rel(dpmaif_ctrl, bat_req);
}

static void dpmaif_frag_bat_rel(struct md_dpmaif_ctrl *dpmaif_ctrl,
				struct dpmaif_bat_request *bat_req)
{
	unsigned int index;
	struct page *page;
	struct dpmaif_bat_page_t *cur_page;

	if (unlikely(!bat_req || !dpmaif_ctrl))
		return;

	if (!atomic_dec_and_test(&bat_req->refcnt))
		return;

	kfree(bat_req->bat_mask);
	bat_req->bat_mask = NULL;

	if (bat_req->bat_skb_ptr) {
		for (index = 0; index < bat_req->bat_size_cnt; index++) {
			cur_page = ((struct dpmaif_bat_page_t *)
				bat_req->bat_skb_ptr + index);
			page = cur_page->page;
			if (page) {
				/* rx unmapping */
				dma_unmap_page(dpmaif_ctrl->dev,
					       cur_page->data_bus_addr,
					       cur_page->data_len,
					       DMA_FROM_DEVICE);
				put_page(page);
				cur_page->page = NULL;
			}
		}
		kfree(bat_req->bat_skb_ptr);
		bat_req->bat_skb_ptr = NULL;
	}

	dpmaif_base_rel(dpmaif_ctrl, bat_req);
}

static int dpmaif_rx_buf_init(struct dpmaif_rx_queue *rxq)
{
	/* PIT buffer init */
	rxq->pit_size_cnt = DPMAIF_DL_PIT_ENTRY_SIZE;
	rxq->pit_rd_idx = 0;
	rxq->pit_wr_idx = 0;
	rxq->pit_rel_rd_idx = 0;
	rxq->expect_pit_seq = 0;
	rxq->pit_remain_rel_cnt = 0;

	rxq->cur_irq_cpu = DPMF_CUR_CPU_INVALID;
	rxq->cur_rx_thrd_cpu = DPMF_CUR_CPU_INVALID;
	rxq->pit_seq_fail_cnt = 0;

	memset(&rxq->rx_data_info, 0x00, sizeof(struct dpmaif_cur_rx_skb_info));
	rxq->rx_data_info.msg_pit_received = false;

	/* PIT init */
	rxq->pit_base = dma_alloc_coherent(rxq->dpmaif_ctrl->dev,
					   rxq->pit_size_cnt * sizeof(struct dpmaifq_normal_pit),
					   &rxq->pit_bus_addr, GFP_KERNEL);

	if (!rxq->pit_base) {
		dev_err(rxq->dpmaif_ctrl->dev, "pit request fail\n");
		return -ENOMEM;
	}

	dev_dbg(rxq->dpmaif_ctrl->dev, "sizeof(normal pit) = %lu, sizeof(msg pit) = %lu\n",
		sizeof(struct dpmaifq_normal_pit),
		sizeof(struct dpmaifq_msg_pit));

	memset(rxq->pit_base, 0, rxq->pit_size_cnt * sizeof(struct dpmaifq_normal_pit));

	/* BAT init */
	/* RXQ BAT table init */
	rxq->bat_req = &rxq->dpmaif_ctrl->bat_req;
	atomic_inc(&rxq->bat_req->refcnt);

	/* RXQ Frag BAT table init */
	rxq->bat_frag = &rxq->dpmaif_ctrl->bat_frag;
	atomic_inc(&rxq->bat_frag->refcnt);

	return 0;
}

static void dpmaif_rx_buf_rel(struct dpmaif_rx_queue *rxq)
{
	if (unlikely(!rxq || !rxq->dpmaif_ctrl))
		return;

	dpmaif_bat_rel(rxq->dpmaif_ctrl, rxq->bat_req);
	dpmaif_frag_bat_rel(rxq->dpmaif_ctrl, rxq->bat_frag);

	if (rxq->pit_base)
		dma_free_coherent(rxq->dpmaif_ctrl->dev,
				  rxq->pit_size_cnt * sizeof(struct dpmaifq_normal_pit),
				  rxq->pit_base,
				  rxq->pit_bus_addr);
}

static int dpmaif_rxq_init(struct dpmaif_rx_queue *queue)
{
	int ret;

	/* rxq data buffer(pit, bat...) init */
	ret = dpmaif_rx_buf_init(queue);
	if (ret < 0) {
		dev_err(&queue->dpmaif_ctrl->mtk_dev->pdev->dev, "RX buffer init fail, %d\n", ret);
		return ret;
	}

	INIT_WORK(&queue->dpmaif_rxq_work, dpmaif_rxq_work);
	queue->worker = alloc_workqueue("dpmaif_rx%d_worker",
					WQ_UNBOUND | WQ_MEM_RECLAIM | WQ_HIGHPRI,
					1, queue->index);

	/* init none napi resources */
	if (!queue->dpmaif_ctrl->napi_enable) {
		tasklet_init(&queue->dpmaif_rxq_task, dpmaif_rxq_tasklet,
			     (unsigned long)queue);

		/* rx push thread and skb list init */
		init_waitqueue_head(&queue->rx_wq);
		ccci_skb_queue_init(&queue->skb_list, queue->bat_req->skb_pkt_cnt,
				    SKB_RX_LIST_MAX_LEN, 0);
		queue->rx_thread = kthread_run(dpmaif_net_rx_push_thread,
					       queue, "dpmaif_rx%d_push", queue->index);
	}

	return 0;
}

static void ccci_skb_queue_rel(struct ccci_skb_queue *queue)
{
	struct sk_buff *skb;

	if (unlikely(!queue))
		return;

	while ((skb = skb_dequeue(&queue->skb_list)) != NULL)
		kfree_skb(skb);
}

static void dpmaif_rxq_rel(struct dpmaif_rx_queue *queue)
{
	if (unlikely(!queue))
		return;

	if (queue->worker) {
		flush_workqueue(queue->worker);
		destroy_workqueue(queue->worker);
	}

	if (!queue->dpmaif_ctrl->napi_enable) {
		if (queue->rx_thread)
			kthread_stop(queue->rx_thread);

		tasklet_disable(&queue->dpmaif_rxq_task);
		tasklet_kill(&queue->dpmaif_rxq_task);

		ccci_skb_queue_rel(&queue->skb_list);
	}

	dpmaif_rx_buf_rel(queue);
}

static int dpmaif_tx_buf_init(struct dpmaif_tx_queue *txq)
{
	/* DRB buffer init */
	txq->drb_size_cnt = DPMAIF_UL_DRB_ENTRY_SIZE;

	/* alloc buffer for HW && AP SW */
	txq->drb_base = dma_alloc_coherent(txq->dpmaif_ctrl->dev,
					   (txq->drb_size_cnt *
					    sizeof(struct dpmaif_drb_pd)),
					   &txq->drb_bus_addr, GFP_KERNEL);

	if (!txq->drb_base) {
		dev_err(txq->dpmaif_ctrl->dev, "drb request fail\n");
		return -ENOMEM;
	}

	memset(txq->drb_base, 0, txq->drb_size_cnt * sizeof(struct dpmaif_drb_pd));

	/* alloc buffer for AP SW to record the skb information */
	txq->drb_skb_base =
		kzalloc((txq->drb_size_cnt * sizeof(struct dpmaif_drb_skb)),
			GFP_KERNEL);
	if (!txq->drb_skb_base)
		return -ENOMEM;

	return 0;
}

static void dpmaif_tx_buf_rel(struct dpmaif_tx_queue *txq)
{
	unsigned int index;
	struct dpmaif_drb_skb *drb_skb;

	if (unlikely(!txq || !txq->dpmaif_ctrl))
		return;

	if (txq->drb_base)
		dma_free_coherent(txq->dpmaif_ctrl->dev,
				  (txq->drb_size_cnt * sizeof(struct dpmaif_drb_pd)),
				  txq->drb_base,
				  txq->drb_bus_addr);

	if (txq->drb_skb_base) {
		for (index = 0; index < txq->drb_size_cnt; index++) {
			drb_skb = ((struct dpmaif_drb_skb *)
				txq->drb_skb_base + index);
			if (drb_skb->skb) {
				dma_unmap_single(txq->dpmaif_ctrl->dev,
						 drb_skb->bus_addr, drb_skb->data_len,
						 DMA_TO_DEVICE);
				if (drb_skb->is_last_one) {
					kfree_skb(drb_skb->skb);
					drb_skb->skb = NULL;
				}
			}
		}

		kfree(txq->drb_skb_base);
		txq->drb_skb_base = NULL;
	}
}

static int dpmaif_txq_init(struct dpmaif_tx_queue *txq)
{
	int ret;

	/* TXQ tx list size init */
	spin_lock_init(&txq->tx_event_lock);
	INIT_LIST_HEAD(&txq->tx_event_queue);
	txq->tx_submit_skb_cnt = 0;
	txq->tx_skb_stat = 0;
	txq->tx_list_max_len = DPMAIF_UL_DRB_ENTRY_SIZE / 2;
	txq->drb_lack = false;

	init_waitqueue_head(&txq->req_wq);
	atomic_set(&txq->tx_budget, DPMAIF_UL_DRB_ENTRY_SIZE);

	/* init the drb dma buffer and tx skb record info buffer */
	ret = dpmaif_tx_buf_init(txq);
	if (ret) {
		dev_err(txq->dpmaif_ctrl->dev, "tx buffer init fail %d\n", ret);
		return ret;
	}

	/* init the tx delay workqueue */
	txq->worker = alloc_workqueue("md_dpmaif_tx%d_worker",
				      WQ_UNBOUND | WQ_MEM_RECLAIM |
				      (txq->index == 0 ? WQ_HIGHPRI : 0),
				      1, txq->index);
	INIT_DELAYED_WORK(&txq->dpmaif_tx_work, dpmaif_tx_done);
	spin_lock_init(&txq->tx_lock);

	return 0;
}

static void dpmaif_txq_rel(struct dpmaif_tx_queue *txq)
{
	unsigned long flags;
	struct dpmaif_tx_event *event, *event_next;

	if (unlikely(!txq))
		return;

	if (txq->worker) {
		flush_workqueue(txq->worker);
		destroy_workqueue(txq->worker);
	}

	spin_lock_irqsave(&txq->tx_event_lock, flags);
	list_for_each_entry_safe(event, event_next,
				 &txq->tx_event_queue, entry) {
		if (event->skb)
			dev_kfree_skb_any(event->skb);
		dpmaif_finish_event(event);
	}
	spin_unlock_irqrestore(&txq->tx_event_lock, flags);

	dpmaif_tx_buf_rel(txq);
}

static void dpmaif_isr_parameter_init(struct md_dpmaif_ctrl *dpmaif_ctrl)
{
	unsigned char i;
	struct dpmaif_isr_para *isr_para;

	/* set up the RXQ and ext_isr relation */
	dpmaif_ctrl->rxq_ext_int_mapping[DPF_RX_QNO0] = DPMAIF_INT;
	dpmaif_ctrl->rxq_ext_int_mapping[DPF_RX_QNO1] = DPMAIF2_INT;

	/* init the ext isr parameter */
	for (i = 0; i < DPMAIF_RXQ_NUM; i++) {
		isr_para = &dpmaif_ctrl->isr_para[i];
		isr_para->dpmaif_ctrl = dpmaif_ctrl;
		isr_para->dlq_id = i;
		isr_para->pcie_ext_int = dpmaif_ctrl->rxq_ext_int_mapping[i];
	}
}

static int dpmaif_platform_irq_init(struct md_dpmaif_ctrl *dpmaif_ctrl)
{
	int ret, i;
	enum pcie_int ext_int;
	struct dpmaif_isr_para *isr_para;

	/* pcie isr parameter init */
	dpmaif_isr_parameter_init(dpmaif_ctrl);

	/* register isr */
	for (i = 0; i < DPMAIF_RXQ_NUM; i++) {
		isr_para = &dpmaif_ctrl->isr_para[i];
		ext_int = isr_para->pcie_ext_int;
		pcie_clear_set_ext_int(dpmaif_ctrl->mtk_dev, ext_int, true);
		ret = mtk_pcie_register_ext_int_callback(dpmaif_ctrl->mtk_dev, ext_int,
							 dpmaif_isr, (void *)isr_para);
		if (ret < 0)
			dev_err(dpmaif_ctrl->dev, "Fail to register pcie ext interrupt isr\n");
		mtk_pcie_clr_ext_int_sts(dpmaif_ctrl->mtk_dev, ext_int);
		pcie_clear_set_ext_int(dpmaif_ctrl->mtk_dev, ext_int, false);
	}

	return ret;
}

static inline void *dpmaif_map_skb_deq(struct dpmaif_map_skb *skb_list)
{
	struct list_head *entry;

	entry = skb_list->head.next;
	if (likely(!list_empty(&skb_list->head) && entry)) {
		list_del(entry);
		skb_list->qlen--;
		return (void *)entry;
	}

	return NULL;
}

#define DPMF_MAP_SKB_QUE_EMPTY(skb_list) list_empty(&(skb_list).head)

static void dpmaif_skb_queue_rel(struct md_dpmaif_ctrl *dpmaif_ctrl,
				 unsigned int index)
{
	struct dpmaif_skb_queue *queue;
	struct dpmaif_skb_info *skb_info;
	struct list_head *entry;

	if (unlikely(!dpmaif_ctrl || index >= DPMA_SKB_QUEUE_CNT))
		return;

	queue = &dpmaif_ctrl->skb_pool.queue[index];
	while (!DPMF_MAP_SKB_QUE_EMPTY(queue->skb_list)) {
		entry = dpmaif_map_skb_deq(&queue->skb_list);
		if (likely(entry)) {
			skb_info = (struct dpmaif_skb_info *)
				GET_SKB_BY_ENTRY(entry);
			if (likely(skb_info)) {
				if (likely(skb_info->skb)) {
					dev_kfree_skb_any(skb_info->skb);
					skb_info->skb = NULL;
				}
				kfree(skb_info);
			}
		}
	}
}

static struct dpmaif_skb_info *dpmaif_skb_dequeue(struct md_dpmaif_ctrl *dpmaif_ctrl,
						  unsigned int index)
{
	unsigned long flags;
	struct dpmaif_skb_info *skb_info = NULL;
	struct list_head *entry;
	struct dpmaif_skb_queue *queue;
	struct dpmaif_skb_pool *pool;
	unsigned int max_len, qlen;

	if (unlikely(!dpmaif_ctrl || index >= DPMA_SKB_QUEUE_CNT))
		goto err;

	pool = &dpmaif_ctrl->skb_pool;
	queue = &pool->queue[index];

	spin_lock_irqsave(&queue->skb_list.lock, flags);
	entry = dpmaif_map_skb_deq(&queue->skb_list);
	max_len = queue->max_len;
	qlen = queue->skb_list.qlen;
	spin_unlock_irqrestore(&queue->skb_list.lock, flags);
	if (unlikely(!entry))
		goto busy;

	/* reload the skb pool */
	if (qlen < max_len * DPMA_RELOAD_TH_1 / DPMA_RELOAD_TH_2) {
		queue_work_on(dpmaif_find_reload_cpu(dpmaif_ctrl),
			      pool->pool_reload_work_queue, &pool->reload_work);
	}

	skb_info = (struct dpmaif_skb_info *)GET_SKB_BY_ENTRY(entry);

busy:
	if (!skb_info) {
		queue->busy_cnt++;
		dev_dbg(dpmaif_ctrl->dev, "skb queue(%u, %u, %lu, %u) empty, dequeue fail\n",
			index, queue->size, queue->busy_cnt,
			queue->skb_list.qlen);
	}

	return skb_info;

err:
	return NULL;
}

static void skb_reload_work(struct work_struct *work)
{
	struct md_dpmaif_ctrl *dpmaif_ctrl;
	struct dpmaif_skb_info *skb_info;
	struct dpmaif_skb_queue *queue;
	struct dpmaif_skb_pool *pool;
	unsigned int max_cnt;
	struct sk_buff *skb;
	unsigned long flags;
	unsigned int index;
	unsigned int size;
	unsigned int qlen;
	unsigned int cnt;

	if (unlikely(!work))
		return;

	pool = (struct dpmaif_skb_pool *)container_of(work,
		struct dpmaif_skb_pool, reload_work);

	dpmaif_ctrl = (struct md_dpmaif_ctrl *)container_of(pool,
		struct md_dpmaif_ctrl, skb_pool);

	for (index = 0; index < DPMA_SKB_QUEUE_CNT; index++) {
		queue = &pool->queue[index];

		spin_lock_irqsave(&queue->skb_list.lock, flags);
		size = queue->size;
		max_cnt = queue->max_len;
		qlen = queue->skb_list.qlen;
		spin_unlock_irqrestore(&queue->skb_list.lock, flags);

		if (qlen >= max_cnt * DPMA_RELOAD_TH_1 / DPMA_RELOAD_TH_2)
			continue;
		cnt = max_cnt - qlen;
		while (cnt--) {
			skb = __dev_alloc_skb(size, GFP_KERNEL);
			if (!skb)
				continue;
			skb_info = dpmaif_skb_dma_map(dpmaif_ctrl, skb);
			if (skb_info) {
				spin_lock_irqsave(&queue->skb_list.lock, flags);
				list_add_tail(&skb_info->entry, &queue->skb_list.head);
				queue->skb_list.qlen++;
				spin_unlock_irqrestore(&queue->skb_list.lock, flags);
			} else {
				dev_kfree_skb_any(skb);
			}
		}
	}
}

static inline unsigned int dpmaif_skb_avail_cnt(struct md_dpmaif_ctrl *dpmaif_ctrl,
						int q_index)
{
	struct dpmaif_skb_queue *queue;
	unsigned long flags;
	unsigned int result = 0;

	if (likely(dpmaif_ctrl)) {
		queue = &dpmaif_ctrl->skb_pool.queue[q_index];

		spin_lock_irqsave(&queue->skb_list.lock, flags);

		result = queue->skb_list.qlen;

		spin_unlock_irqrestore(&queue->skb_list.lock, flags);
	}

	return result;
}

static int dpmaif_skb_queue_init_struct(struct md_dpmaif_ctrl *dpmaif_ctrl,
					unsigned int index)
{
	struct dpmaif_skb_queue *queue;
	unsigned int size;
	unsigned int max_cnt;

	queue = &dpmaif_ctrl->skb_pool.queue[index];
	size = DPMA_SKB_SIZE_MAX / (1 << index);
	max_cnt = DPMA_SKB_QUEUE_SIZE / DPMA_SKB_SIZE_TRUE(size);

	if (size < DPMA_SKB_TRUE_SIZE_MIN)
		return -EINVAL;

	INIT_LIST_HEAD(&queue->skb_list.head);
	spin_lock_init(&queue->skb_list.lock);
	queue->skb_list.qlen = 0;
	queue->size = size;
	queue->max_len = max_cnt;
	queue->busy_cnt = 0;

	return 0;
}

static int dpmaif_skb_pool_init(struct md_dpmaif_ctrl *dpmaif_ctrl)
{
	struct dpmaif_skb_pool *pool;
	int index;
	int ret;

	pool = &dpmaif_ctrl->skb_pool;
	pool->queue_cnt = DPMA_SKB_QUEUE_CNT;

	/* init the skb queue structure */
	for (index = 0; index < pool->queue_cnt; index++) {
		ret = dpmaif_skb_queue_init_struct(dpmaif_ctrl, index);
		if (unlikely(ret)) {
			dev_err(dpmaif_ctrl->dev, "Init skb_queue:%d fail\n", index);
			return ret;
		}
	}

	/* init pool reload work */
	pool->pool_reload_work_queue = alloc_workqueue("dpmaif_skb_pool_reload_work",
						       WQ_MEM_RECLAIM | WQ_HIGHPRI, 1);
	if (!pool->pool_reload_work_queue) {
		dev_err(dpmaif_ctrl->dev, "Create the pool_reload_work_queue fail\n");
		return -ENOMEM;
	}

	INIT_WORK(&pool->reload_work, skb_reload_work);

	/* schedule the skb pool reload workqueue */
	queue_work_on(dpmaif_find_reload_cpu(dpmaif_ctrl),
		      pool->pool_reload_work_queue, &pool->reload_work);

	return 0;
}

static void dpmaif_skb_pool_rel(struct md_dpmaif_ctrl *dpmaif_ctrl)
{
	unsigned int index;
	struct dpmaif_skb_pool *pool;

	if (unlikely(!dpmaif_ctrl))
		return;

	pool = &dpmaif_ctrl->skb_pool;

	flush_work(&pool->reload_work);

	if (pool->pool_reload_work_queue) {
		flush_workqueue(pool->pool_reload_work_queue);
		destroy_workqueue(pool->pool_reload_work_queue);
		pool->pool_reload_work_queue = NULL;
	}

	for (index = 0; index < DPMA_SKB_QUEUE_CNT; index++)
		dpmaif_skb_queue_rel(dpmaif_ctrl, index);
}

static void dpmaif_bat_rel_work(struct work_struct *work)
{
	struct md_dpmaif_ctrl *dpmaif_ctrl;
	struct dpmaif_rx_queue *rxq;
	int blocking = 1;
	int ret;

	dpmaif_ctrl = (struct md_dpmaif_ctrl *)container_of(work,
		struct md_dpmaif_ctrl, bat_rel_work);

	mtk_pm_runtime_get(dpmaif_ctrl->mtk_dev);

	mtk_pci_l_resource_lock(dpmaif_ctrl->mtk_dev, dpmaif_ctrl->lock_user);

	/* ALL RXQ use one bat table, so choose DPF_RX_QNO_DFT */
	rxq = &dpmaif_ctrl->rxq[DPF_RX_QNO_DFT];

	mtk_pci_l_resource_wait_complete(dpmaif_ctrl->mtk_dev,
					 dpmaif_ctrl->lock_user);

	/* normal bat release and add */
	ret = dpmaif_dl_pkt_bat_rel_and_add(rxq, blocking);
	if (ret < 0)
		dev_dbg(dpmaif_ctrl->dev, "Update normal bat fail\n");

	/* frag bat release and add */
	ret = dpmaif_dl_frag_bat_rel_and_add(rxq, blocking);
	if (ret < 0)
		dev_dbg(dpmaif_ctrl->dev, "Update frag bat fail\n");

	mtk_pci_l_resource_unlock(dpmaif_ctrl->mtk_dev,
				  dpmaif_ctrl->lock_user);

	mtk_pm_runtime_put(dpmaif_ctrl->mtk_dev);

	dev_dbg(dpmaif_ctrl->dev, "normal bat: w/r/rel-%d,%d,%d\n",
		rxq->bat_req->bat_wr_idx, rxq->bat_req->bat_rd_idx,
		rxq->bat_req->bat_rel_rd_idx);
	dev_dbg(dpmaif_ctrl->dev, "frag bat: w/r/rel-%d,%d,%d\n",
		rxq->bat_frag->bat_wr_idx, rxq->bat_frag->bat_rd_idx,
		rxq->bat_frag->bat_rel_rd_idx);
}

static int dpmaif_bat_rel_work_init(struct md_dpmaif_ctrl *dpmaif_ctrl)
{
	dpmaif_ctrl->bat_rel_work_queue =
		alloc_workqueue("dpmaif_bat_rel_work_queue", WQ_MEM_RECLAIM, 1);

	if (!dpmaif_ctrl->bat_rel_work_queue)
		return -ENOMEM;

	INIT_WORK(&dpmaif_ctrl->bat_rel_work, dpmaif_bat_rel_work);

	return 0;
}

static void dpmaif_bat_rel_work_rel(struct md_dpmaif_ctrl *dpmaif_ctrl)
{
	if (unlikely(!dpmaif_ctrl))
		return;

	flush_work(&dpmaif_ctrl->bat_rel_work);

	if (dpmaif_ctrl->bat_rel_work_queue) {
		flush_workqueue(dpmaif_ctrl->bat_rel_work_queue);
		destroy_workqueue(dpmaif_ctrl->bat_rel_work_queue);
		dpmaif_ctrl->bat_rel_work_queue = NULL;
	}
}

/* we put initializations which takes too much time here: SW init only */
static int dpmaif_sw_init(struct md_dpmaif_ctrl *dpmaif_ctrl)
{
	struct dpmaif_rx_queue *rx_q;
	struct dpmaif_tx_queue *tx_q;
	int ret, i;

	/* RX normal bat table init */
	ret = dpmaif_bat_init(dpmaif_ctrl, &dpmaif_ctrl->bat_req, NORMAL_BUF);
	if (ret) {
		dev_err(dpmaif_ctrl->dev, "dpmaif normal bat table init fail, %d!\n", ret);
		return ret;
	}
	spin_lock_init(&dpmaif_ctrl->bat_release_lock);

	/* RX frag bat table init */
	ret = dpmaif_bat_init(dpmaif_ctrl, &dpmaif_ctrl->bat_frag, FRAG_BUF);
	if (ret) {
		dev_err(dpmaif_ctrl->dev, "dpmaif frag bat table init fail, %d!\n", ret);
		return ret;
	}
	spin_lock_init(&dpmaif_ctrl->frag_bat_release_lock);

	/* dpmaif RXQ resource init */
	for (i = 0; i < DPMAIF_RXQ_NUM; i++) {
		rx_q = &dpmaif_ctrl->rxq[i];
		rx_q->index = i;
		rx_q->dpmaif_ctrl = dpmaif_ctrl;
		dpmaif_rxq_init(rx_q);
	}

	/* dpmaif TXQ resource init */
	for (i = 0; i < DPMAIF_TXQ_NUM; i++) {
		tx_q = &dpmaif_ctrl->txq[i];
		tx_q->index = i;
		tx_q->dpmaif_ctrl = dpmaif_ctrl;
		dpmaif_txq_init(tx_q);
	}

	/* init TX thread : send skb data to dpmaif HW */
	ret = dpmaif_tx_thread_init(dpmaif_ctrl);
	if (ret)
		return ret;

	/* Init the RX skb pool */
	ret = dpmaif_skb_pool_init(dpmaif_ctrl);
	if (ret)
		return ret;

	/* Release the bat resource workqueue */
	ret = dpmaif_bat_rel_work_init(dpmaif_ctrl);

	return ret;
}

static void dpmaif_sw_rel(struct md_dpmaif_ctrl *dpmaif_ctrl)
{
	struct dpmaif_rx_queue *rx_q;
	struct dpmaif_tx_queue *tx_q;
	int i;

	if (unlikely(!dpmaif_ctrl))
		return;

	/* release the tx thread */
	dpmaif_tx_thread_uninit(dpmaif_ctrl);

	/* release the bat release workqueue */
	dpmaif_bat_rel_work_rel(dpmaif_ctrl);

	for (i = 0; i < DPMAIF_TXQ_NUM; i++) {
		tx_q = &dpmaif_ctrl->txq[i];
		dpmaif_txq_rel(tx_q);
	}

	for (i = 0; i < DPMAIF_RXQ_NUM; i++) {
		rx_q = &dpmaif_ctrl->rxq[i];
		dpmaif_rxq_rel(rx_q);
	}

	/* release the skb pool */
	dpmaif_skb_pool_rel(dpmaif_ctrl);
}

static int dpmaif_start(struct md_dpmaif_ctrl *dpmaif_ctrl)
{
	struct dpmaif_rx_queue *rxq;
	struct dpmaif_tx_queue *txq;
	int i, ret = 0;
	struct dpmaif_hw_init_para hw_init_para;
	unsigned int buf_cnt;

	dev_dbg(dpmaif_ctrl->dev,
		"dpmaif_ctrl:0x%llx, dpmaif_state:%d, nic_capability:0x%x\n",
		(u64)dpmaif_ctrl, dpmaif_ctrl->dpmaif_state,
		ccmni_get_nic_cap(dpmaif_ctrl->ctlb));

	if (!dpmaif_ctrl->dpmaif_sw_init_done) {
		dev_err(dpmaif_ctrl->dev, "dpmaif sw init fail\n");
		return -1;
	}

	if (dpmaif_ctrl->dpmaif_state == HIFDPMAIF_STATE_PWRON)
		return -1;

	memset(&hw_init_para, 0, sizeof(struct dpmaif_hw_init_para));

	/* rx */
	for (i = 0; i < DPMAIF_RXQ_NUM; i++) {
		rxq = &dpmaif_ctrl->rxq[i];
		rxq->que_started = true;
		rxq->index = i;
		rxq->budget = rxq->bat_req->bat_size_cnt - 1;
		rxq->check_bid_fail_cnt = 0;

		/* DPMAIF HW RX queue init parameter */
		hw_init_para.pkt_bat_base_addr[i] = rxq->bat_req->bat_bus_addr;
		hw_init_para.pkt_bat_size_cnt[i] = rxq->bat_req->bat_size_cnt;
		hw_init_para.pit_base_addr[i] = rxq->pit_bus_addr;
		hw_init_para.pit_size_cnt[i] = rxq->pit_size_cnt;
		hw_init_para.frg_bat_base_addr[i] = rxq->bat_frag->bat_bus_addr;
		hw_init_para.frg_bat_size_cnt[i] = rxq->bat_frag->bat_size_cnt;
	}

	/* rx normal bat mask init */
	memset(dpmaif_ctrl->bat_req.bat_mask, 0,
	       dpmaif_ctrl->bat_req.bat_size_cnt * sizeof(unsigned char));
	/* normal bat - skb buffer and submit bat */
	buf_cnt = dpmaif_ctrl->bat_req.bat_size_cnt - 1;
	ret = dpmaif_alloc_rx_buf(dpmaif_ctrl,
				  &dpmaif_ctrl->bat_req, 0, buf_cnt, 1, true);
	if (ret) {
		dev_err(dpmaif_ctrl->dev, "dpmaif_alloc_rx_buf fail, ret:%d\n", ret);
		return -ENOMEM;
	}

	/* frag bat - page buffer init */
	buf_cnt = dpmaif_ctrl->bat_frag.bat_size_cnt - 1;
	ret = dpmaif_alloc_rx_frag(dpmaif_ctrl, &dpmaif_ctrl->bat_frag,
				   0, buf_cnt, 1, true);
	if (ret) {
		dev_err(dpmaif_ctrl->dev, "dpmaif_alloc_rx_frag fail, ret:%d\n", ret);
		return -ENOMEM;
	}

	/* tx */
	for (i = 0; i < DPMAIF_TXQ_NUM; i++) {
		txq = &dpmaif_ctrl->txq[i];
		txq->que_started = true;

		/* DPMAIF HW TX queue init parameter */
		hw_init_para.drb_base_addr[i] = txq->drb_bus_addr;
		hw_init_para.drb_size_cnt[i] = txq->drb_size_cnt;
	}

	dpmaif_hw_init(&dpmaif_ctrl->hif_hw_info, (void *)&hw_init_para);

	/* notifies DPMAIF HW for available BAT count */
	dpmaif_dl_add_bat_cnt(&dpmaif_ctrl->hif_hw_info, 0, rxq->bat_req->bat_size_cnt - 1);
	dpmaif_dl_add_frg_cnt(&dpmaif_ctrl->hif_hw_info, 0, rxq->bat_frag->bat_size_cnt - 1);

	dpmaif_clr_ul_all_interrupt(&dpmaif_ctrl->hif_hw_info);
	dpmaif_clr_dl_all_interrupt(&dpmaif_ctrl->hif_hw_info);

	dpmaif_ctrl->dpmaif_state = HIFDPMAIF_STATE_PWRON;
	dpmaif_enable_irq(dpmaif_ctrl);

	/* wake up the dpmaif tx thread */
	wake_up(&dpmaif_ctrl->tx_wq);

	return 0;
}

static void dpmaif_suspend_tx_sw_stop(struct md_dpmaif_ctrl *dpmaif_ctrl)
{
	struct dpmaif_tx_queue *txq;
	unsigned int que_cnt;
	int count;

	if (!dpmaif_ctrl) {
		pr_err("dpmaif_ctrl is a NULL pointer!\n");
		return;
	}

	dev_dbg(dpmaif_ctrl->dev, "tx suspend stop SW\n");

	/* Disable UL SW active */
	for (que_cnt = 0; que_cnt < DPMAIF_TXQ_NUM; que_cnt++) {
		txq = &dpmaif_ctrl->txq[que_cnt];
		dev_dbg(dpmaif_ctrl->dev, "txq%d: drb-r/w/rel-%d,%d,%d; tx_processing:%d\n",
			que_cnt, txq->drb_rd_idx,
			txq->drb_wr_idx, txq->drb_rel_rd_idx,
			atomic_read(&txq->tx_processing));

		txq->que_started = false;
		/* Ensure we have toggled txq->que_started to false before we check whether
		 * the txq is stopped during TX suspend flow
		 */
		smp_mb();

		/* just confirm sw will not update drb_wcnt reg. */
		count = 0;
		do {
			if (++count >= DPMA_CHECK_REG_TIMEOUT) {
				dev_err(dpmaif_ctrl->dev, "Pool stop Tx failed\n");
				break;
			}
		} while (atomic_read(&txq->tx_processing));
	}
	dev_dbg(dpmaif_ctrl->dev, "Stop tx proc cnt: %d\n", count);
}

static void dpmaif_suspend_rx_sw_stop(struct md_dpmaif_ctrl *dpmaif_ctrl)
{
	struct dpmaif_rx_queue *rxq;
	unsigned int que_cnt;
	int count;

	if (!dpmaif_ctrl) {
		pr_err("dpmaif_ctrl is a NULL pointer!\n");
		return;
	}

	dev_dbg(dpmaif_ctrl->dev, "rx suspend stop SW\n");

	/* Disable DL/RX SW active */
	for (que_cnt = 0; que_cnt < DPMAIF_RXQ_NUM; que_cnt++) {
		rxq = &dpmaif_ctrl->rxq[que_cnt];

		flush_work(&rxq->dpmaif_rxq_work);

		/* for BAT add_cnt register */
		count = 0;
		do {
			/* retry handler */
			if (++count >= DPMA_CHECK_REG_TIMEOUT) {
				dev_err(dpmaif_ctrl->dev, "Stop Rx sw failed, %d\n", count);
				dev_dbg(dpmaif_ctrl->dev,
					"dpmaif_stop_rxq%d, pit-r/w/rel-%u,%u,%u\n",
					rxq->index, rxq->pit_rd_idx,
					rxq->pit_wr_idx, rxq->pit_rel_rd_idx);
				break;
			}
		} while (atomic_read(&rxq->rx_processing));

		dev_dbg(dpmaif_ctrl->dev, "Stop rx proc cnt %d\n", count);

		/* Ensure RX processing has already been stopped before we toggle
		 * the rxq->que_started to false during RX suspend flow
		 */
		smp_mb();
		rxq->que_started = false;
	}
}

static void dpmaif_pos_stop_hw(struct md_dpmaif_ctrl *dpmaif_ctrl)
{
	dpmaif_suspend_tx_sw_stop(dpmaif_ctrl);
	dpmaif_suspend_rx_sw_stop(dpmaif_ctrl);
}

static void dpmaif_stop_hw(struct md_dpmaif_ctrl *dpmaif_ctrl)
{
	dev_dbg(dpmaif_ctrl->dev, "dpmaif: stop tx/rx queue HW\n");
	dpmaif_hw_stop_tx_queue(&dpmaif_ctrl->hif_hw_info);
	dpmaif_hw_stop_rx_queue(&dpmaif_ctrl->hif_hw_info);
}

static int dpmaif_stop_txq(struct dpmaif_tx_queue *txq)
{
	int index;
	struct dpmaif_drb_skb *drb_skb;

	if (!txq->drb_base)
		return -EFAULT;

	txq->que_started = false;

	/* flush work */
	cancel_delayed_work(&txq->dpmaif_tx_work);
	flush_delayed_work(&txq->dpmaif_tx_work);

	/* reset sw */
	dev_dbg(txq->dpmaif_ctrl->dev, "stop_txq%d: drb-r/w/rel-%d,%d,%d\n",
		txq->index, txq->drb_rd_idx, txq->drb_wr_idx,
		txq->drb_rel_rd_idx);

	if (txq->drb_skb_base) {
		for (index = 0; index < txq->drb_size_cnt; index++) {
			drb_skb = ((struct dpmaif_drb_skb *)
				txq->drb_skb_base + index);
			if (drb_skb->skb) {
				dma_unmap_single(txq->dpmaif_ctrl->dev,
						 drb_skb->bus_addr, drb_skb->data_len,
						 DMA_TO_DEVICE);
				if (drb_skb->is_last_one) {
					kfree_skb(drb_skb->skb);
					drb_skb->skb = NULL;
				}
			}
		}
		memset(txq->drb_skb_base, 0,
		       (txq->drb_size_cnt * sizeof(struct dpmaif_drb_skb)));
	}

	memset(txq->drb_base, 0,
	       (txq->drb_size_cnt * sizeof(struct dpmaif_drb_pd)));

	txq->drb_rd_idx = 0;
	txq->drb_wr_idx = 0;
	txq->drb_rel_rd_idx = 0;

	return 0;
}

static int dpmaif_stop_rxq(struct dpmaif_rx_queue *rxq)
{
	int cnt, j = 0;

	if (!rxq->pit_base || !rxq->bat_req->bat_base)
		return -EFAULT;

	flush_work(&rxq->dpmaif_rxq_work);

	/* reset sw */
	rxq->que_started = false;
	do {
		/* Disable HW arb and check idle */
		cnt = ring_buf_readable(rxq->pit_size_cnt,
					rxq->pit_rd_idx, rxq->pit_wr_idx);
		/* retry handler */
		if (++j >= DPMA_CHECK_REG_TIMEOUT) {
			dev_err(rxq->dpmaif_ctrl->dev, "stop Rx sw failed, %d\n", cnt);
			dev_dbg(rxq->dpmaif_ctrl->dev, "rxq%d, pit-r/w/rel-%u,%u,%u\n",
				rxq->index, rxq->pit_rd_idx, rxq->pit_wr_idx,
				rxq->pit_rel_rd_idx);
			break;
		}
	} while (cnt);

	memset(rxq->pit_base, 0,
	       (rxq->pit_size_cnt * sizeof(struct dpmaifq_normal_pit)));
	memset(rxq->bat_req->bat_base, 0,
	       (rxq->bat_req->bat_size_cnt * sizeof(struct dpmaif_bat_t)));
	memset(rxq->bat_req->bat_mask, 0,
	       (rxq->bat_req->bat_size_cnt * sizeof(unsigned char)));

	memset(&rxq->rx_data_info, 0x00, sizeof(struct dpmaif_cur_rx_skb_info));
	rxq->rx_data_info.msg_pit_received = false;

	rxq->pit_rd_idx = 0;
	rxq->pit_wr_idx = 0;
	rxq->pit_rel_rd_idx = 0;

	rxq->expect_pit_seq = 0;
	rxq->pit_remain_rel_cnt = 0;
	rxq->pit_seq_fail_cnt = 0;

	rxq->bat_req->bat_rd_idx = 0;
	rxq->bat_req->bat_rel_rd_idx = 0;
	rxq->bat_req->bat_wr_idx = 0;

	rxq->bat_frag->bat_rd_idx = 0;
	rxq->bat_frag->bat_rel_rd_idx = 0;
	rxq->bat_frag->bat_wr_idx = 0;

	return 0;
}

static int dpmaif_stop_rx_sw(struct md_dpmaif_ctrl *dpmaif_ctrl)
{
	struct dpmaif_rx_queue *rxq;
	int i;

	/* rx clear */
	for (i = 0; i < DPMAIF_RXQ_NUM; i++) {
		rxq = &dpmaif_ctrl->rxq[i];
		dpmaif_stop_rxq(rxq);
	}

	return 0;
}

static int dpmaif_stop_tx_sw(struct md_dpmaif_ctrl *dpmaif_ctrl)
{
	struct dpmaif_tx_queue *txq;
	int i;

	/* flush and release UL descriptor */
	for (i = 0; i < DPMAIF_TXQ_NUM; i++) {
		txq = &dpmaif_ctrl->txq[i];
		dpmaif_stop_txq(txq);
	}

	return 0;
}

static int dpmaif_stop(struct md_dpmaif_ctrl *dpmaif_ctrl)
{
	if (!dpmaif_ctrl->dpmaif_sw_init_done) {
		dev_err(dpmaif_ctrl->dev, "dpmaif sw init fail\n");
		return -1;
	}

	if (dpmaif_ctrl->dpmaif_state == HIFDPMAIF_STATE_PWROFF)
		return -1;

	dpmaif_disable_irq(dpmaif_ctrl);

	dpmaif_ctrl->dpmaif_state = HIFDPMAIF_STATE_PWROFF;
	/* 1. post stop HW */
	dpmaif_pos_stop_hw(dpmaif_ctrl);

	/* 2. stop sw */
	/* skb pool workqueue stop */
	flush_work(&dpmaif_ctrl->skb_pool.reload_work);

	/* tx clear */
	dpmaif_stop_tx_sw(dpmaif_ctrl);

	/* rx clear */
	dpmaif_stop_rx_sw(dpmaif_ctrl);
	dev_dbg(dpmaif_ctrl->dev, "dpmaif stop done\n");

	return 0;
}

#ifdef CONFIG_PM
static int dpmaif_suspend(struct mtk_pci_dev *mtk_dev, void *param)
{
	struct md_dpmaif_ctrl *dpmaif_ctrl = (struct md_dpmaif_ctrl *)param;

	dpmaif_suspend_tx_sw_stop(dpmaif_ctrl);
	dpmaif_hw_stop_tx_queue(&dpmaif_ctrl->hif_hw_info);

	dpmaif_hw_stop_rx_queue(&dpmaif_ctrl->hif_hw_info);

	/* mask PCIE DPMAIF interrupt */
	dpmaif_disable_irq(dpmaif_ctrl);

	dpmaif_suspend_rx_sw_stop(dpmaif_ctrl);

	return 0;
}

static int dpmaif_suspend_late(struct mtk_pci_dev *mtk_dev, void *param)
{
	return 0;
}

static int dpmaif_resume_early(struct mtk_pci_dev *mtk_dev, void *param)
{
	return 0;
}

static void dpmaif_unmask_dlq_interrupt(struct md_dpmaif_ctrl *dpmaif_ctrl)
{
	int qno;

	if (dpmaif_ctrl)
		for (qno = 0; qno < DPMAIF_RXQ_NUM; qno++)
			dpmaif_hw_dl_dlq_unmask_rx_done_intr
			    (&dpmaif_ctrl->hif_hw_info, qno);
}

static void dpmaif_pre_start_hw(struct md_dpmaif_ctrl *dpmaif_ctrl)
{
	struct dpmaif_rx_queue *rxq;
	struct dpmaif_tx_queue *txq;
	unsigned int que_cnt;

	if (!dpmaif_ctrl) {
		pr_err("dpmaif_ctrl is a NULL pointer!\n");
		return;
	}

	dev_dbg(dpmaif_ctrl->dev, "pre start hw\n");

	/* Enable UL SW active */
	for (que_cnt = 0; que_cnt < DPMAIF_TXQ_NUM; que_cnt++) {
		txq = &dpmaif_ctrl->txq[que_cnt];
		dev_dbg(dpmaif_ctrl->dev, "ulq%d: drb-r/w/rel-%d,%d,%d; tx_processing:%d\n",
			que_cnt, txq->drb_rd_idx,
			txq->drb_wr_idx, txq->drb_rel_rd_idx,
			atomic_read(&txq->tx_processing));
		txq->que_started = true;
	}

	/* Enable DL/RX SW active */
	for (que_cnt = 0; que_cnt < DPMAIF_RXQ_NUM; que_cnt++) {
		rxq = &dpmaif_ctrl->rxq[que_cnt];
		dev_dbg(dpmaif_ctrl->dev, "dlq%d: pit-r/w/rel-%d,%d,%d\n",
			que_cnt, rxq->pit_rd_idx, rxq->pit_wr_idx,
			rxq->pit_rel_rd_idx);

		rxq->que_started = true;
	}
}

static int dpmaif_resume(struct mtk_pci_dev *mtk_dev, void *param)
{
	struct md_dpmaif_ctrl *dpmaif_ctrl = (struct md_dpmaif_ctrl *)param;

	/* start dpmaif tx/rx queue SW */
	dpmaif_pre_start_hw(dpmaif_ctrl);

	/* unmask PCIE DPMAIF interrupt */
	dpmaif_enable_irq(dpmaif_ctrl);

	/* unmask dlq interrupt. */
	dpmaif_unmask_dlq_interrupt(dpmaif_ctrl);

	dpmaif_start_hw(&dpmaif_ctrl->hif_hw_info);

	/* wake up the dpmaif tx thread */
	wake_up(&dpmaif_ctrl->tx_wq);

	return 0;
}

static int dpmaif_pm_entity_init(struct md_dpmaif_ctrl *dpmaif_ctrl)
{
	int ret;
	struct md_pm_entity *dpmaif_pm_entity;

	dpmaif_ctrl->lock_user = L_RES_USER_DATA;

	dpmaif_pm_entity = &dpmaif_ctrl->dpmaif_pm_entity;
	INIT_LIST_HEAD(&dpmaif_pm_entity->entity);
	dpmaif_pm_entity->suspend = &dpmaif_suspend;
	dpmaif_pm_entity->suspend_late = &dpmaif_suspend_late;
	dpmaif_pm_entity->resume_early = &dpmaif_resume_early;
	dpmaif_pm_entity->resume = &dpmaif_resume;

	dpmaif_pm_entity->key = PM_ENTITY_KEY_DATA;
	dpmaif_pm_entity->entity_param = (void *)dpmaif_ctrl;

	ret = mtk_pci_pm_entity_register(dpmaif_ctrl->mtk_dev,
					 dpmaif_pm_entity);
	if (ret < 0)
		dev_err(dpmaif_ctrl->dev, "dpmaif register pm_entity fail\n");

	return ret;
}

static int dpmaif_pm_entity_uninit(struct md_dpmaif_ctrl *dpmaif_ctrl)
{
	int ret;
	struct md_pm_entity *dpmaif_pm_entity;

	if (!dpmaif_ctrl->mtk_dev) {
		pr_err("dpmaif_ctrl mtk_dev is a NULL pointer!\n");
		return -EINVAL;
	}

	dpmaif_pm_entity = &dpmaif_ctrl->dpmaif_pm_entity;
	ret = mtk_pci_pm_entity_unregister(dpmaif_ctrl->mtk_dev,
					   dpmaif_pm_entity);
	if (ret < 0)
		dev_err(dpmaif_ctrl->dev, "dpmaif register pm_entity fail\n");

	return ret;
}
#endif

int dpmaif_md_state_callback(struct md_dpmaif_ctrl *dpmaif_ctrl,
			     unsigned char state)
{
	int ret = 0;

	if (!dpmaif_ctrl) {
		pr_err("dpmaif_ctrl is a NULL pointer!\n");
		return -EINVAL;
	}

	switch (state) {
	case BOOT_WAITING_FOR_HS1:
		ret = dpmaif_start(dpmaif_ctrl);
		break;

	case EXCEPTION:
		ret = dpmaif_stop(dpmaif_ctrl);
		break;
	case STOPPED:
		ret = dpmaif_stop(dpmaif_ctrl);
		break;

	case WAITING_TO_STOP:
		dpmaif_stop_hw(dpmaif_ctrl);
		break;

	default:
		break;
	}

	return ret;
}

/* State Module part End */
int dpmaif_hif_init(struct ccmni_ctl_block *ctlb)
{
	int ret;
	struct md_dpmaif_ctrl *dpmaif_ctrl;
	struct mtk_pci_dev *mtk_dev;

	mtk_dev = ctlb->mtk_dev;

	/* allocates memory for md_dpmaif_ctrl */
	dpmaif_ctrl = kzalloc(sizeof(*dpmaif_ctrl), GFP_KERNEL);
	if (!dpmaif_ctrl)
		return -ENOMEM;

	ctlb->hif_ctrl = dpmaif_ctrl;
	dpmaif_ctrl->ctlb = ctlb;
	dpmaif_ctrl->mtk_dev = mtk_dev;
	dpmaif_ctrl->dev = &mtk_dev->pdev->dev;
	dpmaif_ctrl->dpmaif_sw_init_done = false;
	dpmaif_ctrl->napi_enable = !!(ccmni_get_nic_cap(dpmaif_ctrl->ctlb) & NIC_CAP_NAPI);

	/* gets PCIe device base address offset */
	dpmaif_ctrl->hif_hw_info.pcie_base = mtk_dev->base_addr.pcie_ext_reg_base -
		mtk_dev->base_addr.pcie_dev_reg_trsl_addr;

	dev_dbg(&mtk_dev->pdev->dev, "PCIe dev base 0x%p(0x%p - 0x%x)\n",
		dpmaif_ctrl->hif_hw_info.pcie_base,
		mtk_dev->base_addr.pcie_ext_reg_base,
		mtk_dev->base_addr.pcie_dev_reg_trsl_addr);

#ifdef CONFIG_PM
	dpmaif_pm_entity_init(dpmaif_ctrl);
#endif

	/* registers dpmaif irq by PCIe driver API */
	ret = dpmaif_platform_irq_init(dpmaif_ctrl);
	if (ret < 0) {
		dev_err(&mtk_dev->pdev->dev,
			"Register DPMAIF callback isr with PCIE driver fail! %d!\n", ret);
		goto err;
	}

	atomic_set(&dpmaif_ctrl->dpmaif_irq_enabled, 1);
	dpmaif_disable_irq(dpmaif_ctrl);

	/* Alloc TX/RX resource */
	ret = dpmaif_sw_init(dpmaif_ctrl);
	if (ret < 0) {
		dev_err(&mtk_dev->pdev->dev, "init the dpmaif hif SW resource fail! %d!\n", ret);
		goto err;
	}

	dpmaif_ctrl->dpmaif_sw_init_done = true;

	return 0;
err:
	kfree(dpmaif_ctrl);
	ctlb->hif_ctrl = NULL;

	return ret;
}

void dpmaif_hif_exit(struct ccmni_ctl_block *ctlb)
{
	struct md_dpmaif_ctrl *dpmaif_ctrl;

	if (!ctlb->hif_ctrl) {
		pr_err("input para is null err\n");
		return;
	}

	dpmaif_ctrl = ctlb->hif_ctrl;

	if (dpmaif_ctrl->dpmaif_sw_init_done) {
		dpmaif_stop(dpmaif_ctrl);
#ifdef CONFIG_PM
		dpmaif_pm_entity_uninit(dpmaif_ctrl);
#endif

		dpmaif_sw_rel(dpmaif_ctrl);
		dpmaif_ctrl->dpmaif_sw_init_done = false;
	}

	kfree(dpmaif_ctrl);
	ctlb->hif_ctrl = NULL;
}

module_param(dpmaif_pcie_lock_res_try_wait_cnt, uint, 0644);
MODULE_PARM_DESC(dpmaif_pcie_lock_res_try_wait_cnt, "The PCIe lock try wait max count to dpmaif DLQ polling, default 20\n");
module_param(dpmaif_dl_workqueue_time_limit, uint, 0644);
MODULE_PARM_DESC(dpmaif_dl_workqueue_time_limit, "The timeout in milliseconds to dpmaif DLQ workqueue execute, default 2ms\n");
module_param(dpmaif_ul_workqueue_delay_time, uint, 0644);
MODULE_PARM_DESC(dpmaif_ul_workqueue_delay_time, "The timeout in milliseconds to dpmaif ULQ workqueue execute, default 0ms\n");
module_param(dpmaif_bat_burst_release_cnt, uint, 0644);
MODULE_PARM_DESC(dpmaif_bat_burst_release_cnt, "The value is the count that dpmaif burst release bat, default 30\n");
module_param(dpmaif_pit_burst_release_cnt, uint, 0644);
MODULE_PARM_DESC(dpmaif_pit_burst_release_cnt, "The value is the count that dpmaif burst release pit, default 60\n");
