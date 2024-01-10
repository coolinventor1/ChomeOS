/*
 * SPDX-License-Identifier: GPL-2.0-only
 * Copyright (c) 2024 MediaTek Inc.
 */

#include <linux/debugfs.h>

#include "mtk_debug.h"

struct mtk_debug_node {
	struct device *dev;
	struct list_head list;
};

static struct list_head mtk_debug_nodes;

static int mtk_debug_open(struct inode *inode, struct file *file)
{
	return single_open(file, NULL, inode->i_private);
}

static ssize_t mtk_debug_write(struct file *file, const char __user *ubuf,
			       size_t len, loff_t *off)
{
	struct seq_file *sf = file->private_data;
	struct drm_crtc *crtc = sf->private;
	char buff[32], *target, *cmd, *bp;

	if (len == 0)
		return 0;

	if (len > sizeof(buff))
		goto end;

	if (copy_from_user(&buff, ubuf, len))
		goto end;

	if (buff[len - 1] == '\n')
		buff[len - 1] = '\0';

	bp = buff;
	target = strsep(&bp, " ");
	if (!target)
		goto end;

	cmd = strsep(&bp, " ");
	if (!cmd)
		goto end;

	mtk_drm_crtc_debug(crtc, target, cmd);
end:
	*off += len;
	return len;
}

static const struct file_operations mtk_debug_fops = {
	.owner = THIS_MODULE,
	.open = mtk_debug_open,
	.write = mtk_debug_write
};

void mtk_debug_init(struct drm_crtc *crtc)
{
	if (!crtc)
		return;

	INIT_LIST_HEAD(&mtk_debug_nodes);

	debugfs_create_file("mtk-debug", 0644,
			    crtc->debugfs_entry, crtc,
			    &mtk_debug_fops);
}

void mtk_debug_add(struct device *dev)
{
	struct mtk_debug_node *new_node, *node, *tmp;

	if (!dev)
		return;

	list_for_each_entry_safe(node, tmp, &mtk_debug_nodes, list) {
		if (node->dev == dev)
			return;
	}

	new_node = kzalloc(sizeof(*new_node), GFP_KERNEL);
	if (!new_node)
		return;

	new_node->dev = dev;
	list_add(&new_node->list, &mtk_debug_nodes);
}

void mtk_debug_remove(struct device *dev)
{
	struct mtk_debug_node *node, *tmp;

	list_for_each_entry_safe(node, tmp, &mtk_debug_nodes, list) {
		if (node->dev != dev)
			continue;
		list_del(&node->list);
		kfree(node);
	}
}

bool mtk_debug_match(struct device *dev)
{
	struct mtk_debug_node *node, *tmp;

	list_for_each_entry_safe(node, tmp, &mtk_debug_nodes, list) {
		if (node->dev == dev)
			return true;
	}
	return false;
}
