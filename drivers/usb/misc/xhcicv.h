/* SPDX-License-Identifier: (GPL-2.0+) */
/*
 * XHCI Compliance Driver - Data structures and declarations
 *
 * Copyright (C) 2026 USB-IF
 * Author: USB-IF <admin@usb.org>
 */

#ifndef _XHCICV_H
#define _XHCICV_H

#include <linux/of.h>
#include <linux/miscdevice.h>
#include <linux/types.h>
#include <linux/platform_device.h>
#include <linux/irqreturn.h>
#include <linux/io.h>
#include <linux/kfifo.h>

/* Macro defines */

#define XHCI_MAX_INTR		1024

/* Max interrupter numbers queued for IOCTL_XHCI_WAIT_FOR_INTERRUPT */
#define XHCICV_INTR_FIFO_SIZE	512

#define USBSTS_HCE		BIT(12)
#define USBSTS_EINT		BIT(3)
#define USBSTS_HSE		BIT(2)
#define IMAN_IP			BIT(0)
#define TRB_CYCLE		BIT(0)

/* TRB Type definitions */
#define TRB_PORT_STATUS          34
#define TRB_TYPE_MASK		(GENMASK(15, 10))

/* XHCI Reg offsets */
#define HCIVERSION_REG_OFFSET	0x2
#define DB_REG_OFFSET		0x14
#define RUNTIME_REG_OFFSET	0x18
#define XHCI_INTR_REG_OFFSET	0x20
#define RUNTIME_REG_OFFSET_MASK	(~0x1f)
#define DB_REG_OFFSET_MASK	(~0x3)
#define HCSPARAMS1_REG_OFFSET	0x4
#define HCS_MAX_INTRS		GENMASK(18, 8)

#define XHCI_INTR_REG_SIZE		32
#define XHCI_INTR_REG_ERST_SIZE_OFFSET	0x08
#define XHCI_INTR_REG_ERSTBA_OFFSET	0x10
#define XHCI_INTR_REG_ERDP_OFFSET	0x18
#define XHCI_ERST_MASK			0xffff
#define XHCI_ERSTBA_RSVD		0x3f
#define XHCI_ERDP_MASK			(GENMASK_ULL(63, 4))
#define XHCI_IMAN_IE_SHIFT		0x1	/* BIT 1 */
#define XHCI_USBCMD_INTE_SHIFT	0x2	/* BIT 2 */
#define XHCI_ERDP_EHB_MASK		0x8
#define XHCI_USBSTS_OFFSET		0x4

/* Event ring related constants */
#define XHCICV_NUM_EVENT_RING_SEG	1
#define XHCICV_TRB_SIZE				16
#define XHCICV_NUM_EVENT_TRBS		64

/* Struct definitions */

/* Enum for register types in XHCI */
enum xhci_reg_type {
	XHCI_CAP,
	XHCI_OP,
	XHCI_RUNTIME,
	XHCI_DOORBELL,
	XHCI_ABS_OFFSET
};

struct xhcicv_trb {
	__le32 field[4];
};

/*
 * struct xhcicv_erst_entry - Event ring segment table entry
 */
struct xhcicv_erst_entry {
	__le64	seg_addr;
	__le32	seg_size;
	__le32	rsvd;
};

/*
 * struct xhcicv_erst - Event ring segment table
 */
struct xhcicv_erst {
	struct xhcicv_erst_entry *entries;
	unsigned int num_entries;
	dma_addr_t erst_dma_addr;
	unsigned int erst_size;
};

/**
 * struct xhcicv_event_ring - Event ring info
 * @base_va: Virtual address of Event ring base
 * @base_phy_addr: Physical address of event ring base
 * @dequeue: Event ring dequeue pointer
 * @cycle_state: Cycle bit status
 */
struct xhcicv_event_ring {
	void *base_va;
	dma_addr_t base_phy_addr;
	struct xhcicv_trb *dequeue;
	int cycle_state;
};

/**
 * struct xhcicv_interrupter - Interrupter related data struct
 * @irq: IRQ number associated with the interrupter
 * @index: Interrupter number, equal to the IRQ vector index
 * @ir_set: Base address of interrupt register set
 * @erst: Event ring segment table for the interrupter
 * @xhcicv: Pointer to main data struct. Used from IRQ handler
 */
struct xhcicv_interrupter {
	int irq;
	u16 index;
	void __iomem *ir_set;
	struct xhcicv_event_ring *event_ring;
	struct xhcicv_erst erst;
	struct xhcicv *xhcicv;
};

/**
 * struct xhcicv - XHCI Compliance driver main data structure
 * @dev: Device struct
 * @plat_data: Private platform specific data pointer
 * @xhc_base: Base address of XHCI register space
 * @cap_regs: Capability registers base address
 * @op_regs: Operational registers base address
 * @runtime_regs: Runtime registers base address
 * @db_regs: Doorbell registers base address
 * @id: Device id string used in naming of char dev
 * @misc: Misc device data struct
 * @lock: Synchronization mutex for driver data
 * @completion: Needed for synchronization between event ring IRQ
 *	handler and event dequeue
 * @ir: Array of pointers to interrupter data struct
 */
struct xhcicv {
	struct device *dev;
	void *plat_data;
	void __iomem *xhc_base;
	void __iomem *cap_regs;
	void __iomem *op_regs;
	void __iomem *runtime_regs;
	void __iomem *db_regs;
	int id;
	struct miscdevice misc;
	struct completion completion;
	struct xhcicv_interrupter *ir[XHCI_MAX_INTR];
	spinlock_t intr_lock;
	wait_queue_head_t intr_wait;
	DECLARE_KFIFO(intr_fifo, u16, XHCICV_INTR_FIFO_SIZE);
};

/* Function declarations */
int xhcicv_init(struct xhcicv *xhcicv, const char *dev_name);
void xhcicv_exit(struct xhcicv *xhcicv);

irqreturn_t xhcicv_handle_irq(int irq, void *interrupter);
u16 xhcicv_get_host_controller_interface(struct xhcicv *xhcicv);
int xhcicv_clear_portstatus_event(struct xhcicv *xhcicv, u32 interrupter);

/* IOCTL functions */
int xhcicv_read_write_register32(struct xhcicv *xhcicv, unsigned long arg, bool read);
int xhcicv_read_write_register64(struct xhcicv *xhcicv, unsigned long arg, bool read);
int xhcicv_allocate_buffer(struct xhcicv *xhcicv, unsigned long arg);
int xhcicv_free_buffer(struct xhcicv *xhcicv, unsigned long arg);
int xhcicv_read_buffer(struct xhcicv *xhcicv, unsigned long arg);
int xhcicv_write_buffer(struct xhcicv *xhcicv, unsigned long arg);
int xhcicv_create_event_ring(struct xhcicv *xhcicv);
int xhcicv_remove_event_ring(struct xhcicv *xhcicv);
int xhcicv_get_event_trb(struct xhcicv *xhcicv, unsigned long arg);
int xhcicv_wait_for_interrupt(struct xhcicv *xhcicv, unsigned long arg);

#endif /* _XHCICV_H */
