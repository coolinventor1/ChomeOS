/* SPDX-License-Identifier: GPL-2.0-only */

#ifndef _ASM_KEYLOCKER_H
#define _ASM_KEYLOCKER_H

#ifndef __ASSEMBLY__

#include <linux/bits.h>
#include <asm/msr.h>

#define KEYLOCKER_CPUID                0x019
#define KEYLOCKER_CPUID_EAX_SUPERVISOR BIT(0)
#define KEYLOCKER_CPUID_EBX_AESKLE     BIT(0)
#define KEYLOCKER_CPUID_EBX_WIDE       BIT(2)
#define KEYLOCKER_CPUID_EBX_BACKUP     BIT(4)
#define KEYLOCKER_CPUID_ECX_RAND       BIT(1)

bool check_keylocker_readiness(void);

bool load_keylocker(void);

void make_keylocker_data(bool use_hwrand);
#ifdef CONFIG_X86_KEYLOCKER
void invalidate_keylocker_data(void);
#else
#define invalidate_keylocker_data() do { } while (0)
#endif

static inline u64 read_keylocker_backup_status(void)
{
	u64 status;

	rdmsrl(MSR_IA32_IWKEYBACKUP_STATUS, status);
	return status;
}

void backup_keylocker(void);
bool copy_keylocker(void);

#endif /*__ASSEMBLY__ */
#endif /* _ASM_KEYLOCKER_H */
