#ifndef _LINUX_LOW_MEM_NOTIFY_H
#define _LINUX_LOW_MEM_NOTIFY_H

#include <linux/mm.h>
#include <linux/stddef.h>
#include <linux/swap.h>

extern unsigned low_mem_margin_percent;
extern unsigned long low_mem_minfree;
void low_mem_notify(void);
extern const struct file_operations low_mem_notify_fops;
extern bool low_mem_margin_enabled;
extern unsigned long low_mem_lowest_seen_anon_mem;
extern const unsigned long low_mem_anon_mem_delta;

/*
 * Compute "available" memory, that is either free memory or memory that can be
 * reclaimed quickly.
 */
static inline unsigned long get_available_mem(int lru_base)
{
	/* min_free_kbytes is reserved for emergency allocation like when
	 * PF_MEMALLOC is set. In general it's not usable in normal page
	 * allocation process.
	 */
	unsigned long min_free_pages = min_free_kbytes >> (PAGE_SHIFT - 10);
	/* free_mem is completely unallocated memory, minus min_free_pages that
	 * are reserved by the kernel for emergency use.
	 */
	unsigned long free_mem =
			global_page_state(NR_FREE_PAGES) - min_free_pages;
	return free_mem;
}

/*
 * Return TRUE if we are in a low memory state.
 */
static inline bool _is_low_mem_situation(void)
{
	const int lru_base = NR_LRU_BASE - LRU_BASE;
	static bool was_low_mem;	/* = false, as per style guide */
	/* We declare a low-memory condition when unused RAM is low. */
	long _nr_swap_pages = get_nr_swap_pages();
	unsigned long available_mem = get_available_mem(lru_base);
	bool is_low_mem = available_mem < low_mem_minfree;

	if (unlikely(is_low_mem && !was_low_mem)) {
		unsigned long anon_mem =
			global_page_state(lru_base + LRU_ACTIVE_ANON) +
			global_page_state(lru_base + LRU_INACTIVE_ANON);
		if (anon_mem < low_mem_lowest_seen_anon_mem) {
			low_mem_lowest_seen_anon_mem = anon_mem -
				low_mem_anon_mem_delta;
		}
		printk(KERN_INFO "entering low_mem "
		       "(avail RAM = %lu kB, avail swap %lu kB) "
		       "with lowest seen anon mem: %lu kB\n",
		       available_mem * PAGE_SIZE / 1024,
		       _nr_swap_pages * PAGE_SIZE / 1024,
		       anon_mem * PAGE_SIZE / 1024);
	}
	else if (unlikely(!is_low_mem && was_low_mem)) {
		printk(KERN_INFO "leaving low_mem "
		       "(avail RAM = %lu kB, avail swap %lu kB)\n",
		       available_mem * PAGE_SIZE / 1024,
		       _nr_swap_pages * PAGE_SIZE / 1024);
	}
	was_low_mem = is_low_mem;

	return is_low_mem;
}

static inline bool is_low_mem_situation(void)
{
	return low_mem_margin_enabled ? _is_low_mem_situation() : false;
}

#endif
