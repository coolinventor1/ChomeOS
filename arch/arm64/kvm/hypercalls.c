// SPDX-License-Identifier: GPL-2.0
// Copyright (C) 2019 Arm Ltd.

#include <linux/arm-smccc.h>
#include <linux/kvm_host.h>
#include <linux/cpufreq.h>
#include <linux/jiffies.h>
#include <linux/kernel_stat.h>
#include <linux/sched.h>
#include <linux/spinlock.h>
#include <uapi/linux/sched/types.h>

#include <asm/kvm_emulate.h>

#include <kvm/arm_hypercalls.h>
#include <kvm/arm_psci.h>

struct cpustat_cache {
	struct kernel_cpustat stat;
	u64 total;
	u64 idle;
	u64 jiffies;
	u64 pressure;
};

static DEFINE_SPINLOCK(kvm_cpustat_lock);
static DEFINE_PER_CPU(struct cpustat_cache, kvm_cpustat);

#define PRESSURE_MIN_INTERVAL_MS	100
#define PRESSURE_MAX_INTERVAL_MS	10000

static void kvm_sched_get_pressure(struct kvm_vcpu *vcpu, u64 *val)
{
	struct cpustat_cache *fstat;
	struct kernel_cpustat *curr;
	int cpu = smccc_get_arg1(vcpu);
	u64 total = 0, idle, time, itime;
	unsigned long flags;
	int i;

	/* TODO make it fine grained ... */
	spin_lock_irqsave(&kvm_cpustat_lock, flags);
	fstat = &per_cpu(kvm_cpustat, cpu);

	if (jiffies_64 - fstat->jiffies <
	    msecs_to_jiffies(PRESSURE_MIN_INTERVAL_MS)) {
		val[0] = fstat->pressure;
		spin_unlock_irqrestore(&kvm_cpustat_lock, flags);
		return;
	}

	curr = &fstat->stat;
	kcpustat_cpu_fetch(curr, cpu);

	for (i = 0; i <= CPUTIME_IOWAIT; i++)
		total += curr->cpustat[i];

	/* TODO: multi VM case */
	idle = curr->cpustat[CPUTIME_IDLE] + curr->cpustat[CPUTIME_IOWAIT] +
		curr->cpustat[CPUTIME_GUEST];

	if (!fstat->jiffies || (jiffies_64 - fstat->jiffies >
				msecs_to_jiffies(PRESSURE_MAX_INTERVAL_MS))) {
		val[0] = 0;
	} else {
		time = total - fstat->total;
		itime = idle - fstat->idle;

		val[0] = (time - itime) * 1024 / time;
	}

	fstat->pressure = val[0];
	fstat->idle = idle;
	fstat->total = total;
	fstat->jiffies = jiffies_64;
	spin_unlock_irqrestore(&kvm_cpustat_lock, flags);
}

static void kvm_sched_get_cur_cpufreq(struct kvm_vcpu *vcpu, u64 *val)
{
	unsigned long ret_freq;

	ret_freq = cpufreq_get(task_cpu(current));

	val[0] = ret_freq;
}

static void kvm_sched_set_util(struct kvm_vcpu *vcpu, u64 *val)
{
	struct sched_attr attr = {
		.sched_flags = SCHED_FLAG_UTIL_GUEST,
	};
	int ret;

	attr.sched_util_min = smccc_get_arg1(vcpu);

	ret = sched_setattr_nocheck(current, &attr);

	val[0] = (u64)ret;
}

static void kvm_sched_get_cpufreq_table(struct kvm_vcpu *vcpu, u64 *val)
{
	struct cpufreq_policy *policy;
	u32 idx = smccc_get_arg1(vcpu);

	policy = cpufreq_cpu_get(task_cpu(current));

	if (!policy)
		return;

	val[0] = SMCCC_RET_SUCCESS;
	val[1] = policy->freq_table[idx].frequency;

	cpufreq_cpu_put(policy);
}

