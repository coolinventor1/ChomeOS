/*
 * IMG Multi-threaded DMA Controller (MDC)
 *
 * Copyright (C) 2009,2012,2013 Imagination Technologies Ltd.
 * Copyright (C) 2014 Google, Inc.
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 */

#include <linux/dma-mapping.h>
#include <linux/dmaengine.h>
#include <linux/dmapool.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_device.h>
#include <linux/of_dma.h>
#include <linux/platform_device.h>
#include <linux/slab.h>
#include <linux/spinlock.h>

#include <soc/img/pistachio.h>

#include "dmaengine.h"
#include "virt-dma.h"

#define MDC_MAX_DMA_CHANNELS	32

#define MDC_GENERAL_CONFIG			0x000
#define MDC_GENERAL_CONFIG_LIST_IEN		BIT(31)
#define MDC_GENERAL_CONFIG_IEN			BIT(29)
#define MDC_GENERAL_CONFIG_LEVEL_INT		BIT(28)
#define MDC_GENERAL_CONFIG_CHANNEL_SHIFT	20
#define MDC_GENERAL_CONFIG_CHANNEL_MASK		0x3f
#define MDC_GENERAL_CONFIG_INC_W		BIT(12)
#define MDC_GENERAL_CONFIG_INC_R		BIT(8)
#define MDC_GENERAL_CONFIG_PHYSICAL_W		BIT(7)
#define MDC_GENERAL_CONFIG_WIDTH_W_SHIFT	4
#define MDC_GENERAL_CONFIG_WIDTH_W_MASK		0x7
#define MDC_GENERAL_CONFIG_PHYSICAL_R		BIT(3)
#define MDC_GENERAL_CONFIG_WIDTH_R_SHIFT	0
#define MDC_GENERAL_CONFIG_WIDTH_R_MASK		0x7

#define MDC_READ_PORT_CONFIG			0x004
#define MDC_READ_PORT_CONFIG_STHREAD_SHIFT	28
#define MDC_READ_PORT_CONFIG_STHREAD_MASK	0xf
#define MDC_READ_PORT_CONFIG_RTHREAD_SHIFT	24
#define MDC_READ_PORT_CONFIG_RTHREAD_MASK	0xf
#define MDC_READ_PORT_CONFIG_WTHREAD_SHIFT	16
#define MDC_READ_PORT_CONFIG_WTHREAD_MASK	0xf
#define MDC_READ_PORT_CONFIG_BURST_SIZE_SHIFT	4
#define MDC_READ_PORT_CONFIG_BURST_SIZE_MASK	0xff
#define MDC_READ_PORT_CONFIG_DREQ_ENABLE	BIT(1)

#define MDC_READ_ADDRESS			0x008

#define MDC_WRITE_ADDRESS			0x00c

#define MDC_TRANSFER_SIZE			0x010

#define MDC_LIST_NODE_ADDRESS			0x014

#define MDC_CMDS_PROCESSED			0x018
#define MDC_CMDS_PROCESSED_INT_ACTIVE		BIT(8)

#define MDC_CONTROL_AND_STATUS			0x01c
#define MDC_CONTROL_AND_STATUS_CANCEL		BIT(20)
#define MDC_CONTROL_AND_STATUS_LIST_EN		BIT(4)
#define MDC_CONTROL_AND_STATUS_EN		BIT(0)

#define MDC_GLOBAL_CONFIG_A				0x900
#define MDC_GLOBAL_CONFIG_A_THREAD_ID_WIDTH_SHIFT	16
#define MDC_GLOBAL_CONFIG_A_THREAD_ID_WIDTH_MASK	0xff
#define MDC_GLOBAL_CONFIG_A_DMA_CONTEXTS_SHIFT		8
#define MDC_GLOBAL_CONFIG_A_DMA_CONTEXTS_MASK		0xff
#define MDC_GLOBAL_CONFIG_A_SYS_DAT_WIDTH_SHIFT		0
#define MDC_GLOBAL_CONFIG_A_SYS_DAT_WIDTH_MASK		0xff

