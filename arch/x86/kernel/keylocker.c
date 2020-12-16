// SPDX-License-Identifier: GPL-2.0-only

/*
 * Key Locker feature check and support the internal key
 */

#include <linux/random.h>
#include <linux/acpi.h>
#include <linux/delay.h>

#include <asm/keylocker.h>
#include <asm/fpu/types.h>
#include <asm/fpu/api.h>

static bool keybackup_available;

bool check_keylocker_readiness(void)
{
	u32 eax, ebx, ecx, edx;

	cpuid_count(KEYLOCKER_CPUID, 0, &eax, &ebx, &ecx, &edx);
	/* BIOS may not enable it on some systems. */
	if (!(ebx & KEYLOCKER_CPUID_EBX_AESKLE)) {
		pr_debug("x86/keylocker: not fully enabled\n");
		return false;
	}

	keybackup_available = (ebx & KEYLOCKER_CPUID_EBX_BACKUP);
	/* Internal Key backup is essential with S3/4 states */
	if (!keybackup_available &&
	    (acpi_sleep_state_supported(ACPI_STATE_S3) ||
	     acpi_sleep_state_supported(ACPI_STATE_S4))) {
		pr_debug("x86/keylocker: no key backup support with possible S3/4\n");
		return false;
	}
	return true;
}

/* Load Internal (Wrapping) Key */
#define LOADIWKEY		".byte 0xf3,0x0f,0x38,0xdc,0xd1"
#define LOADIWKEY_NUM_OPERANDS	3

static struct key {
	bool valid;
	struct reg_128_bit value[LOADIWKEY_NUM_OPERANDS];
} keydata;

void make_keylocker_data(void)
{
	int i;

	for (i = 0; i < LOADIWKEY_NUM_OPERANDS; i++)
		get_random_bytes(&keydata.value[i], sizeof(struct reg_128_bit));

	keydata.valid = true;
}

void invalidate_keylocker_data(void)
{
	memset(&keydata.value, 0, sizeof(struct reg_128_bit) * LOADIWKEY_NUM_OPERANDS);

	keydata.valid = false;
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

void backup_keylocker(void)
{
	if (keybackup_available)
		wrmsrl(MSR_IA32_COPY_LOCAL_TO_PLATFORM, 1);
}

#define KEYRESTORE_RETRY	1

bool copy_keylocker(void)
{
	bool copied = false;
	int i;

	/* Use valid key data when available */
	if (keydata.valid)
		return load_keylocker();

	if (!keybackup_available)
		return copied;

	wrmsrl(MSR_IA32_COPY_PLATFORM_TO_LOCAL, 1);

	for (i = 0; (i <= KEYRESTORE_RETRY) && !copied; i++) {
		u64 status;

		if (i)
			udelay(1);
		rdmsrl(MSR_IA32_COPY_STATUS, status);
		copied = status & BIT(0) ? true : false;
	}

	return copied;
}
