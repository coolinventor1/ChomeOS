/* SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (c) 2021, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __MODEM_DPMA_RX_H__
#define __MODEM_DPMA_RX_H__

#include <linux/bits.h>

#include "t7xx_hif_dpmaif.h"

/* lhif header feilds */
#define LHIF_HEADER_NW_TYPE	GENMASK(31, 29)
#define LHIF_HEADER_NETIF	GENMASK(28, 24)
#define LHIF_HEADER_F		GENMASK(22, 20)
#define LHIF_HEADER_FLOW	GENMASK(19, 16)

int dpmaif_rxq_alloc(struct dpmaif_rx_queue *queue);
void dpmaif_stop_rx_sw(struct md_dpmaif_ctrl *dpmaif_ctrl);
int dpmaif_bat_release_work_alloc(struct md_dpmaif_ctrl *dpmaif_ctrl);
int dpmaif_rx_buf_alloc(struct md_dpmaif_ctrl *dpmaif_ctrl,
			const struct dpmaif_bat_request *bat_req,
			const unsigned char q_num, const unsigned int buf_cnt,
			const bool first_time);
void dpmaif_skb_queue_free(struct md_dpmaif_ctrl *dpmaif_ctrl,
			   const unsigned int index);
int dpmaif_skb_pool_init(struct md_dpmaif_ctrl *dpmaif_ctrl);
int dpmaif_rx_frag_alloc(struct md_dpmaif_ctrl *dpmaif_ctrl,
			 struct dpmaif_bat_request *bat_req,
			 unsigned char q_num, const unsigned int buf_cnt,
			 const bool first_time);
void dpmaif_suspend_rx_sw_stop(struct md_dpmaif_ctrl *dpmaif_ctrl);
void dpmaif_irq_rx_done(struct md_dpmaif_ctrl *dpmaif_ctrl,
			const unsigned int que_mask);
void dpmaif_rxq_free(struct dpmaif_rx_queue *queue);
void dpmaif_bat_release_work_free(struct md_dpmaif_ctrl *dpmaif_ctrl);
int dpmaif_bat_alloc(const struct md_dpmaif_ctrl *dpmaif_ctrl,
		     struct dpmaif_bat_request *bat_req,
		     const enum bat_type buf_type);
void dpmaif_bat_free(const struct md_dpmaif_ctrl *dpmaif_ctrl,
		     struct dpmaif_bat_request *bat_req);

#endif /* __MODEM_DPMA_RX_H__ */