int kvm_hvc_call_handler(struct kvm_vcpu *vcpu)
{
	u32 func_id = smccc_get_function(vcpu);
	u64 val[4] = {SMCCC_RET_NOT_SUPPORTED};
	u32 feature;
	gpa_t gpa;

	switch (func_id) {
	case ARM_SMCCC_VERSION_FUNC_ID:
		val[0] = ARM_SMCCC_VERSION_1_1;
		break;
	case ARM_SMCCC_ARCH_FEATURES_FUNC_ID:
		feature = smccc_get_arg1(vcpu);
		switch (feature) {
		case ARM_SMCCC_ARCH_WORKAROUND_1:
			switch (arm64_get_spectre_v2_state()) {
			case SPECTRE_VULNERABLE:
				break;
			case SPECTRE_MITIGATED:
				val[0] = SMCCC_RET_SUCCESS;
				break;
			case SPECTRE_UNAFFECTED:
				val[0] = SMCCC_ARCH_WORKAROUND_RET_UNAFFECTED;
				break;
			}
			break;
		case ARM_SMCCC_ARCH_WORKAROUND_2:
			switch (arm64_get_spectre_v4_state()) {
			case SPECTRE_VULNERABLE:
				break;
			case SPECTRE_MITIGATED:
				/*
				 * SSBS everywhere: Indicate no firmware
				 * support, as the SSBS support will be
				 * indicated to the guest and the default is
				 * safe.
				 *
				 * Otherwise, expose a permanent mitigation
				 * to the guest, and hide SSBS so that the
				 * guest stays protected.
				 */
				if (cpus_have_final_cap(ARM64_SSBS))
					break;
				fallthrough;
			case SPECTRE_UNAFFECTED:
				val[0] = SMCCC_RET_NOT_REQUIRED;
				break;
			}
			break;
		case ARM_SMCCC_ARCH_WORKAROUND_3:
			switch (arm64_get_spectre_bhb_state()) {
			case SPECTRE_VULNERABLE:
				break;
			case SPECTRE_MITIGATED:
				val[0] = SMCCC_RET_SUCCESS;
				break;
			case SPECTRE_UNAFFECTED:
				val[0] = SMCCC_ARCH_WORKAROUND_RET_UNAFFECTED;
				break;
			}
			break;
		case ARM_SMCCC_HV_PV_TIME_FEATURES:
			val[0] = SMCCC_RET_SUCCESS;
			break;
		}
		break;
	case ARM_SMCCC_HV_PV_TIME_FEATURES:
		val[0] = kvm_hypercall_pv_features(vcpu);
		break;
	case ARM_SMCCC_HV_PV_TIME_ST:
		gpa = kvm_init_stolen_time(vcpu);
		if (gpa != GPA_INVALID)
			val[0] = gpa;
		break;
	case ARM_SMCCC_VENDOR_HYP_CALL_UID_FUNC_ID:
		val[0] = ARM_SMCCC_VENDOR_HYP_UID_KVM_REG_0;
		val[1] = ARM_SMCCC_VENDOR_HYP_UID_KVM_REG_1;
		val[2] = ARM_SMCCC_VENDOR_HYP_UID_KVM_REG_2;
		val[3] = ARM_SMCCC_VENDOR_HYP_UID_KVM_REG_3;
		break;
	case ARM_SMCCC_VENDOR_HYP_KVM_FEATURES_FUNC_ID:
		val[0] = BIT(ARM_SMCCC_KVM_FUNC_FEATURES);
		val[ARM_SMCCC_KVM_FUNC_GET_CUR_CPUFREQ / 32] =
			BIT(ARM_SMCCC_KVM_FUNC_GET_CUR_CPUFREQ % 32);
		val[ARM_SMCCC_KVM_FUNC_UTIL_HINT / 32] |=
			BIT(ARM_SMCCC_KVM_FUNC_UTIL_HINT % 32);
		val[ARM_SMCCC_KVM_FUNC_GET_CPUFREQ_TBL / 32] |=
			BIT(ARM_SMCCC_KVM_FUNC_GET_CPUFREQ_TBL % 32);
		val[ARM_SMCCC_KVM_FUNC_GET_PRESSURE / 32] |=
			BIT(ARM_SMCCC_KVM_FUNC_GET_PRESSURE % 32);
		break;
	case ARM_SMCCC_VENDOR_HYP_KVM_GET_CUR_CPUFREQ_FUNC_ID:
		kvm_sched_get_cur_cpufreq(vcpu, val);
		break;
	case ARM_SMCCC_VENDOR_HYP_KVM_UTIL_HINT_FUNC_ID:
		kvm_sched_set_util(vcpu, val);
		break;
	case ARM_SMCCC_VENDOR_HYP_KVM_GET_CPUFREQ_TBL_FUNC_ID:
		kvm_sched_get_cpufreq_table(vcpu, val);
		break;
	case ARM_SMCCC_VENDOR_HYP_KVM_GET_PRESSURE_FUNC_ID:
		kvm_sched_get_pressure(vcpu, val);
		break;
	case ARM_SMCCC_TRNG_VERSION:
	case ARM_SMCCC_TRNG_FEATURES:
	case ARM_SMCCC_TRNG_GET_UUID:
	case ARM_SMCCC_TRNG_RND32:
	case ARM_SMCCC_TRNG_RND64:
		return kvm_trng_call(vcpu);
	default:
		return kvm_psci_call(vcpu);
	}

	smccc_set_retval(vcpu, val[0], val[1], val[2], val[3]);
	return 1;
}
