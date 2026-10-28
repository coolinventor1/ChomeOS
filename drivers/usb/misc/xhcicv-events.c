// SPDX-License-Identifier: (GPL-2.0+)
/*
 *
 * XHCI Compliance Driver - Events handling
 *
 * Copyright (C) 2026 USB-IF
 * Author: USB-IF <admin@usb.org>
 */

#include <linux/device.h>
#include <linux/completion.h>
#include <linux/jiffies.h>
#include <linux/dma-mapping.h>
#include <linux/align.h>
#include <linux/bitfield.h>

#include "xhcicv.h"
#include "xhcicv-ioctl.h"

irqreturn_t xhcicv_handle_irq(int irq, void *interrupter)
{
	struct xhcicv_interrupter *ir = interrupter;
	struct xhcicv *xhcicv = ir->xhcicv;
	uint32_t usbsts = 0;
	uint32_t iman = 0;

	usbsts = readl(xhcicv->op_regs + XHCI_USBSTS_OFFSET);

	if ((usbsts == ~(uint32_t)0) || (usbsts & (USBSTS_HCE | USBSTS_HSE))) {
		dev_err(xhcicv->dev, "Host controller in bad state USBSTS: %x", usbsts);
		return IRQ_HANDLED;
	}

	iman = readl(ir->ir_set);
	dev_info(xhcicv->dev, "IRQ:%d - usbsts:0x%x, iman:0x%x", irq, usbsts, iman);

	if (ir->event_ring) {
		usbsts |= USBSTS_EINT;
		writel(usbsts, xhcicv->op_regs + XHCI_USBSTS_OFFSET);
	}
	iman |= IMAN_IP;
	writel(iman, ir->ir_set);

	spin_lock(&xhcicv->intr_lock);

	if (kfifo_is_full(&xhcicv->intr_fifo)) {
		kfifo_skip(&xhcicv->intr_fifo);
	}

	kfifo_put(&xhcicv->intr_fifo, ir->index);
	spin_unlock(&xhcicv->intr_lock);
	wake_up_interruptible(&xhcicv->intr_wait);

	complete(&xhcicv->completion);

	return IRQ_HANDLED;
}

static uint8_t get_event_trb_type(struct xhcicv_trb *trb)
{
	return FIELD_GET(TRB_TYPE_MASK, le32_to_cpu(trb->field[3]));
}

static bool unhandled_event_trb(struct xhcicv_event_ring *event_ring)
{
	return ((le32_to_cpu(event_ring->dequeue->field[3]) & TRB_CYCLE) == event_ring->cycle_state);
}

static void update_dequeue_ptr(struct xhcicv_event_ring *event_ring)
{
	if (event_ring->dequeue == &((struct xhcicv_trb *)event_ring->base_va)[XHCICV_NUM_EVENT_TRBS - 1]) {
		event_ring->cycle_state ^= 1;
		event_ring->dequeue = (struct xhcicv_trb *) event_ring->base_va;
	} else {
		event_ring->dequeue++;
	}
}

static void xhcicv_update_erdp_dequeue(struct xhcicv_interrupter *ir)
{
	struct xhcicv_event_ring *event_ring = ir->event_ring;
	struct xhcicv *xhcicv = ir->xhcicv;
	uint64_t erdp = 0;
	uint32_t erdp_offset = 0;

	erdp = readq(ir->ir_set + XHCI_INTR_REG_ERDP_OFFSET);
	erdp_offset = event_ring->dequeue - (struct xhcicv_trb *)event_ring->base_va;
	dev_dbg(xhcicv->dev, "ERDP: 0x%llx, Current Offset: %u", erdp, erdp_offset);

	erdp = ((event_ring->base_phy_addr +
		(erdp_offset * sizeof(struct xhcicv_trb))) & XHCI_ERDP_MASK) | XHCI_ERDP_EHB_MASK;
	dev_dbg(xhcicv->dev, "Updating ERDP:0x%llx", erdp);
	writeq(erdp, ir->ir_set + XHCI_INTR_REG_ERDP_OFFSET);
}

u16 xhcicv_get_host_controller_interface(struct xhcicv *xhcicv)
{
	return readw(xhcicv->cap_regs + HCIVERSION_REG_OFFSET);
}

int xhcicv_clear_portstatus_event(struct xhcicv *xhcicv, u32 interrupter)
{
	const int intr_num = 0;
	struct xhcicv_event_ring *event_ring = xhcicv->ir[intr_num]->event_ring;
	uint32_t event_count = 0;
	int status = 0;

	while (unhandled_event_trb(event_ring)) {
		dev_dbg(xhcicv->dev, "Event TRB: 0x%x 0x%x 0x%x 0x%x",
					event_ring->dequeue->field[0],
					event_ring->dequeue->field[1],
					event_ring->dequeue->field[2],
					event_ring->dequeue->field[3]);
		if (get_event_trb_type(event_ring->dequeue) == TRB_PORT_STATUS) {
			update_dequeue_ptr(event_ring);
			event_count++;
		} else {
			dev_dbg(xhcicv->dev, "Different TRB Type: %u found...Exiting",
						get_event_trb_type(event_ring->dequeue));
			break;
		}
	}

	if (event_count == 0) {
		dev_err(xhcicv->dev, "No Port Status Event found!");
		return -EINVAL;
	}

	reinit_completion(&xhcicv->completion);
	xhcicv_update_erdp_dequeue(xhcicv->ir[0]);

	if (status) {
		dev_err(xhcicv->dev, "Failed to clear Port Status Events");
		return status;
	}

	return 0;
}