struct mdc_hw_list_desc {
	u32 gen_conf;
	u32 readport_conf;
	u32 read_addr;
	u32 write_addr;
	u32 xfer_size;
	u32 node_addr;
	u32 cmds_done;
	u32 ctrl_status;
	/*
	 * Not part of the list descriptor, but instead used by the CPU to
	 * traverse the list.
	 */
	struct mdc_hw_list_desc *next_desc;
};

struct mdc_tx_desc {
	struct mdc_chan *chan;
	struct virt_dma_desc vd;
	dma_addr_t list_phys;
	struct mdc_hw_list_desc *list;
	bool cyclic;
	int list_len;
	size_t list_xfer_size;
	int list_cmds_done;
};

struct mdc_chan {
	struct mdc_dma *mdma;
	struct virt_dma_chan vc;
	struct dma_slave_config config;
	struct mdc_tx_desc *desc;
	int irq;
	int periph;
	int thread;
	int chan_nr;
};

struct mdc_dma_soc_data {
	void (*enable)(unsigned int chan, unsigned int periph);
	void (*disable)(unsigned int chan);
};

struct mdc_dma {
	struct dma_device dma_dev;
	void __iomem *regs;
	struct dma_pool *desc_pool;
	spinlock_t lock;
	int nr_threads;
	int nr_channels;
	int curr_thread;
	unsigned int bus_width;
	const struct mdc_dma_soc_data *soc;
	struct mdc_chan	channels[MDC_MAX_DMA_CHANNELS];
};

static inline u32 mdc_readl(struct mdc_dma *mdma, u32 reg)
{
	return readl(mdma->regs + reg);
}

static inline void mdc_writel(struct mdc_dma *mdma, u32 val, u32 reg)
{
	writel(val, mdma->regs + reg);
}

static inline u32 mdc_chan_readl(struct mdc_chan *mchan, u32 reg)
{
	return mdc_readl(mchan->mdma, mchan->chan_nr * 0x040 + reg);
}

static inline void mdc_chan_writel(struct mdc_chan *mchan, u32 val, u32 reg)
{
	mdc_writel(mchan->mdma, val, mchan->chan_nr * 0x040 + reg);
}

static inline struct mdc_chan *to_mdc_chan(struct dma_chan *c)
{
	return container_of(to_virt_chan(c), struct mdc_chan, vc);
}

static inline struct mdc_tx_desc *to_mdc_desc(struct dma_async_tx_descriptor *t)
{
	struct virt_dma_desc *vdesc = container_of(t, struct virt_dma_desc, tx);

	return container_of(vdesc, struct mdc_tx_desc, vd);
}

static inline int to_mdc_width(enum dma_slave_buswidth bw)
{
	switch (bw) {
	case DMA_SLAVE_BUSWIDTH_1_BYTE:
		return 0;
	case DMA_SLAVE_BUSWIDTH_2_BYTES:
		return 1;
	case DMA_SLAVE_BUSWIDTH_4_BYTES:
		return 2;
	case DMA_SLAVE_BUSWIDTH_8_BYTES:
		return 3;
	default:
		return 2;
	}
}

static void mdc_list_desc_init(struct mdc_chan *mchan,
			       struct mdc_hw_list_desc *ldesc)
{
	ldesc->gen_conf = (mchan->chan_nr << MDC_GENERAL_CONFIG_CHANNEL_SHIFT) |
		MDC_GENERAL_CONFIG_IEN | MDC_GENERAL_CONFIG_LIST_IEN |
		MDC_GENERAL_CONFIG_LEVEL_INT | MDC_GENERAL_CONFIG_PHYSICAL_W |
		MDC_GENERAL_CONFIG_PHYSICAL_R;
	ldesc->readport_conf =
		(mchan->thread << MDC_READ_PORT_CONFIG_STHREAD_SHIFT) |
		(mchan->thread << MDC_READ_PORT_CONFIG_RTHREAD_SHIFT) |
		(mchan->thread << MDC_READ_PORT_CONFIG_WTHREAD_SHIFT);
	ldesc->node_addr = 0;
	ldesc->cmds_done = 0;
	ldesc->ctrl_status = MDC_CONTROL_AND_STATUS_LIST_EN |
		MDC_CONTROL_AND_STATUS_EN;
	ldesc->next_desc = NULL;
}

