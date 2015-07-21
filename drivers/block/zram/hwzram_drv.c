/*
 * Compressed RAM block device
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

#define KMSG_COMPONENT "hwzram"
#define pr_fmt(fmt) KMSG_COMPONENT ": " fmt

#ifdef CONFIG_HWZRAM_DEBUG
#define DEBUG
#endif

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/bio.h>
#include <linux/bitops.h>
#include <linux/blkdev.h>
#include <linux/buffer_head.h>
#include <linux/device.h>
#include <linux/genhd.h>
#include <linux/highmem.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/vmalloc.h>
#include <linux/err.h>

#include "hwzram_drv.h"

/* Globals */
static int hwzram_major;
static struct hwzram *hwzram_devices;
static const char *default_compressor = "lzo";

/* Module params (documentation at end) */
static unsigned int num_devices = 1;

#define HWZRAM_ATTR_RO(name)						\
static ssize_t hwzram_attr_##name##_show(struct device *d,		\
				struct device_attribute *attr, char *b)	\
{									\
	struct hwzram *hwzram = dev_to_hwzram(d);				\
	return scnprintf(b, PAGE_SIZE, "%llu\n",			\
		(u64)atomic64_read(&hwzram->stats.name));			\
}									\
static struct device_attribute dev_attr_##name =			\
	__ATTR(name, S_IRUGO, hwzram_attr_##name##_show, NULL);

static inline int init_done(struct hwzram *hwzram)
{
	return hwzram->meta != NULL;
}

static inline struct hwzram *dev_to_hwzram(struct device *dev)
{
	return (struct hwzram *)dev_to_disk(dev)->private_data;
}

static ssize_t disksize_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct hwzram *hwzram = dev_to_hwzram(dev);

	return scnprintf(buf, PAGE_SIZE, "%llu\n", hwzram->disksize);
}

static ssize_t initstate_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	u32 val;
	struct hwzram *hwzram = dev_to_hwzram(dev);

	down_read(&hwzram->init_lock);
	val = init_done(hwzram);
	up_read(&hwzram->init_lock);

	return scnprintf(buf, PAGE_SIZE, "%u\n", val);
}

static ssize_t orig_data_size_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct hwzram *hwzram = dev_to_hwzram(dev);

	return scnprintf(buf, PAGE_SIZE, "%llu\n",
		(u64)(atomic64_read(&hwzram->stats.pages_stored)) << PAGE_SHIFT);
}

static ssize_t mem_used_total_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	u64 val = 0;
	struct hwzram *hwzram = dev_to_hwzram(dev);

	down_read(&hwzram->init_lock);
	if (init_done(hwzram)) {
		struct hwzram_meta *meta = hwzram->meta;
		val = zs_get_total_pages(meta->mem_pool);
	}
	up_read(&hwzram->init_lock);

	return scnprintf(buf, PAGE_SIZE, "%llu\n", val << PAGE_SHIFT);
}

static ssize_t max_comp_streams_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	int val;
	struct hwzram *hwzram = dev_to_hwzram(dev);

	down_read(&hwzram->init_lock);
	val = hwzram->max_comp_streams;
	up_read(&hwzram->init_lock);

	return scnprintf(buf, PAGE_SIZE, "%d\n", val);
}

static ssize_t mem_limit_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	u64 val;
	struct hwzram *hwzram = dev_to_hwzram(dev);

	down_read(&hwzram->init_lock);
	val = hwzram->limit_pages;
	up_read(&hwzram->init_lock);

	return scnprintf(buf, PAGE_SIZE, "%llu\n", val << PAGE_SHIFT);
}

static ssize_t mem_limit_store(struct device *dev,
		struct device_attribute *attr, const char *buf, size_t len)
{
	u64 limit;
	char *tmp;
	struct hwzram *hwzram = dev_to_hwzram(dev);

	limit = memparse(buf, &tmp);
	if (buf == tmp) /* no chars parsed, invalid input */
		return -EINVAL;

	down_write(&hwzram->init_lock);
	hwzram->limit_pages = PAGE_ALIGN(limit) >> PAGE_SHIFT;
	up_write(&hwzram->init_lock);

	return len;
}

static ssize_t mem_used_max_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	u64 val = 0;
	struct hwzram *hwzram = dev_to_hwzram(dev);

	down_read(&hwzram->init_lock);
	if (init_done(hwzram))
		val = atomic_long_read(&hwzram->stats.max_used_pages);
	up_read(&hwzram->init_lock);

	return scnprintf(buf, PAGE_SIZE, "%llu\n", val << PAGE_SHIFT);
}

static ssize_t mem_used_max_store(struct device *dev,
		struct device_attribute *attr, const char *buf, size_t len)
{
	int err;
	unsigned long val;
	struct hwzram *hwzram = dev_to_hwzram(dev);

