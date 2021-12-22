// SPDX-License-Identifier: GPL-2.0
/*
 * Export symbols needed by camx. This is ugly, but
 * easier to maintain than a downstream patch.
 *
 * Copyright 2022 Google LLC.
 */

#include <linux/kernel.h>
#include <media/v4l2-ioctl.h>
#include <media/v4l2-subdev.h>

EXPORT_SYMBOL(video_usercopy);
EXPORT_SYMBOL(v4l2_subdev_fops);
