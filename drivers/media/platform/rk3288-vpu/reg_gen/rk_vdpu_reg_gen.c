#include "rk_vdpu_reg_gen.h"


#define MODE_H264			0
#define SHOW_SPS_INFO			0
#define SHOW_PPS_INFO			0
#define SHOW_DPB_INFO			0
#define SHOW_LIST_INFO			0
#define SHOW_SORT_PROC			0
#define USE_STD_LIST_INIT		1

#if 0
static enum DPB_PIC_STATUS convert_status(dpbPictureStatus_e status)
{
	enum DPB_PIC_STATUS ret = PIC_EMPTY;
	switch (status) {
	case UNUSED : {
		ret = PIC_UNUSED;
	} break;
	case NON_EXISTING : {
		ret = PIC_NON_EXISTING;
	} break;
	case SHORT_TERM : {
		ret = PIC_SHORT_TERM;
	} break;
	case LONG_TERM : {
		ret = PIC_LONG_TERM;
	} break;
	case EMPTY : {
		ret = PIC_EMPTY;
	} break;
	default : {
		ret = PIC_EMPTY;
	} break;
	}
	return ret;
}
#endif

// check for start code is 000 or 001
static uint32_t check_start_code(u8 *str)
{
	if ((str[0] + str[1]) == 0 && str[2] < 2) {
		return 1;
	} else {
		return 0;
	}
}

static uint32_t _check_status_eq(struct dpb_pic *p, enum DPB_PIC_TYPE type, enum DPB_PIC_STATUS status)
{
	uint32_t ret = 0;
	switch (type) {
	case PIC_TOP : {
		ret = (p->status[0] == status);
	} break;
	case PIC_BOT : {
		ret = (p->status[1] == status);
	} break;
	case PIC_FRAME : {
		ret = ((p->status[0] == status) && (p->status[1] == status));
	} break;
	default : {
	} break;
	}
	return ret;
}

static uint32_t _check_status_ne(struct dpb_pic *p, enum DPB_PIC_TYPE type, enum DPB_PIC_STATUS status)
{
	uint32_t ret = 0;
	switch (type) {
	case PIC_TOP : {
		ret = (p->status[0] != status);
	} break;
	case PIC_BOT : {
		ret = (p->status[1] != status);
	} break;
	case PIC_FRAME : {
		ret = ((p->status[0] != status) && (p->status[1] != status));
	} break;
	default : {
	} break;
	}
	return ret;
}

#define PIC_IS_VALID(p, type)		_check_status_ne((p), (enum DPB_PIC_TYPE)(type), PIC_EMPTY)
#define PIC_IS_EXIST(p, type)		(_check_status_ne((p), (enum DPB_PIC_TYPE)(type), PIC_EMPTY) && \
					 _check_status_ne((p), (enum DPB_PIC_TYPE)(type), PIC_NON_EXISTING))
#define PIC_IS_REF(p, type) 		(_check_status_eq((p), (enum DPB_PIC_TYPE)(type), PIC_SHORT_TERM) || \
					 _check_status_eq((p), (enum DPB_PIC_TYPE)(type), PIC_LONG_TERM))
#define PIC_IS_ST_TERM(p, type) 	_check_status_eq((p), (enum DPB_PIC_TYPE)(type), PIC_SHORT_TERM)
#define PIC_IS_LT_TERM(p, type) 	_check_status_eq((p), (enum DPB_PIC_TYPE)(type), PIC_LONG_TERM)

static int32_t pic_get_poc(struct dpb_pic *p, enum DPB_PIC_TYPE type)
{
	int32_t poc = 0;
	switch (type) {
	case PIC_TOP : {
		poc = p->poc[0];
	} break;
	case PIC_BOT : {
		poc = p->poc[1];
	} break;
	case PIC_FRAME : {
		poc = MIN(p->poc[0], p->poc[1]);
	} break;
	default : {
	} break;
	}
	return poc;
}

static struct rk_vpu_info_dpb *dpb_on_sort = NULL;
static int32_t  dpb_curr_poc	= 0;
static uint32_t dpb_size	= 0;

static int pic_sort_frm_by_desc(const void *arg1, const void *arg2)
{
	uint32_t idx1 = *((uint32_t*)arg1);
	uint32_t idx2 = *((uint32_t*)arg2);
	struct dpb_pic *pic1 = &dpb_on_sort->pics[idx1];
	struct dpb_pic *pic2 = &dpb_on_sort->pics[idx2];
	int32_t poc1 = pic_get_poc(pic1, PIC_FRAME);
	int32_t poc2 = pic_get_poc(pic2, PIC_FRAME);
	if (poc1 < poc2)
		return 1;
	if (poc1 > poc2)
		return -1;
	else
		return 0;
}

static int pic_sort_frm_by_asc(const void *arg1, const void *arg2)
{
	uint32_t idx1 = *((uint32_t*)arg1);
	uint32_t idx2 = *((uint32_t*)arg2);
	struct dpb_pic *pic1 = &dpb_on_sort->pics[idx1];
	struct dpb_pic *pic2 = &dpb_on_sort->pics[idx2];
	int32_t poc1 = pic_get_poc(pic1, PIC_FRAME);
	int32_t poc2 = pic_get_poc(pic2, PIC_FRAME);
	if (poc1 < poc2)
		return -1;
	if (poc1 > poc2)
		return 1;
	else
		return 0;
}

