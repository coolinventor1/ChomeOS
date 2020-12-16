// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2020 MediaTek Inc.
 */

#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/jiffies.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>

#include "apu_ipi_internal.h"
#include "apu_mbox.h"

#define _INBOX(_m)		(_m->mbox_base + 0x0)
#define _OUTBOX(_m)		(_m->mbox_base + 0x20)
#define _DUMMY(_m)		(_m->mbox_base + 0x40)
#define _INBOX_IRQ(_m)		(_m->mbox_base + 0xc0)
#define _OUTBOX_IRQ(_m)		(_m->mbox_base + 0xc4)
#define _INBOX_IRQ_MASK(_m)	(_m->mbox_base + 0xd0)
#define _OUTBOX_IRQ_MASK(_m)	(_m->mbox_base + 0xd8)


u32 g_apu_ipi_klog = 0;

static struct apu_mailbox {
	void *mbox_base;
	struct mutex inbox_lock;
	struct mutex isr_lock;
	apu_mailbox_handler handler;
	void *priv;
} *apu_mbox = NULL;

static unsigned int tx_serial_no = 0;
static unsigned int rx_serial_no = 0;

static irqreturn_t apu_mailbox_irq_handler(int irq, void *priv)
{
	struct apu_mailbox_hdr hdr;
	unsigned int i, val;

	for (i = 0; i < APU_MBOX_HDR_SLOTS; i++) {
		val = ioread32(_OUTBOX(apu_mbox) + i * APU_MBOX_SLOT_SIZE);
		((unsigned int *)&hdr)[i] = val;
	}

	ipi_flw_debug("id=%d, len=%d, serial_no=%u, csum=%x\n",
		      hdr.id, hdr.len, hdr.serial_no, hdr.csum);

	if (hdr.serial_no != rx_serial_no) {
		ipi_drv_err("unmatched serial_no: curr=%u, recv=%u\n",
			    rx_serial_no, hdr.serial_no);
	}
	rx_serial_no++;

	mutex_lock(&apu_mbox->isr_lock);

	if (apu_mbox->handler)
		apu_mbox->handler(&hdr, apu_mbox->priv);

	mutex_unlock(&apu_mbox->isr_lock);

	/* ack mailbox IRQ */
	iowrite32(ioread32(_OUTBOX_IRQ(apu_mbox)), _OUTBOX_IRQ(apu_mbox));

	return IRQ_HANDLED;
}

int apu_mailbox_register_handler(apu_mailbox_handler handler, void *priv)
{
	if (!handler) {
		ipi_drv_err("invalid handler.\n");
		return -EINVAL;
	}

	mutex_lock(&apu_mbox->isr_lock);

	if (apu_mbox->handler) {
		ipi_drv_err("handler already registered.\n");
		mutex_unlock(&apu_mbox->isr_lock);
		return -EBUSY;
	}

	apu_mbox->handler = handler;
	apu_mbox->priv = priv;

	mutex_unlock(&apu_mbox->isr_lock);

	return 0;
}
EXPORT_SYMBOL(apu_mailbox_register_handler);

void apu_mailbox_unregister_handler(void)
{
	mutex_lock(&apu_mbox->isr_lock);

	apu_mbox->handler = NULL;
	apu_mbox->priv = NULL;

	mutex_unlock(&apu_mbox->isr_lock);
}
EXPORT_SYMBOL(apu_mailbox_unregister_handler);

void apu_mailbox_write_reserved(unsigned int slot, unsigned int val)
{
	iowrite32(val, _DUMMY(apu_mbox) + slot);
}
EXPORT_SYMBOL(apu_mailbox_write_reserved);

int apu_mailbox_wait_inbox(void)
{
	unsigned long timeout;
	unsigned char irq, mask;

	timeout = jiffies + msecs_to_jiffies(1000);
	do {
		if (time_after(jiffies, timeout)) {
			ipi_drv_err("timeout.\n");
			return -ETIMEDOUT;
		}

		irq = ioread32(_INBOX_IRQ(apu_mbox));
		mask = ioread32(_INBOX_IRQ_MASK(apu_mbox));

	} while (irq & ~mask);

	return 0;
}
EXPORT_SYMBOL(apu_mailbox_wait_inbox);

