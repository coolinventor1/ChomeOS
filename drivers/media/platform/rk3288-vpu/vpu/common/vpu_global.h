#ifndef _VPU_GLOBAL_
#define _VPU_GLOBAL_

#include <linux/types.h>
#include <linux/time.h>

#include "../../reg_gen/rk_vdpu_regs.h"
#include "../../v4l2_slice_interface.h"


#define DEBUG

#ifdef DEBUG
extern int debug;

#define vpu_debug(level, fmt, args...)				\
	do {							\
		if (debug >= level)				\
			pr_info("%s:%d: " fmt,	                \
				 __func__, __LINE__, ##args);	\
	} while (0)
#else
#define vpu_debug(level, fmt, args...)
#endif

#define vpu_debug_enter()   vpu_debug(0, "enter\n")

#define vpu_debug_enter_t(type)		\
			do { \
				if (type == \
				    V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE) { \
					vpu_debug(0, "enter dst\n"); \
				} else { \
					vpu_debug(0, "enter src\n"); \
				} \
			} while (0)

#define vpu_debug_leave() vpu_debug(0, "leave\n")

#define vpu_err(fmt, args...)				\
		pr_err("%s:%d: " fmt, __func__, __LINE__, ##args)

enum VPU_API_CMD {
	VPU_API_ENC_SETCFG,
	VPU_API_ENC_GETCFG,
	VPU_API_ENC_SETFORMAT,
	VPU_API_ENC_SETIDRFRAME,
	VPU_API_ENABLE_DEINTERLACE,
	VPU_API_SET_VPUMEM_CONTEXT,
	VPU_API_USE_PRESENT_TIME_ORDER,
	VPU_API_DEC_PARSE_HDR,
	VPU_API_STORE_CODEC_PARAM,
	VPU_API_GET_REGS
};

enum VPU_WORK_DONE_TYPE {
	VPU_WORK_DONE_TYPE_FRM_OUT,
	VPU_WORK_DONE_TYPE_PIC_OUT,
	VPU_WORK_DONE_TYPE_INPUT_EX,
	VPU_WORK_DONE_TYPE_HDR_RDY,
	VPU_WORK_DONE_TYPE_STRM_OUT,
	VPU_WORK_DONE_TYPE_REGS
};

enum VPU_WORK_TYPE {
	VIDEO_WORK_TYPE_INVAL = -1,

	VIDEO_WORK_TYPE_H264_DEC,
	VIDEO_WORK_TYPE_VP8_DEC,

	VIDEO_WORK_TYPE_H264_ENC = 20,
	VIDEO_WORK_TYPE_VP8_ENC
};

enum RK_VIDEO_IO_TYPE {
	RK_VIDEO_IO_TYPE_VIRT,
	RK_VIDEO_IO_TYPE_PHYS,
	RK_VIDEO_IO_TYPE_TRAN,
};

struct rk_vpu_addr_pair {
	u32 phy_addr;
	u32 vir_addr;
};

struct rk_video_io {
	union {
		RK_U32 phy_addr;
		RK_U8 *strm;
	} cookie;

	void *priv_trans;

	RK_U32 len;
	RK_U32 time_id;
};

struct vpu_init_work_param_decoder {
	void *priv;
	struct rk_vcodec_ctx *vpu_ctx;	/* out */
};

/** prototype for init_work  */
struct vpu_init_work_param_encoder {
	struct vpu_enc_param *enc_parms;
	RK_U8 *a_out_buffer;
	RK_U32 *a_output_length;
	void *priv;
	struct rk_vcodec_ctx *vpu_ctx;	/* out */
};

/** prototype for operation send_cmd */
struct vpu_api_dec_parse_hdr_in {
	RK_U8 *hdr;
	RK_U32 len;
};

struct vpu_api_dec_parse_hdr_out {
	int width;
	int height;
	int dpb_size;
};

enum vpu_codec_mode {
	RK_VPU_CODEC_NONE = -1,
	RK_VPU_CODEC_H264_DEC,
	RK_VPU_CODEC_VP8_DEC,
	RK_VPU_CODEC_H264_ENC,
	RK_VPU_CODEC_VP8_ENC
};

/**
 * enum vpu_fmt_type - type of the pixelformat
 */
enum vpu_fmt_type {
	VPU_FMT_DEC,
	VPU_FMT_ENC,
	VPU_FMT_RAW,
};

struct vpu_api_store_param {
	enum vpu_codec_mode mode;
	int data_type;
	void *param;
};

/** prototype for operation work_done */
struct vpu_work_done_pic_out {
	struct VPU_FRAME *frm;
	void *priv;
};

struct vpu_work_done_input_ex {
	void *priv;
};

struct vpu_work_done_strm_out {
	RK_U8 *strm;
	RK_U32 len;
	bool key_frame;
	void *priv;
};

struct vpu_work_done_regs {
	struct timeval time_id;
	RK_U32 inbuf_index;
	RK_U32 outbuf_index;
	void *priv;
};

/** prototype for operation send_work */
struct vpu_work_decode {
	/*struct rk_video_io input;*/
	struct vpu_work_done_regs out_info;
	struct rk_vdpu_regs regs;

	void *priv_in;
};

struct vpu_work_encode {
	struct rk_video_io planes[3];
	enum RK_VIDEO_IO_TYPE type;
	void *priv_in;
};

enum vdpu_h264_dec_priv_data_type {
	vdpu_h264_dec_priv_data_type_sps,
	vdpu_h264_dec_priv_data_type_pps,
	vdpu_h264_dec_priv_data_type_scaling_matrix,
	vdpu_h264_dec_priv_data_type_wt_factors,
	vdpu_h264_dec_priv_data_type_pred_wt_tbl,
	vdpu_h264_dec_priv_data_type_slice_param,
	vdpu_h264_dec_priv_data_type_dec_param,
	vdpu_h264_dec_priv_data_type_regs,
	vdpu_h264_dec_priv_data_type_pic_queue,
	vdpu_h264_dec_priv_data_type_strm
};

struct rk_vcodec_ctx {
	bool init;
	struct workqueue_struct *vpu_wq;
	RK_S32 (*work_done)(enum VPU_WORK_DONE_TYPE done_type, void *output);
	RK_U32 session_id;
	void *codec_priv;
	enum vpu_codec_mode type;
	/*struct RkVdpuRegs regs[2];*/
};

struct vpu_ops {
	/** @work_done callback when the work complete */
	int (*init)(enum vpu_codec_mode mode,
			struct rk_vcodec_ctx *vpu_ctx, void *param);

	/** @param_in @param_out prototype can be looked up according to
	 *    @cmd */
	int (*send_cmd)(struct rk_vcodec_ctx *ctx, enum VPU_API_CMD cmd,
			   void *param_in, void *param_out);

	/** @param prototype can be looked up according to @type
	 */
	int (*send_work)(struct rk_vcodec_ctx *ctx, void *param);

	int (*finish_work)(struct rk_vcodec_ctx *ctx);

	int (*deinit)(struct rk_vcodec_ctx *ctx);
};

struct vpu_ops *rk_vpu_get_ops(void);

#endif /*_VPU_GLOBAL_*/
