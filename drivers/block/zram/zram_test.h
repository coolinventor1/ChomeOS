/*
 * GOOGLE INC CONFIDENTIAL PROPRIETARY
 * Copyright 2015 Google Inc. All Rights Reserved.
 *
 * This file contains information which is the proprietary property
 * of Google Inc.  This file is confidential and its contents may not
 * be disclosed without the expressed written consent of Google Inc.
 */

#ifdef __KERNEL__
#include <linux/types.h>
#else
#include <inttypes.h>
#endif

// set this to non-zero to get verbose dumping of
// test progress via printf.
extern int verbose;

// Before running the test, set this to the number of
// pages to compress in the test.  If left at zero the
// test runs until failure.
extern uint64_t num_pages;

// Runs the test.
// Before running test:
//   If requred, reset zram accelerator and bring it out
//     of reset.
//   Do any implementation-specific initialization
// Returns: 0 test passed
//          1 test failed
int zram_test(void);
