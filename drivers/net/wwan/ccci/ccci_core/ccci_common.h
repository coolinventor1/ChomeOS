/* SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __MT_CCCI_COMMON_H__
#define __MT_CCCI_COMMON_H__
#include <asm/setup.h>
#include <linux/skbuff.h>

struct ccci_header {
	/* do NOT assume data[1] is data length in rx */
	u32 data[2];
	u16 channel:16;
	u16 seq_num:15;
	u16 assert_bit:1;
	u32 reserved;
} __packed;
#define CCCI_H_LEN sizeof(struct ccci_header)
/* CCCI_H_LEN + reserved space that is used in exception flow */
#define CCCI_H_ELEN 128

struct lhif_header {
	u16 pdcp_count;
	u8 flow:4;
	u8 f:3;
	u8 reserved:1;
	u8 netif:5;
	u8 nw_type:3;
} __packed;

/* AP<->MD messages on control or system channel */
#define CTL_ID_HS1_MSG			0x0
#define	CTL_ID_HS2_MSG			0x1
#define	CTL_ID_HS3_MSG			0x2
#define	CTL_ID_MD_RESET			0x3 /* deprecated */
#define	CTL_ID_MD_EX			0x4
#define	CCCI_DRV_VER_ERROR		0x5
#define	CTL_ID_MD_EX_REC_OK		0x6
#define	MD_EX_RESUME			0x7 /* deprecated */
#define	CTL_ID_MD_EX_PASS		0x8
#define	CTL_ID_PORT_ENUM		0x9
#define	MD_INIT_CHK_ID			0x5555FFFF
#define	MD_EX_CHK_ID			0x45584350
#define	MD_EX_REC_OK_CHK_ID		0x45524543

/* bit0-bit15: modem capabilities related with ccci, ccci+ccmni drivers */
#define	MODEM_CAP_NAPI			BIT(0)
#define	MODEM_CAP_TXBUSY_STOP		BIT(1)
#define	MODEM_CAP_SGIO			BIT(2)
/* bit16-bit31: for modem capability only related with ccmni driver */
#define	MODEM_CAP_CCMNI_DISABLE		BIT(16)
#define	MODEM_CAP_DATA_ACK_DVD		BIT(17)
#define	MODEM_CAP_CCMNI_SEQNO		BIT(18)
#define	MODEM_CAP_CCMNI_IRAT		BIT(19)
#define	MODEM_CAP_WORLD_PHONE		BIT(20)
/* Dependent on DATA ACK DEVICE feature */
#define	MODEM_CAP_CCMNI_MQ		BIT(21)
#define	MODEM_CAP_DIRECT_TETHERING	BIT(22)

enum MD_STATE {
	INVALID = 0, /* no traffic */
	GATED, /* no traffic */
	BOOT_WAITING_FOR_HS1,
	BOOT_WAITING_FOR_HS2,
	READY,
	EXCEPTION,
	RESET, /* no traffic */
	WAITING_TO_STOP,
	STOPPED,
	MD_STATE_MAX,
}; /* for CCCI and CCMNI, broadcast by FSM */

enum HIF_STATE {
	RX_IRQ, /* broadcast by HIF, only for NAPI! */
	RX_FLUSH, /* broadcast by HIF only for GRO! */
	TX_IRQ, /* broadcast by HIF, only for network! */
	TX_FULL, /* broadcast by HIF, only for network! */
};

/***********CCCI exception API********************/
#define RESTART_THIN_MD_PATTER		(0xBAEBAE10)

/* CCCI exception step */
#define AP_CCCI_CORE_INIT_READY		BIT(1)
#define AP_CCCI_INIT_MD_READY		BIT(2)
#define AP_CCCI_HS1_DONE		BIT(3)
#define	AP_CCCI_HS2_DONE		BIT(4)
#define AP_CCCI_EX_ISR_ENTER		BIT(5)
#define AP_HIF_EX_HS1			BIT(6)
#define AP_HIF_EX_HS2			BIT(7)
#define AP_HIF_EX_HS3			BIT(8)
#define AP_CCCI_EX_HS1_DONE		BIT(9)
#define AP_CCCI_EX_HS2_DONE		BIT(10)
#define WDT_ISR_TOP_PART_ENTRY		BIT(11)
#define WDT_ISR_BOTTOM_PART_ENTRY	BIT(12)

/* md exception type */
#define MDEE				BIT(1)
#define MDTO				BIT(2)
#define MDWDT				BIT(3)
#define FORCED				BIT(4)
#define HANG_1				BIT(5)
#define HANG_2				BIT(6)
#define HANG_3				BIT(7)
#define MD_SYNC_TO			BIT(8)
#define MD_DAPC_VIOLATION		BIT(9)
#define MD_MPU_VIOLATION		BIT(10)

#endif