static void mdc_list_desc_free(struct mdc_tx_desc *mdesc)
{
	struct mdc_dma *mdma = mdesc->chan->mdma;
	struct mdc_hw_list_desc *curr, *next;
	dma_addr_t curr_phys, next_phys;

	curr = mdesc->list;
	curr_phys = mdesc->list_phys;
	while (curr) {
		next = curr->next_desc;
		next_phys = curr->node_addr;
		dma_pool_free(mdma->desc_pool, curr, curr_phys);
		curr = next;
		curr_phys = next_phys;
	}
}

static void mdc_desc_free(struct virt_dma_desc *vd)
{
	struct mdc_tx_desc *mdesc = to_mdc_desc(&vd->tx);

	mdc_list_desc_free(mdesc);
	kfree(mdesc);
}

static struct dma_async_tx_descriptor *mdc_prep_dma_memcpy(
	struct dma_chan *chan, dma_addr_t dest, dma_addr_t src, size_t len,
	unsigned long flags)
{
	struct mdc_chan *mchan = to_mdc_chan(chan);
	struct mdc_dma *mdma = mchan->mdma;
	struct mdc_tx_desc *mdesc;
	struct mdc_hw_list_desc *ldesc;
	dma_addr_t ldesc_phys;

	if (!len)
		return NULL;

	mdesc = kzalloc(sizeof(*mdesc), GFP_NOWAIT);
	if (!mdesc)
		return NULL;
	mdesc->chan = mchan;
	mdesc->list_xfer_size = len;
	mdesc->list_len = 1;

	ldesc = dma_pool_alloc(mdma->desc_pool, GFP_NOWAIT, &ldesc_phys);
	if (!ldesc)
		goto free_desc;
	mdesc->list_phys = ldesc_phys;
	mdesc->list = ldesc;

	mdc_list_desc_init(mchan, ldesc);

	ldesc->gen_conf |= MDC_GENERAL_CONFIG_INC_R |
		MDC_GENERAL_CONFIG_INC_W |
		((fls(mdma->bus_width) - 1) <<
		 MDC_GENERAL_CONFIG_WIDTH_R_SHIFT) |
		((fls(mdma->bus_width) - 1) <<
		 MDC_GENERAL_CONFIG_WIDTH_W_SHIFT);
	ldesc->readport_conf |= (mdma->bus_width - 1) <<
		MDC_READ_PORT_CONFIG_BURST_SIZE_SHIFT;
	ldesc->read_addr = src;
	ldesc->write_addr = dest;
	ldesc->xfer_size = len - 1;

	return vchan_tx_prep(&mchan->vc, &mdesc->vd, flags);

free_desc:
	mdc_desc_free(&mdesc->vd);

	return NULL;
}

