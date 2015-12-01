/*
 * GOOGLE INC CONFIDENTIAL PROPRIETARY
 * Copyright 2015 Google Inc. All Rights Reserved.
 *
 * This file contains information which is the proprietary property
 * of Google Inc.  This file is confidential and its contents may not
 * be disclosed without the expressed written consent of Google Inc.
 */

// Test for zram hardware
// link with zram_sv_test.c to use with RTL simulation
// link with zram_fpga_test.c to use with fpga bare metal testing
// TODO(pfled): build recipe for fpga linux testing
// TODO(pfled): build recipe for GEM5 simulation
// TODO(pfled): build recipe for GEM5 running ChromiumOS
// TODO(pfled): build recipe for palladium emulation environment
// TODO(pfled): build recipe for silicon

#ifdef __KERNEL__
#include <linux/types.h>
#include <linux/string.h>
#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/module.h>
#else
#include <string.h>
#include <strings.h>
#include <inttypes.h>
#endif

#include "zram_test.h"
#include "zram_test_private.h"
#include "zram_test_api.h"
#include "hwzram.h"

// The test allocates a descriptor data structure for
// each index so the number of descriptor in the hardware
// descriptor queue will actually be at most half of
// ZRAM__MAX_DESC
#define ZRAM__MAX_DESC ZRAM__MAX_CMD

// When non-zero the test will print many debug messages
// to the console
int verbose = 0;

int errors = 0;

int desc_fixed = 0;
int desc_type = 0;
int num_dcmd = 0;
int num_buffers = 0;
int num_fifos = 0;
int c_coh_write = 0;
int c_coh_read = 0;
int d_coh_write = 0;
int d_coh_read = 0;

// TODO(pfled): we allocate 64 sets of buffers but only use 16
// TODO(pfled): randomly select size of descriptor queue
// TODO(pfled): assign different buffers to a descriptor when it is reused
// TODO(pfled): Randomness in batching of compress and decompress operations
// TODO(pfled): more randomization of timing
// TODO(pfled): tests for error conditions
// TODO(pfled): test to get maximum zram bandwidth.  Check latency.

t_zram_cmd cmds[ZRAM__MAX_CMD];
t_zram_cmd *desc_cmds[ZRAM__MAX_DESC];

void *descr_base;
unsigned char *scratch[ZRAM__MAX_CMD];

int num_desc = (ZRAM__MAX_DESC>>1);

unsigned int index_color_mask;
unsigned int index_mask;

// vector of which decompress command sets are busy
int dcmd_busy = 0x0;

// next descriptor to write
int wr_index = 0;

// next descriptor to complete
int cpl_index = 0;

// next descriptor to decompress
int decompress_index = 0;

// next descriptor to retire
int retire_index = 0;

static uint64_t load_page = 0;

uint64_t page = 0;

// knobs
uint64_t num_pages = 0;

