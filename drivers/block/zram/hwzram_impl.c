/*
 *  Hardware Compressed RAM offload driver
 *
 *  Copyright (C) 2015 The Chromium OS Authors
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *  Sonny Rao <sonnyrao@chromium.org>
 *
 */

#ifdef CONFIG_HWZRAM_DEBUG
#define DEBUG
#endif

#include <asm/page.h>
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/idr.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/highmem.h>
#include <linux/kernel.h>
#include <linux/mm.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/of.h>
#include <linux/pci.h>
#include <linux/platform_device.h>
#include <linux/sched.h>
#include <linux/spinlock.h>
#include <linux/timer.h>
#include <asm/atomic.h>
#include <asm/cacheflush.h>
#include <asm/irqflags.h>
#include <asm/page.h>
#include "hwzram_impl.h"
#include "ufozip.h"

/* global ID number for zram devices */
static DEFINE_IDA(hwzram_ida);

/* list of all unclaimed hwzram devices */
static LIST_HEAD(hwzram_list);
static DEFINE_SPINLOCK(hwzram_list_lock);

static bool hwzram_force_non_coherent = true;
static bool hwzram_force_4B_reg_access = true;
static bool hwzram_force_timer = false;
static bool hwzram_enable_cinterp_ctrl = true;
static bool hwzram_force_atomic_decompress = false;

/*
 * TODO:
 *
 * use Decompression result write
 * support hash option
 * support client specified buffers or sizes
 * handle errors properly
 */

static bool inline hwzram_non_coherent(struct hwzram_impl *hwz)
{
	if (hwzram_force_non_coherent ||
	    hwz->need_cache_flush ||
	    hwz->need_cache_invalidate)
		return true;
	return false;
}

/* !!! hack allocator for now TODO(sonnyrao) fix this */
static dma_addr_t hwzram_alloc_size(struct hwzram_impl *hwz, uint16_t size,
				    gfp_t gfp_flags)
{
	unsigned int index = ffs(size) - 1 - ZRAM_MIN_SIZE_SHIFT;
	struct kmem_cache *cache = hwz->allocator->size_allocator[index];
	void *virt;

	pr_devel("[%s] %s %s size %u (idx %u) cache %p\n", current->comm,
		 hwz->name, __func__, size, index, cache);

	virt = kmem_cache_alloc(cache, gfp_flags);
	if (virt) {
		atomic64_inc(&hwz->allocator->size_count[index]);
		if (hwzram_non_coherent(hwz)) {
			dma_addr_t daddr = dma_map_single(hwz->dev,
							  virt,
							  size,
							  DMA_FROM_DEVICE);
			if (dma_mapping_error(hwz->dev, daddr)) {
				pr_err("%s: error dma mapping %p\n",
				       hwz->name, virt);
				kmem_cache_free(cache, virt);
				return 0;
			}
			return daddr;
		} else {
			return virt_to_phys(virt);
		}
	} else {
		pr_devel("[%s] %s %s size %u failed\n", current->comm,
			 __func__, hwz->name, size);
	}

	return 0;
}

void hwzram_impl_free_buffers(struct hwzram_impl *hwz, phys_addr_t *bufs)
{
	int i;
	phys_addr_t addr;
	uint16_t size;
	int index;
	struct kmem_cache *cache;

	for (i = 0; i < HWZRAM_MAX_BUFFERS_USED; i++) {
		addr = bufs[i];
		if (!addr)
			continue;
		size = ENCODED_ADDR_TO_SIZE(addr);
		addr = ENCODED_ADDR_TO_PHYS(addr);
		BUG_ON(!size);
		index = ffs(size) - 1 - ZRAM_MIN_SIZE_SHIFT;
		cache = hwz->allocator->size_allocator[index];

		pr_devel("%s: freeing encoded %pa size %u addr %pa "
			" cache %p\n",
			__func__, &bufs[i], size, &addr, cache);

		bufs[i] = 0;
		kmem_cache_free(cache, phys_to_virt(addr));
		atomic64_dec(&hwz->allocator->size_count[index]);
	}
}
EXPORT_SYMBOL(hwzram_impl_free_buffers);

static void hwzram_impl_free_fifos(struct hwzram_impl *hwz, phys_addr_t *bufs)
{
	int i;
	phys_addr_t addr;
	uint16_t size;
	int index;
	struct kmem_cache *cache;

	for (i = 0; i < HWZRAM_MAX_BUFFERS_USED; i++) {
		addr = bufs[i];
		if (!addr)
			continue;
		size = ENCODED_ADDR_TO_SIZE(addr);
		addr = ENCODED_ADDR_TO_PHYS(addr);
		BUG_ON(!size);
		index = ffs(size) - 1 - ZRAM_MIN_SIZE_SHIFT;
		cache = hwz->allocator->size_allocator[index];

		pr_devel("%s: freeing encoded %pa size %u addr %pa cache %p\n",
			__func__, &bufs[i], size, &addr, cache);

		/* convert to phys */
		if (hwzram_non_coherent(hwz)) {
			dma_addr_t daddr = addr;

			addr = dma_to_phys(hwz->dev, daddr);
			dma_unmap_single(hwz->dev, daddr, size,
					DMA_FROM_DEVICE);
		}

		kmem_cache_free(cache, phys_to_virt(addr));
		atomic64_dec(&hwz->allocator->size_count[index]);
	}
}

/* TODO(sonnyrao) when using non-hacky allocator need to count fragmentation */
uint64_t hwzram_impl_get_total_used(struct hwzram_impl *hwz)
{
	int i;
	uint64_t tmp, total = 0;
	for (i = 0; i < ZRAM_NUM_OF_POSSIBLE_SIZES; i++) {
		tmp = atomic64_read(&hwz->allocator->size_count[i]);
		pr_devel("%s: size(%u) count 0x%llx total 0x%llx\n",
			 __func__,
			 (1 << (i + ZRAM_MIN_SIZE_SHIFT)),
			 tmp,
			 (tmp << (i + ZRAM_MIN_SIZE_SHIFT)));
		total += tmp << (i + ZRAM_MIN_SIZE_SHIFT);
	}
	pr_devel("%s: returning 0x%llx\n", __func__, total);
	return total;
}
EXPORT_SYMBOL(hwzram_impl_get_total_used);

static void hwzram_allocator_destroy(struct hwzram_impl_allocator *allocator)
{
	int j;
	for (j = 0 ; j < ZRAM_NUM_OF_POSSIBLE_SIZES; j++)
		if (allocator->size_allocator[j])
			kmem_cache_destroy(allocator->size_allocator[j]);
}

static int hwzram_allocator_init(struct hwzram_impl_allocator *allocator,
				 unsigned int id)
{
	int i;

	memset(allocator, 0, sizeof(*allocator));
	/* one slab for each possible size 64 through 4096 */
	for (i = 0; i < ZRAM_NUM_OF_POSSIBLE_SIZES; i++) {
		char name[32];
		unsigned int size = 1 << (i + ZRAM_MIN_SIZE_SHIFT);
		snprintf(name, 32, "hwzram-%u-size-%u", id, size);
		allocator->size_allocator[i] = kmem_cache_create(name,
								 size, size,
							      SLAB_CACHE_DMA |
							      SLAB_HWCACHE_ALIGN,
							      NULL);
		if (!allocator->size_allocator[i]) {
			pr_err("unable to create alloctor for size %u\n", size);
			hwzram_allocator_destroy(allocator);

			return -1;

		}
		atomic64_set(&allocator->size_count[i], 0);
		pr_devel("created slab %s at %p\n", name,
			 allocator->size_allocator[i]);
	}

	return 0;
}

void hwzram_write_register(struct hwzram_impl *hwz, unsigned int offset,
				  uint64_t val)
{
	if (hwz->decompr_reg_offset &&
	    offset >= ZRAM_DECOMPR_REGS)
		offset += hwz->decompr_reg_offset;

	if (!hwz->full_width_reg_access) {
		volatile uint32_t *lo = (uint32_t *)&hwz->regs[offset];
		volatile uint32_t *hi = (uint32_t *)&hwz->regs[offset +
						     sizeof(uint32_t)];
		writel(val >> 32ULL, hi);
		writel(val & 0xFFFFFFFFULL, lo);
	} else {
#if defined(writeq)
		volatile uint64_t *reg = (uint64_t*)&hwz->regs[offset];
		writeq(val, reg);
#endif
	}
}
EXPORT_SYMBOL(hwzram_write_register);

uint64_t hwzram_read_register(struct hwzram_impl *hwz,
				     unsigned int offset)
{
	uint64_t ret;

	if (hwz->decompr_reg_offset &&
	    offset >= ZRAM_DECOMPR_REGS)
		offset += hwz->decompr_reg_offset;

	if (!hwz->full_width_reg_access) {
		volatile uint32_t *lo = (uint32_t*)(hwz->regs + offset);
		volatile uint32_t *hi = (uint32_t*)(hwz->regs + offset +
					   sizeof(uint32_t));
		ret = (uint64_t)readl(hi) << 32ULL;
		ret |= (uint64_t)readl(lo);
	} else {
#if defined(readq)
		ret = readq(hwz->regs + offset);
#endif
	}

	return ret;
}
EXPORT_SYMBOL(hwzram_read_register);

static void hwzram_impl_dump_regs(struct hwzram_impl *hwz)
{
	unsigned int offset = 0;
	pr_info("%s: dump_regs: global\n", hwz->name);
	for (offset = ZRAM_HWID; offset <= ZRAM_ERR_MSK; offset += 8)
		pr_info("%s: 0x%03X: 0x%016llX\n", hwz->name, offset,
			hwzram_read_register(hwz, offset));

	if (hwz->decompr_reg_offset) {
		pr_info("%s: dump_regs: global (decompression)\n", hwz->name);
		for (offset = ZRAM_HWID; offset <= ZRAM_ERR_MSK; offset += 8)
			pr_info("%s: 0x%03X: 0x%016llX\n", hwz->name, offset,
				hwzram_read_register(hwz, offset +
						     hwz->decompr_reg_offset));
	}

	pr_info("%s: dump_regs: compression\n", hwz->name);
	for (offset = ZRAM_CDESC_LOC; offset <= ZRAM_CINTERP_CTRL; offset += 8)
		pr_info("%s: 0x%03X: 0x%016llX\n", hwz->name, offset,
			hwzram_read_register(hwz, offset));

	pr_info("%s: dump_regs: vendor\n", hwz->name);
	for (offset = ZRAM_BUSCFG; offset <= 0x118; offset += 8)
		pr_info("%s: 0x%03X: 0x%016llX\n", hwz->name, offset,
			hwzram_read_register(hwz, offset));

	if (hwz->decompr_reg_offset) {
		pr_info("%s: dump_regs: vendor (decompression)\n", hwz->name);
		for (offset = ZRAM_BUSCFG; offset <= 0x118; offset += 8)
			pr_info("%s: 0x%03X: 0x%016llX\n", hwz->name, offset,
				hwzram_read_register(hwz, offset +
					hwz->decompr_reg_offset));
	}

}

static void convert_desc1(struct compr_desc_0 *dest,
			  struct compr_desc_1 *src,
			  dma_addr_t src_copy)
{
	int i;

	dest->hash = src->u1.hash;
	dest->compr_len = src->u2.status.compressed_size;
	dest->buf_sel = src->u2.status.buf_sel;
	/*
	 * for type 1 descriptors the source gets clobbered
	 * so we have to use a copy from the completion struct
	 */
	dest->u1.src_addr = src_copy;
	dest->u1.s1.status = src->u2.status.status;
	dest->u1.s1.intr_request = src->u2.status.interrupt_request;


	for (i = 0 ; i < ZRAM_NUM_OF_FREE_BLOCKS; i++)
		dest->dst_addr[i] = src->dst_addr[i] << 5;
}

