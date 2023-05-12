// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2023 MediaTek Inc.
 */
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include <linux/pm_runtime.h>
#include <linux/nvmem-consumer.h>
#include <linux/device.h>
#include <linux/debugfs.h>
#include <linux/seq_file.h>
#include <linux/string.h>
#include <linux/sys_soc.h>
#include <linux/slab.h>
#include "mtk-socinfo.h"

const char *soc_manufacturer = "MediaTek";
struct soc_device *soc_dev;
struct dentry *mtk_socinfo_dir, *file_entry;

/* begin 8186 info */
#define mtk_mt8186_EFUSE_DATA_COUNT 1
static struct efuse_data mtk_mt8186_efuse_data_info[][mtk_mt8186_EFUSE_DATA_COUNT] = {
	{{.nvmem_cell_name = "socinfo-data1", .efuse_data = 0x81861001}},
	{{.nvmem_cell_name = "socinfo-data1", .efuse_data = 0x81862001}},
};

static struct name_data mtk_mt8186_name_data_info[] = {
	{.soc_name = "MT8186",
	 .soc_segment_name = "MT8186GV/AZA",
	 .marketing_name = "Kompanio 520"},
	{.soc_name = "MT8186T",
	 .soc_segment_name = "MT8186TV/AZA",
	 .marketing_name = "Kompanio 528"},
};
/* end 8186 info */

/* begin 8188 info */
#define mtk_mt8188_EFUSE_DATA_COUNT 2
static struct efuse_data mtk_mt8188_efuse_data_info[][mtk_mt8188_EFUSE_DATA_COUNT] = {
	{{.nvmem_cell_name = "socinfo-data1", .efuse_data = 0x81880000},
	 {.nvmem_cell_name = "socinfo-data2", .efuse_data = 0x00000010}},
	 {{.nvmem_cell_name = "socinfo-data1", .efuse_data = 0x81880000},
	 {.nvmem_cell_name = "socinfo-data2", .efuse_data = 0x00000011}},
};

static struct name_data mtk_mt8188_name_data_info[] = {
	{.soc_name = "MT8188",
	 .soc_segment_name = "MT8188GV/AZA",
	 .marketing_name = "Kompanio 830"},
	{.soc_name = "MT8188",
	 .soc_segment_name = "MT8188GV/HZA",
	 .marketing_name = "Kompanio 830"},
};
/* end 8188 info */

/* begin 8195 info */
#define mtk_mt8195_EFUSE_DATA_COUNT 1
static struct efuse_data mtk_mt8195_efuse_data_info[][mtk_mt8195_EFUSE_DATA_COUNT] = {
	{{.nvmem_cell_name = "socinfo-data1", .efuse_data = 0x81950300}},
	{{.nvmem_cell_name = "socinfo-data1", .efuse_data = 0x81950304}},
	{{.nvmem_cell_name = "socinfo-data1", .efuse_data = 0x81950400}},
	{{.nvmem_cell_name = "socinfo-data1", .efuse_data = 0x81950404}},
};

static struct name_data mtk_mt8195_name_data_info[] = {
	{.soc_name = "MT8195",
	 .soc_segment_name = "MT8195GV/EZA",
	 .marketing_name = "Kompanio 1200"},
	{.soc_name = "MT8195",
	 .soc_segment_name = "MT8195GV/EHZA",
	 .marketing_name = "Kompanio 1200"},
	{.soc_name = "MT8195T",
	 .soc_segment_name = "MT8195TV/EZA",
	 .marketing_name = "Kompanio 1380"},
	{.soc_name = "MT8195T",
	 .soc_segment_name = "MT8195TV/EHZA",
	 .marketing_name = "Kompanio 1380"},
};
/* end 8195 info */

/* begin 8192 info */
#define mtk_mt8192_EFUSE_DATA_COUNT 2
static struct efuse_data mtk_mt8192_efuse_data_info[][mtk_mt8192_EFUSE_DATA_COUNT] = {
	{{.nvmem_cell_name = "socinfo-data1", .efuse_data = 0x00001100},
	 {.nvmem_cell_name = "socinfo-data2", .efuse_data = 0x00040080}},
	 {{.nvmem_cell_name = "socinfo-data1", .efuse_data = 0x00000100},
	 {.nvmem_cell_name = "socinfo-data2", .efuse_data = 0x000400C0}},
};

