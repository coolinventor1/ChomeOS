/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * Copyright 2016 Tom aan de Wiel
 * Copyright 2018 Cisco Systems, Inc. and/or its affiliates. All rights reserved.
 */

#ifndef VICODEC_RLC_H
#define VICODEC_RLC_H

#include <linux/types.h>
#include <asm/byteorder.h>

/*
 * Note: bit 0 of the header must always be 0. Otherwise it cannot
 * be guaranteed that the magic 8 byte sequence (see below) can
 * never occur in the rlc output.
 */
#define PFRAME_BIT (1 << 15)
#define DUPS_MASK 0x1ffe

/*
 * 'O' and 'o' are 0x4f and 0x6f. So this is a sequence of 8 bytes
 * with the low 4 bits set to 0xf.
 *
 * This sequence cannot occur in the encoded data
 */
#define VICODEC_MAGIC1 0x4f4f4f4f
#define VICODEC_MAGIC2 0x6f6f6f6f

#define VICODEC_VERSION 1

#define VICODEC_MAX_WIDTH 3840
#define VICODEC_MAX_HEIGHT 2160
#define VICODEC_MIN_WIDTH 640
#define VICODEC_MIN_HEIGHT 480

#define PBLOCK 0
#define IBLOCK 1

struct raw_frame {
	unsigned int width, height;
	unsigned int chroma_step;
	u8 *luma, *cb, *cr;
};

/* Set if this is an interlaced format */
#define VICODEC_FL_IS_INTERLACED	BIT(0)
/* Set if this is a bottom-first (NTSC) interlaced format */
#define VICODEC_FL_IS_BOTTOM_FIRST	BIT(1)
/* Set if each 'frame' contains just one field */
#define VICODEC_FL_IS_ALTERNATE		BIT(2)
/*
 * If VICODEC_FL_IS_ALTERNATE was set, then this is set if this
 * 'frame' is the bottom field, else it is the top field.
 */
#define VICODEC_FL_IS_BOTTOM_FIELD	BIT(3)

struct cframe_hdr {
	u32 magic1;
	u32 magic2;
	__be32 version;
	__be32 width, height;
	__be32 flags;
	__be32 colorspace;
	__be32 xfer_func;
	__be32 ycbcr_enc;
	__be32 quantization;
	__be32 size;
};

struct cframe {
	unsigned int width, height;
	s16 *rlc_data;
	s16 coeffs[8 * 8];
	s16 de_coeffs[8 * 8];
	s16 de_fwht[8 * 8];
	u32 size;
};

bool encode_frame(struct raw_frame *frm, struct raw_frame *ref_frm,
		  struct cframe *cf, bool is_intra, bool next_is_intra);
void decode_frame(struct cframe *cf, struct raw_frame *ref);

#endif