static void hwzram_impl_fifo_cleanup(struct hwzram_impl *hwz)
{
	int i;
	void *p;
	struct compr_desc_0 *desc;
	struct compr_desc_0 tmp;
	struct compr_desc_1 *desc1 = NULL;

	for (i = 0 ; i < hwz->fifo_size; i++) {
		p = hwz->fifo + (i * hwz->descriptor_size);
		if (hwz->descriptor_type) {
			/* convert back to desc0 so addresses aren't shifted */
			convert_desc1(&tmp, p, 0);
			desc = &tmp;
			desc1 = p;
		} else {
			desc = p;
		}
		hwzram_impl_free_fifos(hwz,
					 (phys_addr_t *)desc->dst_addr);

		/* clean up descriptor memory just for paranoia */
		if (hwz->descriptor_type)
			memset(desc1->dst_addr, 0, sizeof(*(desc1->dst_addr)) *
			       ZRAM_NUM_OF_FREE_BLOCKS);
		else
			memset(desc->dst_addr, 0, sizeof(*(desc->dst_addr)) *
			       ZRAM_NUM_OF_FREE_BLOCKS);
	}
}

static void update_complete_index(struct hwzram_impl *hwz, bool update_int_idx);

static void hwzram_impl_rearm_timer(struct hwzram_impl *hwz)
{
	if (hwz->need_timer) {
		pr_devel("%s: %s: timer expires 0x%lx mod to 0x%lx\n",
			 hwz->name, __func__, hwz->timer.expires,
			 jiffies + HWZRAM_TIMER_DELAY);
		if (timer_pending(&hwz->timer)) {
			pr_devel("%s %s pending\n", hwz->name, __func__);
			mod_timer(&hwz->timer, jiffies + HWZRAM_TIMER_DELAY);
		} else {
			hwz->timer.expires = jiffies + HWZRAM_TIMER_DELAY;
			add_timer(&hwz->timer);
		}
	}
}

static void abort_incomplete_descriptors(struct hwzram_impl *hwz)
{
	uint16_t new_complete_index, masked_write_index;
	int i;

	masked_write_index = hwz->write_index & hwz->fifo_index_mask;
	new_complete_index = (hwzram_read_register(hwz, ZRAM_CDESC_CTRL) &
			      ZRAM_CDESC_CTRL_COMPLETE_IDX_MASK) &
		hwz->fifo_index_mask;

	for (i = new_complete_index; i != masked_write_index;
	     i = (i + 1) & hwz->fifo_index_mask) {
		struct hwzram_impl_completion *cmpl = hwz->completions[i];
		if (cmpl) {
			cmpl->compr_status = HWZRAM_ERROR_HALTED;
			cmpl->callback(cmpl);
			hwz->completions[i] = NULL;
		}
	}
}

static void hwzram_impl_put_decompr_index(struct hwzram_impl *hwz, int index);
static void hwzram_impl_complete_decompression(struct hwzram_impl *hwz,
					       int index)
{
	int i;
	struct hwzram_impl_completion *cmpl = hwz->decompr_completions[index];
	uint64_t dest_data = hwzram_read_register(hwz, ZRAM_DCMD_DEST(index));
	unsigned int status = ZRAM_DCMD_DEST_STATUS(dest_data);

	BUG_ON(!cmpl);
	cmpl->decompr_status = status;
	atomic64_inc(&hwz->stats->total_decompr_commands);

	pr_devel("%s: [%u] status = %u\n",
		 hwz->name, index, status);

	if (status != HWZRAM_DCMD_DECOMPRESSED) {
		pr_err("%s: bad status 0x%x\n", hwz->name, status);
		hwzram_impl_dump_regs(hwz);
	}

	if (hwz->need_cache_invalidate || hwzram_force_non_coherent) {
		dma_sync_single_range_for_cpu(hwz->dev,
					      cmpl->daddr, 0,
					      UNCOMPRESSED_BLOCK_SIZE,
					      DMA_FROM_DEVICE);
	}

	if (hwzram_non_coherent(hwz)) {
		for (i = 0; i < HWZRAM_MAX_BUFFERS_USED; i++) {
			if (!cmpl->dma_bufs[i])
				continue;

			dma_unmap_single(hwz->dev,
					 ENCODED_ADDR_TO_PHYS(cmpl->dma_bufs[i]),
					 ENCODED_ADDR_TO_SIZE(cmpl->dma_bufs[i]),
					 DMA_TO_DEVICE);
		}
	}

	if (cmpl->daddr) {
		dma_unmap_page(hwz->dev, cmpl->daddr, UNCOMPRESSED_BLOCK_SIZE,
			DMA_FROM_DEVICE);
	}

	hwzram_impl_put_decompr_index(hwz, index);
	cmpl->callback(cmpl);

	return;
}

static void hwzram_impl_timer_fn(unsigned long data)
{
	struct hwzram_impl *hwz = (void *)data;
	u64 compr, decompr, error, decompr_error = 0;
	unsigned long flags;
	int i;

	compr   = hwzram_read_register(hwz, ZRAM_INTRP_STS_CMP);
	decompr = hwzram_read_register(hwz, ZRAM_INTRP_STS_DCMP +
				       hwz->decompr_reg_offset);
	error   = hwzram_read_register(hwz, ZRAM_INTRP_STS_ERROR);
	if (hwz->decompr_reg_offset)
		decompr_error = hwzram_read_register(hwz, ZRAM_INTRP_STS_ERROR +
						     hwz->decompr_reg_offset);


	pr_devel("%s: (%s) error 0x%llx compr 0x%llx decompr 0x%llx "
		 "decompr_error 0x%llx\n",
		 hwz->name, __func__, (unsigned long long)error,
		 (unsigned long long)compr, (unsigned long long)decompr,
		 (unsigned long long)decompr_error);

	/* !!! if error handle errors */
	if (error || decompr_error) {
		pr_err("%s: error interrupt was active\n", hwz->name);
		hwzram_impl_dump_regs(hwz);
		return;
	}

	if (decompr) {
		hwzram_write_register(hwz, ZRAM_INTRP_STS_DCMP,
				      (unsigned long long)decompr);
		for (i = 0; i < hwz->decompr_cmd_count; i++) {
			if (decompr & (1 << i))
				hwzram_impl_complete_decompression(hwz, i);
		}
		/* !!! handle late interrupts ? */
	}

	if (hwzram_impl_supports_compr(hwz)) {
		if (compr)
			hwzram_write_register(hwz, ZRAM_INTRP_STS_CMP, compr);

		spin_lock_irqsave(&hwz->fifo_lock, flags);
		error = hwzram_read_register(hwz, ZRAM_ERR_COND);
		if (error) {
			pr_err("%s: error condition interrupt non-zero 0x%llx\n",
			       hwz->name, (u64)error);
			hwzram_impl_dump_regs(hwz);
			abort_incomplete_descriptors(hwz);
			spin_unlock_irqrestore(&hwz->fifo_lock, flags);
			return;
		}

		/* need a loop since we can race with interrupt clearing */
		do {
			/* clear interrupt first, then process */
			hwzram_write_register(hwz, ZRAM_INTRP_STS_CMP, compr);
			update_complete_index(hwz, true);
		} while ((compr = hwzram_read_register(hwz, ZRAM_INTRP_STS_CMP)));

		if ((hwz->need_timer) && (hwz->write_index != hwz->complete_index))
			hwzram_impl_rearm_timer(hwz);

		spin_unlock_irqrestore(&hwz->fifo_lock, flags);
	}
}

static irqreturn_t hwzram_impl_shared_irq(int irq, void *data)
{
	pr_devel("%s irq %d\n", __func__, irq);
	hwzram_impl_timer_fn((unsigned long)data);
	return IRQ_HANDLED;
}

static irqreturn_t hwzram_impl_error_irq(int irq, void *data)
{
	pr_devel("%s irq %d\n", __func__, irq);
	hwzram_impl_timer_fn((unsigned long)data);
	return IRQ_HANDLED;
}

static irqreturn_t hwzram_impl_compr_irq(int irq, void *data)
{
	struct hwzram_impl *hwz = data;
	u64 compr,error;
	unsigned long flags;

	compr   = hwzram_read_register(hwz, ZRAM_INTRP_STS_CMP);

	pr_devel("%s: (%s) irq %d compr 0x%llx\n",
		 hwz->name, __func__, irq, (unsigned long long)compr);

	if (compr)
		hwzram_write_register(hwz, ZRAM_INTRP_STS_CMP, compr);

	spin_lock_irqsave(&hwz->fifo_lock, flags);
	error = hwzram_read_register(hwz, ZRAM_ERR_COND);
	if (error) {
		pr_err("%s: error condition interrupt non-zero 0x%llx\n",
		       hwz->name, (u64)error);
		hwzram_impl_dump_regs(hwz);
		abort_incomplete_descriptors(hwz);
		spin_unlock_irqrestore(&hwz->fifo_lock, flags);
		return IRQ_HANDLED;
	}

	/* need a loop since we can race with interrupt clearing */
	do {
		/* clear interrupt first, then process */
		hwzram_write_register(hwz, ZRAM_INTRP_STS_CMP, compr);
		update_complete_index(hwz, true);
	} while ((compr = hwzram_read_register(hwz, ZRAM_INTRP_STS_CMP)));

	if ((hwz->need_timer) && (hwz->write_index != hwz->complete_index))
		hwzram_impl_rearm_timer(hwz);

	spin_unlock_irqrestore(&hwz->fifo_lock, flags);

	return IRQ_HANDLED;
}

static irqreturn_t hwzram_impl_decompr_irq(int irq, void *data)
{

	struct hwzram_impl *hwz = data;
	u64 decompr;
	int i;

	decompr = hwzram_read_register(hwz, ZRAM_INTRP_STS_DCMP +
				       hwz->decompr_reg_offset);

	pr_devel("%s: (%s) irq %d decompr status 0x%llx\n", hwz->name, __func__,
		 irq, (unsigned long long)decompr);

	if (decompr) {
		for (i = 0; i < 16; i++) {
			/*
			 * in the dedicated irq handler we only want to complete
			 * the command associated with this interrupt
			 */
			if (decompr & (1 << i) && hwz->decompr_irqs[i] == irq) {
				hwzram_write_register(hwz, ZRAM_INTRP_STS_DCMP +
						      hwz->decompr_reg_offset,
						      1 << i);
				hwzram_impl_complete_decompression(hwz, i);
			}
		}
	}

	return IRQ_HANDLED;
}


/* wait up to a millisecond for reset */
#define HWZRAM_RESET_WAIT_TIME 10
#define HWZRAM_MAX_RESET_WAIT 100

static int __hwzram_reset(struct hwzram_impl *hwz, unsigned int offset)
{
	uint64_t tmp = (uint64_t)-1ULL;
	unsigned int count = 0;

	hwzram_write_register(hwz, ZRAM_GCTRL + offset, tmp);
	while (count < HWZRAM_MAX_RESET_WAIT &&
	       hwzram_read_register(hwz, ZRAM_GCTRL + offset)) {
		usleep_range(HWZRAM_RESET_WAIT_TIME,
			     HWZRAM_RESET_WAIT_TIME * 2);
		count++;
	}

	if (count == HWZRAM_MAX_RESET_WAIT) {
		pr_warn("%s: timeout waiting for reset offset (%u)\n",
			hwz->name, offset);
		return 1;
	}

	return 0;
}

static int hwzram_reset(struct hwzram_impl *hwz)
{
	int ret = __hwzram_reset(hwz, 0);
	if (ret)
		return ret;

	if (hwz->decompr_reg_offset)
		ret = __hwzram_reset(hwz, hwz->decompr_reg_offset);

	return ret;
}

