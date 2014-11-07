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

#ifndef IPQ_LPA_IF_H
#define IPQ_LPA_IF_H

#define BANK_OFFSET			0x1000

#define LPAIF_I2S_CTL_OFFSET(x)		(0x0004 + (0x4 * x))
	#define I2S_LOOPBACK		(1 << 15)
	#define SPK_EN_DISABLE		(0 << 14)
	#define SPK_EN_ENABLE		(1 << 14)
	#define SPK_MODE_NONE		(0 << 10)
	#define SPK_MODE_SD0		(1 << 10)
	#define SPK_MODE_SD1		(2 << 10)
	#define SPK_MODE_SD2		(3 << 10)
	#define SPK_MODE_SD3		(4 << 10)
	#define SPK_MODE_QUAD01		(5 << 10)
	#define SPK_MODE_QUAD23		(6 << 10)
	#define SPK_MODE_6CH		(7 << 10)
	#define SPK_MODE_8CH		(8 << 10)
	#define	SPK_MONO_STEREO		(0 << 9)
	#define	SPK_MONO_MONO		(1 << 9)
	#define MIC_EN_DISABLE		(0 << 8)
	#define MIC_EN_ENABLE		(1 << 8)
	#define MIC_MODE_NONE		(0 << 4)
	#define MIC_MODE_SD0		(1 << 4)
	#define MIC_MODE_SD1		(2 << 4)
	#define MIC_MODE_SD2		(3 << 4)
	#define MIC_MODE_SD3		(4 << 4)
	#define MIC_MODE_QUAD01		(5 << 4)
	#define MIC_MODE_QUAD23		(6 << 4)
	#define MIC_MODE_6CH		(7 << 4)
	#define MIC_MODE_8CH		(8 << 4)
	#define	MIC_MONO_STEREO		(0 << 3)
	#define	MIC_MONO_MONO		(1 << 3)
	#define WS_SRC_INT		(0 << 2)
	#define WS_SRC_EXT		(1 << 2)
	#define BIT_WIDTH_16		(0 << 0)
	#define BIT_WIDTH_24		(1 << 0)
	#define BIT_WIDTH_32		(2 << 0)

#define LPAIF_DMIC_CTL			0x0018
	#define DMIC_EN_DISABLE		(0 << 4)
	#define DMIC_EN_ENABLE		(1 << 4)
	#define DMIC_MODE_NONE		(0 << 1)
	#define DMIC_MODE_LEFT0		(1 << 1)
	#define DMIC_MODE_RIGHT0	(2 << 1)
	#define DMIC_MODE_LEFT1		(3 << 1)
	#define DMIC_MODE_RIGHT1	(4 << 1)
	#define DMIC_MODE_STEREO0	(5 << 1)
	#define DMIC_MODE_STEREO1	(6 << 1)
	#define DMIC_MODE_QUAD		(7 << 1)
	#define BIT_WIDTH_DMIC_16	(0 << 0)
	#define BIT_WIDTH_DMIC_20	(1 << 0)

#define LPAIF_DMIC_VOL_CTL(x)		(0x001c + (0x4 * x))
	#define UPDATE_STATUS_COMP	(0 << 20)
	#define UPDATE_STATUS_PEND	(1 << 20) /* Timeout or Zero Crossing */
	#define UPDATE_GAIN_NO		(0 << 19)
	#define UPDATE_GAIN_YES		(1 << 19)
	#define TX_HPF_BP_DC_BLOCK	(0 << 18)
	#define TX_HPF_BP_BYPASS_DC_BLOCK	(1 << 18)
	#define DMIC_GAIN_BP_GAIN	(0 << 17)
	#define DMIC_GAIN_BP_BYPASS_GAIN	(1 << 17)
	#define MUTE_EN_NORMAL		(0 << 16)
	#define MUTE_EN_MUTE		(1 << 16)
	#define TIMEOUT_VAL(x)		(x << 8)
	#define DMIC_GAIN_MUL(x)	(x << 0)

#define LPAIF_SPARE			0x0030

#define LPAIF_WRDMA_LPBK_MIX		0x1000
	#define WRDMA_LPBK_MIX_BLOCK(x)	(0 << (x - 5))
	#define WRDMA_LPBK_MIX_ALLOW(x)	(1 << (x - 5))

#define LPAIF_MIXER_CTL			0x2000
	#define OVR_DETECTED_NO		(0 << 10)
	#define OVR_DETECTED_YES	(1 << 10)
	#define OVR_CLR_NO		(0 << 9)
	#define OVR_CLR_YES		(1 << 9)
	#define SAT_EN_DISABLE		(0 << 8)
	#define SAT_EN_ENABLE		(1 << 8)
	#define MIXER_BIT_WIDTH_8	(0 << 6)
	#define MIXER_BIT_WIDTH_16	(1 << 6)
	#define MIXER_BIT_WIDTH_24	(2 << 6)
	#define MIXER_BIT_WIDTH_32	(3 << 6)
	#define PORT1_CH_NONE		(0 << 3)
	#define PORT1_CH_0		(1 << 3)
	#define PORT1_CH_1		(2 << 3)
	#define PORT1_CH_2		(3 << 3)
	#define PORT1_CH_3		(4 << 3)
	#define PORT1_CH_4		(5 << 3)
	#define PORT0_CH_NONE		(0 << 0)
	#define PORT0_CH_0		(1 << 0)
	#define PORT0_CH_1		(2 << 0)
	#define PORT0_CH_2		(3 << 0)
	#define PORT0_CH_3		(4 << 0)
	#define PORT0_CH_4		(5 << 0)

