 /*
 * Copyright (C) 2012 The Chromium OS Authors <chromium-os-dev@chromium.org>
 *                    All Rights Reserved.
 *
 * Cache interface for dm-verity. This implements a cache which records
 * block device reads during boot, permits these ordered blocks to be
 * written to a block device by user space, and then use this 'cache' to
 * read blocks during the next read.
 *
 * The intended use is to remove small block and out-of-order reads from
 * the boot path.
 *
 * This file is released under the GPL.
 *
 * TODO(sjg) Document theory of operation.
 */

#include <linux/device-mapper.h>
#include <linux/slab.h>
#include <linux/workqueue.h>

#include "dm-verity.h"
#include "dm-vcache.h"

/* Debugging feature */
#if 0
#define DMCACHE(fmt, args...)	DMINFO(fmt, ## args)
#else
#define DMCACHE(...)
#endif

/*
 * This holds information about a block read from verity. We collect all
 * of these reads to track performance and timing.
 *
 * The block size is a constant: VERITY_BLOCK_SIZE. We assume that a single
 * read of more blocks than an 'unsigned long' can hold are unlikely (this
 * would be 16TB at present). Verity requires that reads do not exceed its
 * limit anyway, I think. That limit is the number of hashes that can fit in
 * a block. For a block size of 4KB and a 32-byte hash, this is 128 hashes
 * per block, so the maximum read size is 128 * 4KB/block = 512KB.
 */
struct verity_entry {
	unsigned long long block;		/* aligned block index */
	unsigned long count;			/* aligned count in blocks */
	unsigned flags;				/* some flags (RECORDF_...) */
	unsigned wait_ns;	/* duration sitting on wait queue in ns */
	unsigned read_ns;	/* duration waiting for read to complete */
	unsigned wait_verify_ns; /* duration sitting on wait q for verify */
	unsigned verify_ns;	/* duration waiting for verify to complete */
	unsigned long cache_pos; /* block position of this data in cache */
	unsigned io_queue;	/* number of entries in io queue at issue */
	unsigned start_time_us;	/* start time in us since verity start */
	struct timespec now;	/* time when entry was recorded */
};

/*
 * A cache of data read from the device. In 'record' mode we support caching
 * data that we read from the device, and later writing that cache to the
 * device for use on the next boot.
 *
 * In 'playback' mode, we support reading the cache from the device and then
 * using it to avoid device access during boot.
 *
 * Cache block size is VERITY_BLOCK_SIZE, so anything here that
 * refers to a block means a block of this size.
 */
struct verity_cache {
	const char *name;		/* name of this cache */
	struct verity_config *vc;	/* pointer up to verity config */
	int error;			/* 0 if ok, -ve if an error occurred */
	struct work_struct work;	/* for reading the cache on startup */

	/*
	 * These keep track of the current r/w position in cache, in terms
	 * of entries (IO transactions consisting of one or more blocks)
	 * and blocks (each of VERITY_BLOCK_SIZE bytes).
	 *
	 * When recording data into the cache it is the next block/entry
	 * we will write to. When filling a previously-recorded cache from
	 * disk, it is the next entry/block we will read from disk.
	 */
	atomic_t entry_pos;	/* position of next entry read/written */
	atomic_t block_pos;	/* position of next block read/written */

	/* Used when recording blocks to put in the cache */
	int recording_active;		/* true if recording to cache */
	unsigned entry_alloced;		/* number of allocated blocks */
	struct verity_entry *entries;	/* the entries */
	unsigned long start_block;	/* start block of cache on device */
	unsigned long num_blocks;	/* size of cache in blocks */
	unsigned long block_size;	/* size of blocks in bytes */
	unsigned long block_shift;	/* block_size = 1 << block_shift */

	/*
	 * Things used for reading the cache at start-up, and subsequently
	 * providing hits from the cache.
	 */
	unsigned long first_data_block;	/* first block with actual data */
	unsigned long read_offset;	/* current read offset into cache */

	/*
	 * number of entries that will be in the cache once we finishing
	 * reading everything.
	 */
	unsigned long num_entries;

	struct timespec start_time;	/* Time when cache started up */
};

int dmvcache_claim_next_entry(struct verity_cache *cache)
{
	/* Subtract 1 from the count to get the position of the final entry */
	return atomic_inc_return(&cache->entry_pos) - 1;
}

/*
 * Check if we need to exxpand our record area, and do so if needed. This
 * may sleep.
 *
 * @param vc		Verity config information
 * @param entrynum	Sequence number that we need to make space for
 *			This must be <= cache->entry_alloced
 * @return 0 if ok, -ENOMEM if out of memory
 */