static
void set_apb_default_normal(struct hwzram_impl *hwz, UFOZIP_CONFIG *uzcfg)
{
	int val;
	int axi_max_rout,axi_max_wout;

	pr_devel("ENC_CUT_BLKSIZE=%x\n",ENC_CUT_BLKSIZE);
	pr_devel("ENC_DCM=%x\n",ENC_DCM);
	pr_devel("uzcfg->hwcfg.lenpos_max=%x\n",uzcfg->hwcfg.lenpos_max);
	pr_devel("uzcfg->limitSize=%x\n",uzcfg->limitSize);

	hwzram_write_register(hwz, ENC_DCM, 1);
	hwzram_write_register(hwz, DEC_DCM, 1);
	hwzram_write_register(hwz,
			      ENC_CUT_BLKSIZE,(uzcfg->blksize >> 4) |
			      (uzcfg->cutValue << 20) |
			      (uzcfg->componly_mode << 26) |
			      (uzcfg->compress_level << 28) |
			      (uzcfg->refbyte_flag << 27) |
			      (uzcfg->hybrid_decode << 31));
	//UFOZIP_REG_PRT(fp_apb,"ini set %03x\tsign %08x\n",0xfff,0xffffffff);
	hwzram_write_register(hwz, ENC_LIMIT_LENPOS,
			      (uzcfg->limitSize << 8) |
			      uzcfg->hwcfg.lenpos_max);
	//ligzh, fix default value of usmin and intf_us_margin
	if (uzcfg->hwcfg.usmin<0x120){
		uzcfg->hwcfg.usmin = 0x120;
	}
	else if (uzcfg->hwcfg.usmin > 0xecf){
		uzcfg->hwcfg.usmin = 0xecf;
	}
	hwzram_write_register(hwz,
			      ENC_DSUS,(uzcfg->hwcfg.dsmax << 16) |
			      (uzcfg->hwcfg.usmin));
	if (uzcfg->hwcfg.enc_intf_usmargin < (uzcfg->hwcfg.usmin + 0x111)) {
		uzcfg->hwcfg.enc_intf_usmargin = uzcfg->hwcfg.usmin + 0x111;
	}
	else if (uzcfg->hwcfg.enc_intf_usmargin > 0xfa0) {
		uzcfg->hwcfg.enc_intf_usmargin	= 0xfa0;
	}
	hwzram_write_register(hwz, ENC_INTF_USMARGIN,
			      uzcfg->hwcfg.enc_intf_usmargin);
	//hwzram_write_register(hwz, ENC_DSUS,dsmx_usmin);
	//intf_us_margin = dsmx_usmin
	//hwzram_write_register(hwz, ENC_INTF_USMARGIN,0xfe0);
	/*hwzram_write_register(hwz, ENC_INTF_RD_THR,block_size+(block_size>>2));  //1.25*blksize
	  hwzram_write_register(hwz, ENC_INTF_WR_THR,block_size+(block_size>>2));*/
	hwzram_write_register(hwz, ENC_INTF_RD_THR, uzcfg->blksize + 128);
	val = (uzcfg->limitSize+128) >= 0x20000 ? 0x1ffff :
		(uzcfg->limitSize+128);
	hwzram_write_register(hwz, ENC_INTF_WR_THR,val);

	//hwzram_write_register(hwz, ENC_TMO_THR,0xFFFFFFFF);  // for latency test
	//hwzram_write_register(hwz, DEC_TMO_THR,0xFFFFFFFF);  // for latency test

	if (uzcfg->hybrid_decode){
		hwzram_write_register(hwz, DEC_TMO_THR,0xFFFFFFFF);
	}
#if defined(MT5891)
			      hwzram_write_register(hwz, ENC_AXI_PARAM0,0x01023023);
	hwzram_write_register(hwz, DEC_AXI_PARAM0, 0x01023023);
	hwzram_write_register(hwz, ENC_AXI_PARAM1, 0x1);
	hwzram_write_register(hwz, DEC_AXI_PARAM1, 0x1);
	hwzram_write_register(hwz, ENC_AXI_PARAM2, 0x100);
	hwzram_write_register(hwz, DEC_AXI_PARAM2, 0x100);
	hwzram_write_register(hwz, ENC_INTF_BUS_BL, 0x0404);
	hwzram_write_register(hwz, DEC_INTF_BUS_BL, 0x0404);
#else	    // end 5891 axi parameters
	hwzram_write_register(hwz, ENC_AXI_PARAM1, 0x10);
	hwzram_write_register(hwz, DEC_AXI_PARAM1, 0x10);

#endif

	hwzram_write_register(hwz, ENC_INT_MASK, 0x4); //mask exceed limitsize irq for simu

	switch(uzcfg->hwcfg_sel){
	case HWCFG_INTF_BUS_BL:
		hwzram_write_register(hwz,
				      ENC_INTF_BUS_BL,
				      uzcfg->hwcfg.intf_bus_bl);
		hwzram_write_register(hwz,
				      DEC_INTF_BUS_BL,
				      uzcfg->hwcfg.intf_bus_bl);
		break;
	case HWCFG_TMO_THR:
		hwzram_write_register(hwz, ENC_TMO_THR,uzcfg->hwcfg.tmo_thr);
		hwzram_write_register(hwz, DEC_TMO_THR,uzcfg->hwcfg.tmo_thr);
		break;
	case HWCFG_ENC_DSUS:
		hwzram_write_register(hwz, ENC_DSUS,uzcfg->hwcfg.enc_dsus);
		break;
	case HWCFG_ENC_LIMIT_LENPOS:
		hwzram_write_register(hwz, ENC_LIMIT_LENPOS,
				      (uzcfg->limitSize << 8) |
				      uzcfg->hwcfg.lenpos_max);
		hwzram_write_register(hwz, ENC_INT_MASK,0x4);
		break;
	case HWCFG_ENC_INTF_USMARGIN:
		hwzram_write_register(hwz, ENC_INTF_USMARGIN,
				      uzcfg->hwcfg.enc_intf_usmargin);
		break;
	case HWCFG_AXI_MAX_OUT:
		axi_max_rout = (uzcfg->hwcfg.axi_max_out & 0xFF000000) |
			0x00023023; //0x00023023:default value in [23:0]
		axi_max_wout = uzcfg->hwcfg.axi_max_out & 0x000000FF;
		hwzram_write_register(hwz, ENC_AXI_PARAM0,axi_max_rout);
		hwzram_write_register(hwz, DEC_AXI_PARAM0,axi_max_rout);
		hwzram_write_register(hwz, ENC_AXI_PARAM1,axi_max_wout);
		hwzram_write_register(hwz, DEC_AXI_PARAM1,axi_max_wout);
		break;
	case HWCFG_INTF_SYNC_VAL:
		hwzram_write_register(hwz, ENC_INTF_SYNC_VAL,
				      uzcfg->hwcfg.intf_sync_val);
		hwzram_write_register(hwz, DEC_INTF_SYNC_VAL,
				      uzcfg->hwcfg.intf_sync_val);
		break;
	case HWCFG_DEC_DBG_INBUF_SIZE:
		hwzram_write_register(hwz, DEC_DBG_INBUF_SIZE,
				      (uzcfg->hwcfg.dec_dbg_inbuf_size &
				       0x1FFFF));
		break;
	case HWCFG_DEC_DBG_OUTBUF_SIZE:
		hwzram_write_register(hwz, DEC_DBG_OUTBUF_SIZE,
				      (uzcfg->hwcfg.dec_dbg_outbuf_size &
				       0x1FFFF));
		break;
	case HWCFG_DEC_DBG_INNERBUF_SIZE:
		hwzram_write_register(hwz, DEC_DBG_INNERBUF_SIZE,
				      (uzcfg->hwcfg.dec_dbg_innerbuf_size &
				       0x7F));
		break;
	case HWCFG_CORNER_CASE:
	{
		UInt32	lenpos_max;

		//UFOZIP_REG_PRT(fp_apb,"ini set %03x\tsign %08x\n",0xfff,0xffffffff);
		hwzram_write_register(hwz, ENC_DCM,1);
		lenpos_max = 0x2;
		hwzram_write_register(hwz, ENC_LIMIT_LENPOS,
				      (uzcfg->limitSize << 8)|lenpos_max);
		hwzram_write_register(hwz, ENC_INTF_RD_THR,
				      uzcfg->blksize + 128);
		val = (uzcfg->limitSize + 128) >= 0x20000 ? 0x1ffff :
			(uzcfg->limitSize + 128);
		hwzram_write_register(hwz, ENC_INTF_WR_THR,val);

		//hwzram_write_register(hwz, ENC_TMO_THR,0xFFFFFFFF);  // for latency test
		//hwzram_write_register(hwz, DEC_TMO_THR,0xFFFFFFFF);  // for latency test

#if defined(MT5891)
		hwzram_write_register(hwz, ENC_AXI_PARAM0, 0x08023023);
		hwzram_write_register(hwz, DEC_AXI_PARAM0, 0x08023023);
		hwzram_write_register(hwz, ENC_AXI_PARAM1, 0x1);
		hwzram_write_register(hwz, DEC_AXI_PARAM1, 0x1);
		hwzram_write_register(hwz, ENC_AXI_PARAM2, 0x100);
		hwzram_write_register(hwz, DEC_AXI_PARAM2, 0x100);
		hwzram_write_register(hwz, ENC_INTF_BUS_BL, 0x0404);
		hwzram_write_register(hwz, DEC_INTF_BUS_BL, 0x0404);
#else	    // end 5891 axi parameters
		hwzram_write_register(hwz, ENC_AXI_PARAM1, 0x10);
		hwzram_write_register(hwz, DEC_AXI_PARAM1, 0x10);
#endif

		hwzram_write_register(hwz, ENC_INT_MASK, 0x4); //mask exceed limitsize irq for simu

		hwzram_write_register(hwz, ENC_INTF_BUS_BL, 0x0202);
		hwzram_write_register(hwz, DEC_INTF_BUS_BL, 0x0202);

		axi_max_rout = 0x01023023; //0x01000000 | 0x00023023; //0x00023023:default value in [23:0]
		axi_max_wout = 0x1; //tc_data & 0x000000FF;
		hwzram_write_register(hwz, ENC_AXI_PARAM0, axi_max_rout);
		hwzram_write_register(hwz, DEC_AXI_PARAM0, axi_max_rout);
		hwzram_write_register(hwz, ENC_AXI_PARAM1, axi_max_wout);
		hwzram_write_register(hwz, DEC_AXI_PARAM1, axi_max_wout);


		hwzram_write_register(hwz, DEC_DBG_INBUF_SIZE, 0x130);
		hwzram_write_register(hwz, DEC_DBG_OUTBUF_SIZE, 0x330);
		hwzram_write_register(hwz, DEC_DBG_INNERBUF_SIZE, 0x2);

		hwzram_write_register(hwz, DEC_INT_MASK, 0xFFFFFFDE);  // open only dec done and rst_done
		hwzram_write_register(hwz, ENC_INT_MASK, 0xFFFFFFDE);  // open only dec done and rst_done
	}
	break;
	}
	if (uzcfg->hybrid_decode){
		uzcfg->dictsize	= DEC_DICTSIZE;
	} else{
		if (uzcfg->dictsize >
		    (USBUF_SIZE-uzcfg->hwcfg.enc_intf_usmargin)){
			uzcfg->dictsize	= USBUF_SIZE -
				uzcfg->hwcfg.enc_intf_usmargin - 48;
		}
	}
	hwzram_write_register(hwz, DEC_CONFIG,(uzcfg->blksize >> 4) |
			      (uzcfg->refbyte_flag << 20) |
			      (uzcfg->hybrid_decode << 21));
  hwzram_write_register(hwz, DEC_CONFIG2,uzcfg->dictsize);

  hwzram_write_register(hwz, DEC_DBG_INBUF_SIZE,uzcfg->hwcfg.dec_dbg_inbuf_size);
	hwzram_write_register(hwz, DEC_INT_MASK,0xFFFFFFDA);  // open only dec done dec_error and rst_done
	if(uzcfg->batch_mode==3)
    {
hwzram_write_register(hwz, ENC_INT_MASK,0xFFFFFF9E);
}  // open only enc done and rst_done
  else
    {
hwzram_write_register(hwz, ENC_INT_MASK,0xFFFFFFDE);
}  // open only enc done and rst_done

hwzram_write_register(hwz, ENC_PROB_STEP ,(uzcfg->dictsize<<15)|(uzcfg->hashmask<<2)|uzcfg->probstep);
	hwzram_write_register(hwz, DEC_PROB_STEP ,uzcfg->probstep);

}


