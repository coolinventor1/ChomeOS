// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2022 MediaTek Inc.
 * Author: Yunfei Dong <yunfei.dong@mediatek.com>
 */

#include <linux/module.h>
#include <linux/slab.h>
#include <media/v4l2-h264.h>
#include <media/v4l2-mem2mem.h>
#include <media/videobuf2-dma-contig.h>
#include <linux/uaccess.h>
#include <linux/iommu.h>

#include "../mtk_vcodec_dec.h"
#include "../../common/mtk_vcodec_intr.h"
#include "../vdec_drv_base.h"
#include "../vdec_drv_if.h"
#include "../vdec_vpu_if.h"
#include "vdec_h264_req_common.h"

bool open_rdma_crc_log;
EXPORT_SYMBOL(open_rdma_crc_log);
module_param(open_rdma_crc_log, bool, 0644);

bool open_replace_buffer;
EXPORT_SYMBOL(open_replace_buffer);
module_param(open_replace_buffer, bool, 0644);

bool open_core_crc_log;
EXPORT_SYMBOL(open_core_crc_log);

module_param(open_core_crc_log, bool, 0644);

bool open_dump_log;
EXPORT_SYMBOL(open_dump_log);
module_param(open_dump_log, bool, 0644);

unsigned int rdma_crc[] = {
0xc2325f3b,0x9e59d4d5,0xe936e37b,0xf9e8f7eb,0x97deb832,0x3b6d448e,0xa0617489,0xf078ab95,
0x456a8804,0x516b9b5a,0x62bb1bba,0x17fcd584,0x46207c0d,0x1c8c6209,0xa528a432,0x24764193,
0x210ad158,0xbd5fc754,0x53dcfaa1,0xf3e38bd2,0x49ff0ded,0x74b62b28,0xc4771aaa,0xf758fe7,
0x280aca38,0xf4c1e91d,0x1b82a8d1,0x350497f6,0xdb8fa2d6,0xe463e20e,0x7c7cdbad,0xe6488110,
0x84152a39,0x6d9d6e60,0xf5572bb2,0xf6428df1,0x81d68a02,0xd2378887,0xe17167b2,0xc97ee3d,
0x6b63865c,0x73b5436b,0xb4c47a76,0xb62743b5,0x58116cc3,0xa7d5844a,0x255dec29,0xd5a21749,
0x2bbe9faa,0xb6595eb0,0xe07e87b2,0xf952f0c7,0xf39fc0bf,0x46aed587,0xf0015d85,0x67cd205a,
0x81c14a4b,0xc5d3155f,0xa90c4bd9,0xafb2e5cb,0x355ade1f,0xbf55d09c,0xf7a926f5,0x9e06d278,
0x1df8f4c7,0x5f37e580,0xe762e3a8,0x243b914d,0x609a8507,0x9150858c,0x3f233b44,0x6405534a,
0x39668284,0x64547a90,0xf8ac9b90,0x5c9fde52,0xc24e9da5,0x2be83641,0x556bbc8,0xc15d3d2e,
0x85d42f67,0xd56fdae4,0xacb18ea0,0xc879d86d,0x86096840,0x8e4ec36e,0x85043cd5,0x96d0f8b1,
0x2f8988df,0x7464997f,0x25677ad9,0x968a1fca,0x92caece9,0xd226153e,0x971f041b,0x97510fac,
0xf2da3f3,0x356b305,0x798ca0ab,0xb048ce86,0x9c84604e,0x5004f86a,0x436dfff2,0x62e29e52,
0xe232c2a2,0x90a9ea79,0x9036cce9,0x8e860c94,0xce13f3d7,0x14eec3ae,0x37bc509a,0x619eda3d,
0xe37db217,0x9e509e4f,0x8dc3fc41,0xee54b75a,0x20774250,0x6e6094e4,0xd37b83f0,0x2dea0bd9,
0x6bb242ba,0x27f3d1af,0x11190157,0x429a9d0a,0x735a804f,0xbe5785ce,0xf325e0f9,0xffca0857,
0x3df36c74,0xa94fe022,0x58164462,0x94fe71ef,0xac389ae9,0xec3d34a6,0xc38a61c5,0xc40063d6,
0x79bc7c84,0xe0fb6053,0x8689ba21,0xa1b7aac9,0x2b67b414,0xab259693,0x9c0e3e45,0xb7dd3cb9,
0x88a6569f,0x26c5bfad,0x48b2dc69,0x61c74390,0xa877da28,0xdd6e56e6,0x26c5b3fb,0x4d660e60,
0x5906c8fe,0xc55596d7,0x9395bf7d,0xaf708c80,0x7b4bf95e,0xb8f30d18,0xa50d5e5a,0xf067d2f7,
0xb0d76621,0xd06121ec,0x294a1ad7,0x521a19ad,0xfd66d0ab,0x2bb2cec3,0x8d5b6f6,0x4a44b8b4,
0xdb96fb7e,0xabeb1a78,0x72153e32,0x63c5e2da,0xa0e5b0f,0x4ed125f1,0xaafddf88,0x476b2e99,
0xd1fc9566,0x948628c8,0xb66b6b01,0xc500ef5b,0x99bbb2ef,0x6db95d97,0x55c5b9f8,0xefbee40c,
0xc8192597,0x9b61f600,0x3e783d1c,0xd12e2db4,0xcd705e86,0x20648474,0x15bfe4eb,0x2468c974,
0x847ba130,0x9ab84a86,0x385e6d2d,0x70d0e3a5,0xa621ec18,0x91123f48,0x223b5857,0x6f345674,
0xf4c706f2,0x4132403,0x7e626e68,0x45666a70,0x1edc3f05,0xe0b6689d,0xccbd6aed,0x20b0ef6b,
0xa993911f,0xa7d8476a,0x35484324,0x62e7baea,0x649c4b5a,0xbf34e920,0x267e95a8,0x1065342b,
0x723c3b9c,0x66a621d7,0xbae841fd,0x5f40add,0xa9a62d5d,0xb7083a59,0xbcbfe9bd,0xaf3dc10c,
0x1b046da1,0x874b650c,0x60fa839c,0xf77c9c75,0xcfc471b7,0xeb490f04,0x450e4235,0x13d565d6,
0xe5c0411c,0x28c4029c,0x62539847,0xde64a08a,0x14744a4a,0xd9f20fa9,0xee17075,0x6171b4de,
0x80f8a3f7,0x8dd1719,0xd87cc8d5,0xfd649f54,0x63b153a,0x5b5d5126,0x2cb86142,0x2d93eae,
0xdebdf224,0x29940bc2,0xcf6dc38e,0x1919d9f3,0xc96a9278,0x66ff158f,0x17c44d01,0x4aa5648a,
0xf718e16e,0x4c4a420e,0xf9f2f248,0x9946bfe8,0x49e76091,0x46d3db93,0x79888aee,0x9f7ec848,
0xc5af31f9,0x6031645c,0xb4886375,0xb0284d65,0x1a63f179,0x8fb9d53c,0x431721e7,0xfcc579ce,
0x6e0cda1,0xe1a484d6,0xba184a5e,0x5d08ad2c,0xd42b5e63,0x74323b0d,0x3616634f,0x500348a4,
0x339ebb5f,0x570083fe,0x2ec75bc6,0x8ff00e96,0x19028022,0x5ca1197,0xb9fab61,0x4f78f39d,
0x6f170e98,0xfd9439f1,0x8f205598,0x5e869ea7,0xc48ad39d,0x5d90a102,0x5150173a,0x2c59776a,
0xebc6127a,0xcfd7d19,0x156432cf,0xac4b7ac1,0x745db500,0xdf77f8be,0xc8488337,0xf3d07a40,
0x82fc14d7,0x970f7fc8,0xa64e7aa7,0x890239bf,0x7225dcb,0xd69e4ef4,0x74897f71,0x6fd20dca,
0x9cf066ee,0x1ca1564b,0x8a9dc9a2,0xd239630d,0x6d61119e,0x7d6a6b5f,0x50e268a4,0x77e20b03,
0xd64a6576,0x99dced22,0x7f307b22,0x9fa38192,0x7ec2d327,0xfed037b3,0x6fbbba78,0x7347723b,
0x5ab280a2,0x98fe735e,0x5be4723d,0xb9c7b7b0,0x5e80038c,0xc96874b4,0x92c0efbd,0xf828873d,
0xfd8ddd50,0x4169c97,0xc9b619ad,0x87954ae4,0xf1ead08b,0x7b8f1ec2,0x3f0f38f4,0x3d510387,
0x1ef70c9d,0xdee1ac99,0xaccc1c55,0xc7479247,0xc309c567,0xd4035f4b,0xa87a9dd4,0xddd24ea5,
0x67bd404,0x134e26ef,0xd3ba5f7a,0x2e620c34,0x4feff5f5,0xc7f216f1,0x1e066182,0xf90fffee,
0x37ec6819,0x9cbeb20e,0xb2700bf7,0xde4a6ca0,0xc9ce7f3,0x74ccf2c7,0x6af039fd,0x672c3abe,
0x45d20564,0xf2ccaacf,0xa65780e6,0xefa30ff9,0x95843f25,0xd1a33210,0xcb8914c,0x3bc60ed3,
0x96500b17,0xe6e9481d,0x76e47f07,0xad817eec,0xd07a6962,0xbcab4efa,0x939ce258,0x91b9225e,
0x9681e4a0,0x2368dde8,0xea98695e,0xc0962ecf,0xf27019cd,0xaaf1e0e7,0x664491ea,0x7fceaa1b,
0x877b587b,0x6ac3f9b1,0xa8ce2d65,0xbfc3d4b8,0x3180f196,0xd61fcce2,0xdd59d6a,0xb4ddd4de};

