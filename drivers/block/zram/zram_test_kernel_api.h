/*
 * GOOGLE INC CONFIDENTIAL PROPRIETARY
 * Copyright 2015 Google Inc. All Rights Reserved.
 *
 * This file contains information which is the proprietary property
 * of Google Inc.  This file is confidential and its contents may not
 * be disclosed without the expressed written consent of Google Inc.
 */

#ifndef _ZRAM_TEST_KERNEL_API_H_
#define _ZRAM_TEST_KERNEL_API_H_
#include "zram_test.h"
#include "zram_test_api.h"

#include "hwzram_impl.h"

int zram_test_api_init(struct hwzram_impl *in_c_hwz,
		       struct hwzram_impl *in_d_hwz);
void zram_test_api_destroy(void);

#endif /* _ZRAM_TEST_KERNEL_API_H_ */
