/* Copyright (c) 2010-2011,2013-2014 The Linux Foundation. All rights reserved.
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

#define LPAIF_BANK_OFFSET		0x1000

/* Audio DMA registers for DMA channel confuguration */
#define DMA_CH_CTL_BASE			0x6000
#define DMA_CH_INDEX(ch)		(LPAIF_BANK_OFFSET * ch)

#define DMA_CTRL_ADDR(ch, addr)		(DMA_CH_CTL_BASE \
					+ (DMA_CH_INDEX(ch) + addr))

#define LPAIF_DMA_CTL(x)		DMA_CTRL_ADDR(x, 0x00)
	#define BURST_EN		(1 << 11)
	#define WPSCNT_ONE		(0 << 8)
	#define WPSCNT_TWO		(1 << 8)
	#define WPSCNT_THREE		(2 << 8)
	#define WPSCNT_FOUR		(3 << 8)
	#define WPSCNT_SIX		(5 << 8)
	#define WPSCNT_EIGHT		(7 << 8)
	#define AUDIO_INTF_NONE		(0 << 4)
	#define AUDIO_INTF_CODEC	(1 << 4)
	#define AUDIO_INTF_PCM		(2 << 4)
	#define AUDIO_INTF_SEC_I2S	(3 << 4)
	#define AUDIO_INTF_MI2S		(4 << 4)
	#define AUDIO_INTF_HDMI		(5 << 4)
	#define AUDIO_INTF_MIXOUT	(6 << 4)
	#define AUDIO_INTF_LOOPBACK1	(7 << 4)
	#define AUDIO_INTF_LOOPBACK2    (8 << 4)
	#define FIFO_WATERMRK(x)	((x & 0x7) << 1)
	#define ENABLE			(1 << 0)

#define LPAIF_DMA_BASE(x)		DMA_CTRL_ADDR(x, 0x04)
	#define BASE_ADDR		(0xFFFFFFFF << 4)

#define	LPAIF_DMA_BUFF_LEN(x)		DMA_CTRL_ADDR(x, 0x08)
#define LPAIF_DMA_CURR_ADDR(x)		DMA_CTRL_ADDR(x, 0x0c)
#define	LPAIF_DMA_PER_LEN(x)		DMA_CTRL_ADDR(x, 0x10)
#define	LPAIF_DMA_PER_CNT(x)		DMA_CTRL_ADDR(x, 0x14)
#define	LPAIF_DMA_FRM(x)		DMA_CTRL_ADDR(x, 0x18)
#define LPAIF_DMA_FRMCLR(x)		DMA_CTRL_ADDR(x, 0x1c)
#define LPAIF_DMA_SET_BUFF_CNT(x)	DMA_CTRL_ADDR(x, 0x20)
#define	LPAIF_DMA_SET_PER_CNT(x)	DMA_CTRL_ADDR(x, 0x24)

#define LPAIF_DMA_PER_CNT_PER_CNT_MASK		0x000FFFFF
#define LPAIF_DMA_PER_CNT_PER_CNT_SHIFT		0
#define LPAIF_DMA_PER_CNT_FIFO_WORDCNT_MASK	0x00F00000
#define LPAIF_DMA_PER_CNT_FIFO_WORDCNT_SHIFT	20

#define MAX_LPAIF_CHANNELS 9

#define LPAIF_PCM(x)		(0x0004 + (0x4 * x))

#define LPA_IF_CODEC_SPK	0x0
#define LPA_IF_CODEC_MIC	0x1
#define LPA_IF_SEC_SPK		0x2
#define LPA_IF_SEC_MIC		0x3
#define LPA_IF_MI2S		0x4

#define LPA_IF_LB		(1 << 15)
#define LPA_IF_SPK_EN		(1 << 14)

#define LPA_IF_SPK_MODE_MASK	0x3C00
#define LPA_IF_SPK_MODE		10
#define LPA_IF_SPK_MODE_NONE	(0 << 10)
#define LPA_IF_SPK_MODE_SD0	(1 << 10)
#define LPA_IF_SPK_MODE_SD1	(2 << 10)
#define LPA_IF_SPK_MODE_SD2	(3 << 10)
#define LPA_IF_SPK_MODE_SD3	(4 << 10)
#define LPA_IF_SPK_MODE_QUAD01	(5 << 10)
#define LPA_IF_SPK_MODE_QUAD23	(6 << 10)
#define LPA_IF_SPK_MODE_6CH	(7 << 10)
#define LPA_IF_SPK_MODE_8CH	(8 << 10)