/**
 * enum vdec_h264_core_dec_err_type  - core decode error type
 *
 * @TRANS_BUFFER_FULL: trans buffer is full
 * @SLICE_HEADER_FULL: slice header buffer is full
 */
enum vdec_h264_core_dec_err_type {
	TRANS_BUFFER_FULL = 1,
	SLICE_HEADER_FULL,
};

/**
 * struct vdec_h264_slice_lat_dec_param  - parameters for decode current frame
 *
 * @sps:		h264 sps syntax parameters
 * @pps:		h264 pps syntax parameters
 * @slice_header:	h264 slice header syntax parameters
 * @scaling_matrix:	h264 scaling list parameters
 * @decode_params:	decoder parameters of each frame used for hardware decode
 * @h264_dpb_info:	dpb reference list
 */
struct vdec_h264_slice_lat_dec_param {
	struct mtk_h264_sps_param sps;
	struct mtk_h264_pps_param pps;
	struct mtk_h264_slice_hd_param slice_header;
	struct slice_api_h264_scaling_matrix scaling_matrix;
	struct slice_api_h264_decode_param decode_params;
	struct mtk_h264_dpb_info h264_dpb_info[V4L2_H264_NUM_DPB_ENTRIES];
};

/**
 * struct vdec_h264_slice_info - decode information
 *
 * @nal_info:		nal info of current picture
 * @timeout:		Decode timeout: 1 timeout, 0 no timeount
 * @bs_buf_size:	bitstream size
 * @bs_buf_addr:	bitstream buffer dma address
 * @y_fb_dma:		Y frame buffer dma address
 * @c_fb_dma:		C frame buffer dma address
 * @vdec_fb_va:	VDEC frame buffer struct virtual address
 * @crc:		Used to check whether hardware's status is right
 */
struct vdec_h264_slice_info {
	u64 wdma_end_addr_offset;
	u16 nal_info;
	u16 timeout;
	u64 vdec_fb_va;
	u32 crc[8];
	u32 rdma_crc[8];
};

/*
 * struct vdec_h264_slice_mem - memory address and size
 */
struct vdec_h264_slice_mem {
	union {
		u64 buf;
		u64 dma_addr;
	};
	union {
		size_t size;
		u64 dma_addr_end;
	};
};

/**
 * struct vdec_h264_slice_fb - frame buffer for decoding
 * @y:  current y buffer address info
 * @c:  current c buffer address info
 */
struct vdec_h264_slice_fb {
	struct vdec_h264_slice_mem y;
	struct vdec_h264_slice_mem c;
};

/**
 * struct vdec_h264_slice_vsi - shared memory for decode information exchange
 *        between SCP and Host.
 *
 * @wdma_err_addr:		wdma error dma address
 * @wdma_start_addr:		wdma start dma address
 * @wdma_end_addr:		wdma end dma address
 * @slice_bc_start_addr:	slice bc start dma address
 * @slice_bc_end_addr:		slice bc end dma address
 * @row_info_start_addr:	row info start dma address
 * @row_info_end_addr:		row info end dma address
 * @trans_start:		trans start dma address
 * @trans_end:			trans end dma address
 * @wdma_end_addr_offset:	wdma end address offset
 *
 * @mv_buf_dma:		HW working motion vector buffer
 *				dma address (AP-W, VPU-R)
 * @dec:			decode information (AP-R, VPU-W)
 * @h264_slice_params:		decode parameters for hw used
 */
struct vdec_h264_slice_vsi {
	/* LAT dec addr */
	struct vdec_h264_slice_mem bs;
	struct vdec_h264_slice_fb fb;

	struct vdec_h264_slice_mem ube;
	struct vdec_h264_slice_mem trans;
	struct vdec_h264_slice_mem row_info;
	struct vdec_h264_slice_mem err_map;
	struct vdec_h264_slice_mem slice_bc;

	struct vdec_h264_slice_mem mv_buf_dma[H264_MAX_MV_NUM];
	struct vdec_h264_slice_info dec;
	struct vdec_h264_slice_lat_dec_param h264_slice_params;
};

/**
 * struct vdec_h264_slice_share_info - shared information used to exchange
 *                                     message between lat and core
 *
 * @sps:		sequence header information from user space
 * @dec_params:	decoder params from user space
 * @h264_slice_params:	decoder params used for hardware
 * @trans_start:	trans start dma address
 * @trans_end:		trans end dma address
 * @nal_info:		nal info of current picture
 */
struct vdec_h264_slice_share_info {
	struct v4l2_ctrl_h264_sps sps;
	struct v4l2_ctrl_h264_decode_params dec_params;
	struct vdec_h264_slice_lat_dec_param h264_slice_params;
	u64 trans_start;
	u64 trans_end;
	u16 nal_info;
};

/**
 * struct vdec_h264_slice_inst - h264 decoder instance
 *
 * @slice_dec_num:	how many picture be decoded
 * @ctx:		point to mtk_vcodec_dec_ctx
 * @pred_buf:		HW working predication buffer
 * @mv_buf:		HW working motion vector buffer
 * @vpu:		VPU instance
 * @vsi:		vsi used for lat
 * @vsi_core:		vsi used for core
 *
 * @vsi_ctx:		Local VSI data for this decoding context
 * @h264_slice_param:	the parameters that hardware use to decode
 *
 * @resolution_changed:resolution changed
 * @realloc_mv_buf:	reallocate mv buffer
 * @cap_num_planes:	number of capture queue plane
 *
 * @dpb:		decoded picture buffer used to store reference
 *			buffer information
 *@is_field_bitstream:	is field bitstream
 */