	err = kstrtoul(buf, 10, &val);
	if (err || val != 0)
		return -EINVAL;

	down_read(&hwzram->init_lock);
	if (init_done(hwzram)) {
		struct hwzram_meta *meta = hwzram->meta;
		atomic_long_set(&hwzram->stats.max_used_pages,
				zs_get_total_pages(meta->mem_pool));
	}
	up_read(&hwzram->init_lock);

	return len;
}

static ssize_t max_comp_streams_store(struct device *dev,
		struct device_attribute *attr, const char *buf, size_t len)
{
	int num;
	struct hwzram *hwzram = dev_to_hwzram(dev);
	int ret;

	ret = kstrtoint(buf, 0, &num);
	if (ret < 0)
		return ret;
	if (num < 1)
		return -EINVAL;

	down_write(&hwzram->init_lock);
	if (init_done(hwzram)) {
		if (!zcomp_set_max_streams(hwzram->comp, num)) {
			pr_info("Cannot change max compression streams\n");
			ret = -EINVAL;
			goto out;
		}
	}

	hwzram->max_comp_streams = num;
	ret = len;
out:
	up_write(&hwzram->init_lock);
	return ret;
}

static ssize_t comp_algorithm_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	size_t sz;
	struct hwzram *hwzram = dev_to_hwzram(dev);

	down_read(&hwzram->init_lock);
	sz = zcomp_available_show(hwzram->compressor, buf);
	up_read(&hwzram->init_lock);

	return sz;
}

static ssize_t comp_algorithm_store(struct device *dev,
		struct device_attribute *attr, const char *buf, size_t len)
{
	struct hwzram *hwzram = dev_to_hwzram(dev);
	down_write(&hwzram->init_lock);
	if (init_done(hwzram)) {
		up_write(&hwzram->init_lock);
		pr_info("Can't change algorithm for initialized device\n");
		return -EBUSY;
	}
	strlcpy(hwzram->compressor, buf, sizeof(hwzram->compressor));
	up_write(&hwzram->init_lock);
	return len;
}

/* flag operations needs meta->tb_lock */
static int hwzram_test_flag(struct hwzram_meta *meta, u32 index,
			enum hwzram_pageflags flag)
{
	return meta->table[index].value & BIT(flag);
}

static void hwzram_set_flag(struct hwzram_meta *meta, u32 index,
			enum hwzram_pageflags flag)
{
	meta->table[index].value |= BIT(flag);
}

static void hwzram_clear_flag(struct hwzram_meta *meta, u32 index,
			enum hwzram_pageflags flag)
{
	meta->table[index].value &= ~BIT(flag);
}

static size_t hwzram_get_obj_size(struct hwzram_meta *meta, u32 index)
{
	return meta->table[index].value & (BIT(HWZRAM_FLAG_SHIFT) - 1);
}

static void hwzram_set_obj_size(struct hwzram_meta *meta,
					u32 index, size_t size)
{
	unsigned long flags = meta->table[index].value >> HWZRAM_FLAG_SHIFT;

	meta->table[index].value = (flags << HWZRAM_FLAG_SHIFT) | size;
}

static inline int is_partial_io(struct bio_vec *bvec)
{
	return bvec->bv_len != PAGE_SIZE;
}

/*
 * Check if request is within bounds and aligned on hwzram logical blocks.
 */
static inline int valid_io_request(struct hwzram *hwzram, struct bio *bio)
{
	u64 start, end, bound;

	/* unaligned request */
	if (unlikely(bio->bi_iter.bi_sector &
		     (HWZRAM_SECTOR_PER_LOGICAL_BLOCK - 1)))
		return 0;
	if (unlikely(bio->bi_iter.bi_size & (HWZRAM_LOGICAL_BLOCK_SIZE - 1)))
		return 0;

	start = bio->bi_iter.bi_sector;
	end = start + (bio->bi_iter.bi_size >> SECTOR_SHIFT);
	bound = hwzram->disksize >> SECTOR_SHIFT;
	/* out of range range */
	if (unlikely(start >= bound || end > bound || start > end))
		return 0;

	/* I/O request is valid */
	return 1;
}

static void hwzram_meta_free(struct hwzram_meta *meta)
{
	zs_destroy_pool(meta->mem_pool);
	vfree(meta->table);
	kfree(meta);
}

static struct hwzram_meta *hwzram_meta_alloc(u64 disksize)
{
	size_t num_pages;
	struct hwzram_meta *meta = kmalloc(sizeof(*meta), GFP_KERNEL);
	if (!meta)
		goto out;

	num_pages = disksize >> PAGE_SHIFT;
	meta->table = vzalloc(num_pages * sizeof(*meta->table));
	if (!meta->table) {
		pr_err("Error allocating hwzram address table\n");
		goto free_meta;
	}