#define LPA_IF_SPK_MONO		(1 << 9)
#define LPA_IF_MIC_EN		(1 << 8)
#define LPA_IF_MIC_MODE_MASK	0xf0
#define LPA_IF_MIC_MODE_NONE	(0 << 4)
#define LPA_IF_MIC_MODE_SD0	(1 << 4)
#define LPA_IF_MIC_MODE_SD1	(2 << 4)
#define LPA_IF_MIC_MODE_SD2	(3 << 4)
#define LPA_IF_MIC_MODE_SD3	(4 << 4)
#define LPA_IF_MIC_MODE_QD01	(5 << 4)
#define LPA_IF_MIC_MODE_QD23	(6 << 4)
#define LPA_IF_MIC_MODE_6CH	(7 << 4)
#define LPA_IF_MIC_MODE_8CH	(8 << 4)
#define LPA_IF_MIC_MODE_MONO	(1 << 3)

#define LPA_IF_WS		(1 << 2)

#define LPA_IF_BIT_MASK		(0x3)
#define LPA_IF_BIT_RATE16	(0 << 0)
#define LPA_IF_BIT_RATE24	(1 << 0)
#define LPA_IF_BIT_RATE32	(2 << 0)


/* LPA_IF_INTERRUPT_CTRL */

#define DMA_IRQ_BASE			0x3000
#define DMA_IRQ_INDEX(x)		(LPAIF_BANK_OFFSET * x)
#define DMA_IRQ_ADDR(irq, addr)		(DMA_IRQ_BASE  \
						+ DMA_IRQ_INDEX(irq) + addr)

#define LPAIF_IRQ_EN(x)			DMA_IRQ_ADDR(x, 0x00)
#define LPAIF_IRQ_STAT(x)		DMA_IRQ_ADDR(x, 0x04)
#define LPAIF_IRQ_RAW_STAT(x)		DMA_IRQ_ADDR(x, 0x08)
#define LPAIF_IRQ_CLEAR(x)		DMA_IRQ_ADDR(x, 0x0c)
#define LPAIF_IRQ_FORCE(x)		DMA_IRQ_ADDR(x, 0x10)
#define PER_CH(x)			(1 << (3 * x))
#define UNDER_CH(x)			(2 << (3 * x))
#define ERR_CH(x)			(4 << (3 * x))

#define LPA_IF_FRAME_REF	(1 << 27)
#define LPA_IF_ERR_CH8		(1 << 26)
#define LPA_IF_OVR_CH8		(1 << 25)
#define LPA_IF_PER_CH8		(1 << 24)
#define LPA_IF_ERR_CH7		(1 << 23)
#define LPA_IF_OVR_CH7		(1 << 22)
#define LPA_IF_PER_CH7		(1 << 21)
#define LPA_IF_ERR_CH6		(1 << 20)
#define LPA_IF_OVR_CH6		(1 << 19)
#define LPA_IF_PER_CH6		(1 << 18)
#define LPA_IF_ERR_CH5		(1 << 17)
#define LPA_IF_OVR_CH5		(1 << 16)
#define LPA_IF_PER_CH5		(1 << 15)
#define LPA_IF_ERR_CH4		(1 << 14)
#define LPA_IF_UNDR_CH4		(1 << 13)
#define LPA_IF_PER_CH4		(1 << 12)
#define LPA_IF_ERR_CH3		(1 << 11)
#define LPA_IF_UNDR_CH3		(1 << 10)
#define LPA_IF_PER_CH3		(1 << 9)
#define LPA_IF_ERR_CH2		(1 << 8)
#define LPA_IF_UNDR_CH2		(1 << 7)
#define LPA_IF_PER_CH2		(1 << 6)
#define LPA_IF_ERR_CH1		(1 << 5)
#define LPA_IF_UNDR_CH1		(1 << 4)
#define LPA_IF_PER_CH1		(1 << 3)
#define LPA_IF_ERR_CH0		(1 << 2)
#define LPA_IF_UNDR_CH0		(1 << 1)
#define LPA_IF_PER_CH0		(1 << 0)

/* DMA CTRL */
#define LPA_IF_DMACTL_CH0	0x28107000
#define LPA_IF_DMACTL_CH1	0x28108000
#define LPA_IF_DMACTL_CH2	0x28109000
#define LPA_IF_DMACTL_CH3	0x2810a000
#define LPA_IF_DMACTL_CH4	0x2810b000
#define LPA_IF_DMACTL_CH5	0x2810c000
#define LPA_IF_DMACTL_CH6	0x2810d000
#define LPA_IF_DMACTL_CH7	0x2810e000
#define LPA_IF_DMACTL_CH8	0x2810f000

