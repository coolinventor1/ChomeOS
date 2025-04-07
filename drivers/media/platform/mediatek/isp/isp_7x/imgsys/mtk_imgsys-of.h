/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2021 MediaTek Inc.
 *
 * Author: Frederic Chen <frederic.chen@mediatek.com>
 *         Holmes Chiou <holmes.chiou@mediatek.com>
 *
 */

#ifndef _MTK_IMGSYS_OF_H_
#define _MTK_IMGSYS_OF_H_

#include <linux/clk.h>
#include "mtk_imgsys-dev.h"
#include "mtk_imgsys-module.h"

/**
 * struct mtk_imgsys_mod_pipe_desc - Description of a module's video node pipeline
 * @vnode_desc: Pointer to an array of video device descriptors for the module.
 * @node_num: Number of video nodes associated with this module.
 */
struct mtk_imgsys_mod_pipe_desc {
	const struct mtk_imgsys_video_device_desc *vnode_desc;
	unsigned int node_num;
};

/**
 * struct cust_data - Custom data structure for image system configuration
 * @clks: Pointer to an array of clock bulk data for the module.
 * @clk_num: Number of clocks associated with this module.
 * @module_pipes: Pointer to an array of module pipeline descriptions.
 * @mod_num: Number of modules in the pipeline.
 * @pipe_settings: Pointer to pipeline settings for the module.
 * @pipe_num: Number of pipeline settings.
 * @imgsys_modules: Pointer to module operations for image system modules.
 * @dump: Function pointer for debug dump routine.
 */
struct cust_data {
	struct clk_bulk_data *clks;
	unsigned int clk_num;
	const struct mtk_imgsys_mod_pipe_desc *module_pipes;
	unsigned int mod_num;
	const struct mtk_imgsys_pipe_desc *pipe_settings;
	unsigned int pipe_num;
	const struct module_ops *imgsys_modules;
	debug_dump dump;
};

/**
 * init_imgsys_pipeline - Initialize the image system pipeline
 * @data: Pointer to the custom data structure containing configuration
 *  information.
 *
 * This function initializes the image system pipeline based on the provided
 * custom data. It sets up the necessary modules, video nodes, and pipeline
 * settings as defined in the cust_data structure.
 */
void init_imgsys_pipeline(const struct cust_data *data);

#endif /* _MTK_IMGSYS_OF_H_ */