	meta->mem_pool = zs_create_pool(GFP_NOIO | __GFP_HIGHMEM);
	if (!meta->mem_pool) {
		pr_err("Error creating memory pool\n");
		goto free_table;
	}

	return meta;

free_table:
	vfree(meta->table);
free_meta:
	kfree(meta);
	meta = NULL;
out:
	return meta;
}

static void update_position(u32 *index, int *offset, struct bio_vec *bvec)
{
	if (*offset + bvec->bv_len >= PAGE_SIZE)
		(*index)++;
	*offset = (*offset + bvec->bv_len) % PAGE_SIZE;
}

static int page_zero_filled(void *ptr)
{
	unsigned int pos;
	unsigned long *page;

	page = (unsigned long *)ptr;

	for (pos = 0; pos != PAGE_SIZE / sizeof(*page); pos++) {
		if (page[pos])
			return 0;
	}

	return 1;
}

static void handle_zero_page(struct bio_vec *bvec)
{
	struct page *page = bvec->bv_page;
	void *user_mem;

	user_mem = kmap_atomic(page);
	if (is_partial_io(bvec))
		memset(user_mem + bvec->bv_offset, 0, bvec->bv_len);
	else
		clear_page(user_mem);
	kunmap_atomic(user_mem);

	flush_dcache_page(page);
}


/*
 * To protect concurrent access to the same index entry,
 * caller should hold this table index entry's bit_spinlock to
 * indicate this index entry is accessing.
 */
static void hwzram_free_page(struct hwzram *hwzram, size_t index)
{
	struct hwzram_meta *meta = hwzram->meta;
	unsigned long handle = meta->table[index].handle;

	if (unlikely(!handle)) {
		/*
		 * No memory is allocated for zero filled pages.
		 * Simply clear zero page flag.
		 */
		if (hwzram_test_flag(meta, index, HWZRAM_ZERO)) {
			hwzram_clear_flag(meta, index, HWZRAM_ZERO);
			atomic64_dec(&hwzram->stats.zero_pages);
		}
		return;
	}

	zs_free(meta->mem_pool, handle);

	atomic64_sub(hwzram_get_obj_size(meta, index),
			&hwzram->stats.compr_data_size);
	atomic64_dec(&hwzram->stats.pages_stored);

	meta->table[index].handle = 0;
	hwzram_set_obj_size(meta, index, 0);
}

static int hwzram_decompress_page(struct hwzram *hwzram, char *mem, u32 index)
{
	int ret = 0;
	unsigned char *cmem;
	struct hwzram_meta *meta = hwzram->meta;
	unsigned long handle;
	size_t size;

	bit_spin_lock(HWZRAM_ACCESS, &meta->table[index].value);
	handle = meta->table[index].handle;
	size = hwzram_get_obj_size(meta, index);

	if (!handle || hwzram_test_flag(meta, index, HWZRAM_ZERO)) {
		bit_spin_unlock(HWZRAM_ACCESS, &meta->table[index].value);
		clear_page(mem);
		return 0;
	}

	cmem = zs_map_object(meta->mem_pool, handle, ZS_MM_RO);
	if (size == PAGE_SIZE)
		copy_page(mem, cmem);
	else
		ret = zcomp_decompress(hwzram->comp, cmem, size, mem);
	zs_unmap_object(meta->mem_pool, handle);
	bit_spin_unlock(HWZRAM_ACCESS, &meta->table[index].value);

	/* Should NEVER happen. Return bio error if it does. */
	if (unlikely(ret)) {
		pr_err("Decompression failed! err=%d, page=%u\n", ret, index);
		return ret;
	}

	return 0;
}

static int hwzram_bvec_read(struct hwzram *hwzram, struct bio_vec *bvec,
			  u32 index, int offset, struct bio *bio)
{
	int ret;
	struct page *page;
	unsigned char *user_mem, *uncmem = NULL;
	struct hwzram_meta *meta = hwzram->meta;
	page = bvec->bv_page;

	bit_spin_lock(HWZRAM_ACCESS, &meta->table[index].value);
	if (unlikely(!meta->table[index].handle) ||
			hwzram_test_flag(meta, index, HWZRAM_ZERO)) {
		bit_spin_unlock(HWZRAM_ACCESS, &meta->table[index].value);
		handle_zero_page(bvec);
		return 0;
	}
	bit_spin_unlock(HWZRAM_ACCESS, &meta->table[index].value);

	if (is_partial_io(bvec))
		/* Use  a temporary buffer to decompress the page */
		uncmem = kmalloc(PAGE_SIZE, GFP_NOIO);

	user_mem = kmap_atomic(page);
	if (!is_partial_io(bvec))
		uncmem = user_mem;

	if (!uncmem) {
		pr_info("Unable to allocate temp memory\n");
		ret = -ENOMEM;
		goto out_cleanup;
	}

	ret = hwzram_decompress_page(hwzram, uncmem, index);
	/* Should NEVER happen. Return bio error if it does. */
	if (unlikely(ret))
		goto out_cleanup;

	if (is_partial_io(bvec))
		memcpy(user_mem + bvec->bv_offset, uncmem + offset,
				bvec->bv_len);

	flush_dcache_page(page);
	ret = 0;
out_cleanup:
	kunmap_atomic(user_mem);
	if (is_partial_io(bvec))
		kfree(uncmem);
	return ret;
}

