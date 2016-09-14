/*
 *  Hardware Compressed RAM offload driver test module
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
	hwzram_raw_test_prepare(hwz);
	ret = zram_test_api_init(hwz->c_hwz, hwz->d_hwz);
	if (ret) {
		pr_devel("%s: zram_test_api_init() returned %d\n", __func__,
			 ret);
		return ret;
	}
	num_pages = iterations;
	ret = zram_test();
	zram_test_api_destroy();
	hwzram_raw_test_reinit(hwz);
	return ret;
}


struct compr_test_completion {
	struct hwzram_impl_completion hwz_cmpl;
	struct completion linux_cmpl;
};

static void single_compress_test_cb(struct hwzram_impl_completion *cmpl)
{
	struct compr_test_completion *ctc = container_of(cmpl,
							 struct compr_test_completion, hwz_cmpl);
	complete_all(&ctc->linux_cmpl);
}

static int __single_compress_test(struct hwzram *hwz,
				  struct page *src_page,
				  struct compr_test_completion *cmpl)
{
	int ret;
	long remaining;
	struct hwzram_impl_completion *hwz_cmpl = &cmpl->hwz_cmpl;

	init_completion(&cmpl->linux_cmpl);
	hwz_cmpl->callback = &single_compress_test_cb;

	ret = hwzram_compress_page(hwz, src_page, hwz_cmpl);
	if (ret)
		goto out;

	remaining = wait_for_completion_killable_timeout(&cmpl->linux_cmpl,
							 100 * HZ);

	if (!remaining)
		ret = -ETIMEDOUT;

	pr_devel("%s: remaining %ld got status %u compressed size 0x%x\n",
		 __func__, remaining, hwz_cmpl->compr_status, hwz_cmpl->compr_size);
out:
	return ret;
}

static int single_compress_test(struct hwzram *hwz)
{
	int ret;
	void *page_addr;
	struct compr_test_completion cmpl;
	struct page *page = alloc_page(GFP_KERNEL);

	pr_devel("%s: running\n", __func__);

	if (!page)
		return -ENOMEM;

	memset(&cmpl, 0, sizeof(cmpl));
	page_addr = phys_to_virt(page_to_phys(page));
	if (page_addr)
		memset(page_addr, 0xff, PAGE_SIZE/4);
	ret = __single_compress_test(hwz, page, &cmpl);
	if (ret)
		goto out;

	if (cmpl.hwz_cmpl.compr_status == HWZRAM_COMPRESSED) {
		hwzram_free_buffers(hwz, cmpl.hwz_cmpl.buffers);
	} else {
		pr_err("%s: got unexpected status %d\n", __func__,
		       cmpl.hwz_cmpl.compr_status);

		ret = -EINVAL;
	}
out:
	free_page((unsigned long)page_addr);

	return ret;
}

static int combined_decompress_atomic_test(struct hwzram *hwz)
{
	struct compr_test_completion test_cmpl;
	struct hwzram_impl_completion *cmpl = &test_cmpl.hwz_cmpl;
	int ret;
	struct page *dest_page;
	void *dest_map;
	void *src_map;
	struct page *src_page;


	pr_devel("%s: running\n", __func__);

	memset(&test_cmpl, 0, sizeof(test_cmpl));

	dest_page = alloc_page(GFP_KERNEL);
	if (!dest_page)
		return -ENOMEM;

	dest_map = phys_to_virt(page_to_phys(dest_page));

	src_page = alloc_page(GFP_KERNEL);
	if (!src_page)
		goto free_dest;

	src_map = phys_to_virt(page_to_phys(src_page));
	if (src_map)
		memset(src_map, 0xff, PAGE_SIZE/4);
	ret = __single_compress_test(hwz, src_page, &test_cmpl);
	if (ret)
		goto free_src;

	switch(cmpl->compr_status) {
	case HWZRAM_IDLE:
	case HWZRAM_ERROR_CONTINUE:
	case HWZRAM_ERROR_HALTED:
	case HWZRAM_PEND:
	/* will have to adjust this when buffer sizes are a parameter*/
	case HWZRAM_ABORT:
		pr_err("%s: unexpected status %d\n",
		       __func__, cmpl->compr_status);
		ret = -1;
		break;
	case HWZRAM_COMPRESSED:
		ret = hwzram_decompress_page_atomic(hwz, dest_page,
							 cmpl);
		if (!ret) {
			pr_err("%s: hwzram_decompress_page_atomic() bad status %d\n",
			       __func__, ret);
		}
		break;

	case HWZRAM_COPIED:
		ret = hwzram_copy_buf(hwz, dest_page, cmpl->buffers);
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
	if (cmpl->compr_status == HWZRAM_COMPRESSED ||
	    cmpl->compr_status == HWZRAM_COPIED)
		hwzram_free_buffers(hwz, cmpl->buffers);

free_src:
	free_page((unsigned long)src_map);

free_dest:
	free_page((unsigned long)dest_map);

	return ret;
}

static int __init hwzram_impl_test_init(void)
{
	int ret = 0;
	struct hwzram *hwz = hwzram_get();

	if (IS_ERR(hwz)) {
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
	if (!IS_ERR(hwz))
		hwzram_return(hwz);

	if (ret) {
		pr_info("test failed with %d\n", ret);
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
