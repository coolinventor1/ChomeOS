/*
 * Copyright (c) 2016 The Linux Foundation. All rights reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
 * ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
 * ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
 * OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 */

#include <linux/dma-mapping.h>
#include <linux/types.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/mm.h>
#include <linux/dmapool.h>
#include <linux/delay.h>
#include <sound/core.h>
#include <sound/soc.h>
#include <sound/pcm_params.h>
#include <asm/bitops.h>

#include "ipq4019-mbox.h"

/* When the mailbox operation is started, the mailbox would get one descriptor
 * for the current data transfer and prefetch one more descriptor. When less
 * than 3 descriptors are configured, then it is possible that before the CPU
 * handles the interrupt, the mailbox could check the pre fetched descriptor
 * and stop the DMA transfer.
 * To handle this, the design is use multiple descriptors, but they would
 * point to the same buffer address. This way  more number of descriptors
 * would satisfy the mbox requirement, and reusing the buffer address would
 * satisfy the upper layer's buffer requirement
 *
 * The value of 5 of repetition times was derived from trial and error testing
 * for minimum number of repetitions that would result in MBOX operations
 * without stopping.
 */
#define MBOX_MIN_DESC_NUM       3
#define MBOX_DESC_REPEAT_NUM    5

enum {
	CHN_DISABLED = 0x00,
	CHN_ENABLED = 0x01, /* from dtsi */
	CHN_STARTED = 0x02, /* dma inited */
	CHN_STATUS_DISABLE = 0xFF,
};

struct ipq4019_mbox_rt_priv *mbox_rtime[ADSS_MBOX_NR_CHANNELS];

int ipq4019_mbox_fifo_reset(int channel_id)
{
	void __iomem *mbox_reg;
	uint32_t index, dir;

	index = ipq4019_convert_id_to_channel(channel_id);
	dir = ipq4019_convert_id_to_dir(channel_id);

	if (!mbox_rtime[index])
		return -ENOMEM;

	mbox_reg = mbox_rtime[index]->mbox_reg_base;

	switch (dir) {
	case PLAYBACK:
		writel(MBOX_FIFO_RESET_TX_INIT,
			 mbox_reg + ADSS_MBOXn_MBOX_FIFO_RESET_REG);
		break;
	case CAPTURE:
		writel(MBOX_FIFO_RESET_RX_INIT,
			 mbox_reg + ADSS_MBOXn_MBOX_FIFO_RESET_REG);
		break;
	}

	return 0;
}
EXPORT_SYMBOL(ipq4019_mbox_fifo_reset);

int ipq4019_mbox_dma_start(int channel_id)
{
	void __iomem *mbox_reg;
	uint32_t index, dir;

	index = ipq4019_convert_id_to_channel(channel_id);
	dir = ipq4019_convert_id_to_dir(channel_id);

	if (!mbox_rtime[index])
		return -ENOMEM;

	mbox_reg = mbox_rtime[index]->mbox_reg_base;

	switch (dir) {
	case PLAYBACK:
		writel(ADSS_MBOXn_DMA_RX_CONTROL_START,
			mbox_reg + ADSS_MBOXn_MBOXn_DMA_RX_CONTROL_REG);
		break;

	case CAPTURE:
		writel(ADSS_MBOXn_DMA_TX_CONTROL_START,
			mbox_reg + ADSS_MBOXn_MBOXn_DMA_TX_CONTROL_REG);
		break;
	}

	return 0;
}
EXPORT_SYMBOL(ipq4019_mbox_dma_start);

