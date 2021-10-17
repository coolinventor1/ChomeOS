// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2020 MediaTek Inc.
 */

#include <linux/debugfs.h>
#include <linux/delay.h>
#include <linux/dma-mapping.h>
#include <linux/fs.h>
#include <linux/seq_file.h>
#include <linux/timer.h>
#include <linux/slab.h>
#include <linux/spinlock.h>
#include <linux/sched/signal.h>

#include "apu.h"
#include "apu-core.h"

#define SW_LOGGER_DEV_NAME "apu_sw_logger"
#define APUSYS_LOGGER_DIR "logger"

#define LOG_LINE_MAX_LENS 128
#define APU_LOG_SIZE (1024 * 1024)
#define APU_LOG_BUF_SIZE (1024 * 1024)

enum {
	DEBUG_LOG_WARN,
	DEBUG_LOG_INFO,
	DEBUG_LOG_DEBUG,
};

static struct dentry *log_root;
static struct dentry *log_seqlog;
static struct dentry *log_seqlogl;

#define LOG_W_PTR (0x40)
#define LOG_R_PTR (0x44)
#define LOG_OV_FLG (0x4c)

static void sw_logger_buf_invalidate(struct mtk_apu *apu)
{
	dma_sync_single_for_cpu(apu->dev, apu->handle, APU_LOG_SIZE,
				DMA_FROM_DEVICE);
}

static int sw_logger_buf_alloc(struct device *dev)
{
	struct mtk_apu *apu = dev_get_drvdata(dev);
	int ret;

	ret = dma_set_coherent_mask(dev, DMA_BIT_MASK(64));
	if (ret)
		return ret;

	apu->sw_log_buf = kzalloc(APU_LOG_SIZE, GFP_KERNEL);
	if (!apu->sw_log_buf)
		return -ENOMEM;

	apu->handle = dma_map_single(dev, apu->sw_log_buf, APU_LOG_SIZE,
				     DMA_FROM_DEVICE);
	if (dma_mapping_error(dev, apu->handle) != 0) {
		kfree(apu->sw_log_buf);
		apu->sw_log_buf = NULL;
		return -EFAULT;
	}

	return 0;
}

int sw_logger_config_init(struct mtk_apu *apu)
{
	int ret;
	unsigned long flags;
	struct logger_init_info *st_logger_init_info;

	if (!apu || !apu->conf_buf)
		return -EINVAL;

	if (!apu->sw_log_buf) {
		ret = sw_logger_buf_alloc(apu->dev);
		if (ret) {
			dev_err(apu->dev, "%s: sw_logger_buf_alloc fail\n",
				__func__);
			return ret;
		}
	}

	spin_lock_irqsave(&apu->sw_logger_spinlock, flags);
	iowrite32(0, apu->apu_mbox + LOG_W_PTR);
	iowrite32(0, apu->apu_mbox + LOG_R_PTR);
	iowrite32(0, apu->apu_mbox + LOG_OV_FLG);
	spin_unlock_irqrestore(&apu->sw_logger_spinlock, flags);

	st_logger_init_info = (struct logger_init_info *)
		get_apu_config_user_ptr(apu->conf_buf, LOGGER_INIT_INFO);

	st_logger_init_info->iova = apu->handle;

	return 0;
}

void sw_logger_config_remove(struct mtk_apu *apu)
{
	if (apu->handle)
		dma_unmap_single(apu->dev, apu->handle,
				 APU_LOG_SIZE, DMA_FROM_DEVICE);
	kfree(apu->sw_log_buf);
}

/**
 * seq_start() takes a position as an argument and returns an iterator which
 * will start reading at that position.
 * start->show->next->show...->next->show->next->stop->start->stop
 */
static void *seq_start(struct seq_file *s, loff_t *pos)
{
	struct mtk_apu *apu = (struct mtk_apu *)s->private;
	u32 w_ptr, r_ptr, overflow_flg;
	unsigned long flags;

	if (!apu->sw_log_buf) {
		pr_err("%s: sw_log_buf == NULL\n", __func__);
		return NULL;
	}

	spin_lock_irqsave(&apu->sw_logger_spinlock, flags);
	w_ptr = ioread32(apu->apu_mbox + LOG_W_PTR);
	r_ptr = ioread32(apu->apu_mbox + LOG_R_PTR);
	overflow_flg = ioread32(apu->apu_mbox + LOG_OV_FLG);
	spin_unlock_irqrestore(&apu->sw_logger_spinlock, flags);

	sw_logger_buf_invalidate(apu);

	if (w_ptr == r_ptr && overflow_flg == 0)
		return NULL;

	if (!apu->pseqdata) {
		apu->pseqdata = kzalloc(sizeof(*apu->pseqdata), GFP_KERNEL);
		if (apu->pseqdata) {
			apu->pseqdata->w_ptr = w_ptr;
			apu->pseqdata->r_ptr = r_ptr;
			apu->pseqdata->overflow_flg = overflow_flg;
			if (overflow_flg == 0)
				apu->pseqdata->i = r_ptr;
			else
				apu->pseqdata->i = w_ptr;

			apu->pseqdata->is_finished = 0;
		}
	}

	return apu->pseqdata;
}

