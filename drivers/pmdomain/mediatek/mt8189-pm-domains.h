/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright (c) 2025 MediaTek Inc.
 * Author: Qiqi Wang <qiqi.wang@mediatek.com>
 */

#ifndef __SOC_MEDIATEK_MT8189_PM_DOMAINS_H
#define __SOC_MEDIATEK_MT8189_PM_DOMAINS_H

#include "mtk-pm-domains.h"
#include <dt-bindings/power/mediatek,mt8189-power.h>

/*
 * MT8189 power domain support
 */

#define MT8189_PROT_EN_EMISYS_STA_0_MM_INFRA		(GENMASK(21, 20))
#define MT8189_PROT_EN_INFRASYS_STA_0_CONN		(BIT(8))
#define MT8189_PROT_EN_INFRASYS_STA_1_CONN		(BIT(12))
#define MT8189_PROT_EN_INFRASYS_STA_0_MM_INFRA		(BIT(16))
#define MT8189_PROT_EN_INFRASYS_STA_1_MM_INFRA		(BIT(11))
#define MT8189_PROT_EN_INFRASYS_STA_1_MFG1		(BIT(20))
#define MT8189_PROT_EN_MCU_STA_0_CONN			(BIT(1))
#define MT8189_PROT_EN_MCU_STA_0_CONN_2ND		(BIT(0))
#define MT8189_PROT_EN_MD_STA_0_MFG1			(BIT(0) | BIT(2))
#define MT8189_PROT_EN_MD_STA_0_MFG1_2ND		(BIT(4))
#define MT8189_PROT_EN_MFG1				(GENMASK(5, 4))
#define MT8189_PROT_EN_MM_INFRA_IGN			(BIT(1))
#define MT8189_PROT_EN_MM_INFRA_2_IGN			(BIT(0))
#define MT8189_PROT_EN_MMSYS_STA_0_CAM_MAIN		(GENMASK(31, 30))
#define MT8189_PROT_EN_MMSYS_STA_1_CAM_MAIN		(GENMASK(10, 9))
#define MT8189_PROT_EN_MMSYS_STA_0_DISP			(GENMASK(1, 0))
#define MT8189_PROT_EN_MMSYS_STA_0_ISP_IMG1		(BIT(3))
#define MT8189_PROT_EN_MMSYS_STA_1_ISP_IMG1		(BIT(7))
#define MT8189_PROT_EN_MMSYS_STA_0_ISP_IPE		(BIT(2))
#define MT8189_PROT_EN_MMSYS_STA_1_ISP_IPE		(BIT(8))
#define MT8189_PROT_EN_MMSYS_STA_0_MDP0			(BIT(18))
#define MT8189_PROT_EN_MMSYS_STA_1_MM_INFRA		(GENMASK(3, 2))
#define MT8189_PROT_EN_MMSYS_STA_1_MM_INFRA_2ND		(GENMASK(15, 7))
#define MT8189_PROT_EN_MMSYS_STA_0_VDE0			(BIT(20))
#define MT8189_PROT_EN_MMSYS_STA_1_VDE0			(BIT(13))
#define MT8189_PROT_EN_MMSYS_STA_0_VEN0			(BIT(12))
#define MT8189_PROT_EN_MMSYS_STA_1_VEN0			(BIT(12))
#define MT8189_PROT_EN_PERISYS_STA_0_AUDIO		(BIT(6))
#define MT8189_PROT_EN_PERISYS_STA_0_SSUSB		(BIT(7))