int xhcicv_create_event_ring(struct xhcicv *xhcicv)
{
	const int intr_num = 0;
	struct xhcicv_interrupter *ir = xhcicv->ir[intr_num];
	struct xhcicv_erst_entry *entry;
	struct xhcicv_event_ring *event_ring;
	int status = 0;
	u32 usbcmd;
	u32 iman;

	if (!ir) {
		dev_err(xhcicv->dev, "ERROR: Interrupter struct not found!");
		return -EINVAL;
	}

	event_ring = devm_kzalloc(xhcicv->dev, sizeof(struct xhcicv_event_ring), GFP_KERNEL);
	if (!event_ring)
		return -ENOMEM;

	/* Create ERST for 1 EVENT Ring SEG */
	ir->erst.entries = dma_alloc_coherent(xhcicv->dev,
						sizeof(struct xhcicv_erst_entry) * XHCICV_NUM_EVENT_RING_SEG,
						&ir->erst.erst_dma_addr, GFP_KERNEL);
	if (!ir->erst.entries) {
		dev_err(xhcicv->dev, "Failed to allocate ERST buffer");
		status = -ENOMEM;
		goto free;
	}

	dev_info(xhcicv->dev, "INTR[%u]: ERST: Virt = 0x%llx, Phy: 0x%llx size=%lu",
				intr_num, (uint64_t)ir->erst.entries, ir->erst.erst_dma_addr,
				sizeof(struct xhcicv_erst_entry) * XHCICV_NUM_EVENT_RING_SEG);

	/* Create Event ring with 1 SEGMENT of 64 TRBs */
	event_ring->base_va = dma_alloc_coherent(xhcicv->dev, XHCICV_TRB_SIZE * XHCICV_NUM_EVENT_TRBS,
					&event_ring->base_phy_addr, GFP_KERNEL);
	if (!event_ring->base_va) {
		status = -ENOMEM;
		goto dma_free;
	}

	dev_info(xhcicv->dev, "INTR[%u]: EVENT RING: Virt = 0x%llx, Phy: 0x%llx size=%u",
					intr_num, (uint64_t)event_ring->base_va,
					event_ring->base_phy_addr,
					XHCICV_TRB_SIZE * XHCICV_NUM_EVENT_TRBS);

	/* Initialize entries here */
	ir->erst.num_entries = 1;
	ir->erst.erst_size = sizeof(struct xhcicv_erst_entry) * XHCICV_NUM_EVENT_RING_SEG;

	entry = ir->erst.entries;
	entry->seg_addr = event_ring->base_phy_addr;
	entry->seg_size = XHCICV_NUM_EVENT_TRBS;
	entry->rsvd = 0;

	event_ring->dequeue = event_ring->base_va;
	ir->event_ring = event_ring;

	/* Cycle state always starts with 1 */
	event_ring->cycle_state = 1;

	/* Enable interrupt */
	writel((XHCICV_NUM_EVENT_RING_SEG & XHCI_ERST_MASK), ir->ir_set + XHCI_INTR_REG_ERST_SIZE_OFFSET);
	writeq((ir->erst.erst_dma_addr & ~XHCI_ERSTBA_RSVD), ir->ir_set + XHCI_INTR_REG_ERSTBA_OFFSET);
	writeq((ir->event_ring->base_phy_addr & XHCI_ERDP_MASK), ir->ir_set + XHCI_INTR_REG_ERDP_OFFSET);

	/* Now enable interrupt */
	iman = readl(ir->ir_set);
	iman |= BIT(XHCI_IMAN_IE_SHIFT);
	writel(iman, ir->ir_set);

	usbcmd = readl(xhcicv->op_regs);
	usbcmd |= BIT(XHCI_USBCMD_INTE_SHIFT);
	writel(usbcmd, xhcicv->op_regs);

	return 0;

dma_free:
	dma_free_coherent(xhcicv->dev, (sizeof(struct xhcicv_erst_entry)) * XHCICV_NUM_EVENT_RING_SEG,
				ir->erst.entries, ir->erst.erst_dma_addr);
	ir->erst.entries = NULL;
free:
 	devm_kfree(xhcicv->dev, event_ring);
	return status;
}