int ipq4019_mbox_dma_resume(int channel_id)
{
	void __iomem *mbox_reg;
	uint32_t index, dir;

	index = ipq4019_convert_id_to_channel(channel_id);
	dir = ipq4019_convert_id_to_dir(channel_id);

	if (!mbox_rtime[index])
		return -ENOMEM;

	mbox_reg = mbox_rtime[index]->mbox_reg_base;

	switch (dir) {
	case PLAYBACK:
		writel(ADSS_MBOXn_DMA_RX_CONTROL_RESUME,
			mbox_reg + ADSS_MBOXn_MBOXn_DMA_RX_CONTROL_REG);
		break;

	case CAPTURE:
		writel(ADSS_MBOXn_DMA_TX_CONTROL_RESUME,
			mbox_reg + ADSS_MBOXn_MBOXn_DMA_TX_CONTROL_REG);
		break;
	}

	return 0;
}
EXPORT_SYMBOL(ipq4019_mbox_dma_resume);

int ipq4019_mbox_dma_stop(int channel_id)
{
	void __iomem *mbox_reg;
	uint32_t index, dir;

	index = ipq4019_convert_id_to_channel(channel_id);
	dir = ipq4019_convert_id_to_dir(channel_id);

	if (!mbox_rtime[index])
		return -ENOMEM;

	mbox_reg = mbox_rtime[index]->mbox_reg_base;

	switch (dir) {
	case PLAYBACK:
		writel(ADSS_MBOXn_DMA_RX_CONTROL_STOP,
			mbox_reg + ADSS_MBOXn_MBOXn_DMA_RX_CONTROL_REG);
		break;

	case CAPTURE:
		writel(ADSS_MBOXn_DMA_TX_CONTROL_STOP,
			mbox_reg + ADSS_MBOXn_MBOXn_DMA_TX_CONTROL_REG);
		break;
	}

	/*
	 * Delay for the dynamically calculated max time based on
	 * sample size, channel, sample rate + margin to ensure that the
	 * DMA engine will be truly idle.
	 */

	mdelay(10);

	return 0;

}
EXPORT_SYMBOL(ipq4019_mbox_dma_stop);

static inline bool ipq4019_is_other_chn_active(uint32_t index, uint32_t dir)
{
	if (dir == PLAYBACK)
		return (test_bit(CHN_STARTED,
			&mbox_rtime[index]->dir_priv[CAPTURE].status));
	else
		return (test_bit(CHN_STARTED,
			&mbox_rtime[index]->dir_priv[PLAYBACK].status));
}

int ipq4019_mbox_dma_reset_swap(int channel_id)
{
	unsigned int val;
	void __iomem *mbox_reg;
	uint32_t index;

	index = ipq4019_convert_id_to_channel(channel_id);

	if (!mbox_rtime[index])
		return -EINVAL;

	mbox_reg = mbox_rtime[index]->mbox_reg_base;

	val = readl(mbox_reg + ADSS_MBOXn_MBOX_DMA_POLICY_REG);
	val &= ~(MBOX_DMA_POLICY_RXD_END_SWAP | MBOX_DMA_POLICY_RXD_16BIT_SWAP);

	writel(val, mbox_reg + ADSS_MBOXn_MBOX_DMA_POLICY_REG);

	return 0;
}
EXPORT_SYMBOL(ipq4019_mbox_dma_reset_swap);

int ipq4019_mbox_dma_swap(int channel_id, snd_pcm_format_t format)
{
	unsigned int val;
	void __iomem *mbox_reg;
	uint32_t index;

	index = ipq4019_convert_id_to_channel(channel_id);

	if (!mbox_rtime[index])
		return -ENOMEM;

	mbox_reg = mbox_rtime[index]->mbox_reg_base;

	val = readl(mbox_reg + ADSS_MBOXn_MBOX_DMA_POLICY_REG);
	switch (format) {
	case SNDRV_PCM_FORMAT_S16_LE:
	case SNDRV_PCM_FORMAT_S16_BE:
		val |= MBOX_DMA_POLICY_RXD_16BIT_SWAP;
		break;
	case SNDRV_PCM_FORMAT_S24_3LE:
	case SNDRV_PCM_FORMAT_S24_3BE:
		val |= MBOX_DMA_POLICY_RXD_END_SWAP;
		break;
	default:
		/* Nothing to do */
		break;
	}
	writel(val, mbox_reg + ADSS_MBOXn_MBOX_DMA_POLICY_REG);

	return 0;
}
EXPORT_SYMBOL(ipq4019_mbox_dma_swap);

