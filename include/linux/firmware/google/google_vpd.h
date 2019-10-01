/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Google VPD interface.
 *
 * Copyright 2019 Google Inc.
 *
 */

/* Interface for reading VPD value on Chrome platfom. */

#ifndef __GOOGLE_VPD_H
#define __GOOGLE_VPD_H

#include <linux/types.h>

int vpd_attribute_read_value(bool ro, const char *key, u32 key_len,
			     char **value, u32 value_len);

#endif  /* __GOOGLE_VPD_H */
