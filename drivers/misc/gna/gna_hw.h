/* SPDX-License-Identifier: GPL-2.0-only */
/* Copyright(c) 2017-2021 Intel Corporation */

#ifndef __GNA_HW_H__
#define __GNA_HW_H__

#include <linux/bits.h>
#include <linux/bitfield.h>
#include <linux/interrupt.h>
#include <linux/io.h>

/* GNA MMIO registers */
#define GNA_MMIO_STS		0x80
#define GNA_MMIO_CTRL		0x84
#define GNA_MMIO_MCTL		0x88
#define GNA_MMIO_PTC		0x8C
#define GNA_MMIO_PSC		0x90
#define GNA_MMIO_BP		0xA0
#define GNA_MMIO_D0I3C		0xA8
#define GNA_MMIO_DESBASE	0xB0
#define GNA_MMIO_PWRCTRL	0xB2
#define GNA_MMIO_IBUFFS		0xB4

#define GNA_PT_ENTRY_SIZE		4
/* there are up to 1024 32-bit pointers in one page in Page Table (L1) */
#define GNA_PT_LENGTH           (PAGE_SIZE / GNA_PT_ENTRY_SIZE)

/* page entries alignment for correct HW prefetching */
#define GNA_PREFETCH_ALIGNMENT		64

/* additional page entries for correct HW prefetching */
#define GNA_PREFETCH_ENTRIES		32

/* minimum size of XNN layer descriptors in bytes (at least 1 layer) */
#define XNN_LYR_DSC_SIZE		(128)

#define GNA_VAMAXADDR_OFFSET		0x200

#define GNA_PGDIRN_OFFSET		0x210
#define GNA_PGDIRN_LEN			64
#define GNA_PGDIR_ENTRIES		1024 /* 32-bit page addresses */
#define GNA_PGDIR_INVALID		1

#define GNA_CTRL_START_ACCEL			BIT(0)
#define GNA_CTRL_ACTIVE_LIST_EN			BIT(1)
#define GNA_CTRL_ABORT_CLR_ACCEL		BIT(2)
#define GNA_CTRL_PAUSE_ACCEL			BIT(3)
#define GNA_CTRL_RESUME_ACCEL			BIT(4)
#define GNA_CTRL_OP_MODE		GENMASK(6, 5)
#define GNA_CTRL_COMP_INT_EN			BIT(8)
#define GNA_CTRL_BP_INT_EN				BIT(9)
#define GNA_CTRL_ERR_INT_EN				BIT(10)
#define GNA_CTRL_COMP_STATS_EN	GENMASK(15, 12)
#define GNA_CTRL_PM_OVER_POW_ON			BIT(16)
#define GNA_CTRL_PM_OVER_CLK_ON			BIT(17)
#define GNA_CTRL_PM_QUITE_IDLE_DIS		BIT(18)

struct gna_mmu_info {
	u32 vamax_size;
	u32 rsvd_size;
	u32 pd_size;
};

struct gna_desc_info {
	u32 rsvd_size;
	u32 cfg_size;
	u32 desc_size;
	struct gna_mmu_info mmu_info;
};

struct gna_private;
struct gna_compute_cfg;

irqreturn_t gna_interrupt(int irq, void *ctx);
void gna_abort_hw(struct gna_private *gna_priv);
bool gna_hw_perf_enabled(struct gna_private *gna_priv);
int gna_parse_hw_status(struct gna_private *gna_priv, u32 hw_status);
void gna_print_error_status(struct gna_private *gna_priv, u32 hw_status);
void gna_start_scoring(struct gna_private *gna_priv, void __iomem *addr,
		       struct gna_compute_cfg *compute_cfg);

#define gna_reg_read(addr, offset)		readl((addr) + (offset))
#define gna_reg_write(addr, offset, value)	writel((value), (addr) + (offset))

#endif // __GNA_HW_H__
