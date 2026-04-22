// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2022 MediaTek Corporation. All rights reserved.
 * Author: Allen-KH Cheng <allen-kh.cheng@mediatek.com>
 */

#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/kernel.h>
#include <linux/mailbox_controller.h>
#include <linux/module.h>
#include <linux/of_device.h>
#include <linux/platform_device.h>
#include <linux/slab.h>

struct mtk_adsp_mbox_priv {
	struct device *dev;
	struct mbox_controller mbox;
	void __iomem *va_mboxreg;
	const struct mtk_adsp_mbox_cfg *cfg;
	int irq;
};

struct mtk_adsp_mbox_cfg {
	u32 set_in;
	u32 set_out;
	u32 clr_in;
	u32 clr_out;
};

static inline struct mtk_adsp_mbox_priv *get_mtk_adsp_mbox_priv(struct mbox_controller *mbox)
{
	return container_of(mbox, struct mtk_adsp_mbox_priv, mbox);
}

static irqreturn_t mtk_adsp_mbox_irq(int irq, void *data)
{
	struct mbox_chan *chans = data;
	struct mtk_adsp_mbox_priv *priv = get_mtk_adsp_mbox_priv(chans[0].mbox);
	u32 op = readl(priv->va_mboxreg + priv->cfg->set_in);
	u32 cmd = readl(priv->va_mboxreg + priv->cfg->set_out);

	if (op || cmd)
		return IRQ_WAKE_THREAD;

	return IRQ_NONE;
}

static irqreturn_t mtk_adsp_mbox_isr(int irq, void *data)
{
	struct mbox_chan *chans = data;
	struct mtk_adsp_mbox_priv *priv = get_mtk_adsp_mbox_priv(chans[0].mbox);
	u32 op = readl(priv->va_mboxreg + priv->cfg->set_in);
	u32 cmd = readl(priv->va_mboxreg + priv->cfg->set_out);
	u32 msg = 0;

	if (op) {
		msg = op;
		mbox_chan_received_data(&chans[0], &msg);
		writel(op, priv->va_mboxreg + priv->cfg->clr_in);
	}

	if (cmd) {
		msg = cmd;
		mbox_chan_received_data(&chans[1], &msg);
		writel(cmd, priv->va_mboxreg + priv->cfg->clr_out);
	}

	return IRQ_HANDLED;
}

static int mtk_adsp_mbox_send_data(struct mbox_chan *chan, void *data)
{
	struct mtk_adsp_mbox_priv *priv = get_mtk_adsp_mbox_priv(chan->mbox);
	u32 *msg = data;
	u32 offset;

	if (chan == &priv->mbox.chans[0])
		offset = priv->cfg->set_in;
	else
		offset = priv->cfg->set_out;

	writel(*msg, priv->va_mboxreg + offset);

	return 0;
}

static int mtk_adsp_mbox_startup(struct mbox_chan *chan)
{
	return 0;
}

static void mtk_adsp_mbox_shutdown(struct mbox_chan *chan)
{
	struct mtk_adsp_mbox_priv *priv = get_mtk_adsp_mbox_priv(chan->mbox);

	synchronize_irq(priv->irq);

	/* Clear ADSP mbox command */
	writel(0xFFFFFFFF, priv->va_mboxreg + priv->cfg->clr_in);
	writel(0xFFFFFFFF, priv->va_mboxreg + priv->cfg->clr_out);
}

static const struct mbox_chan_ops mtk_adsp_mbox_chan_ops = {
	.send_data = mtk_adsp_mbox_send_data,
	.startup = mtk_adsp_mbox_startup,
	.shutdown = mtk_adsp_mbox_shutdown,
};

static int mtk_adsp_mbox_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	const struct mtk_adsp_mbox_cfg *cfg;
	struct mtk_adsp_mbox_priv *priv;
	struct mbox_controller *mbox;
	int ret, irq;

	cfg = of_device_get_match_data(dev);
	if (!cfg)
		return -EINVAL;

	priv = devm_kzalloc(dev, sizeof(*priv), GFP_KERNEL);
	if (!priv)
		return -ENOMEM;

	priv->va_mboxreg = devm_platform_ioremap_resource(pdev, 0);
	if (IS_ERR(priv->va_mboxreg))
		return PTR_ERR(priv->va_mboxreg);

	priv->dev = dev;
	priv->cfg = cfg;

	irq = platform_get_irq(pdev, 0);
	if (irq < 0)
		return irq;
	priv->irq = irq;

	mbox = &priv->mbox;
	mbox->dev = dev;
	mbox->chans = devm_kcalloc(dev, 2, sizeof(*mbox->chans), GFP_KERNEL);
	if (!mbox->chans)
		return -ENOMEM;

	mbox->num_chans = 2;
	mbox->ops = &mtk_adsp_mbox_chan_ops;

	ret = devm_request_threaded_irq(dev, irq, mtk_adsp_mbox_irq,
					mtk_adsp_mbox_isr, IRQF_TRIGGER_NONE,
					dev_name(dev), mbox->chans);
	if (ret < 0)
		return ret;

	ret = devm_mbox_controller_register(dev, mbox);
	if (ret < 0)
		return ret;

	platform_set_drvdata(pdev, priv);

	return 0;
}

static const struct mtk_adsp_mbox_cfg mt8196_adsp_mbox_cfg = {
	.set_in		= 0x0,
	.set_out	= 0x4,
	.clr_in		= 0x8,
	.clr_out	= 0xC,
};

static const struct of_device_id mtk_adsp_mbox_of_match[] = {
	{ .compatible = "mediatek,mt8196-adsp-mbox", .data = &mt8196_adsp_mbox_cfg },
	{},
};
MODULE_DEVICE_TABLE(of, mtk_adsp_mbox_of_match);

static struct platform_driver mtk_adsp_mbox_driver = {
	.probe = mtk_adsp_mbox_probe,
	.driver = {
		.name = "mtk-adsp-mbox",
		.of_match_table = mtk_adsp_mbox_of_match,
	},
};
module_platform_driver(mtk_adsp_mbox_driver);

MODULE_AUTHOR("Allen-KH Cheng <Allen-KH.Cheng@mediatek.com>");
MODULE_DESCRIPTION("MTK ADSP Mailbox Controller");
MODULE_LICENSE("GPL v2");
