#ifndef V4L2_SLICE_INTERFACE_H
#define V4L2_SLICE_INTERFACE_H

#define V4L2_H264_SPS_CONSTRAINT_SET0_FLAG	0x01
#define V4L2_H264_SPS_CONSTRAINT_SET1_FLAG	0x02
#define V4L2_H264_SPS_CONSTRAINT_SET2_FLAG	0x04
#define V4L2_H264_SPS_CONSTRAINT_SET3_FLAG	0x08
#define V4L2_H264_SPS_CONSTRAINT_SET4_FLAG	0x10
#define V4L2_H264_SPS_CONSTRAINT_SET5_FLAG	0x20
#define V4L2_H264_SPS_FLAG_SEPARATE_COLOUR_PLANE		0x01
#define V4L2_H264_SPS_FLAG_QPPRIME_Y_ZERO_TRANSFORM_BYPASS	0x02
#define V4L2_H264_SPS_FLAG_DELTA_PIC_ORDER_ALWAYS_ZERO		0x04
#define V4L2_H264_SPS_FLAG_GAPS_IN_FRAME_NUM_VALUE_ALLOWED	0x08
#define V4L2_H264_SPS_FLAG_FRAME_MBS_ONLY			0x10
#define V4L2_H264_SPS_FLAG_MB_ADAPTIVE_FRAME_FIELD		0x20
#define V4L2_H264_SPS_FLAG_DIRECT_8X8_INFERENCE			0x40
struct v4l2_h264_sps {
	u8 profile_idc;
	u8 constraint_set_flags;
	u8 level_idc;
	u8 seq_parameter_set_id;
	u8 chroma_format_idc;
	u8 bit_depth_luma_minus8;
	u8 bit_depth_chroma_minus8;
	u16 max_frame_num;
	u8 pic_order_cnt_type;
	u16 max_pic_order_cnt;
	s32 offset_for_non_ref_pic;
	s32 offset_for_top_to_bottom_field;
	u8 num_ref_frames_in_pic_order_cnt_cycle;
	s32 offset_for_ref_frame[255];
	u8 max_num_ref_frames;
	u16 pic_width_in_mbs;
	u16 pic_height_in_map_units;
	u8 flags;
};

#define V4L2_H264_PPS_FLAG_ENTROPY_CODING_MODE				0x0001
#define V4L2_H264_PPS_FLAG_BOTTOM_FIELD_PIC_ORDER_IN_FRAME_PRESENT	0x0002
#define V4L2_H264_PPS_FLAG_NUM_SLICE_GROUPS_MINUS_1			0x0004
#define V4L2_H264_PPS_FLAG_WEIGHTED_PRED				0x0008
#define V4L2_H264_PPS_FLAG_DEBLOCKING_FILTER_CONTROL_PRESENT		0x0010
#define V4L2_H264_PPS_FLAG_CONSTRAINED_INTRA_PRED			0x0020
#define V4L2_H264_PPS_FLAG_REDUNDANT_PIC_CNT_PRESENT			0x0040
#define V4L2_H264_PPS_FLAG_TRANSFORM_8X8_MODE				0x0080
#define V4L2_H264_PPS_FLAG_PIC_SCALING_MATRIX_PRESENT			0x0100
struct v4l2_h264_pps {
	u8 pic_parameter_set_id;
	u8 seq_parameter_set_id;
	u8 num_ref_idx_l0_default_active_minus1;
	u8 num_ref_idx_l1_default_active_minus1;
	u8 weighted_bipred_idc;
	s8 pic_init_qp_minus26;
	s8 pic_init_qs_minus26;
	s8 chroma_qp_index_offset;
	s8 second_chroma_qp_index_offset;
	u16 pps_flags;
};

struct v4l2_h264_scaling_matrix {
	u8 scaling_list_4x4[6][16];
	u8 scaling_list_8x8[6][64];
};

struct v4l2_h264_weight_factors {
	s8 luma_weight[32];
	s8 luma_offset[32];
	s8 chroma_weight[32][2];
	s8 chroma_offset[32][2];
};

struct v4l2_h264_pred_weight_table {
	u8 luma_log2_weight_denom;
	u8 chroma_log2_weight_denom;
	struct v4l2_h264_weight_factors weight_factors[2];
};

#define V4L2_SLICE_FLAG_FIELD_PIC		0x01
#define V4L2_SLICE_FLAG_BOTTOM_FIELD		0x02
#define V4L2_SLICE_FLAG_DIRECT_SPATIAL_MV_PRED	0x04
#define V4L2_SLICE_FLAG_SP_FOR_SWITCH		0x08
struct v4l2_h264_slice_param {
	/* Offset in bytes to slice_data() from the beginning of this slice. */
	u32 slice_data_offset;
	/* Offset in bytes to the next slice in plane from the beginning
	 * of this slice, or 0 this is the last slice. */
	u16 first_mb_in_slice;
	u8 slice_type;
	u8 pic_parameter_set_id;
	u8 colour_plane_id;
	u16 frame_num;
	u16 idr_pic_id;
	u16 pic_order_cnt_lsb;
	s32 delta_pic_order_cnt_bottom;
	s32 delta_pic_order_cnt0;
	s32 delta_pic_order_cnt1;
	u8 redundant_pic_cnt;
	
	struct v4l2_h264_pred_weight_table pred_weight_table;
	
	u8 cabac_init_idc;
	s8 slice_qp_delta;
	s8 slice_qs_delta;
	u8 disable_deblocking_filter_idc;
	s8 slice_alpha_c0_offset_div2;
	s8 slice_beta_offset_div2;
	u32 slice_group_change_cycle;
	
	u8 num_ref_idx_l0_active_minus1;
	u8 num_ref_idx_l1_active_minus1;
	/*  Entries on each list are indices
	 *  into v4l2_h264_decode_param.dpb[]. */
	u8 ref_pic_list0[32];
	u8 ref_pic_list1[32];
	
	u8 flags;
};

/* If not set, this entry is unused for reference. */
#define V4L2_H264_DPB_ENTRY_FLAG_ACTIVE		0x01
#define V4L2_H264_DPB_ENTRY_FLAG_LONG_TERM	0x02
struct v4l2_h264_dpb_entry {
	u32 buf_index; /* v4l2_buffer index */
	u16 frame_num;
	u16 pic_num;
	/* Note that field is indicated by v4l2_buffer.field */
	u16 top_field_order_cnt;
	u16 bottom_field_order_cnt;
	u8 flags; /* V4L2_H264_DPB_ENTRY_FLAG_* */
};

struct v4l2_h264_decode_param {
	u32 num_slices;
	u8 idr_pic_flag;
	u8 nal_ref_idc;
	u16 top_field_order_cnt;
	u16 bottom_field_order_cnt;
	struct v4l2_h264_dpb_entry dpb[16];
}; 

#endif  // V4L2_SLICE_INTERFACE_H
