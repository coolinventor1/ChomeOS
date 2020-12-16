// SPDX-License-Identifier: GPL-2.0-only

/*
 * Key Locker feature check and support the internal key
 */

#include <linux/random.h>

#include <asm/keylocker.h>
#include <asm/fpu/types.h>
#include <asm/fpu/api.h>

bool check_keylocker_readiness(void)
{
	u32 eax, ebx, ecx, edx;

	cpuid_count(KEYLOCKER_CPUID, 0, &eax, &ebx, &ecx, &edx);
	/* BIOS may not enable it on some systems. */
	if (!(ebx & KEYLOCKER_CPUID_EBX_AESKLE)) {
		pr_debug("x86/keylocker: not fully enabled\n");
		return false;
	}

	return true;
}

/* Load Internal (Wrapping) Key */
#define LOADIWKEY		".byte 0xf3,0x0f,0x38,0xdc,0xd1"
#define LOADIWKEY_NUM_OPERANDS	3

static struct key {
	struct reg_128_bit value[LOADIWKEY_NUM_OPERANDS];
} keydata;

void make_keylocker_data(void)
{
	int i;

	for (i = 0; i < LOADIWKEY_NUM_OPERANDS; i++)
		get_random_bytes(&keydata.value[i], sizeof(struct reg_128_bit));
}

void invalidate_keylocker_data(void)
{
	memset(&keydata.value, 0, sizeof(struct reg_128_bit) * LOADIWKEY_NUM_OPERANDS);
}

#define USE_SWKEY	0

bool load_keylocker(void)
{
	struct reg_128_bit zeros = { 0 };
	u32 keysrc = USE_SWKEY;
	bool err = true;

	kernel_fpu_begin();

	asm volatile ("movdqu %0, %%xmm0; movdqu %1, %%xmm1; movdqu %2, %%xmm2;"
		      :: "m"(keydata.value[0]),
			 "m"(keydata.value[1]),
			 "m"(keydata.value[2]));

	asm volatile (LOADIWKEY CC_SET(z) : CC_OUT(z) (err) : "a"(keysrc));

	asm volatile ("movdqu %0, %%xmm0; movdqu %0, %%xmm1; movdqu %0, %%xmm2;"
		      :: "m"(zeros));

	kernel_fpu_end();

	return err ? false : true;
}
