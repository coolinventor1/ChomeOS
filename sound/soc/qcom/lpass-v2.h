/* SPDX-License-Identifier: GPL-2.0-only */
// Copyright (c) 2020, The Linux Foundation. All rights reserved.


#ifndef _LPASS_V2_H_
#define _LPASS_V2_H_

#define MI2S_PRIMARY 0
#define MI2S_SECONDARY 1

#define LPASS_MAX_DMA_CHANNELS 3

#define LPASS_MCLK0	0
struct lpass_drvdata {

	/* Map LPASS Core memory */
	void __iomem *lpaif;
	struct regmap *lpaif_map;

	void __iomem *lpass_cc;
	struct regmap *lpass_cc_map;

	/* interrupts from the low-power audio interface (LPAIF) */
	int lpaif_irq;

	/* used it for handling interrupt per dma channel */
	struct snd_pcm_substream *substream[LPASS_MAX_DMA_CHANNELS];
};

int qcom_lpass_platform_register(struct platform_device *pdev);
int qcom_lpass_cpu_probe(struct platform_device *pdev);
int qcom_lpass_cpu_remove(struct platform_device *pdev);

#define LPAIF_DMACTL_ENABLE_MASK	0x1
#define LPAIF_DMACTL_ENABLE_SHIFT	0
#define LPAIF_DMACTL_ENABLE_OFF		(0 << LPAIF_DMACTL_ENABLE_SHIFT)
#define LPAIF_DMACTL_ENABLE_ON		(1 << LPAIF_DMACTL_ENABLE_SHIFT)

#define LPAIF_IRQ_BITSTRIDE		3

#define LPAIF_IRQ_PER(chan)		(1 << (LPAIF_IRQ_BITSTRIDE * (chan)))
#define LPAIF_IRQ_XRUN(chan)		(2 << (LPAIF_IRQ_BITSTRIDE * (chan)))
#define LPAIF_IRQ_ERR(chan)		(4 << (LPAIF_IRQ_BITSTRIDE * (chan)))

#define LPAIF_IRQ_ALL(chan)		(7 << (LPAIF_IRQ_BITSTRIDE * (chan)))


#endif