struct vdec_h264_slice_inst {
	unsigned int slice_dec_num;
	struct mtk_vcodec_dec_ctx *ctx;
	struct mtk_vcodec_mem pred_buf;
	struct mtk_vcodec_mem mv_buf[H264_MAX_MV_NUM];
	struct vdec_vpu_inst vpu;
	struct vdec_h264_slice_vsi *vsi;
	struct vdec_h264_slice_vsi *vsi_core;

	struct vdec_h264_slice_vsi vsi_ctx;
	struct vdec_h264_slice_lat_dec_param h264_slice_param;

	unsigned int resolution_changed;
	unsigned int realloc_mv_buf;
	unsigned int cap_num_planes;

	struct v4l2_h264_dpb_entry dpb[16];
	bool is_field_bitstream;

	struct mtk_vcodec_mem y_mem;
	struct mtk_vcodec_mem c_mem;

	dma_addr_t y_dma;
	dma_addr_t c_dma;

	struct iommu_domain *domain;
};

int mtk_vdec_dump_buffer(unsigned char *buffer, unsigned int size, unsigned char *filename)
{
	struct file *file_path = NULL;
	//mm_segment_t old_fs;
	long long int u4Begin_size = 0;

	file_path = filp_open(filename, O_RDWR | O_CREAT, 0644);
	if (IS_ERR(file_path)) {
		printk("error open file name(%s)\n", filename);
		return 0;
	}

	//old_fs = force_uaccess_begin();
	printk("open file name(%s) sizeof = %d\n", filename, size);
	kernel_write(file_path, buffer, size, &u4Begin_size);

	//force_uaccess_end(old_fs);
	filp_close(file_path, NULL);
	file_path = NULL;
	return 0;
}

static int vdec_h264_slice_fill_decode_parameters(struct vdec_h264_slice_inst *inst,
						  struct vdec_h264_slice_share_info *share_info)
{
	struct vdec_h264_slice_lat_dec_param *slice_param = &inst->vsi->h264_slice_params;
	const struct v4l2_ctrl_h264_decode_params *dec_params;
	const struct v4l2_ctrl_h264_scaling_matrix *src_matrix;
	const struct v4l2_ctrl_h264_sps *sps;
	const struct v4l2_ctrl_h264_pps *pps;

	dec_params =
		mtk_vdec_h264_get_ctrl_ptr(inst->ctx, V4L2_CID_STATELESS_H264_DECODE_PARAMS);
	if (IS_ERR(dec_params))
		return PTR_ERR(dec_params);

	src_matrix =
		mtk_vdec_h264_get_ctrl_ptr(inst->ctx, V4L2_CID_STATELESS_H264_SCALING_MATRIX);
	if (IS_ERR(src_matrix))
		return PTR_ERR(src_matrix);

	sps = mtk_vdec_h264_get_ctrl_ptr(inst->ctx, V4L2_CID_STATELESS_H264_SPS);
	if (IS_ERR(sps))
		return PTR_ERR(sps);

	pps = mtk_vdec_h264_get_ctrl_ptr(inst->ctx, V4L2_CID_STATELESS_H264_PPS);
	if (IS_ERR(pps))
		return PTR_ERR(pps);

	if (dec_params->flags & V4L2_H264_DECODE_PARAM_FLAG_FIELD_PIC) {
		mtk_vdec_err(inst->ctx, "No support for H.264 field decoding.");
		inst->is_field_bitstream = true;
		return -EINVAL;
	}

	mtk_vdec_h264_copy_sps_params(&slice_param->sps, sps);
	mtk_vdec_h264_copy_pps_params(&slice_param->pps, pps);
	mtk_vdec_h264_copy_scaling_matrix(&slice_param->scaling_matrix, src_matrix);

	memcpy(&share_info->sps, sps, sizeof(*sps));
	memcpy(&share_info->dec_params, dec_params, sizeof(*dec_params));

	return 0;
}

static int get_vdec_sig_decode_parameters(struct vdec_h264_slice_inst *inst)
{
	const struct v4l2_ctrl_h264_decode_params *dec_params;
	const struct v4l2_ctrl_h264_sps *sps;
	const struct v4l2_ctrl_h264_pps *pps;
	const struct v4l2_ctrl_h264_scaling_matrix *scaling_matrix;
	struct vdec_h264_slice_lat_dec_param *slice_param = &inst->h264_slice_param;
	struct v4l2_h264_reflist_builder reflist_builder;
	struct v4l2_h264_reference v4l2_p0_reflist[V4L2_H264_REF_LIST_LEN];
	struct v4l2_h264_reference v4l2_b0_reflist[V4L2_H264_REF_LIST_LEN];
	struct v4l2_h264_reference v4l2_b1_reflist[V4L2_H264_REF_LIST_LEN];
	u8 *p0_reflist = slice_param->decode_params.ref_pic_list_p0;
	u8 *b0_reflist = slice_param->decode_params.ref_pic_list_b0;
	u8 *b1_reflist = slice_param->decode_params.ref_pic_list_b1;

	dec_params =
		mtk_vdec_h264_get_ctrl_ptr(inst->ctx, V4L2_CID_STATELESS_H264_DECODE_PARAMS);
	if (IS_ERR(dec_params))
		return PTR_ERR(dec_params);

	sps = mtk_vdec_h264_get_ctrl_ptr(inst->ctx, V4L2_CID_STATELESS_H264_SPS);
	if (IS_ERR(sps))
		return PTR_ERR(sps);

	pps = mtk_vdec_h264_get_ctrl_ptr(inst->ctx, V4L2_CID_STATELESS_H264_PPS);
	if (IS_ERR(pps))
		return PTR_ERR(pps);

	scaling_matrix =
		mtk_vdec_h264_get_ctrl_ptr(inst->ctx, V4L2_CID_STATELESS_H264_SCALING_MATRIX);
	if (IS_ERR(scaling_matrix))
		return PTR_ERR(scaling_matrix);

	mtk_vdec_h264_update_dpb(dec_params, inst->dpb);

	mtk_vdec_h264_copy_sps_params(&slice_param->sps, sps);
	mtk_vdec_h264_copy_pps_params(&slice_param->pps, pps);
	mtk_vdec_h264_copy_scaling_matrix(&slice_param->scaling_matrix, scaling_matrix);

	mtk_vdec_h264_copy_decode_params(&slice_param->decode_params, dec_params, inst->dpb);
	mtk_vdec_h264_fill_dpb_info(inst->ctx, &slice_param->decode_params,
				    slice_param->h264_dpb_info);

	/* Build the reference lists */
	v4l2_h264_init_reflist_builder(&reflist_builder, dec_params, sps, inst->dpb);
	v4l2_h264_build_p_ref_list(&reflist_builder, v4l2_p0_reflist);
	v4l2_h264_build_b_ref_lists(&reflist_builder, v4l2_b0_reflist, v4l2_b1_reflist);

	/* Adapt the built lists to the firmware's expectations */
	mtk_vdec_h264_get_ref_list(p0_reflist, v4l2_p0_reflist, reflist_builder.num_valid);
	mtk_vdec_h264_get_ref_list(b0_reflist, v4l2_b0_reflist, reflist_builder.num_valid);
	mtk_vdec_h264_get_ref_list(b1_reflist, v4l2_b1_reflist, reflist_builder.num_valid);

	memcpy(&inst->vsi_ctx.h264_slice_params, slice_param,
	       sizeof(inst->vsi_ctx.h264_slice_params));

	return 0;
}