static int pic_sort_p_slice_frm(uint32_t idx1, uint32_t idx2)
{
	struct dpb_pic *pic1 = &dpb_on_sort->pics[idx1];
	struct dpb_pic *pic2 = &dpb_on_sort->pics[idx2];
	uint32_t is_vld1 = PIC_IS_VALID(pic1, PIC_FRAME);
	uint32_t is_vld2 = PIC_IS_VALID(pic2, PIC_FRAME);
	uint32_t is_ref1 = PIC_IS_REF(pic1, PIC_FRAME);
	uint32_t is_ref2 = PIC_IS_REF(pic2, PIC_FRAME);
	uint32_t is_st1  = PIC_IS_ST_TERM(pic1, PIC_FRAME);
	uint32_t is_st2  = PIC_IS_ST_TERM(pic2, PIC_FRAME);

#if SHOW_SORT_PROC
	uint32_t is_lt1  = PIC_IS_LT_TERM(pic1, PIC_FRAME);
	uint32_t is_lt2  = PIC_IS_LT_TERM(pic2, PIC_FRAME);
	int32_t poc1	= pic_get_poc(pic1, PIC_FRAME);
	int32_t poc2	= pic_get_poc(pic2, PIC_FRAME);

	ALOGE("P: idx %2d %2d  vld %d %d  ref %d %d  st %d %d  lt %d %d  poc %3d %3d",
		idx1,	 idx2,
		is_vld1, is_vld2, is_ref1, is_ref2,
		is_st1,  is_st2,  is_lt1,  is_lt2,
		poc1, poc2);
#endif

	if (!is_vld1 && !is_vld2)
		return 0;
	else if (is_vld1 && !is_vld2)
		return (-1);
	else if (!is_vld1 && is_vld2)
		return (1);

	/* both are non-reference pictures, check if needed for display */
	if (!is_ref1 && !is_ref2) {
#if 0
		if (pic1->pic_num > pic2->pic_num)
			return (-1);
		else if (pic1->pic_num < pic2->pic_num)
			return (1);
		else
			return (0);
#else
		if		(!pic1->is_displayed &&  pic2->is_displayed)
			return -1;
		else if ( pic1->is_displayed && !pic2->is_displayed)
			return 1;
		else
			return 0;
#endif
	}
	/* only pic 1 needed for reference -> greater */
	else if (!is_ref2) {
		return (-1);
	}
	/* only pic 2 needed for reference -> greater */
	else if (!is_ref1) {
		return (1);
	}
	/* both are short term reference pictures -> check picNum */
	else if (is_st1 && is_st2) {
		if (pic1->pic_num > pic2->pic_num)
			return (-1);
		else if (pic1->pic_num < pic2->pic_num)
			return (1);
		else
			return (0);
	}
	/* only pic 1 is short term -> greater */
	else if (is_st1) {
		return (-1);
	}
	/* only pic 2 is short term -> greater */
	else if (is_st2) {
		return (1);
	}
	/* both are long term reference pictures -> check picNum (contains the
	 * longTermPicNum */
	else {
		if (pic1->pic_num > pic2->pic_num)
			return (1);
		else if (pic1->pic_num < pic2->pic_num)
			return (-1);
		else
			return (0);
	}
}

static int pic_sort_b_slice_frm(uint32_t idx1, uint32_t idx2)
{
	struct dpb_pic *pic1 = &dpb_on_sort->pics[idx1];
	struct dpb_pic *pic2 = &dpb_on_sort->pics[idx2];
	uint32_t is_vld1 = PIC_IS_VALID(pic1, PIC_FRAME);
	uint32_t is_vld2 = PIC_IS_VALID(pic2, PIC_FRAME);
	uint32_t is_ref1 = PIC_IS_REF(pic1, PIC_FRAME);
	uint32_t is_ref2 = PIC_IS_REF(pic2, PIC_FRAME);
	uint32_t is_st1  = PIC_IS_ST_TERM(pic1, PIC_FRAME);
	uint32_t is_st2  = PIC_IS_ST_TERM(pic2, PIC_FRAME);
	int32_t poc1	= pic_get_poc(pic1, PIC_FRAME);
	int32_t poc2	= pic_get_poc(pic2, PIC_FRAME);

#if SHOW_SORT_PROC
	uint32_t is_lt1  = PIC_IS_LT_TERM(pic1, PIC_FRAME);
	uint32_t is_lt2  = PIC_IS_LT_TERM(pic2, PIC_FRAME);
	ALOGE("B: idx %2d %2d  vld %d %d  ref %d %d  st %d %d  lt %d %d  poc %3d %3d",
		idx1,	 idx2,
		is_vld1, is_vld2, is_ref1, is_ref2,
		is_st1,  is_st2,  is_lt1,  is_lt2,
		poc1, poc2);
#endif

	if (!is_vld1 && !is_vld2)
		return 0;
	else if (is_vld1 && !is_vld2)
		return (-1);
	else if (!is_vld1 && is_vld2)
		return (1);

	/* both are non-reference pictures, check if needed for display */
	if (!is_ref1 && !is_ref2) {
#if 0
		if (pic1->pic_num > pic2->pic_num)
			return (-1);
		else if (pic1->pic_num < pic2->pic_num)
			return (1);
		else
			return (0);
#else
		return 0;
#endif
	}
	/* only pic 1 needed for reference -> greater */
	else if (!is_ref2) {
		return (-1);
	}
	/* only pic 2 needed for reference -> greater */
	else if (!is_ref1) {
		return (1);
	}
	/* both are short term reference pictures -> check picNum */
	else if (is_st1 && is_st2) {
		if (poc1 < dpb_curr_poc && poc2 < dpb_curr_poc)
			return (poc1 < poc2 ? 1 : -1);
		else
			return (poc1 < poc2 ? -1 : 1);
	}
	/* only pic 1 is short term -> greater */
	else if (is_st1) {
		return (-1);
	}
	/* only pic 2 is short term -> greater */
	else if (is_st2) {
		return (1);
	}
	/* both are long term reference pictures -> check picNum (contains the
	 * longTermPicNum */
	else {
		if (pic1->pic_num > pic2->pic_num)
			return (1);
		else if (pic1->pic_num < pic2->pic_num)
			return (-1);
		else
			return (0);
	}
}

