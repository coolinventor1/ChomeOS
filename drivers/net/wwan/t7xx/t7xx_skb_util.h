/* SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (c) 2021, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __T7XX_BUFFER_MANAGER_H__
#define __T7XX_BUFFER_MANAGER_H__

#include <linux/skbuff.h>

#define SKB_64K 64528 /* 63kB + sizeof(ccci_header) */
#define SKB_4K  3584 /* 3.5kB */
#define SKB_1_5K (CCCI_NET_MTU + 16)	/* net MTU+CCCI_H, for network packet */
#define SKB_16 16			/* for struct ccci_header */
#define NET_RX_BUF SKB_4K

#define CCCI_BUF_MAGIC 0xFECDBA89

/**
 * enum data_polocy - .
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
	FREE = 0,
	RECYCLE,
};

/* ccci buffer control structure. Must be less than NET_SKB_PAD */
struct ccci_buffer_ctrl {
	unsigned int head_magic;
	enum data_policy policy;
	/* bit7: override or not; bit0: IOC setting */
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

void ccci_skb_pool_init(void);
void ccci_skb_pool_uninit(void);

struct sk_buff *ccci_alloc_skb_from_pool(size_t size, bool blocking);
struct sk_buff *ccci_alloc_skb(size_t size, bool blocking);
void ccci_free_skb(struct sk_buff *skb);

struct sk_buff *ccci_skb_dequeue(struct ccci_skb_queue *queue);
void ccci_skb_enqueue(struct ccci_skb_queue *queue, struct sk_buff *skb);
void ccci_skb_queue_init(struct ccci_skb_queue *queue,
			 size_t skb_size, size_t max_len, bool fill);

#endif /* __T7XX_BUFFER_MANAGER_H__ */
