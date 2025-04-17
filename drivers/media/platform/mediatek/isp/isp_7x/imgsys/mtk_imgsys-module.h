/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2021 MediaTek Inc.
 *
 * Author: Frederic Chen <frederic.chen@mediatek.com>
 *
 */

#ifndef _MTK_IMGSYS_MODULES_H_
#define _MTK_IMGSYS_MODULES_H_

/**
 * enum mtk_imgsys_module
 *
 * Definition about supported hw modules
 */
enum mtk_imgsys_module {
	IMGSYS_MOD_IMGMAIN = 0, /*pure sw, debug dump usage*/
	IMGSYS_MOD_WPE,
	IMGSYS_MOD_TRAW,
	IMGSYS_MOD_DIP,
	IMGSYS_MOD_PQDIP,
	IMGSYS_MOD_ME,
	IMGSYS_MOD_MAX,
};

struct mtk_imgsys_dev;
struct imgsys_ndd_frm_dump_info;

/**
 * struct module_ops - Operations for a specific module in the MediaTek Image System
 * @module_id: Identifier for the module
 * @init: Function pointer to initialize the module
 * @set: Function pointer to set the module's configuration
 * @dump: Function pointer to dump the module's state
 * @ndddump: Function pointer to perform a dump of the module's frame information
 * @uninit: Function pointer to uninitialize the module
 *
 * This structure defines a set of operations for a specific module within the
 * MediaTek Image System. Each module has an identifier and a set of function
 * pointers for various operations such as initialization, configuration,
 * state dumping, frame information dumping, and uninitialization.
 */
struct module_ops {
	int module_id;
	void (*init)(struct mtk_imgsys_dev *imgsys_dev);
	void (*set)(struct mtk_imgsys_dev *imgsys_dev);
	void (*dump)(struct mtk_imgsys_dev *imgsys_dev, unsigned int engine);
	void (*ndddump)(struct mtk_imgsys_dev *imgsys_dev,
					struct imgsys_ndd_frm_dump_info *frm_dump_info);
	void (*uninit)(struct mtk_imgsys_dev *imgsys_dev);
};
#endif /* _MTK_IMGSYS_MODULES_H_ */
