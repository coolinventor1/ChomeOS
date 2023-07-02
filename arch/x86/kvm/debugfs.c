// SPDX-License-Identifier: GPL-2.0-only
/*
 * Kernel-based Virtual Machine driver for Linux
 *
 * Copyright 2016 Red Hat, Inc. and/or its affiliates.
 */
#include <linux/kvm_host.h>
#include <linux/debugfs.h>
#include "lapic.h"

static int vcpu_get_timer_advance_ns(void *data, u64 *val)
{
	struct kvm_vcpu *vcpu = (struct kvm_vcpu *) data;
	*val = vcpu->arch.apic->lapic_timer.timer_advance_ns;
	return 0;
}

DEFINE_SIMPLE_ATTRIBUTE(vcpu_timer_advance_ns_fops, vcpu_get_timer_advance_ns, NULL, "%llu\n");

static int vcpu_get_kvm_apic_id(void *data, u64 *val)
{
	struct kvm_vcpu *vcpu = (struct kvm_vcpu *) data;
	struct kvm_lapic *apic = vcpu->arch.apic;
	enum lapic_mode mode = kvm_get_apic_mode(vcpu);

	switch (mode) {
	case LAPIC_MODE_XAPIC:
		*val = kvm_xapic_id(apic);
		break;
	case LAPIC_MODE_X2APIC:
		*val = apic->vcpu->vcpu_id;
		break;
	case LAPIC_MODE_DISABLED:
	case LAPIC_MODE_INVALID:
	default:
		return -EINVAL;
	}

	return 0;
}

DEFINE_SIMPLE_ATTRIBUTE(vcpu_kvm_apic_id_fops, vcpu_get_kvm_apic_id, NULL, "%llu\n");

static int vcpu_get_tsc_offset(void *data, u64 *val)
{
	struct kvm_vcpu *vcpu = (struct kvm_vcpu *) data;
	*val = vcpu->arch.tsc_offset;
	return 0;
}

DEFINE_SIMPLE_ATTRIBUTE(vcpu_tsc_offset_fops, vcpu_get_tsc_offset, NULL, "%lld\n");

static int vcpu_get_tsc_scaling_ratio(void *data, u64 *val)
{
	struct kvm_vcpu *vcpu = (struct kvm_vcpu *) data;
	*val = vcpu->arch.tsc_scaling_ratio;
	return 0;
}

DEFINE_SIMPLE_ATTRIBUTE(vcpu_tsc_scaling_fops, vcpu_get_tsc_scaling_ratio, NULL, "%llu\n");

static int vcpu_get_tsc_scaling_frac_bits(void *data, u64 *val)
{
	*val = kvm_tsc_scaling_ratio_frac_bits;
	return 0;
}

DEFINE_SIMPLE_ATTRIBUTE(vcpu_tsc_scaling_frac_fops, vcpu_get_tsc_scaling_frac_bits, NULL, "%llu\n");

static int vcpu_get_hw_tsc_khz(void *data, u64 *val)
{
	struct kvm_vcpu *vcpu = (struct kvm_vcpu *) data;
	*val = vcpu->arch.hw_tsc_khz;
	return 0;
}

DEFINE_SIMPLE_ATTRIBUTE(vcpu_hw_tsc_khz_fops, vcpu_get_hw_tsc_khz, NULL, "%llu\n");

static int vcpu_get_virtual_tsc_khz(void *data, u64 *val)
{
	struct kvm_vcpu *vcpu = (struct kvm_vcpu *) data;
	*val = vcpu->arch.virtual_tsc_khz;
	return 0;
}

DEFINE_SIMPLE_ATTRIBUTE(vcpu_virtual_tsc_khz_fops, vcpu_get_virtual_tsc_khz, NULL, "%llu\n");

void kvm_arch_create_vcpu_debugfs(struct kvm_vcpu *vcpu, struct dentry *debugfs_dentry)
{
	debugfs_create_file("tsc-offset", 0444, debugfs_dentry, vcpu,
			    &vcpu_tsc_offset_fops);
	debugfs_create_file("hw-tsc-khz", 0444, debugfs_dentry, vcpu,
			    &vcpu_hw_tsc_khz_fops);

	if (lapic_in_kernel(vcpu)) {
		debugfs_create_file("lapic_timer_advance_ns", 0444,
				    debugfs_dentry, vcpu,
				    &vcpu_timer_advance_ns_fops);
		debugfs_create_file("kvm_apic_id", 0444,
				    debugfs_dentry, vcpu,
				    &vcpu_kvm_apic_id_fops);
	}

	if (kvm_has_tsc_control) {
		debugfs_create_file("tsc-scaling-ratio", 0444,
				    debugfs_dentry, vcpu,
				    &vcpu_tsc_scaling_fops);
		debugfs_create_file("tsc-scaling-ratio-frac-bits", 0444,
				    debugfs_dentry, vcpu,
				    &vcpu_tsc_scaling_frac_fops);
		debugfs_create_file("virtual-tsc-khz", 0444,
				    debugfs_dentry, vcpu,
				    &vcpu_virtual_tsc_khz_fops);
	}
}
