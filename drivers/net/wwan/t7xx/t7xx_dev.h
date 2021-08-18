/* SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (c) 2021, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __T7XX_DEV_NODE_H__
#define __T7XX_DEV_NODE_H__

#include <linux/device.h>

#define CCCI_MAGIC_NUM 0xffffffff
/* port->minor is configured in-sequence, but when we use it in code
 * it should be unique among all ports for addressing.
 */
#define CCCI_IPC_MINOR_BASE 100
#define CCCI_TTY_MINOR_BASE 250

/* ==================================================================== */
/* common structures */
/* ==================================================================== */
enum direction {
	MTK_IN = 0,
	MTK_OUT = 1,
	MTK_INOUT = 2,
};

/* ======================================================================= */
/* CCCI Channel ID and Message ID definitions */
/* ======================================================================= */
/* the channel num consists of peer_id(15:12) , channel_id(11:0)
 * peer_id:
 * 0:reserved, 1: to sAP, 2: to MD
 */
enum ccci_ch {
	/* to MD */
	CCCI_CONTROL_RX = 0x2000,
	CCCI_CONTROL_TX = 0x2001,
	CCCI_SYSTEM_RX = 0x2002,
	CCCI_SYSTEM_TX = 0x2003,
	CCCI_UART1_RX = 0x2006, /* META */
	CCCI_UART1_RX_ACK = 0x2007,
	CCCI_UART1_TX = 0x2008,
	CCCI_UART1_TX_ACK = 0x2009,
	CCCI_UART2_RX = 0x200a, /* AT  */
	CCCI_UART2_RX_ACK = 0x200b,
	CCCI_UART2_TX = 0x200c,
	CCCI_UART2_TX_ACK = 0x200d,
	CCCI_MD_LOG_RX = 0x202f, /* mdlogging */
	CCCI_MD_LOG_TX = 0x202f,
	CCCI_LB_IT_RX = 0x203f, /* loop back test */
	CCCI_LB_IT_TX = 0x203f,
	CCCI_STATUS_RX = 0x2043, /* status polling */
	CCCI_STATUS_TX = 0x2044,
	CCCI_MIPC_RX = 0x20cf, /* MIPC */
	CCCI_MIPC_TX = 0x20cf,
	CCCI_MBIM_RX = 0x20d0,
	CCCI_MBIM_TX = 0x20d1,
	CCCI_DSS0_RX = 0x20d2,
	CCCI_DSS0_TX = 0x20d3,
	CCCI_DSS1_RX = 0x20d4,
	CCCI_DSS1_TX = 0x20d5,
	CCCI_DSS2_RX = 0x20d6,
	CCCI_DSS2_TX = 0x20d7,
	CCCI_DSS3_RX = 0x20d8,
	CCCI_DSS3_TX = 0x20d9,
	CCCI_DSS4_RX = 0x20da,
	CCCI_DSS4_TX = 0x20db,
	CCCI_DSS5_RX = 0x20dc,
	CCCI_DSS5_TX = 0x20dd,
	CCCI_DSS6_RX = 0x20de,
	CCCI_DSS6_TX = 0x20Df,
	CCCI_DSS7_RX = 0x20e0,
	CCCI_DSS7_TX = 0x20e1,
	CCCI_MAX_CH_NUM,
	CCCI_MONITOR_CH_ID = GENMASK(31, 28), /* for mdinit */
	CCCI_INVALID_CH_ID = GENMASK(15, 0),
};

#define CCCI_MAX_CH_ID 0xff /* RX channel ID should NOT be >= this!! */
#define CCCI_CH_ID_MASK 0xff

int ccci_register_device(const char *name, int major, int minor);
void ccci_unregister_device(int major, int minor);
void __init ccci_init(void);
void ccci_uninit(void);

#endif	/* __T7XX_DEV_NODE_H__ */
