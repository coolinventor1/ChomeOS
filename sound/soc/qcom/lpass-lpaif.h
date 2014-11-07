/*
 * Copyright (c) 2010-2011,2013-2014 The Linux Foundation. All rights reserved.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 and
 * only version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#ifndef _LPASS_LPAIF_H
#define _LPASS_LPAIF_H

#define LPAIF_BANK_OFFSET			0x1000

/* Audio DMA registers for DMA channel confuguration */
#define LPAIF_DMA_CH_CTL_BASE			0x6000
#define LPAIF_DMA_CH_INDEX(ch)			(LPAIF_BANK_OFFSET * ch)

#define LPAIF_DMA_CTRL_ADDR(ch, addr)		(LPAIF_DMA_CH_CTL_BASE \
						+ (LPAIF_DMA_CH_INDEX(ch) \
						+ addr))

#define LPAIF_DMA_CTL(x)			LPAIF_DMA_CTRL_ADDR(x, 0x00)
#define LPAIF_BURST_EN				(1 << 11)
#define LPAIF_WPSCNT_ONE			(0 << 8)
#define LPAIF_WPSCNT_TWO			(1 << 8)
#define LPAIF_WPSCNT_THREE			(2 << 8)
#define LPAIF_WPSCNT_FOUR			(3 << 8)
#define LPAIF_WPSCNT_SIX			(5 << 8)
#define LPAIF_WPSCNT_EIGHT			(7 << 8)
#define LPAIF_AUDIO_INTF_NONE			(0 << 4)
#define LPAIF_AUDIO_INTF_CODEC			(1 << 4)
#define LPAIF_AUDIO_INTF_PCM			(2 << 4)
#define LPAIF_AUDIO_INTF_SEC_I2S		(3 << 4)
#define LPAIF_AUDIO_INTF_MI2S			(4 << 4)
#define LPAIF_AUDIO_INTF_HDMI			(5 << 4)
#define LPAIF_AUDIO_INTF_MIXOUT			(6 << 4)
#define LPAIF_AUDIO_INTF_LOOPBACK1		(7 << 4)
#define LPAIF_AUDIO_INTF_LOOPBACK2		(8 << 4)
#define LPAIF_FIFO_WATERMRK(x)			((x & 0x7) << 1)
#define LPAIF_ENABLE				(1 << 0)

#define LPAIF_DMA_BASE(x)			LPAIF_DMA_CTRL_ADDR(x, 0x04)
#define LPAIF_BASE_ADDR				(0xFFFFFFFF << 4)

#define	LPAIF_DMA_BUFF_LEN(x)			LPAIF_DMA_CTRL_ADDR(x, 0x08)
#define LPAIF_DMA_CURR_ADDR(x)			LPAIF_DMA_CTRL_ADDR(x, 0x0c)
#define	LPAIF_DMA_PER_LEN(x)			LPAIF_DMA_CTRL_ADDR(x, 0x10)
#define	LPAIF_DMA_PER_CNT(x)			LPAIF_DMA_CTRL_ADDR(x, 0x14)
#define	LPAIF_DMA_FRM(x)			LPAIF_DMA_CTRL_ADDR(x, 0x18)
#define LPAIF_DMA_FRMCLR(x)			LPAIF_DMA_CTRL_ADDR(x, 0x1c)
#define LPAIF_DMA_SET_BUFF_CNT(x)		LPAIF_DMA_CTRL_ADDR(x, 0x20)
#define	LPAIF_DMA_SET_PER_CNT(x)		LPAIF_DMA_CTRL_ADDR(x, 0x24)

#define LPAIF_MAX_CHANNELS			9

#define LPAIF_CODEC_SPK				0x0
#define LPAIF_CODEC_MIC				0x1
#define LPAIF_SEC_SPK				0x2
#define LPAIF_SEC_MIC				0x3
#define LPAIF_MI2S				0x4

#define LPAIF_LB				(1 << 15)
#define LPAIF_SPK_EN				(1 << 14)

#define LPAIF_SPK_MODE_MASK			0x3C00
#define LPAIF_SPK_MODE				10
#define LPAIF_SPK_MODE_NONE			(0 << 10)
#define LPAIF_SPK_MODE_SD0			(1 << 10)
#define LPAIF_SPK_MODE_SD1			(2 << 10)
#define LPAIF_SPK_MODE_SD2			(3 << 10)
#define LPAIF_SPK_MODE_SD3			(4 << 10)
#define LPAIF_SPK_MODE_QUAD01			(5 << 10)
#define LPAIF_SPK_MODE_QUAD23			(6 << 10)
#define LPAIF_SPK_MODE_6CH			(7 << 10)
#define LPAIF_SPK_MODE_8CH			(8 << 10)

#define LPAIF_WS				(1 << 2)

#define LPAIF_BIT_MASK				(0x3)
#define LPAIF_BIT_RATE16			(0 << 0)
#define LPAIF_BIT_RATE24			(1 << 0)
#define LPAIF_BIT_RATE32			(2 << 0)

#define LPAIF_MI2S_CTL_OFFSET(x)		(0x0010 + (0x4 * x))

/* LPAIF INTERRUPT CTRL */

#define LPAIF_DMA_IRQ_BASE			0x3000
#define LPAIF_DMA_IRQ_INDEX(x)			(LPAIF_BANK_OFFSET * x)
#define LPAIF_DMA_IRQ_ADDR(irq, addr)		(LPAIF_DMA_IRQ_BASE  \
						+ LPAIF_DMA_IRQ_INDEX(irq) \
						+ addr)