static void hwzram_platform_init(struct hwzram_impl *hwz,
				 unsigned int vendor, unsigned int device)
{
	if ((vendor == ZRAM_VENDOR_ID_GOOGLE) &&
	    (device == 0)) {
		/* needed for FPGA bringup */
		hwzram_write_register(hwz, ZRAM_BUSCFG2, 0x0000000033003000LL);
		hwzram_write_register(hwz, ZRAM_BUSCFG, 0x0030030030030000LL);
		hwzram_write_register(hwz, ZRAM_PROT, 0);
		hwzram_write_register(hwz, 0x118, 0x188LL);
	} else if (vendor == ZRAM_VENDOR_ID_MEDIATEK) {
		u32 batch_blocknum = 16;
		int zip_blksize = 4096;
		u32 limit_ii;

		UFOZIP_CONFIG   uzip_config;
		pr_devel("ufozip_hwInit start ...");

		limit_ii = 4096;
		pr_devel("UFOZIP test blksize=%x,limitsize=%x",
			 zip_blksize,limit_ii);

		uzip_config.compress_level  =   1;
		//#if   NO_UNMATCH_BYTE
		//  uzip_config.refbyte_flag    =   0;
		//#else
		uzip_config.refbyte_flag    =   1;
		//#endif
		uzip_config.hwcfg.lenpos_max    =   0x7e;
		uzip_config.hwcfg.dsmax     =   0xff0;
		uzip_config.hwcfg.usmin     =   0x0120;
		uzip_config.hwcfg.enc_intf_usmargin =   uzip_config.hwcfg.usmin + 0x111;
		uzip_config.hwcfg.dec_dbg_inbuf_size = 0x400;
		uzip_config.componly_mode   =   0;
		uzip_config.cutValue        =   8;//2;//zip_cutvalue;
		uzip_config.blksize         =   zip_blksize;
		uzip_config.dictsize        =   1<<10;
		uzip_config.hashmask        =   2*1024-1;//HMASK;
		uzip_config.limitSize       =   limit_ii;//4096;//uzip_config.blksize*2 - 1;
		uzip_config.batch_mode      =   3;
		//uzip_config.addrq_mode        =   1;
		uzip_config.batch_blocknum  =   batch_blocknum;
		uzip_config.batch_srcbuflen =   16*4096;
		//uzip_config.batch_dstbuflen   =   7;
		uzip_config.hwcfg_sel       =   HWCFG_NONE;
		uzip_config.hwcfg.intf_bus_bl=  0x00000404;
		uzip_config.probstep        =   0;
		uzip_config.hybrid_decode = 0;
		set_apb_default_normal(hwz, &uzip_config);
	}

}

static void hwzram_compr_fifo_init(struct hwzram_impl *hwz)
{
	uint64_t data = ffs(hwz->fifo_size) - 1;

	if (!hwz->fifo_fixed) {
		if (hwz->fifo_dma_addr) {
			data |= (uint64_t)hwz->fifo_dma_addr;
		} else {
			data |= (uint64_t)virt_to_phys(hwz->fifo);
		}
	} else {
		int i;
		void *p;
		struct compr_desc_0 *desc;
		struct compr_desc_1 *desc1;

		for (i = 0 ; i < hwz->fifo_size; i++) {
			p = hwz->fifo + (i * hwz->descriptor_size);
			if (hwz->descriptor_type) {
				desc1 = p;
				memset(desc1->dst_addr, 0,
				       sizeof(*(desc1->dst_addr)) *
				       ZRAM_NUM_OF_FREE_BLOCKS);
			} else {
				desc = p;
				memset(desc->dst_addr, 0,
				       sizeof(*(desc->dst_addr)) *
				       ZRAM_NUM_OF_FREE_BLOCKS);
			}
		}
	}

	hwzram_write_register(hwz, ZRAM_CDESC_LOC, data);

	data = 1ULL << ZRAM_CDESC_CTRL_COMPRESS_ENABLE_SHIFT;
	hwzram_write_register(hwz, ZRAM_CDESC_CTRL, data);
}

struct hwzram_impl *hwzram_get_impl(enum hwzram_impl_type type)
{
	unsigned long flags;
	struct hwzram_impl *ret = NULL;
	struct list_head *cur;

	spin_lock_irqsave(&hwzram_list_lock, flags);
	list_for_each(cur, &hwzram_list) {
		struct hwzram_impl *impl;
		impl = list_entry(cur, struct hwzram_impl,
				 hwzram_list);
		pr_devel("%s: testing %s\n", __func__, impl->name);
		switch(type) {
		case HWZRAM_COMPR:
			if (hwzram_impl_supports_compr(impl)) {
				ret = impl;
				list_del(cur);
				pr_devel("%s: found compr %s\n",
					 __func__, ret->name);
			}
			break;
		case HWZRAM_DECOMPR:
			if (hwzram_impl_supports_decompr(impl)) {
				ret = impl;
				list_del(cur);
				pr_devel("%s: found decompr %s\n",
					 __func__, ret->name);

			}
			break;
		case HWZRAM_BOTH:
			if (hwzram_impl_supports_compr(impl) &&
			    hwzram_impl_supports_decompr(impl)) {
				ret = impl;
				list_del(cur);
				pr_devel("%s: found both %s\n",
					 __func__, ret->name);

			}
			break;
		}

		if (ret)
			break;
	}
	spin_unlock_irqrestore(&hwzram_list_lock, flags);

	if (!ret) {
		pr_info("%s: unable to find desired implementation\n",
			__func__);
		ret = ERR_PTR(-ENODEV);
	}

	return ret;
}
EXPORT_SYMBOL(hwzram_get_impl);

void hwzram_return_impl(struct hwzram_impl *hwz)
{
	unsigned long flags;

	spin_lock_irqsave(&hwzram_list_lock, flags);
	list_add_tail(&hwz->hwzram_list, &hwzram_list);
	spin_unlock_irqrestore(&hwzram_list_lock, flags);
}
EXPORT_SYMBOL(hwzram_return_impl);

struct hwzram *hwzram_get(void)
{
	int ret;
	struct hwzram_impl *c_hwz = NULL, *d_hwz = NULL;
	struct hwzram *hwz = kzalloc(sizeof(*hwz), GFP_KERNEL);
	if (!hwz)
		return ERR_PTR(-ENOMEM);

	/*
	 * try to get one implementation that can handle both, but if
	 * that doesn't work, then try to get separate compressor and
	 * decompressor.
	 */
	c_hwz = hwzram_get_impl(HWZRAM_BOTH);
	if (IS_ERR(c_hwz)) {
		c_hwz = hwzram_get_impl(HWZRAM_COMPR);
		d_hwz = hwzram_get_impl(HWZRAM_DECOMPR);
	} else {
		d_hwz = c_hwz;
	}

	if (IS_ERR(c_hwz) && IS_ERR(d_hwz)) {
		pr_info("unable to find a complete hwzram implementation\n");
		ret = -ENODEV;
		goto out_cleanup;
	}

	hwz->c_hwz = c_hwz;
	hwz->d_hwz = d_hwz;
	if (hwzram_allocator_init(&hwz->allocator, 0)) {
		ret = -ENOMEM;
		goto out_cleanup;
	}
	hwz->c_hwz->allocator = &hwz->allocator;
	hwz->c_hwz->stats = &hwz->stats;
	hwz->d_hwz->stats = &hwz->stats;

	return hwz;

out_cleanup:
	if (!IS_ERR(c_hwz))
		hwzram_return_impl(c_hwz);

	if (!IS_ERR(d_hwz))
		hwzram_return_impl(d_hwz);

	kfree(hwz);

	return ERR_PTR(ret);
}
EXPORT_SYMBOL(hwzram_get);

void hwzram_return(struct hwzram *hwz)
{
	hwzram_impl_fifo_cleanup(hwz->c_hwz);
	hwzram_allocator_destroy(&hwz->allocator);
	hwzram_return_impl(hwz->c_hwz);
	if (hwz->c_hwz != hwz->d_hwz) {
		hwzram_return_impl(hwz->d_hwz);
	}
	kfree(hwz);
}
EXPORT_SYMBOL(hwzram_return);

/* cleanup compression related stuff */
static void __hwzram_impl_compr_destroy(struct hwzram_impl *hwz)
{
	if (hwz->completions)
		devm_kfree(hwz->dev, hwz->completions);

	if (hwz->fifo_dma_addr) {
		dma_free_attrs(hwz->dev,
			       hwz->fifo_size * hwz->descriptor_size,
			       hwz->fifo, hwz->fifo_dma_addr,
			       &hwz->fifo_dma_attrs);
	}

	if (hwz->fifo_alloc)
		devm_kfree(hwz->dev, hwz->fifo_alloc);

	if (hwz->fifo_fixed)
		devm_iounmap(hwz->dev, hwz->fifo);
}

/* initialize compression fifo and related stuff */
static int __hwzram_impl_compr_init(struct hwzram_impl *hwz,
				    uint16_t fifo_size)
{
	unsigned int desc_size;
	int ret = 0;

	spin_lock_init(&hwz->fifo_lock);
	mutex_init(&hwz->cached_bufs_lock);

	hwz->fifo_size = fifo_size;
	hwz->fifo_index_mask = fifo_size - 1;
	hwz->fifo_color_mask = (fifo_size << 1) - 1;
	hwz->write_index = hwz->complete_index = 0;

	hwz->completions = devm_kzalloc(hwz->dev,
					fifo_size *
					sizeof(struct hwzram_impl_completion*),
					GFP_KERNEL);
	if (!hwz->completions) {
		pr_err("unable to allocate completions array\n");
		return -ENOMEM;
	}
	if (hwz->descriptor_type)
		hwz->descriptor_size = sizeof(struct compr_desc_1);
	else
		hwz->descriptor_size = sizeof(struct compr_desc_0);
	desc_size = hwz->descriptor_size;

	/*
	 * driver allocates fifo in regular memory - dma non-coherent case
	 * if we must do flushes or invalidates we need to use the
	 * dma api to get mappings
	 */
	if (!hwz->fifo_fixed &&
	    (hwzram_non_coherent(hwz))) {
		init_dma_attrs(&hwz->fifo_dma_attrs);
		dma_set_attr(DMA_ATTR_WRITE_COMBINE, &hwz->fifo_dma_attrs);

		hwz->fifo = dma_alloc_attrs(hwz->dev, fifo_size * desc_size,
					    &hwz->fifo_dma_addr, GFP_KERNEL,
					    &hwz->fifo_dma_attrs);
		if (!hwz->fifo) {
			pr_err("%s unable to alloc dma fifo\n", hwz->name);
			ret = -ENOMEM;
			goto out_cleanup;
		}
		pr_info("%s: fifo_dma_addr = %pad fifo = %p\n",
			 hwz->name, &hwz->fifo_dma_addr, hwz->fifo);
	}

	/* driver allocates fifo in regular memory - dma coherent case */
	if (!hwz->fifo_fixed && !hwzram_non_coherent(hwz)) {
		hwz->fifo_alloc = devm_kzalloc(hwz->dev,
					       fifo_size * (desc_size + 1),
					       GFP_KERNEL | GFP_DMA);
		if (!hwz->fifo_alloc) {
			pr_err("%s: unable to allocate fifo\n", hwz->name);
			ret = -ENOMEM;
			goto out_cleanup;
		}

		hwz->fifo = PTR_ALIGN(hwz->fifo_alloc, desc_size);
		{
			phys_addr_t pfifo = virt_to_phys(hwz->fifo);
			pr_info("%s: fifo is %p phys %pap\n", hwz->name,
				hwz->fifo, &pfifo);
		}

	}

	/* driver maps in fixed fifo */
	if (hwz->fifo_fixed) {
		phys_addr_t fifo_addr = hwzram_read_register(hwz,
							     ZRAM_CDESC_LOC);
		fifo_addr &= ZRAM_CDESC_LOC_BASE_MASK;
		pr_info("%s: using fixed fifo at %pap\n", hwz->name,
			&fifo_addr);
		/* TODO(sonnyrao) look at using ioremap_wc() for better performance */
		hwz->fifo = devm_ioremap(hwz->dev, fifo_addr,
					 fifo_size * desc_size);
		if (!hwz->fifo) {
			pr_err("%s: unable to map HW fifo\n", hwz->name);
			ret = -EIO;
			goto out_cleanup;

		}
	}

	return ret;

out_cleanup:
	__hwzram_impl_compr_destroy(hwz);

	return ret;
}