static inline void update_used_max(struct hwzram *hwzram,
					const unsigned long pages)
{
	int old_max, cur_max;

	old_max = atomic_long_read(&hwzram->stats.max_used_pages);

	do {
		cur_max = old_max;
		if (pages > cur_max)
			old_max = atomic_long_cmpxchg(
				&hwzram->stats.max_used_pages, cur_max, pages);
	} while (old_max != cur_max);
}

static int hwzram_bvec_write(struct hwzram *hwzram, struct bio_vec *bvec, u32 index,
			   int offset)
{
	int ret = 0;
	size_t clen;
	unsigned long handle;
	struct page *page;
	unsigned char *user_mem, *cmem, *src, *uncmem = NULL;
	struct hwzram_meta *meta = hwzram->meta;
	struct zcomp_strm *zstrm;
	bool locked = false;
	unsigned long alloced_pages;

	page = bvec->bv_page;
	if (is_partial_io(bvec)) {
		/*
		 * This is a partial IO. We need to read the full page
		 * before to write the changes.
		 */
		uncmem = kmalloc(PAGE_SIZE, GFP_NOIO);
		if (!uncmem) {
			ret = -ENOMEM;
			goto out;
		}
		ret = hwzram_decompress_page(hwzram, uncmem, index);
		if (ret)
			goto out;
	}

	zstrm = zcomp_strm_find(hwzram->comp);
	locked = true;
	user_mem = kmap_atomic(page);

	if (is_partial_io(bvec)) {
		memcpy(uncmem + offset, user_mem + bvec->bv_offset,
		       bvec->bv_len);
		kunmap_atomic(user_mem);
		user_mem = NULL;
	} else {
		uncmem = user_mem;
	}

	if (page_zero_filled(uncmem)) {
		if (user_mem)
			kunmap_atomic(user_mem);
		/* Free memory associated with this sector now. */
		bit_spin_lock(HWZRAM_ACCESS, &meta->table[index].value);
		hwzram_free_page(hwzram, index);
		hwzram_set_flag(meta, index, HWZRAM_ZERO);
		bit_spin_unlock(HWZRAM_ACCESS, &meta->table[index].value);

		atomic64_inc(&hwzram->stats.zero_pages);
		ret = 0;
		goto out;
	}

	ret = zcomp_compress(hwzram->comp, zstrm, uncmem, &clen);
	if (!is_partial_io(bvec)) {
		kunmap_atomic(user_mem);
		user_mem = NULL;
		uncmem = NULL;
	}

	if (unlikely(ret)) {
		pr_err("Compression failed! err=%d\n", ret);
		goto out;
	}
	src = zstrm->buffer;
	if (unlikely(clen > max_zpage_size)) {
		clen = PAGE_SIZE;
		if (is_partial_io(bvec))
			src = uncmem;
	}

	handle = zs_malloc(meta->mem_pool, clen);
	if (!handle) {
		pr_info("Error allocating memory for compressed page: %u, size=%zu\n",
			index, clen);
		ret = -ENOMEM;
		goto out;
	}

	alloced_pages = zs_get_total_pages(meta->mem_pool);
	if (hwzram->limit_pages && alloced_pages > hwzram->limit_pages) {
		zs_free(meta->mem_pool, handle);
		ret = -ENOMEM;
		goto out;
	}

	update_used_max(hwzram, alloced_pages);

	cmem = zs_map_object(meta->mem_pool, handle, ZS_MM_WO);

	if ((clen == PAGE_SIZE) && !is_partial_io(bvec)) {
		src = kmap_atomic(page);
		copy_page(cmem, src);
		kunmap_atomic(src);
	} else {
		memcpy(cmem, src, clen);
	}

	zcomp_strm_release(hwzram->comp, zstrm);
	locked = false;
	zs_unmap_object(meta->mem_pool, handle);

	/*
	 * Free memory associated with this sector
	 * before overwriting unused sectors.
	 */
	bit_spin_lock(HWZRAM_ACCESS, &meta->table[index].value);
	hwzram_free_page(hwzram, index);

	meta->table[index].handle = handle;
	hwzram_set_obj_size(meta, index, clen);
	bit_spin_unlock(HWZRAM_ACCESS, &meta->table[index].value);

	/* Update stats */
	atomic64_add(clen, &hwzram->stats.compr_data_size);
	atomic64_inc(&hwzram->stats.pages_stored);
out:
	if (locked)
		zcomp_strm_release(hwzram->comp, zstrm);
	if (is_partial_io(bvec))
		kfree(uncmem);
	return ret;
}