void
zram_setup(void)
{
  int i,j;
  uint64_t c_hwfeatures2, d_hwfeatures2;
  // align to page
  c_hwfeatures2 = zram_c_read_reg(ZRAM_HWFEATURES2);
  d_hwfeatures2 = zram_d_read_reg(ZRAM_HWFEATURES2);
  desc_fixed = ZRAM_FEATURES2_DESC_FIXED(c_hwfeatures2);
  zram_printf("desc_fixed = %d\n", desc_fixed);
  desc_type = ZRAM_FEATURES2_DESC_TYPE(c_hwfeatures2);
  zram_printf("desc_type = %d\n", desc_type);
  num_dcmd = ZRAM_FEATURES2_DECOMPR_CMDS(d_hwfeatures2);
  zram_printf("num_dcmd = %d\n", num_dcmd);
  num_buffers = ZRAM_FEATURES2_BUF_MAX(c_hwfeatures2);
  zram_printf("num_buffers = %d\n", num_buffers);
  c_coh_write = ZRAM_FEATURES2_WR_COHERENT(c_hwfeatures2);
  c_coh_read = ZRAM_FEATURES2_RD_COHERENT(c_hwfeatures2);
  d_coh_write = ZRAM_FEATURES2_WR_COHERENT(d_hwfeatures2);
  d_coh_read = ZRAM_FEATURES2_RD_COHERENT(d_hwfeatures2);
  if((num_buffers!=2) && (num_buffers!=4)) {
    zram_printf("ERROR: hwfeatures2.compress_buffer_use_max = %d, expect 2 or 4\n", num_buffers);
    errors++;
  }
  num_fifos = ZRAM_FEATURES2_FIFOS(c_hwfeatures2);
  zram_printf("num_fifos = %d\n", num_fifos);
  if(num_fifos!=1) {
    zram_printf("ERROR: hwfeatures2.compress_descriotor_fifos = %d, expect 1\n", num_fifos);
    errors++;
  }
  if(desc_fixed) {
    descr_base = zram_pa2ptr(zram_c_read_reg(ZRAM_CDESC_LOC) & ~0x3fLL);
  } else {
    descr_base = zram_alloc(0x1000, num_desc * (desc_type ? 32 : 64));
  }
  zram_printf("descr_base is %p\n", descr_base);
  for(i=0; i<ZRAM__MAX_CMD; i++) {
    scratch[i] = zram_alloc(0x1000, 0x1000);
  }
  for(i=0; i<ZRAM__MAX_CMD; i++) {
    cmds[i].initial = NULL;
  }
  for(i=0; i<ZRAM__MAX_CMD; i++) {
    cmds[i].uncompressed = zram_alloc(0x1000, 0x1000);
    memset(cmds[i].uncompressed, 0x55, 0x1000);
    zram_dflush(cmds[i].uncompressed, 0x1000);
    cmds[i].expect_d_error = 0;
  }
  for(i=0; i<ZRAM__MAX_CMD; i++) {
    for(j=0; j<5; j++) {
      cmds[i].compressed[j] = zram_alloc(0x800>>j, 0x800>>j);
      memset(cmds[i].compressed[j], 0xaa, (0x800>>j));
      zram_dflush(cmds[i].compressed[j], (0x800>>j));
    }
    if(d_coh_write) {
      cmds[i].rslt = zram_alloc(0x40, 0x40);
    } else {
      cmds[i].rslt = NULL;
    }
  }
  index_color_mask = ((num_desc << 1) - 1);
  index_mask = (num_desc - 1);
}


// For fixed descriptor make sure the descriptor memory
// is written with 32-bit writes
void reset_desc(void *p, int range)
{
  int i;

  zram_printf("reset_desc \n");

  for(i=0;i<range/4;i++)
     *((volatile uint32_t *)(i*4 + p)) = 0;
}


// configure the zram device
void
zram_init(void)
{
  int i,j;
  if(desc_fixed) {
    reset_desc(descr_base, num_desc * (desc_type ? 32 : 64));
  } else {
    memset(descr_base, 0, num_desc * (desc_type ? 32 : 64));
  }
  if(desc_fixed) {
    zram_push_descr(descr_base, (desc_type ? 32 : 64));
  } else {
    zram_dflush(descr_base, (desc_type ? 32 : 64));
  }
  // Flush buffers that may be written by the device without the
  // cpu writing first:
  for(i=0; i<ZRAM__MAX_CMD; i++) {
    memset(cmds[i].uncompressed, 0x55, 0x1000);
    zram_dflush(cmds[i].uncompressed, 0x1000);
    for(j=0; j<5; j++) {
      memset(cmds[i].compressed[j], 0xaa, (0x800>>j));
      zram_dflush(cmds[i].compressed[j], (0x800>>j));
    }
  }
  zram_c_write_reg(ZRAM_CDESC_LOC, zram_ptr2pa(descr_base) | (ffs(num_desc) - 1));
  zram_c_write_reg(ZRAM_CDESC_CTRL, 0x40000LL);
  wr_index = (zram_c_read_reg(ZRAM_CDESC_WRIDX) &
                        ZRAM_CDESC_WRIDX_WRITE_IDX_MASK);
  zram_printf("wr_index is %x\n", wr_index);
  decompress_index = retire_index = cpl_index =
    (zram_c_read_reg(ZRAM_CDESC_CTRL) & ZRAM_CDESC_CTRL_COMPLETE_IDX_MASK);
  zram_printf("cpl_index is %x\n", cpl_index);
  dcmd_busy = 0;
  load_page = 0;
  page = 0;
}