static struct dma_async_tx_descriptor *mdc_prep_dma_cyclic(
	struct dma_chan *chan, dma_addr_t buf_addr, size_t buf_len,
	size_t period_len, enum dma_transfer_direction dir,
	unsigned long flags, void *context)
{
	struct mdc_chan *mchan = to_mdc_chan(chan);
	struct mdc_dma *mdma = mchan->mdma;
	struct mdc_tx_desc *mdesc;
	struct mdc_hw_list_desc *curr, *prev = NULL;
	dma_addr_t curr_phys, prev_phys;

	if (!buf_len && !period_len)
		return NULL;

	if (!is_slave_direction(dir))
		return NULL;

	mdesc = kzalloc(sizeof(*mdesc), GFP_NOWAIT);
	if (!mdesc)
		return NULL;
	mdesc->chan = mchan;
	mdesc->cyclic = true;
	mdesc->list_xfer_size = buf_len;
	mdesc->list_len = DIV_ROUND_UP(buf_len, period_len);

	while (buf_len > 0) {
		int burst_size;

		if (period_len > buf_len)
			period_len = buf_len;

		curr = dma_pool_alloc(mdma->desc_pool, GFP_NOWAIT, &curr_phys);
		if (!curr)
			goto free_desc;

		if (!prev) {
			mdesc->list_phys = curr_phys;
			mdesc->list = curr;
		} else {
			prev->node_addr = curr_phys;
			prev->next_desc = curr;
		}

		mdc_list_desc_init(mchan, curr);

		curr->gen_conf |= MDC_GENERAL_CONFIG_LIST_IEN;
		curr->readport_conf |= MDC_READ_PORT_CONFIG_DREQ_ENABLE;

		if (dir == DMA_MEM_TO_DEV) {
			curr->gen_conf |= MDC_GENERAL_CONFIG_INC_R |
				((fls(mdma->bus_width) - 1) <<
				 MDC_GENERAL_CONFIG_WIDTH_R_SHIFT) |
				(to_mdc_width(mchan->config.dst_addr_width) <<
				 MDC_GENERAL_CONFIG_WIDTH_W_SHIFT);
			curr->read_addr = buf_addr;
			curr->write_addr = mchan->config.dst_addr;
			burst_size = max(mchan->config.dst_maxburst,
					 mdma->bus_width);
		} else {
			curr->gen_conf |= MDC_GENERAL_CONFIG_INC_W |
				(to_mdc_width(mchan->config.src_addr_width) <<
				 MDC_GENERAL_CONFIG_WIDTH_R_SHIFT) |
				((fls(mdma->bus_width) - 1) <<
				 MDC_GENERAL_CONFIG_WIDTH_W_SHIFT);
			curr->read_addr = mchan->config.src_addr;
			curr->write_addr = buf_addr;
			burst_size = max(mchan->config.src_maxburst,
					 mdma->bus_width);
		}

		curr->readport_conf |= (burst_size - 1) <<
			MDC_READ_PORT_CONFIG_BURST_SIZE_SHIFT;
		curr->xfer_size = period_len - 1;

		prev = curr;
		prev_phys = curr_phys;

		buf_addr += period_len;
		buf_len -= period_len;
	}
	curr->node_addr = mdesc->list_phys;

	return vchan_tx_prep(&mchan->vc, &mdesc->vd, flags);

free_desc:
	mdc_desc_free(&mdesc->vd);

	return NULL;
}

