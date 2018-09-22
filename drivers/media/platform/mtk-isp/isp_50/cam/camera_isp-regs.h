/*
 * Copyright (C) 2016 MediaTek Inc.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See http://www.gnu.org/licenses/gpl-2.0.html for more details.
 */

#ifndef _CAM_REGS_H
#define _CAM_REGS_H

/* normal signal bit */
#define VS_INT_ST	(1L<<0)
#define HW_PASS1_DON_ST	(1L<<11)
#define SOF_INT_ST	(1L<<12)
#define SW_PASS1_DON_ST	(1L<<30)

/* err status bit */
#define TG_ERR_ST	(1L<<4)
#define TG_GBERR_ST	(1L<<5)
#define CQ_CODE_ERR_ST	(1L<<6)
#define CQ_APB_ERR_ST	(1L<<7)
#define CQ_VS_ERR_ST	(1L<<8)
#define AMX_ERR_ST	(1L<<15)
#define RMX_ERR_ST	(1L<<16)
#define BMX_ERR_ST	(1L<<17)
#define RRZO_ERR_ST	(1L<<18)
#define AFO_ERR_ST	(1L<<19)
#define IMGO_ERR_ST	(1L<<20)
#define AAO_ERR_ST	(1L<<21)
#define PSO_ERR_ST	(1L<<22)
#define LCSO_ERR_ST	(1L<<23)
#define BNR_ERR_ST	(1L<<24)
#define LSCI_ERR_ST	(1L<<25)
#define DMA_ERR_ST	(1L<<29)

/* CAM DMA done status */
#define FLKO_DONE_ST	(1L<<4)
#define AFO_DONE_ST	(1L<<5)
#define AAO_DONE_ST	(1L<<7)
#define PSO_DONE_ST	(1L<<14)

/* IRQ signal mask */
#define INT_ST_MASK_CAM	( \
			VS_INT_ST |\
			HW_PASS1_DON_ST |\
			SOF_INT_ST |\
			SW_PASS1_DON_ST)


/* IRQ Warning mask */
#define INT_ST_MASK_CAM_WARN	(\
				RRZO_ERR_ST |\
				AFO_ERR_ST |\
				IMGO_ERR_ST |\
				AAO_ERR_ST |\
				PSO_ERR_ST | \
				LCSO_ERR_ST |\
				BNR_ERR_ST |\
				LSCI_ERR_ST)


/* IRQ Error mask */
#define INT_ST_MASK_CAM_ERR	(\
				TG_ERR_ST |\
				TG_GBERR_ST |\
				CQ_CODE_ERR_ST |\
				CQ_APB_ERR_ST |\
				CQ_VS_ERR_ST |\
				BNR_ERR_ST |\
				RMX_ERR_ST |\
				BMX_ERR_ST |\
				BNR_ERR_ST |\
				LSCI_ERR_ST |\
				DMA_ERR_ST)


/* IRQ Signal Log mask */
#define INT_ST_LOG_MASK_CAM	(\
				SOF_INT_ST|\
				SW_PASS1_DON_ST|\
				VS_INT_ST|\
				TG_ERR_ST|\
				TG_GBERR_ST|\
				RRZO_ERR_ST|\
				AFO_ERR_ST|\
				IMGO_ERR_ST|\
				AAO_ERR_ST|\
				DMA_ERR_ST)


/* DMA Done Log mask */
#define DMA_ST_LOG_MASK_CAM	(\
				AFO_DONE_ST|\
				AAO_DONE_ST)


/* IRQ Event Notification mask */
#define INT_DMA_ST_MASK_CAM	(\
				SOF_INT_ST|\
				SW_PASS1_DON_ST|\
				AFO_DONE_ST|\
				AAO_DONE_ST|\
				PSO_DONE_ST|\
				FLKO_DONE_ST)

/* Status check */
#define REG_CTL_EN(isp_devs, module) (isp_devs[module].regs + 0x0004)
#define REG_CTL_DMA_EN(isp_devs, module) (isp_devs[module].regs + 0x0008)
#define REG_CTL_RAW_INT_EN(isp_devs, module) (isp_devs[module].regs + 0x0020)
#define REG_CTL_RAW_INT_STAT(isp_devs, module)\
	(isp_devs[module].regs + 0x0024)
#define REG_CTL_RAW_INT2_STAT(isp_devs, module)\
	(isp_devs[module].regs + 0x0034)
#define REG_CTL_RAW_INT3_STAT(isp_devs, module)\
	(isp_devs[module].regs + 0x00C4)
#define REG_CTL_TWIN_STAT(isp_devs, module) (isp_devs[module].regs + 0x0050)