static int pic_sort_p_slice_field(const void *arg1, const void *arg2)
{
	return 0;
}

static int pic_sort_b_slice_field(const void *arg1, const void *arg2)
{
	return 0;
}

void pic_sort_frm(uint32_t * list, int (*func)(uint32_t, uint32_t))
{
	uint32_t i, j;
	uint32_t step;
	uint32_t tmp;
	uint32_t num = dpb_size + 1;
	//ALOGE("pic_sort_frm dpb size %d", num);
#if USE_STD_LIST_INIT
	step = 7;

	while(step) {
		for(i = step; i < num; i++) {
			tmp = list[i];
			j = i;
			while (j >= step && (func(list[j - step], tmp) > 0)) {
				//ALOGE("pic_sort_frm swap %2d %2d", j, j - step);
				list[j] = list[j - step];
				j -= step;
			}
			list[j] = tmp;
		}
		step >>= 1;
	}
#else
	uint32_t changed = 0;
	do {
		changed = 0;
		for (i = 1; i < num; i++) {
			int cmp = func(list[i-1], list[i]);
			if (cmp > 0) {
				tmp = list[i-1];
				list[i-1] = list[i];
				list[i] = tmp;
				changed = 1;
			}
		}
	} while (changed);
#endif
}


const enum HWIF_VDPU_E regs_list0[16] = {
	HWIF_BINIT_RLIST_F0, HWIF_BINIT_RLIST_F1, HWIF_BINIT_RLIST_F2,
	HWIF_BINIT_RLIST_F3, HWIF_BINIT_RLIST_F4, HWIF_BINIT_RLIST_F5,
	HWIF_BINIT_RLIST_F6, HWIF_BINIT_RLIST_F7, HWIF_BINIT_RLIST_F8,
	HWIF_BINIT_RLIST_F9, HWIF_BINIT_RLIST_F10, HWIF_BINIT_RLIST_F11,
	HWIF_BINIT_RLIST_F12, HWIF_BINIT_RLIST_F13, HWIF_BINIT_RLIST_F14,
	HWIF_BINIT_RLIST_F15
};

const enum HWIF_VDPU_E regs_list1[16] = {
	HWIF_BINIT_RLIST_B0, HWIF_BINIT_RLIST_B1, HWIF_BINIT_RLIST_B2,
	HWIF_BINIT_RLIST_B3, HWIF_BINIT_RLIST_B4, HWIF_BINIT_RLIST_B5,
	HWIF_BINIT_RLIST_B6, HWIF_BINIT_RLIST_B7, HWIF_BINIT_RLIST_B8,
	HWIF_BINIT_RLIST_B9, HWIF_BINIT_RLIST_B10, HWIF_BINIT_RLIST_B11,
	HWIF_BINIT_RLIST_B12, HWIF_BINIT_RLIST_B13, HWIF_BINIT_RLIST_B14,
	HWIF_BINIT_RLIST_B15
};

const enum HWIF_VDPU_E regs_listP[16] = {
	HWIF_PINIT_RLIST_F0, HWIF_PINIT_RLIST_F1, HWIF_PINIT_RLIST_F2,
	HWIF_PINIT_RLIST_F3, HWIF_PINIT_RLIST_F4, HWIF_PINIT_RLIST_F5,
	HWIF_PINIT_RLIST_F6, HWIF_PINIT_RLIST_F7, HWIF_PINIT_RLIST_F8,
	HWIF_PINIT_RLIST_F9, HWIF_PINIT_RLIST_F10, HWIF_PINIT_RLIST_F11,
	HWIF_PINIT_RLIST_F12, HWIF_PINIT_RLIST_F13, HWIF_PINIT_RLIST_F14,
	HWIF_PINIT_RLIST_F15
};

