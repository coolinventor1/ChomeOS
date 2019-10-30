/*
* Support for Intel Camera Imaging ISP subsystem.
 * Copyright (c) 2010 - 2016, Intel Corporation.
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 *
 * This program is distributed in the hope it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
*/

#ifndef __IA_CSS_ISYS_SENSOR_INFO_H
#define __IA_CSS_ISYS_SENSOR_INFO_H
/* IPU6 Tab in IPU_MMU_IOMMU_TLB_ZLW.xlsx */
enum ia_css_isys_sensor_info {
	/* VC1 */
	IA_CSS_ISYS_SENSOR_DATA_1 = 1,
	IA_CSS_ISYS_SENSOR_DATA_2 = 2,
	IA_CSS_ISYS_SENSOR_DATA_3 = 3,
	IA_CSS_ISYS_SENSOR_DATA_4 = 4,
	IA_CSS_ISYS_SENSOR_DATA_5 = 5,
	IA_CSS_ISYS_SENSOR_DATA_6 = 6,
	IA_CSS_ISYS_SENSOR_DATA_7 = 7,
	IA_CSS_ISYS_SENSOR_DATA_8 = 8,
	IA_CSS_ISYS_SENSOR_DATA_9 = 9,
	IA_CSS_ISYS_SENSOR_DATA_10 = 10,
	IA_CSS_ISYS_SENSOR_PDAF_1 = 11,
	IA_CSS_ISYS_SENSOR_PDAF_2 = 12,
	/* VC0 */
	IA_CSS_ISYS_SENSOR_METADATA = 13,
	IA_CSS_ISYS_SENSOR_DATA_11 = 14,
	IA_CSS_ISYS_SENSOR_DATA_12 = 15,
	IA_CSS_ISYS_SENSOR_DATA_13 = 16,
	IA_CSS_ISYS_SENSOR_DATA_14 = 17,
	IA_CSS_ISYS_SENSOR_DATA_15 = 18,
	IA_CSS_ISYS_SENSOR_DATA_16 = 19,
	N_IA_CSS_ISYS_SENSOR_INFO,
	IA_CSS_ISYS_VC1_SENSOR_DATA_START = IA_CSS_ISYS_SENSOR_DATA_1,
	IA_CSS_ISYS_VC1_SENSOR_DATA_END = IA_CSS_ISYS_SENSOR_DATA_10,
	IA_CSS_ISYS_VC0_SENSOR_DATA_START = IA_CSS_ISYS_SENSOR_DATA_11,
	IA_CSS_ISYS_VC0_SENSOR_DATA_END = IA_CSS_ISYS_SENSOR_DATA_16,
	IA_CSS_ISYS_VC1_SENSOR_PDAF_START = IA_CSS_ISYS_SENSOR_PDAF_1,
	IA_CSS_ISYS_VC1_SENSOR_PDAF_END = IA_CSS_ISYS_SENSOR_PDAF_2,
};

#endif
