/* SPDX-License-Identifier: GPL-2.0
 *
 * Copyright (c) 2023 MediaTek Inc.
 */

#ifndef __MTK_SOCINFO_H__
#define __MTK_SOCINFO_H__

#define MODULE_NAME	"[mtk-socinfo]"

#define DEBUG_FOPS_RO(name)						\
	static int mtk_socinfo_##name##_debug_open(struct inode *inode,		\
					   struct file *filp)		\
	{								\
		return single_open(filp, mtk_socinfo_##name##_debug_show,	\
				   inode->i_private);			\
	}								\
	static const struct file_operations mtk_socinfo_##name##_debug_fops = {	\
		.owner = THIS_MODULE,					\
		.open = mtk_socinfo_##name##_debug_open,			\
		.read = seq_read,					\
		.llseek = seq_lseek,					\
		.release = single_release,				\
	}

#define MTK_SOCINFO_DENTRY_DATA(name)	{__stringify(name), &mtk_socinfo_##name##_debug_fops}

struct mtk_socinfo {
	struct device *dev;
	struct name_data *name_data;
	struct socinfo_data *soc_data;
};

struct efuse_data {
	char *nvmem_cell_name;
	u32 efuse_data;
};

struct name_data {
	char *soc_name;
	char *soc_segment_name;
	char *marketing_name;
};

struct socinfo_data {
	char *soc_name;
	struct efuse_data *efuse_data;
	struct name_data *name_data;
	unsigned int efuse_segment_count;
	unsigned int efuse_data_count;
};

enum socinfo_data_index {
	INDEX_MT8186 = 0,
	INDEX_MT8188,
	INDEX_MT8195,
	INDEX_MT8192,
	INDEX_MT8183,
	INDEX_MT8173,
	SOCINFO_DATA_LAST_INDEX
};

#endif /* __MTK_SOCINFO_H__ */