static int hwzram_bvec_rw(struct hwzram *hwzram, struct bio_vec *bvec, u32 index,
			int offset, struct bio *bio)
{
	int ret;
	int rw = bio_data_dir(bio);

	if (rw == READ) {
		atomic64_inc(&hwzram->stats.num_reads);
		ret = hwzram_bvec_read(hwzram, bvec, index, offset, bio);
	} else {
		atomic64_inc(&hwzram->stats.num_writes);
		ret = hwzram_bvec_write(hwzram, bvec, index, offset);
	}

	if (unlikely(ret)) {
		if (rw == READ)
			atomic64_inc(&hwzram->stats.failed_reads);
		else
			atomic64_inc(&hwzram->stats.failed_writes);
	}

	return ret;
}

/*
 * hwzram_bio_discard - handler on discard request
 * @index: physical block index in PAGE_SIZE units
 * @offset: byte offset within physical block
 */
static void hwzram_bio_discard(struct hwzram *hwzram, u32 index,
			     int offset, struct bio *bio)
{
	size_t n = bio->bi_iter.bi_size;
	struct hwzram_meta *meta = hwzram->meta;

	/*
	 * hwzram manages data in physical block size units. Because logical block
	 * size isn't identical with physical block size on some arch, we
	 * could get a discard request pointing to a specific offset within a
	 * certain physical block.  Although we can handle this request by
	 * reading that physiclal block and decompressing and partially zeroing
	 * and re-compressing and then re-storing it, this isn't reasonable
	 * because our intent with a discard request is to save memory.  So
	 * skipping this logical block is appropriate here.
	 */
	if (offset) {
		if (n <= (PAGE_SIZE - offset))
			return;

		n -= (PAGE_SIZE - offset);
		index++;
	}

	while (n >= PAGE_SIZE) {
		bit_spin_lock(HWZRAM_ACCESS, &meta->table[index].value);
		hwzram_free_page(hwzram, index);
		bit_spin_unlock(HWZRAM_ACCESS, &meta->table[index].value);
		atomic64_inc(&hwzram->stats.notify_free);
		index++;
		n -= PAGE_SIZE;
	}
}

static void hwzram_reset_device(struct hwzram *hwzram, bool reset_capacity)
{
	size_t index;
	struct hwzram_meta *meta;

	down_write(&hwzram->init_lock);

	hwzram->limit_pages = 0;

	if (!init_done(hwzram)) {
		up_write(&hwzram->init_lock);
		return;
	}

	meta = hwzram->meta;
	/* Free all pages that are still in this hwzram device */
	for (index = 0; index < hwzram->disksize >> PAGE_SHIFT; index++) {
		unsigned long handle = meta->table[index].handle;
		if (!handle)
			continue;

		zs_free(meta->mem_pool, handle);
	}

	zcomp_destroy(hwzram->comp);
	hwzram->max_comp_streams = 1;

	hwzram_meta_free(hwzram->meta);
	hwzram->meta = NULL;
	/* Reset stats */
	memset(&hwzram->stats, 0, sizeof(hwzram->stats));

	hwzram->disksize = 0;
	if (reset_capacity)
		set_capacity(hwzram->disk, 0);

	up_write(&hwzram->init_lock);

	/*
	 * Revalidate disk out of the init_lock to avoid lockdep splat.
	 * It's okay because disk's capacity is protected by init_lock
	 * so that revalidate_disk always sees up-to-date capacity.
	 */
	if (reset_capacity)
		revalidate_disk(hwzram->disk);
}

static ssize_t disksize_store(struct device *dev,
		struct device_attribute *attr, const char *buf, size_t len)
{
	u64 disksize;
	struct zcomp *comp;
	struct hwzram_meta *meta;
	struct hwzram *hwzram = dev_to_hwzram(dev);
	int err;

	disksize = memparse(buf, NULL);
	if (!disksize)
		return -EINVAL;

	disksize = PAGE_ALIGN(disksize);
	meta = hwzram_meta_alloc(disksize);
	if (!meta)
		return -ENOMEM;

	comp = zcomp_create(hwzram->compressor, hwzram->max_comp_streams);
	if (IS_ERR(comp)) {
		pr_info("Cannot initialise %s compressing backend\n",
				hwzram->compressor);
		err = PTR_ERR(comp);
		goto out_free_meta;
	}

	down_write(&hwzram->init_lock);
	if (init_done(hwzram)) {
		pr_info("Cannot change disksize for initialized device\n");
		err = -EBUSY;
		goto out_destroy_comp;
	}