static struct name_data mtk_mt8192_name_data_info[] = {
	{.soc_name = "MT8192",
	 .soc_segment_name = "MT8192V/AZA",
	 .marketing_name = "Kompanio 820"},
	{.soc_name = "MT8192T",
	 .soc_segment_name = "MT8192V/ATZA",
	 .marketing_name = "Kompanio 828"},
};
/* end 8192 info */

/* begin 8183 info */
#define mtk_mt8183_EFUSE_DATA_COUNT 2
static struct efuse_data mtk_mt8183_efuse_data_info[][mtk_mt8183_EFUSE_DATA_COUNT] = {
	{{.nvmem_cell_name = "socinfo-data1", .efuse_data = 0x00010043},
	 {.nvmem_cell_name = "socinfo-data2", .efuse_data = 0x00000840}},
};

static struct name_data mtk_mt8183_name_data_info[] = {
	{.soc_name = "MT8183",
	 .soc_segment_name = "MT8183V/AZA",
	 .marketing_name = "Kompanio 500"},
};
/* end 8183 info */

/* begin 8173 info */
#define mtk_mt8173_EFUSE_DATA_COUNT 2
static struct efuse_data mtk_mt8173_efuse_data_info[][mtk_mt8173_EFUSE_DATA_COUNT] = {
	{{.nvmem_cell_name = "socinfo-data1", .efuse_data = 0x6CA20004},
	 {.nvmem_cell_name = "socinfo-data2", .efuse_data = 0x10000000}},
};

static struct name_data mtk_mt8173_name_data_info[] = {
	{.soc_name = "MT8173",
	 .soc_segment_name = "MT8173V/AC",
	 .marketing_name = "MT8173"},
};
/* end 8173 info */

/* begin socinfo_data table */
/* for get_soc_data lookup purposes */
static struct socinfo_data socinfo_data_table[] = {
	[INDEX_MT8186] = {.soc_name = "mt8186",
			  .efuse_data = &(mtk_mt8186_efuse_data_info[0][0]),
			  .name_data = mtk_mt8186_name_data_info,
			  .efuse_segment_count = ARRAY_SIZE(mtk_mt8186_name_data_info),
			  .efuse_data_count = mtk_mt8186_EFUSE_DATA_COUNT},
	[INDEX_MT8188] = {.soc_name = "mt8188",
			  .efuse_data = &(mtk_mt8188_efuse_data_info[0][0]),
			  .name_data = mtk_mt8188_name_data_info,
			  .efuse_segment_count = ARRAY_SIZE(mtk_mt8188_name_data_info),
			  .efuse_data_count = mtk_mt8188_EFUSE_DATA_COUNT},
	[INDEX_MT8195] = {.soc_name = "mt8195",
			  .efuse_data = &(mtk_mt8195_efuse_data_info[0][0]),
			  .name_data = mtk_mt8195_name_data_info,
			  .efuse_segment_count = ARRAY_SIZE(mtk_mt8195_name_data_info),
			  .efuse_data_count = mtk_mt8195_EFUSE_DATA_COUNT},
	[INDEX_MT8192] = {.soc_name = "mt8192",
			  .efuse_data = &(mtk_mt8192_efuse_data_info[0][0]),
			  .name_data = mtk_mt8192_name_data_info,
			  .efuse_segment_count = ARRAY_SIZE(mtk_mt8192_name_data_info),
			  .efuse_data_count = mtk_mt8192_EFUSE_DATA_COUNT},
	[INDEX_MT8183] = {.soc_name = "mt8183",
			  .efuse_data = &(mtk_mt8183_efuse_data_info[0][0]),
			  .name_data = mtk_mt8183_name_data_info,
			  .efuse_segment_count = ARRAY_SIZE(mtk_mt8183_name_data_info),
			  .efuse_data_count = mtk_mt8183_EFUSE_DATA_COUNT},
	[INDEX_MT8173] = {.soc_name = "mt8173",
			  .efuse_data = &(mtk_mt8173_efuse_data_info[0][0]),
			  .name_data = mtk_mt8173_name_data_info,
			  .efuse_segment_count = ARRAY_SIZE(mtk_mt8173_name_data_info),
			  .efuse_data_count = mtk_mt8173_EFUSE_DATA_COUNT},
};
/* end socinfo_data table */