#define LPA_IF_DMACTL(x)		(0x6000 + (0x1000*x))
#define LPAIF_MI2S_CTL_OFFSET(x)	(0x0010 + (0x4 * x))

#define LPA_IF_DMACTL_BURST_EN			(1 << 11)
#define LPA_IF_DMACTL_WPSCNT_MASK		(0x700)
#define LPA_IF_DMACTL_WPSCNT_MONO		(0 << 8)
#define LPA_IF_DMACTL_WPSCNT_STEREO		(1 << 8)
#define LPA_IF_DMACTL_WPSCNT_STEREO_2CH		(0 << 8)
#define LPA_IF_DMACTL_WPSCNT_3CH		(2 << 8)
#define LPA_IF_DMACTL_WPSCNT_4CH		(3 << 8)
#define LPA_IF_DMACTL_WPSCNT_5CH		(4 << 8)
#define LPA_IF_DMACTL_WPSCNT_6CH		(5 << 8)
#define LPA_IF_DMACTL_WPSCNT_7CH		(6 << 8)
#define LPA_IF_DMACTL_WPSCNT_8CH		(7 << 8)

#define LPA_IF_DMACTL_AUDIO_INTF_MASK		(0xF0)
#define LPA_IF_DMACTL_AUDIO_INTF_NONE		(0 << 4)
#define LPA_IF_DMACTL_AUDIO_INTF_CODEC		(1 << 4)
#define LPA_IF_DMACTL_AUDIO_INTF_PCM		(2 << 4)
#define LPA_IF_DMACTL_AUDIO_INTF_SEC_I2S	(3 << 4)
#define LPA_IF_DMACTL_AUDIO_INTF_MI2S		(4 << 4)
#define LPA_IF_DMACTL_AUDIO_INTF_HDMI		(5 << 4)
#define LPA_IF_DMACTL_AUDIO_INTF_MIXOUT		(6 << 4)
#define LPA_IF_DMACTL_AUDIO_INTF_LB1		(7 << 4)
#define LPA_IF_DMACTL_AUDIO_INTF_LB2		(8 << 4)

#define LPA_IF_DMACTL_FIFO_WM_1			(0 << 1)
#define LPA_IF_DMACTL_FIFO_WM_2			(1 << 1)
#define LPA_IF_DMACTL_FIFO_WM_3			(2 << 1)
#define LPA_IF_DMACTL_FIFO_WM_4			(3 << 1)
#define LPA_IF_DMACTL_FIFO_WM_5			(4 << 1)
#define LPA_IF_DMACTL_FIFO_WM_6			(5 << 1)
#define LPA_IF_DMACTL_FIFO_WM_7			(6 << 1)
#define LPA_IF_DMACTL_FIFO_WM_8			(7 << 1)

#define LPA_IF_DMACTL_ENABLE			(1 << 0)

#define LPA_IF_DMA_BASE_ADDR(x)			(0x6004 + (1000 * x))
#define LPA_IF_DMA_BUFF_LEN(x)			(0x6008 + (1000 * x))
#define LPA_IF_DMA_CURR_ADDR(x)			(0x600c + (1000 * x))
#define LPA_IF_DMA_PER_LEN(x)			(0x6010 + (1000 * x))
#define LPA_IF_DMA_PER_CNT(x)			(0x6014 + (1000 * x))
#define LPA_IF_DMA_FRM(x)			(0x6018 + (1000 * x))

#define DMA_DONE		0x0
#define DMA_ERR			1

/*
 * LPASS CLK specific, temporary, we need to put this
 * in a separate LPASS specific clock header file
 */
#define LCC_PCM_NS_ARES		(1 << 13)
#define LPAIF_PCM_ASSERT	(1)
#define LPAIF_PCM_DEASSERT	(0)

enum dma_intf_wr_ch {
	MIN_DMA_WR_CH	= 5,
	PCM0_DMA_WR_CH	= 5,
	PCM1_DMA_WR_CH	= 6,
	MI2S_DMA_WR_CH	= 6,
	MAX_DMA_WR_CH	= 8,
};

enum dma_intf_rd_ch {
	MIN_DMA_RD_CH	= 0,
	MI2S_DMA_RD_CH	= 0,
	PCM0_DMA_RD_CH	= 1,
	PCM1_DMA_RD_CH	= 2,
	MAX_DMA_RD_CH	= 4,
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
