#ifndef _MTK_IMGSYS_FORMATS_H_
#define _MTK_IMGSYS_FORMATS_H_

#include "linux/videodev2.h"
#include "mtk_header_desc.h"
#include <linux/types.h>

struct mtk_imgsys_format {
	u32 format;
	u8 num_planes;
	u32 buffer_size;
	u32 pixels_per_group;
	u32 bits_per_pixel;
	u32 bytes_per_group[3];
	u32 vertical_sub_sampling[3];
};

static struct mtk_imgsys_format mtk_imgsys_format_nv12 = {
	.format = V4L2_PIX_FMT_NV12,
	.num_planes = 2,
	.bits_per_pixel = 12,
	.pixels_per_group = 2,
	.bytes_per_group = {2, 2},
	.vertical_sub_sampling = { 1, 2 },
};

static struct mtk_imgsys_format mtk_imgsys_format_nv21 = {
	.format = V4L2_PIX_FMT_NV21,
	.num_planes = 2,
	.bits_per_pixel = 12,
	.pixels_per_group = 2,
	.bytes_per_group = {2, 2},
	.vertical_sub_sampling = { 1, 2 },
};

static struct mtk_imgsys_format mtk_imgsys_format_grey = {
	.format = V4L2_PIX_FMT_GREY,
	.num_planes = 1,
	.bits_per_pixel = 8,
	.pixels_per_group = 1,
	.bytes_per_group = { 1 },
	.vertical_sub_sampling = { 1 },
};

static struct mtk_imgsys_format mtk_imgsys_format_2p012p = {
	.format = V4L2_PIX_FMT_YUV_2P012P,
	.num_planes = 2,
	.bits_per_pixel = 12,
	.pixels_per_group = 64,
	.bytes_per_group = { 96, 96 },
	.vertical_sub_sampling = { 1, 2 },
};

static struct mtk_imgsys_format mtk_imgsys_format_2p010p = {
	.format = V4L2_PIX_FMT_YUV_2P010P,
	.num_planes = 2,
	.bits_per_pixel = 15,
	.pixels_per_group = 64,
	.bytes_per_group = { 80, 80 },
	.vertical_sub_sampling = { 1, 2 },
};

static struct mtk_imgsys_format mtk_imgsys_format_y8 = {
	.format = V4L2_PIX_FMT_MTISP_Y8,
	.num_planes = 1,
	.bits_per_pixel = 8,
	.pixels_per_group = 1,
	.bytes_per_group = { 1 },
	.vertical_sub_sampling = { 1 },
};

static struct mtk_imgsys_format mtk_imgsys_format_y16 = {
	.format = V4L2_PIX_FMT_MTISP_Y16,
	.num_planes = 1,
	.buffer_size = 0,
	.bits_per_pixel = 16,
	.pixels_per_group = 1,
	.bytes_per_group = { 2 },
	.vertical_sub_sampling = { 1 },
};

static struct mtk_imgsys_format mtk_imgsys_format_y32 = {
	.format = V4L2_PIX_FMT_MTISP_Y32,
	.num_planes = 1,
	.buffer_size = 0,
	.bits_per_pixel = 32,
	.pixels_per_group = 1,
	.bytes_per_group = { 4 },
	.vertical_sub_sampling = { 1 },
};

static struct mtk_imgsys_format mtk_imgsys_format_warp2p = {
	.format = V4L2_PIX_FMT_WARP2P,
	.num_planes = 2,
	.buffer_size = 0,
	.bits_per_pixel = 32,
	.pixels_per_group = 4,
	.bytes_per_group = { 16, 16 },
	.vertical_sub_sampling = { 1, 1 },
};

static struct mtk_imgsys_format mtk_imgsys_format_sgbrg10 = {
	.format = V4L2_PIX_FMT_MTISP_SGBRG10,
	.num_planes = 1,
	.buffer_size = 0,
	.bits_per_pixel = 10,
	.pixels_per_group = 64,
	.bytes_per_group = { 80 },
	.vertical_sub_sampling = { 1 },
};

static struct mtk_imgsys_format mtk_imgsys_format_srggb10 = {
	.format = V4L2_PIX_FMT_MTISP_SRGGB10,
	.num_planes = 1,
	.buffer_size = 0,
	.bits_per_pixel = 10,
	.pixels_per_group = 64,
	.bytes_per_group = { 80 },
	.vertical_sub_sampling = { 1 },
};

static struct mtk_imgsys_format mtk_imgsys_format_sgrbg10 = {
	.format = V4L2_PIX_FMT_MTISP_SGRBG10,
	.num_planes = 1,
	.buffer_size = 0,
	.bits_per_pixel = 10,
	.pixels_per_group = 64,
	.bytes_per_group = { 80 },
	.vertical_sub_sampling = { 1 },
};

static struct mtk_imgsys_format mtk_imgsys_format_metai = {
	.format = V4L2_META_FMT_MTISP_DESC,
	.num_planes = 1,
	.buffer_size = 219352,
};

static struct mtk_imgsys_format mtk_imgsys_format_stt = {
	/* TODO: It should be a different format? */
	.format = V4L2_META_FMT_MTISP_DESC,
	.num_planes = 1,
	.buffer_size = 738624,
};

static struct mtk_imgsys_format mtk_imgsys_format_ctrlmeta = {
	.format = V4L2_META_FMT_MTISP_PARAMS,
	.num_planes = 1,
	.buffer_size = 28672,
};

static struct mtk_imgsys_format mtk_imgsys_format_desc_norm = {
	.format = V4L2_META_FMT_MTISP_DESC_NORM,
	.num_planes = 1,
	.buffer_size = sizeof(struct singlenode_desc_norm),
};

#endif /* _MTK_IMGSYS_FORMATS_H_ */