/* Frame drop detection */
#define REG_FBC_IMGO_CTL1(isp_devs, module) (isp_devs[module].regs + 0x0110)
#define REG_FBC_IMGO_CTL2(isp_devs, module) (isp_devs[module].regs + 0x0114)
#define REG_FBC_RRZO_CTL1(isp_devs, module) (isp_devs[module].regs + 0x0118)
#define REG_FBC_RRZO_CTL2(isp_devs, module) (isp_devs[module].regs + 0x011C)
#define REG_FBC_UFEO_CTL1(isp_devs, module) (isp_devs[module].regs + 0x0120)
#define REG_FBC_UFEO_CTL2(isp_devs, module) (isp_devs[module].regs + 0x0124)
#define REG_FBC_LCSO_CTL1(isp_devs, module) (isp_devs[module].regs + 0x0128)
#define REG_FBC_LCSO_CTL2(isp_devs, module) (isp_devs[module].regs + 0x012C)
#define REG_FBC_LMVO_CTL1(isp_devs, module) (isp_devs[module].regs + 0x0158)
#define REG_FBC_LMVO_CTL2(isp_devs, module) (isp_devs[module].regs + 0x015C)
#define REG_FBC_RSSO_CTL1(isp_devs, module) (isp_devs[module].regs + 0x0160)
#define REG_FBC_RSSO_CTL2(isp_devs, module) (isp_devs[module].regs + 0x0164)
#define REG_FBC_UFGO_CTL1(isp_devs, module) (isp_devs[module].regs + 0x0168)
#define REG_FBC_UFGO_CTL2(isp_devs, module) (isp_devs[module].regs + 0x016C)

/* TODO: isp suspend */
#define REG_TG_SEN_MODE(isp_devs, module) (isp_devs[module].regs + 0x0230)
/* TODO: isp suspend */
#define REG_TG_VF_CON(isp_devs, module) (isp_devs[module].regs + 0x0234)
/* TODO: isp suspend */
#define REG_TG_INTER_ST(isp_devs, module) (isp_devs[module].regs + 0x026C)
#define REG_TG_SUB_PERIOD(isp_devs, module) (isp_devs[module].regs + 0x02A4)

#define REG_IMGO_BASE_ADDR(isp_devs, module) (isp_devs[module].regs + 0x1020)
#define REG_RRZO_BASE_ADDR(isp_devs, module) (isp_devs[module].regs + 0x1050)

/* Error status log */
#define REG_IMGO_ERR_STAT(isp_devs, module) (isp_devs[module].regs + 0x1360)
#define REG_RRZO_ERR_STAT(isp_devs, module) (isp_devs[module].regs + 0x1364)
#define REG_AAO_ERR_STAT(isp_devs, module) (isp_devs[module].regs + 0x1368)
#define REG_AFO_ERR_STAT(isp_devs, module) (isp_devs[module].regs + 0x136C)
#define REG_LCSO_ERR_STAT(isp_devs, module) (isp_devs[module].regs + 0x1370)
#define REG_UFEO_ERR_STAT(isp_devs, module) (isp_devs[module].regs + 0x1374)
#define REG_PDO_ERR_STAT(isp_devs, module) (isp_devs[module].regs + 0x1378)
#define REG_BPCI_ERR_STAT(isp_devs, module) (isp_devs[module].regs + 0x137C)
#define REG_LSCI_ERR_STAT(isp_devs, module) (isp_devs[module].regs + 0x1384)
#define REG_PDI_ERR_STAT(isp_devs, module) (isp_devs[module].regs + 0x138C)
#define REG_LMVO_ERR_STAT(isp_devs, module) (isp_devs[module].regs + 0x1390)
#define REG_FLKO_ERR_STAT(isp_devs, module) (isp_devs[module].regs + 0x1394)
#define REG_RSSO_A_ERR_STAT(isp_devs, module) (isp_devs[module].regs + 0x1398)
#define REG_UFGO_ERR_STAT(isp_devs, module) (isp_devs[module].regs + 0x139C)
#define REG_PSO_ERR_STAT(isp_devs, module) (isp_devs[module].regs + 0x13A0)

/* Frame serial no. */
#define REG_IMGO_FH_SPARE_2(isp_devs, module) (isp_devs[module].regs + 0x1434)
#define REG_RRZO_FH_SPARE_2(isp_devs, module) (isp_devs[module].regs + 0x1474)

#define REG_RAWI_ERR_STAT(isp_devs, module) (isp_devs[module].regs + 0x0154)

/* ISP command */
#define CQ_THR0_BASEADDR(isp_devs, module) (isp_devs[module].regs + 0x0198)
#define REG_CTL_SPARE2(isp_devs, module) (isp_devs[module].regs + 0x0058)
#define REG_MAGIC_NUM(isp_devs, module) (isp_devs[module].regs + 0x13B8)

/* Frame drop detection */
union frame_buffer_ctrl_1 {
	struct {
		unsigned int frame_buffer_num:6;
		unsigned int rsv_6:10;
		unsigned int frame_buffer_mode:1;
	} bits;
	unsigned int raw;
};

union frame_buffer_ctrl_2 {
	struct {
		unsigned int frame_buffer_cnt:7;
	} bits;
	unsigned int raw;
};
#endif	/* _CAM_REGS_H */
