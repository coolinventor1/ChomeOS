/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Mediatek ISP imgsys formats
 *
 * Copyright (c) 2024 MediaTek Inc.
 */

#ifndef _MTK_IMGSYS_FORMATS_H_
#define _MTK_IMGSYS_FORMATS_H_

/**
 * struct mtk_imgsys_format - Mediatek Image System format description
 * @format: Pixel format identifier (e.g., V4L2_PIX_FMT_*).
 * @num_planes: Number of planes in the image format. For example, 1 for
 * single-plane formats, 2 or 3 for multi-plane formats like YUV420.
 * @buffer_size: Total buffer size in bytes required to store the image data.
 * @pixels_per_group: Number of pixels per group, which s defined as the
 * minimum number of pixels (including padding) necessary in a row when the
 * image has only one column of effective pixels.
 * @bytes_per_group: Array specifying the number of bytes per group for each
 * plane. The array size is 3 to support up to 3 planes.
 * @vertical_sub_sampling: Array specifying the vertical subsampling factor for
 * each plane. The array size is 3 to support up to 3 planes.
 * @ext_data: Additional data or flags related to the image format.
 *
 * This structure is used to describe the format of images processed by the
 * Mediatek Image System. It includes information about the pixel format,
 * number of planes, buffer size, and other relevant details.
 */
struct mtk_imgsys_format {
	u32 format;
	u8 num_planes;
	u32 buffer_size;
	u32 pixels_per_group;
	u32 bytes_per_group[3];
	u32 vertical_sub_sampling[3];
	u32 ext_data;
};

extern const struct mtk_imgsys_format mtk_imgsys_format_nv12;

extern const struct mtk_imgsys_format mtk_imgsys_format_nv21;

extern const struct mtk_imgsys_format mtk_imgsys_format_grey;

extern const struct mtk_imgsys_format mtk_imgsys_format_2p012p;

extern const struct mtk_imgsys_format mtk_imgsys_format_2p010p;

extern const struct mtk_imgsys_format mtk_imgsys_format_y8;

extern const struct mtk_imgsys_format mtk_imgsys_format_y16;

extern const struct mtk_imgsys_format mtk_imgsys_format_y32;

extern const struct mtk_imgsys_format mtk_imgsys_format_warp2p;

extern const struct mtk_imgsys_format mtk_imgsys_format_sgbrg10;

extern const struct mtk_imgsys_format mtk_imgsys_format_srggb10;

extern const struct mtk_imgsys_format mtk_imgsys_format_sgrbg10;

extern const struct mtk_imgsys_format mtk_imgsys_format_aply8;

extern const struct mtk_imgsys_format mtk_imgsys_format_metai;

extern const struct mtk_imgsys_format mtk_imgsys_format_stt;

extern const struct mtk_imgsys_format mtk_imgsys_format_ctrlmeta;

#endif /* _MTK_IMGSYS_FORMATS_H_ */