static void __hwzram_impl_decompr_destroy(struct hwzram_impl *hwz)
{
	if (hwz->decompr_cmd_used)
		devm_kfree(hwz->dev, hwz->decompr_cmd_used);
}

static int __hwzram_impl_decompr_init(struct hwzram_impl *hwz)
{
	int i;
	hwz->decompr_cmd_used = devm_kzalloc(hwz->dev,
					     sizeof(atomic_t) *
					     hwz->decompr_cmd_count,
					     GFP_KERNEL);
	if (!hwz->decompr_cmd_used) {
		pr_err("%s unable to allocate memory for decompression\n",
		       hwz->name);
		return -ENOMEM;
	}

	for (i = 0; i < hwz->decompr_cmd_count; i++)
		atomic_set(hwz->decompr_cmd_used + i, 0);

	return 0;
}

/* initialize hardware zram block */
static struct hwzram_impl *__hwzram_impl_init(struct hwzram_impl *hwz,
					      uint16_t fifo_size,
					      int *irqs, int irq_count)
{
	int ret, i;
	uint64_t hwid, hwfeatures, hwfeatures2, decompr_hwfeatures2;
	int expected_irq_count = 1;

	/* default to 4B register accesses until proven otherwise */
	hwz->full_width_reg_access = false;
	hwfeatures2 = hwzram_read_register(hwz, ZRAM_HWFEATURES2);

	if (ZRAM_FEATURES2_WIDE_REG(hwfeatures2)) {
		pr_info("%s: using 8B register accesses\n", hwz->name);
		hwz->full_width_reg_access = true;
	}

	hwid = hwzram_read_register(hwz, ZRAM_HWID);
	hwfeatures = hwzram_read_register(hwz, ZRAM_HWFEATURES);
	if (hwz->decompr_reg_offset)
		decompr_hwfeatures2 = hwzram_read_register(hwz,
							   hwz->decompr_reg_offset +
							   ZRAM_HWFEATURES2);

	hwz->descriptor_type = ZRAM_FEATURES2_DESC_TYPE(hwfeatures2);
	hwz->fifo_fixed = ZRAM_FEATURES2_DESC_FIXED(hwfeatures2);
	hwz->max_buffer_count = ZRAM_FEATURES2_BUF_MAX(hwfeatures2);
	hwz->need_cache_flush = ZRAM_FEATURES2_RD_COHERENT(hwfeatures2);
	hwz->need_cache_invalidate = ZRAM_FEATURES2_WR_COHERENT(hwfeatures2);
	if (decompr_hwfeatures2)
		hwz->decompr_cmd_count =
			ZRAM_FEATURES2_DECOMPR_CMDS(decompr_hwfeatures2);
	else
		hwz->decompr_cmd_count = ZRAM_FEATURES2_DECOMPR_CMDS(hwfeatures2);
	hwz->compr_fifo_count = ZRAM_FEATURES2_FIFOS(hwfeatures2);

	if (!hwz->max_buffer_count) {
		pr_err("%s: max buffer count is 0!\n", hwz->name);
		ret = -ENODEV;
		goto out_cleanup;
	}

	if (hwz->compr_fifo_count > 1) {
		pr_warn("Multiple fifos found, currently unsupported\n");
	}

	if (hwz->compr_fifo_count) {
		ret = __hwzram_impl_compr_init(hwz, fifo_size);
		if (ret)
			goto out_cleanup;
	}

	if (hwz->decompr_cmd_count) {
		ret = __hwzram_impl_decompr_init(hwz);
		if (ret)
			goto out_cleanup;
	}


	/*
	 * this is how many interrupts we should have, if each resource has a
	 * dedicated irq, with one for errors
	 */
	expected_irq_count += (hwz->compr_fifo_count + hwz->decompr_cmd_count);

	pr_info("%s: desc_type %u fifo_count %u fifo_fixed %u max_bufs %u "
		"non-coherent %u decompress commmand sets %u irq_count %d\n",
		hwz->name, hwz->descriptor_type, hwz->compr_fifo_count,
		hwz->fifo_fixed, hwz->max_buffer_count,
		hwzram_non_coherent(hwz), hwz->decompr_cmd_count,
		irq_count);

	/*
	 * if error_irq is 0 (or polling is forced) then we assume that we have
	 * no interrupts, so enable polling
	 */
	if (!irqs || !irq_count || hwzram_force_timer) {
		pr_info("%s: no irq defined, falling back to timer\n",
			hwz->name);
		hwz->need_timer = true;
		setup_timer(&hwz->timer, hwzram_impl_timer_fn,
			    (unsigned long) hwz);
	} else {
		irq_handler_t error_irq_handler;
		irq_handler_t compr_irq_handler;
		irq_handler_t decompr_irq_handler;
		int irq_index = 0;

		error_irq_handler = &hwzram_impl_error_irq;
		compr_irq_handler = &hwzram_impl_compr_irq;
		decompr_irq_handler = &hwzram_impl_decompr_irq;

		/*
		 * check to see whether we have enough interrupts such that
		 * each possible interrupt was provided, and in that case each
		 * type of interrupt (error, compression, decomprssion) will get
		 * dedicated handlers, otherwise we will use a combined handler
		 * for all interrupts.
		 */

		if (irq_count != expected_irq_count) {
			pr_info("%s: expected %d interrupts but got %d "
				"using shared irq handler\n",
				__func__, expected_irq_count, irq_count);

			ret = devm_request_irq(hwz->dev, irqs[irq_index],
					       hwzram_impl_shared_irq, 0,
					       hwz->name, hwz);
			if (ret) {
				pr_err("%s: unable to request irq %u ret %d\n",
				       hwz->name, irqs[irq_index], ret);
				ret = -EINVAL;
				goto out_cleanup;
			}
			hwz->error_irq = irqs[irq_index];
			irq_index++;
		} else {
			/* first the error interrupt */
			ret = devm_request_irq(hwz->dev, irqs[irq_index],
					       error_irq_handler, 0,
					       hwz->name, hwz);
			if (ret) {
				pr_err("%s: unable to request irq %u ret %d\n",
				       hwz->name, irqs[irq_index], ret);
				ret = -EINVAL;
				goto out_cleanup;
			}
			hwz->error_irq = irqs[irq_index];
			irq_index++;

			/* then one for each compression fifo */
			for (i = 0; i < hwz->compr_fifo_count; i++) {
				ret = devm_request_irq(hwz->dev, irqs[irq_index],
						       compr_irq_handler, 0,
						       hwz->name, hwz);
				if (ret) {
					pr_err("%s: unable to request irq %u "
					       "ret %d\n",
					       hwz->name, irqs[irq_index], ret);
					ret = -EINVAL;
					goto out_cleanup;
				}
				/* TODO(sonnyrao) fix this if we need multi fifo support */
				hwz->compr_irq = irqs[irq_index];
				irq_index++;
			}

			/* then one for each decompression engine */
			for (i = 0; i < hwz->decompr_cmd_count; i++) {
				ret = devm_request_irq(hwz->dev,
						       irqs[irq_index],
						       decompr_irq_handler, 0,
						       hwz->name, hwz);
				if (ret) {
					pr_err("%s: unable to request "
					       "irq %u ret %d\n",
					       hwz->name, irqs[irq_index],
					       ret);
					ret = -EINVAL;
					goto out_cleanup;
				}
				hwz->decompr_irqs[i] = irqs[irq_index];
				irq_index++;
			}
		}
	}

	/* reset the block */
	hwzram_reset(hwz);

	hwzram_platform_init(hwz, ZRAM_HWID_VENDOR(hwid),
			     ZRAM_HWID_DEVICE(hwid));

	/* set up the fifo and enable */
	if (hwzram_impl_supports_compr(hwz))
		hwzram_compr_fifo_init(hwz);

	/* enable all the interrupts */
	hwzram_write_register(hwz, ZRAM_INTRP_MASK_ERROR, 0ULL);
	hwzram_write_register(hwz, ZRAM_INTRP_MASK_CMP, 0ULL);
	hwzram_write_register(hwz, ZRAM_INTRP_MASK_DCMP + hwz->decompr_reg_offset,
			      0ULL);
	if (hwz->decompr_reg_offset)
		hwzram_write_register(hwz,
				      hwz->decompr_reg_offset +
				      ZRAM_INTRP_MASK_ERROR, 0ULL);

	return hwz;

out_cleanup:
	__hwzram_impl_compr_destroy(hwz);
	__hwzram_impl_decompr_destroy(hwz);

	if (hwz->error_irq)
		devm_free_irq(hwz->dev, hwz->error_irq, hwz);

	if (hwz->compr_irq)
		devm_free_irq(hwz->dev, hwz->compr_irq, hwz);

	for (i = 0; i < hwz->decompr_cmd_count; i++) {
		if (hwz->decompr_irqs[i])
			devm_free_irq(hwz->dev, hwz->decompr_irqs[i], hwz);
	}

	return ERR_PTR(ret);
}