/**
 * seq_start() takes a position as an argument and returns an iterator which
 * will start reading at that position.
 */
static void *seq_startl(struct seq_file *s, loff_t *pos)
{
	struct mtk_apu *apu = s->private;
	u32 w_ptr, r_ptr, overflow_flg;
	struct sw_logger_seq_data *pseqdata_lock = &apu->pseqdata_lock;
	unsigned long flags;

	if (!apu->sw_log_buf)
		return NULL;

	spin_lock_irqsave(&apu->sw_logger_spinlock, flags);
	w_ptr = ioread32(apu->apu_mbox + LOG_W_PTR);
	r_ptr = ioread32(apu->apu_mbox + LOG_R_PTR);
	overflow_flg = ioread32(apu->apu_mbox + LOG_OV_FLG);
	spin_unlock_irqrestore(&apu->sw_logger_spinlock, flags);

	sw_logger_buf_invalidate(apu);

	/* for ctrl-c to force exit the loop */
	while (!signal_pending(current) && w_ptr == r_ptr) {
		usleep_range(10000, 12000);

		spin_lock_irqsave(&apu->sw_logger_spinlock, flags);
		w_ptr = ioread32(apu->apu_mbox + LOG_W_PTR);
		r_ptr = ioread32(apu->apu_mbox + LOG_R_PTR);
		overflow_flg = ioread32(apu->apu_mbox + LOG_OV_FLG);
		spin_unlock_irqrestore(&apu->sw_logger_spinlock, flags);

		sw_logger_buf_invalidate(apu);

		pseqdata_lock->w_ptr = w_ptr;
		pseqdata_lock->r_ptr = r_ptr;
		pseqdata_lock->overflow_flg = overflow_flg;
		pseqdata_lock->i = r_ptr;
	}

	if (pseqdata_lock->startl_first ||
	    pseqdata_lock->i == pseqdata_lock->w_ptr) {
		pseqdata_lock->startl_first = false;
		pseqdata_lock->w_ptr = w_ptr;
		pseqdata_lock->r_ptr = r_ptr;
		pseqdata_lock->overflow_flg = overflow_flg;
		pseqdata_lock->i = r_ptr;
	}

	if (signal_pending(current))
		pseqdata_lock->startl_first = true;

	return pseqdata_lock;
}

/**
 * move the iterator forward to the next position in the sequence
 */
static void *seq_next(struct seq_file *s, void *v, loff_t *pos)
{
	struct sw_logger_seq_data *psdata = v;

	if (!psdata) {
		pr_err("%s: psdata == NULL\n", __func__);
		return NULL;
	}

	psdata->i = (psdata->i + LOG_LINE_MAX_LENS) % APU_LOG_SIZE;

	/* prevent kernel warning */
	*pos = psdata->i;

	if (psdata->i != psdata->w_ptr)
		return v;

	psdata->is_finished = 1;
	return NULL;
}

/**
 * move the iterator forward to the next position in the sequence
 */
static void *seq_next_lock(struct seq_file *s, void *v, loff_t *pos)
{
	struct mtk_apu *apu = s->private;
	struct sw_logger_seq_data *psdata = v;

	if (!psdata) {
		pr_err("%s: psdata == NULL\n", __func__);
		return NULL;
	}

	psdata->i = (psdata->i + LOG_LINE_MAX_LENS) % APU_LOG_SIZE;

	/* prevent kernel warning */
	*pos = psdata->i;

	if (psdata->i != psdata->w_ptr)
		return v;

	iowrite32(psdata->i, apu->apu_mbox + LOG_R_PTR);
	return NULL;
}

/**
 * stop() is called when iteration is complete (clean up)
 */