static const struct scpsys_domain_data scpsys_domain_data_mt8189[] = {
	[MT8189_POWER_DOMAIN_CONN] = {
		.name = "conn",
		.ctl_offs = 0xe04,
		.bp_infracfg = {
			BUS_PROT_WR_IGN(MT8189_PROT_EN_MCU_STA_0_CONN,
					0x0c94, 0x0c98, 0x0c9c),
			BUS_PROT_WR_IGN(MT8189_PROT_EN_INFRASYS_STA_1_CONN,
					0x0c54, 0x0c58, 0x0c5c),
			BUS_PROT_WR_IGN(MT8189_PROT_EN_MCU_STA_0_CONN_2ND,
					0x0c94, 0x0c98, 0x0c9c),
			BUS_PROT_WR_IGN(MT8189_PROT_EN_INFRASYS_STA_0_CONN,
					0x0c44, 0x0c48, 0x0c4c),
		},
		.caps = MTK_SCPD_IS_PWR_CON_ON | MTK_SCPD_KEEP_DEFAULT_OFF,
	},
	[MT8189_POWER_DOMAIN_AUDIO] = {
		.name = "audio",
		.ctl_offs = 0xe18,
		.sram_pdn_bits = BIT(8),
		.sram_pdn_ack_bits = BIT(12),
		.bp_infracfg = {
			BUS_PROT_WR_IGN(MT8189_PROT_EN_PERISYS_STA_0_AUDIO,
					0x0c84, 0x0c88, 0x0c8c),
		},
		.caps = MTK_SCPD_IS_PWR_CON_ON,
	},
	[MT8189_POWER_DOMAIN_ADSP_TOP_DORMANT] = {
		.name = "adsp-top-dormant",
		.ctl_offs = 0xe1c,
		.sram_slp_bits = BIT(9),
		.sram_slp_ack_bits = BIT(13),
		.caps = MTK_SCPD_SRAM_ISO | MTK_SCPD_SRAM_SLP |
			MTK_SCPD_IS_PWR_CON_ON | MTK_SCPD_ACTIVE_WAKEUP |
			MTK_SCPD_KEEP_DEFAULT_OFF,
	},
	[MT8189_POWER_DOMAIN_ADSP_INFRA] = {
		.name = "adsp-infra",
		.ctl_offs = 0xe20,
		.caps = MTK_SCPD_IS_PWR_CON_ON | MTK_SCPD_KEEP_DEFAULT_OFF,
	},
	[MT8189_POWER_DOMAIN_ADSP_AO] = {
		.name = "adsp-ao",
		.ctl_offs = 0xe24,
		.caps = MTK_SCPD_IS_PWR_CON_ON,
	},
	[MT8189_POWER_DOMAIN_ISP_IMG1] = {
		.name = "isp-img1",
		.ctl_offs = 0xe28,
		.sram_pdn_bits = BIT(8),
		.sram_pdn_ack_bits = BIT(12),
		.bp_infracfg = {
			BUS_PROT_WR_IGN(MT8189_PROT_EN_MMSYS_STA_0_ISP_IMG1,
					0x0c14, 0x0c18, 0x0c1c),
			BUS_PROT_WR_IGN(MT8189_PROT_EN_MMSYS_STA_1_ISP_IMG1,
					0x0c24, 0x0c28, 0x0c2c),
		},
		.caps = MTK_SCPD_IS_PWR_CON_ON | MTK_SCPD_KEEP_DEFAULT_OFF,
	},
	[MT8189_POWER_DOMAIN_ISP_IMG2] = {
		.name = "isp-img2",
		.ctl_offs = 0xe2c,
		.sram_pdn_bits = BIT(8),
		.sram_pdn_ack_bits = BIT(12),
		.caps = MTK_SCPD_IS_PWR_CON_ON | MTK_SCPD_KEEP_DEFAULT_OFF,
	},
	[MT8189_POWER_DOMAIN_ISP_IPE] = {
		.name = "isp-ipe",
		.ctl_offs = 0xe30,
		.sram_pdn_bits = BIT(8),
		.sram_pdn_ack_bits = BIT(12),
		.bp_infracfg = {
			BUS_PROT_WR_IGN(MT8189_PROT_EN_MMSYS_STA_0_ISP_IPE,
					0x0c14, 0x0c18, 0x0c1c),
			BUS_PROT_WR_IGN(MT8189_PROT_EN_MMSYS_STA_1_ISP_IPE,
					0x0c24, 0x0c28, 0x0c2c),
		},
		.caps = MTK_SCPD_IS_PWR_CON_ON | MTK_SCPD_KEEP_DEFAULT_OFF,
	},
	[MT8189_POWER_DOMAIN_VDE0] = {
		.name = "vde0",
		.ctl_offs = 0xe38,
		.sram_pdn_bits = BIT(8),
		.sram_pdn_ack_bits = BIT(12),
		.bp_infracfg = {
			BUS_PROT_WR_IGN(MT8189_PROT_EN_MMSYS_STA_0_VDE0,
					0x0c14, 0x0c18, 0x0c1c),
			BUS_PROT_WR_IGN(MT8189_PROT_EN_MMSYS_STA_1_VDE0,
					0x0c24, 0x0c28, 0x0c2c),
		},
		.caps = MTK_SCPD_IS_PWR_CON_ON,
	},
	[MT8189_POWER_DOMAIN_VEN0] = {
		.name = "ven0",
		.ctl_offs = 0xe40,
		.sram_pdn_bits = BIT(8),
		.sram_pdn_ack_bits = BIT(12),
		.bp_infracfg = {
			BUS_PROT_WR_IGN(MT8189_PROT_EN_MMSYS_STA_0_VEN0,
					0x0c14, 0x0c18, 0x0c1c),
			BUS_PROT_WR_IGN(MT8189_PROT_EN_MMSYS_STA_1_VEN0,
					0x0c24, 0x0c28, 0x0c2c),
		},
		.caps = MTK_SCPD_IS_PWR_CON_ON,
	},
	[MT8189_POWER_DOMAIN_CAM_MAIN] = {
		.name = "cam-main",
		.ctl_offs = 0xe48,
		.sram_pdn_bits = BIT(8),
		.sram_pdn_ack_bits = BIT(12),
		.bp_infracfg = {
			BUS_PROT_WR_IGN(MT8189_PROT_EN_MMSYS_STA_0_CAM_MAIN,
					0x0c14, 0x0c18, 0x0c1C),
			BUS_PROT_WR_IGN(MT8189_PROT_EN_MMSYS_STA_1_CAM_MAIN,
					0x0c24, 0x0c28, 0x0c2C),
		},
		.caps = MTK_SCPD_IS_PWR_CON_ON | MTK_SCPD_KEEP_DEFAULT_OFF,
	},
	[MT8189_POWER_DOMAIN_CAM_SUBA] = {
		.name = "cam-suba",
		.ctl_offs = 0xe50,
		.sram_pdn_bits = BIT(8),
		.sram_pdn_ack_bits = BIT(12),
		.caps = MTK_SCPD_IS_PWR_CON_ON | MTK_SCPD_KEEP_DEFAULT_OFF,
	},
	[MT8189_POWER_DOMAIN_CAM_SUBB] = {
		.name = "cam-subb",
		.ctl_offs = 0xe54,
		.sram_pdn_bits = BIT(8),
		.sram_pdn_ack_bits = BIT(12),
		.caps = MTK_SCPD_IS_PWR_CON_ON | MTK_SCPD_KEEP_DEFAULT_OFF,
	},
	[MT8189_POWER_DOMAIN_MDP0] = {
		.name = "mdp0",
		.ctl_offs = 0xe68,
		.sram_pdn_bits = BIT(8),
		.sram_pdn_ack_bits = BIT(12),
		.bp_infracfg = {
			BUS_PROT_WR_IGN(MT8189_PROT_EN_MMSYS_STA_0_MDP0,
					0x0c14, 0x0c18, 0x0c1c),
		},
		.caps = MTK_SCPD_IS_PWR_CON_ON,
	},
	[MT8189_POWER_DOMAIN_DISP] = {
		.name = "disp",
		.ctl_offs = 0xe70,
		.sram_pdn_bits = BIT(8),
		.sram_pdn_ack_bits = BIT(12),
		.bp_infracfg = {
			BUS_PROT_WR_IGN(MT8189_PROT_EN_MMSYS_STA_0_DISP,
					0x0c14, 0x0c18, 0x0c1c),
		},
		.caps = MTK_SCPD_IS_PWR_CON_ON,
	},
	[MT8189_POWER_DOMAIN_MM_INFRA] = {
		.name = "mm-infra",
		.ctl_offs = 0xe78,
		.sram_pdn_bits = BIT(8),
		.sram_pdn_ack_bits = BIT(12),
		.bp_infracfg = {
			BUS_PROT_WR_IGN(MT8189_PROT_EN_MMSYS_STA_1_MM_INFRA,
					0x0c24, 0x0c28, 0x0c2c),
			BUS_PROT_WR_IGN(MT8189_PROT_EN_MMSYS_STA_1_MM_INFRA_2ND,
					0x0c24, 0x0c28, 0x0c2c),
			BUS_PROT_WR_SUBCLK_IGN(MT8189_PROT_EN_MM_INFRA_IGN,
					       0x0c24, 0x0c28, 0x0c2c),
			BUS_PROT_WR_SUBCLK_IGN(MT8189_PROT_EN_MM_INFRA_2_IGN,
					       0x0c24, 0x0c28, 0x0c2c),
		},
		.caps = MTK_SCPD_IS_PWR_CON_ON,
	},
	[MT8189_POWER_DOMAIN_DP_TX] = {
		.name = "dp-tx",
		.ctl_offs = 0xe80,
		.sram_pdn_bits = BIT(8),
		.sram_pdn_ack_bits = BIT(12),
		.caps = MTK_SCPD_IS_PWR_CON_ON,
	},
	[MT8189_POWER_DOMAIN_CSI_RX] = {
		.name = "csi-rx",
		.ctl_offs = 0xe9c,
		.caps = MTK_SCPD_IS_PWR_CON_ON | MTK_SCPD_KEEP_DEFAULT_OFF,
	},
	[MT8189_POWER_DOMAIN_SSUSB] = {
		.name = "ssusb",
		.ctl_offs = 0xea8,
		.sram_pdn_bits = BIT(8),
		.sram_pdn_ack_bits = BIT(12),
		.bp_infracfg = {
			BUS_PROT_WR_IGN(MT8189_PROT_EN_PERISYS_STA_0_SSUSB,
					0x0c84, 0x0c88, 0x0c8c),
		},
		.caps = MTK_SCPD_IS_PWR_CON_ON | MTK_SCPD_ACTIVE_WAKEUP,
	},
	[MT8189_POWER_DOMAIN_MFG0] = {
		.name = "mfg0",
		.ctl_offs = 0xeb4,
		.caps = MTK_SCPD_IS_PWR_CON_ON | MTK_SCPD_DOMAIN_SUPPLY,
	},
	[MT8189_POWER_DOMAIN_MFG1] = {
		.name = "mfg1",
		.ctl_offs = 0xeb8,
		.sram_pdn_bits = BIT(8),
		.sram_pdn_ack_bits = BIT(12),
		.bp_infracfg = {
			BUS_PROT_WR_IGN(MT8189_PROT_EN_INFRASYS_STA_1_MFG1,
					0x0c54, 0x0c58, 0x0C5c),
			BUS_PROT_WR_IGN(MT8189_PROT_EN_MD_STA_0_MFG1,
					0x0ca4, 0x0ca8, 0x0cac),
			BUS_PROT_WR_IGN(MT8189_PROT_EN_MD_STA_0_MFG1_2ND,
					0x0ca4, 0x0ca8, 0x0cac),
		},
		.bp_smi = {
			BUS_PROT_WR_IGN(MT8189_PROT_EN_MFG1,
					0x0084, 0x0088, 0x008c),
		},
		.caps = MTK_SCPD_IS_PWR_CON_ON | MTK_SCPD_DOMAIN_SUPPLY,
	},
	[MT8189_POWER_DOMAIN_MFG2] = {
		.name = "mfg2",
		.ctl_offs = 0xebc,
		.sram_pdn_bits = BIT(8),
		.sram_pdn_ack_bits = BIT(12),
		.caps = MTK_SCPD_IS_PWR_CON_ON,
	},
	[MT8189_POWER_DOMAIN_MFG3] = {
		.name = "mfg3",
		.ctl_offs = 0xec0,
		.sram_pdn_bits = BIT(8),
		.sram_pdn_ack_bits = BIT(12),
		.caps = MTK_SCPD_IS_PWR_CON_ON,
	},
	[MT8189_POWER_DOMAIN_EDP_TX_DORMANT] = {
		.name = "edp-tx-dormant",
		.ctl_offs = 0xf70,
		.sram_slp_bits = BIT(9),
		.sram_slp_ack_bits = 0,
		.caps = MTK_SCPD_SRAM_ISO | MTK_SCPD_SRAM_SLP |
			MTK_SCPD_IS_PWR_CON_ON,
	},
	[MT8189_POWER_DOMAIN_PCIE] = {
		.name = "pcie",
		.ctl_offs = 0xf74,
		.sram_pdn_bits = BIT(8),
		.sram_pdn_ack_bits = BIT(12),
		.caps = MTK_SCPD_IS_PWR_CON_ON | MTK_SCPD_ACTIVE_WAKEUP,
	},
	[MT8189_POWER_DOMAIN_PCIE_PHY] = {
		.name = "pcie-phy",
		.ctl_offs = 0xf78,
		.caps = MTK_SCPD_IS_PWR_CON_ON,
	},
};

static const struct scpsys_soc_data mt8189_scpsys_data = {
	.domains_data = scpsys_domain_data_mt8189,
	.num_domains = ARRAY_SIZE(scpsys_domain_data_mt8189),
};

#endif /* __SOC_MEDIATEK_MT8189_PM_DOMAINS_H */
