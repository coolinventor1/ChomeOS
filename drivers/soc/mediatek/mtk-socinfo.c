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

	dev_info(mtk_socinfop->dev, "%s %s SoC detected.\n", MODULE_NAME, attrs->machine);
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
	bool match_segment = true;
	int match_segment_index = -1;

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
