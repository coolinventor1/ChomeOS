/* SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (c) 2021, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __T7XX_SKB_UTIL_H__
#define __T7XX_SKB_UTIL_H__

#include <linux/skbuff.h>

#define MTK_SKB_64K 64528 /* 63kB + CCCI header */
#define MTK_SKB_4K  3584 /* 3.5kB */
#define MTK_SKB_1_5K (CCCI_NET_MTU + 16)	/* net MTU + CCCI_H, for network packet */
#define MTK_SKB_16 16			/* for struct ccci_header */
#define NET_RX_BUF MTK_SKB_4K

#define CCCI_BUF_MAGIC 0xFECDBA89

/**
 * enum data_policy - .
 * @FREE: free the skb
 * @RECYCLE: put the skb back into our pool
 *
 * This tells the request free routine how to handle the skb.
 * The driver request structure will always be recycled, but its skb
 * can have a different policy. The driver request can work as a wrapper
 * because the network subsys will handle the skb itself.
 * Tx: policy is determined by sender
 * Rx: policy is determined by receiver
 */
enum data_policy {
	MTK_SKB_POLICY_FREE = 0,
	MTK_SKB_POLICY_RECYCLE,
};

/* CCCI buffer control structure. Must be less than NET_SKB_PAD */
struct ccci_buffer_ctrl {
	unsigned int head_magic;
	enum data_policy policy;
	unsigned char ioc_override;
	unsigned char blocking;
};

struct ccci_skb_queue {
	struct sk_buff_head skb_list;
	unsigned int max_len;
	struct work_struct reload_work;
	unsigned char pre_filled;
	unsigned int max_history;
	unsigned int max_occupied;
	unsigned int enq_count;
	unsigned int deq_count;
};

#ifdef NET_SKBUFF_DATA_USES_OFFSET
static inline unsigned int skb_size(struct sk_buff *skb)
{
	return skb->end;
}

static inline unsigned int skb_data_size(struct sk_buff *skb)
{
	return skb->head + skb->end - skb->data;
}
#else
static inline unsigned int skb_size(struct sk_buff *skb)
{
	return skb->end - skb->head;
}

static inline unsigned int skb_data_size(struct sk_buff *skb)
{
	return skb->end - skb->data;
}
#endif

int ccci_skb_pool_alloc(void);
void ccci_skb_pool_free(void);

struct sk_buff *ccci_alloc_skb_from_pool(size_t size, bool blocking);
struct sk_buff *ccci_alloc_skb(size_t size, bool blocking);
void ccci_free_skb(struct sk_buff *skb);

struct sk_buff *ccci_skb_dequeue(struct ccci_skb_queue *queue);
void ccci_skb_enqueue(struct ccci_skb_queue *queue, struct sk_buff *skb);
int ccci_skb_queue_alloc(struct ccci_skb_queue *queue,
			 size_t skb_size, size_t max_len, bool fill);

#endif /* __T7XX_SKB_UTIL_H__ */
