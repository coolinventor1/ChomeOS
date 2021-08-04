// SPDX-License-Identifier: (GPL-2.0-only OR BSD-3-Clause)
//
// Copyright(c) 2021 Mediatek Inc. All rights reserved.
//
// Authors: Allen-KH Cheng <allen-kh.cheng@mediatek.com>
//

/*
 * SOF Hardware interface for MTK 8195 audio DSP IP
 */

#include <linux/firmware.h>
#include <linux/of_platform.h>
#include <linux/of_address.h>
#include <linux/of_irq.h>
#include <linux/mailbox_controller.h>
#include <linux/mailbox_client.h>

#include <linux/module.h>
#include <sound/sof.h>
#include <sound/sof/xtensa.h>
#include "../adsp_ipc.h"
#include "../adsp_helper.h"
#include "mt8192-ipc.h"
#include "mt8192.h"


/* DSP MBOX driver */


void __iomem *va_reg;


static void mt8192_get_reply(struct snd_sof_dev *sdev)
{
	struct snd_sof_ipc_msg *msg = sdev->msg;
	struct sof_ipc_reply reply;
	int ret = 0;

	if (!msg) {
		dev_warn(sdev->dev, "unexpected ipc interrupt\n");
		return;
	}

	/* get reply */
	sof_mailbox_read(sdev, sdev->host_box.offset, &reply, sizeof(reply));

	if (reply.error < 0) {
		memcpy(msg->reply_data, &reply, sizeof(reply));
		ret = reply.error;
	} else {
		/* reply has correct size? */
		if (reply.hdr.size != msg->reply_size) {
			dev_err(sdev->dev, "error: reply expected %zu got %u bytes\n",
				msg->reply_size, reply.hdr.size);
			ret = -EINVAL;
		}

		/* read the message */
		if (msg->reply_size > 0)
			sof_mailbox_read(sdev, sdev->host_box.offset,
					 msg->reply_data, msg->reply_size);
	}

	msg->reply_error = ret;
}


static void mt8192_dsp_handle_reply(struct mtk_adsp_ipi *ipi)
{
	struct adsp_priv *priv = adsp_ipi_get_data(ipi);
	unsigned long flags;

	spin_lock_irqsave(&priv->sdev->ipc_lock, flags);
	mt8192_get_reply(priv->sdev);
	snd_sof_ipc_reply(priv->sdev, 0);
	spin_unlock_irqrestore(&priv->sdev->ipc_lock, flags);
}

static void mt8192_dsp_handle_request(struct mtk_adsp_ipi *ipi)
{
	struct adsp_priv *priv = adsp_ipi_get_data(ipi);
	u32 p; /* panic code */

	/* Read the message from the debug box. */
	sof_mailbox_read(priv->sdev, priv->sdev->debug_box.offset + 4, &p, sizeof(p));

	/* Check to see if the message is a panic code (0x0dead***) */
	if ((p & SOF_IPC_PANIC_MAGIC_MASK) == SOF_IPC_PANIC_MAGIC)
		snd_sof_dsp_panic(priv->sdev, p);
	else {
		snd_sof_ipc_msgs_rx(priv->sdev);

		/* tell DSP cmd is done */
		adsp_ipi_send(priv->sdev, ADSP_IPI_MBOX_RSP, ADSP_IPI_OP_RSP);
	}
}


static struct mtk_adsp_ipi_ops mt8192_ipi_dsp_reply = {
	.handle_recv		= mt8192_dsp_handle_reply,
};

static struct mtk_adsp_ipi_ops mt8192_ipi_dsp_request = {
	.handle_recv		= mt8192_dsp_handle_request,
};



static irqreturn_t mt8192_ipi_irq_handler(int irq, void *data)
{
	struct mbox_chan *ch = (struct mbox_chan *)data;
	struct adsp_mbox_ch_info *ch_info = ch->con_priv;
	u32 id = ch_info->id;
	u32 op = *(u32 *)DSP_MBOX_OUT_CMD(id);


	*(u32 *)DSP_MBOX_OUT_CMD_CLR(id) = op; /* clear DSP->CPU int */
	return IRQ_WAKE_THREAD;
}

