/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2024 MediaTek Inc.
 */
#ifndef __MT8196_APUPWR_H__
#define __MT8196_APUPWR_H__

enum apupw_reg {
	apu_rcx,
	apu_vcore,
	apu_rpc,
	APUPW_MAX_REGS,
};

struct mtk_apu_power {
	void __iomem *regs[APUPW_MAX_REGS];
	unsigned int phy_addr[APUPW_MAX_REGS];
};

/* RPC offset define */
#define MTK_APU_RPC_STATUS_1		(0x0034)
#define MTK_APU_RPC_INTF_PWR_RDY	(0x0044)
#define MTK_APU_RPC_PWR_ACK		(0x0048)

/* vcore offset define */
#define MTK_APU_VCORE_CG_CLR		(0x0008)

/* rcx offset define */
#define MTK_APU_RCX_CG_CLR		(0x0008)

#endif
