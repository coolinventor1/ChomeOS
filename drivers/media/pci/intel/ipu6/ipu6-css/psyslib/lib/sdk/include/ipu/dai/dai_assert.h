/*
* Support for Intel Camera Imaging ISP subsystem.
 * Copyright (c) 2010 - 2018, Intel Corporation.
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 *
 * This program is distributed in the hope it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
*/

/**
 * @file
 * @brief dai_assert(condition) function
 */

#ifndef DAI_ASSERT_H_
#define DAI_ASSERT_H_

/** assert macro that should be used in DAI implementations */

#ifdef ICG_OS_DEBUG
#  ifndef ICG_OS_ASSERT
#    define ICG_OS_ASSERT
#  endif
#endif


#ifndef ICG_OS_ASSERT
#  define dai_assert(c)
#else
#  ifdef __HIVECC
#    ifdef HRT_CSIM
#      define dai_assert(c) OP___csim_assert(c)
#    else
#      define dai_assert(c)
#    endif
#  else
#    include <assert.h>
#    define dai_assert(c) assert(c)
#  endif
#endif

#endif  /* DAI_ASSERT_H_ */
