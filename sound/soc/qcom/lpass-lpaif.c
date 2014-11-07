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

#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/dma-mapping.h>
#include <linux/clk.h>
#include <sound/soc.h>
#include "lpass-pcm.h"
#include "lpass-lpaif.h"

#define DRV_NAME "lpass-lpaif"

struct lpaif_dai_baseinfo {
	void __iomem *base;
};

struct lpaif_dai_drv {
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

static struct lpaif_dai_baseinfo lpaif_dai_info;
static struct lpaif_dai_drv *lpaif_dai[MAX_LPAIF_CHANNELS];
static spinlock_t lpaif_lock;
static struct resource *lpaif_irq;

static int lpaif_pcm_int_enable(uint8_t dma_ch)
{
	uint32_t intr_val;
	uint32_t status_val;
	unsigned long flags;

	if (dma_ch >= MAX_LPAIF_CHANNELS) {
		pr_err("%s: invalid DMA channel given\n", __func__);
		return -EINVAL;
	}

	spin_lock_irqsave(&lpaif_lock, flags);

	/* clear status before enabling interrupt */
	status_val = readl(lpaif_dai_info.base + LPAIF_IRQ_CLEAR(0));
	status_val = status_val | PER_CH(dma_ch);
	writel(status_val, lpaif_dai_info.base + LPAIF_IRQ_CLEAR(0));

	intr_val = readl(lpaif_dai_info.base + LPAIF_IRQ_EN(0));
	intr_val = intr_val | PER_CH(dma_ch);
	writel(intr_val, lpaif_dai_info.base + LPAIF_IRQ_EN(0));

	spin_unlock_irqrestore(&lpaif_lock, flags);

	return 0;
}

static int lpaif_pcm_int_disable(uint8_t dma_ch)
{
	uint32_t intr_val;
	unsigned long flags;

	if (dma_ch >= MAX_LPAIF_CHANNELS) {
		pr_err("%s: invalid DMA channel given\n", __func__);
		return -EINVAL;
	}

	spin_lock_irqsave(&lpaif_lock, flags);

	intr_val = readl(lpaif_dai_info.base + LPAIF_IRQ_EN(0));
	intr_val = intr_val & ~PER_CH(dma_ch);
	writel(intr_val, lpaif_dai_info.base + LPAIF_IRQ_EN(0));

	spin_unlock_irqrestore(&lpaif_lock, flags);

	return 0;
}

void lpaif_cfg_i2s_playback(uint8_t enable, uint32_t mode, uint32_t off)
{
	uint32_t cfg;
	unsigned long flags;

	spin_lock_irqsave(&lpaif_lock, flags);

	cfg = readl(lpaif_dai_info.base + LPAIF_MI2S_CTL_OFFSET(off));

	if (enable)
		cfg |= LPA_IF_SPK_EN;
	else
		cfg = cfg & (~(LPA_IF_SPK_EN));

	cfg |= (mode << LPA_IF_SPK_MODE);
	cfg = cfg & ~LPA_IF_WS;

	writel(cfg, lpaif_dai_info.base + LPAIF_MI2S_CTL_OFFSET(off));

	spin_unlock_irqrestore(&lpaif_lock, flags);
}
EXPORT_SYMBOL_GPL(lpaif_cfg_i2s_playback);

int lpaif_cfg_mi2s_hwparams_bit_width(uint32_t bit_width, uint32_t off)
{
	int ret = 0;
	uint32_t cfg;
	unsigned long flags;

	spin_lock_irqsave(&lpaif_lock, flags);

	cfg = readl(lpaif_dai_info.base + LPAIF_MI2S_CTL_OFFSET(off));
	cfg &= ~(LPA_IF_BIT_MASK);

	switch (bit_width) {
	case SNDRV_PCM_FORMAT_S16:
		cfg |= LPA_IF_BIT_RATE16;
		break;
	case SNDRV_PCM_FORMAT_S24:
		cfg |= LPA_IF_BIT_RATE24;
		break;
	case SNDRV_PCM_FORMAT_S32:
		cfg |= LPA_IF_BIT_RATE32;
		break;
	default:
		pr_err("%s: invalid bitwidth given\n", __func__);
		ret = -EINVAL;
		break;
	}

	if (!ret)
		writel(cfg, lpaif_dai_info.base + LPAIF_MI2S_CTL_OFFSET(off));

	spin_unlock_irqrestore(&lpaif_lock, flags);

	return ret;
}
EXPORT_SYMBOL_GPL(lpaif_cfg_mi2s_hwparams_bit_width);

int lpaif_cfg_mi2s_playback_hwparams_channels(uint32_t channels, uint32_t off,
						uint32_t bit_width)
{
	int ret = 0;
	uint32_t cfg;
	unsigned long flags;

	spin_lock_irqsave(&lpaif_lock, flags);

	cfg = readl(lpaif_dai_info.base + LPAIF_MI2S_CTL_OFFSET(off));
	cfg &= ~(LPA_IF_SPK_MODE_MASK);

	switch (channels) {
	case LPASS_CHANNELS_2:
		cfg |= LPA_IF_SPK_MODE_SD0;
		break;
	case LPASS_CHANNELS_4:
		cfg |= LPA_IF_SPK_MODE_QUAD01;
		break;
	case LPASS_CHANNELS_6:
		cfg |= LPA_IF_SPK_MODE_6CH;
		break;
	case LPASS_CHANNELS_8:
		cfg |= LPA_IF_SPK_MODE_8CH;
		break;
	default:
		pr_err("%s: invalid channels given\n", __func__);
		ret = -EINVAL;
		break;
	}

	if (!ret)
		writel(cfg, lpaif_dai_info.base + LPAIF_MI2S_CTL_OFFSET(off));

	spin_unlock_irqrestore(&lpaif_lock, flags);

	return ret;
}
EXPORT_SYMBOL_GPL(lpaif_cfg_mi2s_playback_hwparams_channels);

static int lpaif_dai_config_dma(uint32_t dma_ch)
{
	if (dma_ch >= MAX_LPAIF_CHANNELS) {
		pr_err("%s: invalid DMA channel given\n", __func__);
		return -EINVAL;
	}

	writel(lpaif_dai[dma_ch]->buffer_phys,
			lpaif_dai_info.base + LPAIF_DMA_BASE(dma_ch));
	writel(((lpaif_dai[dma_ch]->buffer_len >> 2) - 1),
			lpaif_dai_info.base + LPAIF_DMA_BUFF_LEN(dma_ch));
	writel(((lpaif_dai[dma_ch]->period_len >> 2) - 1),
			lpaif_dai_info.base + LPAIF_DMA_PER_LEN(dma_ch));

	return 0;
}

static int lpaif_dai_cfg_dma_ch(uint32_t dma_ch, uint32_t channels,
							uint32_t bit_width)
{
	int ret = 0;
	uint32_t cfg;
	unsigned long flags;

	if (dma_ch >= MAX_LPAIF_CHANNELS) {
		pr_err("%s: invalid DMA channel given\n", __func__);
		return -EINVAL;
	}

	spin_lock_irqsave(&lpaif_lock, flags);

	cfg = readl(lpaif_dai_info.base + LPAIF_DMA_CTL(dma_ch));

	if ((dma_ch == PCM0_DMA_WR_CH) || (dma_ch == PCM0_DMA_RD_CH)) {
		cfg &= LPA_IF_DMACTL_AUDIO_INTF_MASK;
		cfg |= LPA_IF_DMACTL_AUDIO_INTF_PCM;
	} else if ((dma_ch == MI2S_DMA_RD_CH) || (dma_ch == MI2S_DMA_WR_CH)) {
		cfg |= LPA_IF_DMACTL_AUDIO_INTF_MI2S;
		cfg &= ~(LPA_IF_DMACTL_WPSCNT_MASK);

		if ((LPASS_BITWIDTH_16 == bit_width) &&
				(LPASS_CHANNELS_2 == channels)) {
			cfg |= LPA_IF_DMACTL_WPSCNT_MONO;
		} else if (((LPASS_BITWIDTH_16 == bit_width) &&
				(LPASS_CHANNELS_4 == channels)) ||
				(((LPASS_BITWIDTH_24 == bit_width) ||
				(LPASS_BITWIDTH_32 == bit_width)) &&
				(LPASS_CHANNELS_2 == channels))) {
			cfg |= LPA_IF_DMACTL_WPSCNT_STEREO;
		} else if ((LPASS_BITWIDTH_16 == bit_width) &&
				(LPASS_CHANNELS_6 == channels)) {
			cfg |= LPA_IF_DMACTL_WPSCNT_3CH;
		} else if (((LPASS_BITWIDTH_16 == bit_width) &&
				(LPASS_CHANNELS_8 == channels)) ||
				(((LPASS_BITWIDTH_32 == bit_width) ||
				(LPASS_BITWIDTH_24 == bit_width)) &&
				(LPASS_CHANNELS_4 == channels))) {
			cfg |= LPA_IF_DMACTL_WPSCNT_4CH;
		} else if (((LPASS_BITWIDTH_24 == bit_width) ||
				(LPASS_BITWIDTH_32 == bit_width)) &&
				(LPASS_CHANNELS_6 == channels)) {
			cfg |= LPA_IF_DMACTL_WPSCNT_6CH;
		} else if	(((LPASS_BITWIDTH_24 == bit_width) ||
				(LPASS_BITWIDTH_32 == bit_width)) &&
				(LPASS_CHANNELS_8 == channels)) {
			cfg |= LPA_IF_DMACTL_WPSCNT_8CH;
		} else {
			pr_err("%s: invalid PCM config given\n", __func__);
			ret = -EINVAL;
		}
	}

	if (!ret)
		writel(cfg, lpaif_dai_info.base + LPAIF_DMA_CTL(dma_ch));

	spin_unlock_irqrestore(&lpaif_lock, flags);
	return ret;
}

int lpaif_cfg_dma(uint32_t dma_ch, struct lpaif_dai_dma_params *params,
		uint32_t bit_width, bool enable_intr)
{
	int ret;
	uint32_t cfg;

	lpaif_dai[dma_ch]->buffer = params->buffer;
	lpaif_dai[dma_ch]->buffer_phys = params->src_start;
	lpaif_dai[dma_ch]->channels = params->channels;
	lpaif_dai[dma_ch]->buffer_len = params->buffer_size;
	lpaif_dai[dma_ch]->period_len = params->period_size;

	ret = lpaif_dai_config_dma(dma_ch);
	if (ret) {
		pr_err("%s: error configuring DMA block\n", __func__);
		return ret;
	}

	if (enable_intr)
		lpaif_pcm_int_enable(dma_ch);

	ret = lpaif_dai_cfg_dma_ch(dma_ch, params->channels, bit_width);
	if (ret) {
		pr_err("%s: error configuring DMA channel\n", __func__);
		lpaif_pcm_int_disable(dma_ch);
		return ret;
	}

	cfg = readl(lpaif_dai_info.base + LPAIF_DMA_CTL(dma_ch));
	cfg |= (LPA_IF_DMACTL_FIFO_WM_8 |
			LPA_IF_DMACTL_BURST_EN);
	writel(cfg, lpaif_dai_info.base + LPAIF_DMA_CTL(dma_ch));

	cfg = readl(lpaif_dai_info.base + LPAIF_DMA_CTL(dma_ch));
	cfg |= LPA_IF_DMACTL_ENABLE;
	writel(cfg, lpaif_dai_info.base + LPAIF_DMA_CTL(dma_ch));

	return 0;
}
EXPORT_SYMBOL_GPL(lpaif_cfg_dma);

int lpaif_dai_stop(uint32_t dma_ch)
{
	writel(0x0, lpaif_dai_info.base + LPAIF_DMA_CTL(dma_ch));
	return 0;
}
EXPORT_SYMBOL_GPL(lpaif_dai_stop);

uint8_t lpaif_dma_stop(uint8_t dma_ch)
{
	uint32_t cfg;

	cfg = readl(lpaif_dai_info.base + LPAIF_DMA_CTL(dma_ch));
	cfg &= ~(LPA_IF_DMACTL_ENABLE);
	writel(cfg, lpaif_dai_info.base + LPAIF_DMA_CTL(dma_ch));
	return 0;
}
EXPORT_SYMBOL_GPL(lpaif_dma_stop);

void lpaif_register_dma_irq_handler(int dma_ch,
	irqreturn_t (*callback)(int intrsrc, void *private_data),
	void *private_data)
{
	lpaif_dai[dma_ch]->callback = callback;
	lpaif_dai[dma_ch]->private_data = private_data;
}
EXPORT_SYMBOL_GPL(lpaif_register_dma_irq_handler);

void lpaif_unregister_dma_irq_handler(int dma_ch)
{
	lpaif_dai[dma_ch]->callback = NULL;
	lpaif_dai[dma_ch]->private_data = NULL;
}
EXPORT_SYMBOL_GPL(lpaif_unregister_dma_irq_handler);

/*
 * Logic to find the dma channel from interrupt.
 * In total we have 9 channels, each channel records the transcation
 * status. Either one of ths 3 status will be recorded per transcation
 * (PER_CH,UNDER_RUN,OVER_RUN)
 */
static int lpaif_dai_find_dma_channel(uint32_t intrsrc)
{
	uint32_t dma_channel = 0;

	while (dma_channel < MAX_LPAIF_CHANNELS) {
		if (intrsrc & PER_CH(dma_channel))
			return dma_channel;

		dma_channel++;
	}

	return -1;
}

/* ISR for handling LPA_IF interrupts  */
static irqreturn_t lpaif_dai_irq_handler(int irq, void *data)
{
	unsigned long flag;
	uint32_t intrsrc;
	uint32_t dma_ch;
	irqreturn_t ret = IRQ_NONE;

	spin_lock_irqsave(&lpaif_lock, flag);
	intrsrc = readl(lpaif_dai_info.base + LPAIF_IRQ_STAT(0));
	writel(intrsrc, lpaif_dai_info.base + LPAIF_IRQ_CLEAR(0));
	spin_unlock_irqrestore(&lpaif_lock, flag);

	while (intrsrc) {
		dma_ch = lpaif_dai_find_dma_channel(intrsrc);
		if (dma_ch != -1) {
			if (lpaif_dai[dma_ch]->callback) {

				ret = lpaif_dai[dma_ch]->callback(intrsrc,
					lpaif_dai[dma_ch]->private_data);
			}
			intrsrc &= ~PER_CH(dma_ch);
		} else {
			pr_err("%s: error getting channel\n", __func__);
			break;
		}
	}
	return ret;
}

static void lpaif_dai_ch_free(void)
{
	int i;
	for (i = 0; i < MAX_LPAIF_CHANNELS; i++)
		kfree(lpaif_dai[i]);
}

static int lpaif_dai_probe(struct platform_device *pdev)
{
	uint8_t i;
	int32_t rc;
	struct resource *lpa_res;
	struct device *lpaif_device;

	lpaif_device = &pdev->dev;

	lpa_res = platform_get_resource_byname(pdev, IORESOURCE_MEM,
			"lpass-lpaif");
	if (!lpa_res) {
		dev_err(&pdev->dev, "%s: error getting resource\n", __func__);
		return -ENODEV;
	}
	lpaif_dai_info.base = ioremap(lpa_res->start,
			(lpa_res->end - lpa_res->start));
	if (!lpaif_dai_info.base) {
		dev_err(&pdev->dev, "%s: error remapping resource\n",
				__func__);
		return -ENOMEM;
	}

	lpaif_irq = platform_get_resource_byname(
			pdev, IORESOURCE_IRQ, "lpass-lpaif-irq");
	if (!lpaif_irq) {
		dev_err(&pdev->dev, "%s: failed get irq res\n", __func__);
		rc = -ENODEV;
		goto error;
	}

	rc = request_irq(lpaif_irq->start, lpaif_dai_irq_handler,
			IRQF_TRIGGER_RISING, "lpass-lpaif-intr", NULL);

	if (rc < 0) {
		dev_err(&pdev->dev, "%s: irq resource request failed\n",
				__func__);
		goto error;
	}

	/*
	 * Allocating memory for all the LPA_IF DMA channels
	 */
	for (i = 0; i < MAX_LPAIF_CHANNELS; i++) {
		lpaif_dai[i] = kzalloc(sizeof(struct lpaif_dai_drv),
				GFP_KERNEL);
		if (!lpaif_dai[i]) {
			dev_err(&pdev->dev, "%s: ch allocation failed\n",
					__func__);
			rc = -ENOMEM;
			goto error_irq;
		}
	}
	spin_lock_init(&lpaif_lock);
	return 0;

error_irq:
	free_irq(lpaif_irq->start, NULL);
	lpaif_dai_ch_free();
error:
	iounmap(lpaif_dai_info.base);
	return rc;
}

static int lpaif_dai_remove(struct platform_device *pdev)
{
	free_irq(lpaif_irq->start, NULL);
	iounmap(lpaif_dai_info.base);
	lpaif_dai_ch_free();
	return 0;
}

static const struct of_device_id lpaif_dai_dt_match[] = {
	{.compatible = "qcom,lpass-lpaif"},
	{}
};

static struct platform_driver lpass_lpaif_driver = {
	.probe = lpaif_dai_probe,
	.remove = lpaif_dai_remove,
	.driver = {
		.name = DRV_NAME,
		.owner = THIS_MODULE,
		.of_match_table = lpaif_dai_dt_match,
		},
};
module_platform_driver(lpass_lpaif_driver);

MODULE_DESCRIPTION("QCOM LPASS LPAIF Driver");
MODULE_LICENSE("GPL v2");
MODULE_ALIAS("platform:" DRV_NAME);
MODULE_DEVICE_TABLE(of, lpaif_dai_dt_match);
