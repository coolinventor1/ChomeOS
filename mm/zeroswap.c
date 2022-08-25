// SPDX-License-Identifier: GPL-2.0-or-later

#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

#include <linux/module.h>
#include <linux/types.h>
#include <linux/frontswap.h>
#include <linux/swap.h>
#include <linux/mm_types.h>
#include <linux/page-flags.h>
#include <linux/swapops.h>
#include <linux/writeback.h>
#include <linux/pagemap.h>

/*
 * Returns the number of comparisons required to determine if a page
 * was NOT zero filled. If the page is composed entirely of zeros
 * this function will return -1.
 */
static int page_zero_filled(void *ptr)
{
	unsigned int pos;
	unsigned long *page;

	page = (unsigned long *)ptr;
	for (pos = 0; pos < PAGE_SIZE / sizeof(*page); pos++) {
		if (page[pos] != 0)
			return pos;
	}
	return -1;
}

static int zeroswap_frontswap_store(unsigned type, pgoff_t offset,
				struct page *page)
{
	void *src;
	int comps;

	src = kmap_atomic(page);
	comps = page_zero_filled(src);
	kunmap_atomic(src);
	return comps == -1 ? AOP_WRITEPAGE_CLEAN : -1;
}

static int zeroswap_frontswap_load(unsigned type, pgoff_t offset,
				struct page *page)
{
	/* we never actually store anything */
	return -1;
}

static void zeroswap_frontswap_init(unsigned type)
{
}

static void zeroswap_frontswap_invalidate_page(unsigned type, pgoff_t offset)
{
}

static void zeroswap_frontswap_invalidate_area(unsigned type)
{
}

static struct frontswap_ops zeroswap_frontswap_ops = {
	.store = zeroswap_frontswap_store,
	.load = zeroswap_frontswap_load,
	.init = zeroswap_frontswap_init,
	.invalidate_page = zeroswap_frontswap_invalidate_page,
	.invalidate_area = zeroswap_frontswap_invalidate_area,
};

static int __init init_zeroswap(void)
{
	frontswap_register_ops(&zeroswap_frontswap_ops);
	return 0;
}
late_initcall(init_zeroswap);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Brian Geffon <bgeffon@google.com>");
MODULE_DESCRIPTION("Support for dropping zero pages ahead of swap");