static void vdec_h264_slice_fill_decode_reflist(struct vdec_h264_slice_inst *inst,
						struct vdec_h264_slice_lat_dec_param *slice_param,
						struct vdec_h264_slice_share_info *share_info)
{
	struct v4l2_ctrl_h264_decode_params *dec_params = &share_info->dec_params;
	struct v4l2_ctrl_h264_sps *sps = &share_info->sps;
	struct v4l2_h264_reflist_builder reflist_builder;
	struct v4l2_h264_reference v4l2_p0_reflist[V4L2_H264_REF_LIST_LEN];
	struct v4l2_h264_reference v4l2_b0_reflist[V4L2_H264_REF_LIST_LEN];
	struct v4l2_h264_reference v4l2_b1_reflist[V4L2_H264_REF_LIST_LEN];
	u8 *p0_reflist = slice_param->decode_params.ref_pic_list_p0;
	u8 *b0_reflist = slice_param->decode_params.ref_pic_list_b0;
	u8 *b1_reflist = slice_param->decode_params.ref_pic_list_b1;

	mtk_vdec_h264_update_dpb(dec_params, inst->dpb);

	mtk_vdec_h264_copy_decode_params(&slice_param->decode_params, dec_params,
					 inst->dpb);
	mtk_vdec_h264_fill_dpb_info(inst->ctx, &slice_param->decode_params,
				    slice_param->h264_dpb_info);

	mtk_v4l2_vdec_dbg(3, inst->ctx, "cur poc = %d\n", dec_params->bottom_field_order_cnt);
	/* Build the reference lists */
	v4l2_h264_init_reflist_builder(&reflist_builder, dec_params, sps,
				       inst->dpb);
	v4l2_h264_build_p_ref_list(&reflist_builder, v4l2_p0_reflist);
	v4l2_h264_build_b_ref_lists(&reflist_builder, v4l2_b0_reflist, v4l2_b1_reflist);

	/* Adapt the built lists to the firmware's expectations */
	mtk_vdec_h264_get_ref_list(p0_reflist, v4l2_p0_reflist, reflist_builder.num_valid);
	mtk_vdec_h264_get_ref_list(b0_reflist, v4l2_b0_reflist, reflist_builder.num_valid);
	mtk_vdec_h264_get_ref_list(b1_reflist, v4l2_b1_reflist, reflist_builder.num_valid);
}

static int vdec_h264_slice_alloc_mv_buf(struct vdec_h264_slice_inst *inst,
					struct vdec_pic_info *pic)
{
	unsigned int buf_sz = mtk_vdec_h264_get_mv_buf_size(pic->buf_w, pic->buf_h);
	struct mtk_vcodec_mem *mem;
	int i, err;

	mtk_v4l2_vdec_dbg(3, inst->ctx, "size = 0x%x", buf_sz);
	for (i = 0; i < H264_MAX_MV_NUM; i++) {
		mem = &inst->mv_buf[i];
		if (mem->va)
			mtk_vcodec_mem_free(inst->ctx, mem);
		mem->size = buf_sz;
		err = mtk_vcodec_mem_alloc(inst->ctx, mem);
		if (err) {
			mtk_vdec_err(inst->ctx, "failed to allocate mv buf");
			return err;
		}
	}

	return 0;
}

static void vdec_h264_slice_free_mv_buf(struct vdec_h264_slice_inst *inst)
{
	int i;
	struct mtk_vcodec_mem *mem;

	for (i = 0; i < H264_MAX_MV_NUM; i++) {
		mem = &inst->mv_buf[i];
		if (mem->va)
			mtk_vcodec_mem_free(inst->ctx, mem);
	}
}

static void vdec_h264_slice_get_pic_info(struct vdec_h264_slice_inst *inst)
{
	struct mtk_vcodec_dec_ctx *ctx = inst->ctx;
	u32 data[3];

	data[0] = ctx->picinfo.pic_w;
	data[1] = ctx->picinfo.pic_h;
	data[2] = ctx->capture_fourcc;
	vpu_dec_get_param(&inst->vpu, data, 3, GET_PARAM_PIC_INFO);

	ctx->picinfo.buf_w = ALIGN(ctx->picinfo.pic_w, VCODEC_DEC_ALIGNED_64);
	ctx->picinfo.buf_h = ALIGN(ctx->picinfo.pic_h, VCODEC_DEC_ALIGNED_64);
	ctx->picinfo.fb_sz[0] = inst->vpu.fb_sz[0];
	ctx->picinfo.fb_sz[1] = inst->vpu.fb_sz[1];
	inst->cap_num_planes =
		ctx->q_data[MTK_Q_DATA_DST].fmt->num_planes;

	mtk_vdec_debug(ctx, "pic(%d, %d), buf(%d, %d)",
		       ctx->picinfo.pic_w, ctx->picinfo.pic_h,
		       ctx->picinfo.buf_w, ctx->picinfo.buf_h);
	mtk_vdec_debug(ctx, "Y/C(%d, %d)", ctx->picinfo.fb_sz[0],
		       ctx->picinfo.fb_sz[1]);

	if (ctx->last_decoded_picinfo.pic_w != ctx->picinfo.pic_w ||
	    ctx->last_decoded_picinfo.pic_h != ctx->picinfo.pic_h) {
		inst->resolution_changed = true;
		if (ctx->last_decoded_picinfo.buf_w != ctx->picinfo.buf_w ||
		    ctx->last_decoded_picinfo.buf_h != ctx->picinfo.buf_h)
			inst->realloc_mv_buf = true;

		mtk_v4l2_vdec_dbg(1, inst->ctx, "resChg: (%d %d) : old(%d, %d) -> new(%d, %d)",
				  inst->resolution_changed,
				  inst->realloc_mv_buf,
				  ctx->last_decoded_picinfo.pic_w,
				  ctx->last_decoded_picinfo.pic_h,
				  ctx->picinfo.pic_w, ctx->picinfo.pic_h);
	}
}

static void vdec_h264_slice_get_crop_info(struct vdec_h264_slice_inst *inst,
					  struct v4l2_rect *cr)
{
	cr->left = 0;
	cr->top = 0;
	cr->width = inst->ctx->picinfo.pic_w;
	cr->height = inst->ctx->picinfo.pic_h;

	mtk_vdec_debug(inst->ctx, "l=%d, t=%d, w=%d, h=%d",
		       cr->left, cr->top, cr->width, cr->height);
}

static void vdec_h264_slice_setup_lat_buffer(struct vdec_h264_slice_inst *inst,
					     struct mtk_vcodec_mem *bs,
					     struct vdec_lat_buf *lat_buf)
{
	struct mtk_vcodec_mem *mem;
	int i;

	inst->vsi->bs.dma_addr = (u64)bs->dma_addr;
	inst->vsi->bs.size = bs->size;

	for (i = 0; i < H264_MAX_MV_NUM; i++) {
		mem = &inst->mv_buf[i];
		inst->vsi->mv_buf_dma[i].dma_addr = mem->dma_addr;
		inst->vsi->mv_buf_dma[i].size = mem->size;
	}
	inst->vsi->ube.dma_addr = lat_buf->ctx->msg_queue.wdma_addr.dma_addr;
	inst->vsi->ube.size = lat_buf->ctx->msg_queue.wdma_addr.size;

	inst->vsi->row_info.dma_addr = 0;
	inst->vsi->row_info.size = 0;