static void pic_frame_list_init(struct rk_vdpu_regs *reg, struct rk_vpu_info_dpb *dpb, int32_t curr_poc)
{
	// list index to dpb index map
	uint32_t dpb_idx = 0, i, pic_vld_num = 0;
	uint32_t pic_st[16], pic_st_num = 0;
	uint32_t pic_lt[16], pic_lt_num = 0;
	uint32_t list0[16], list1[16], listP[16];
	uint32_t st_neg_num = 0;
	uint32_t st_pos_num = 0;
	struct dpb_pic *pic = &dpb->pics[0];

	// init status
	dpb_on_sort 	= dpb;
	dpb_curr_poc	= curr_poc;
	for (i = 0; i < 16; i++) {
		pic_st[i] = pic_lt[i] = i;
		list0[i]  = list1[i]  = listP[i] = i;
	}

	// get total valid frames
	for (dpb_idx = 0; dpb_idx < 16; dpb_idx++) {
		if (PIC_IS_VALID(&pic[dpb_idx], PIC_FRAME)) {
			pic_vld_num++;
		}
	}

	// get all short term reference frames
	for (dpb_idx = 0; dpb_idx < 16; dpb_idx++) {
		if (PIC_IS_ST_TERM(&pic[dpb_idx], PIC_FRAME)) {
#if SHOW_SORT_PROC
			ALOGE("st list idx %2d: %2d", pic_st_num, dpb_idx);
#endif
			pic_st[pic_st_num]	= dpb_idx;
			pic_st_num++;
		}
	}

	// get all long term reference frame
	for (dpb_idx = 0; dpb_idx < 16; dpb_idx++) {
		if (PIC_IS_LT_TERM(&pic[dpb_idx], PIC_FRAME)) {
#if SHOW_SORT_PROC
			ALOGE("lt list idx %2d: %2d", pic_st_num, dpb_idx);
#endif
			pic_lt[pic_lt_num] = dpb_idx;
			pic_lt_num++;
		}
	}

	for (i = 0; i < pic_st_num; i++) {
		int32_t ref_poc = pic_get_poc(&pic[pic_st[i]], PIC_FRAME);
		if (ref_poc < curr_poc) {
			st_neg_num++;
		}
	}
	st_pos_num = pic_st_num - st_neg_num;

#if USE_STD_LIST_INIT
	// P slice
	pic_sort_frm(listP, pic_sort_p_slice_frm);
	//qsort((void *)listP, 16, sizeof(uint32_t), pic_sort_p_slice_frame);

	// B slice
	pic_sort_frm(list0, pic_sort_b_slice_frm);
	//qsort((void *)list0, 16, sizeof(uint32_t), pic_sort_b_slice_frame);
	// get list1
	// revert st order and copy list0 to list1
	for (i = 0; i < st_pos_num; i++) {
		list1[i] = list0[st_neg_num + i];
	}
	for (i = 0; i < st_neg_num; i++) {
		list1[st_pos_num + i] = list0[i];
	}
	for (i = pic_st_num; i < 16; i++) {
		list1[i] = list0[i];
	}

#else
	// sort short term frames by poc desending order
	qsort((void *)pic_st, pic_st_num, sizeof(uint32_t), pic_sort_frm_by_desc);

	// sort long term frames by long term index desending order
	qsort((void *)pic_lt, pic_lt_num, sizeof(uint32_t), pic_sort_frm_by_asc);

	// P slice
	// list0 = st_des + lt_asc
	// add short term first
	for (i = 0; i < pic_st_num; i++) {
		listP[i] = pic_st[i];
	}
	// then add long term
	for (i = 0; i < pic_lt_num; i++) {
		listP[i+pic_st_num] = pic_lt[i];
	}

	// B slice
	// list0 = st_neg_des + st_pos_asc + lt_asc
	// list1 = st_pos_asc + st_neg_des + lt_asc
	// copy all short term frame to list1
	// add negtive poc in list0
	for (i = 0; i < pic_st_num; i++) {
		list0[i] = pic_st[i];
	}
	// then add long term
	for (i = 0; i < pic_lt_num; i++) {
		list0[pic_st_num + i] = pic_lt[i];
	}
	// reorder the st_pos pics
	qsort(&list0[st_neg_num], st_pos_num, sizeof(uint32_t), pic_sort_frm_by_asc);

	// revert st order and copy list0 to list1
	for (i = 0; i < st_pos_num; i++) {
		list1[i] = list0[st_neg_num + i];
	}
	for (i = 0; i < st_neg_num; i++) {
		list1[st_pos_num + i] = list0[i];
	}
	for (i = 0; i < pic_lt_num; i++) {
		list1[pic_st_num + i] = pic_lt[i];
	}
#endif

	// check list0 and list1 identical.
	// NOTE: in frame case list0 size equal to list1 size but in field case it is not.
	if (pic_st_num + pic_lt_num > 1) {
		uint32_t diff = 0;
		for (i = 0; i < pic_st_num + pic_lt_num; i++) {
			if (list0[i] != list1[i]) {
				diff = 1;
				break;
			}
		}

		if (!diff) {
			// if list0 and list1 are the same swap list1[0] and list1[1]
			uint32_t tmp = list1[0];
			list1[0] = list1[1];
			list1[1] = tmp;
		}
	}

	// write to hw regs
	for (i = 0; i < 16; i++) {
		rk_vdpu_regs_write(reg, regs_listP[i], listP[i]);
		rk_vdpu_regs_write(reg, regs_list0[i], list0[i]);
		rk_vdpu_regs_write(reg, regs_list1[i], list1[i]);
	}

#if SHOW_LIST_INFO
	ALOGE("regs list info:");
	ALOGE("list0: %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d",
		list0[0], list0[1], list0[ 2], list0[ 3], list0[ 4], list0[ 5], list0[ 6], list0[ 7],
		list0[8], list0[9], list0[10], list0[11], list0[12], list0[13], list0[14], list0[15]);
	ALOGE("list1: %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d",
		list1[0], list1[1], list1[ 2], list1[ 3], list1[ 4], list1[ 5], list1[ 6], list1[ 7],
		list1[8], list1[9], list1[10], list1[11], list1[12], list1[13], list1[14], list1[15]);
	ALOGE("listP: %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d",
		listP[0], listP[1], listP[ 2], listP[ 3], listP[ 4], listP[ 5], listP[ 6], listP[ 7],
		listP[8], listP[9], listP[10], listP[11], listP[12], listP[13], listP[14], listP[15]);
#endif
}