static void seq_stop(struct seq_file *s, void *v)
{
	struct mtk_apu *apu = (struct mtk_apu *)s->private;
	unsigned long flags;

	if (apu->pseqdata) {
		if (apu->pseqdata->is_finished == 1) {
			spin_lock_irqsave(&apu->sw_logger_spinlock, flags);
			iowrite32(apu->pseqdata->i, apu->apu_mbox + LOG_R_PTR);
			/* fixme: assume next overflow won't happen
			 * until next seq_start
			 */
			iowrite32(0, apu->apu_mbox + LOG_OV_FLG);
			spin_unlock_irqrestore(&apu->sw_logger_spinlock, flags);
			kfree(apu->pseqdata);
			apu->pseqdata = NULL;
		}
	}
}

/**
 * stop() is called when iteration is complete (clean up)
 */
static void seq_stopl(struct seq_file *s, void *v)
{
}

/**
 * success return 0, otherwise return error code
 */
static int seq_show(struct seq_file *s, void *v)
{
	struct mtk_apu *apu = (struct mtk_apu *)s->private;
	struct sw_logger_seq_data *psdata = v;

	seq_printf(s, "%s", apu->sw_log_buf + psdata->i);

	return 0;
}

static int seq_showl(struct seq_file *s, void *v)
{
	struct mtk_apu *apu = (struct mtk_apu *)s->private;
	struct sw_logger_seq_data *psdata = v;

	if (psdata->i != psdata->w_ptr)
		seq_printf(s, "%s", apu->sw_log_buf + psdata->i);

	return 0;
}

static const struct seq_operations seq_ops = {
	.start = seq_start,
	.next  = seq_next,
	.stop  = seq_stop,
	.show  = seq_show
};

static const struct seq_operations seq_ops_lock = {
	.start = seq_startl,
	.next  = seq_next_lock,
	.stop  = seq_stopl,
	.show  = seq_showl
};

static int debug_sqopen_lock(struct inode *inode, struct file *file)
{
	struct mtk_apu *apu = inode->i_private;
	int ret;

	ret = seq_open(file, &seq_ops_lock);
	if (ret)
		return ret;

	((struct seq_file *)file->private_data)->private = apu;

	return 0;
}

static int debug_sqopen(struct inode *inode, struct file *file)
{
	struct mtk_apu *apu = inode->i_private;
	int ret;

	ret = seq_open(file, &seq_ops);
	if (ret)
		return ret;

	((struct seq_file *)file->private_data)->private = apu;

	return 0;
}

static const struct file_operations seqlog_ops = {
	.owner   = THIS_MODULE,
	.open    = debug_sqopen,
	.read    = seq_read,
	.llseek  = seq_lseek,
	.release = seq_release,
};

static const struct file_operations seqlogl_ops = {
	.owner   = THIS_MODULE,
	.open    = debug_sqopen_lock,
	.read    = seq_read,
	.llseek  = seq_lseek,
	.release = seq_release,
};

static int sw_logger_create_debugfs(struct device *dev)
{
	struct mtk_apu *apu = dev_get_drvdata(dev);
	int ret = 0;

	log_root = debugfs_create_dir(APUSYS_LOGGER_DIR, apu->dbg_root);
	ret = IS_ERR_OR_NULL(log_root);
	if (ret) {
		dev_err(dev, "(%d)failed to create apusys_logger dir\n", ret);
		goto out;
	}

	log_seqlog = debugfs_create_file("seq_log", 0444,
					 log_root, apu, &seqlog_ops);
	ret = IS_ERR_OR_NULL(log_seqlog);
	if (ret) {
		dev_err(dev, "(%d)failed to create apusys_logger node(seqlog)\n",
			ret);
		goto out;
	}

	log_seqlogl = debugfs_create_file("seq_logl", 0444,
					  log_root, apu, &seqlogl_ops);
	ret = IS_ERR_OR_NULL(log_seqlogl);
	if (ret) {
		dev_err(dev, "(%d)failed to create apusys_logger node(seqlogL)\n",
			ret);
		goto out;
	}

	return 0;

out:
	debugfs_remove_recursive(log_root);
	return ret;
}

static void sw_logger_remove_debugfs(struct device *dev)
{
	debugfs_remove_recursive(log_root);
}

int apu_sw_logger_init(struct mtk_apu *apu)
{
	struct device *dev = apu->dev;
	int ret = 0;

	spin_lock_init(&apu->sw_logger_spinlock);
	ret = sw_logger_create_debugfs(dev);
	if (ret) {
		dev_err(dev, "%s fail\n", __func__);
		goto remove_debugfs;
	}

	return 0;

remove_debugfs:
	sw_logger_remove_debugfs(dev);
	dev_err(dev, "%s error!!\n", __func__);

	return ret;
}

void apu_sw_logger_remove(struct mtk_apu *apu)
{
	struct device *dev = apu->dev;

	sw_logger_remove_debugfs(dev);
}
