#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/version.h>
#include <linux/printk.h>
#include <linux/pid.h>
#include <linux/sched.h>
#include <linux/sched/deadline.h>
#include <uapi/linux/sched/types.h>

#include "pvsched-host.h"

char *sched_policy[] = {
	"SCHED_NORMAL",
	"SCHED_FIFO",
	"SCHED_RR",
	"SCHED_BATCH",
	"RESERVED",
	"SCHED_IDLE",
	"SCHED_DEADLINE"
};

/*
 * copied from kernel/sched/core.c:__normal_prio()
 */
static inline int __sched_normal_prio(u8 sched_policy, u8 rt_prio, s8 sched_nice)
{
	int prio;

	if (sched_policy == SCHED_DEADLINE)
		prio = MAX_DL_PRIO - 1;
	else if (sched_policy == SCHED_FIFO || sched_policy == SCHED_RR)
		prio = MAX_RT_PRIO - 1 - rt_prio;
	else
		prio = NICE_TO_PRIO(sched_nice);

	return prio;
}

static int set_vcpu_task_prio(unsigned int vcpu_pid, struct sched_attr *attr)
{
	struct pid *pid;
	struct task_struct *vcpu_task;
	int ret = 0;
	int curr_prio, next_prio;

	rcu_read_lock();
	pid = find_get_pid(vcpu_pid);
	if (pid)
		vcpu_task = get_pid_task(pid, PIDTYPE_PID);
	rcu_read_unlock();
	if (vcpu_task == NULL) {
		trace_printk("vcpu(pid=%u): failed to get the vcpu task_struct!\n", vcpu_pid);
		return -1;
	}

	/*
	 * Change task prioity only if the requested prio is not same as current prio.
	 */
	curr_prio = __sched_normal_prio(vcpu_task->policy, vcpu_task->rt_priority, task_nice(vcpu_task));
	next_prio = __sched_normal_prio(attr->sched_policy, attr->sched_priority, attr->sched_nice);

	if (curr_prio != next_prio) {
		ret = sched_setattr_pi_nocheck(vcpu_task, attr, false);
	} else {
		trace_printk("curr_prio=%d, next_prio=%d, ignore!\n", curr_prio, next_prio);
		ret = 1;
	}
	put_task_struct(vcpu_task);

	if (ret < 0) {
		trace_printk("vcpu(pid=%u): sched_settatr failed!\n", vcpu_pid);
	}
	return ret;
}

void vcpu_boost_kerncs(struct pvsched_vcpu *vcpu, bool intr_boost)
{
	union vcpu_sched *sched;
	struct sched_attr attr = { 0 };

	if (!vcpu)
		return;

	sched = vcpu->sched;

	if (!sched->guest_area.kern_cs && !intr_boost)
		return;

	trace_printk("vcpu(id=%u, pid=%u) guest request: kern_cs=%u, intr_boost=%d\n",
		    vcpu->vcpu_id, vcpu->vcpu_pid, sched->guest_area.kern_cs,
		    intr_boost);

	attr.sched_policy = PVSCHED_KERNCS_SCHED_POLICY;
	attr.sched_nice = 0;
	attr.sched_priority = PVSCHED_KERNCS_RTPRIO;

	if (!set_vcpu_task_prio(vcpu->vcpu_pid, &attr)) {
		sched->host_area.sched_policy = attr.sched_policy;
		sched->host_area.nice = attr.sched_nice;
		sched->host_area.rt_prio = attr.sched_priority;
		sched->host_area.intr_boost = intr_boost;
	}
}

void vcpu_adjust_prio(struct pvsched_vcpu *vcpu)
{
	union vcpu_sched *sched;
	struct sched_attr attr = { 0 };

	if (!vcpu)
		return;

	sched = vcpu->sched;
	trace_printk("vcpu(id=%u, pid=%u) guest request: policy: %s, rt_prio=%u, nice=%d, kern_cs=%u\n",
		    vcpu->vcpu_id, vcpu->vcpu_pid,
		    sched_policy[sched->guest_area.sched_policy], sched->guest_area.rt_prio,
		    sched->guest_area.nice, sched->guest_area.kern_cs);

	if (sched->guest_area.kern_cs) {
		vcpu_boost_kerncs(vcpu, false);
		return;
	}

	attr.sched_policy = sched->guest_area.sched_policy;
	attr.sched_nice = sched->guest_area.nice;
	attr.sched_priority = sched->guest_area.rt_prio;
	sched->host_area.intr_boost = 0;

	if (!set_vcpu_task_prio(vcpu->vcpu_pid, &attr)) {
		sched->host_area.sched_policy = attr.sched_policy;
		sched->host_area.nice = attr.sched_nice;
		sched->host_area.rt_prio = attr.sched_priority;
	}
}