static void pic_field_list_init(struct rk_vdpu_regs *reg, struct rk_vpu_info_dpb *dpb, int32_t curr_poc)
{
	// list index to dpb index map
	uint32_t dpb_idx = 0, i, pic_vld_num = 0;
	uint32_t pic_st[16], pic_st_num = 0, st_neg_num = 0, st_pos_num = 0;
	uint32_t pic_lt[16], pic_lt_num = 0;
	uint32_t list0[16], list1[16], listP[16];
	struct dpb_pic *pic = &dpb->pics[0];

	// init status
	dpb_on_sort 	= dpb;
	dpb_curr_poc	= curr_poc;
	for (i = 0; i < 16; i++) {
		pic_st[i] = pic_lt[i] = i;
		list0[i]  = list1[i]  = listP[i] = i;
	}

	// get total valid frames
	for (dpb_idx = 0; dpb_idx < 16; dpb_idx++) {
		if (PIC_IS_VALID(&pic[dpb_idx], PIC_FRAME)) {
			pic_vld_num++;
		}
	}

	// get all short term reference frames
	for (dpb_idx = 0; dpb_idx < 16; dpb_idx++) {
		if (PIC_IS_ST_TERM(&pic[dpb_idx], PIC_FRAME)) {
#if SHOW_SORT_PROC
			ALOGE("st list idx %2d: %2d", pic_st_num, dpb_idx);
#endif
			pic_st[pic_st_num]	= dpb_idx;
			pic_st_num++;

			int32_t ref_poc = pic_get_poc(&pic[pic_st[i]], PIC_FRAME);
			if (ref_poc < curr_poc) {
				st_neg_num++;
			} else {
				st_pos_num++;
			}
		}
	}

	// get all long term reference frame
	for (dpb_idx = 0; dpb_idx < 16; dpb_idx++) {
		if (PIC_IS_LT_TERM(&pic[dpb_idx], PIC_FRAME)) {
#if SHOW_SORT_PROC
			ALOGE("lt list idx %2d: %2d", pic_st_num, dpb_idx);
#endif
			pic_lt[pic_lt_num] = dpb_idx;
			pic_lt_num++;
		}
	}

#if USE_STD_LIST_INIT
	// P slice
	pic_sort_frm(listP, pic_sort_p_slice_frm);
	//qsort((void *)listP, 16, sizeof(uint32_t), pic_sort_p_slice_frame);

	// B slice
	pic_sort_frm(list0, pic_sort_b_slice_frm);
	//qsort((void *)list0, 16, sizeof(uint32_t), pic_sort_b_slice_frame);
	// get list1
	// revert st order and copy list0 to list1
	for (i = 0; i < st_pos_num; i++) {
		list1[i] = list0[st_neg_num + i];
	}
	for (i = 0; i < st_neg_num; i++) {
		list1[st_pos_num + i] = list0[i];
	}
	for (i = pic_st_num; i < 16; i++) {
		list1[i] = list0[i];
	}

#else
	// sort short term frames by poc desending order
	qsort((void *)pic_st, pic_st_num, sizeof(uint32_t), pic_sort_frm_by_desc);

	// sort long term frames by long term index desending order
	qsort((void *)pic_lt, pic_lt_num, sizeof(uint32_t), pic_sort_frm_by_asc);

	// P slice
	// list0 = st_des + lt_asc
	// add short term first
	for (i = 0; i < pic_st_num; i++) {
		listP[i] = pic_st[i];
	}
	// then add long term
	for (i = 0; i < pic_lt_num; i++) {
		listP[i+pic_st_num] = pic_lt[i];
	}

	// B slice
	// list0 = st_neg_des + st_pos_asc + lt_asc
	// list1 = st_pos_asc + st_neg_des + lt_asc
	// copy all short term frame to list1
	// add negtive poc in list0
	for (i = 0; i < pic_st_num; i++) {
		list0[i] = pic_st[i];
	}
	// then add long term
	for (i = 0; i < pic_lt_num; i++) {
		list0[pic_st_num + i] = pic_lt[i];
	}
	// reorder the st_pos pics
	qsort(&list0[st_neg_num], st_pos_num, sizeof(uint32_t), pic_sort_frm_by_asc);

	// revert st order and copy list0 to list1
	for (i = 0; i < st_pos_num; i++) {
		list1[i] = list0[st_neg_num + i];
	}
	for (i = 0; i < st_neg_num; i++) {
		list1[st_pos_num + i] = list0[i];
	}
	for (i = 0; i < pic_lt_num; i++) {
		list1[pic_st_num + i] = pic_lt[i];
	}
#endif

	// check list0 and list1 identical.
	// NOTE: in frame case list0 size equal to list1 size but in field case it is not.
	if (pic_st_num + pic_lt_num > 1) {
		uint32_t diff = 0;
		for (i = 0; i < pic_st_num + pic_lt_num; i++) {
			if (list0[i] != list1[i]) {
				diff = 1;
				break;
			}
		}

		if (!diff) {
			// if list0 and list1 are the same swap list1[0] and list1[1]
			uint32_t tmp = list1[0];
			list1[0] = list1[1];
			list1[1] = tmp;
		}
	}

	// write to hw regs
	for (i = 0; i < 16; i++) {
		rk_vdpu_regs_write(reg, regs_listP[i], listP[i]);
		rk_vdpu_regs_write(reg, regs_list0[i], list0[i]);
		rk_vdpu_regs_write(reg, regs_list1[i], list1[i]);
	}

#if SHOW_LIST_INFO
	ALOGE("regs list info:");
	ALOGE("list0: %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d",
		list0[0], list0[1], list0[ 2], list0[ 3], list0[ 4], list0[ 5], list0[ 6], list0[ 7],
		list0[8], list0[9], list0[10], list0[11], list0[12], list0[13], list0[14], list0[15]);
	ALOGE("list1: %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d",
		list1[0], list1[1], list1[ 2], list1[ 3], list1[ 4], list1[ 5], list1[ 6], list1[ 7],
		list1[8], list1[9], list1[10], list1[11], list1[12], list1[13], list1[14], list1[15]);
	ALOGE("listP: %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d %.2d",
		listP[0], listP[1], listP[ 2], listP[ 3], listP[ 4], listP[ 5], listP[ 6], listP[ 7],
		listP[8], listP[9], listP[10], listP[11], listP[12], listP[13], listP[14], listP[15]);
#endif
}