struct hwzram_impl *hwzram_impl_init(struct device *dev, uint16_t fifo_size,
				     phys_addr_t regs, int *irqs,
				     int irq_count,
				     unsigned int decompr_reg_offset)
{
	struct hwzram_impl *ret;
	struct hwzram_impl *hwz;

	/* verify fifo_size is a power of two and less than 32k */
	if (!fifo_size ||
	    ffs(fifo_size) != fls(fifo_size) ||
	    (fifo_size > HWZRAM_MAX_FIFO_SIZE)) {
		pr_err("invalid fifo size %u\n", fifo_size);
		return ERR_PTR(-EINVAL);
	}

	hwz = devm_kzalloc(dev, sizeof(*hwz), GFP_KERNEL);
	if (!hwz) {
		pr_err("unable to allocate hwzram_impl object\n");
		return ERR_PTR(-ENOMEM);
	}
	hwz->decompr_reg_offset = decompr_reg_offset;
	hwz->dev = dev;
	hwz->regs = devm_ioremap(hwz->dev, regs, HWZRAM_REGS_SIZE);
	if (!hwz->regs) {
		pr_err("%s: ioremap failed\n", hwz->name);
		ret = ERR_PTR(-EINVAL);
		goto out_free;
	}

	hwz->id = ida_simple_get(&hwzram_ida, 0, 0, GFP_KERNEL);
	if (hwz->id < 0) {
		pr_err("unable to get id\n");
		ret = ERR_PTR(-ENOMEM);
		goto out_free_regs;
	}

	snprintf(hwz->name, HWZRAM_IMPL_MAX_NAME, "hwzram%u", hwz->id);
	pr_devel("%s: probing zram device\n", hwz->name);

	INIT_LIST_HEAD(&hwz->hwzram_list);
	spin_lock(&hwzram_list_lock);
	list_add_tail(&hwz->hwzram_list, &hwzram_list);
	spin_unlock(&hwzram_list_lock);

	ret = __hwzram_impl_init(hwz, fifo_size, irqs, irq_count);
	if (IS_ERR(ret)) {
		goto out_free_id;
	}

	/* save these for possible re-initialization later */
	hwz->irq_count = irq_count;
	memcpy(hwz->irqs_copy, irqs, sizeof(int) * irq_count);


	return hwz;

out_free_id:
	ida_simple_remove(&hwzram_ida, hwz->id);

out_free_regs:
	devm_iounmap(dev, hwz->regs);

out_free:
	devm_kfree(dev, hwz);

	return ret;
}
EXPORT_SYMBOL(hwzram_impl_init);

static void __hwzram_impl_destroy(struct hwzram_impl *hwz)
{
	int i;

	if (hwz->need_timer && timer_pending(&hwz->timer))
		del_timer_sync(&hwz->timer);

	if (hwz->fifo)
		hwzram_impl_fifo_cleanup(hwz);

	__hwzram_impl_compr_destroy(hwz);
	__hwzram_impl_decompr_destroy(hwz);

	if (hwz->error_irq)
		devm_free_irq(hwz->dev, hwz->error_irq, hwz);

	if (hwz->compr_irq)
		devm_free_irq(hwz->dev, hwz->compr_irq, hwz);

	for (i = 0; i < hwz->decompr_cmd_count; i++) {
		if (hwz->decompr_irqs[i])
			devm_free_irq(hwz->dev, hwz->decompr_irqs[i], hwz);
	}
}

void hwzram_impl_destroy(struct hwzram_impl *hwz)
{
	__hwzram_impl_destroy(hwz);
	ida_simple_remove(&hwzram_ida, hwz->id);
	devm_iounmap(hwz->dev, hwz->regs);
	devm_kfree(hwz->dev, hwz);
}
EXPORT_SYMBOL(hwzram_impl_destroy);


bool hwzram_impl_supports_compr(struct hwzram_impl *hwz)
{
	if (hwz->compr_fifo_count)
		return true;

	return false;
}
EXPORT_SYMBOL(hwzram_impl_supports_compr);

bool hwzram_impl_supports_decompr(struct hwzram_impl *hwz)
{
	if (hwz->decompr_cmd_count)
		return true;

	return false;
}
EXPORT_SYMBOL(hwzram_impl_supports_decompr);

static void refill_cached_bufs(struct hwzram_impl *hwz, phys_addr_t *bufs)
{
	int i;
	uint16_t size;
	phys_addr_t addr;

	/* !!! hack for now, 128 to 4096 */
	for (i = 0; i < ZRAM_NUM_OF_FREE_BLOCKS; i++) {
		if (bufs[i])
			continue;

		size = 1 << (i + ZRAM_MIN_SIZE_SHIFT + 1);
		addr = hwzram_alloc_size(hwz, size, GFP_KERNEL);
		if (addr) {
			bufs[i] = PHYS_ADDR_TO_ENCODED(addr, size);
		} else {
			/* try harder, one size lower */
			size = size >> 1;
			pr_devel("%s: trying harder (%u)\n", __func__ ,size);
			if (size >= 64) {
				addr = hwzram_alloc_size(hwz, size, GFP_KERNEL );
				if (addr)
					bufs[i] = PHYS_ADDR_TO_ENCODED(addr, size);
			}
		}

	}
}


/* maps and flushes page for DMA, returns dma address via src_out */
static int hwzram_cache_flush_src(struct hwzram_impl *hwz,
				  struct page *src_page,
				  dma_addr_t *src_out)
{
	dma_addr_t src = page_to_phys(src_page);

	if (hwz->need_cache_flush || hwzram_force_non_coherent) {
		phys_addr_t old_src = src;
		src = phys_to_dma(hwz->dev, src);
		pr_devel("%s: %s xlate phys %pap to dma %pad\n",
			hwz->name, __func__, &old_src,
			&src);

		src = dma_map_page(hwz->dev, src_page, 0,
				   UNCOMPRESSED_BLOCK_SIZE,
				   DMA_TO_DEVICE);
		if (dma_mapping_error(hwz->dev, src)) {
			pr_err("%s: dma_map_page failed on %pad\n",
			       hwz->name, &old_src);
			return -ENOMEM;
		}
		pr_devel("%s: %s dma_map_page returned %pad\n",
			hwz->name, __func__, &src);
		dma_sync_single_for_device(hwz->dev,
					   src,
					   UNCOMPRESSED_BLOCK_SIZE,
					   DMA_TO_DEVICE);
	}

	*src_out = src;
	return 0;
}

static int setup_desc_1(struct hwzram_impl *hwz, dma_addr_t src,
			struct compr_desc_1 *desc, phys_addr_t *bufs)
{
	int i, empty_dest_bufs = 0;

	desc->u2.src_addr = src >> UNCOMPRESSED_BLOCK_SIZE_LOG2;

	/* for now always interrupt */
	desc->u2.status.interrupt_request = 1;
	if (hwzram_enable_cinterp_ctrl) {
		desc->u2.status.interrupt_request = 0;
	}


	/* mark it as pend for hardware */
	desc->u2.status.status = HWZRAM_PEND;

	for (i = 0; i < ZRAM_NUM_OF_FREE_BLOCKS; i++) {
		if (!desc->dst_addr[i]) {
			if (bufs[i]) {
				desc->dst_addr[i] = bufs[i] >>
					(ZRAM_MIN_SIZE_SHIFT - 1);
				bufs[i] = 0;
			} else
				empty_dest_bufs++;

		}
	}

	if (empty_dest_bufs == ZRAM_NUM_OF_FREE_BLOCKS)
		return -ENOMEM;

	return 0;
}

static int setup_desc_0(struct hwzram_impl *hwz, dma_addr_t src,
			struct compr_desc_0 *desc, phys_addr_t *bufs)
{
	int i, empty_dest_bufs = 0;

	pr_devel("%s: %s: desc = %p src = %pad\n",
		 hwz->name, __func__, desc, &src);

	desc->u1.src_addr = src;
	desc->u1.s1.intr_request = 1;

	if (hwzram_enable_cinterp_ctrl) {
		desc->u1.s1.intr_request = 0;
	}


	/* mark it as pend for hardware */
	desc->u1.s1.status = HWZRAM_PEND;

	/* !!! hack for now, 128 to 4096 */
	for (i = 0; i < ZRAM_NUM_OF_FREE_BLOCKS; i++) {
		if (!desc->dst_addr[i]) {
			if (bufs[i]) {
				desc->dst_addr[i] = bufs[i];
				bufs[i] = 0;
			} else
				empty_dest_bufs++;
		}
	}

	if (empty_dest_bufs == ZRAM_NUM_OF_FREE_BLOCKS)
		return -ENOMEM;

	return 0;
}

static int process_completed_descriptor(struct hwzram_impl *hwz,
					uint16_t fifo_index,
					struct hwzram_impl_completion *cmpl)
{
	struct compr_desc_0 *desc;
	struct compr_desc_1 *desc1 = NULL;
	struct compr_desc_0 tmp;

	if (!hwz->fifo_fixed &&
	    (hwz->need_cache_invalidate || hwzram_force_non_coherent)) {
		dma_addr_t daddr = hwz->fifo_dma_addr +
			(fifo_index *  hwz->descriptor_size);
		dma_sync_single_for_cpu(hwz->dev,
					daddr,
					hwz->descriptor_size,
					DMA_FROM_DEVICE);
	}

	/* we handle type 1 descriptors by converting to type 0 first */
	if (hwz->descriptor_type) {
		desc1 = hwz->fifo + (fifo_index * hwz->descriptor_size);
		convert_desc1(&tmp, desc1, cmpl->src_copy);
		desc = &tmp;
	} else {
		desc = hwz->fifo +
			(fifo_index * hwz->descriptor_size);
	}

	pr_devel("%s: desc 0x%x status 0x%x len %u src 0x%pap\n", hwz->name,
		 fifo_index, desc->u1.s1.status, desc->compr_len,
		 &desc->u1.src_addr);

	cmpl->compr_status = desc->u1.s1.status;
	cmpl->compr_size = desc->compr_len;

	if (hwzram_non_coherent(hwz)) {
		dma_addr_t src = desc->u1.src_addr &
			ZRAM_COMPR_DESC_0_SRC_MASK;

		dma_unmap_page(hwz->dev, src,
			       UNCOMPRESSED_BLOCK_SIZE,
			       DMA_TO_DEVICE);
	}

	switch (cmpl->compr_status) {
	/* normal case, compression completed successfully or buffer copied */
	case HWZRAM_COPIED:
	case HWZRAM_COMPRESSED:
	{
		unsigned int buf_sel = 0;
		int i;

		buf_sel = desc->buf_sel;
		for (i = 0; i < hwz->max_buffer_count; i++) {
			unsigned int index = ffs(buf_sel);
			if (index) {
				dma_addr_t addr = desc->dst_addr[index - 1];
				uint16_t size = ENCODED_ADDR_TO_SIZE(addr);
				pr_devel("%s: desc 0x%x used buf %pad (%u)\n",
					hwz->name, fifo_index, &addr, size);

				if (hwzram_non_coherent(hwz)) {
					dma_addr_t daddr = ENCODED_ADDR_TO_PHYS(addr);
					addr = dma_to_phys(hwz->dev, daddr);
					dma_unmap_single(hwz->dev, daddr, size,
							 DMA_FROM_DEVICE);
					addr = PHYS_ADDR_TO_ENCODED(addr, size);
				}
				cmpl->buffers[i] = addr;

				/* clear the entry in the descriptor */
				desc->dst_addr[index - 1]  = 0;
				if (desc1)
					desc1->dst_addr[index -1] = 0;
				buf_sel = buf_sel & ~(1 << (index -1));
			} else {
				cmpl->buffers[i] = 0;
			}

		}
	}
	break;
	/* hardware read the page and found it was all zeros */
	case HWZRAM_ZERO:
	/* uncompressible page or wasn't enough space in dest buffers */
	case HWZRAM_ABORT:
		break;

	/* an error occurred, but hardware is still progressing */
	case HWZRAM_ERROR_CONTINUE:
		pr_err("%s: got error on descriptor 0x%x\n", hwz->name,
		       fifo_index);
		break;

	/* a fairly bad error occurred, need to reset the fifo */
	case HWZRAM_ERROR_HALTED:
		pr_err("%s: got fifo error on descriptor 0x%x\n",
		       hwz->name, fifo_index);
		break;

	/*
	 * this shouldn't normally happen -- hardware indicated completed but
	 * descriptor is still in PEND or IDLE.
	 */
	case HWZRAM_IDLE:
	case HWZRAM_PEND:
		pr_err("%s: descriptor 0x%x pend or idle 0x%x: ", hwz->name,
		       fifo_index, cmpl->compr_status);
		{
			int i;
			uint32_t *p =  (uint32_t*)(hwz->fifo +
						  (fifo_index * hwz->descriptor_size));
			for (i = 0; i < (hwz->descriptor_size/sizeof(uint32_t)); i++) {
				pr_cont("%08X ", p[i]);
			}
			pr_cont("\n");
		}
		break;
	};

