#include <linux/trace_events.h>

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/version.h>
#include <linux/printk.h>

#include <trace/events/kvm_pvsched.h>

#include "pvsched-host.h"

static void vcpu_vmentry_callback(void *data, unsigned int vcpu_id, unsigned int vcpu_pid)
{
}

static void vcpu_vmexit_callback(void *data, unsigned int vcpu_id, unsigned int vcpu_pid)
{
	struct pvsched_vms *vms = (struct pvsched_vms *)data;
	struct pvsched_vcpu *vcpu = pvsched_vcpus_get_vcpu(vms, vcpu_pid);
	if (vcpu) {
		vcpu_adjust_prio(vcpu);
	} else {
		trace_printk("vcpu[id=%d, pid=%d) not in the list!\n", vcpu_id, vcpu_pid);
	}
}

static void vcpu_inject_intr_callback(void *data, unsigned int vcpu_id, unsigned int vcpu_pid)
{
	struct pvsched_vms *vms = (struct pvsched_vms *)data;
	struct pvsched_vcpu *vcpu = pvsched_vcpus_get_vcpu(vms, vcpu_pid);
	trace_printk("id=%u, pid=%u\n", vcpu_id, vcpu_pid);
	if (vcpu) {
		vcpu_boost_kerncs(vcpu, true);
	} else {
		trace_printk("vcpu[id=%d, pid=%d] not in the list!\n", vcpu_id, vcpu_pid);
	}
}

static void vcpu_halt_callback(void *data, unsigned int vcpu_id, unsigned int vcpu_pid)
{
	trace_printk("id=%u, pid=%u\n", vcpu_id, vcpu_pid);
	vcpu_inject_intr_callback(data, vcpu_id, vcpu_pid);
}


int pvsched_attach_kvm_tracepoints(struct pvsched_vms *vms)
{
	register_trace_paravirt_vmentry(vcpu_vmentry_callback, vms);
	register_trace_paravirt_vmexit(vcpu_vmexit_callback, vms);
	register_trace_paravirt_vcpu_halt(vcpu_halt_callback, vms);
	register_trace_paravirt_vcpu_inject_intr(vcpu_inject_intr_callback, vms);
	return 0;
}

int pvsched_detach_kvm_tracepoints(struct pvsched_vms *vms)
{
	unregister_trace_paravirt_vmentry(vcpu_vmentry_callback, vms);
	unregister_trace_paravirt_vmexit(vcpu_vmexit_callback, vms);
	unregister_trace_paravirt_vcpu_halt(vcpu_halt_callback, vms);
	unregister_trace_paravirt_vcpu_inject_intr(vcpu_inject_intr_callback, vms);
	return 0;
}