static struct dma_async_tx_descriptor *mdc_prep_slave_sg(
	struct dma_chan *chan, struct scatterlist *sgl,
	unsigned int sg_len, enum dma_transfer_direction dir,
	unsigned long flags, void *context)
{
	struct mdc_chan *mchan = to_mdc_chan(chan);
	struct mdc_dma *mdma = mchan->mdma;
	struct mdc_tx_desc *mdesc;
	struct scatterlist *sg;
	struct mdc_hw_list_desc *curr, *prev = NULL;
	dma_addr_t curr_phys, prev_phys;
	int i;

	if (!sgl)
		return NULL;

	if (!is_slave_direction(dir))
		return NULL;

	mdesc = kzalloc(sizeof(*mdesc), GFP_NOWAIT);
	if (!mdesc)
		return NULL;
	mdesc->chan = mchan;
	mdesc->list_len = sg_len;

	for_each_sg(sgl, sg, sg_len, i) {
		int burst_size;

		curr = dma_pool_alloc(mdma->desc_pool, GFP_NOWAIT, &curr_phys);
		if (!curr)
			goto free_desc;

		if (!prev) {
			mdesc->list_phys = curr_phys;
			mdesc->list = curr;
		} else {
			prev->node_addr = curr_phys;
			prev->next_desc = curr;
		}

		mdc_list_desc_init(mchan, curr);

		curr->readport_conf |= MDC_READ_PORT_CONFIG_DREQ_ENABLE;

		if (dir == DMA_MEM_TO_DEV) {
			curr->gen_conf |= MDC_GENERAL_CONFIG_INC_R |
				((fls(mdma->bus_width) - 1) <<
				 MDC_GENERAL_CONFIG_WIDTH_R_SHIFT) |
				(to_mdc_width(mchan->config.dst_addr_width) <<
				 MDC_GENERAL_CONFIG_WIDTH_W_SHIFT);
			curr->read_addr = sg_dma_address(sg);
			curr->write_addr = mchan->config.dst_addr;
			burst_size = max(mchan->config.dst_maxburst,
					 mdma->bus_width);
		} else {
			curr->gen_conf |= MDC_GENERAL_CONFIG_INC_W |
				(to_mdc_width(mchan->config.src_addr_width) <<
				 MDC_GENERAL_CONFIG_WIDTH_R_SHIFT) |
				((fls(mdma->bus_width) - 1) <<
				 MDC_GENERAL_CONFIG_WIDTH_W_SHIFT);
			curr->read_addr = mchan->config.src_addr;
			curr->write_addr = sg_dma_address(sg);
			burst_size = max(mchan->config.src_maxburst,
					 mdma->bus_width);
		}

		curr->readport_conf |= (burst_size - 1) <<
			MDC_READ_PORT_CONFIG_BURST_SIZE_SHIFT;
		curr->xfer_size = sg_dma_len(sg) - 1;

		prev = curr;
		prev_phys = curr_phys;

		mdesc->list_xfer_size += sg_dma_len(sg);
	}

	return vchan_tx_prep(&mchan->vc, &mdesc->vd, flags);

free_desc:
	mdc_desc_free(&mdesc->vd);

	return NULL;
}

static void mdc_issue_desc(struct mdc_chan *mchan)
{
	struct virt_dma_desc *vd;
	struct mdc_tx_desc *mdesc;
	u32 val;

	vd = vchan_next_desc(&mchan->vc);
	if (!vd)
		return;

	list_del(&vd->node);

	mdesc = to_mdc_desc(&vd->tx);
	mchan->desc = mdesc;

	mdc_chan_writel(mchan, mdesc->list_phys, MDC_LIST_NODE_ADDRESS);
	val = mdc_chan_readl(mchan, MDC_GENERAL_CONFIG);
	val |= MDC_GENERAL_CONFIG_LIST_IEN | MDC_GENERAL_CONFIG_IEN;
	mdc_chan_writel(mchan, val, MDC_GENERAL_CONFIG);
	val = mdc_chan_readl(mchan, MDC_CONTROL_AND_STATUS);
	val |= MDC_CONTROL_AND_STATUS_LIST_EN;
	mdc_chan_writel(mchan, val, MDC_CONTROL_AND_STATUS);
}

static void mdc_issue_pending(struct dma_chan *chan)
{
	struct mdc_chan *mchan = to_mdc_chan(chan);
	unsigned long flags;

	spin_lock_irqsave(&mchan->vc.lock, flags);
	if (vchan_issue_pending(&mchan->vc) && !mchan->desc)
		mdc_issue_desc(mchan);
	spin_unlock_irqrestore(&mchan->vc.lock, flags);
}

static enum dma_status mdc_tx_status(struct dma_chan *chan,
	dma_cookie_t cookie, struct dma_tx_state *txstate)
{
	struct mdc_chan *mchan = to_mdc_chan(chan);
	struct mdc_tx_desc *mdesc;
	struct virt_dma_desc *vd;
	unsigned long flags;
	size_t bytes = 0;
	int ret;

	ret = dma_cookie_status(chan, cookie, txstate);
	if (ret == DMA_COMPLETE)
		return ret;

	spin_lock_irqsave(&mchan->vc.lock, flags);
	vd = vchan_find_desc(&mchan->vc, cookie);
	if (vd) {
		mdesc = to_mdc_desc(&vd->tx);
		bytes = mdesc->list_xfer_size;
	} else if (mchan->desc && mchan->desc->vd.tx.cookie == cookie) {
		struct mdc_hw_list_desc *ldesc;
		int i;

		mdesc = mchan->desc;
		bytes = mdesc->list_xfer_size;
		ldesc = mdesc->list;
		for (i = 0; i < mdesc->list_cmds_done; i++) {
			bytes -= ldesc->xfer_size + 1;
			ldesc = ldesc->next_desc;
		}
	}
	spin_unlock_irqrestore(&mchan->vc.lock, flags);

	dma_set_residue(txstate, bytes);

	return ret;
}