	inst->vsi->err_map.dma_addr = lat_buf->wdma_err_addr.dma_addr;
	inst->vsi->err_map.size = lat_buf->wdma_err_addr.size;

	inst->vsi->slice_bc.dma_addr = lat_buf->slice_bc_addr.dma_addr;
	inst->vsi->slice_bc.size = lat_buf->slice_bc_addr.size;

	inst->vsi->trans.dma_addr_end = inst->ctx->msg_queue.wdma_rptr_addr;
	inst->vsi->trans.dma_addr = inst->ctx->msg_queue.wdma_wptr_addr;
}

static int vdec_h264_slice_setup_core_buffer(struct vdec_h264_slice_inst *inst,
					     struct vdec_h264_slice_share_info *share_info,
					     struct vdec_lat_buf *lat_buf)
{
	struct mtk_vcodec_mem *mem;
	struct mtk_vcodec_dec_ctx *ctx = inst->ctx;
	struct vb2_v4l2_buffer *vb2_v4l2;
	struct vdec_fb *fb;
	u64 y_fb_dma, c_fb_dma = 0;
	int i;

	fb = ctx->dev->vdec_pdata->get_cap_buffer(ctx);
	if (!fb) {
		mtk_vdec_err(ctx, "fb buffer is NULL");
		return -EBUSY;
	}

	y_fb_dma = (u64)fb->base_y.dma_addr;
	if (!ctx->is_secure_playback) {
		if (ctx->q_data[MTK_Q_DATA_DST].fmt->num_planes == 1)
			c_fb_dma =
				y_fb_dma + inst->ctx->picinfo.buf_w * inst->ctx->picinfo.buf_h;
		else
			c_fb_dma = (u64)fb->base_c.dma_addr;
	}

	mtk_vdec_debug(ctx, "[h264-core] y/c addr = 0x%llx 0x%llx", y_fb_dma, c_fb_dma);
	if (!open_replace_buffer) {
		inst->vsi_core->fb.y.dma_addr = y_fb_dma;;
		inst->vsi_core->fb.c.dma_addr = c_fb_dma;;
	} else {
		inst->vsi_core->fb.y.dma_addr = inst->y_dma;
		inst->vsi_core->fb.c.dma_addr = inst->c_dma;
	}

	inst->vsi_core->fb.y.size = ctx->picinfo.fb_sz[0];
	inst->vsi_core->fb.c.size = ctx->picinfo.fb_sz[1];

	inst->vsi_core->dec.vdec_fb_va = (unsigned long)fb;
	inst->vsi_core->dec.nal_info = share_info->nal_info;

	inst->vsi_core->ube.dma_addr = lat_buf->ctx->msg_queue.wdma_addr.dma_addr;
	inst->vsi_core->ube.size = lat_buf->ctx->msg_queue.wdma_addr.size;

	inst->vsi_core->err_map.dma_addr = lat_buf->wdma_err_addr.dma_addr;
	inst->vsi_core->err_map.size = lat_buf->wdma_err_addr.size;

	inst->vsi_core->slice_bc.dma_addr = lat_buf->slice_bc_addr.dma_addr;
	inst->vsi_core->slice_bc.size = lat_buf->slice_bc_addr.size;

	inst->vsi_core->row_info.dma_addr = 0;
	inst->vsi_core->row_info.size = 0;

	inst->vsi_core->trans.dma_addr = share_info->trans_start;
	inst->vsi_core->trans.dma_addr_end = share_info->trans_end;

	for (i = 0; i < H264_MAX_MV_NUM; i++) {
		mem = &inst->mv_buf[i];
		inst->vsi_core->mv_buf_dma[i].dma_addr = mem->dma_addr;
		inst->vsi_core->mv_buf_dma[i].size = mem->size;
	}

	vb2_v4l2 = v4l2_m2m_next_dst_buf(ctx->m2m_ctx);
	v4l2_m2m_buf_copy_metadata(&lat_buf->ts_info, vb2_v4l2, true);

	return 0;
}

static int vdec_h264_slice_init(struct mtk_vcodec_dec_ctx *ctx)
{
	struct vdec_h264_slice_inst *inst;
	int err, vsi_size;

	inst = kzalloc(sizeof(*inst), GFP_KERNEL);
	if (!inst)
		return -ENOMEM;

	inst->ctx = ctx;

	inst->vpu.id = SCP_IPI_VDEC_LAT;
	inst->vpu.core_id = SCP_IPI_VDEC_CORE;
	inst->vpu.ctx = ctx;
	inst->vpu.codec_type = ctx->current_codec;
	inst->vpu.capture_type = ctx->capture_fourcc;

	err = vpu_dec_init(&inst->vpu);
	if (err) {
		mtk_vdec_err(ctx, "vdec_h264 init err=%d", err);
		goto error_free_inst;
	}

	vsi_size = round_up(sizeof(struct vdec_h264_slice_vsi), VCODEC_DEC_ALIGNED_64);
	inst->vsi = inst->vpu.vsi;
	if (ctx->is_secure_playback)
		inst->vsi_core =
			mtk_vcodec_dec_get_shm_buffer_va(ctx->dev->optee_private, MTK_VDEC_CORE,
							 OPTEE_DATA_INDEX);
	else
		inst->vsi_core =
			(struct vdec_h264_slice_vsi *)(((char *)inst->vpu.vsi) + vsi_size);
	inst->resolution_changed = true;
	inst->realloc_mv_buf = true;

	mtk_vdec_debug(ctx, "lat struct size = %d,%d,%d,%d vsi: %d\n",
		       (int)sizeof(struct mtk_h264_sps_param),
		       (int)sizeof(struct mtk_h264_pps_param),
		       (int)sizeof(struct vdec_h264_slice_lat_dec_param),
		       (int)sizeof(struct mtk_h264_dpb_info),
		       vsi_size);
	mtk_vdec_debug(ctx, "lat H264 instance >> %p, codec_type = 0x%x",
		       inst, inst->vpu.codec_type);

	inst->y_mem.size = 4*1024*1024;
	inst->c_mem.size = 2*1024*1024;

	err = mtk_vcodec_mem_alloc(ctx, &inst->y_mem);
	if (err) {
		mtk_v4l2_vdec_err(ctx, "failed to allocate y buf");
		return -ENOMEM;
	}

	inst->y_dma = inst->y_mem.dma_addr;

	err = mtk_vcodec_mem_alloc(ctx, &inst->c_mem);
	if (err) {
		mtk_v4l2_vdec_err(ctx, "failed to allocate c buf");
		return -ENOMEM;
	}

	inst->domain = iommu_get_domain_for_dev(&inst->ctx->dev->plat_dev->dev);
	if (!inst->domain)
		mtk_v4l2_vdec_err(ctx, "failed to get domain.");

	inst->c_dma = inst->c_mem.dma_addr;

	ctx->drv_handle = inst;
	return 0;

error_free_inst:
	kfree(inst);
	return err;
}

static void vdec_h264_slice_deinit(void *h_vdec)
{
	struct vdec_h264_slice_inst *inst = h_vdec;
	struct mtk_vcodec_mem *mem;

	vpu_dec_deinit(&inst->vpu);
	vdec_h264_slice_free_mv_buf(inst);
	vdec_msg_queue_deinit(&inst->ctx->msg_queue, inst->ctx);

	mem = &inst->y_mem;
	if (mem->va)
		mtk_vcodec_mem_free(inst->ctx, mem);

	mem = &inst->c_mem;
	if (mem->va)
		mtk_vcodec_mem_free(inst->ctx, mem);

	kfree(inst);
}