const enum HWIF_VDPU_E regs_ref_base[16] = {
	HWIF_REFER0_BASE, HWIF_REFER1_BASE, HWIF_REFER2_BASE,
	HWIF_REFER3_BASE, HWIF_REFER4_BASE, HWIF_REFER5_BASE,
	HWIF_REFER6_BASE, HWIF_REFER7_BASE, HWIF_REFER8_BASE,
	HWIF_REFER9_BASE, HWIF_REFER10_BASE, HWIF_REFER11_BASE,
	HWIF_REFER12_BASE, HWIF_REFER13_BASE, HWIF_REFER14_BASE,
	HWIF_REFER15_BASE
};

const enum HWIF_VDPU_E regs_pic_num[16] = {
	HWIF_REFER0_NBR, HWIF_REFER1_NBR, HWIF_REFER2_NBR,
	HWIF_REFER3_NBR, HWIF_REFER4_NBR, HWIF_REFER5_NBR,
	HWIF_REFER6_NBR, HWIF_REFER7_NBR, HWIF_REFER8_NBR,
	HWIF_REFER9_NBR, HWIF_REFER10_NBR, HWIF_REFER11_NBR,
	HWIF_REFER12_NBR, HWIF_REFER13_NBR, HWIF_REFER14_NBR,
	HWIF_REFER15_NBR
};