static int mdc_terminate_all(struct mdc_chan *mchan)
{
	struct mdc_tx_desc *mdesc;
	unsigned long flags;
	u32 val;
	LIST_HEAD(head);

	spin_lock_irqsave(&mchan->vc.lock, flags);

	mdc_chan_writel(mchan, MDC_CONTROL_AND_STATUS_CANCEL,
			MDC_CONTROL_AND_STATUS);

	mdesc = mchan->desc;
	mchan->desc = NULL;
	vchan_get_all_descriptors(&mchan->vc, &head);

	spin_unlock_irqrestore(&mchan->vc.lock, flags);

	if (mdesc)
		mdc_desc_free(&mdesc->vd);
	vchan_dma_desc_free_list(&mchan->vc, &head);

	return 0;
}

static int mdc_slave_config(struct mdc_chan *mchan,
			    struct dma_slave_config *config)
{
	unsigned long flags;

	spin_lock_irqsave(&mchan->vc.lock, flags);
	if (config->direction == DMA_MEM_TO_DEV) {
		config->dst_addr_width = min(config->dst_addr_width,
					     mchan->mdma->bus_width);
	} else {
		config->src_addr_width = min(config->src_addr_width,
					     mchan->mdma->bus_width);
	}
	mchan->config = *config;
	spin_unlock_irqrestore(&mchan->vc.lock, flags);

	return 0;
}

static int mdc_control(struct dma_chan *chan, enum dma_ctrl_cmd cmd,
		       unsigned long arg)
{
	struct mdc_chan *mchan = to_mdc_chan(chan);

	switch (cmd) {
	case DMA_TERMINATE_ALL:
		return mdc_terminate_all(mchan);
	case DMA_SLAVE_CONFIG:
		return mdc_slave_config(mchan, (struct dma_slave_config *)arg);
	case DMA_PAUSE:
	case DMA_RESUME:
	default:
		return -ENXIO;
	}
}

static int mdc_alloc_chan_resources(struct dma_chan *chan)
{
	struct mdc_chan *mchan = to_mdc_chan(chan);
	struct mdc_dma *mdma = mchan->mdma;
	unsigned long flags;
	u32 val;

	spin_lock_irqsave(&mdma->lock, flags);
	mchan->thread = mdma->curr_thread;
	mdma->curr_thread = (mdma->curr_thread + 1) % mdma->nr_threads;
	spin_unlock_irqrestore(&mdma->lock, flags);

	mdma->soc->enable(mchan->chan_nr, mchan->periph);

	spin_lock_irqsave(&mchan->vc.lock, flags);
	mdc_chan_writel(mchan, MDC_CONTROL_AND_STATUS_CANCEL,
			MDC_CONTROL_AND_STATUS);
	val = (mchan->chan_nr << MDC_GENERAL_CONFIG_CHANNEL_SHIFT) |
		MDC_GENERAL_CONFIG_LEVEL_INT |
		MDC_GENERAL_CONFIG_PHYSICAL_W |
		MDC_GENERAL_CONFIG_PHYSICAL_R;
	mdc_chan_writel(mchan, val, MDC_GENERAL_CONFIG);
	val = (mchan->thread << MDC_READ_PORT_CONFIG_STHREAD_SHIFT) |
		(mchan->thread << MDC_READ_PORT_CONFIG_RTHREAD_SHIFT) |
		(mchan->thread << MDC_READ_PORT_CONFIG_WTHREAD_SHIFT) |
		((mdma->bus_width - 1) <<
		 MDC_READ_PORT_CONFIG_BURST_SIZE_SHIFT);
	mdc_chan_writel(mchan, val, MDC_READ_PORT_CONFIG);
	mdc_chan_writel(mchan, 0, MDC_CMDS_PROCESSED);
	spin_unlock_irqrestore(&mchan->vc.lock, flags);

	return 0;
}