void
print_descriptors(void)
{
  int i,j;
  for(i=0;i<num_desc;i++) {
    zram_printf("descr %d:",i);
    if(desc_type) {
      volatile uint32_t *d = descr_base + (i * 32);
      for(j=0;j<8;j++) {
        zram_printf(" %08"PRIx32, d[j]);
      }
    } else {
      volatile uint64_t *d = descr_base + (i * 64);
      for(j=0;j<8;j++) {
        zram_printf(" %016"PRIx64, d[j]);
      }
    }
    zram_printf("\n");
  }
}

void
print_regs(void)
{
  int i;
  zram_printf("     zram_c value     zram_d value\n");
  for(i=0; i<0x1000; i+=8) {
    zram_printf("%03x: %016"PRIx64" %016"PRIx64"\n",
           i, zram_c_read_reg(i), zram_d_read_reg(i));
  }
}

void
write_descr(unsigned idx, t_zram_cmd *c)
{
  int i;
  if(desc_type) {
    struct compr_desc_1 *d = descr_base + ((idx & index_mask) * 32);
    union compr_desc_1_u1 u1;
    union compr_desc_1_u2 u2;
    d->dst_addr[5] = (uint32_t)(zram_ptr2pa(c->compressed[4]) | 0x40LL) >> 5;
    d->dst_addr[4] = (uint32_t)(zram_ptr2pa(c->compressed[3]) | 0x80LL) >> 5;
    d->dst_addr[3] = (uint32_t)(zram_ptr2pa(c->compressed[2]) | 0x100LL) >> 5;
    d->dst_addr[2] = (uint32_t)(zram_ptr2pa(c->compressed[1]) | 0x200LL) >> 5;
    d->dst_addr[1] = (uint32_t)(zram_ptr2pa(c->compressed[0]) | 0x400LL) >> 5;
    d->dst_addr[0] = (uint32_t)(zram_ptr2pa(c->uncompressed) | 0x800LL) >> 5;
    if(verbose) {
      for (i=0;i<5;i++) {
        zram_printf(" c->compressed[%d] = 0x%p, pa = 0x%"PRIx64" \n",
               i,c->compressed[i],zram_ptr2pa(c->compressed[i]));
        zram_printf(" d->dst_addr[%d] = 0x%" PRIx64 " \n", i+1,d->dst_addr[i+1]);
      }
      zram_printf("compress src_vaddr = 0x%p, src_paddr = 0x%" PRIx64 "\n",
             c->initial, zram_ptr2pa(c->initial));
    }

    u1.raw = 0LL;
    u1.hash = 0LL;
    d->u1.raw = u1.raw;

    u2.raw = 0LL;
    u2.src_addr = (zram_ptr2pa(c->initial) >> 12);
    u2.status.interrupt_request = 0;
    u2.status.status = HWZRAM_PEND;
    d->u2.raw = u2.raw;

    if(desc_fixed) {
      zram_push_descr((void *)d, 32);
    } else {
      zram_dflush((void *)d, 32);
    }
  } else {
    struct compr_desc_0 *d = descr_base + ((idx & index_mask) * 64);
    d->dst_addr[5] = zram_ptr2pa(c->compressed[4]) | 0x40LL;
    d->dst_addr[4] = zram_ptr2pa(c->compressed[3]) | 0x80LL;
    d->dst_addr[3] = zram_ptr2pa(c->compressed[2]) | 0x100LL;
    d->dst_addr[2] = zram_ptr2pa(c->compressed[1]) | 0x200LL;
    d->dst_addr[1] = zram_ptr2pa(c->compressed[0]) | 0x400LL;
    d->dst_addr[0] = zram_ptr2pa(c->uncompressed) | 0x800LL;
    d->buf_sel = 0;
    d->reserved1 = 0;
    d->compr_len = 0;
    d->hash = 0;
    d->u1.src_addr = zram_ptr2pa(c->initial);
    d->u1.s1.status = HWZRAM_PEND;
    d->u1.s1.intr_request = 0;
    if(desc_fixed) {
      zram_push_descr((void *)d, 64);
    } else {
      zram_dflush((void *)d, 64);
    }
  }
}

// Add a descriptor to compress the page at *src
// returns 0 if descriptor queue was full
// returns 1 if descriptor successfully added
int
enqueue_compress_cmd(t_zram_cmd *c)
{
  if(((wr_index - cpl_index) & index_color_mask) >= num_desc) {
    return 0;
  }
  desc_cmds[wr_index] = c;
  c->desc_index = wr_index;
  write_descr(wr_index, c);
  wr_index = (wr_index + 1) & index_color_mask;
  if(verbose) {
    print_descriptors();
  }
  if(!(wr_index & 1)) {
    zram_c_write_reg(ZRAM_CDESC_WRIDX, wr_index);
    if(verbose) {
      print_descriptors();
    }
  }
  return 1;
}