	hwzram->meta = meta;
	hwzram->comp = comp;
	hwzram->disksize = disksize;
	set_capacity(hwzram->disk, hwzram->disksize >> SECTOR_SHIFT);
	up_write(&hwzram->init_lock);

	/*
	 * Revalidate disk out of the init_lock to avoid lockdep splat.
	 * It's okay because disk's capacity is protected by init_lock
	 * so that revalidate_disk always sees up-to-date capacity.
	 */
	revalidate_disk(hwzram->disk);

	return len;

out_destroy_comp:
	up_write(&hwzram->init_lock);
	zcomp_destroy(comp);
out_free_meta:
	hwzram_meta_free(meta);
	return err;
}

static ssize_t reset_store(struct device *dev,
		struct device_attribute *attr, const char *buf, size_t len)
{
	int ret;
	unsigned short do_reset;
	struct hwzram *hwzram;
	struct block_device *bdev;

	hwzram = dev_to_hwzram(dev);
	bdev = bdget_disk(hwzram->disk, 0);

	if (!bdev)
		return -ENOMEM;

	/* Do not reset an active device! */
	if (bdev->bd_holders) {
		ret = -EBUSY;
		goto out;
	}

	ret = kstrtou16(buf, 10, &do_reset);
	if (ret)
		goto out;

	if (!do_reset) {
		ret = -EINVAL;
		goto out;
	}

	/* Make sure all pending I/O is finished */
	fsync_bdev(bdev);
	bdput(bdev);

	hwzram_reset_device(hwzram, true);
	return len;

out:
	bdput(bdev);
	return ret;
}

static void __hwzram_make_request(struct hwzram *hwzram, struct bio *bio)
{
	int offset;
	u32 index;
	struct bio_vec bvec;
	struct bvec_iter iter;

	index = bio->bi_iter.bi_sector >> SECTORS_PER_PAGE_SHIFT;
	offset = (bio->bi_iter.bi_sector &
		  (SECTORS_PER_PAGE - 1)) << SECTOR_SHIFT;

	if (unlikely(bio->bi_rw & REQ_DISCARD)) {
		hwzram_bio_discard(hwzram, index, offset, bio);
		bio_endio(bio, 0);
		return;
	}

	bio_for_each_segment(bvec, bio, iter) {
		int max_transfer_size = PAGE_SIZE - offset;

		if (bvec.bv_len > max_transfer_size) {
			/*
			 * hwzram_bvec_rw() can only make operation on a single
			 * hwzram page. Split the bio vector.
			 */
			struct bio_vec bv;

			bv.bv_page = bvec.bv_page;
			bv.bv_len = max_transfer_size;
			bv.bv_offset = bvec.bv_offset;

			if (hwzram_bvec_rw(hwzram, &bv, index, offset, bio) < 0)
				goto out;

			bv.bv_len = bvec.bv_len - max_transfer_size;
			bv.bv_offset += max_transfer_size;
			if (hwzram_bvec_rw(hwzram, &bv, index + 1, 0, bio) < 0)
				goto out;
		} else
			if (hwzram_bvec_rw(hwzram, &bvec, index, offset, bio) < 0)
				goto out;

		update_position(&index, &offset, &bvec);
	}

	set_bit(BIO_UPTODATE, &bio->bi_flags);
	bio_endio(bio, 0);
	return;

out:
	bio_io_error(bio);
}

/*
 * Handler function for all hwzram I/O requests.
 */
static void hwzram_make_request(struct request_queue *queue, struct bio *bio)
{
	struct hwzram *hwzram = queue->queuedata;

	down_read(&hwzram->init_lock);
	if (unlikely(!init_done(hwzram)))
		goto error;

	if (!valid_io_request(hwzram, bio)) {
		atomic64_inc(&hwzram->stats.invalid_io);
		goto error;
	}

	__hwzram_make_request(hwzram, bio);
	up_read(&hwzram->init_lock);

	return;

error:
	up_read(&hwzram->init_lock);
	bio_io_error(bio);
}

static void hwzram_slot_free_notify(struct block_device *bdev,
				unsigned long index)
{
	struct hwzram *hwzram;
	struct hwzram_meta *meta;

	hwzram = bdev->bd_disk->private_data;
	meta = hwzram->meta;

	bit_spin_lock(HWZRAM_ACCESS, &meta->table[index].value);
	hwzram_free_page(hwzram, index);
	bit_spin_unlock(HWZRAM_ACCESS, &meta->table[index].value);
	atomic64_inc(&hwzram->stats.notify_free);
}

static void hwzram_release(struct gendisk *disk, fmode_t mode)
{
	struct hwzram *hwzram = disk->private_data;
	atomic_dec(&hwzram->nr_opens);
}

