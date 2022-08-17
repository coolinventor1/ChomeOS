/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Media fh
 *
 * Copyright (C) 2022, The Chromium OS Authors. All rights reserved.
 */

#include <media/media-device.h>
#include <media/media-devnode.h>
#include <media/media-fh.h>

int media_fh_init(struct media_fh *fh, struct media_devnode *devnode)
{
	if (!devnode || !devnode->media_dev || !devnode->media_dev->uses_fh)
		return -EINVAL;

	fh->mdev = devnode->media_dev;

	return 0;
}
EXPORT_SYMBOL_GPL(media_fh_init);

void media_fh_add(struct media_fh *fh)
{
	mutex_lock(&fh->mdev->fh_mutex);
	list_add(&fh->list, &fh->mdev->fhs);
	mutex_unlock(&fh->mdev->fh_mutex);
}
EXPORT_SYMBOL_GPL(media_fh_add);

int media_fh_open(struct file *filp)
{
	struct media_devnode *devnode = media_devnode_data(filp);
	struct media_fh *fh;
	int ret;

	fh =  kzalloc(sizeof(*fh), GFP_KERNEL);
	if (!fh)
		return -ENOMEM;

	ret = media_fh_init(fh, devnode);
	if (ret)
		return ret;

	media_fh_add(fh);
	filp->private_data = fh;

	return 0;
}
EXPORT_SYMBOL_GPL(media_fh_open);

void media_fh_del(struct media_fh *fh)
{
	mutex_lock(&fh->mdev->fh_mutex);
	list_del_init(&fh->list);
	mutex_unlock(&fh->mdev->fh_mutex);
}
EXPORT_SYMBOL_GPL(media_fh_del);

int media_fh_release(struct file *filp)
{
	struct media_fh *fh = media_fh(filp);

	media_fh_del(fh);
	kfree(fh);
	filp->private_data = NULL;
	return 0;
}
EXPORT_SYMBOL_GPL(media_fh_release);