// Add a descriptor to compress the page at *src
// returns 0 if descriptor queue was full
// returns 1 if descriptor successfully added
int
enqueue_compress(void *src) {
  t_zram_cmd *c;
  if(((wr_index - cpl_index) & index_color_mask) >= num_desc) {
    return 0;
  }
  c = cmds + wr_index;
  if(verbose) {
    zram_printf("enqueue_compress src = 0x%x\n", src);
  }
  c->initial = src;
  return enqueue_compress_cmd(c);
}

void
read_descr(unsigned idx, t_zram_cmd *c)
{
  int buf_sel;
  unsigned buf_vec_orig, buf_vec;
  int buf_num;
  if(desc_type) {
    struct compr_desc_1 *d = descr_base + ((idx & index_mask) * 32);
    if(desc_fixed) {
      zram_pull_descr(d, 32);
    } else {
      zram_dinvld(d, 32);
    }
    c->status = d->u2.status.status;
    c->crc = d->u1.hash;
    c->compressed_sz = d->u2.status.compressed_size;
    buf_vec = buf_vec_orig = d->u2.status.buf_sel;
  } else {
    struct compr_desc_0 *d = descr_base + ((idx & index_mask) * 64);
    if(desc_fixed) {
      zram_pull_descr(d, 64);
    } else {
      zram_dinvld(d, 64);
    }
    c->status = d->u1.s1.status;
    c->crc = d->hash;
    c->compressed_sz = d->compr_len;
    buf_vec = buf_vec_orig = d->buf_sel;
  }
  for(buf_num = 0; buf_num < num_buffers; buf_num++) {
    buf_sel = ffs(buf_vec)-1;
    if(buf_sel>=0) {
      int sz;
      uint64_t addr;
      if(desc_type) {
        struct compr_desc_1 *d = descr_base + ((idx & index_mask) * 32);
        sz = ffs((int)(d->dst_addr[buf_sel] & 0x7fLL));
        addr = (d->dst_addr[buf_sel] & 0x07ffffffffffffeLL) << 5;
      } else {
        struct compr_desc_0 *d = descr_base + ((idx & index_mask) * 64);
        sz = ffs((int)(d->dst_addr[buf_sel] & 0xfe0LL)) - 5;
        addr = d->dst_addr[buf_sel] & 0x0fffffffffffffc0LL;
      }
      if(sz>=1) {
        addr &= ~(1LL << (sz+4));
        c->buf_sz[buf_num] = sz;
        c->buf[buf_num] = zram_pa2ptr(addr);
      } else {
        addr = 0;
        sz = 0;
        c->buf_sz[buf_num] = 0;
        c->buf[buf_num] = NULL;
        zram_printf("ERROR: cpl_index = %x, buf0: HW selected zero-size buffer\n",
               cpl_index);
        errors++;
      }
      zram_dinvld(c->buf[buf_num], (32 << c->buf_sz[buf_num]));
      buf_vec &= ~(1<<buf_sel);
    } else {
      c->buf[buf_num] = NULL;
      c->buf_sz[buf_num] = 0;
      if((c->status == 1) && (buf_num==0)) {
        zram_printf("ERROR: cpl_index = %x, "
               "status is COMPRESSED and buf0 not valid\n", cpl_index);
        errors++;
      }
      if(verbose) {
        zram_printf("buf %d not valid\n", buf_num);
      }
    }
  }
  if(buf_vec) {
    zram_printf("ERROR: cpl_index = %x, too many buffers selected "
           "buf_sel %x remaining %x\n",
           cpl_index,
           buf_vec_orig,
           buf_vec);
    errors++;
  }
}
// Check for completing descriptors
// updates cpl_index to match hardware
// decodes descriptors that completed
// returns number of completed descriptors
int
poll_compress(void)
{
  unsigned new_idx;
  int ret = 0;
  new_idx = ((zram_c_read_reg(ZRAM_CDESC_CTRL) &
             ZRAM_CDESC_CTRL_COMPLETE_IDX_MASK));
  while(new_idx != cpl_index) {
    t_zram_cmd *c;
    c = desc_cmds[cpl_index];
    if(verbose) {
      zram_printf("new: %04x cpl: %04x\n", new_idx, cpl_index);
    }
    read_descr(cpl_index, c);
    cpl_index = (cpl_index + 1) & index_color_mask;
    ret++;
  }
  return ret;
}