static int vdec_h264_slice_core_decode(struct vdec_lat_buf *lat_buf)
{
	int err, timeout;
	struct mtk_vcodec_dec_ctx *ctx = lat_buf->ctx;
	struct vdec_h264_slice_inst *inst = ctx->drv_handle;
	struct vdec_h264_slice_share_info *share_info = lat_buf->private_data;
	struct vdec_vpu_inst *vpu = &inst->vpu;
	char file_name[100];
	phys_addr_t pa_y, pa_c;
	int index;
	struct vdec_fb *fb;

	mtk_vdec_debug(ctx, "[h264-core] vdec_h264 core decode");
	memcpy(&inst->vsi_core->h264_slice_params, &share_info->h264_slice_params,
	       sizeof(share_info->h264_slice_params));

	err = vdec_h264_slice_setup_core_buffer(inst, share_info, lat_buf);
	if (err)
		goto vdec_dec_end;

	vdec_h264_slice_fill_decode_reflist(inst, &inst->vsi_core->h264_slice_params,
					    share_info);
	err = vpu_dec_core(vpu);
	if (err) {
		mtk_vdec_err(ctx, "core decode err=%d", err);
		goto vdec_dec_end;
	}

	if (!ctx->is_secure_playback) {
		/* wait decoder done interrupt */
		timeout = mtk_vcodec_wait_for_done_ctx(inst->ctx, MTK_INST_IRQ_RECEIVED,
						       WAIT_INTR_TIMEOUT_MS, MTK_VDEC_CORE);
		if (timeout)
			mtk_vdec_err(ctx, "core decode timeout: pic_%d", ctx->decoded_frame_cnt);
		inst->vsi_core->dec.timeout = !!timeout;

		vpu_dec_core_end(vpu);

		fb = ctx->dev->vdec_pdata->get_cap_buffer(ctx);
		if (open_rdma_crc_log) {
			index = ctx->decoded_frame_cnt;
			if (ctx->decoded_frame_cnt < 50 &&
			    ((rdma_crc[index * 8 + 0] != inst->vsi_core->dec.rdma_crc[0]) ||
			    (rdma_crc[index * 8 + 1] != inst->vsi_core->dec.rdma_crc[1]) ||
			    (rdma_crc[index * 8 + 2] != inst->vsi_core->dec.rdma_crc[2]) ||
			    (rdma_crc[index * 8 + 3] != inst->vsi_core->dec.rdma_crc[3]) ||
			    (rdma_crc[index * 8 + 4] != inst->vsi_core->dec.rdma_crc[4]) ||
			    (rdma_crc[index * 8 + 5] != inst->vsi_core->dec.rdma_crc[5]) ||
			    (rdma_crc[index * 8 + 6] != inst->vsi_core->dec.rdma_crc[6]) ||
			    (rdma_crc[index * 8 + 7] != inst->vsi_core->dec.rdma_crc[7]))) {
				pa_y = iommu_iova_to_phys(inst->domain, fb->base_y.dma_addr);
				pa_c = iommu_iova_to_phys(inst->domain, fb->base_c.dma_addr);

				mtk_vdec_err(ctx, "pic[%d] crc: 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x, 0x%lx 0x%lx => 0x%lx 0x%lx",
					ctx->decoded_frame_cnt,
					inst->vsi_core->dec.rdma_crc[0], inst->vsi_core->dec.rdma_crc[1],
					inst->vsi_core->dec.rdma_crc[2], inst->vsi_core->dec.rdma_crc[3],
					inst->vsi_core->dec.rdma_crc[4], inst->vsi_core->dec.rdma_crc[5],
					inst->vsi_core->dec.rdma_crc[6], inst->vsi_core->dec.rdma_crc[7],
					(unsigned long)fb->base_y.dma_addr, (unsigned long)fb->base_c.dma_addr,
					(unsigned long)pa_y, (unsigned long)pa_c);
			}
		}
	
		if (open_replace_buffer) {
			sprintf(file_name, "/lib/firmware/dump_f_y_%d_0x%lx.bin",
				ctx->decoded_frame_cnt, fb->base_y.size);
			if (open_dump_log)
			mtk_vdec_dump_buffer((unsigned char*)inst->y_mem.va, fb->base_y.size, file_name);

			sprintf(file_name, "/lib/firmware/dump_f_c_%d_0x%lx.bin",
				ctx->decoded_frame_cnt, fb->base_c.size);
			if (open_dump_log)
			mtk_vdec_dump_buffer((unsigned char*)inst->c_mem.va, fb->base_c.size, file_name);

			memcpy((unsigned char*)fb->base_y.va, inst->y_mem.va, (unsigned char*)fb->base_y.size);
			memcpy((unsigned char*)fb->base_c.va, inst->c_mem.va, (unsigned char*)fb->base_c.size);
		}

		if (open_core_crc_log) {
			pa_y = iommu_iova_to_phys(inst->domain, fb->base_y.dma_addr);
			pa_c = iommu_iova_to_phys(inst->domain, fb->base_c.dma_addr);

			mtk_vdec_err(ctx, "pic[%d] crc: 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x, 0x%lx 0x%lx => 0x%lx 0x%lx",
			       ctx->decoded_frame_cnt,
			       inst->vsi_core->dec.rdma_crc[0], inst->vsi_core->dec.rdma_crc[1],
			       inst->vsi_core->dec.rdma_crc[2], inst->vsi_core->dec.rdma_crc[3],
			       inst->vsi_core->dec.rdma_crc[4], inst->vsi_core->dec.rdma_crc[5],
			       inst->vsi_core->dec.rdma_crc[6], inst->vsi_core->dec.rdma_crc[7],
			       (unsigned long)fb->base_y.dma_addr, (unsigned long)fb->base_c.dma_addr,
			       (unsigned long)pa_y, (unsigned long)pa_c);

			/*mtk_vdec_err(ctx, "pic[%d] crc: 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x => 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x => 0x%x 0x%x 0x%x 0x%x",
			       ctx->decoded_frame_cnt,
			       inst->vsi_core->dec.crc[0], inst->vsi_core->dec.crc[1],
			       inst->vsi_core->dec.crc[2], inst->vsi_core->dec.crc[3],
			       inst->vsi_core->dec.crc[4], inst->vsi_core->dec.crc[5],
			       inst->vsi_core->dec.crc[6], inst->vsi_core->dec.crc[7],
			       inst->vsi_core->dec.rdma_crc[0], inst->vsi_core->dec.rdma_crc[1],
			       inst->vsi_core->dec.rdma_crc[2], inst->vsi_core->dec.rdma_crc[3],
			       inst->vsi_core->dec.rdma_crc[4], inst->vsi_core->dec.rdma_crc[5],
			       inst->vsi_core->dec.rdma_crc[6], inst->vsi_core->dec.rdma_crc[7],
				inst->vsi_core->dec.debug[0], inst->vsi_core->dec.debug[1],
			       inst->vsi_core->dec.debug[2], inst->vsi_core->dec.debug[3]);*/

			sprintf(file_name, "/lib/firmware/dump_core_f_y_%d_0x%lx_0x%llx.bin",
				ctx->decoded_frame_cnt, fb->base_y.size, fb->base_y.dma_addr);
			if (open_dump_log)
				mtk_vdec_dump_buffer((unsigned char*)fb->base_y.va, fb->base_y.size, file_name);

			sprintf(file_name, "/lib/firmware/dump_core_f_c_%d_0x%lx_0x%llx.bin",
				ctx->decoded_frame_cnt, fb->base_c.size, fb->base_c.dma_addr);
			if (open_dump_log)
				mtk_vdec_dump_buffer((unsigned char*)fb->base_c.va, fb->base_c.size, file_name);
		}
	}
	mtk_vdec_debug(ctx, "pic[%d] crc: 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x",
		       ctx->decoded_frame_cnt,
		       inst->vsi_core->dec.crc[0], inst->vsi_core->dec.crc[1],
		       inst->vsi_core->dec.crc[2], inst->vsi_core->dec.crc[3],
		       inst->vsi_core->dec.crc[4], inst->vsi_core->dec.crc[5],
		       inst->vsi_core->dec.crc[6], inst->vsi_core->dec.crc[7]);

vdec_dec_end:
	vdec_msg_queue_update_ube_rptr(&lat_buf->ctx->msg_queue, share_info->trans_end);
	ctx->dev->vdec_pdata->cap_to_disp(ctx, !!err, lat_buf->src_buf_req);
	mtk_vdec_debug(ctx, "core decode done err=%d", err);
	ctx->decoded_frame_cnt++;

	if (open_rdma_crc_log && ctx->decoded_frame_cnt == 50)
		ctx->decoded_frame_cnt = 0;

	return 0;
}

