/* SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (c) 2021, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __MODEM_DPMA_H__
#define __MODEM_DPMA_H__

#include <linux/netdevice.h>
#include <linux/bitfield.h>
#include <linux/wait.h>

#include "t7xx_hif_dpmaif.h"
#include "t7xx_pci.h"
#include "t7xx_skb_util.h"

/* DPMAIF HW feature */
#define DPMA_CHECK_REG_MAX_RETRIES	1000000
#define DPMA_CHECK_REG_TIMEOUT_US	10000

#define DPMAIF_UL_DRB_ENTRY_SIZE	6144
#define DPMAIF_DL_BAT_ENTRY_SIZE	8192
#define DPMAIF_DL_FRG_ENTRY_SIZE	4814
#define DPMAIF_DL_PIT_ENTRY_SIZE	(DPMAIF_DL_BAT_ENTRY_SIZE * 2)

#define DPMAIF_UL_DRB_BYTE_SIZE		16
#define DPMAIF_UL_DRB_ENTRY_WORD	(DPMAIF_UL_DRB_BYTE_SIZE >> 2)

#define DPMAIF_DL_PIT_SEQ_VALUE		251
#define DPMF_PIT_SEQ_MAX		DPMAIF_DL_PIT_SEQ_VALUE

/* Default DPMAIF DL common setting */
#define DPMAIF_HW_BAT_REMAIN		64

#define DPMAIF_HW_BAT_PKTBUF		(128 * 28)

#define DPMAIF_HW_FRG_PKTBUF		128
#define DPMAIF_HW_BAT_RSVLEN		64
#define DPMAIF_HW_PKT_BIDCNT		1
#define DPMAIF_HW_PKT_ALIGN		64

#define DPMAIF_HW_MTU_SIZE		(3 * 1024 + 8)

#define DPMAIF_HW_CHK_BAT_NUM		62
#define DPMAIF_HW_CHK_FRG_NUM		3
#define DPMAIF_HW_CHK_PIT_NUM		(2 * DPMAIF_HW_CHK_BAT_NUM)

#define DPMAIF_DLQ0_NUM			0
#define DPMAIF_DLQ1_NUM			1
#define DPMAIF_DLQPIT_SEPARATE_NUM	2

#define MAIFQ_MAX_DLQ_NUM		DPMAIF_DLQPIT_SEPARATE_NUM
#define MAIFQ_MAX_ULQ_NUM		5

#define DPMAIF_RXQ_NUM			MAIFQ_MAX_DLQ_NUM
#define DPMAIF_TXQ_NUM			MAIFQ_MAX_ULQ_NUM

#define DPMA_SKB_SIZE_OVER_HEAD		SKB_DATA_ALIGN(sizeof(struct skb_shared_info))
#define DPMA_SKB_SIZE_EXTRA		SKB_DATA_ALIGN(NET_SKB_PAD + DPMA_SKB_SIZE_OVER_HEAD)
#define DPMA_SKB_SIZE_TRUE(s)		((s) + DPMA_SKB_SIZE_EXTRA)
#define DPMA_SKB_SIZE_MAX		DPMAIF_HW_BAT_PKTBUF /* Should be less than PAGE_SIZE */
#define DPMA_SKB_QUEUE_CNT		1
#define DPMA_SKB_QUEUE_SIZE	(DPMAIF_DL_BAT_ENTRY_SIZE * DPMA_SKB_SIZE_TRUE(DPMA_SKB_SIZE_MAX))
#define DPMA_SKB_TRUE_SIZE_MIN		32
#define DPMA_RELOAD_TH_1		4
#define DPMA_RELOAD_TH_2		5

/* DPMAIF common structures */
struct dpmaif_isr_en_mask {
	unsigned int	ap_ul_l2intr_en_msk;
	unsigned int	ap_dl_l2intr_en_msk;
	unsigned int	ap_udl_ip_busy_en_msk;
	unsigned int	ap_dl_l2intr_err_en_msk;
};

struct dpmaif_ul {
	bool		que_started;
	unsigned char	reserve[3];
	unsigned long	drb_base;
	unsigned int	drb_size_cnt;
};

struct dpmaif_dl {
	bool		que_started;
	unsigned char	reserve[3];
	unsigned long	pit_base;
	unsigned int	pit_size_cnt;
	unsigned long	bat_base;
	unsigned int	bat_size_cnt;
	unsigned long	frg_base;
	unsigned int	frg_size_cnt;
	unsigned int	pit_seq;
};