int dmvcache_check_record_area(struct verity_cache *cache, unsigned entrynum)
{
	/* Put a sensible limit on this */
	if (entrynum < 0x80000000U && cache->recording_active
			&& cache->entry_alloced <= entrynum) {
		unsigned alloced = cache->entry_alloced;
		struct verity_entry *new_blk;

		if (!alloced)
			alloced = 256;
		while (alloced <= entrynum)
			alloced *= 2;
		new_blk = kzalloc(alloced * sizeof(struct verity_entry),
				  GFP_KERNEL);
		if (!new_blk) {
			pr_err("dm-verity: recording area exhausted at %u\n",
			       cache->entry_alloced);
			cache->recording_active = false;
			return -ENOMEM;
		}
		if (cache->entry_alloced)
			memcpy(new_blk, cache->entries,
			       cache->entry_alloced *
					sizeof(struct verity_entry));
		cache->entry_alloced = alloced;
		cache->entries = new_blk;
		pr_debug("dm-verity: recording area size now %u\n", alloced);
	}

	return 0;
}

struct verity_entry *dmvcache_record_io(struct verity_cache *cache,
		unsigned entrynum, struct bio *bio, unsigned long long block,
		unsigned long count, unsigned flags, unsigned int io_queue,
		struct timespec *start_time)
{
	if (cache->recording_active && entrynum < cache->entry_alloced) {
		struct verity_entry *entry;
		struct timespec ts;

		entry = &cache->entries[entrynum];
		ktime_get_ts(&entry->now);
		entry->block = block;
		entry->count = count;
		entry->flags = flags;
		entry->cache_pos = -1UL;
		BUG_ON(entry->block >= cache->start_block);

		/* See if this IO is small enough to cache */
#ifdef RECORD_CACHE
		if (bio && count <= VERITY_LARGEST_CACHED_IO)
			err = cache_data(cache, entry->block,
				&entry->cache_pos, bio, count);
		else
			DMDEBUG("block count %lu too big - not caching",
				count);
		if (!err) {
			compare_against_playcache(cache, &cache->vc->playcache,
					  entry);
		}
#endif
		entry->io_queue = io_queue;
		ts = entry->now;
		timespec_sub(ts, cache->start_time);

		entry->start_time_us = ts.tv_sec * 1000000 + ts.tv_nsec / 1000;

		return entry;
	}

	return NULL;
}

void dmvcache_update_entry_times(struct verity_entry *entry,
				 struct timespec *start_time,
				 struct timespec *read_time,
				 struct timespec *verify_q_time,
				 struct timespec *verify_start_time)
{
	unsigned start, read, verify_q, verify_start, now;

	start = timespec_to_ns(start_time);
	read = timespec_to_ns(read_time);
	verify_q = timespec_to_ns(verify_q_time);
	verify_start = timespec_to_ns(verify_start_time);
	now = timespec_to_ns(&entry->now);

	entry->wait_ns = read - start;
	entry->read_ns = verify_q - read;
	entry->wait_verify_ns = verify_start - verify_q;
	entry->verify_ns = now - verify_start;
}

void dmvcache_set_active(struct verity_cache *cache, int active)
{
	cache->recording_active = active;
}

struct verity_cache *dmvcache_init(struct verity_config *vc,
		const char *name, sector_t start_sector,
		unsigned long block_shift, unsigned long num_blocks)
{
	struct verity_cache *cache;

	/* For simplicity we assume that one page == one block */
	BUG_ON(PAGE_SHIFT != block_shift);

	cache = kmalloc(sizeof(*cache), GFP_KERNEL);
	if (!cache)
		return NULL;

	cache->vc = vc;
	cache->name = name;
	cache->block_shift = block_shift;
	cache->block_size = 1 << block_shift;
	cache->num_blocks = num_blocks;
	atomic_set(&cache->block_pos, 0);
	atomic_set(&cache->entry_pos, 0);
	cache->entry_alloced = 0;
	cache->recording_active = true;

	/* Start cache on the next block boundary after the hash area */
	cache->start_block = DIV_ROUND_UP(to_bytes(start_sector),
					  cache->block_size);
	pr_info("verity: %s cache at %lu MB, size %lu blocks, %lu MB\n",
		cache->name,
		cache->start_block * cache->block_size >> 20,
		num_blocks,
		(num_blocks * cache->block_size) >> 20);

	ktime_get_ts(&cache->start_time);
	return cache;
}

void dmvcache_destroy(struct verity_cache *cache)
{
	kfree(cache);
}