static void mdc_free_chan_resources(struct dma_chan *chan)
{
	struct mdc_chan *mchan = to_mdc_chan(chan);
	struct mdc_dma *mdma = mchan->mdma;

	mdc_terminate_all(mchan);

	mdma->soc->disable(mchan->chan_nr);
}

static irqreturn_t mdc_chan_irq(int irq, void *dev_id)
{
	struct mdc_chan *mchan = (struct mdc_chan *)dev_id;
	struct mdc_tx_desc *mdesc;
	u32 val;

	spin_lock(&mchan->vc.lock);
	val = mdc_chan_readl(mchan, MDC_CMDS_PROCESSED);
	if (val & MDC_CMDS_PROCESSED_INT_ACTIVE) {
		mdc_chan_writel(mchan, 0, MDC_CMDS_PROCESSED);

		mdesc = mchan->desc;
		if (mdesc) {
			mdesc->list_cmds_done++;
			if (mdesc->cyclic) {
				mdesc->list_cmds_done %= mdesc->list_len;
				vchan_cyclic_callback(&mdesc->vd);
			} else if (mdesc->list_cmds_done == mdesc->list_len) {
				mchan->desc = NULL;
				vchan_cookie_complete(&mdesc->vd);
				mdc_issue_desc(mchan);
			}
		}
	}
	spin_unlock(&mchan->vc.lock);

	return IRQ_HANDLED;
}

static struct dma_chan *mdc_of_xlate(struct of_phandle_args *dma_spec,
				     struct of_dma *ofdma)
{
	struct mdc_dma *mdma = ofdma->of_dma_data;
	struct dma_chan *chan;
	struct mdc_chan *mchan;

	chan = dma_get_any_slave_channel(&mdma->dma_dev);
	if (!chan)
		return NULL;

	mchan = to_mdc_chan(chan);
	mchan->periph = dma_spec->args[0];

	return chan;
}

static const struct mdc_dma_soc_data pistachio_mdc_data = {
	.enable = pistachio_mdc_enable,
	.disable = pistachio_mdc_disable,
};

static const struct of_device_id mdc_dma_of_match[] = {
	{ .compatible = "img,pistachio-mdc-dma", .data = &pistachio_mdc_data, },
	{ },
};
MODULE_DEVICE_TABLE(of, mdc_dma_of_match);

