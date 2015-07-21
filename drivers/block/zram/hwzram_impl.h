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
 * Sonny Rao <sonnyrao@chromium.org>
 */

#ifndef _HWZRAM_IMPL_H_
#define _HWZRAM_IMPL_H_

#include <asm/atomic.h>
#include <linux/completion.h>
#include <linux/dma-mapping.h>
#include <linux/slab.h>
#include "hwzram.h"


/*
 * Why do we have this "impl" thing?
 *
 * Its purpose is to separate out the code which interacts with the
 * hardware from the layers above it -- i.e. either zram (block
 * device) or zswap (front swap) or anything else.  This code also
 * handles memory allocation, so layers above might need to call into
 * this code to free up memory that is no longer used.
 */

struct hwzram_impl_stats {
	/* these are all protected by the lock on the fifo */
	uint64_t compr_total_commands;
	uint64_t fifo_full_stalls;
	/* uint64_t compr_status_compressed; */
	/* uint64_t compr_status_copied; */
	/* uint64_t compr_status_zero; */
	/* uint64_t compr_status_abort; */
	/* uint64_t compr_status_error; */
	uint64_t compr_fifo_resets;

	/* decompress is atomic to avoid doing things under a lock */
	atomic64_t total_decompr_commands;
};

/* !!! hacky memory allocator, re-uses slabs for now */
struct hwzram_impl_allocator {
	struct kmem_cache *size_allocator[ZRAM_NUM_OF_POSSIBLE_SIZES];
	atomic64_t size_count[ZRAM_NUM_OF_POSSIBLE_SIZES];
};

struct hwzram_impl_completion {
	void (*callback)(struct hwzram_impl_completion *);

	/* shared by compression and decompression */
	uint16_t compr_size;

	union {
		/* used for returning status of a compression */
		enum desc_status compr_status;
		/* used for returning status of a decompression */
		enum decompr_status decompr_status;
	};

	union {
		/* a copy of the source dma address, used by type 1 descriptors */
		dma_addr_t src_copy;
		/* copy of the destination dma address */
		dma_addr_t daddr;
	};

	union {
		/*
		 * These are the encoded addresses of the buffers used during
		 * compression. The encoding includes the size.
		 */
		phys_addr_t buffers[HWZRAM_MAX_BUFFERS_USED];

		/* copy of dma mapped source buffers */
		dma_addr_t dma_bufs[HWZRAM_MAX_BUFFERS_USED];
	};
};


#define HWZRAM_IMPL_MAX_NAME 8
#define HWZRAM_IMPL_MAX_DCMD 32
#define HWZRAM_IMPL_MAX_IRQS (HWZRAM_IMPL_MAX_DCMD + 2)

struct hwzram_impl {
	char name[HWZRAM_IMPL_MAX_NAME];
	unsigned int id;
	struct list_head hwzram_list;

	/* hardware characteristics */

	/* is the descriptor fifo fixed (in SRAM) or not (cacheable) */
	bool fifo_fixed;

	/* 4-byte vs 8-byte register access */
	bool full_width_reg_access;

	/*
	 * which descriptor type does this implementation use
	 * can be type 0 (64-byte) or type 1 (32-byte)
	 */
	uint8_t descriptor_type;
	uint8_t descriptor_size;

	/*
	 * implementations can specify how many buffers are used to store
	 * compressed data
	 */
	uint8_t max_buffer_count;

	/* need to flush out writes */
	bool need_cache_flush;

	/* need to invalidate prior to reads */
	bool need_cache_invalidate;

	/* how many decompression command sets are implemented */
	unsigned int decompr_cmd_count;

	/* how many compression fifos are implemented */
	unsigned int compr_fifo_count;

	/* relating to the fifo and masks used to do related calculations */
	uint16_t fifo_size;
	uint16_t fifo_index_mask;
	uint16_t fifo_color_mask;

	uint16_t write_index;

	/* a flag telling us to use cinterp_ctrl vs an interrupt per command */
	bool use_cinterp_ctrl;
	/* the current location of the interrupt index (includes color bit) */
	uint16_t fifo_interrupt_index;

	/* cached copy of HW complete index */
	uint16_t complete_index;

	__iomem uint8_t *regs;

	/* decompression register offset -- only needed on split implementations */
	unsigned int decompr_reg_offset;

	/* in-memory allocated location (not aligned) for cacheable fifo */
	void *fifo_alloc;

	/* 64B aligned compression command fifo of either type 0 or type 1 */
	void *fifo;

	/* if needed, fifo pages mapped for dma */
	dma_addr_t fifo_dma_addr;
	struct dma_attrs fifo_dma_attrs;

	spinlock_t fifo_lock;

	/* Array of completions to keep track of each ongoing compression */
	struct hwzram_impl_completion **completions;

	/* cache of free buffers, can sleep if needed while refilling  */
	struct mutex cached_bufs_lock;
	phys_addr_t cached_bufs[ZRAM_NUM_OF_FREE_BLOCKS];

	/* array of atomic variables to keep track of decompression sets*/
	atomic_t *decompr_cmd_used;

	struct hwzram_impl_completion
	   *decompr_completions[HWZRAM_IMPL_MAX_DCMD];

	/* parent device */
	struct device *dev;

	/* pointers to allocator and stats, might be shared */
	struct hwzram_impl_allocator *allocator;
	struct hwzram_impl_stats *stats;

	/*
	 * interrupts:
	 * one for errors
	 * one for compression
	 * one for each decompression command set
	 */
	int error_irq;
	int compr_irq;

	int decompr_irqs[HWZRAM_IMPL_MAX_DCMD];
	/* int decompr_irqs_count; */

	/* no interrupts, need to use a timer */
#define HWZRAM_TIMER_DELAY 100
	bool need_timer;
	struct timer_list timer;

