#pragma once
#include <linux/hashtable.h>

#define PVSCHED_KERNCS_RTPRIO		10
#define PVSCHED_KERNCS_SCHED_POLICY	SCHED_RR

union vcpu_sched {
	struct {
		struct {
			u8 kern_cs;
			u8 sched_policy;
			s8 nice;
			u8 rt_prio;
		} guest_area;
		struct {
			u8 intr_boost;
			u8 sched_policy;
			u8 nice;
			u8 rt_prio;
		} host_area;
		u32 vcpu_id;
		u32 vcpu_pid;
	};
	u32 pad[4];
};

struct pvsched_vcpu {
	unsigned vm_id;
	unsigned vcpu_id;
	unsigned vcpu_pid;
	union vcpu_sched *sched;
	struct hlist_node node;
};

struct pvsched_vm_pages {
	struct page **mapped_pages;
	size_t offset;
	unsigned nr_pages;
};

struct pvsched_vm {
	unsigned vm_id;
	unsigned nr_vcpus;
	struct pvsched_vm_pages vm_pages;
	struct pvsched_vcpu *vcpus;
	union vcpu_sched *vcpu_sched_base;
	struct list_head vms_list;
};

#define PVSCHED_MAX_VMPAGES	2
#define PVSCHED_MAX_HTABLE_BITS	8

struct pvsched_vms {
	int nr_vms;
	struct list_head	vms_list_head;
	spinlock_t		vms_lock;
	DECLARE_HASHTABLE(pvsched_vcpus, PVSCHED_MAX_HTABLE_BITS);
};

struct pvsched_info {
	u32 vm_id;
	u32 nr_vcpus;
	u64 vcpu_sched_base;
};

#define PVSCHED_IOCTL	'\xF0'

#define PVSCHED_IOCTL_SET_INFO _IOW(PVSCHED_IOCTL, 0, struct pvsched_info)
#define PVSCHED_IOCTL_UNSET_INFO _IOW(PVSCHED_IOCTL, 1, struct pvsched_info)

struct pvsched_vms *pvsched_vms_init(void);
void pvsched_vms_free(struct pvsched_vms *vms);

struct pvsched_vm *pvsched_vm_init(struct pvsched_vms *vms,
		unsigned int vm_id, unsigned long uaddr, u32 nr_vcpus);
void pvsched_vm_free(struct pvsched_vms *vms, unsigned int vm_id);
void pvsched_print_vm(struct pvsched_vm *vm);

struct pvsched_vcpu *pvsched_vcpus_get_vcpu(struct pvsched_vms *vms,
		unsigned int vcpu_pid);

int pvsched_attach_kvm_tracepoints(struct pvsched_vms *vms);
int pvsched_detach_kvm_tracepoints(struct pvsched_vms *vms);

void vcpu_adjust_prio(struct pvsched_vcpu *vcpu);
void vcpu_boost_kerncs(struct pvsched_vcpu *vcpu, bool intr_boost);