// Initiates decompression for command at idx using decompression
// register set dcmd
void
start_decompress(t_zram_cmd *c, unsigned dcmd)
{
  int buf_num;
  int i;
  if(verbose) {
    zram_printf("start_decompress dcmd %d c %p... \n", dcmd, c);
  }
  zram_d_write_reg(ZRAM_DCMD_CSIZE(dcmd),
                 (((uint64_t)(c->compressed_sz)) <<
                  ZRAM_DCMD_CSIZE_SIZE_SHIFT) |
                 ((uint64_t)c->crc << ZRAM_DCMD_CSIZE_HASH_SHIFT) |
                 ZRAM_DCMD_CSIZE_HASH_ENABLE_MASK);
  for(buf_num = 0; buf_num < num_buffers; buf_num++) {
    uint64_t dcmd_buf;
    unsigned char *data = c->buf[buf_num];
    if(c->buf_sz[buf_num] >= 8) {
      zram_printf("ERROR: unexpected c->buf_sz[%d] = %d\n",
             buf_num, c->buf_sz[buf_num]);
      errors++;
      dcmd_buf = 0;
    } else if(c->buf_sz[buf_num] > 0) {
      dcmd_buf = (((uint64_t)c->buf_sz[buf_num]) << ZRAM_DCMD_BUF_SIZE_SHIFT) |
                 zram_ptr2pa(c->buf[buf_num]);
    } else {
      dcmd_buf = 0;
    }
    if(verbose) {
      zram_printf("decompress buf_num %d buf_sz %d addr %016"PRIx64
             " dcmd_buf %016"PRIx64"\n",
          buf_num,
          c->buf_sz[buf_num],
          zram_ptr2pa(c->buf[buf_num]),
          dcmd_buf
      );
      if (dcmd_buf != 0) {
        zram_printf("data[%d] = 0x%"PRIx32"  ",i,data[i]);
        for (i = 1; i<100 ; i++) {
          zram_printf("  0x%"PRIx32"  ",i,data[i]);
          if ((i%10) == 0) {
            zram_printf("\n");
          }
        }
        zram_printf("\n");
      }
    }
    zram_d_write_reg(ZRAM_DCMD_BUF0(dcmd) + buf_num * 8, dcmd_buf);
  }
  if(c->rslt) {
    *c->rslt = 0xeLL;
    zram_dflush((void *)c->rslt, 8);
    zram_d_write_reg(ZRAM_DCMD_RES(dcmd), (2LL << 62) | zram_ptr2pa(c->rslt));
  } else {
    zram_d_write_reg(ZRAM_DCMD_RES(dcmd), 0);
  }
  zram_d_write_reg(ZRAM_DCMD_DEST(dcmd),
                 (zram_ptr2pa(c->uncompressed) |
                 (HWZRAM_DCMD_PEND << ZRAM_DCMD_DEST_STATUS_SHIFT)));
  if(verbose) {
    zram_printf("DCMD_CSIZE = %016"PRIx64"\n", zram_d_read_reg(ZRAM_DCMD_CSIZE(dcmd)));
    zram_printf("DCMD_DEST = %016"PRIx64"\n", zram_d_read_reg(ZRAM_DCMD_DEST(dcmd)));
    zram_printf("DCMD_RES = %016"PRIx64"\n", zram_d_read_reg(ZRAM_DCMD_RES(dcmd)));
    for(buf_num = 0; buf_num < num_buffers; buf_num++) {
      zram_printf("DCMD_BUF%d = %016"PRIx64"\n", buf_num,
             zram_d_read_reg(ZRAM_DCMD_BUF0(dcmd) + buf_num * 8));
    }
  }
}

