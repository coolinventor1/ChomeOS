/*
 * GOOGLE INC CONFIDENTIAL PROPRIETARY
 * Copyright 2015 Google Inc. All Rights Reserved.
 *
 * This file contains information which is the proprietary property
 * of Google Inc.  This file is confidential and its contents may not
 * be disclosed without the expressed written consent of Google Inc.
 */

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/random.h>
#include <linux/dma-mapping.h>
#include "hwzram_impl.h"
#include "zram_test_api.h"

/*
 * these functions must be run sequentially, and don't generally follow kernel
 * conventions about re-entrancy -- we don't lock access to these globals
 */

static struct hwzram_impl *c_hwz;
static struct hwzram_impl *d_hwz;
static struct rnd_state rnd_state;

#define ZRAM_DMA_MEM_SIZE 0x400000

static uint8_t *dma_mem_ptr;
static uintptr_t dma_mem_pos;
static dma_addr_t dma_handle;
static struct dma_attrs dattrs;


// Print a message to log file
int zram_printf(const char *format, ...)
{
	int ret;
	va_list ap;
	va_start(ap, format);
	ret = vprintk(format, ap);
	va_end(ap);
	return ret;
}
EXPORT_SYMBOL(zram_printf);

// set random seed
void zram_srand(int seed)
{
	prandom_seed_state(&rnd_state, seed);
}
EXPORT_SYMBOL(zram_srand);

// generate a random number
int zram_rand(void)
{
	return prandom_u32_state(&rnd_state);
}
EXPORT_SYMBOL(zram_rand);

// write a register in the zram decompression device
void zram_d_write_reg(unsigned offset, uint64_t wrdata)
{
	pr_devel("%s: 0x%x 0x%llx\n", __func__, offset,
		 (unsigned long long)wrdata);
	hwzram_write_register(d_hwz, offset, wrdata);
}
EXPORT_SYMBOL(zram_d_write_reg);

// read a register in the zram decompression device
uint64_t zram_d_read_reg( unsigned offset)
{
	uint64_t ret = hwzram_read_register(d_hwz, offset);
	pr_devel("%s: 0x%x 0x%llx\n", __func__, offset,
		 (unsigned long long)ret);

	return ret;
}
EXPORT_SYMBOL(zram_d_read_reg);

// write a register in the zram compression device
void zram_c_write_reg( unsigned offset, uint64_t wrdata)
{
	pr_devel("%s: 0x%x 0x%llx\n", __func__, offset,
		 (unsigned long long)wrdata);
	hwzram_write_register(c_hwz, offset, wrdata);
}
EXPORT_SYMBOL(zram_c_write_reg);

// read a register in the zram compression device
uint64_t zram_c_read_reg(unsigned offset)
{
	uint64_t ret = hwzram_read_register(c_hwz, offset);
	pr_devel("%s: 0x%x 0x%llx\n", __func__, offset,
		 (unsigned long long)ret);
	return ret;
}
EXPORT_SYMBOL(zram_c_read_reg);

// convert a C pointer to a zram physical address
uint64_t zram_ptr2pa(void *ptr)
{
	uint64_t ret = (u64)((uint8_t *)ptr - dma_mem_ptr) + (u64)dma_handle;
	pr_devel("%s: ptr = %p pa = 0x%llx\n", __func__, ptr,
		 (unsigned long long)ret);
	return ret;
}
EXPORT_SYMBOL(zram_ptr2pa);

// convert a zram physical address to a C pointer
void *zram_pa2ptr(uint64_t pa)
{
	void *ret = (pa - (u64)dma_handle) + dma_mem_ptr;
	pr_devel("%s: pa = 0x%llx ptr = %p\n", __func__,
		 (unsigned long long)pa, ret);
	return ret;
}
EXPORT_SYMBOL(zram_pa2ptr);