struct dpmaif_dl_hwq {
	unsigned int	bat_remain_size;
	unsigned int	bat_pkt_bufsz;
	unsigned int	frg_pkt_bufsz;
	unsigned int	bat_rsv_length;
	unsigned int	pkt_bid_max_cnt;
	unsigned int	pkt_alignment;
	unsigned int	mtu_size;
	unsigned int	chk_pit_num;
	unsigned int	chk_bat_num;
	unsigned int	chk_frg_num;
};

/* Structure of DL PIT */
struct dpmaifq_normal_pit {
	unsigned int	pit_header;
	unsigned int	p_data_addr;
	unsigned int	data_addr_ext;
	unsigned int	pit_footer;
};

/* pit_header fields */
#define NORMAL_PIT_DATA_LEN	GENMASK(31, 16)
#define NORMAL_PIT_BUFFER_ID	GENMASK(15, 3)
#define NORMAL_PIT_BUFFER_TYPE	BIT(2)
#define NORMAL_PIT_CONT		BIT(1)
#define NORMAL_PIT_PACKET_TYPE	BIT(0)
/* pit_footer fields */
#define NORMAL_PIT_DLQ_DONE	GENMASK(31, 30)
#define NORMAL_PIT_ULQ_DONE	GENMASK(29, 24)
#define NORMAL_PIT_HEADER_OFFSET GENMASK(23, 19)
#define NORMAL_PIT_BI_F		GENMASK(18, 17)
#define NORMAL_PIT_IG		BIT(16)
#define NORMAL_PIT_RES		GENMASK(15, 11)
#define NORMAL_PIT_H_BID	GENMASK(10, 8)
#define NORMAL_PIT_PIT_SEQ	GENMASK(7, 0)

struct dpmaifq_msg_pit {
	unsigned int	dword1;
	unsigned int	dword2;
	unsigned int	dword3;
	unsigned int	dword4;
};

/* double word 1 */
#define MSG_PIT_DP		BIT(31)
#define MSG_PIT_RES		GENMASK(30, 27)
#define MSG_PIT_NETWORK_TYPE	GENMASK(26, 24)
#define MSG_PIT_CHANNEL_ID	GENMASK(23, 16)
#define MSG_PIT_RES2		GENMASK(15, 12)
#define MSG_PIT_HPC_IDX		GENMASK(11, 8)
#define MSG_PIT_SRC_QID		GENMASK(7, 5)
#define MSG_PIT_ERROR_BIT	BIT(4)
#define MSG_PIT_CHECKSUM	GENMASK(3, 2)
#define MSG_PIT_CONT		BIT(1)
#define MSG_PIT_PACKET_TYPE	BIT(0)

/* double word 2 */
#define MSG_PIT_HP_IDX		GENMASK(31, 27)
#define MSG_PIT_CMD		GENMASK(26, 24)
#define MSG_PIT_RES3		GENMASK(23, 21)
#define MSG_PIT_FLOW		GENMASK(20, 16)
#define MSG_PIT_COUNT		GENMASK(15, 0)

/* double word 3 */
#define MSG_PIT_HASH		GENMASK(31, 24)
#define MSG_PIT_RES4		GENMASK(23, 18)
#define MSG_PIT_PRO		GENMASK(17, 16)
#define MSG_PIT_VBID		GENMASK(15, 3)
#define MSG_PIT_RES5		GENMASK(2, 0)

/* dwourd 4 */
#define MSG_PIT_DLQ_DONE	GENMASK(31, 30)
#define MSG_PIT_ULQ_DONE	GENMASK(29, 24)
#define MSG_PIT_IP		BIT(23)
#define MSG_PIT_RES6		BIT(22)
#define MSG_PIT_MR		GENMASK(21, 20)
#define MSG_PIT_RES7		GENMASK(19, 17)
#define MSG_PIT_IG		BIT(16)
#define MSG_PIT_RES8		GENMASK(15, 11)
#define MSG_PIT_H_BID		GENMASK(10, 8)
#define MSG_PIT_PIT_SEQ		GENMASK(7, 0)

/* Structure of DL BAT */
struct dpmaif_cur_rx_skb_info {
	bool		msg_pit_received;
	struct sk_buff	*cur_skb;
	unsigned int	cur_chn_idx;
	unsigned int	check_sum;
	unsigned int	pit_dp;
	int		err_payload;
};

struct dpmaif_bat {
	unsigned int	p_buffer_addr;
	unsigned int	buffer_addr_ext;
};