// Check to see if decompression has completed.
int
poll_decompress(unsigned dcmd, int expect_error, uint64_t *result, int *status)
{
  unsigned sts;
  uint64_t dest, dest1;
  int buf_num;
  if(result) {
    zram_dinvld((void *)result, 8);
    dest = *result;
    dest1 = zram_d_read_reg(ZRAM_DCMD_DEST(dcmd));
  } else {
    dest = zram_d_read_reg(ZRAM_DCMD_DEST(dcmd));
    dest1 = dest;
  }
  sts = (unsigned)(dest>>1) & 7;
  if(status) {
    *status = sts;
  }
  switch(sts) {
    case 7:
      return 0;
    case 4:
      // Error
      if(!expect_error) {
        zram_printf("ERROR: unexpected error response on decompression\n");
        zram_printf("dcmd = %d\n", dcmd);
        zram_printf("DCMD_CSIZE = %016"PRIx64"\n",
                    zram_d_read_reg(ZRAM_DCMD_CSIZE(dcmd)));
        zram_printf("DCMD_DEST = %016"PRIx64"\n",
                    zram_d_read_reg(ZRAM_DCMD_DEST(dcmd)));
        zram_printf("DCMD_RES = %016"PRIx64"\n",
                    zram_d_read_reg(ZRAM_DCMD_RES(dcmd)));
        for(buf_num = 0; buf_num < num_buffers; buf_num++) {
          zram_printf("DCMD_BUF%d = %016"PRIx64"\n",
                      buf_num,
                      zram_d_read_reg(ZRAM_DCMD_BUF0(dcmd) + buf_num * 8));
        }
        errors++;
      }
      return 1;
    case 1:
      if(expect_error) {
        zram_printf("ERROR: got DECOMPRESSED response, should have error\n");
        errors++;
      }
      zram_dinvld(zram_pa2ptr(dest1 & 0x000000fffffff000LL), 0x1000);
      return 1;
    default:
      zram_printf("ERROR: unexpected decompress status\n");
      errors++;
      return -1;
  }
}

// Check that uncompressed data matches the original data
int
check_decompress(t_zram_cmd *c, uint64_t page)
{
  int i,j;
  int ret;
  ret = 0;
  if(memcmp(c->initial, c->uncompressed, 0x1000)) {
    zram_printf("ERROR: MISMATCH %"PRId64"\n", page);
    errors++;
    for(i = 0; i < 4096; i+=32) {
      zram_printf("%03x: ", i);
      for(j=31; j>=0; j--) {
        zram_printf("%02x ", c->uncompressed[i+j]);
      }
      zram_printf("\n");
      zram_printf("exp: ");
      for(j=31; j>=0; j--) {
        zram_printf("%02x ", c->initial[i+j]);
      }
      zram_printf("\n");
    }
    ret = 1;
  } else {
    if(verbose) {
      zram_printf("uncompressed matches initial\n");
    }
  }
  return ret;
}

// primes with a few exceptions:
unsigned char incrs[] = {
  1, 3, 5, 7, 11, 13,
  17, 19, 23, 29, 31, 37, 41, 43, 47, 53, 59, 61, 67, 71, 73, 79, 83, 89,
  97, 101, 103, 107, 109, 113, 127, 131, 137, 139, 149, 151, 157, 163,
  67, 173, 179, 181, 191, 193, 197, 199, 211, 223, 227, 229, 233, 239,
  241, 251
};


// quickly generate a page of random compressability.
// generates matches and strings of literals of random size
// The strings of literals are constructed so they should
// not be compressable.  Matches will be compressable.
// Matches that refer before the start of the page will
// either be assigned 0 (matching hardware) or revert to
// literals
//
// When modify = 0 the page is fully regenerated
// when modify != 0, the page changed by overwriting some
//    bytes
void
gen_page(unsigned char *out, int modify) {
  int start, i;
  unsigned char lit, litstart;
  unsigned incridx, incrincr;
  unsigned char incr;
  unsigned r;
  unsigned pre0;

  unsigned litprob;
  unsigned islit;
  unsigned lenbits, distbits;
  int len, dist;

  if(modify) {
    // start in the middle
    start = i = zram_rand() & 0xffff;
  } else {
    // start at beginning
    start = i = 0;
  }
  r = zram_rand();
  pre0 = (r & 1);
  r >>= 1;
  litprob = r & 3;
  r = zram_rand();
  lit = litstart = r & 0xff;
  r >>= 8;
  incridx = r % sizeof(incrs);
  incr = incrs[incridx];
  r >>= 8;
  incrincr = r % sizeof(incrs);

  while(i < 0x1000) {
    r = zram_rand();
    islit = ((r & 3) < litprob);
    r >>= 2;
    lenbits = (r & 0xf) % 12;
    r >>= 4;
    len = (r & ((1<<lenbits) - 1)) + 1;
    r >>= lenbits;
    if(islit) {
      while(len>0 && i<0x1000) {
        out[i] = lit;
        lit += incr;
        if(lit == litstart) {
          incridx = (incridx + incrincr) % sizeof(incrs);
          incr = incrs[incridx];
        }
        len--;
        i++;
      }
    } else {
      r = zram_rand();
      distbits = (r & 0xf) % 10;
      r >>= 4;
      dist = (r & ((1<<distbits) - 1)) + 1;
      r >>= distbits;
      while(len>0 && i<0x1000) {
        if(i-dist<0) {
          if(pre0) {
            out[i] = 0;
            len--;
            i++;
          } else {
            out[i] = lit;
            lit += incr;
            if(lit == litstart) {
              incridx = (incridx + incrincr) % sizeof(incrs);
              incr = incrs[incridx];
            }
            len--;
            i++;
          }
        } else {
          out[i] = out[i-dist];
          len--;
          i++;
        }
      }
    }
    if(modify) {
      // only do one iteration
      break;
    }
  }
  // Make the data visible to the device
  zram_dflush(out + start, i - start);
}