#define LPAIF_IRQ_EN(x)				LPAIF_DMA_IRQ_ADDR(x, 0x00)
#define LPAIF_IRQ_STAT(x)			LPAIF_DMA_IRQ_ADDR(x, 0x04)
#define LPAIF_IRQ_RAW_STAT(x)			LPAIF_DMA_IRQ_ADDR(x, 0x08)
#define LPAIF_IRQ_CLEAR(x)			LPAIF_DMA_IRQ_ADDR(x, 0x0c)
#define LPAIF_IRQ_FORCE(x)			LPAIF_DMA_IRQ_ADDR(x, 0x10)
#define LPAIF_PER_CH(x)				(1 << (3 * x))
#define LPAIF_UNDER_CH(x)			(2 << (3 * x))
#define LPAIF_ERR_CH(x)				(4 << (3 * x))

/* DMA CTRL */

#define LPAIF_DMACTL_BURST_EN			(1 << 11)
#define LPAIF_DMACTL_WPSCNT_MASK		(0x700)
#define LPAIF_DMACTL_WPSCNT_MONO		(0 << 8)
#define LPAIF_DMACTL_WPSCNT_STEREO		(1 << 8)
#define LPAIF_DMACTL_WPSCNT_STEREO_2CH		(0 << 8)
#define LPAIF_DMACTL_WPSCNT_3CH			(2 << 8)
#define LPAIF_DMACTL_WPSCNT_4CH			(3 << 8)
#define LPAIF_DMACTL_WPSCNT_5CH			(4 << 8)
#define LPAIF_DMACTL_WPSCNT_6CH			(5 << 8)
#define LPAIF_DMACTL_WPSCNT_7CH			(6 << 8)
#define LPAIF_DMACTL_WPSCNT_8CH			(7 << 8)

#define LPAIF_DMACTL_AUDIO_INTF_MASK		(0xF0)
#define LPAIF_DMACTL_AUDIO_INTF_NONE		(0 << 4)
#define LPAIF_DMACTL_AUDIO_INTF_CODEC		(1 << 4)
#define LPAIF_DMACTL_AUDIO_INTF_PCM		(2 << 4)
#define LPAIF_DMACTL_AUDIO_INTF_SEC_I2S		(3 << 4)
#define LPAIF_DMACTL_AUDIO_INTF_MI2S		(4 << 4)
#define LPAIF_DMACTL_AUDIO_INTF_HDMI		(5 << 4)
#define LPAIF_DMACTL_AUDIO_INTF_MIXOUT		(6 << 4)
#define LPAIF_DMACTL_AUDIO_INTF_LB1		(7 << 4)
#define LPAIF_DMACTL_AUDIO_INTF_LB2		(8 << 4)

#define LPAIF_DMACTL_FIFO_WM_1			(0 << 1)
#define LPAIF_DMACTL_FIFO_WM_2			(1 << 1)
#define LPAIF_DMACTL_FIFO_WM_3			(2 << 1)
#define LPAIF_DMACTL_FIFO_WM_4			(3 << 1)
#define LPAIF_DMACTL_FIFO_WM_5			(4 << 1)
#define LPAIF_DMACTL_FIFO_WM_6			(5 << 1)
#define LPAIF_DMACTL_FIFO_WM_7			(6 << 1)
#define LPAIF_DMACTL_FIFO_WM_8			(7 << 1)

#define LPAIF_DMACTL_ENABLE			(1 << 0)

enum lpaif_dma_intf_wr_ch {
	LPAIF_MIN_DMA_WR_CH	= 5,
	LPAIF_PCM0_DMA_WR_CH	= 5,
	LPAIF_PCM1_DMA_WR_CH	= 6,
	LPAIF_MI2S_DMA_WR_CH	= 6,
	LPAIF_MAX_DMA_WR_CH	= 8,
};

enum lpaif_dma_intf_rd_ch {
	LPAIF_MIN_DMA_RD_CH	= 0,
	LPAIF_MI2S_DMA_RD_CH	= 0,
	LPAIF_PCM0_DMA_RD_CH	= 1,
	LPAIF_PCM1_DMA_RD_CH	= 2,
	LPAIF_MAX_DMA_RD_CH	= 4,
};

struct lpaif_dai_dma_params {
	u8 *buffer;
	uint32_t src_start;
	uint32_t bus_id;
	int buffer_size;
	int period_size;
	int channels;
};

void lpaif_cfg_i2s_playback(uint8_t enable, uint32_t mode, uint32_t off);
int lpaif_cfg_mi2s_hwparams_bit_width(uint32_t bit_width, uint32_t off);
int lpaif_cfg_mi2s_playback_hwparams_channels(uint32_t channels,
		uint32_t off, uint32_t bit_width);
int lpaif_cfg_dma(uint32_t dma_ch, struct lpaif_dai_dma_params *params,
		uint32_t bit_width, bool enable_intr);
int lpaif_dai_stop(uint32_t dma_ch);
uint8_t lpaif_dma_stop(uint8_t dma_ch);
void lpaif_register_dma_irq_handler(int dma_ch,
		irqreturn_t (*callback)(int intr_src, void *private_data),
		void *private_data);
void lpaif_unregister_dma_irq_handler(int dma_ch);
#endif /* _LPASS_LPAIF_H */