static int hwzram_open(struct block_device *bdev, fmode_t mode)
{
	struct hwzram *hwzram = bdev->bd_disk->private_data;
	/*
	 * Chromium OS specific behavior:
	 * sys_swapon opens the device once to populate its swapinfo->swap_file
	 * and once when it claims the block device (blkdev_get).  By limiting
	 * the maximum number of opens to 2, we ensure there are no prior open
	 * references before swap is enabled.
	 * (Note, kzalloc ensures nr_opens starts at 0.)
	 */
	int open_count = atomic_inc_return(&hwzram->nr_opens);
	if (open_count > 2)
		goto busy;
	/*
	 * swapon(2) claims the block device after setup.  If a hwzram is claimed
	 * then open attempts are rejected. This is belt-and-suspenders as the
	 * the block device and swap_file will both hold open nr_opens until
	 * swapoff(2) is called.
	 */
	if (bdev->bd_holder != NULL)
		goto busy;
	return 0;
busy:
	pr_warning("open attempted while hwzram%d claimed (count: %d)\n",
			hwzram->disk->first_minor, open_count);
	atomic_dec(&hwzram->nr_opens);
	return -EBUSY;
}

static const struct block_device_operations hwzram_devops = {
	.open = hwzram_open,
	.release = hwzram_release,
	.swap_slot_free_notify = hwzram_slot_free_notify,
	.owner = THIS_MODULE
};

static DEVICE_ATTR(disksize, S_IRUGO | S_IWUSR,
		disksize_show, disksize_store);
static DEVICE_ATTR(initstate, S_IRUGO, initstate_show, NULL);
static DEVICE_ATTR(reset, S_IWUSR, NULL, reset_store);
static DEVICE_ATTR(orig_data_size, S_IRUGO, orig_data_size_show, NULL);
static DEVICE_ATTR(mem_used_total, S_IRUGO, mem_used_total_show, NULL);
static DEVICE_ATTR(mem_limit, S_IRUGO | S_IWUSR, mem_limit_show,
		mem_limit_store);
static DEVICE_ATTR(mem_used_max, S_IRUGO | S_IWUSR, mem_used_max_show,
		mem_used_max_store);
static DEVICE_ATTR(max_comp_streams, S_IRUGO | S_IWUSR,
		max_comp_streams_show, max_comp_streams_store);
static DEVICE_ATTR(comp_algorithm, S_IRUGO | S_IWUSR,
		comp_algorithm_show, comp_algorithm_store);

HWZRAM_ATTR_RO(num_reads);
HWZRAM_ATTR_RO(num_writes);
HWZRAM_ATTR_RO(failed_reads);
HWZRAM_ATTR_RO(failed_writes);
HWZRAM_ATTR_RO(invalid_io);
HWZRAM_ATTR_RO(notify_free);
HWZRAM_ATTR_RO(zero_pages);
HWZRAM_ATTR_RO(compr_data_size);

static struct attribute *hwzram_disk_attrs[] = {
	&dev_attr_disksize.attr,
	&dev_attr_initstate.attr,
	&dev_attr_reset.attr,
	&dev_attr_num_reads.attr,
	&dev_attr_num_writes.attr,
	&dev_attr_failed_reads.attr,
	&dev_attr_failed_writes.attr,
	&dev_attr_invalid_io.attr,
	&dev_attr_notify_free.attr,
	&dev_attr_zero_pages.attr,
	&dev_attr_orig_data_size.attr,
	&dev_attr_compr_data_size.attr,
	&dev_attr_mem_used_total.attr,
	&dev_attr_mem_limit.attr,
	&dev_attr_mem_used_max.attr,
	&dev_attr_max_comp_streams.attr,
	&dev_attr_comp_algorithm.attr,
	NULL,
};

static struct attribute_group hwzram_disk_attr_group = {
	.attrs = hwzram_disk_attrs,
};

