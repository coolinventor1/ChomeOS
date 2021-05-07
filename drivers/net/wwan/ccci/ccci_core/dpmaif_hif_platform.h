/* SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __DPMAIF_HIF_PLATFORM_H__
#define __DPMAIF_HIF_PLATFORM_H__

#include <linux/delay.h>
#include <linux/io.h>

/***********************************************************************
 *  DPMAIF HW feature
 *
 ***********************************************************************/
#define DPMA_CHECK_REG_TIMEOUT	1000000
#define DPMA_MASK_FAIL_CNT_MAX	100

#define DPMAIF_UL_DRB_ENTRY_SIZE  6144  // from 512
#define DPMAIF_DL_BAT_ENTRY_SIZE  8192  // from 512
#define DPMAIF_DL_FRG_ENTRY_SIZE  4814  // from 512
#define DPMAIF_DL_PIT_ENTRY_SIZE  (DPMAIF_DL_BAT_ENTRY_SIZE * 2) // from 512

#define DPMAIF_DL_PIT_BYTE_SIZE   16

#define DPMAIF_DL_BAT_BYTE_SIZE   8
#define DPMAIF_DL_FRG_BYTE_SIZE   8
#define DPMAIF_UL_DRB_BYTE_SIZE   16

#define DPMAIF_UL_DRB_ENTRY_WORD  (DPMAIF_UL_DRB_BYTE_SIZE >> 2)
#define DPMAIF_DL_PIT_ENTRY_WORD  (DPMAIF_DL_PIT_BYTE_SIZE >> 2)
#define DPMAIF_DL_BAT_ENTRY_WORD  (DPMAIF_DL_BAT_BYTE_SIZE >> 2)

#define DPMAIF_DL_PIT_SEQ_VALUE	251
#define DPMF_PIT_SEQ_MAX           DPMAIF_DL_PIT_SEQ_VALUE

/* Default DPMAIF DL common setting */
#define DPMAIF_HW_BAT_REMAIN       64

#define DPMAIF_HW_BAT_PKTBUF       (128 * 28)

#define DPMAIF_HW_FRG_PKTBUF       128
#define DPMAIF_HW_BAT_RSVLEN       64
#define DPMAIF_HW_PKT_BIDCNT       1
#define DPMAIF_HW_PKT_ALIGN        64

#define DPMAIF_HW_MTU_SIZE          (3 * 1024 + 8)

#define DPMAIF_HW_CHK_BAT_NUM      62
#define DPMAIF_HW_CHK_FRG_NUM      3
#define DPMAIF_HW_CHK_PIT_NUM      (2 * DPMAIF_HW_CHK_BAT_NUM)

#define DPMAIF_DLQ0_NUM            0
#define DPMAIF_DLQ1_NUM            1
#define DPMAIF_DLQPIT_SEPARATE_NUM 2

#define MAIFQ_MAX_DLQ_NUM          DPMAIF_DLQPIT_SEPARATE_NUM
#define MAIFQ_MAX_ULQ_NUM          5

/***********************************************************************
 *  DPMAIF common structures
 *
 ***********************************************************************/
struct dpmaif_isr_en_mask {
	unsigned int    ap_ul_l2intr_en_msk;
	unsigned int    ap_dl_l2intr_en_msk;
	unsigned int    ap_udl_ip_busy_en_msk;
	unsigned int    ap_dl_l2intr_err_en_msk;
};

struct dpmaif_ul_st {
	bool		que_started;
	unsigned char	reserve[3];
	unsigned long	drb_base;
	unsigned int	drb_size_cnt;
};

struct dpmaif_dl_st {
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
	unsigned int    bat_remain_size;
	unsigned int    bat_pkt_bufsz;
	unsigned int    frg_pkt_bufsz;
	unsigned int    bat_rsv_length;
	unsigned int    pkt_bid_max_cnt;
	unsigned int    pkt_alignment;
	unsigned int    mtu_size;
	unsigned int    chk_pit_num;
	unsigned int    chk_bat_num;
	unsigned int    chk_frg_num;
};

struct dpmaif_hw_info {
	void __iomem			*pcie_base;
	struct dpmaif_dl_st		dl_que[MAIFQ_MAX_DLQ_NUM];
	struct dpmaif_ul_st		ul_que[MAIFQ_MAX_ULQ_NUM];
	struct dpmaif_dl_hwq		dl_que_hw[MAIFQ_MAX_DLQ_NUM];
	struct dpmaif_isr_en_mask	isr_en_mask;
	unsigned short			dlq_mask_fail_cnt[MAIFQ_MAX_DLQ_NUM];
};
#endif
