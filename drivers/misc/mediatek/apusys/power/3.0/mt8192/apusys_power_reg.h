/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2021 MediaTek Inc.
 */

#define REG_POLLING_TIMEOUT_ROUNDS	(50) // 50 * 10us = 500us

/**************************************************
 * APU_MBOX related register
 *************************************************/
#define	APU_MBOX6_DUMMY_1	(0x040)
#define	APU_MBOX6_DUMMY_2	(0x044)
#define	APU_MBOX6_DUMMY_3	(0x048)

/* pseudo register to swap info. */
#define	APU_FIXED_OPP	APU_MBOX6_DUMMY_1
#define	APU_CURR_OPP	APU_MBOX6_DUMMY_2
#define	APU_THERMAL_OPP	APU_MBOX6_DUMMY_3

/**************************************************
 * APU_RPC related register
 *************************************************/
#define	APU_RPC_TOP_CON		(0x000)
#define	APU_RPC_TOP_SEL		(0x004)
#define	APU_RPC_SW_FIFO_WE	(0x008)
#define	APU_RPC_INTF_PWR_RDY	(0x044)

#define REG_WAKEUP_SET		(BIT(8) | BIT(9) | BIT(10) | BIT(11))
#define REG_WAKEUP_CLR		(BIT(12) | BIT(13) | BIT(14) | BIT(15))

/**************************************************
 * APU_PCU related register
 *************************************************/
#if 0 /* MT8192 TODO*/
#define	APU_PCUTOP_BASE		(g_APU_PCUTOP_BASE)
#define	APU_PCU_PMIC_TAR_BUF	(void *)(APU_PCUTOP_BASE + 0x120)
#define	APU_PCU_PMIC_CUR_BUF	(void *)(APU_PCUTOP_BASE + 0x124)
#define APU_PCU_PMIC_STATUS	(void *)(APU_PCUTOP_BASE + 0x128)
#endif

/**************************************************
 * APU_VCORE related register
 *************************************************/
#define APU_VCORE_CG_CON	(0x000)
#define APU_VCORE_CG_SET	(0x004)
#define	APU_VCORE_CG_CLR	(0x008)

/**************************************************
 * APU CONN related register
 *************************************************/
#define APU_CONN_CG_CON		(0x000)
#define APU_CONN_CG_CLR		(0x008)

/**************************************************
 * APU engine related register
 *************************************************/
#define APU0_APU_CG_CON			(0x100)
#define APU1_APU_CG_CON			(0x100)
#define APU_MDLA0_APU_MDLA_CG_CON	(0x000)

/**************************************************
 * SPM and related register
 *************************************************/
#define SPM_OTHER_PWR_STATUS	(0x178)
#define SPM_EXT_BUCK_ISO	(0x39C)
#define SPM_CROSS_WAKE_M01_REQ	(0x670)
#define APMCU_WAKEUP_APU	(0x1 << 0)