#define DMA_IRQ_BASE			0x3000
#define DMA_IRQ_INDEX(x)		(BANK_OFFSET * x)
#define DMA_IRQ_ADDR(irq, addr)		(DMA_IRQ_BASE  \
					+ DMA_IRQ_INDEX(irq) + addr)

/* Audio Interrupt registers for DMA channel confuguration */
#define LPAIF_IRQ_EN(x)			DMA_IRQ_ADDR(x, 0x00)
#define LPAIF_IRQ_STAT(x)		DMA_IRQ_ADDR(x, 0x04)
#define	LPAIF_IRQ_RAW_STAT(x)		DMA_IRQ_ADDR(x, 0x08)
#define LPAIF_IRQ_CLEAR(x)		DMA_IRQ_ADDR(x, 0x0c)
#define LPAIF_IRQ_FORCE(x)		DMA_IRQ_ADDR(x, 0x10)
	#define PER_CH(x)		(1 << (3 * x))
	#define UNDER_CH(x)		(2 << (3 * x))
	#define ERR_CH(x)		(4 << (3 * x))

/* Audio DMA registers for DMA channel confuguration */
#define DMA_CH_CTL_BASE			0x6000
#define DMA_CH_INDEX(ch)		(BANK_OFFSET * ch)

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

#define BANK_OFFSET			0x1000
#define DMA_IRQ_BASE			0x3000
#define DMA_IRQ_INDEX(x)		(BANK_OFFSET * x)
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

#define __BIT_8		8
#define __BIT_16	16
#define __BIT_24	24
#define __BIT_32	32
#define __BIT_INVAL	-1

#define __BIT_DIV_8	8
#define __BIT_DIV_4	4
#define __BIT_DIV_2	2
#define __BIT_DIV_1	1
#define __BIT_DIV_INVAL	-1

/*
 * LPASS CLK specific, temporary, we need to put this
 * in a separate LPASS specific clock header file
 */
#define LCC_PCM_NS_ARES		(1 << 13)
#define LPAIF_PCM_ASSERT	(1)
#define LPAIF_PCM_DEASSERT	(0)

/* channel assignments */

enum {
	DMA_CH_0 = 0,
	DMA_CH_1,
	DMA_CH_2,
	DMA_CH_3,
	DMA_CH_4,
	DMA_CH_5,
	DMA_CH_6,
	DMA_CH_7,
};

enum mi2s_samp_freq {
	FREQ_8000 = 8000,
	FREQ_11025 = 11025,
	FREQ_16000 = 16000,
	FREQ_22050 = 22050,
	FREQ_32000 = 32000,
	FREQ_44100 = 44100,
	FREQ_48000 = 48000,
	FREQ_64000 = 64000,
	FREQ_88200 = 88200,
	FREQ_96000 = 96000,
	FREQ_176400 = 176400,
	FREQ_192000 = 192000,
};

enum pcm_rates {
	PCM_RATE_8000 = 8000,
	PCM_RATE_16000 = 16000,
};

enum LPA_IF_TPCM_SLOT {
	LPA_IF_TPCM_SLOT0 = 0,
	LPA_IF_TPCM_SLOT1,
	LPA_IF_TPCM_SLOT2,
	LPA_IF_TPCM_SLOT3,
	LPA_IF_TPCM_MAX_SLOT = 4,
};

enum LPA_IF_RPCM_SLOT {
	LPA_IF_RPCM_SLOT0 = 0,
	LPA_IF_RPCM_SLOT1,
	LPA_IF_RPCM_SLOT2,
	LPA_IF_RPCM_SLOT3,
	LPA_IF_RPCM_MAX_SLOT = 4,
};

struct dai_dma_params {
	u8 *buffer;
	uint32_t src_start;
	uint32_t bus_id;
	int buffer_size;
	int period_size;
	int channels;
};

struct ipq_lpaif_dai_baseinfo {
	void __iomem *base;
};

struct mi2s_hw_params {
	uint8_t channels;
	uint32_t freq;
	uint8_t bit_width;
};

struct dai_drv {
	unsigned char *buffer;
	unsigned int buffer_phys;
	int channels;
	irqreturn_t (*callback)(int intrsrc, void *private_data);
	void *private_data;
	int in_use;
	unsigned int buffer_len;
	unsigned int period_len;
	unsigned int master_mode;
};

void ipq_cfg_i2s_playback(uint8_t enable, uint32_t mode, uint32_t off);
void ipq_cfg_i2s_capture(uint8_t enable, uint32_t off);
int ipq_cfg_mi2s_hwparams_bit_width(uint32_t bit_width, uint32_t off);
int ipq_cfg_mi2s_playback_hwparams_channels(uint32_t channels,
				uint32_t off, uint32_t bit_width);
int ipq_cfg_mi2s_capture_hwparams_channels(uint32_t channels,
				uint32_t off, uint32_t bit_width);
int ipq_lpaif_cfg_dma(uint32_t dma_ch, struct dai_dma_params *params,
		uint32_t bit_width, bool enable_intr);
int ipq_lpaif_dai_stop(uint32_t dma_ch);
uint8_t ipq_lpaif_dma_stop(uint8_t dma_ch);
void ipq_lpaif_register_dma_irq_handler(int dma_ch,
	irqreturn_t (*callback)(int intr_src, void *private_data),
	void *private_data);
void ipq_lpaif_unregister_dma_irq_handler(int dma_ch);
#endif /* _IPQ_LPA_IF_H */