	/* do the callback */
	cmpl->callback(cmpl);

	/* set the descriptor back to IDLE */
	desc->u1.s1.status = HWZRAM_IDLE;
	if (desc1)
		desc1->u2.status.status = HWZRAM_IDLE;
	return 0;
}

static void process_completions(struct hwzram_impl *hwz, uint16_t start,
				uint16_t end)
{
	uint16_t i;

	pr_devel("%s process_completion from 0x%x to 0x%x\n", hwz->name,
		start, end);

	/* mask off color bits */
	start &= hwz->fifo_index_mask;
	end &= hwz->fifo_index_mask;

	for (i = start; i != end; i = ((i + 1) & hwz->fifo_index_mask)) {
		struct hwzram_impl_completion *cmpl = hwz->completions[i];
		process_completed_descriptor(hwz, i, cmpl);
		hwz->completions[i] = NULL;
	}
}

static void update_interrupt_index(struct hwzram_impl *hwz, uint16_t idx)
{
	if (hwzram_enable_cinterp_ctrl) {
		if (hwz->fifo_interrupt_index != idx) {
			uint64_t data = 1ULL << ZRAM_CINTERP_CTRL_ENABLE_SHIFT |
			idx;

			hwzram_write_register(hwz, ZRAM_CINTERP_CTRL, data);
			hwz->fifo_interrupt_index = idx;
		}
	}
}

static void update_complete_index(struct hwzram_impl *hwz, bool update_int_idx)
{
	uint16_t raw = hwzram_read_register(hwz, ZRAM_CDESC_CTRL);
	uint16_t new_complete_index = raw & ZRAM_CDESC_CTRL_COMPLETE_IDX_MASK;

	if (new_complete_index != hwz->complete_index) {
		if (update_int_idx)
			update_interrupt_index(hwz, new_complete_index);
		process_completions(hwz, hwz->complete_index, new_complete_index);
		hwz->complete_index = new_complete_index;
	}
}

static bool fifo_full(struct hwzram_impl *hwz, uint16_t new_write_index)
{
	uint16_t diff = (new_write_index - hwz->complete_index) &
		hwz->fifo_color_mask;

	if (diff >= hwz->fifo_size) {
		update_complete_index(hwz, false);
		diff = (new_write_index - hwz->complete_index) &
			hwz->fifo_color_mask;
		if (diff >= hwz->fifo_size)
			return true;
	}

	return false;
}

int hwzram_impl_compress_page(struct hwzram_impl *hwz, struct page *page,
	struct hwzram_impl_completion *completion)
{
	uint16_t new_write_index;
	unsigned long flags;
	int ret;
	unsigned int desc_size = hwz->descriptor_size;
	void *p;
	dma_addr_t dma_src;

	pr_devel("[%s] %s: starting desc 0x%x for page at 0x%llx\n",
		 current->comm, hwz->name, hwz->write_index,
		 (u64)page_to_phys(page));
	mutex_lock(&hwz->cached_bufs_lock);
	refill_cached_bufs(hwz, hwz->cached_bufs);

	spin_lock_irqsave(&hwz->fifo_lock, flags);

	new_write_index = (hwz->write_index + 1) &
		hwz->fifo_color_mask;

	if (fifo_full(hwz, new_write_index)) {
		pr_devel("%s: stalling new_write %u complete %u\n",
			 hwz->name, new_write_index,
			 hwz->complete_index);
		hwz->stats->fifo_full_stalls++;
		spin_unlock_irqrestore(&hwz->fifo_lock, flags);
		mutex_unlock(&hwz->cached_bufs_lock);
		return -EBUSY;
	}

	p = hwz->fifo + (desc_size *
			 (hwz->write_index & hwz->fifo_index_mask));
	hwz->completions[hwz->write_index & hwz->fifo_index_mask] = completion;

	/* map source for dma and flush if needed */
	if (hwzram_cache_flush_src(hwz, page, &dma_src)) {
		spin_unlock_irqrestore(&hwz->fifo_lock, flags);
		mutex_unlock(&hwz->cached_bufs_lock);
		pr_err("%s: unable to map source buffer\n",
		       hwz->name);

		return -ENOMEM;
	}
	completion->src_copy = dma_src;

	if (!hwz->descriptor_type)
		ret = setup_desc_0(hwz, dma_src, p, hwz->cached_bufs);
	else
		ret = setup_desc_1(hwz, dma_src, p, hwz->cached_bufs);

	if (ret) {
		spin_unlock_irqrestore(&hwz->fifo_lock, flags);
		mutex_unlock(&hwz->cached_bufs_lock);
		pr_err("%s: not enough memory to submit descriptor\n",
		       hwz->name);

		return -ENOMEM;
	}

	if (!hwz->fifo_fixed &&
	    (hwz->need_cache_flush || hwzram_force_non_coherent)) {
		/*
		 * TODO(sonnyrao) handle > 4k fifo and only flush what is
		 * required
		 */
		dma_sync_single_for_device(hwz->dev,
					   hwz->fifo_dma_addr,
					   UNCOMPRESSED_BLOCK_SIZE,
					   DMA_TO_DEVICE);
		flush_dcache_page(page);
	}

	/* write barrier to force writes to be visible everywhere */
	wmb();
	update_interrupt_index(hwz, new_write_index);
	hwzram_write_register(hwz, ZRAM_CDESC_WRIDX, new_write_index);

	pr_devel("%s: desc 0x%x submitted\n", hwz->name, hwz->write_index);
	hwz->write_index = new_write_index;
	hwz->stats->compr_total_commands++;

	hwzram_impl_rearm_timer(hwz);

	spin_unlock_irqrestore(&hwz->fifo_lock, flags);
	mutex_unlock(&hwz->cached_bufs_lock);

	return 0;
}
EXPORT_SYMBOL(hwzram_impl_compress_page);

static int hwzram_impl_get_decompr_index(struct hwzram_impl *hwz,
					 struct hwzram_impl_completion *cmpl)
{
	int i;
	for (i = 0; i < hwz->decompr_cmd_count; i++) {
		if (!atomic_cmpxchg(&hwz->decompr_cmd_used[i], 0, 1)) {
			hwz->decompr_completions[i] = cmpl;
			smp_wmb();
			return i;
		}
	}

	return -1;
}

static void hwzram_impl_put_decompr_index(struct hwzram_impl *hwz, int index)
{
	hwz->decompr_completions[index] = NULL;
	smp_wmb();
	atomic_set(&hwz->decompr_cmd_used[index], 0);
}

int hwzram_impl_decompress_page_atomic(struct hwzram_impl *hwz,
				       struct page *page,
				       struct hwzram_impl_completion *cmpl)
{
	unsigned int status, index, i, ret = 0;
	uint64_t csize_data, dest_data;
	unsigned long timeout = jiffies + 100; /* !!! make this a parameter */
	dma_addr_t daddr = 0;
	phys_addr_t dma_bufs[HWZRAM_MAX_BUFFERS_USED];
	phys_addr_t page_phys = page_to_phys(page);
	uint16_t compr_size = cmpl->compr_size;
	phys_addr_t *bufs = cmpl->buffers;

	preempt_disable();

	/* make a static mapping of cpu to decompression command set */
	index = smp_processor_id() % hwz->decompr_cmd_count;

	/*
	 * if that set is unavailable, bail out since this is supposed to be
	 * atomic
	 */

	if (atomic_cmpxchg(&hwz->decompr_cmd_used[index], 0, 1)) {
		pr_info("%s: unable to get lock on dcmd index %d\n",
			__func__, index);
		preempt_enable();
		return -EBUSY;
	}
	hwz->decompr_completions[index] = cmpl;
	smp_wmb();

	pr_devel("%s: cpu %u cmd set [%u] size 0x%x dest %pa\n",
		 __func__, smp_processor_id(), index, compr_size, &page_phys);

	memcpy(dma_bufs, bufs, sizeof(phys_addr_t) * HWZRAM_MAX_BUFFERS_USED);

	csize_data = compr_size << ZRAM_DCMD_CSIZE_SIZE_SHIFT;
	dest_data = page_to_phys(page);

	if (hwzram_non_coherent(hwz)) {
		daddr = dest_data = dma_map_page(hwz->dev, page, 0,
						 UNCOMPRESSED_BLOCK_SIZE,
						 DMA_FROM_DEVICE);
		if (dma_mapping_error(hwz->dev, daddr)) {
			pr_err("%s: error mapping page 0x%llx for "
			       "decompression\n",
			       hwz->name, dest_data);
			preempt_enable();
			return -ENOMEM;
		}
	}

	dest_data |= ((uint64_t)HWZRAM_DCMD_PEND) << ZRAM_DCMD_DEST_STATUS_SHIFT;

	/* spin_lock_irqsave(&hwz->decompr_locks[index], flags); */

	hwzram_write_register(hwz, ZRAM_DCMD_CSIZE(index), csize_data);

	for (i = 0; i < HWZRAM_MAX_BUFFERS_USED; i++) {
		unsigned int size = ENCODED_ADDR_TO_SIZE(dma_bufs[i]);
		uint64_t encoded_size = ffs(size) - ZRAM_MIN_SIZE_SHIFT;
		uint64_t addr = ENCODED_ADDR_TO_PHYS(dma_bufs[i]);
		uint64_t data;

		/* Set to 0 for representing "no buffer" */
		if (!dma_bufs[i]) {
			hwzram_write_register(hwz, ZRAM_DCMD_BUF0(index) +
					      (0x8 * i), 0);
			continue;
		}

		if (hwzram_non_coherent(hwz)) {
			void *dest = phys_to_virt(addr);
			addr = dma_map_single(hwz->dev, dest, size,
					      DMA_TO_DEVICE);
			if (dma_mapping_error(hwz->dev, addr)) {
				pr_err("%s: error mapping buffer 0x%llx for "
				       "decompression\n",
				       hwz->name, addr);
				ret = -ENOMEM;
				goto out_dma_unmap;
			}
			dma_bufs[i] = PHYS_ADDR_TO_ENCODED(addr, size);
			pr_devel("%s: [%u] dest %p dma_bufs[%u] = %pad (%u)\n",
				hwz->name, index, dest, i, &dma_bufs[i],
				size);
		}
		data = addr | encoded_size << ZRAM_DCMD_BUF_SIZE_SHIFT;
		pr_devel("%s [%u] buf %u data = 0x%llx\n", hwz->name, index, i,
			 data);
		hwzram_write_register(hwz, ZRAM_DCMD_BUF0(index) + (0x8 * i),
				      data);
	}
	hwzram_write_register(hwz, ZRAM_DCMD_DEST(index), dest_data);

	do {
		cpu_relax();
		if (time_after(jiffies, timeout)) {
			pr_err("%s: timeout waiting for dcmd %u\n",
			       __func__, index);
			ret = -1;
			break;
		}

		dest_data = hwzram_read_register(hwz, ZRAM_DCMD_DEST(index));
		status = ZRAM_DCMD_DEST_STATUS(dest_data);
	} while(status == HWZRAM_DCMD_PEND);

	cmpl->decompr_status = status;
	pr_devel("%s: [%u] status = %u\n",
		 hwz->name, index, status);

	if (status != HWZRAM_DCMD_DECOMPRESSED) {
		pr_err("%s: bad status 0x%x\n", hwz->name, status);
		ret = -1;
		hwzram_impl_dump_regs(hwz);
	}

