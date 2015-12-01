/*
 * Hardware Compressed RAM block device
 * GOOGLE INC CONFIDENTIAL PROPRIETARY
 * Copyright 2015 Google Inc. All Rights Reserved.
 *
 * This file contains information which is the proprietary property
 * of Google Inc.  This file is confidential and its contents may not
 * be disclosed without the expressed written consent of Google Inc.
 *
 * This file contains the tests
 *
 * Sonny Rao <sonnyrao@chromium.org>
 *
 */

#define DEBUG

#include <linux/completion.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/highmem.h>
#include <linux/kernel.h>
#include <linux/mm.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/sched.h>
#include <linux/spinlock.h>
#include <linux/timer.h>
#include <asm/atomic.h>
#include <asm/cacheflush.h>
#include <asm/irqflags.h>
#include <asm/page.h>
#include "hwzram_impl.h"
#include "zram_test_api.h"
#include "zram_test_kernel_api.h"

static unsigned int zram_test_iter = 1024;

static int zram_long_test(struct hwzram *hwz, unsigned int iterations)
{
	int ret;
	pr_devel("%s: running\n", __func__);
	hwzram_impl_raw_test_prepare(hwz);
	ret = zram_test_api_init(hwz, hwz);
	if (ret) {
		pr_devel("%s: zram_test_api_init() returned %d\n", __func__,
			 ret);
		return ret;
	}
	num_pages = iterations;
	ret = zram_test();
	zram_test_api_destroy();
	hwzram_impl_raw_test_reinit(hwz);
	return ret;
}

static void single_compress_test_cb(struct hwzram_impl_completion *cmpl)
{
	complete_all(cmpl->data);
}


static int __single_compress_test(struct hwzram_impl *hwz,
				  struct page *src_page,
				  struct hwzram_impl_completion *cmpl)
{
	int ret;
	long remaining;
	DECLARE_COMPLETION_ONSTACK(compress_completion);

	memset(cmpl, 0, sizeof(*cmpl));
	cmpl->data = &compress_completion;
	cmpl->callback = &single_compress_test_cb;

	ret = hwzram_impl_compress_page(hwz, src_page, cmpl);
	if (ret)
		goto out;

	remaining = wait_for_completion_killable_timeout(&compress_completion,
							 100 * HZ);

	if (!remaining)
		ret = -ETIMEDOUT;

	pr_devel("%s: remaining %ld got status %u compressed size 0x%x\n",
		 __func__, remaining, cmpl->compr_status, cmpl->compr_size);
out:
	return ret;
}

static int single_compress_test(struct hwzram_impl *hwz)
{
	struct hwzram_impl_completion cmpl;
	int ret;
	void *page_addr;
	struct page *page = alloc_page(GFP_KERNEL);

	pr_devel("%s: running\n", __func__);

	if (!page)
		return -ENOMEM;

	page_addr = phys_to_virt(page_to_phys(page));
	ret = __single_compress_test(hwz, page, &cmpl);
	if (ret)
		goto out;

	hwzram_impl_free_buffers(hwz, cmpl.buffers);
out:
	free_page((unsigned long)page_addr);

	return ret;
}

static int combined_decompress_atomic_test(struct hwzram_impl *hwz)
{
	struct hwzram_impl_completion cmpl;
	int ret;
	struct page *dest_page;
	void *dest_map;
	void *src_map;
	struct page *src_page;


	pr_devel("%s: running\n", __func__);

	dest_page = alloc_page(GFP_KERNEL);
	if (!dest_page)
		return -ENOMEM;

	dest_map = phys_to_virt(page_to_phys(dest_page));

	src_page = alloc_page(GFP_KERNEL);
	if (!src_page)
		goto free_dest;

	src_map = phys_to_virt(page_to_phys(src_page));

	ret = __single_compress_test(hwz, src_page, &cmpl);
	if (ret)
		goto free_src;

	switch(cmpl.compr_status) {
	case HWZRAM_IDLE:
	case HWZRAM_ERROR_CONTINUE:
	case HWZRAM_ERROR_HALTED:
	case HWZRAM_PEND:
	/* will have to adjust this when buffer sizes are a parameter*/
	case HWZRAM_ABORT:
		pr_err("%s: unexpected status %d\n",
		       __func__, cmpl.compr_status);
		ret = -1;
		break;
	case HWZRAM_COMPRESSED:
		ret = hwzram_impl_decompress_page_atomic(hwz, dest_page,
							 &cmpl);
		/* TODO(sonnyrao) !!! do something with the result */
		break;

	case HWZRAM_COPIED:
		ret = hwzram_impl_copy_buf(hwz, dest_page, cmpl.buffers);
		break;

	case HWZRAM_ZERO:
		memset(dest_map, 0, PAGE_SIZE);
		break;
	}

	if (ret)
		goto free_buffers;

	if (memcmp(dest_map, src_map, PAGE_SIZE)) {
		pr_err("%s: miscompare detected\n",
		       __func__);
		ret = -1;
	}

free_buffers:
	hwzram_impl_free_buffers(hwz, cmpl.buffers);

free_src:
	free_page((unsigned long)src_map);

free_dest:
	free_page((unsigned long)dest_map);

	return ret;
}

static int __init hwzram_impl_test_init(void)
{
	int ret = 0;
	struct hwzram_impl *hwz = hwzram_get_impl();

	if (!hwz) {
		pr_info("no zram implementations found\n");
		ret = -ENODEV;
		goto out;
	}

	if ((ret = zram_long_test(hwz, zram_test_iter)))
		goto out;

	if ((ret = single_compress_test(hwz)))
		goto out;

	if ((ret = combined_decompress_atomic_test(hwz)))
		goto out;

	pr_info("all tests completed\n");
out:
	if (hwz)
		hwzram_return_impl(hwz);

	if (ret) {
		pr_info("test failed with %d\n", ret);
		ret = -EIO;
	}

	return ret;
}

static void __exit hwzram_impl_test_exit(void)
{
}

module_param(zram_test_iter, uint, 0644);
module_init(hwzram_impl_test_init);
module_exit(hwzram_impl_test_exit);

MODULE_AUTHOR("Sonny Rao");
MODULE_DESCRIPTION("Google Hardware Memory compression accelerator test");
