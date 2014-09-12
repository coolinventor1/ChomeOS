#ifndef _RK_VPU_REG_GEN_H_
#define _RK_VPU_REG_GEN_H_

#include <linux/kernel.h>
#include "rk_vdpu_regs.h"

struct rk_vpu_info_sps {
	uint32_t	profile_idc;
	uint32_t	chroma_format_idc;
	uint32_t	max_frame_num;
	uint32_t	frame_num_len;
	uint32_t	frame_mb_only_flag;
	uint32_t	mb_adaptive_frame_field_flag;
	uint32_t	max_num_ref_frames;
	uint32_t	pic_width_in_mbs;
	uint32_t	pic_height_in_mbs;
	uint32_t	direct_8x8_inference_flag;
};

struct rk_vpu_info_pps {
	uint32_t	entropy_coding_mode_flag;
	uint32_t	num_ref_idx_l0_active;
	uint32_t	num_ref_idx_l1_active;
	uint32_t	weighted_pred_flag;
	uint32_t	weighted_bipred_flag;
	uint32_t	pic_init_qp;
	uint32_t	chroma_qp_index_offset;
	uint32_t	chroma_qp_index_offset2;
	uint32_t	deblocking_filter_control_present_flag;
	uint32_t	constrained_intra_pred_flag;
	uint32_t	redundant_pic_cnt_present_flag;
	uint32_t	transform_8x8_mode_flag;
	uint32_t	scaling_matrix_present_flag;
};

struct rk_vpu_info_scaling {
	uint8_t 	scaling_list_4x4[6][16];	// 8 * 64
	uint8_t 	scaling_list_8x8[6][64];	// 8 * 64
};

// field type
enum DPB_PIC_TYPE {
	PIC_TOP 		= 0,
	PIC_BOT 		= 1,
	PIC_FRAME		= 2,
};

// field status
enum DPB_PIC_STATUS {
	PIC_EMPTY		= 0x0,			// invalid or undecoded status
	PIC_UNUSED		= 0x1,			// valid but unreferenced status
	PIC_SHORT_TERM		= 0x2,			// valid and used as short term referenced
	PIC_LONG_TERM		= 0x3,			// valid and used as long  term referenced
	PIC_NON_EXISTING	= 0x4,			// valid but in frame gap, can not display
};

struct dpb_pic {
	uint32_t		is_field;
	uint32_t		is_displayed;
	enum DPB_PIC_STATUS	status[2];
	int32_t			poc[2];
	int32_t			pic_num;		// short -> no wrap pic_num, long -> long_pic_num
	uint32_t		frame_num;		// raw frame_num from slice header
	uint32_t		addr;
};

struct rk_vpu_info_dpb {
	struct dpb_pic		pics[16];		// must be 16 elements
};

struct rk_vpu_info_slice {
	uint32_t		nal_ref_idc;
	uint32_t		pps_id;
	uint32_t		frame_num;
	uint32_t		field_pic_flag;
	uint32_t		bottom_field_flag;
	int32_t			poc;
	uint32_t		poc_len;
	uint32_t		is_idr;
	uint32_t		idr_pic_id;
	uint32_t		dec_ref_pic_marking_stream_len;
};

struct rk_vpu_info_mem {
	uint8_t*		stream_vir_addr;
	uint32_t		stream_phy_addr;
	uint32_t		stream_len;
	uint32_t		stream_fd;
	uint32_t		start_offset;
	uint32_t		recon_addr; 				// reconstruct picture address
	uint32_t		dir_mv_addr;				// direct mv output address
	uint32_t		*cabac_tab_addr;
};

/*
int32_t rk_vpu_set_sps(struct rk_vpu_info_sps *info, decContainer_t* ctx);
int32_t rk_vpu_set_pps(struct rk_vpu_info_pps *info, decContainer_t* ctx);
int32_t rk_vpu_set_dpb(struct rk_vpu_info_dpb *info, decContainer_t* ctx);
int32_t rk_vpu_set_mem(struct rk_vpu_info_mem *info, decContainer_t* ctx);
int32_t rk_vpu_set_slice(struct rk_vpu_info_slice *info, decContainer_t* ctx);
*/

int32_t rk_vpu_send_info(struct rk_vpu_info_sps *sps, struct rk_vpu_info_pps *pps,
			  struct rk_vpu_info_dpb *dpb, struct rk_vpu_info_mem *mem,
			  struct rk_vpu_info_slice   *slice,
			  struct rk_vpu_info_scaling *scaling,
			  struct rk_vdpu_regs *regs);

//int32_t rk_vpu_check_info(decContainer_t* ctx, uint32_t *test);
//int32_t rk_vpu_regs_gen_test(decContainer_t* ctx);

#endif /* _RK_VPU_REG_GEN_H_ */