static int mtk_socinfo_create_socinfo_node(struct mtk_socinfo *mtk_socinfop)
{
	struct soc_device_attribute *attrs;
	static char machine[30] = {0};

	attrs = devm_kzalloc(mtk_socinfop->dev, sizeof(*attrs), GFP_KERNEL);
	if (!attrs)
		return -ENOMEM;

	snprintf(machine, 30, "%s (%s)", mtk_socinfop->name_data->marketing_name,
		mtk_socinfop->name_data->soc_name);
	attrs->family = soc_manufacturer;
	attrs->machine = machine;

	soc_dev = soc_device_register(attrs);
	if (IS_ERR(soc_dev)) {
		dev_err(mtk_socinfop->dev, "Cannot create soc node, soc_device_register failed\n");
		return PTR_ERR(soc_dev);
	}

	dev_info(mtk_socinfop->dev, "%s SoC detected.\n", attrs->machine);
	return 0;
}

static int mtk_socinfo_get_socinfo_data(struct mtk_socinfo *mtk_socinfop)
{
	struct socinfo_data *soc_datap = NULL;
	struct efuse_data *soc_efuse_data_infop = NULL;
	struct name_data *soc_name_data_infop = NULL;
	unsigned int soc_efuse_data_count = 0;
	unsigned int soc_segment_count = 0;
	unsigned int i = 0, j = 0, k = 0;
	struct efuse_data *temp_efuse_datap;
	struct nvmem_cell *cell;
	size_t efuse_bytes;
	char *nvmem_cell_name = "";
	u32 *efuse_temp_bufp;
	int match_segment_index = -1;
	bool match_segment = true;

	for (i = 0; i < SOCINFO_DATA_LAST_INDEX; i++) {
		soc_datap = &socinfo_data_table[i];
		soc_efuse_data_infop = soc_datap->efuse_data;
		soc_name_data_infop = soc_datap->name_data;
		soc_efuse_data_count = soc_datap->efuse_data_count;
		soc_segment_count = soc_datap->efuse_segment_count;
		for (j = 0; j < soc_segment_count; j++) {
			match_segment = true;
			for (k = 0; k < soc_efuse_data_count; k++) {
				temp_efuse_datap = soc_efuse_data_infop + (j * soc_efuse_data_count + k);
				nvmem_cell_name = temp_efuse_datap->nvmem_cell_name;
				cell = nvmem_cell_get(mtk_socinfop->dev, nvmem_cell_name);
				if (IS_ERR_OR_NULL(cell)) {
					dev_err(mtk_socinfop->dev, "%s cell not found\n", nvmem_cell_name);
					goto out;
				}
				efuse_temp_bufp = (u32 *)nvmem_cell_read(cell, &efuse_bytes);
				nvmem_cell_put(cell);
				if (*efuse_temp_bufp != temp_efuse_datap->efuse_data) {
					match_segment = false;
					break;
				}
			}
			if (match_segment) {
				match_segment_index = j;
				mtk_socinfop->name_data = (soc_datap->name_data) + j;
			}
		}
	}


out:
	kfree(efuse_temp_bufp);
	return match_segment_index;
}

static const struct of_device_id mtk_socinfo_id_table[] = {
	{ .compatible = "mediatek,socinfo"},
	{ },
};
MODULE_DEVICE_TABLE(of, mtk_socinfo_id_table);

static int mtk_socinfo_probe(struct platform_device *pdev)
{
	struct mtk_socinfo *mtk_socinfop;
	int ret = 0;

	mtk_socinfop = devm_kzalloc(&pdev->dev, sizeof(*mtk_socinfop), GFP_KERNEL);
	if (!mtk_socinfop)
		return -ENOMEM;

	mtk_socinfop->dev = &pdev->dev;

	ret = mtk_socinfo_get_socinfo_data(mtk_socinfop);
	if (ret < 0) {
		dev_err(mtk_socinfop->dev, "Failed to get socinfo data (ret = %d)\n", ret);
		return -EINVAL;
	}

	ret = mtk_socinfo_create_socinfo_node(mtk_socinfop);
	if (ret != 0) {
		dev_err(mtk_socinfop->dev, "Failed to create socinfo node (ret = %d)\n", ret);
		return ret;
	}

	return 0;
}

static int mtk_socinfo_remove(struct platform_device *pdev)
{
	if (soc_dev)
		soc_device_unregister(soc_dev);
	return 0;
}

static struct platform_driver mtk_socinfo = {
	.probe          = mtk_socinfo_probe,
	.remove         = mtk_socinfo_remove,
	.driver         = {
		.name   = "mtk_socinfo",
		.owner  = THIS_MODULE,
		.of_match_table = mtk_socinfo_id_table,
	},
};
module_platform_driver(mtk_socinfo);
MODULE_AUTHOR("William-TW LIN <william-tw.lin@mediatek.com>");
MODULE_DESCRIPTION("Mediatek socinfo driver");
MODULE_LICENSE("GPL");
