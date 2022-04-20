// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2014 MediaTek Inc.
 */

#include <linux/mfd/syscon.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/regmap.h>
#include <linux/reset-controller.h>
#include <linux/reset/reset-simple.h>
#include <linux/slab.h>

#include "clk-mtk.h"

static inline struct mtk_clk_rst_data *to_rst_data(struct reset_controller_dev *rcdev)
{
	return container_of(rcdev, struct mtk_clk_rst_data, rcdev);
}

static int mtk_reset_update_set_clr(struct reset_controller_dev *rcdev,
				    unsigned long id, bool deassert)
{
	struct mtk_clk_rst_data *data = to_rst_data(rcdev);
	unsigned int deassert_ofs = deassert ? 0x4 : 0;

	return regmap_write(data->regmap,
			    data->desc->reg_ofs + ((id / 32) << 4) + deassert_ofs,
			    BIT(id % 32));
}

static int mtk_reset_assert_set_clr(struct reset_controller_dev *rcdev,
				    unsigned long id)
{
	return mtk_reset_update_set_clr(rcdev, id, false);
}

static int mtk_reset_deassert_set_clr(struct reset_controller_dev *rcdev,
				      unsigned long id)
{
	return mtk_reset_update_set_clr(rcdev, id, true);
}

static int mtk_reset_set_clr(struct reset_controller_dev *rcdev,
			     unsigned long id)
{
	int ret;

	ret = mtk_reset_assert_set_clr(rcdev, id);
	if (ret)
		return ret;
	return mtk_reset_deassert_set_clr(rcdev, id);
}

static const struct reset_control_ops mtk_reset_ops_set_clr = {
	.assert = mtk_reset_assert_set_clr,
	.deassert = mtk_reset_deassert_set_clr,
	.reset = mtk_reset_set_clr,
};

static int reset_xlate(struct reset_controller_dev *rcdev,
		       const struct of_phandle_args *reset_spec)
{
        unsigned int offset, bit;

	if (reset_spec->args_count <= 1)
		return reset_spec->args[0];

        offset = reset_spec->args[0];
        bit = reset_spec->args[1];

        return (offset >> 4) * 32 + bit;
}


static const struct reset_control_ops *rst_op[MTK_RST_MAX] = {
	[MTK_RST_SIMPLE] = &reset_simple_ops,
	[MTK_RST_SET_CLR] = &mtk_reset_ops_set_clr,
};

int mtk_clk_register_rst_ctrl(struct device_node *np,
			      const struct mtk_clk_rst_desc *desc)
{
	struct regmap *regmap;
	struct mtk_clk_rst_data *data;
	int ret;

	if (!desc) {
		pr_err("mtk clock reset desc is NULL\n");
		return -EINVAL;
	}

	if (desc->version >= MTK_RST_MAX) {
		pr_err("Error version number: %d\n", desc->version);
		return -EINVAL;
	}

	regmap = device_node_to_regmap(np);
	if (IS_ERR(regmap)) {
		pr_err("Cannot find regmap for %pOF: %pe\n", np, regmap);
		return -EINVAL;
	}

	data = kzalloc(sizeof(*data), GFP_KERNEL);
	if (!data)
		return -ENOMEM;

	data->desc = desc;
	data->regmap = regmap;
	data->rcdev.owner = THIS_MODULE;
	data->rcdev.nr_resets = desc->reg_num * 32;
	data->rcdev.ops = rst_op[desc->version];
	data->rcdev.of_node = np;

	if (desc->version == MTK_RST_SET_CLR) {
		data->rcdev.of_reset_n_cells = max(desc->reset_n_cells, 1);
		data->rcdev.of_xlate = reset_xlate;
	}

	ret = reset_controller_register(&data->rcdev);
	if (ret) {
		pr_err("could not register reset controller: %d\n", ret);
		kfree(data);
	}

	return ret;
}

int mtk_clk_register_rst_ctrl_with_dev(struct device *dev,
				       const struct mtk_clk_rst_desc *desc)
{
	struct device_node *np = dev->of_node;
	struct regmap *regmap;
	struct mtk_clk_rst_data *data;
	int ret;

	if (!desc) {
		dev_err(dev, "mtk clock reset desc is NULL\n");
		return -EINVAL;
	}

	if (desc->version >= MTK_RST_MAX) {
		dev_err(dev, "Error version number: %d\n", desc->version);
		return -EINVAL;
	}

	regmap = device_node_to_regmap(np);
	if (IS_ERR(regmap)) {
		dev_err(dev, "Cannot find regmap %pe\n", regmap);
		return -EINVAL;
	}

	data = devm_kzalloc(dev, sizeof(*data), GFP_KERNEL);
	if (!data)
		return -ENOMEM;

	data->desc = desc;
	data->regmap = regmap;
	data->rcdev.owner = THIS_MODULE;
	data->rcdev.nr_resets = desc->reg_num * 32;
	data->rcdev.ops = rst_op[desc->version];
	data->rcdev.of_node = np;
	data->rcdev.dev = dev;

	if (desc->version == MTK_RST_SET_CLR) {
		data->rcdev.of_reset_n_cells = max(desc->reset_n_cells, 1);
		data->rcdev.of_xlate = reset_xlate;
	}

	ret = devm_reset_controller_register(dev, &data->rcdev);
	if (ret)
		dev_err(dev, "could not register reset controller: %d\n", ret);

	return ret;
}

MODULE_LICENSE("GPL");