// Make memory written by the test visible to the
// zram device.  This function may contain
// a copy, cache flush, barrier, or nothing
// depending on the properties of the device and
// test system.
void zram_dflush( void *addr, uintptr_t size)
{
	pr_devel("%s: addr %p size 0x%x\n", __func__,
		 addr, (unsigned int)size);
	dma_sync_single_range_for_device(c_hwz->dev, zram_ptr2pa(addr),
					 0, size,
					 DMA_TO_DEVICE);
}
EXPORT_SYMBOL(zram_dflush);

// Make memory written by the device visible to
// the test.  This function may contain a copy,
// cache invalidate, barrier or nothing depending on
// the properties of the device and test system
void zram_dinvld( void *addr, uintptr_t size)
{
	pr_devel("%s: addr %p size 0x%x\n", __func__,
		 addr, (unsigned int)size);
	dma_sync_single_range_for_cpu(c_hwz->dev, zram_ptr2pa(addr), 0, size,
				DMA_FROM_DEVICE);
}
EXPORT_SYMBOL(zram_dinvld);

// Pause the test while zram device operates.  Primarily
// useful for running test in a simulation environment
// to allow some simulated time to pass.  May be empty
// for hardware based testing.
void zram_idle(void)
{
}
EXPORT_SYMBOL(zram_idle);

// Allocate memory that can be shared between the
// zram device and C code.  Returns a C pointer
// to the allocated memory which can be translated
// to a zram address with zram_ptr2pa();
void *zram_alloc(uintptr_t align, uintptr_t size)
{
	uint8_t *ret;
	int alignment = 0;

	if (dma_mem_pos & (align - 1)) {
		alignment = align - (dma_mem_pos & (align - 1));
	}
	ret = dma_mem_ptr + dma_mem_pos + alignment;
	dma_mem_pos += size + alignment;

	if (ret > dma_mem_ptr + ZRAM_DMA_MEM_SIZE) {
		pr_warn("%s: allocated too much memory wanted %p vs %p\n", __func__,
			ret, dma_mem_ptr);
		return NULL;
	}

	return ret;
}
EXPORT_SYMBOL(zram_alloc);

// NOTE: when HWFEATURES2.compressed_descriptor_fixed is
// set the test will not call zram_alloc to allocate memory
// for the descriptor queue.  It will obtain the physical
// address of the descriptor queue by reading CDESC_LOC
// and use zram_pa2ptr to obtain a pointer to the queue.

// Only used when compressed_descriptor_fixed is set:
// Make test descriptor updates visible to the
// device.  This provides an opportunity to copy from
// the test memory into the device if the pointer
// directly to the device cannot be provided.
void zram_push_descr(void *addr, uintptr_t size)
{
	/* !!! implement me */
}
EXPORT_SYMBOL(zram_push_descr);

// Only used when compressed_descriptor_fixed is set:
// Make device descriptor updates visible to the
// test.  This provides an opportunity to copy from
// the device to the test memory if the pointer
// directly to the device cannot be provided.
void zram_pull_descr( void * addr, uintptr_t size)
{
	/* !!! implement me */
}
EXPORT_SYMBOL(zram_pull_descr);

int zram_test_api_init(struct hwzram_impl *in_c_hwz,
		       struct hwzram_impl *in_d_hwz)
{
	c_hwz = in_c_hwz;
	d_hwz = in_d_hwz;

	init_dma_attrs(&dattrs);
	/* dma_set_attr(DMA_ATTR_WRITE_COMBINE, &dattrs); */

	dma_mem_ptr = dma_alloc_attrs(c_hwz->dev, ZRAM_DMA_MEM_SIZE,
				      &dma_handle, GFP_KERNEL, &dattrs);
	printk("%s: dma_mem = %pad dma_addr = %pad\n", __func__,
	       &dma_mem_ptr, &dma_handle);
	if (!dma_mem_ptr)
		return -ENOMEM;

	return 0;
}
EXPORT_SYMBOL(zram_test_api_init);

void zram_test_api_destroy(void)
{
	dma_free_attrs(c_hwz->dev, ZRAM_DMA_MEM_SIZE,
			       dma_mem_ptr, dma_handle,
			       &dattrs);
}
EXPORT_SYMBOL(zram_test_api_destroy);

MODULE_LICENSE("GPL");