unsigned char s[4096];

// Enqueue a descriptor if the queue is not full.
// Sometimes regenerate a new random page
// TODO(pfled): more randomness in when we regenerate a page
// TODO(pfled): page does not need to be fully regenerated
//              changing just a few bytes may be interesting
void
load_loop(void)
{
  if(verbose) {
    zram_printf("load_loop: wr_index %x retire_index %x\n", wr_index, retire_index);
  }
  if(((wr_index + 1) & index_color_mask) != retire_index) {
    if(enqueue_compress(scratch[wr_index])==0) {
      return;
    }
    // enqueue_compress increments the wr_index.  generate
    // the next page to be compressed here:
    zram_srand(load_page+1);
    if(
#ifdef ZRAM__SIMULATION
      1
#else
      (load_page % 37)==0
#endif
    ) {
      gen_page(scratch[wr_index], 0);
    } else {
      gen_page(scratch[wr_index], 1);
    }
    load_page++;
  }
  // overwrite some bytes in the destination buffer
  gen_page(cmds[wr_index].uncompressed, 1);
}

// Process descriptors that have completed compression
void
check_compress_loop(void)
{
  if(wr_index!=cpl_index) {
    poll_compress();
  }
}

// Check the compression status and initiate decompression if result
// was COMPRESSED.
void
decompress_loop(void)
{
  int i;
  unsigned idx;
  idx = decompress_index;
  if(idx != cpl_index) {
    t_zram_cmd *c = desc_cmds[idx];
    if(verbose) {
      uint32_t *d = (descr_base + ((desc_type ? 32 : 64) * (idx & index_mask)));
      zram_printf("compression done\n");
      zram_printf("d=%p\n",d);
      for(i=0;i<16;i++) {
        zram_printf("d[%d]=0x%08"PRIx32"\n",i,d[i]);
      }
    }
    if(c->status==HWZRAM_COMPRESSED) {
      // Status is COMPRESSED
      int dcmd;
      c->decompress_done=0;
      dcmd = ffs(~dcmd_busy) - 1;
      if((dcmd >= num_dcmd) || (dcmd < 0)) {
        return;
      }
      dcmd_busy |= (1<<dcmd);
      c->decompress_dcmd=dcmd;
      start_decompress(c, dcmd);
    } else if(c->status==HWZRAM_ZERO) {
      // Status is ZERO
      memset(c->uncompressed, 0, 0x1000);
      // flush modified lines from cache since device may write
      // to the page in the future
      zram_dflush(c->uncompressed, 0x1000);
      c->decompress_done=1;
    } else if(c->status==HWZRAM_COPIED) {
      // Status is copied.. 4k buffer provied was uncompressed
      c->decompress_done=1;
    } else {
      // TODO(pfled): support for ABORT case
      // currently test never hits abort case because we always
      // provide a 4096 byte buffer
      zram_printf("ERROR: Unexpected compression status\n");
      errors++;
      c->decompress_done=1;
    }
    decompress_index = (decompress_index + 1) & index_color_mask;
    idx = decompress_index;
  }
}