int xhcicv_remove_event_ring(struct xhcicv *xhcicv)
{
	const int intr_num = 0;
	struct xhcicv_interrupter *ir = xhcicv->ir[intr_num];
	u32 usbcmd;
	u32 iman = 0;

	if (!ir) {
		dev_err(xhcicv->dev, "ERROR: Interrupt struct not found!");
		return -EINVAL;
	}

	usbcmd = readl(xhcicv->op_regs);
	usbcmd &= ~(BIT(XHCI_USBCMD_INTE_SHIFT));
	writel(usbcmd, xhcicv->op_regs);

	/* Disable interrupt */
	iman = readl(ir->ir_set);
	iman &= ~(BIT(XHCI_IMAN_IE_SHIFT));
	writel(iman, ir->ir_set);

	/* Set registers back to zero */
	writel(0UL, ir->ir_set + XHCI_INTR_REG_ERST_SIZE_OFFSET);
	writeq(0UL, ir->ir_set + XHCI_INTR_REG_ERSTBA_OFFSET);
	writeq(0UL, ir->ir_set + XHCI_INTR_REG_ERDP_OFFSET);

	dev_info(xhcicv->dev, "Removing INTR[%u]: ERST: Virt = 0x%llx, Phy: 0x%llx size=%lu",
				intr_num, (uint64_t)ir->erst.entries, ir->erst.erst_dma_addr,
				sizeof(struct xhcicv_erst_entry) * XHCICV_NUM_EVENT_RING_SEG);
	dev_info(xhcicv->dev, "Removing INTR[%u]: EVENT RING: Virt = 0x%llx, Phy: 0x%llx size=%u",
				intr_num, (uint64_t)ir->event_ring->base_va,
				ir->event_ring->base_phy_addr, XHCICV_TRB_SIZE * XHCICV_NUM_EVENT_TRBS);

	/* Free Event ring allocation */
	dma_free_coherent(xhcicv->dev, XHCICV_TRB_SIZE * XHCICV_NUM_EVENT_TRBS,
				ir->event_ring->base_va, ir->event_ring->base_phy_addr);
	devm_kfree(xhcicv->dev, ir->event_ring);
	ir->event_ring = NULL;

	/* Free ERST entries */
	dma_free_coherent(xhcicv->dev, (sizeof(struct xhcicv_erst_entry)) * XHCICV_NUM_EVENT_RING_SEG,
				ir->erst.entries, ir->erst.erst_dma_addr);

	/* Reset values */
	ir->erst.entries = NULL;
	ir->erst.num_entries = 0;
	ir->erst.erst_size = 0;
	ir->erst.erst_dma_addr = 0;

	return 0;
}

int xhcicv_get_event_trb(struct xhcicv *xhcicv, unsigned long arg)
{
	const int intr_num = 0;
	struct xhcicv_event_ring *event_ring = xhcicv->ir[intr_num]->event_ring;
	void __user *user_ptr = (void __user *)arg;
	struct xhcicv_event_trb event_trb;

	if (copy_from_user(&event_trb, user_ptr, sizeof(event_trb)))
		return -EFAULT;

	if (!wait_for_completion_timeout(&xhcicv->completion, msecs_to_jiffies(event_trb.timeout))) {
		dev_err(xhcicv->dev, "%s: Timeout waiting for Event Interrupt", __func__);
		return -ETIMEDOUT;
	}

	if (!unhandled_event_trb(event_ring)) {
		dev_err(xhcicv->dev, "No Event TRB found after getting interrupt");
		return -EIO;
	}

	dev_info(xhcicv->dev, "Event TRB: 0x%x 0x%x 0x%x 0x%x",
				event_ring->dequeue->field[0], event_ring->dequeue->field[1],
				event_ring->dequeue->field[2], event_ring->dequeue->field[3]);
	event_trb.trb_raw[0] = event_ring->dequeue->field[0];
	event_trb.trb_raw[1] = event_ring->dequeue->field[1];
	event_trb.trb_raw[2] = event_ring->dequeue->field[2];
	event_trb.trb_raw[3] = event_ring->dequeue->field[3];

	update_dequeue_ptr(event_ring);
	xhcicv_update_erdp_dequeue(xhcicv->ir[intr_num]);

	if (copy_to_user(user_ptr, &event_trb, sizeof(event_trb)))
		return -EFAULT;

	return 0;
}

/*
 * Wait for an interrupt and return the interrupter number of the oldest
 * queued event.
 *
 * If timeout_ms is zero, return immediately if the queue is empty.
 * Otherwise, wait up to timeout_ms for an interrupt to become available.
 * Interrupts are queued so that events are retained until consumed.
 */
int xhcicv_wait_for_interrupt(struct xhcicv *xhcicv, unsigned long arg)
{
	struct xhcicv_wait_for_interrupt params;
	void __user *user_ptr = (void __user *)arg;
	u16 index;
	long ret;

	if (copy_from_user(&params, user_ptr, sizeof(params))) {
		return -EFAULT;
	}

	ret = wait_event_interruptible_timeout(
		xhcicv->intr_wait,
		!kfifo_is_empty(&xhcicv->intr_fifo),
		msecs_to_jiffies(params.timeout_ms));

	if (ret < 0) {
		return ret;
	}

	if (!kfifo_out_spinlocked(&xhcicv->intr_fifo, &index, 1,
				  &xhcicv->intr_lock)) {
		return -ETIMEDOUT;
	}

	params.interrupter = index;

	if (copy_to_user(user_ptr, &params, sizeof(params))) {
		return -EFAULT;
	}

	return 0;
}
