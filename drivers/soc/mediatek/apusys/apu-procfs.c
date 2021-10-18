// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2020 MediaTek Inc.
 */

#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/proc_fs.h>
#include <linux/remoteproc/mtk-apu.h>
#include <linux/seq_file.h>
#include <linux/slab.h>

struct apusys_rv_seq_data {
	size_t len;
	u32 i;
	void *base;
};

static struct platform_device *g_apu_pdev;
static struct proc_dir_entry *procfs_root;
static struct apusys_rv_seq_data *p_seqdata_coredump;

static void *coredump_seq_start(struct seq_file *s, loff_t *pos)
{
	struct mtk_apu *apu = platform_get_drvdata(g_apu_pdev);

	if (!p_seqdata_coredump) {
		p_seqdata_coredump = kzalloc(sizeof(*p_seqdata_coredump),
					     GFP_KERNEL);
		if (!p_seqdata_coredump)
			return NULL;
		p_seqdata_coredump->len = sizeof(struct apu_coredump);
		p_seqdata_coredump->i = 0;
		p_seqdata_coredump->base = apu->coredump_buf;
	} else if (p_seqdata_coredump->i >= p_seqdata_coredump->len) {
		kfree(p_seqdata_coredump);
		p_seqdata_coredump = NULL;
		return NULL;
	}

	return p_seqdata_coredump;
}

static void *coredump_seq_next(struct seq_file *s, void *v, loff_t *pos)
{
	struct apusys_rv_seq_data *psdata = v;

	if (!psdata) {
		dev_info(&g_apu_pdev->dev, "%s: psdata == NULL\n", __func__);
		return NULL;
	}

	psdata->i = psdata->i + PAGE_SIZE;
	*pos = psdata->i;
	if (psdata->i >= psdata->len)
		return NULL;

	return v;
}

static void coredump_seq_stop(struct seq_file *s, void *v)
{
}

static int coredump_seq_show(struct seq_file *s, void *v)
{
	struct apusys_rv_seq_data *psdata = v;

	if (psdata->i + PAGE_SIZE <= psdata->len)
		seq_write(s, psdata->base + psdata->i, PAGE_SIZE);
	else
		seq_write(s, psdata->base + psdata->i, psdata->len - psdata->i);

	return 0;
}

static const struct seq_operations coredump_seq_ops = {
	.start = coredump_seq_start,
	.next  = coredump_seq_next,
	.stop  = coredump_seq_stop,
	.show  = coredump_seq_show
};

static int coredump_sqopen(struct inode *inode, struct file *file)
{
	return seq_open(file, &coredump_seq_ops);
}

static const struct proc_ops coredump_file_ops = {
	.proc_open		= coredump_sqopen,
	.proc_read		= seq_read,
	.proc_lseek		= seq_lseek,
	.proc_release	= seq_release
};

int apu_procfs_init(struct platform_device *pdev)
{
	int ret;
	struct proc_dir_entry *coredump_seqlog;

	g_apu_pdev = pdev;

	procfs_root = proc_mkdir("apusys_rv", NULL);
	ret = IS_ERR_OR_NULL(procfs_root);
	if (ret) {
		dev_info(&pdev->dev, "(%d)failed to create apusys_rv dir\n",
			 ret);
		goto out;
	}

	coredump_seqlog = proc_create("apusys_rv_coredump", 0444,
				      procfs_root, &coredump_file_ops);
	ret = IS_ERR_OR_NULL(coredump_seqlog);
	if (ret) {
		dev_info(&pdev->dev, "(%d)failed to create apusys_rv node(apusys_rv_coredump)\n",
			 ret);
		goto out;
	}

out:
	return ret;
}
EXPORT_SYMBOL(apu_procfs_init);

void apu_procfs_remove(struct platform_device *pdev)
{
	remove_proc_entry("apusys_rv_coredump", procfs_root);
	remove_proc_entry("apusys_rv", NULL);
}
EXPORT_SYMBOL(apu_procfs_remove);

MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("MediaTek APU coredump driver");