static irqreturn_t mt8192_ipi_handler(int irq, void *data)
{
	struct mbox_chan *ch = (struct mbox_chan *)data;
	struct adsp_mbox_ch_info *ch_info = ch->con_priv;

	mbox_chan_received_data(ch, ch_info);

	return IRQ_HANDLED;
}

static struct mbox_chan *mt8192_mbox_xlate(struct mbox_controller *mbox,
					const struct of_phandle_args *sp)
{
	return &mbox->chans[sp->args[0]];
}

static int mt8192_mbox_startup(struct mbox_chan *chan)
{
	struct adsp_mbox_ch_info *ch_info = chan->con_priv;
	struct device *dev = chan->mbox->dev;
	struct snd_sof_dev *sdev;
	struct platform_device *pdev;
	int ret;
	int irq;
	char name[6] = {'m', 'b', 'o', 'x', ' ', 0};

	sdev = ch_info->priv->sdev;
	pdev = container_of(sdev->dev, struct platform_device, dev);

	name[4] = '0' + ch_info->id;

	irq = platform_get_irq_byname(pdev, name);

	if (irq < 0) {
		dev_err(sdev->dev, "Failed to get ipc irq\n");
		return -ENODEV;
	}

	ret = devm_request_threaded_irq(dev, irq,
					mt8192_ipi_irq_handler, mt8192_ipi_handler,
					IRQF_TRIGGER_NONE, name,
					chan);
	if (ret < 0) {
		dev_err(dev, "failed to request irq %d\n", irq);
	}

	va_reg = devm_ioremap(dev, PA_ADSP_CFGREG_RSV_RO_REG1, 0x40);
	writel(0xf, va_reg);

	return ret;
}

static int mt8192_mbox_send_data(struct mbox_chan *chan, void *data)
{
	struct adsp_mbox_ch_info *ch_info = chan->con_priv;

	*(u32 *)DSP_MBOX_IN_CMD(ch_info->id) = ch_info->ipi_op_val;
	return 0;
}

static void mt8192_mbox_shutdown(struct mbox_chan *chan)
{
	return;
}


static bool mt8192_mbox_last_tx_done(struct mbox_chan *chan)
{
	return true;
}

static const struct mbox_chan_ops adsp_mbox_chan_ops = {
	.send_data	= mt8192_mbox_send_data,
	.startup	= mt8192_mbox_startup,
	.shutdown	= mt8192_mbox_shutdown,
	.last_tx_done	= mt8192_mbox_last_tx_done,
};

int mt8192_mbox_init(struct snd_sof_dev *sdev)
{
	struct device *dev = sdev->dev;
	struct adsp_priv *priv = sdev->pdata->hw_pdata;
	struct mbox_controller *mbox;
	int ret;
	int i;

	mbox = devm_kzalloc(dev, sizeof(*mbox), GFP_KERNEL);

	if (!mbox)
		return -ENOMEM;

	priv->adsp_mbox = mbox;
	mbox->dev = dev;
	mbox->ops = &adsp_mbox_chan_ops;
	mbox->txdone_irq = false;
	mbox->txdone_poll = true;
	mbox->of_xlate = mt8192_mbox_xlate;
	mbox->num_chans = DSP_MBOX_NUM;
	mbox->chans = devm_kcalloc(mbox->dev, mbox->num_chans,
				sizeof(*mbox->chans), GFP_KERNEL);

	if (!mbox->chans) {
		dev_err(dev, "error: alloc memory for mbox chan\n");
		return -ENOMEM;
	}


	for (i = 0; i < mbox->num_chans; i++) {
		struct adsp_mbox_ch_info *ch_info;

		ch_info = devm_kzalloc(mbox->dev, sizeof(*ch_info), GFP_KERNEL);
		if (!ch_info) {
			dev_err(dev, "error: alloc memory for mbox chan %d data\n", i);
			return -ENOMEM;
		} else {
			ch_info->id = i;
			ch_info->priv = priv;
			mbox->chans[i].con_priv = ch_info;
		}
	}

	ret = mbox_controller_register(mbox);

	if (ret < 0) {
		dev_err(dev, "error: failed to register mailbox:%d\n", ret);
		return ret;
	}

	adsp_ipi_request(sdev, 0, &mt8192_ipi_dsp_reply);
	adsp_ipi_request(sdev, 1, &mt8192_ipi_dsp_request);

	return ret;
}






