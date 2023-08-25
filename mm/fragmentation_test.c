// SPDX-License-Identifier: GPL-2.0
/*
* This fragments memory to defeat compaction and high order allocations.
*/
#include <linux/gfp.h>
#include <linux/kernel.h>
#include <linux/mm.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/sched.h>

#include <kunit/test.h>

static LIST_HEAD(pages);

#define DEFAULT_PAGE_ORDER 4U
static uint order = DEFAULT_PAGE_ORDER;

static int frag_set_order(const char *val, const struct kernel_param *kp)
{
	int ret;
	uint ord;

	ret = kstrtouint(val, 0, &ord);
	if (ret)
		return ret;

	/* don't attack order:1 - fork needs it */
	if (ord < 2)
		return -EINVAL;

	*((uint *)kp->arg) = ord;

	return 0;
}

static const struct kernel_param_ops frag_order_ops = {
	.set = frag_set_order,
	.get = param_get_uint,
};
module_param_cb(order, &frag_order_ops, &order, S_IRUGO);
MODULE_PARM_DESC(order, "Order of pages to fragment");

static int fragmentation_test_suite_init(struct kunit_suite *suite)
{
	int n;

	for (n = 0;; ++n) {
		int i;
		struct page *page;

		page = alloc_pages(GFP_KERNEL|__GFP_NORETRY|__GFP_NOWARN|
				   __GFP_HIGHMEM|__GFP_MOVABLE, order);
		if (!page)
			break;

		split_page(page, order);
		for (i = 1; i < (1 << order); ++i)
			__free_page(page+i);
		list_add(&page->lru, &pages);
		cond_resched();
	}

	pr_info("fragmentation: fragmented %ld MiB with order=%u\n",
		((unsigned long)n << (PAGE_SHIFT + order)) >> 20, order);
	return 0;
}

static void fragmentation_test_suite_exit(struct kunit_suite *suite)
{
	struct list_head *i, *n;
	struct page *page;

	list_for_each_safe(i, n, &pages) {
		page = container_of(i, struct page, lru);

		__free_page(page);
		cond_resched();
	}
	INIT_LIST_HEAD(&pages);

	pr_info("fragmentation: done freeing pages\n");
}

static void fragmentation_test_basic(struct kunit *test)
{
	KUNIT_EXPECT_TRUE(test, !list_empty(&pages));
}

static struct kunit_case fragmentation_test_cases[] = {
	KUNIT_CASE(fragmentation_test_basic),
	{}
};

static struct kunit_suite fragmentation_test_suite = {
	.name = "mm fragmentation",
	.suite_init = fragmentation_test_suite_init,
	.suite_exit = fragmentation_test_suite_exit,
	.test_cases = fragmentation_test_cases,
};
kunit_test_suite(fragmentation_test_suite);

MODULE_LICENSE("GPL");