	if (!ret &&
	    (hwz->need_cache_invalidate || hwzram_force_non_coherent)) {
		dma_sync_single_range_for_cpu(hwz->dev,
					      daddr, 0,
					      UNCOMPRESSED_BLOCK_SIZE,
					      DMA_FROM_DEVICE);
	}

out_dma_unmap:
	/* spin_unlock_irqrestore(&hwz->decompr_locks[index], flags); */
	/* mutex_unlock(&hwz->decompr_locks[index]); */
	hwzram_impl_put_decompr_index(hwz, index);
	preempt_enable();

	if (hwzram_non_coherent(hwz)) {
		for (i = 0; i < HWZRAM_MAX_BUFFERS_USED; i++) {
			if (!dma_bufs[i])
				continue;

			dma_unmap_single(hwz->dev,
					 ENCODED_ADDR_TO_PHYS(dma_bufs[i]),
					 ENCODED_ADDR_TO_SIZE(dma_bufs[i]),
					 DMA_TO_DEVICE);
		}
	}

	if (daddr) {
		dma_unmap_page(hwz->dev, daddr, UNCOMPRESSED_BLOCK_SIZE,
			DMA_FROM_DEVICE);
	}

	atomic64_inc(&hwz->stats->total_decompr_commands);
	cmpl->callback(cmpl);
	return ret;
}
EXPORT_SYMBOL(hwzram_impl_decompress_page_atomic);

int hwzram_impl_decompress_page(struct hwzram_impl *hwz,
				struct page *page,
				struct hwzram_impl_completion *cmpl)
{
	int index, i, ret = 0;
	uint64_t csize_data, dest_data;
	dma_addr_t daddr = 0;
	phys_addr_t page_phys = page_to_phys(page);
	uint16_t compr_size = cmpl->compr_size;

	/*
	 * if we have a lot of command sets (or forced) try to do it
	 * atomically
	 */
	if (hwzram_force_atomic_decompress ||
	    hwz->decompr_cmd_count >= num_present_cpus()) {
		ret = hwzram_impl_decompress_page_atomic(hwz, page, cmpl);
		if (ret != -EBUSY) {
			cmpl->callback(cmpl);
			return ret;
		}
		/* If got -EBUSY, then fallback to non-atomic operation */
	}

	do {
		index = hwzram_impl_get_decompr_index(hwz, cmpl);
		if (index < 0)  {
			pr_info("%s: all cmd sets are busy\n", __func__);
			cpu_relax();
		}
	} while (index < 0);

	pr_devel("%s: cmd set [%u] size 0x%x dest %pa\n",
		 __func__, index, compr_size, &page_phys);

	memcpy(cmpl->dma_bufs, cmpl->buffers,
	       sizeof(phys_addr_t) * HWZRAM_MAX_BUFFERS_USED);

	csize_data = compr_size << ZRAM_DCMD_CSIZE_SIZE_SHIFT;
	dest_data = page_to_phys(page);

	if (hwzram_non_coherent(hwz)) {
		daddr = dest_data = dma_map_page(hwz->dev, page, 0,
						 UNCOMPRESSED_BLOCK_SIZE,
						 DMA_FROM_DEVICE);
		if (dma_mapping_error(hwz->dev, daddr)) {
			pr_err("%s: error mapping page 0x%llx for "
			       "decompression\n",
			       hwz->name, dest_data);
			preempt_enable();
			return -ENOMEM;
		}
	}
	cmpl->daddr = daddr;

	dest_data |= ((uint64_t)HWZRAM_DCMD_PEND) << ZRAM_DCMD_DEST_STATUS_SHIFT;
	dest_data |= 1ULL << ZRAM_DCMD_DEST_INTR_SHIFT;

	hwzram_write_register(hwz, ZRAM_DCMD_CSIZE(index), csize_data);

	for (i = 0; i < HWZRAM_MAX_BUFFERS_USED; i++) {
		unsigned int size = ENCODED_ADDR_TO_SIZE(cmpl->dma_bufs[i]);
		uint64_t encoded_size = ffs(size) - ZRAM_MIN_SIZE_SHIFT;
		uint64_t addr = ENCODED_ADDR_TO_PHYS(cmpl->dma_bufs[i]);
		uint64_t data;

		/* Set to 0 for representing "no buffer" */
		if (!cmpl->dma_bufs[i]) {
			hwzram_write_register(hwz, ZRAM_DCMD_BUF0(index) +
					      (0x8 * i), 0);
			continue;
		}

		if (hwzram_non_coherent(hwz)) {
			void *dest = phys_to_virt(addr);
			addr = dma_map_single(hwz->dev, dest, size,
					      DMA_TO_DEVICE);
			if (dma_mapping_error(hwz->dev, addr)) {
				pr_err("%s: error mapping buffer 0x%llx for "
				       "decompression\n",
				       hwz->name, addr);
				ret = -ENOMEM;
				cmpl->decompr_status = HWZRAM_DCMD_ERROR;
				goto out_dma_unmap;
			}
			cmpl->dma_bufs[i] = PHYS_ADDR_TO_ENCODED(addr, size);
			pr_devel("%s: [%u] dest %p dma_bufs[%u] = %pad (%u)\n",
				hwz->name, index, dest, i, &cmpl->dma_bufs[i],
				size);
		}
		data = addr | encoded_size << ZRAM_DCMD_BUF_SIZE_SHIFT;
		pr_devel("%s [%u] buf %u data = 0x%llx\n", hwz->name, index, i,
			 data);
		hwzram_write_register(hwz, ZRAM_DCMD_BUF0(index) + (0x8 * i),
				      data);
	}
	hwzram_write_register(hwz, ZRAM_DCMD_DEST(index), dest_data);
	hwzram_impl_rearm_timer(hwz);

	return 0;

out_dma_unmap:
	if (hwzram_non_coherent(hwz)) {
		for (i = 0; i < HWZRAM_MAX_BUFFERS_USED; i++) {
			if (!cmpl->dma_bufs[i])
				continue;

			dma_unmap_single(hwz->dev,
					 ENCODED_ADDR_TO_PHYS(cmpl->dma_bufs[i]),
					 ENCODED_ADDR_TO_SIZE(cmpl->dma_bufs[i]),
					 DMA_TO_DEVICE);
		}
	}

	if (daddr) {
		dma_unmap_page(hwz->dev, daddr, UNCOMPRESSED_BLOCK_SIZE,
			DMA_FROM_DEVICE);
	}

	hwzram_impl_put_decompr_index(hwz, index);
	cmpl->callback(cmpl);

	return ret;
}
EXPORT_SYMBOL(hwzram_impl_decompress_page);

int hwzram_cache_invl_buf(struct hwzram_impl *hwz, phys_addr_t paddr,
			  size_t size)
{
	dma_addr_t daddr = dma_map_single(hwz->dev,
					  phys_to_virt(paddr),
					  UNCOMPRESSED_BLOCK_SIZE,
					  DMA_FROM_DEVICE);
	if (dma_mapping_error(hwz->dev, daddr)) {
		pr_err("%s: error mapping buffer %pap for copy\n",
		       __func__, &paddr);
		return -ENOMEM;
	}
	dma_sync_single_range_for_cpu(hwz->dev,
					 daddr, 0,
					 UNCOMPRESSED_BLOCK_SIZE,
					 DMA_FROM_DEVICE);
	dma_unmap_single(hwz->dev, daddr, UNCOMPRESSED_BLOCK_SIZE,
				 DMA_FROM_DEVICE);
	return 0;
}

int hwzram_impl_copy_buf(struct hwzram_impl *hwz, struct page *page,
			 phys_addr_t *bufs)
{
	void *dest_map, *src_map;
	phys_addr_t paddr;
	unsigned int i, size, offset, copied_size = 0;
	int ret = 0;

	/* right now we assume the kernel is using 4KiB pages */
	BUILD_BUG_ON(PAGE_SHIFT != UNCOMPRESSED_BLOCK_SIZE_LOG2);

	dest_map = kmap_atomic(page);
	if (!dest_map) {
		pr_err("%s: kmap_atomic() failed for dest\n", __func__);
		return -ENOMEM;
	}

	for (i = 0; i < HWZRAM_MAX_BUFFERS_USED; i++) {
		if (!bufs[i])
			continue;

		paddr = ENCODED_ADDR_TO_PHYS(bufs[i]);
		size = ENCODED_ADDR_TO_SIZE(bufs[i]);
		offset = paddr & (PAGE_SIZE - 1);

		if (hwz->need_cache_invalidate || hwzram_force_non_coherent) {
			if (hwzram_cache_invl_buf(hwz, paddr, size)) {
				pr_err("%s: unable to invalidate %pap (%u)\n",
				       hwz->name, &paddr, size);
				ret = -ENOMEM;
				goto out;
			}
		}

		src_map = kmap_atomic(pfn_to_page(paddr >> PAGE_SHIFT));
		if (!src_map) {
			pr_err("%s: kmap_atomic() failed for src\n", __func__);
			kunmap_atomic(dest_map);
			return -ENOMEM;
		}

		memcpy(dest_map + copied_size, src_map + offset, size);
		copied_size += size;
		kunmap_atomic(src_map);
	}

	if (copied_size != UNCOMPRESSED_BLOCK_SIZE) {
		pr_err("%s: %s unexpected total size %u vs %u\n",
		       hwz->name, __func__, size,
			UNCOMPRESSED_BLOCK_SIZE);
		ret = -EINVAL;
	}

out:
	kunmap_atomic(dest_map);

	return ret;
}
EXPORT_SYMBOL(hwzram_impl_copy_buf);

void hwzram_impl_raw_test_prepare(struct hwzram_impl *hwz)
{
	__hwzram_impl_destroy(hwz);
}
EXPORT_SYMBOL(hwzram_impl_raw_test_prepare);

int hwzram_impl_raw_test_reinit(struct hwzram_impl *hwz)
{
	struct hwzram_impl *ret = __hwzram_impl_init(hwz,
						     hwz->fifo_size,
						     hwz->irqs_copy,
						     hwz->irq_count);
	if (IS_ERR(ret)) {
		devm_kfree(hwz->dev, hwz);
		return PTR_ERR_OR_ZERO(ret);
	}

	return 0;
}
EXPORT_SYMBOL(hwzram_impl_raw_test_reinit);

void hwzram_raw_test_prepare(struct hwzram *hwz)
{
	hwzram_impl_raw_test_prepare(hwz->c_hwz);
	if (hwz->c_hwz != hwz->d_hwz)
		hwzram_impl_raw_test_prepare(hwz->d_hwz);
}
EXPORT_SYMBOL(hwzram_raw_test_prepare);

int hwzram_raw_test_reinit(struct hwzram *hwz)
{
	int ret = hwzram_impl_raw_test_reinit(hwz->c_hwz);
	if (ret) {
		pr_err("%s: failed to reinit compress\n", __func__);
		if (hwz->c_hwz != hwz->d_hwz)
			hwzram_impl_destroy(hwz->d_hwz);
		return ret;
	}
	if (hwz->c_hwz != hwz->d_hwz) {
		ret = hwzram_impl_raw_test_reinit(hwz->d_hwz);
		if (ret) {
			pr_err("%s: failed to reinit decompress\n", __func__);
			hwzram_impl_destroy(hwz->c_hwz);
			return ret;
		}
	}
	return 0;
}
EXPORT_SYMBOL(hwzram_raw_test_reinit);



module_param(hwzram_force_non_coherent, bool, 0644);
module_param(hwzram_force_4B_reg_access, bool, 0644);
module_param(hwzram_force_timer, bool, 0644);
module_param(hwzram_enable_cinterp_ctrl, bool, 0644);

MODULE_AUTHOR("Sonny Rao");
MODULE_DESCRIPTION("Google Hardware Memory compression accelerator");
