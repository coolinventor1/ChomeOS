/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Media fh
 *
 * Copyright (C) 2022, The Chromium OS Authors. All rights reserved.
 */

#ifndef _MEDIA_FH_H
#define _MEDIA_FH_H

#include <media/media-devnode.h>

/**
 * struct media_fh - Describes a media file handler
 *
 * @list: a list of all media fhs for a media device
 * @mdev: pointer to &struct media_device
 * @ctx: pointer to &struct media_ctx
 */
struct media_fh {
	struct list_head list;
	struct media_device *mdev;
	struct media_ctx *ctx;
};

/**
 * media_fh - Returns the media_fh of a file.
 *
 * @filp: pointer to struct file
 *
 * This is a helper function to retrieve the media_fh.
 */
static inline struct media_fh *media_fh(struct file *filp)
{
	return filp->private_data;
}

/**
 * media_fh_init - Init a media_fh.
 *
 * @filp: pointer to struct file
 * @devnode: pointer to struct media_devnode
 */
int media_fh_init(struct media_fh *fh, struct media_devnode *devnode);

/**
 * media_fh_add - Add a media_fh to the fh list. fh must be initialized first.
 *
 * @fh: pointer to struct media_fh
 */
void media_fh_add(struct media_fh *fh);

/**
 * media_fh_open - Can be used as the open\(\) op of media_file_operations.
 *
 * @filp: pointer to struct file
 *
 * Init a media_fh and adds it to the fh list.
 */
int media_fh_open(struct file *filp);

/**
 * media_fh_add - Delete a media_fh to the fh list. De-allocates the instance
 * specific data.
 *
 * @fh: pointer to struct media_fh
 */
void media_fh_del(struct media_fh *fh);

/**
 * media_fh_release - Can be used as the release\(\) op of
 * media_file_operations.
 *
 * @filp: pointer to struct file
 *
 * De-allocates a media_fh.
 */
int media_fh_release(struct file *filp);

#endif
