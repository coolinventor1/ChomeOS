/*
 * GOOGLE INC CONFIDENTIAL PROPRIETARY
 * Copyright 2015 Google Inc. All Rights Reserved.
 *
 * This file contains information which is the proprietary property
 * of Google Inc.  This file is confidential and its contents may not
 * be disclosed without the expressed written consent of Google Inc.
 */

#ifdef __KERNEL__
#include <linux/types.h>
#define PRIx32 "x"
#define PRIx64 "llx"
#define PRId64 "lld"
#else
#include <inttypes.h>
#endif

// This file include definitions used only
// within zram_test.c and friends

#define MAX_NUM_BUF_SEL 4
#define ZRAM__MAX_CMD 16

typedef struct {
  unsigned char *initial;
  unsigned char *compressed[5];
  unsigned char *uncompressed;
  unsigned status;
  uint32_t crc;
  void     *buf   [MAX_NUM_BUF_SEL];
  unsigned buf_sz [MAX_NUM_BUF_SEL];
  unsigned compressed_sz;
  int      expect_d_error;
  int      decompress_done;
  int      decompress_dcmd;
  int      decompress_status;
  int      desc_index;
  uint64_t *rslt;
} t_zram_cmd;

extern uint64_t page;
extern unsigned char *scratch[ZRAM__MAX_CMD];
extern int wr_index;
extern int cpl_index;
extern int decompress_index;
extern int retire_index;
extern int errors;
extern t_zram_cmd cmds[ZRAM__MAX_CMD];
extern void *descr_base;
extern int num_desc;

void zram_init(void);
void gen_page(unsigned char *out, int modify);
void load_loop(void);
void check_compress_loop(void);
void decompress_loop(void);
void retire_loop(void);
int enqueue_compress(void *src);
int poll_compress(void);
void print_descriptors(void);
void zram_setup(void);
