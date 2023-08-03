/* SPDX-License-Identifier: GPL-2.0 */
/*
 * AllowOnly policy for Chromium OS LSM
 *
 * Copyright (C) 2023 Google LLC.
 *
 * Authors:
 *      Dmytro Maluka <dmaluka@google.com>
 *
 * Suggested by Jeff Xu <jeffxu@google.com>
 */

#ifndef _ALLOW_ONLY_H
#define _ALLOW_ONLY_H

#include <linux/binfmts.h>

bool chromiumos_io_uring_allowed(struct linux_binprm *bprm);

#endif /* _ALLOW_ONLY_H */