static int create_device(struct hwzram *hwzram, int device_id)
{
	int ret = -ENOMEM;

	init_rwsem(&hwzram->init_lock);

	hwzram->queue = blk_alloc_queue(GFP_KERNEL);
	if (!hwzram->queue) {
		pr_err("Error allocating disk queue for device %d\n",
			device_id);
		goto out;
	}

	blk_queue_make_request(hwzram->queue, hwzram_make_request);
	hwzram->queue->queuedata = hwzram;

	 /* gendisk structure */
	hwzram->disk = alloc_disk(1);
	if (!hwzram->disk) {
		pr_warn("Error allocating disk structure for device %d\n",
			device_id);
		goto out_free_queue;
	}

	hwzram->disk->major = hwzram_major;
	hwzram->disk->first_minor = device_id;
	hwzram->disk->fops = &hwzram_devops;
	hwzram->disk->queue = hwzram->queue;
	hwzram->disk->private_data = hwzram;
	snprintf(hwzram->disk->disk_name, 16, "hwzram%d", device_id);

	/* Actual capacity set using syfs (/sys/block/hwzram<id>/disksize */
	set_capacity(hwzram->disk, 0);
	/* hwzram devices sort of resembles non-rotational disks */
	queue_flag_set_unlocked(QUEUE_FLAG_NONROT, hwzram->disk->queue);
	queue_flag_clear_unlocked(QUEUE_FLAG_ADD_RANDOM, hwzram->disk->queue);
	/*
	 * To ensure that we always get PAGE_SIZE aligned
	 * and n*PAGE_SIZED sized I/O requests.
	 */
	blk_queue_physical_block_size(hwzram->disk->queue, PAGE_SIZE);
	blk_queue_logical_block_size(hwzram->disk->queue,
					HWZRAM_LOGICAL_BLOCK_SIZE);
	blk_queue_io_min(hwzram->disk->queue, PAGE_SIZE);
	blk_queue_io_opt(hwzram->disk->queue, PAGE_SIZE);
	hwzram->disk->queue->limits.discard_granularity = PAGE_SIZE;
	hwzram->disk->queue->limits.max_discard_sectors = UINT_MAX;
	/*
	 * hwzram_bio_discard() will clear all logical blocks if logical block
	 * size is identical with physical block size(PAGE_SIZE). But if it is
	 * different, we will skip discarding some parts of logical blocks in
	 * the part of the request range which isn't aligned to physical block
	 * size.  So we can't ensure that all discarded logical blocks are
	 * zeroed.
	 */
	if (HWZRAM_LOGICAL_BLOCK_SIZE == PAGE_SIZE)
		hwzram->disk->queue->limits.discard_zeroes_data = 1;
	else
		hwzram->disk->queue->limits.discard_zeroes_data = 0;
	queue_flag_set_unlocked(QUEUE_FLAG_DISCARD, hwzram->disk->queue);

	add_disk(hwzram->disk);

	ret = sysfs_create_group(&disk_to_dev(hwzram->disk)->kobj,
				&hwzram_disk_attr_group);
	if (ret < 0) {
		pr_warn("Error creating sysfs group");
		goto out_free_disk;
	}
	strlcpy(hwzram->compressor, default_compressor, sizeof(hwzram->compressor));
	hwzram->meta = NULL;
	hwzram->max_comp_streams = 1;
	return 0;

out_free_disk:
	del_gendisk(hwzram->disk);
	put_disk(hwzram->disk);
out_free_queue:
	blk_cleanup_queue(hwzram->queue);
out:
	return ret;
}

static void destroy_device(struct hwzram *hwzram)
{
	sysfs_remove_group(&disk_to_dev(hwzram->disk)->kobj,
			&hwzram_disk_attr_group);

	del_gendisk(hwzram->disk);
	put_disk(hwzram->disk);

	blk_cleanup_queue(hwzram->queue);
}

static int __init hwzram_init(void)
{
	int ret, dev_id;

	if (num_devices > max_num_devices) {
		pr_warn("Invalid value for num_devices: %u\n",
				num_devices);
		ret = -EINVAL;
		goto out;
	}

	hwzram_major = register_blkdev(0, "hwzram");
	if (hwzram_major <= 0) {
		pr_warn("Unable to get major number\n");
		ret = -EBUSY;
		goto out;
	}

	/* Allocate the device array and initialize each one */
	hwzram_devices = kzalloc(num_devices * sizeof(struct hwzram), GFP_KERNEL);
	if (!hwzram_devices) {
		ret = -ENOMEM;
		goto unregister;
	}

	for (dev_id = 0; dev_id < num_devices; dev_id++) {
		ret = create_device(&hwzram_devices[dev_id], dev_id);
		if (ret)
			goto free_devices;
	}

	pr_info("Created %u device(s) ...\n", num_devices);

	return 0;

free_devices:
	while (dev_id)
		destroy_device(&hwzram_devices[--dev_id]);
	kfree(hwzram_devices);
unregister:
	unregister_blkdev(hwzram_major, "hwzram");
out:
	return ret;
}

static void __exit hwzram_exit(void)
{
	int i;
	struct hwzram *hwzram;

	for (i = 0; i < num_devices; i++) {
		hwzram = &hwzram_devices[i];

		destroy_device(hwzram);
		/*
		 * Shouldn't access hwzram->disk after destroy_device
		 * because destroy_device already released hwzram->disk.
		 */
		hwzram_reset_device(hwzram, false);
	}

	unregister_blkdev(hwzram_major, "hwzram");

	kfree(hwzram_devices);
	pr_debug("Cleanup done!\n");
}

module_init(hwzram_init);
module_exit(hwzram_exit);

module_param(num_devices, uint, 0);
MODULE_PARM_DESC(num_devices, "Number of hwzram devices");

MODULE_LICENSE("Dual BSD/GPL");
MODULE_AUTHOR("Nitin Gupta <ngupta@vflare.org>");
MODULE_DESCRIPTION("Compressed RAM Block Device");