struct dpmaif_bat_skb {
	struct sk_buff	*skb;
	dma_addr_t	data_bus_addr;
	unsigned int	data_len;
};

struct dpmaif_bat_page {
	struct page	*page;
	dma_addr_t	data_bus_addr;
	unsigned int	offset;
	unsigned int	data_len;
};

enum bat_type {
	NORMAL_BUF = 0,
	FRAG_BUF = 1,
};

struct dpmaif_bat_request {
	void		*bat_base;
	dma_addr_t	bat_bus_addr;
	unsigned int	bat_size_cnt;
	unsigned short	bat_wr_idx;
	unsigned short	bat_release_rd_idx;
	void		*bat_skb_ptr; /* collect skb linked to bat */
	unsigned int	skb_pkt_cnt;
	unsigned int	pkt_buf_sz;
	unsigned char	*bat_mask;
	atomic_t	refcnt;
	enum bat_type	type;
};

struct dpmaif_rx_queue {
	unsigned char		index;
	bool			que_started;
	unsigned short		budget;

	void			*pit_base;
	dma_addr_t		pit_bus_addr;
	unsigned int		pit_size_cnt;

	unsigned short		pit_rd_idx;
	unsigned short		pit_wr_idx;
	unsigned short		pit_release_rd_idx;

	struct dpmaif_bat_request *bat_req; /* for NORMAL_BAT */
	struct dpmaif_bat_request *bat_frag; /* for FRG_BAT feature */

	wait_queue_head_t	rx_wq;
	struct task_struct	*rx_thread;
	struct ccci_skb_queue	skb_queue;

	struct tasklet_struct	dpmaif_rxq_task;
	struct workqueue_struct	*worker;
	struct work_struct	dpmaif_rxq_work;

	atomic_t		rx_processing;

	struct md_dpmaif_ctrl	*dpmaif_ctrl;
	unsigned int		expect_pit_seq;
	unsigned int		pit_remain_release_cnt;
	struct dpmaif_cur_rx_skb_info rx_data_info;
};

/* UL DRB */
struct dpmaif_drb_pd {
	unsigned int		header;
	unsigned int		p_data_addr;
	unsigned int		data_addr_ext;
	unsigned int		reserved2;
};

/* header's fields */
#define DRB_PD_DATA_LEN	GENMASK(31, 16)
#define DRB_PD_RES	GENMASK(15, 3)
#define DRB_PD_CONT	BIT(2)
#define DRB_PD_DTYP	GENMASK(1, 0)

struct dpmaif_drb_msg {
	unsigned int		header_dw1;
	unsigned int		header_dw2;
	unsigned int		reserved4;
	unsigned int		reserved5;
};

/* first double word header fields */
#define DRB_MSG_PACKET_LEN	GENMASK(31, 16)
#define DRB_MSG_DW1_RES		GENMASK(15, 3)
#define DRB_MSG_CONT		BIT(2)
#define DRB_MSG_DTYP		GENMASK(1, 0)

/* second double word header fields */
#define DRB_MSG_DW2_RES	GENMASK(31, 30)
#define DRB_MSG_L4_CHK	BIT(29)
#define DRB_MSG_IP_CHK	BIT(28)
#define DRB_MSG_RES2	BIT(27)
#define DRB_MSG_NETWORK_TYPE	GENMASK(26, 24)
#define DRB_MSG_CHANNEL_ID	GENMASK(23, 16)
#define DRB_MSG_COUNT_L		GENMASK(15, 0)

struct dpmaif_drb_skb {
	struct sk_buff		*skb;
	dma_addr_t		bus_addr;
	unsigned short		data_len;
	u16			config;
};

#define DRB_SKB_IS_LAST	BIT(15)
#define DRB_SKB_IS_FRAG	BIT(14)
#define DRB_SKB_IS_MSG		BIT(13)
#define DRB_SKB_DRB_IDX	GENMASK(12, 0)

struct dpmaif_tx_queue {
	unsigned char		index;
	bool			que_started;
	atomic_t		tx_budget;
	void			*drb_base;
	dma_addr_t		drb_bus_addr;
	unsigned int		drb_size_cnt;
	unsigned short		drb_wr_idx;
	unsigned short		drb_rd_idx;
	unsigned short		drb_release_rd_idx;
	unsigned short		last_ch_id;
	void			*drb_skb_base;
	wait_queue_head_t	req_wq;
	struct workqueue_struct	*worker;
	struct delayed_work	dpmaif_tx_work;
	spinlock_t		tx_lock; /* protects txq drb */
	atomic_t		tx_processing;

