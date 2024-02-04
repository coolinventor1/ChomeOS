/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * BLAKE2b digest algorithm, AVX2 accelerated
 *
 * The following public domain implementation was used as inspiration and was
 * heavily modified for simplicity, readability and compatibility with the
 * existing kernel BLAKE2b framework.
 * https://github.com/floodyberry/blake2b-opt/blob/master/app/extensions/blake2b/blake2b_avx2-64.inc
 *
 * Copyright 2024 Google LLC
 *
 * Author: Daniil Lunev <dlunev@google.com>
 */

#include <linux/linkage.h>

.section .rodata
.align 64
SIGMA_DATA:  // sigma matrix as byte offsets
.byte 0,8,16,24,32,40,48,56,64,72,80,88,96,104,112,120
.byte 112,80,32,64,72,120,104,48,8,96,0,16,88,56,40,24
.byte 88,64,96,0,40,16,120,104,80,112,24,48,56,8,72,32
.byte 56,72,24,8,104,96,88,112,16,48,40,80,32,0,120,64
.byte 72,0,40,56,16,32,80,120,112,8,88,96,48,64,24,104
.byte 16,96,48,80,0,88,64,24,32,104,56,40,120,112,8,72
.byte 96,40,8,120,112,104,32,80,0,56,48,24,72,16,64,88
.byte 104,88,56,112,96,8,24,72,40,0,120,32,64,48,16,80
.byte 48,120,112,72,88,24,0,64,96,16,104,56,8,32,80,40
.byte 80,16,64,32,56,48,8,40,120,88,72,112,24,96,104,0
.byte 0,8,16,24,32,40,48,56,64,72,80,88,96,104,112,120
.byte 112,80,32,64,72,120,104,48,8,96,0,16,88,56,40,24

.align 32
BLAKE2B_IV:
.quad 0x6a09e667f3bcc908
.quad 0xbb67ae8584caa73b
.quad 0x3c6ef372fe94f82b
.quad 0xa54ff53a5f1d36f1
.quad 0x510e527fade682d1
.quad 0x9b05688c2b3e6c1f
.quad 0x1f83d9abfb41bd6b
.quad 0x5be0cd19137e2179

.align 16
ROTATE16_DATA:  // Rotateright 16 shuffle byte order
.byte 2,3,4,5,6,7,0,1,10,11,12,13,14,15,8,9

ROTATE24_DATA:  // rotateright 24 shuffle byte order
.byte 3,4,5,6,7,0,1,2,11,12,13,14,15,8,9,10

STATE = %rdi
BUFFER = %rsi
NBLOCKS = %rdx
STRIDE = %rcx

SIGMA = %rax

T0 = %r8
T1 = %r9

H_LO = %ymm0
H_HI = %ymm1

V_A = %ymm2
V_B = %ymm3
V_C = %ymm4
V_D = %ymm5

F = %xmm6
FT_LO = %xmm7
FT = %ymm7

IV_LO = %ymm8
IV_HI = %ymm9

ROTATE16 = %ymm10
ROTATE24 = %ymm11

TMP_LO = %xmm12
TMP = %ymm12

MSG_LO = %xmm13
MSG = %ymm13

.macro LOAD_MESSAGE_BYTES round, q1, q2, q3, q4
	// Pack vector message in the following order
	// LSB| q1 q2 q3 q4 |MSB

	movzbq \round*16+\q1(SIGMA), %r11
	movzbq \round*16+\q2(SIGMA), %r12
	movzbq \round*16+\q3(SIGMA), %r13
	movzbq \round*16+\q4(SIGMA), %r14

	vmovq (BUFFER,%r11), MSG_LO
	vpinsrq $1, (BUFFER,%r12), MSG_LO, MSG_LO
	vmovq (BUFFER,%r13), TMP_LO
	vpinsrq $1, (BUFFER,%r14), TMP_LO, TMP_LO
	vinserti128 $0x1, TMP_LO, MSG, MSG
.endm

.macro MIX_X
	// Va = Va + Vb + x
	vpaddq MSG, V_A, V_A
	vpaddq V_B, V_A, V_A

	// Vd = (Vd xor Va) rotateright 32
	vpxor V_A, V_D, V_D
	vpshufd $177, V_D, V_D

	// Vc = Vc + Vd
	vpaddq V_D, V_C, V_C

	// Vb = (Vb xor Vc) rotateright 24
	vpxor V_C, V_B, V_B
	vpshufb ROTATE24, V_B, V_B
.endm

.macro MIX_Y
	// Va = Va + Vb + y
	vpaddq MSG, V_A, V_A
	vpaddq V_B, V_A, V_A

	// Vd = (Vd xor Va) rotateright 16
	vpxor V_A, V_D, V_D
	vpshufb ROTATE16, V_D, V_D

	// Vc = Vc + Vd
	vpaddq V_D, V_C, V_C

	// Vb = (Vb xor Vc) rotateright 63
	// where (A rotateright 63) = (A shl 1) | (A shr 63)
	vpxor V_C, V_B, V_B
	vpsrlq $63, V_B, TMP
	vpsllq $1, V_B, V_B
	vpor TMP, V_B, V_B