int32_t rk_vpu_h264d_reg_gen(struct rk_vdpu_h264d_hw_ctx *ctx)
{
	// input
	struct rk_vpu_info_sps *sps = ctx->sps;
	struct rk_vpu_info_pps *pps = ctx->pps;
	struct rk_vpu_info_dpb *dpb = ctx->dpb;
	struct rk_vpu_info_mem *mem = ctx->mem;
	struct rk_vpu_info_slice *slice = ctx->slice;
	struct rk_vpu_info_scaling *scaling = ctx->scaling;
	// output
	struct rk_vdpu_regs *regs = ctx->regs;

	uint32_t i;
	uint32_t need_mvs	= 0;
	uint32_t mono_chrome	= 0;

	// hardware basic info init
	rk_vdpu_regs_write(regs, HWIF_DEC_OUT_ENDIAN, 		1);	/*DEC_X170_LITTLE_ENDIAN*/
	rk_vdpu_regs_write(regs, HWIF_DEC_IN_ENDIAN,		0);	/*DEC_X170_BIG_ENDIAN*/
	rk_vdpu_regs_write(regs, HWIF_DEC_STRENDIAN_E,		1);	/*DEC_X170_LITTLE_ENDIAN*/
	rk_vdpu_regs_write(regs, HWIF_DEC_OUT_TILED_E,		0);	/*DEC_X170_OUTPUT_FORMAT_RASTER_SCAN*/
	rk_vdpu_regs_write(regs, HWIF_DEC_MAX_BURST,		16);	/*DEC_X170_BUS_BURST_LENGTH_16*/
	rk_vdpu_regs_write(regs, HWIF_DEC_SCMD_DIS,		0);	/*DEC_X170_SCMD_DISABLE*/
	rk_vdpu_regs_write(regs, HWIF_DEC_ADV_PRE_DIS,		0);
	rk_vdpu_regs_write(regs, HWIF_APF_THRESHOLD,		8);

	rk_vdpu_regs_write(regs, HWIF_DEC_LATENCY,		0);
	rk_vdpu_regs_write(regs, HWIF_DEC_DATA_DISC_E,		0);
	rk_vdpu_regs_write(regs, HWIF_DEC_OUTSWAP32_E,		1);
	rk_vdpu_regs_write(regs, HWIF_DEC_INSWAP32_E,		1);
	rk_vdpu_regs_write(regs, HWIF_DEC_STRSWAP32_E,		1);
	rk_vdpu_regs_write(regs, HWIF_DEC_TIMEOUT_E,		1);
	rk_vdpu_regs_write(regs, HWIF_DEC_CLK_GATE_E,		1);
	rk_vdpu_regs_write(regs, HWIF_DEC_IRQ_DIS,		0);
	rk_vdpu_regs_write(regs, HWIF_DEC_E,			1);

	rk_vdpu_regs_write(regs, HWIF_DEC_OUT_DIS,		0);
	rk_vdpu_regs_write(regs, HWIF_CH_8PIX_ILEAV_E,		0);
	rk_vdpu_regs_write(regs, HWIF_DEC_IRQ_STAT,		0);
	rk_vdpu_regs_write(regs, HWIF_DEC_IRQ,			0);


	//DEC_SET_APF_THRESHOLD(regs.base());

	/* set AXI RW IDs */
	rk_vdpu_regs_write(regs, HWIF_DEC_AXI_RD_ID,		0xff);
	rk_vdpu_regs_write(regs, HWIF_DEC_AXI_WR_ID,		0xff);

	/* global define */
	rk_vdpu_regs_write(regs, HWIF_DEC_MODE,			MODE_H264);
	rk_vdpu_regs_write(regs, HWIF_PRED_BC_TAP_0_0,		1);
	rk_vdpu_regs_write(regs, HWIF_PRED_BC_TAP_0_1,		(uint32_t) (-5));
	rk_vdpu_regs_write(regs, HWIF_PRED_BC_TAP_0_2,		20);

	rk_vdpu_regs_write(regs, HWIF_RLC_MODE_E, 		0);
	rk_vdpu_regs_write(regs, HWIF_CH_8PIX_ILEAV_E,		0);

	// sps info
	need_mvs	= (sps->profile_idc > 66)?(1):(0);
	mono_chrome	= (sps->chroma_format_idc == 0);
	rk_vdpu_regs_write(regs, HWIF_BLACKWHITE_E,		sps->profile_idc >= 100 && sps->chroma_format_idc == 0);
	rk_vdpu_regs_write(regs, HWIF_FIELDPIC_FLAG_E,   	!sps->frame_mb_only_flag);
	rk_vdpu_regs_write(regs, HWIF_SEQ_MBAFF_E,		sps->mb_adaptive_frame_field_flag);
	rk_vdpu_regs_write(regs, HWIF_REF_FRAMES, 		sps->max_num_ref_frames);
	rk_vdpu_regs_write(regs, HWIF_FRAMENUM_LEN,		sps->frame_num_len);
	rk_vdpu_regs_write(regs, HWIF_PIC_MB_WIDTH,		sps->pic_width_in_mbs);
	rk_vdpu_regs_write(regs, HWIF_PIC_MB_HEIGHT_P,		sps->pic_height_in_mbs);
	rk_vdpu_regs_write(regs, HWIF_DIR_8X8_INFER_E,		sps->direct_8x8_inference_flag);
	rk_vdpu_regs_write(regs, HWIF_PICORD_COUNT_E, 		need_mvs);

	// pps info
	rk_vdpu_regs_write(regs, HWIF_CABAC_E,			pps->entropy_coding_mode_flag);
	rk_vdpu_regs_write(regs, HWIF_REFIDX0_ACTIVE, 		pps->num_ref_idx_l0_active);
	rk_vdpu_regs_write(regs, HWIF_REFIDX1_ACTIVE, 		pps->num_ref_idx_l1_active);
	rk_vdpu_regs_write(regs, HWIF_WEIGHT_PRED_E,		pps->weighted_pred_flag);
	rk_vdpu_regs_write(regs, HWIF_WEIGHT_BIPR_IDC,		pps->weighted_bipred_flag);
	rk_vdpu_regs_write(regs, HWIF_INIT_QP,			pps->pic_init_qp);
	rk_vdpu_regs_write(regs, HWIF_CH_QP_OFFSET,		pps->chroma_qp_index_offset);
	rk_vdpu_regs_write(regs, HWIF_CH_QP_OFFSET2,		pps->chroma_qp_index_offset2);
	rk_vdpu_regs_write(regs, HWIF_FILT_CTRL_PRES, 		pps->deblocking_filter_control_present_flag);
	rk_vdpu_regs_write(regs, HWIF_CONST_INTRA_E,		pps->constrained_intra_pred_flag);
	rk_vdpu_regs_write(regs, HWIF_RDPIC_CNT_PRES, 		pps->redundant_pic_cnt_present_flag);
	rk_vdpu_regs_write(regs, HWIF_8X8TRANS_FLAG_E,		pps->transform_8x8_mode_flag);
	rk_vdpu_regs_write(regs, HWIF_TYPE1_QUANT_E,		pps->scaling_matrix_present_flag);

	if (pps->scaling_matrix_present_flag) {
		// copy scaling matrix table to the end of cabac table
		uint32_t i, j, tmp;
		uint32_t *p;

		uint8_t* scalingList = (uint8_t*)scaling;

		#define CABAC_INIT_BUFFER_SIZE		3680/* bytes */
		#define SCALING_LIST_SIZE		6*16+2*64
		#define POC_BUFFER_SIZE			34*4

		p = (uint32_t *) ((uint8_t *)mem->cabac_tab_addr + CABAC_INIT_BUFFER_SIZE + POC_BUFFER_SIZE);
		for (i = 0; i < 6; i++) {
			for(j = 0; j < 4; j++) {
				tmp = (scalingList[i * 64 + 4 * j + 0] << 24) |
					  (scalingList[i * 64 + 4 * j + 1] << 16) |
					  (scalingList[i * 64 + 4 * j + 2] <<  8) |
					  (scalingList[i * 64 + 4 * j + 3]);
				*p++ = tmp;
			}
		}
		for (i = 6; i < 8; i++) {
			for(j = 0; j < 16; j++) {
				tmp = (scalingList[i * 64 + 4 * j + 0] << 24) |
					  (scalingList[i * 64 + 4 * j + 1] << 16) |
					  (scalingList[i * 64 + 4 * j + 2] <<  8) |
					  (scalingList[i * 64 + 4 * j + 3]);
				*p++ = tmp;
			}
		}
	}

	// init list for both P slice and B slice
	if (!slice->field_pic_flag) {
		pic_frame_list_init(regs, dpb, slice->poc);
	} else {
		pic_field_list_init(regs, dpb, slice->poc);
	}

	// valid flag and long term flag generation
	uint32_t lt_flags	 = 0;
	uint32_t vld_flags	 = 0;
	if (slice->field_pic_flag) {
		for(i = 0; i < 32; i++) {
			if (PIC_IS_LT_TERM(&dpb->pics[i/2], i&1)) {
				lt_flags	= (lt_flags << 1) | 1;
			} else {
				lt_flags  <<= 1;
			}
			if (PIC_IS_EXIST(&dpb->pics[i/2], i&1)) {
				vld_flags	= (vld_flags << 1) | 1;
			} else {
				vld_flags <<= 1;
			}
		}
	} else {
		for(i = 0; i < 16; i++) {
			if (PIC_IS_LT_TERM(&dpb->pics[i], PIC_FRAME)) {
				lt_flags	= (lt_flags << 1) | 1;
			} else {
				lt_flags  <<= 1;
			}
			if (PIC_IS_REF(&dpb->pics[i], PIC_FRAME)) {
				vld_flags	= (vld_flags << 1) | 1;
			} else {
				vld_flags <<= 1;
			}
		}
		lt_flags	<<= 16;
		vld_flags	<<= 16;
	}
	rk_vdpu_regs_write(regs, HWIF_REFER_LTERM_E, lt_flags);
	rk_vdpu_regs_write(regs, HWIF_REFER_VALID_E, vld_flags);

	// setup pic_num for st and lt_idx for lt
	for(i = 0; i < 16; i++) {
		if (PIC_IS_EXIST(&dpb->pics[i], PIC_FRAME)) {
			rk_vdpu_regs_write(regs, regs_pic_num[i], dpb->pics[i].frame_num);
		}
	}

	// generate poc information
#if 0
	if (need_mvs) {
		u32 *pocBase;

		rk_vdpu_regs_write(regs, HWIF_PICORD_COUNT_E, 1);
		pocBase = (u32 *) ((u8 *)mem->cabac_tab_addr + ASIC_CABAC_INIT_BUFFER_SIZE);
		for(i = 0; i < 32; i++) {
			if (pDpb->buffer[i / 2]) {
				*pocBase++ = pDpb->buffer[i / 2]->picOrderCnt[i & 0x1];
			} else {
				*pocBase++ = 0;
			}
		}

		if (slice->field_pic_flag || !sps->mb_adaptive_frame_field_flag) {
			*pocBase++ = slice->poc;
		} else {
			*pocBase++ = pStorage->poc->picOrderCnt[0];
			*pocBase++ = pStorage->poc->picOrderCnt[1];
		}
	} else {
		rk_vdpu_regs_write(regs, HWIF_PICORD_COUNT_E, 0);
	}
#endif

	// slice header info
	rk_vdpu_regs_write(regs, HWIF_WRITE_MVS_E,		need_mvs && (slice->nal_ref_idc != 0));
	rk_vdpu_regs_write(regs, HWIF_PPS_ID, 			slice->pps_id);
	rk_vdpu_regs_write(regs, HWIF_FRAMENUM,		slice->frame_num);
	rk_vdpu_regs_write(regs, HWIF_PIC_INTERLACE_E,		!sps->frame_mb_only_flag &&
										(sps->mb_adaptive_frame_field_flag || slice->field_pic_flag));
	rk_vdpu_regs_write(regs, HWIF_PIC_FIELDMODE_E,		slice->field_pic_flag);
	rk_vdpu_regs_write(regs, HWIF_PIC_TOPFIELD_E, 		!slice->bottom_field_flag);
	rk_vdpu_regs_write(regs, HWIF_IDR_PIC_E,		slice->is_idr);
	rk_vdpu_regs_write(regs, HWIF_IDR_PIC_ID, 		slice->idr_pic_id);
	rk_vdpu_regs_write(regs, HWIF_REFPIC_MK_LEN,		slice->dec_ref_pic_marking_stream_len);
	rk_vdpu_regs_write(regs, HWIF_POC_LENGTH, 		slice->poc_len);


	// memory info
	uint32_t have_start_code = check_start_code((u8*)mem->stream_vir_addr);
	rk_vdpu_regs_write(regs, HWIF_START_CODE_E,		have_start_code);
	rk_vdpu_regs_write(regs, HWIF_STRM_START_BIT, 		mem->start_offset);
	rk_vdpu_regs_write(regs, HWIF_RLC_VLC_BASE,		mem->stream_phy_addr);
	rk_vdpu_regs_write(regs, HWIF_DEC_OUT_BASE,		mem->recon_addr);
	if (need_mvs) {
		rk_vdpu_regs_write(regs, HWIF_DIR_MV_BASE,	mem->dir_mv_addr);
	}

	// fill dpb buffer address
	for (i = 0; i < 16; i++) {
		uint32_t phy_addr = 0;
		if (PIC_IS_EXIST(&dpb->pics[i], PIC_FRAME)) {
			phy_addr = dpb->pics[i].addr;
		} else {
			phy_addr = mem->recon_addr;
		}
		rk_vdpu_regs_write(regs, regs_ref_base[i], phy_addr);
	}

	//ALOGE("HWIF_STREAM_LEN %x", mem->stream_len);
	rk_vdpu_regs_write(regs, HWIF_STREAM_LEN, 		mem->stream_len);
	rk_vdpu_regs_write(regs, HWIF_QTABLE_BASE,		(uint32_t)mem->cabac_tab_addr);

	// debug interface
	//regs.setLog(1);
	//regs.setLog(0);

	// check regs
	//rk_vpu_check_info(/*ctx, */regs.base());
	return 0;
}