	struct md_dpmaif_ctrl	*dpmaif_ctrl;
	/* tx thread skb_list */
	spinlock_t		tx_event_lock;
	struct list_head	tx_event_queue;
	unsigned int		tx_submit_skb_cnt;
	unsigned int		tx_list_max_len;
	unsigned int		tx_skb_stat;
	bool			drb_lack;
};

/* data path skb pool */
struct dpmaif_map_skb {
	struct list_head	head;
	u32			qlen;
	spinlock_t		lock; /* protects skb queue*/
};

struct dpmaif_skb_info {
	struct list_head	entry;
	struct sk_buff		*skb;
	unsigned int		data_len;
	dma_addr_t		data_bus_addr;
};

struct dpmaif_skb_queue {
	struct dpmaif_map_skb	skb_list;
	unsigned int		size;
	unsigned int		max_len;
};

struct dpmaif_skb_pool {
	struct dpmaif_skb_queue	queue[DPMA_SKB_QUEUE_CNT];
	struct workqueue_struct	*pool_reload_work_queue;
	struct work_struct	reload_work;
	unsigned int		queue_cnt;
};

struct dpmaif_isr_para {
	struct md_dpmaif_ctrl	*dpmaif_ctrl;
	unsigned char		pcie_int;
	unsigned char		dlq_id;
};

struct dpmaif_tx_event {
	struct list_head	entry;
	int			qno;
	struct sk_buff		*skb;
	unsigned int		drb_cnt;
};

enum hifdpmaif_state {
	HIFDPMAIF_STATE_MIN,
	HIFDPMAIF_STATE_PWROFF,
	HIFDPMAIF_STATE_PWRON,
	HIFDPMAIF_STATE_EXCEPTION,
	HIFDPMAIF_STATE_MAX,
};

struct dpmaif_hw_info {
	void __iomem			*pcie_base;
	struct dpmaif_dl		dl_que[MAIFQ_MAX_DLQ_NUM];
	struct dpmaif_ul		ul_que[MAIFQ_MAX_ULQ_NUM];
	struct dpmaif_dl_hwq		dl_que_hw[MAIFQ_MAX_DLQ_NUM];
	struct dpmaif_isr_en_mask	isr_en_mask;
	unsigned short			dlq_mask_fail_cnt[MAIFQ_MAX_DLQ_NUM];
};

struct md_dpmaif_ctrl {
	struct device			*dev;
	struct mtk_pci_dev		*mtk_dev;
	struct ccmni_ctl_block		*ctlb;
	enum hifdpmaif_state		dpmaif_state;
	struct dpmaif_tx_queue		txq[DPMAIF_TXQ_NUM];
	struct dpmaif_rx_queue		rxq[DPMAIF_RXQ_NUM];

	unsigned char			rxq_int_mapping[DPMAIF_RXQ_NUM];
	struct dpmaif_isr_para		isr_para[DPMAIF_RXQ_NUM];

	spinlock_t			bat_release_lock; /* protects bat_req->mask */
	struct dpmaif_bat_request	bat_req; /* for NORMAL_BAT feature */
	spinlock_t			frag_bat_release_lock; /* protects bat_frag->mask */
	struct dpmaif_bat_request	bat_frag; /* for FRG_BAT feature */

	struct workqueue_struct		*bat_release_work_queue;
	struct work_struct		bat_release_work;

	atomic_t			dpmaif_irq_enabled;

	struct dpmaif_hw_info		hif_hw_info;
	struct dpmaif_skb_pool		skb_pool;

	bool				dpmaif_sw_init_done;
	struct md_pm_entity		dpmaif_pm_entity;

	/* TX thread */
	wait_queue_head_t		tx_wq;
	struct task_struct		*tx_thread;
	unsigned char			txq_select_times;
};

int dpmaif_hif_init(struct ccmni_ctl_block *ctlb);
void dpmaif_hif_exit(struct ccmni_ctl_block *ctlb);

int dpmaif_md_state_callback(struct md_dpmaif_ctrl *dpmaif_ctrl, unsigned char state);

unsigned int ring_buf_get_next_wrdx(unsigned int buf_len,
				    unsigned int buf_idx);
unsigned int ring_buf_read_write_count(unsigned int total_cnt,
				       unsigned int rd_idx,
				       unsigned int wrt_idx,
				       bool rd_wrt);

#endif /* __MODEM_DPMA_H__ */