static int ipq4019_mbox_intr_en(int channel_id, unsigned int mask)
{
	volatile void __iomem *mbox_reg;
	unsigned int val;
	uint32_t index;

	index = ipq4019_convert_id_to_channel(channel_id);

	if (!mbox_rtime[index])
		return -ENOMEM;

	mbox_reg = mbox_rtime[index]->mbox_reg_base;

	val = readl(mbox_reg + ADSS_MBOXn_MBOX_INT_ENABLE_REG);
	val |= mask;
	writel(val, mbox_reg + ADSS_MBOXn_MBOX_INT_ENABLE_REG);

	return 0;
}

static int ipq4019_mbox_intr_disable(int channel_id, unsigned int mask)
{
	volatile void __iomem *mbox_reg;
	unsigned int val;
	uint32_t index;

	index = ipq4019_convert_id_to_channel(channel_id);

	if (!mbox_rtime[index])
		return -ENOMEM;

	mbox_reg = mbox_rtime[index]->mbox_reg_base;

	val = readl(mbox_reg + ADSS_MBOXn_MBOX_INT_ENABLE_REG);
	val &= ~mask;
	writel(val, mbox_reg + ADSS_MBOXn_MBOX_INT_ENABLE_REG);

	return 0;
}

int ipq4019_mbox_dma_prepare(int channel_id)
{
	struct ipq4019_mbox_desc *desc;
	unsigned int val;
	int err;
	void __iomem *mbox_reg;
	dma_addr_t phys_addr;
	uint32_t index, dir;

	index = ipq4019_convert_id_to_channel(channel_id);
	dir = ipq4019_convert_id_to_dir(channel_id);

	if (!mbox_rtime[index])
		return -ENOMEM;

	mbox_reg = mbox_rtime[index]->mbox_reg_base;

	/* do not reset DMA registers if the other direction is active */
	if (!ipq4019_is_other_chn_active(index, dir)) {

		val = readl(mbox_reg + ADSS_MBOXn_MBOX_DMA_POLICY_REG);
		val |= MBOX_DMA_POLICY_SW_RESET;
		writel(val, mbox_reg + ADSS_MBOXn_MBOX_DMA_POLICY_REG);

		mdelay(10);

		val &= ~(MBOX_DMA_POLICY_SW_RESET);
		writel(val, mbox_reg + ADSS_MBOXn_MBOX_DMA_POLICY_REG);
	}

	desc = mbox_rtime[index]->dir_priv[dir].dma_virt_head;
	phys_addr = mbox_rtime[index]->dir_priv[dir].dma_phys_head;
	val = readl(mbox_reg + ADSS_MBOXn_MBOX_DMA_POLICY_REG);

	if (dir == PLAYBACK) {
		/* Request the DMA channel to the controller */

		val |= MBOX_DMA_POLICY_RX_INT_TYPE;
		writel(val, mbox_reg + ADSS_MBOXn_MBOX_DMA_POLICY_REG);

		/* The direction is indicated from the DMA engine perspective
		 * i.e. we'll be using the RX registers for Playback and
		 * the TX registers for capture */
		val = readl(mbox_reg + ADSS_MBOXn_MBOX_DMA_POLICY_REG);
		val |= ADSS_MBOX_DMA_POLICY_SRAM_AC(phys_addr);
		writel(val, mbox_reg + ADSS_MBOXn_MBOX_DMA_POLICY_REG);

		writel(phys_addr & 0xfffffff,
			mbox_reg + ADSS_MBOXn_MBOXn_DMA_RX_DESCRIPTOR_BASE_REG);

		err = ipq4019_mbox_intr_en(channel_id,
				MBOX_INT_ENABLE_RX_DMA_COMPLETE);
	} else {

		val |= MBOX_DMA_POLICY_TX_INT_TYPE |
			ADSS_MBOX_DMA_POLICY_TX_FIFO_THRESHOLD(6);

		writel(val, mbox_reg + ADSS_MBOXn_MBOX_DMA_POLICY_REG);

		val = readl(mbox_reg + ADSS_MBOXn_MBOX_DMA_POLICY_REG);
		val |= ADSS_MBOX_DMA_POLICY_SRAM_AC(phys_addr);
		writel(val, mbox_reg + ADSS_MBOXn_MBOX_DMA_POLICY_REG);

		writel(phys_addr & 0xfffffff,
			mbox_reg + ADSS_MBOXn_MBOXn_DMA_TX_DESCRIPTOR_BASE_REG);

		err = ipq4019_mbox_intr_en(channel_id,
				MBOX_INT_ENABLE_TX_DMA_COMPLETE);
	}

	return err;
}
EXPORT_SYMBOL(ipq4019_mbox_dma_prepare);