// Check that decompressed, copied, or zero data matches
// the original data.
void
retire_loop(void)
{
  if(retire_index != decompress_index) {
    t_zram_cmd *c = desc_cmds[retire_index];
    if(!c->decompress_done) {
      int dcmd, sts;
      dcmd = c->decompress_dcmd;
      if(poll_decompress(dcmd, c->expect_d_error, c->rslt, &sts)) {
        c->decompress_done = 1;
        c->decompress_status = sts;
        dcmd_busy &= ~(1 << dcmd);
      }
    }
    if(c->decompress_done) {
      if(c->decompress_status == 1) {
        check_decompress(c, page);
      }
      if(
#ifdef ZRAM__SIMULATION
          1
#else
          verbose || ((page & 0xfffLL) ==0LL)
#endif
      ) {
        zram_printf("wr_index %x cpl_index %x decompress_index %x "
                    "retire_index %x ",
                    wr_index, cpl_index, decompress_index, retire_index);
        zram_printf("page %"PRId64" done %d/%d bytes\n",
          page,
          c->compressed_sz,
          (c->buf_sz[0] ? (32 << c->buf_sz[0]) : 0) +
          (c->buf_sz[1] ? (32 << c->buf_sz[1]) : 0));
      }
      page++;
      retire_index = (retire_index + 1) & index_color_mask;
    }
  }
}

void
check_errors(void)
{
#ifndef ZRAM__CMODEL
// TODO(sonnyrao): c model does not implement error registers
  uint64_t err_cond;
  err_cond=zram_c_read_reg(ZRAM_ERR_COND);
  if(err_cond) {
    zram_printf("ERROR: Unexpected error logged in compress block\n");
    zram_printf("ERR_COND:   %016"PRIx64"\n", err_cond);
    zram_printf("ERR_ADDR:   %016"PRIx64"\n", zram_c_read_reg(ZRAM_ERR_ADDR));
    zram_printf("ERR_CMD:    %016"PRIx64"\n", zram_c_read_reg(ZRAM_ERR_CMD));
    zram_printf("ERR_CNT:    %016"PRIx64"\n", zram_c_read_reg(ZRAM_ERR_CNT));
    zram_printf("ERR_MSK:    %016"PRIx64"\n", zram_c_read_reg(ZRAM_ERR_MSK));
    zram_printf("CDESC_CTRL: %016"PRIx64"\n", zram_c_read_reg(ZRAM_CDESC_CTRL));
    errors++;
  }
  err_cond=zram_d_read_reg(ZRAM_ERR_COND);
  if(err_cond) {
    zram_printf("ERROR: Unexpected error logged in decompress block\n");
    zram_printf("ERR_COND:   %016"PRIx64"\n", err_cond);
    zram_printf("ERR_ADDR:   %016"PRIx64"\n", zram_d_read_reg(ZRAM_ERR_ADDR));
    zram_printf("ERR_CMD:    %016"PRIx64"\n", zram_d_read_reg(ZRAM_ERR_CMD));
    zram_printf("ERR_CNT:    %016"PRIx64"\n", zram_d_read_reg(ZRAM_ERR_CNT));
    zram_printf("ERR_MSK:    %016"PRIx64"\n", zram_d_read_reg(ZRAM_ERR_MSK));
    zram_printf("CDESC_CTRL: %016"PRIx64"\n", zram_d_read_reg(ZRAM_CDESC_CTRL));
    errors++;
  }
#endif
}

void
zram_loop_test(void)
{
  int i;
  zram_init();
  if (verbose) {
    print_regs();
  }
  zram_srand(1);
  // generate an inital set of random pages
  for(i=0;i<ZRAM__MAX_CMD;i++) {
    gen_page(scratch[i],0);
  }
  while (1) {
      // Call functions that handle each step of the process
      load_loop();
      zram_idle();
      check_compress_loop();
      zram_idle();
      decompress_loop();
      zram_idle();
      retire_loop();
      zram_idle();
      check_errors();
      if(errors) break;
      if(num_pages && (page>=num_pages)) break;
  }
}

int
zram_test(void)
{
  zram_srand(1);
  zram_setup();
  if(!errors) {
    zram_loop_test();
  }
  if(errors) {
    zram_printf("TEST_FAILED\n");
    print_descriptors();
    print_regs();
    return 1;
  }
  return 0;
}
#ifdef __KERNEL__
EXPORT_SYMBOL(zram_test);
EXPORT_SYMBOL(num_pages);
#endif
