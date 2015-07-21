/*
 * GOOGLE INC CONFIDENTIAL PROPRIETARY
 * Copyright 2015 Google Inc. All Rights Reserved.
 *
 * This file contains information which is the proprietary property
 * of Google Inc.  This file is confidential and its contents may not
 * be disclosed without the expressed written consent of Google Inc.
 */

// The functions below define API used by the test to stimulate
// the zram hardware:

// Print a message to log file
int zram_printf(const char *format, ...);

// set random seed
void zram_srand(int seed);

// generate a random number
int zram_rand(void);

// write a register in the zram decompression device
void zram_d_write_reg( unsigned offset, uint64_t wrdata);

// read a register in the zram decompression device
uint64_t zram_d_read_reg( unsigned offset);

// write a register in the zram compression device
void zram_c_write_reg( unsigned offset, uint64_t wrdata);

// read a register in the zram compression device
uint64_t zram_c_read_reg( unsigned offset);


// convert a C pointer to a zram physical address
uint64_t zram_ptr2pa(void *ptr);

// convert a zram physical address to a C pointer
void *zram_pa2ptr(uint64_t pa);

// Make memory written by the test visible to the
// zram device.  This function may contain
// a copy, cache flush, barrier, or nothing
// depending on the properties of the device and
// test system.
void zram_dflush( void *addr, uintptr_t size);

// Make memory written by the device visible to
// the test.  This function may contain a copy,
// cache invalidate, barrier or nothing depending on
// the properties of the device and test system
void zram_dinvld( void *addr, uintptr_t size);

// Pause the test while zram device operates.  Primarily
// useful for running test in a simulation environment
// to allow some simulated time to pass.  May be empty
// for hardware based testing.
void zram_idle(void);

// Allocate memory that can be shared between the
// zram device and C code.  Returns a C pointer
// to the allocated memory which can be translated
// to a zram address with zram_ptr2pa();
void * zram_alloc(uintptr_t align, uintptr_t size);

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
void zram_push_descr( void * addr, uintptr_t size);

// Only used when compressed_descriptor_fixed is set:
// Make device descriptor updates visible to the
// test.  This provides an opportunity to copy from
// the device to the test memory if the pointer
// directly to the device cannot be provided.
void zram_pull_descr( void * addr, uintptr_t size);

// NOTE: To keep the environment simple, the test does not
// enable interrupts.
