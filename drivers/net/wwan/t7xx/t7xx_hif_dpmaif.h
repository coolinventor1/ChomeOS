/* SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (c) 2021, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __T7XX_DPMA_TX_H__
#define __T7XX_DPMA_TX_H__

#include <linux/netdevice.h>
#include <linux/wait.h>

#include "t7xx_pci.h"
#include "t7xx_skb_util.h"

#define DPMAIF_RXQ_NUM		2
#define DPMAIF_TXQ_NUM		5

#define DPMA_SKB_QUEUE_CNT	1

struct dpmaif_isr_en_mask {
	unsigned int		ap_ul_l2intr_en_msk;
	unsigned int		ap_dl_l2intr_en_msk;
	unsigned int		ap_udl_ip_busy_en_msk;
	unsigned int		ap_dl_l2intr_err_en_msk;
};

struct dpmaif_ul {
	bool			que_started;
	unsigned char		reserve[3];
	dma_addr_t		drb_base;
	unsigned int		drb_size_cnt;
};

struct dpmaif_dl {
	bool			que_started;
	unsigned char		reserve[3];
	dma_addr_t		pit_base;
	unsigned int		pit_size_cnt;
	dma_addr_t		bat_base;
	unsigned int		bat_size_cnt;
	dma_addr_t		frg_base;
	unsigned int		frg_size_cnt;
	unsigned int		pit_seq;
};

struct dpmaif_dl_hwq {
	unsigned int		bat_remain_size;
	unsigned int		bat_pkt_bufsz;
	unsigned int		frg_pkt_bufsz;
	unsigned int		bat_rsv_length;
	unsigned int		pkt_bid_max_cnt;
	unsigned int		pkt_alignment;
	unsigned int		mtu_size;
	unsigned int		chk_pit_num;
	unsigned int		chk_bat_num;
	unsigned int		chk_frg_num;
};

struct dpmaif_isr_para {
	struct md_dpmaif_ctrl	*dpmaif_ctrl;
	unsigned char		pcie_int;
	unsigned char		dlq_id;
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
	struct dpmaif_dl		dl_que[DPMAIF_RXQ_NUM];
	struct dpmaif_ul		ul_que[DPMAIF_TXQ_NUM];
	struct dpmaif_dl_hwq		dl_que_hw[DPMAIF_RXQ_NUM];
	struct dpmaif_isr_en_mask	isr_en_mask;
};

struct md_dpmaif_ctrl {
	struct device			*dev;
	struct mtk_pci_dev		*mtk_dev;
	enum hifdpmaif_state		dpmaif_state;
	bool				dpmaif_sw_init_done;
	struct dpmaif_hw_info		hif_hw_info;

	atomic_t			dpmaif_irq_enabled;
	unsigned char			rxq_int_mapping[DPMAIF_RXQ_NUM];
	struct dpmaif_isr_para		isr_para[DPMAIF_RXQ_NUM];
};

int dpmaif_hif_init(struct mtk_pci_dev *mtk_dev);
void dpmaif_hif_exit(struct md_dpmaif_ctrl *dpmaif_ctrl);
int dpmaif_md_state_callback(struct md_dpmaif_ctrl *dpmaif_ctrl, unsigned char state);
unsigned int ring_buf_get_next_wrdx(unsigned int buf_len, unsigned int buf_idx);
unsigned int ring_buf_read_write_count(unsigned int total_cnt, unsigned int rd_idx,
				       unsigned int wrt_idx, bool rd_wrt);

#endif /* __T7XX_DPMA_TX_H__ */