void apu_mailbox_write_inbox(struct apu_mailbox_hdr *hdr)
{
	unsigned int i, val;

	mutex_lock(&apu_mbox->inbox_lock);

	hdr->serial_no = tx_serial_no++;

	ipi_flw_debug("id=%d, len=%d, serial_no=%u, csum=%x\n",
		      hdr->id, hdr->len, hdr->serial_no, hdr->csum);

	for (i = 0; i < APU_MBOX_HDR_SLOTS; i++) {
		val = ((unsigned int *)hdr)[i];
		iowrite32(val, _INBOX(apu_mbox) +  i * APU_MBOX_SLOT_SIZE);
	}

	mutex_unlock(&apu_mbox->inbox_lock);
}
EXPORT_SYMBOL(apu_mailbox_write_inbox);

void apu_mailbox_write_inbox_dummy(unsigned int id)
{
	struct apu_mailbox_hdr hdr;

	mutex_lock(&apu_mbox->inbox_lock);

	memset(&hdr, 0, sizeof(hdr));
	hdr.id = id;
	hdr.serial_no = tx_serial_no++;

	ipi_flw_debug("id=%d, len=%d, serial_no=%u, csum=%x\n",
		      hdr.id, hdr.len, hdr.serial_no, hdr.csum);

	apu_mailbox_write_inbox(&hdr);

	mutex_unlock(&apu_mbox->inbox_lock);
}
EXPORT_SYMBOL(apu_mailbox_write_inbox_dummy);

static int apu_mailbox_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct resource *res;
	int ret;

	apu_mbox = devm_kzalloc(dev, sizeof(struct apu_mailbox), GFP_KERNEL);
	if (!apu_mbox)
		return -ENOMEM;

	res = platform_get_resource_byname(pdev, IORESOURCE_MEM, "mbox_reg");
	if (!res) {
		ipi_drv_err("failed to probe mbox register.\n");
		return -EINVAL;
	}

	apu_mbox->mbox_base = devm_ioremap_nocache(dev, res->start,
						   res->end - res->start + 1);
	if (!apu_mbox->mbox_base) {
		ipi_drv_err("failed to map mbox registers.\n");
		return -ENODEV;
	}

	mutex_init(&apu_mbox->inbox_lock);
	mutex_init(&apu_mbox->isr_lock);

	/* setup inbox IRQ mask according to header size */
	iowrite32(~(1 << (APU_MBOX_HDR_SLOTS - 1)), _INBOX_IRQ_MASK(apu_mbox));
	ipi_hw_debug("INBOX_IRQ_MASK=%x\n",
		     ioread32(_INBOX_IRQ_MASK(apu_mbox)));

	ret = devm_request_threaded_irq(dev,
			platform_get_irq_byname(pdev, "mbox0_irq"),
			NULL, apu_mailbox_irq_handler, IRQF_ONESHOT,
			pdev->name, NULL);
	if (ret) {
		ipi_drv_err("failed to request IRQ, reg=%d\n", ret);
		goto mask_inbox_irq;
	}

	apu_mbox->handler = NULL;
	apu_mbox->priv = NULL;

	return 0;

mask_inbox_irq:
	iowrite32(0xff, _INBOX_IRQ_MASK(apu_mbox));

	return ret;
}

static int apu_mailbox_remove(struct platform_device *pdev)
{
	/* mask inbox IRQ */
	iowrite32(0xff, _INBOX_IRQ_MASK(apu_mbox));

	return 0;
}

static const struct of_device_id apu_mailbox_of_match[] = {
	{ .compatible	= "mediatek,apu_mailbox", },
	{ },
};

static struct platform_driver apu_mailbox_driver = {
	.probe	= apu_mailbox_probe,
	.remove	= apu_mailbox_remove,
	.driver	= {
		.name		= "apu_mailbox",
		.of_match_table	= of_match_ptr(apu_mailbox_of_match),
	},
};

module_platform_driver(apu_mailbox_driver);

MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("APU mailbox low-level driver");