static int mdc_dma_probe(struct platform_device *pdev)
{
	struct mdc_dma *mdma;
	struct resource *res;
	const struct of_device_id *match;
	int i, ret;
	u32 val;

	mdma = devm_kzalloc(&pdev->dev, sizeof(*mdma), GFP_KERNEL);
	if (!mdma)
		return -ENOMEM;
	spin_lock_init(&mdma->lock);
	platform_set_drvdata(pdev, mdma);

	match = of_match_device(mdc_dma_of_match, &pdev->dev);
	if (!match)
		return -ENODEV;
	mdma->soc = match->data;

	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	mdma->regs = devm_ioremap_resource(&pdev->dev, res);
	if (IS_ERR(mdma->regs))
		return PTR_ERR(mdma->regs);

	dma_cap_zero(mdma->dma_dev.cap_mask);
	dma_cap_set(DMA_SLAVE, mdma->dma_dev.cap_mask);
	dma_cap_set(DMA_PRIVATE, mdma->dma_dev.cap_mask);
	dma_cap_set(DMA_CYCLIC, mdma->dma_dev.cap_mask);
	dma_cap_set(DMA_MEMCPY, mdma->dma_dev.cap_mask);

	val = mdc_readl(mdma, MDC_GLOBAL_CONFIG_A);
	mdma->nr_channels = (val >> MDC_GLOBAL_CONFIG_A_DMA_CONTEXTS_SHIFT) &
		MDC_GLOBAL_CONFIG_A_DMA_CONTEXTS_MASK;
	mdma->nr_threads =
		1 << ((val >> MDC_GLOBAL_CONFIG_A_THREAD_ID_WIDTH_SHIFT) &
		      MDC_GLOBAL_CONFIG_A_THREAD_ID_WIDTH_MASK);
	mdma->bus_width =
		(1 << ((val >> MDC_GLOBAL_CONFIG_A_SYS_DAT_WIDTH_SHIFT) &
		       MDC_GLOBAL_CONFIG_A_SYS_DAT_WIDTH_MASK)) / 8;

	mdma->dma_dev.dev = &pdev->dev;
	mdma->dma_dev.chancnt = mdma->nr_channels;
	mdma->dma_dev.device_prep_slave_sg = mdc_prep_slave_sg;
	mdma->dma_dev.device_prep_dma_cyclic = mdc_prep_dma_cyclic;
	mdma->dma_dev.device_prep_dma_memcpy = mdc_prep_dma_memcpy;
	mdma->dma_dev.device_alloc_chan_resources = mdc_alloc_chan_resources;
	mdma->dma_dev.device_free_chan_resources = mdc_free_chan_resources;
	mdma->dma_dev.device_tx_status = mdc_tx_status;
	mdma->dma_dev.device_issue_pending = mdc_issue_pending;
	mdma->dma_dev.device_control = mdc_control;

	INIT_LIST_HEAD(&mdma->dma_dev.channels);
	for (i = 0; i < mdma->nr_channels; i++) {
		struct mdc_chan *mchan = &mdma->channels[i];

		mchan->mdma = mdma;
		mchan->chan_nr = i;
		mchan->irq = platform_get_irq(pdev, i);
		if (mchan->irq < 0)
			return mchan->irq;
		ret = devm_request_irq(&pdev->dev, mchan->irq, mdc_chan_irq,
				       IRQ_TYPE_LEVEL_HIGH,
				       dev_name(&pdev->dev), mchan);
		if (ret < 0)
			return ret;

		mchan->vc.desc_free = mdc_desc_free;
		vchan_init(&mchan->vc, &mdma->dma_dev);
	}

	mdma->desc_pool = dmam_pool_create(dev_name(&pdev->dev), &pdev->dev,
					   sizeof(struct mdc_hw_list_desc),
					   4, 0);
	if (!mdma->desc_pool)
		return -ENOMEM;

	ret = dma_async_device_register(&mdma->dma_dev);
	if (ret)
		return ret;

	ret = of_dma_controller_register(pdev->dev.of_node, mdc_of_xlate, mdma);
	if (ret) {
		dma_async_device_unregister(&mdma->dma_dev);
		return ret;
	}

	dev_info(&pdev->dev, "MDC with %d channels and %d threads\n",
		 mdma->nr_channels, mdma->nr_threads);

	return 0;
}

static int mdc_dma_remove(struct platform_device *pdev)
{
	struct mdc_dma *mdma = platform_get_drvdata(pdev);

	of_dma_controller_free(pdev->dev.of_node);
	dma_async_device_unregister(&mdma->dma_dev);

	return 0;
}

static struct platform_driver mdc_dma_driver = {
	.driver	= {
		.name	= "img-mdc-dma",
		.of_match_table = mdc_dma_of_match,
	},
	.probe		= mdc_dma_probe,
	.remove		= mdc_dma_remove,
};
module_platform_driver(mdc_dma_driver);

MODULE_DESCRIPTION("IMG Multi-threaded DMA Controller (MDC) driver");
MODULE_AUTHOR("Andrew Bresticker <abrestic@chromium.org>");
MODULE_LICENSE("GPL v2");
