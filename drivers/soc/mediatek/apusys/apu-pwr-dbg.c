// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2021 MediaTek Inc.
 */

#include <linux/debugfs.h>
#include <linux/fs.h>
#include <linux/io.h>
#include <linux/slab.h>
#include <linux/seq_file.h>
#include <linux/string.h>
#include <linux/types.h>
#include <linux/uaccess.h>

#include "apu-pwr.h"
#include "apu-pwr-ipi.h"

#define DEBUG_MAX_ARGS_NUM (5)

struct dentry *apu_power_debugfs;

static int apu_power_set_parameter(struct apu_power *apupwr,
				   enum APU_POWER_PARAM param,
				   u32 argc, u32 *args)
{
	struct device *dev = apupwr->dev;
	int ret = 0;

	switch (param) {
	case POWER_PARAM_FIX_OPP:
		if (args[0] == 0) {
			apu_update_fixed_opp_by_reg(dev, 0xffffffff);
			apu_power_notify_uP_opp_limit(apupwr,
						      OPP_LIMIT_FIX_OPP);
		}
		break;
	case POWER_PARAM_DVFS_DEBUG:
		if (args[0] >= 0 && args[0] <= 0xffffffff) {
			apu_update_fixed_opp_by_reg(dev, args[0]);
			apu_power_notify_uP_opp_limit(apupwr,
						      OPP_LIMIT_DVFS_DEBUG);
		}
		break;
	case POWER_PARAM_ULOG_LEVEL:
		ret = (argc == 1) ? 0 : -EINVAL;
		if (ret) {
			dev_err(dev,
				"invalid argument, expected:1, received:%d\n",
				argc);
			goto out;
		}
		apupwr->dbg_option = POWER_PARAM_ULOG_LEVEL;
		apupwr->ulog_level = args[0];
		apu_power_set_ulog_level(apupwr, args[0]);
		break;

	default:
		dev_err(dev, "unsupport the power parameter:%d\n", param);
		break;
	}

out:
	return ret;
}

static int apu_power_dbg_show(struct seq_file *s, void *unused)
{
	struct apu_power *apupwr = (struct apu_power *)s->private;
	u32 ulog_level = apupwr->ulog_level;
	u32 dbg_option = apupwr->dbg_option;

	switch (dbg_option) {
	case POWER_PARAM_ULOG_LEVEL:
		seq_printf(s, "ulog_level = %d\n", ulog_level);
		break;
	default:
		break;
	}

	return 0;
}

static int apu_power_dbg_open(struct inode *inode, struct file *file)
{
	return single_open(file, apu_power_dbg_show, inode->i_private);
}

static ssize_t apu_power_dbg_write(struct file *filp,
				   const char __user *buffer,
				   size_t count, loff_t *f_pos)
{
	struct apu_power *obj = file_inode(filp)->i_private;
	char *tmp, *token, *cursor;
	int ret, i;
	enum APU_POWER_PARAM param;
	unsigned int args[DEBUG_MAX_ARGS_NUM];

	tmp = kzalloc(count + 1, GFP_KERNEL);
	if (!tmp)
		return -ENOMEM;

	ret = copy_from_user(tmp, buffer, count);
	if (ret) {
		dev_err(obj->dev, "copy_from_user failed, ret=%d\n", ret);
		goto out;
	}

	tmp[count] = '\0';
	cursor = tmp;

	/* parse a command */
	token = strsep(&cursor, " ");
	if (strcmp(token, "fix_opp") == 0) {
		param = POWER_PARAM_FIX_OPP;
	} else if (strcmp(token, "dvfs_debug") == 0) {
		param = POWER_PARAM_DVFS_DEBUG;
	} else if (strcmp(token, "ulog") == 0) {
		param = POWER_PARAM_ULOG_LEVEL;
	} else {
		ret = -EINVAL;
		dev_err(obj->dev, "no power param[%s]!\n", token);
		goto out;
	}

	/* parse arguments */
	for (i = 0;
	     i < DEBUG_MAX_ARGS_NUM && (token = strsep(&cursor, " ")); i++) {
		ret = kstrtouint(token, 0, &args[i]);
		if (ret) {
			dev_err(obj->dev, "fail to parse args[%d]\n", i);
			goto out;
		}
	}

	apu_power_set_parameter(obj, param, i, args);
	ret = count;
out:
	kfree(tmp);
	return ret;
}

static const struct file_operations apu_power_dbg_fops = {
	.open = apu_power_dbg_open,
	.read = seq_read,
	.llseek = seq_lseek,
	.release = seq_release,
	.write = apu_power_dbg_write,
};

void apu_power_debugfs_init(struct apu_power *apupwr)
{
	int ret;

	apu_power_debugfs = debugfs_create_dir("apu_power", NULL);

	ret = IS_ERR_OR_NULL(apu_power_debugfs);
	if (ret) {
		dev_err(apupwr->dev, "failed to create debug dir.\n");
		apu_power_debugfs = NULL;
	}

	debugfs_create_file("power", (0644),
			    apu_power_debugfs, apupwr, &apu_power_dbg_fops);
}

void apu_power_debugfs_exit(void)
{
	if (apu_power_debugfs)
		debugfs_remove_recursive(apu_power_debugfs);
}