static void vdec_h264_insert_startcode(struct mtk_vcodec_dec_dev *vcodec_dev, unsigned char *buf,
				       size_t *bs_size, struct mtk_h264_pps_param *pps)
{
	struct device *dev = &vcodec_dev->plat_dev->dev;

	/* Need to add pending data at the end of bitstream when bs_sz is small than
	 * 20 bytes for cavlc bitstream, or lat will decode fail. This pending data is
	 * useful for mt8192 and mt8195 platform.
	 *
	 * cavlc bitstream when entropy_coding_mode_flag is false.
	 */
	if (pps->entropy_coding_mode_flag || *bs_size > 20 ||
	    !(of_device_is_compatible(dev->of_node, "mediatek,mt8192-vcodec-dec") ||
	    of_device_is_compatible(dev->of_node, "mediatek,mt8195-vcodec-dec")))
		return;

	buf[*bs_size] = 0;
	buf[*bs_size + 1] = 0;
	buf[*bs_size + 2] = 1;
	buf[*bs_size + 3] = 0xff;
	(*bs_size) += 4;
}

static int vdec_h264_slice_lat_decode(void *h_vdec, struct mtk_vcodec_mem *bs,
				      struct vdec_fb *fb, bool *res_chg)
{
	struct vdec_h264_slice_inst *inst = h_vdec;
	struct vdec_vpu_inst *vpu = &inst->vpu;
	struct mtk_video_dec_buf *src_buf_info;
	int err, timeout = 0;
	unsigned int data[2];
	struct vdec_lat_buf *lat_buf;
	struct vdec_h264_slice_share_info *share_info;

	if (vdec_msg_queue_init(&inst->ctx->msg_queue, inst->ctx,
				vdec_h264_slice_core_decode,
				sizeof(*share_info)))
		return -ENOMEM;

	/* bs NULL means flush decoder */
	if (!bs) {
		vdec_msg_queue_wait_lat_buf_full(&inst->ctx->msg_queue);
		return vpu_dec_reset(vpu);
	}

	if (inst->is_field_bitstream)
		return -EINVAL;

	lat_buf = vdec_msg_queue_dqbuf(&inst->ctx->msg_queue.lat_ctx);
	if (!lat_buf) {
		mtk_vdec_debug(inst->ctx, "failed to get lat buffer");
		return -EAGAIN;
	}
	share_info = lat_buf->private_data;
	src_buf_info = container_of(bs, struct mtk_video_dec_buf, bs_buffer);

	lat_buf->src_buf_req = src_buf_info->m2m_buf.vb.vb2_buf.req_obj.req;
	v4l2_m2m_buf_copy_metadata(&src_buf_info->m2m_buf.vb, &lat_buf->ts_info, true);

	err = vdec_h264_slice_fill_decode_parameters(inst, share_info);
	if (err)
		goto err_free_fb_out;

	if (!inst->ctx->is_secure_playback)
		vdec_h264_insert_startcode(inst->ctx->dev, bs->va, &bs->size,
					   &share_info->h264_slice_params.pps);

	*res_chg = inst->resolution_changed;
	if (inst->resolution_changed) {
		mtk_vdec_debug(inst->ctx, "- resolution changed -");
		if (inst->realloc_mv_buf) {
			err = vdec_h264_slice_alloc_mv_buf(inst, &inst->ctx->picinfo);
			inst->realloc_mv_buf = false;
			if (err)
				goto err_free_fb_out;
		}
		inst->resolution_changed = false;
	}

	vdec_h264_slice_setup_lat_buffer(inst, bs, lat_buf);
	mtk_vdec_debug(inst->ctx, "lat:trans(0x%llx 0x%lx) err:0x%llx",
		       inst->vsi->ube.dma_addr, (unsigned long)inst->vsi->ube.size,
		       inst->vsi->err_map.dma_addr);

	mtk_vdec_debug(inst->ctx, "slice(0x%llx 0x%lx) rprt((0x%llx 0x%llx))",
		       inst->vsi->slice_bc.dma_addr, (unsigned long)inst->vsi->slice_bc.size,
		       inst->vsi->trans.dma_addr, inst->vsi->trans.dma_addr_end);
	err = vpu_dec_start(vpu, data, 2);
	if (err) {
		mtk_vdec_debug(inst->ctx, "lat decode err: %d", err);
		goto err_free_fb_out;
	}

	if (inst->ctx->is_secure_playback)
		share_info->trans_end = inst->vsi->dec.wdma_end_addr_offset;
	else
		share_info->trans_end = inst->ctx->msg_queue.wdma_addr.dma_addr +
			inst->vsi->dec.wdma_end_addr_offset;

	share_info->trans_start = inst->ctx->msg_queue.wdma_wptr_addr;
	share_info->nal_info = inst->vsi->dec.nal_info;

	if (IS_VDEC_INNER_RACING(inst->ctx->dev->dec_capability)) {
		memcpy(&share_info->h264_slice_params, &inst->vsi->h264_slice_params,
		       sizeof(share_info->h264_slice_params));
		vdec_msg_queue_qbuf(&inst->ctx->msg_queue.core_ctx, lat_buf);
	}

	if (!inst->ctx->is_secure_playback) {
		/* wait decoder done interrupt */
		timeout = mtk_vcodec_wait_for_done_ctx(inst->ctx, MTK_INST_IRQ_RECEIVED,
						       WAIT_INTR_TIMEOUT_MS, MTK_VDEC_LAT0);
		if (timeout)
			mtk_vdec_err(inst->ctx, "lat decode timeout: pic_%d", inst->slice_dec_num);
		inst->vsi->dec.timeout = !!timeout;

		err = vpu_dec_end(vpu);
	}
	if (err == SLICE_HEADER_FULL || err == TRANS_BUFFER_FULL) {
		if (!IS_VDEC_INNER_RACING(inst->ctx->dev->dec_capability))
			vdec_msg_queue_qbuf(&inst->ctx->msg_queue.lat_ctx, lat_buf);
		inst->slice_dec_num++;
		mtk_vdec_err(inst->ctx, "lat dec fail: pic_%d err:%d", inst->slice_dec_num, err);
		return -EINVAL;
	}

