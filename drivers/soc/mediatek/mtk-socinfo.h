/* SPDX-License-Identifier: GPL-2.0
 *
 * Copyright (c) 2023 MediaTek Inc.
 */

#ifndef __MTK_SOCINFO_H__
#define __MTK_SOCINFO_H__

#define MTK_SOCINFO_ENTRY(_soc_name, _segment_name, _marketing_name, _cell_data1, _cell_data2) {\
	.soc_name = _soc_name,	\
	.segment_name = _segment_name,	\
	.marketing_name = _marketing_name,	\
	.cell_data1 = _cell_data1,	\
	.cell_data2 = _cell_data2,	\
}
#define CELL_NOT_USED 0xFFFFFFFF

struct mtk_socinfo {
	struct device *dev;
	struct name_data *name_data;
	struct socinfo_data *socinfo_data;
};

struct socinfo_data {
	char *soc_name;
	char *segment_name;
	char *marketing_name;
	u32 cell_data1;
	u32 cell_data2;
};

#endif /* __MTK_SOCINFO_H__ */
