/*
 * Hardware Compressed RAM block device
 * GOOGLE INC CONFIDENTIAL PROPRIETARY
 * Copyright 2015 Google Inc. All Rights Reserved.
 *
 * This file contains information which is the proprietary property
 * of Google Inc.  This file is confidential and its contents may not
 * be disclosed without the expressed written consent of Google Inc.
 *
 * Sonny Rao <sonnyrao@chromium.org>
 *
 * Based on Compressed RAM block device (zram)
 *
 * Copyright (C) 2008, 2009, 2010  Nitin Gupta
 *               2012, 2013 Minchan Kim
 *
 * This code is released using a dual license strategy: BSD/GPL
 * You can choose the licence that better fits your requirements.
 *
 * Released under the terms of 3-clause BSD License
 * Released under the terms of GNU General Public License Version 2.0
 *
 */

#ifndef _HWZRAM_DRV_H_
#define _HWZRAM_DRV_H_

#include <linux/spinlock.h>
#include <linux/atomic.h>
#include <linux/zsmalloc.h>

#include "hwzram_impl.h"

/*
 * Some arbitrary value. This is just to catch
 * invalid value for num_devices module parameter.
 */
static const unsigned max_num_devices = 32;

#define SECTOR_SHIFT		9
#define SECTORS_PER_PAGE_SHIFT	(PAGE_SHIFT - SECTOR_SHIFT)
#define SECTORS_PER_PAGE	(1 << SECTORS_PER_PAGE_SHIFT)
#define HWZRAM_LOGICAL_BLOCK_SHIFT 12
#define HWZRAM_LOGICAL_BLOCK_SIZE	(1 << HWZRAM_LOGICAL_BLOCK_SHIFT)
#define HWZRAM_SECTOR_PER_LOGICAL_BLOCK	\
	(1 << (HWZRAM_LOGICAL_BLOCK_SHIFT - SECTOR_SHIFT))


/*
 * The lower ZRAM_FLAG_SHIFT bits of table.value is for
 * object size (excluding header), the higher bits is for
 * zram_pageflags.
 *
 * zram is mainly used for memory efficiency so we want to keep memory
 * footprint small so we can squeeze size and flags into a field.
 * The lower ZRAM_FLAG_SHIFT bits is for object size (excluding header),
 * the higher bits is for zram_pageflags.
 */
#define HWZRAM_FLAG_SHIFT 24

/* Flags for zram pages (table[page_no].value) */
enum hwzram_pageflags {
	/* Page consists entirely of zeros */
	HWZRAM_DRV_ZERO = HWZRAM_FLAG_SHIFT + 1,
	HWZRAM_DRV_ACCESS,	/* page in now accessed */

	__NR_HWZRAM_PAGEFLAGS,
};

/*-- Data structures */

struct hwzram_completion {
	struct hwzram_impl_completion impl;
	struct hwzram_drv *hwzram;
	struct bio *bio;
	u32 index;
	bool endio;
	bool used;
};

/* Allocated for each disk page */
struct hwzram_table_entry {
	unsigned long value;
	phys_addr_t compressed_buffers[HWZRAM_MAX_BUFFERS_USED];
};

struct hwzram_stats {
	atomic64_t compr_data_size;	/* compressed size of pages stored */
	atomic64_t num_reads;	/* failed + successful */
	atomic64_t num_writes;	/* --do-- */
	atomic64_t failed_reads;	/* can happen when memory is too low */
	atomic64_t failed_writes;	/* can happen when memory is too low */
	atomic64_t invalid_io;	/* non-page-aligned I/O requests */
	atomic64_t notify_free;	/* no. of swap slot free notifications */
	atomic64_t zero_pages;		/* no. of zero filled pages */
	atomic64_t pages_stored;	/* no. of pages currently stored */
	atomic_long_t max_used_pages;	/* no. of maximum pages stored */
};

struct hwzram_meta {
	struct hwzram_table_entry *table;
};

struct hwzram_slot_free {
	unsigned long index;
	struct hwzram_slot_free *next;
};

struct hwzram_drv {
	bool used;
	struct hwzram_meta *meta;
	struct request_queue *queue;
	struct gendisk *disk;
	struct hwzram *hwz;

	/* Handle asynchronous free requests */
	struct work_struct free_work;
	struct hwzram_slot_free *slot_free_rq;
	spinlock_t slot_free_lock;

	/* Prevent concurrent execution of device init, reset and R/W request */
	struct rw_semaphore init_lock;
	/*
	 * This is the limit on amount of *uncompressed* worth of data
	 * we can store in a disk.
	 */
	u64 disksize;	/* bytes */
	atomic_t nr_opens;	/* number of active file handles */
	struct hwzram_stats stats;
	/*
	 * the number of pages zram can consume for storing compressed data
	 */
	unsigned long limit_pages;

	/* number of possible outstanding completions */
	unsigned int compr_cmpl_count;
	unsigned int decompr_cmpl_count;

	/* hints on what should be used */
	int compr_cmpl_next_free;
	int decompr_cmpl_next_free;

	struct hwzram_completion *compr_cmpls;
	struct hwzram_completion *decompr_cmpls;

};
#endif /* _HWZRAM_DRV_H */