	if (inst->ctx->is_secure_playback)
		share_info->trans_end = inst->vsi->dec.wdma_end_addr_offset;
	else
		share_info->trans_end = inst->ctx->msg_queue.wdma_addr.dma_addr +
			inst->vsi->dec.wdma_end_addr_offset;
	vdec_msg_queue_update_ube_wptr(&lat_buf->ctx->msg_queue, share_info->trans_end);

	if (!IS_VDEC_INNER_RACING(inst->ctx->dev->dec_capability)) {
		memcpy(&share_info->h264_slice_params, &inst->vsi->h264_slice_params,
		       sizeof(share_info->h264_slice_params));
		vdec_msg_queue_qbuf(&inst->ctx->msg_queue.core_ctx, lat_buf);
	}
	mtk_vdec_debug(inst->ctx, "dec num: %d lat crc: 0x%x 0x%x 0x%x", inst->slice_dec_num,
		       inst->vsi->dec.crc[0], inst->vsi->dec.crc[1], inst->vsi->dec.crc[2]);

	inst->slice_dec_num++;
	return 0;
err_free_fb_out:
	vdec_msg_queue_qbuf(&inst->ctx->msg_queue.lat_ctx, lat_buf);
	mtk_vdec_err(inst->ctx, "slice dec number: %d err: %d", inst->slice_dec_num, err);
	return err;
}

static int vdec_h264_slice_single_decode(void *h_vdec, struct mtk_vcodec_mem *bs,
					 struct vdec_fb *unused, bool *res_chg)
{
	struct vdec_h264_slice_inst *inst = h_vdec;
	struct vdec_vpu_inst *vpu = &inst->vpu;
	struct mtk_video_dec_buf *src_buf_info, *dst_buf_info;
	struct vdec_fb *fb;
	unsigned char *buf;
	unsigned int data[2], i;
	u64 y_fb_dma, c_fb_dma;
	struct mtk_vcodec_mem *mem;
	int err, nal_start_idx;

	/* bs NULL means flush decoder */
	if (!bs)
		return vpu_dec_reset(vpu);

	fb = inst->ctx->dev->vdec_pdata->get_cap_buffer(inst->ctx);
	src_buf_info = container_of(bs, struct mtk_video_dec_buf, bs_buffer);
	dst_buf_info = container_of(fb, struct mtk_video_dec_buf, frame_buffer);

	y_fb_dma = fb ? (u64)fb->base_y.dma_addr : 0;
	c_fb_dma = fb ? (u64)fb->base_c.dma_addr : 0;
	mtk_vdec_debug(inst->ctx, "[h264-dec] [%d] y_dma=%llx c_dma=%llx",
		       inst->ctx->decoded_frame_cnt, y_fb_dma, c_fb_dma);

	inst->vsi_ctx.bs.dma_addr = (u64)bs->dma_addr;
	inst->vsi_ctx.bs.size = bs->size;
	inst->vsi_ctx.fb.y.dma_addr = y_fb_dma;
	inst->vsi_ctx.fb.c.dma_addr = c_fb_dma;
	inst->vsi_ctx.dec.vdec_fb_va = (u64)(uintptr_t)fb;

	v4l2_m2m_buf_copy_metadata(&src_buf_info->m2m_buf.vb,
				   &dst_buf_info->m2m_buf.vb, true);
	err = get_vdec_sig_decode_parameters(inst);
	if (err)
		goto err_free_fb_out;

	buf = (unsigned char *)bs->va;
	nal_start_idx = mtk_vdec_h264_find_start_code(buf, bs->size);
	if (nal_start_idx < 0) {
		err = -EINVAL;
		goto err_free_fb_out;
	}
	inst->vsi_ctx.dec.nal_info = buf[nal_start_idx];

	*res_chg = inst->resolution_changed;
	if (inst->resolution_changed) {
		mtk_vdec_debug(inst->ctx, "- resolution changed -");
		if (inst->realloc_mv_buf) {
			err = vdec_h264_slice_alloc_mv_buf(inst, &inst->ctx->picinfo);
			inst->realloc_mv_buf = false;
			if (err)
				goto err_free_fb_out;
		}
		inst->resolution_changed = false;

		for (i = 0; i < H264_MAX_MV_NUM; i++) {
			mem = &inst->mv_buf[i];
			inst->vsi_ctx.mv_buf_dma[i].dma_addr = mem->dma_addr;
		}
	}

	memcpy(inst->vpu.vsi, &inst->vsi_ctx, sizeof(inst->vsi_ctx));
	err = vpu_dec_start(vpu, data, 2);
	if (err)
		goto err_free_fb_out;

	if (!inst->ctx->is_secure_playback) {
		/* wait decoder done interrupt */
		err = mtk_vcodec_wait_for_done_ctx(inst->ctx, MTK_INST_IRQ_RECEIVED,
						   WAIT_INTR_TIMEOUT_MS, MTK_VDEC_CORE);
		if (err)
			mtk_vdec_err(inst->ctx, "decode timeout: pic_%d",
				     inst->ctx->decoded_frame_cnt);

		inst->vsi->dec.timeout = !!err;
		err = vpu_dec_end(vpu);
		if (err)
			goto err_free_fb_out;
	}

	memcpy(&inst->vsi_ctx, inst->vpu.vsi, sizeof(inst->vsi_ctx));
	mtk_vdec_debug(inst->ctx, "pic[%d] crc: 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x",
		       inst->ctx->decoded_frame_cnt,
		       inst->vsi_ctx.dec.crc[0], inst->vsi_ctx.dec.crc[1],
		       inst->vsi_ctx.dec.crc[2], inst->vsi_ctx.dec.crc[3],
		       inst->vsi_ctx.dec.crc[4], inst->vsi_ctx.dec.crc[5],
		       inst->vsi_ctx.dec.crc[6], inst->vsi_ctx.dec.crc[7]);

	inst->ctx->decoded_frame_cnt++;
	return 0;

err_free_fb_out:
	mtk_vdec_err(inst->ctx, "dec frame number: %d err: %d", inst->ctx->decoded_frame_cnt, err);
	return err;
}

static int vdec_h264_slice_decode(void *h_vdec, struct mtk_vcodec_mem *bs,
				  struct vdec_fb *unused, bool *res_chg)
{
	struct vdec_h264_slice_inst *inst = h_vdec;
	int ret;

	if (!h_vdec)
		return -EINVAL;

	if (inst->ctx->dev->vdec_pdata->hw_arch == MTK_VDEC_PURE_SINGLE_CORE)
		ret = vdec_h264_slice_single_decode(h_vdec, bs, unused, res_chg);
	else
		ret = vdec_h264_slice_lat_decode(h_vdec, bs, unused, res_chg);

	return ret;
}

static int vdec_h264_slice_get_param(void *h_vdec, enum vdec_get_param_type type,
				     void *out)
{
	struct vdec_h264_slice_inst *inst = h_vdec;

	switch (type) {
	case GET_PARAM_PIC_INFO:
		vdec_h264_slice_get_pic_info(inst);
		break;
	case GET_PARAM_DPB_SIZE:
		*(unsigned int *)out = 6;
		break;
	case GET_PARAM_CROP_INFO:
		vdec_h264_slice_get_crop_info(inst, out);
		break;
	default:
		mtk_vdec_err(inst->ctx, "invalid get parameter type=%d", type);
		return -EINVAL;
	}
	return 0;
}

const struct vdec_common_if vdec_h264_slice_multi_if = {
	.init		= vdec_h264_slice_init,
	.decode		= vdec_h264_slice_decode,
	.get_param	= vdec_h264_slice_get_param,
	.deinit		= vdec_h264_slice_deinit,
};