int ipq4019_mbox_form_ring(int channel_id, dma_addr_t baseaddr,
				int period_bytes, int bufsize)
{
	struct ipq4019_mbox_desc *desc, *_desc_p;
	dma_addr_t desc_p, baseaddr_const;
	unsigned int i, ndescs;
	uint32_t index, dir;

	index = ipq4019_convert_id_to_channel(channel_id);
	dir = ipq4019_convert_id_to_dir(channel_id);

	if (!mbox_rtime[index])
		return -ENOMEM;

	ndescs = ((bufsize + (period_bytes - 1)) / period_bytes);

	if (ndescs < MBOX_MIN_DESC_NUM)
		ndescs *= MBOX_DESC_REPEAT_NUM;

	desc = dma_alloc_coherent(mbox_rtime[index]->dir_priv[dir].dev,
				(ndescs * sizeof(struct ipq4019_mbox_desc)),
				&desc_p, GFP_KERNEL);
	if (!desc) {
		pr_err("Mem alloc failed for MBOX DMA desc \n");
		return -ENOMEM;
	}

	memset(desc, 0, ndescs * sizeof(struct ipq4019_mbox_desc));
	mbox_rtime[index]->dir_priv[dir].ndescs = ndescs;
	mbox_rtime[index]->dir_priv[dir].dma_virt_head = desc;
	mbox_rtime[index]->dir_priv[dir].dma_phys_head = desc_p;
	_desc_p = (struct ipq4019_mbox_desc *)desc_p;

	baseaddr_const = baseaddr;

	for (i = 0; i < ndescs; i++) {

		desc->OWN = 1;
		desc->ei = 1;
		desc->rsvd1 = desc->rsvd2 = desc->rsvd3 = desc->EOM = 0;
		desc->BufPtr = (baseaddr & 0xfffffff);
		desc->NextPtr =
			(dma_addr_t)(&_desc_p[(i + 1) % ndescs]) & 0xfffffff;
		desc->size = period_bytes;
		desc->length = desc->size;
		baseaddr += period_bytes;
		if (baseaddr >= (baseaddr_const + bufsize)) {
			if (bufsize % period_bytes)
				desc->size = bufsize % period_bytes;
			else
				desc->size = period_bytes;

			baseaddr = baseaddr_const;
		}
		desc += 1;
	}

	return 0;
}
EXPORT_SYMBOL(ipq4019_mbox_form_ring);