.endm

.macro DIAGONALIZE
	// Shift 8-byte words order for Vb, Vc, Vd
	// 0, 1, 2, 3 -> 1, 2, 3, 0
	vpermq $57, V_B, V_B
	// 0, 1, 2, 3 -> 2, 3, 0, 1
	vpermq $78, V_C, V_C
	// 0, 1, 2, 3 -> 3, 0, 1, 2
	vpermq $147, V_D, V_D
.endm

.macro UNDIAGONALIZE
	// Restore original 8-byte words order
	vpermq $147, V_B, V_B
	vpermq $78, V_C, V_C
	vpermq $57, V_D, V_D
.endm

.macro ROUND round
	//     Va  Vb  Vc   Vd   X      Y
	// Mix(V0, V4, V8,  V12, m[S0], m[S1])
	// Mix(V1, V5, V9,  V13, m[S2], m[S3])
        // Mix(V2, V6, V10, V14, m[S4], m[S5])
        // Mix(V3, V7, V11, V15, m[S6], m[S7])
	LOAD_MESSAGE_BYTES \round, 0, 2, 4, 6
	MIX_X
	LOAD_MESSAGE_BYTES \round, 1, 3, 5, 7
	MIX_Y

	//     Va  Vb  Vc   Vd   X      Y
	// Mix(V0, V5, V10, V15, m[S8],  m[S9])
	// Mix(V1, V6, V11, V12, m[S10], m[S11])
	// Mix(V2, V7, V8,  V13, m[S12], m[S13])
	// Mix(V3, V4, V9,  V14, m[S14], m[S15])
	DIAGONALIZE
	LOAD_MESSAGE_BYTES \round, 8, 10, 12, 14
	MIX_X
	LOAD_MESSAGE_BYTES \round, 9, 11, 13, 15
	MIX_Y
	UNDIAGONALIZE
.endm

.text
SYM_FUNC_START(blake2b_compress_avx2)
.align 64
	pushq %r12
	pushq %r13
	pushq %r14

	movq 64(STATE), T0
	movq 72(STATE), T1

	vmovdqu (STATE), H_LO
	vmovdqu 32(STATE), H_HI
	vmovdqu 80(STATE), F

	leaq BLAKE2B_IV(%rip), %r10
	vmovdqa (%r10), IV_LO
	vmovdqa 32(%r10), IV_HI

	// Load and duplicate "rotateright 16" helper for packed 256bit register
	leaq ROTATE16_DATA(%rip), %r10
	vbroadcasti128 (%r10), ROTATE16

	// Load and duplicate "rotateright 24" helper for packed 256bit register
	leaq ROTATE24_DATA(%rip), %r10
	vbroadcasti128 (%r10), ROTATE24

	leaq SIGMA_DATA(%rip), SIGMA

.compress_block:
	// Increment 128-bit byte counter ...
	addq STRIDE, T0
	adcq $0, T1

	// ... and pack it with F
	vmovq T0, FT_LO
	vpinsrq $1, T1, FT_LO, FT_LO
	vinserti128 $1, F, FT, FT

	vmovdqa H_LO, V_A
	vmovdqa H_HI, V_B
	vmovdqa IV_LO, V_C
	// This combines:
	// V12 = V12 xor Lo(t)
	// V13 = V13 xor Hi(t)
	// V14 = V14 xor (last_block ? (uint64_t) -1 : 0)
	vpxor IV_HI, FT, V_D

	ROUND 0
	ROUND 1
	ROUND 2
	ROUND 3
	ROUND 4
	ROUND 5
	ROUND 6
	ROUND 7
	ROUND 8
	ROUND 9
	ROUND 10
	ROUND 11

	// H[0..7] = H[0..7] xor V[0..7] xor V[8..15]
	vpxor V_C, V_A, V_A
	vpxor V_D, V_B, V_B
	vpxor H_LO, V_A, H_LO
	vpxor H_HI, V_B, H_HI

	// NBLOCKS--;
	// if (NBLOCKS == 0) goto compress_done;
	subq $1, NBLOCKS
	je .compress_done

	// BUFFER += STRIDE;
	addq STRIDE, BUFFER
	jmp .compress_block

.compress_done:
	// Write out state
	vmovdqu H_LO, (STATE)
	vmovdqu H_HI, 32(STATE)
	movq T0, 64(STATE)
	movq T1, 72(STATE)

	popq %r14
	popq %r13
	popq %r12

	RET
SYM_FUNC_END(blake2b_compress_avx2)