	/*
	 * copy of initialization paramters so we can tear down run some raw
	 * tests and re-init later
	 */
	int irq_count;
	int irqs_copy[HWZRAM_IMPL_MAX_DCMD * 2];
};

/*
 * Structure to hide the internal implementation of the hardware.
 * some vendors implement both functions in a combined block while
 * others separate the functions.
 */
struct hwzram {
	struct hwzram_impl *c_hwz;
	struct hwzram_impl *d_hwz;

	/* shared software structures */
	struct hwzram_impl_allocator allocator;
	struct hwzram_impl_stats stats;

};

/* find an already probed hwzram instance */
struct hwzram *hwzram_get(void);

/* return an hzram instance that was aquired by hwzram_get */
void hwzram_return(struct hwzram *hwz);

/*
 * initialize hardware block - mostly meant to be used by hardware probe
 * functions.  If there is only one interrupt, it should be passed through
 * error_irq and the rest of the interrupt arguments should be zero.
 */
struct hwzram_impl *hwzram_impl_init(struct device *dev, uint16_t fifo_size,
				     phys_addr_t regs, int *irqs, int irq_count,
				     unsigned int decompr_reg_offset);

/* tear down hardware block, mostly done when hwzram_impl is unloaded */
void hwzram_impl_destroy(struct hwzram_impl *hwz);

/* returns true if this implementation supports compression */
bool hwzram_impl_supports_compr(struct hwzram_impl *hwz);

/* returns true if this implementation supports decompression */
bool hwzram_impl_supports_decompr(struct hwzram_impl *hwz);


/*
 * start a compression, returns non-zero if fifo is full
 *
 * the completion argument includes a callback which is called when
 * the compression is completed and returns the size, status, and
 * the memory used to store the compressed data.
 */
int hwzram_impl_compress_page(struct hwzram_impl *hwz, struct page *page,
			      struct hwzram_impl_completion *cmpl);


int hwzram_impl_decompress_page(struct hwzram_impl *hwz,
				struct page *page,
				struct hwzram_impl_completion *cmpl);

int hwzram_impl_decompress_page_atomic(struct hwzram_impl *hwz,
				       struct page *page,
				       struct hwzram_impl_completion *cmpl);

int hwzram_impl_copy_buf(struct hwzram_impl *hwz, struct page *page,
			 phys_addr_t *buf);

/* returns the currently set fifo size */
static inline uint16_t hwzram_impl_get_fifo_size(struct hwzram_impl *hwz)
{
	return hwz->fifo_size;
}

/* returns the number of supported decompression command sets */
static inline uint16_t hwzram_impl_get_dcmd_count(struct hwzram_impl *hwz)
{
	return hwz->decompr_cmd_count;
}

/* non "impl" versions of the functions */
static inline int hwzram_compress_page(struct hwzram *hwz,
				       struct page *page,
				       struct hwzram_impl_completion *cmpl)
{
	return hwzram_impl_compress_page(hwz->c_hwz, page, cmpl);
}


static inline int hwzram_decompress_page(struct hwzram *hwz,
					 struct page *page,
					 struct hwzram_impl_completion *cmpl)
{
	return hwzram_impl_decompress_page(hwz->d_hwz, page, cmpl);
}

static inline
int hwzram_decompress_page_atomic(struct hwzram *hwz,
				  struct page *page,
				  struct hwzram_impl_completion *cmpl)
{
	return hwzram_impl_decompress_page_atomic(hwz->d_hwz, page, cmpl);
}

static inline
int hwzram_copy_buf(struct hwzram *hwz, struct page *page,
			 phys_addr_t *buf)
{
	return hwzram_impl_copy_buf(hwz->c_hwz, page, buf);
}

static inline uint16_t hwzram_get_fifo_size(struct hwzram *hwz)
{
	return hwzram_impl_get_fifo_size(hwz->c_hwz);
}

/* returns the number of supported decompression command sets */
static inline uint16_t hwzram_get_dcmd_count(struct hwzram *hwz)
{
	return hwzram_impl_get_dcmd_count(hwz->d_hwz);
}


/*
 * free a set of buffers which were returned through a compression
 * command completion
 */
void hwzram_impl_free_buffers(struct hwzram_impl *hwz, phys_addr_t *bufs);

uint64_t hwzram_impl_get_total_used(struct hwzram_impl *hwz);

static inline void hwzram_free_buffers(struct hwzram *hwz, phys_addr_t *bufs)
{
	hwzram_impl_free_buffers(hwz->c_hwz, bufs);
}

static inline
uint64_t hwzram_get_total_used(struct hwzram *hwz)
{
	return hwzram_impl_get_total_used(hwz->c_hwz);
}

/* test only APIs */
enum hwzram_impl_type {
	HWZRAM_COMPR,
	HWZRAM_DECOMPR,
	HWZRAM_BOTH,
};

/* find an already probed hwzram instance */
struct hwzram_impl *hwzram_impl_get(enum hwzram_impl_type type);

/* return a hwzram instance that was aquired by hwzram_impl_get */
void hwzram_return_impl(struct hwzram_impl *hwz);

/*
 * register function can be used by "raw" tests after
 * hwzram_raw_test_prepare
 */
void hwzram_write_register(struct hwzram_impl *hwz, unsigned int offset,
			   uint64_t val);
uint64_t hwzram_read_register(struct hwzram_impl *hwz,
			      unsigned int offset);
void hwzram_impl_raw_test_prepare(struct hwzram_impl *hwz);
int hwzram_impl_raw_test_reinit(struct hwzram_impl *hwz);

void hwzram_raw_test_prepare(struct hwzram *hwz);
int hwzram_raw_test_reinit(struct hwzram *hwz);


#endif /* _HWZRAM_IMPL_H_ */