int ipq4019_mbox_dma_release(int channel_id)
{
	uint32_t index, dir;

	index = ipq4019_convert_id_to_channel(channel_id);
	dir = ipq4019_convert_id_to_dir(channel_id);

	if (!mbox_rtime[index]) {
		/* Handling an error condition where same channel
		 * is been forced to release more than once */
		return -EINVAL;
	}

	if (test_bit(CHN_STARTED, &mbox_rtime[index]->dir_priv[dir].status)) {
		ipq4019_mbox_intr_disable(channel_id,
				(MBOX_INT_ENABLE_TX_DMA_COMPLETE |
					MBOX_INT_ENABLE_RX_DMA_COMPLETE));
		if (mbox_rtime[index]->dir_priv[dir].dma_virt_head) {
			dma_free_coherent(mbox_rtime[index]->dir_priv[dir].dev,
				(mbox_rtime[index]->dir_priv[dir].ndescs *
					sizeof(struct ipq4019_mbox_desc)),
				mbox_rtime[index]->dir_priv[dir].dma_virt_head,
				mbox_rtime[index]->dir_priv[dir].dma_phys_head);

			mbox_rtime[index]->dir_priv[dir].dma_virt_head = NULL;
		}
		clear_bit(CHN_STARTED,
				&mbox_rtime[index]->dir_priv[dir].status);
		return 0;
	}

	return -ENXIO;
}
EXPORT_SYMBOL(ipq4019_mbox_dma_release);

static irqreturn_t ipq4019_mbox_dma_irq(int irq, void *dev_id)
{
	uint32_t ret = IRQ_NONE;
	unsigned int status;
	struct ipq4019_mbox_rt_priv *curr_rtime =
				(struct ipq4019_mbox_rt_priv*)dev_id;

	status = readl(curr_rtime->mbox_reg_base +
			ADSS_MBOXn_MBOX_INT_STATUS_REG);

	if (status & MBOX_INT_STATUS_RX_DMA_COMPLETE) {
		ipq4019_mbox_interrupt_ack(
			curr_rtime->dir_priv[PLAYBACK].channel_id,
			MBOX_INT_STATUS_RX_DMA_COMPLETE);

		if (curr_rtime->dir_priv[PLAYBACK].callback)
			curr_rtime->dir_priv[PLAYBACK].callback(irq,
				curr_rtime->dir_priv[PLAYBACK].dai_priv);
		ret = IRQ_HANDLED;
	}

	if (status & MBOX_INT_STATUS_TX_DMA_COMPLETE) {
		ipq4019_mbox_interrupt_ack(
			curr_rtime->dir_priv[CAPTURE].channel_id,
			MBOX_INT_STATUS_TX_DMA_COMPLETE);

		if (curr_rtime->dir_priv[CAPTURE].callback)
			curr_rtime->dir_priv[CAPTURE].callback(irq,
				curr_rtime->dir_priv[CAPTURE].dai_priv);
		ret = IRQ_HANDLED;
	}

	if ((status & MBOX_INT_STATUS_RX_UNDERFLOW) ||
			(status & MBOX_INT_STATUS_RX_FIFO_UNDERFLOW)) {
		curr_rtime->dir_priv[PLAYBACK].err_stats++;
		ret = IRQ_HANDLED;
	}

	if ((status & MBOX_INT_STATUS_TX_OVERFLOW) ||
			(status & MBOX_INT_STATUS_TX_FIFO_OVERFLOW)) {
		curr_rtime->dir_priv[CAPTURE].err_stats++;
		ret = IRQ_HANDLED;
	}

	return ret;
}

int ipq4019_mbox_dma_init(struct device *dev, int channel_id,
			irq_handler_t callback, void *private_data)
{
	uint32_t index;
	uint32_t dir;

	index = ipq4019_convert_id_to_channel(channel_id);
	dir = ipq4019_convert_id_to_dir(channel_id);

	if (index  >= ADSS_MBOX_NR_CHANNELS)
		return -EINVAL;

	if (!mbox_rtime[index])
		return -ENOMEM;

	if (!(mbox_rtime[index]->dir_priv[dir].status & CHN_ENABLED))
		return -EINVAL;

	if (test_and_set_bit(CHN_STARTED, &mbox_rtime[index]->dir_priv[dir].status)) {
		return -EBUSY;
	}

	mbox_rtime[index]->dir_priv[dir].dai_priv = private_data;
	mbox_rtime[index]->dir_priv[dir].callback = callback;
	mbox_rtime[index]->dir_priv[dir].dev = dev;

	return 0;
}
EXPORT_SYMBOL(ipq4019_mbox_dma_init);

static int ipq4019_mbox_probe(struct platform_device *pdev)
{
	struct device_node *np;
	int irq;
	uint32_t tx_channel;
	uint32_t rx_channel;
	uint32_t id;
	void __iomem *reg_base;
	struct resource *res;
	int rc;

	if (!pdev)
		return -ENODEV;

	np = pdev->dev.of_node;

	if (of_property_read_u32(np, "dma-index", &id)) {
		pr_err("%s: error reading critical device node properties\n",
			np->name);
		return -EINVAL;
	}

	if (id >= ADSS_MBOX_NR_CHANNELS) {
		return -EINVAL;
	}

	if (of_property_read_u32(np, "tx-channel", &tx_channel))
		tx_channel = CHN_STATUS_DISABLE;

	if (of_property_read_u32(np, "rx-channel", &rx_channel))
		rx_channel = CHN_STATUS_DISABLE;

	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	if (!res) {
		dev_err(&pdev->dev, "%s: %d: Error getting mbox resource\n",
						__func__, __LINE__);
		return -ENODEV;
	}

	/*
	 * Read interrupt and store
	 */
	irq = platform_get_irq(pdev, 0);
	if (irq < 0) {
		dev_err(&pdev->dev, "%s: MBOX %d IRQ is not provided\n",
						__func__, id);
		return -EINVAL;
	}

	reg_base = devm_ioremap_resource(&pdev->dev, res);
	if (IS_ERR(reg_base)) {
		return PTR_ERR(reg_base);
	}

	if (!mbox_rtime[id]) {
		mbox_rtime[id] = devm_kzalloc(&pdev->dev,
					sizeof(struct ipq4019_mbox_rt_priv),
								GFP_KERNEL);
		if (!mbox_rtime[id])
			return -ENOMEM;
	}

	rc = devm_request_irq(&pdev->dev, irq, ipq4019_mbox_dma_irq, 0,
				"ipq4019-mbox", mbox_rtime[id]);
	if (rc) {
		return rc;
	}

	mbox_rtime[id]->mbox_reg_base = reg_base;
	mbox_rtime[id]->dir_priv[PLAYBACK].channel_id = tx_channel;
	mbox_rtime[id]->dir_priv[CAPTURE].channel_id = rx_channel;
	mbox_rtime[id]->dir_priv[PLAYBACK].status =
		(tx_channel == CHN_STATUS_DISABLE) ? CHN_DISABLED : CHN_ENABLED;
	mbox_rtime[id]->dir_priv[CAPTURE].status =
		(rx_channel == CHN_STATUS_DISABLE) ? CHN_DISABLED : CHN_ENABLED;
	mbox_rtime[id]->irq_no = irq;

	return 0;
}

static int ipq4019_mbox_remove(struct platform_device *pdev)
{
	uint32_t i;

	for (i = 0; i < ADSS_MBOX_NR_CHANNELS; i++) {
		if (mbox_rtime[i]) {
			free_irq(mbox_rtime[i]->irq_no, mbox_rtime[i]);
			ipq4019_mbox_dma_release(i * 2 + PLAYBACK);
			ipq4019_mbox_dma_release(i * 2 + CAPTURE);
			kfree(mbox_rtime[i]);
			mbox_rtime[i] = NULL;
		}
	}
	return 0;
}

static const struct of_device_id ipq4019_mbox_table[] = {
	{ .compatible = "qca,ipq4019-mbox" },
	{},
};

static struct platform_driver ipq4019_mbox_driver = {
	.probe = ipq4019_mbox_probe,
	.remove = ipq4019_mbox_remove,
	.driver = {
		.name = "ipq4019-mbox",
		.owner = THIS_MODULE,
		.of_match_table = ipq4019_mbox_table,
	},
};

module_platform_driver(ipq4019_mbox_driver);

MODULE_ALIAS("platform:ipq4019-mbox");
MODULE_LICENSE("Dual BSD/GPL");
MODULE_DESCRIPTION("IPQ4019 MBOX DRIVER");
