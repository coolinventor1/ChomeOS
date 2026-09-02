// SPDX-License-Identifier: GPL-2.0
/*
 * Low-overhead Per-CPU Flight State Recorder and Diagnostics for ARM64
 */

#include <linux/cpu_flight_recorder.h>
#include <linux/kernel.h>
#include <linux/percpu.h>
#include <linux/sched.h>
#include <linux/sched/clock.h>
#include <linux/smp.h>
#include <linux/nmi.h>
#include <linux/delay.h>
#include <linux/time64.h>
#include <linux/string.h>
#include <linux/init.h>
#include <linux/irqchip/arm-gic-v3.h>
#include <linux/arm-smccc.h>
#include <asm/arch_timer.h>

DEFINE_PER_CPU(struct cpu_flight_state, cpu_flight_states);
EXPORT_PER_CPU_SYMBOL(cpu_flight_states);

static bool cpu_flight_ready __read_mostly;

void cpu_flight_record_smc_enter(u32 smc_id, void *caller, void *parent)
{
	struct cpu_flight_state *st;

	if (unlikely(!cpu_flight_ready))
		return;

	st = this_cpu_ptr(&cpu_flight_states);
	st->smc_id = smc_id;
	st->smc_caller = caller;
	st->smc_parent = parent;
	st->in_smc = true;
}
EXPORT_SYMBOL(cpu_flight_record_smc_enter);

void cpu_flight_record_smc_exit(void)
{
	struct cpu_flight_state *st;

	if (unlikely(!cpu_flight_ready))
		return;

	st = this_cpu_ptr(&cpu_flight_states);
	st->in_smc = false;
}
EXPORT_SYMBOL(cpu_flight_record_smc_exit);

void cpu_flight_record_optee_enter(u32 cmd, u32 func, u32 session, const u8 *uuid)
{
	struct cpu_flight_state *st;

	if (unlikely(!cpu_flight_ready))
		return;

	st = this_cpu_ptr(&cpu_flight_states);
	st->optee_cmd = cmd;
	st->optee_func = func;
	st->optee_session = session;
	if (uuid)
		memcpy(st->optee_uuid, uuid, 16);
	else
		memset(st->optee_uuid, 0, 16);
	st->has_optee_info = true;
}
EXPORT_SYMBOL(cpu_flight_record_optee_enter);

void cpu_flight_record_optee_exit(void)
{
	struct cpu_flight_state *st;

	if (unlikely(!cpu_flight_ready))
		return;

	st = this_cpu_ptr(&cpu_flight_states);
	st->has_optee_info = false;
}
EXPORT_SYMBOL(cpu_flight_record_optee_exit);

void cpu_flight_record_idle_enter(int state)
{
	struct cpu_flight_state *st;

	if (unlikely(!cpu_flight_ready))
		return;

	st = this_cpu_ptr(&cpu_flight_states);
	st->idle_state = state;
	st->in_idle = true;
}
EXPORT_SYMBOL(cpu_flight_record_idle_enter);

void cpu_flight_record_idle_exit(void)
{
	struct cpu_flight_state *st;

	if (unlikely(!cpu_flight_ready))
		return;

	st = this_cpu_ptr(&cpu_flight_states);
	st->in_idle = false;
}
EXPORT_SYMBOL(cpu_flight_record_idle_exit);

void cpu_flight_record_exception_enter(u32 esr, u64 pc)
{
	struct cpu_flight_state *st;

	if (unlikely(!cpu_flight_ready))
		return;

	st = this_cpu_ptr(&cpu_flight_states);
	st->exception_esr = esr;
	st->exception_pc = pc;
	st->in_exception = true;
}
EXPORT_SYMBOL(cpu_flight_record_exception_enter);

void cpu_flight_record_exception_exit(void)
{
	struct cpu_flight_state *st;

	if (unlikely(!cpu_flight_ready))
		return;

	st = this_cpu_ptr(&cpu_flight_states);
	st->in_exception = false;
}
EXPORT_SYMBOL(cpu_flight_record_exception_exit);

void cpu_flight_record_irq_enter(u32 irqnr)
{
	struct cpu_flight_state *st;

	if (unlikely(!cpu_flight_ready))
		return;

	st = this_cpu_ptr(&cpu_flight_states);
	st->irq_nr = irqnr;
	st->in_irq = true;
}
EXPORT_SYMBOL(cpu_flight_record_irq_enter);

void cpu_flight_record_irq_exit(void)
{
	struct cpu_flight_state *st;

	if (unlikely(!cpu_flight_ready))
		return;

	st = this_cpu_ptr(&cpu_flight_states);
	st->in_irq = false;
}
EXPORT_SYMBOL(cpu_flight_record_irq_exit);

/* Wrappers for low-level smc assembly calls */

asmlinkage void __arm_smccc_smc_raw(unsigned long a0, unsigned long a1,
				    unsigned long a2, unsigned long a3,
				    unsigned long a4, unsigned long a5,
				    unsigned long a6, unsigned long a7,
				    struct arm_smccc_res *res,
				    struct arm_smccc_quirk *quirk);

void __arm_smccc_smc(unsigned long a0, unsigned long a1,
		     unsigned long a2, unsigned long a3,
		     unsigned long a4, unsigned long a5,
		     unsigned long a6, unsigned long a7,
		     struct arm_smccc_res *res,
		     struct arm_smccc_quirk *quirk)
{
	cpu_flight_record_smc_enter(a0, (void *)_RET_IP_, __builtin_return_address(1));
	__arm_smccc_smc_raw(a0, a1, a2, a3, a4, a5, a6, a7, res, quirk);
	cpu_flight_record_smc_exit();
}
EXPORT_SYMBOL(__arm_smccc_smc);

asmlinkage void arm_smccc_1_2_smc_raw(const struct arm_smccc_1_2_regs *args,
				      struct arm_smccc_1_2_regs *res);

void arm_smccc_1_2_smc(const struct arm_smccc_1_2_regs *args,
		       struct arm_smccc_1_2_regs *res)
{
	if (args)
		cpu_flight_record_smc_enter(args->a0, (void *)_RET_IP_, __builtin_return_address(1));
	arm_smccc_1_2_smc_raw(args, res);
	if (args)
		cpu_flight_record_smc_exit();
}
EXPORT_SYMBOL(arm_smccc_1_2_smc);

static const char *smc_name(u32 smc_id)
{
	switch (smc_id) {
	case 0x84000000:
	case 0xc4000000: return "PSCI_VERSION";
	case 0x84000001:
	case 0xc4000001: return "PSCI_CPU_SUSPEND";
	case 0x84000002:
	case 0xc4000002: return "PSCI_CPU_OFF";
	case 0x84000003:
	case 0xc4000003: return "PSCI_CPU_ON";
	case 0x84000004:
	case 0xc4000004: return "PSCI_AFFINITY_INFO";
	case 0x84000005:
	case 0xc4000005: return "PSCI_MIGRATE";
	case 0x84000006:
	case 0xc4000006: return "PSCI_SYSTEM_OFF";
	case 0x84000007:
	case 0xc4000007: return "PSCI_SYSTEM_RESET";
	case 0x84000008:
	case 0xc4000008: return "PSCI_CPU_FREEZE";
	case 0x84000009:
	case 0xc4000009: return "PSCI_SYSTEM_RESET2";
	case 0x32000003: return "OPTEE_SMC_CALL_RETURN_FROM_RPC";
	case 0x32000004: return "OPTEE_SMC_CALL_WITH_ARG";
	case 0x32000013: return "OPTEE_SMC_CALL_WITH_REGD_ARG";
	default:
		if ((smc_id & 0x3f000000) == 0x02000000)
			return "ARM_SMCCC_SIP_CALL";
		if ((smc_id & 0x3f000000) == 0x32000000)
			return "OPTEE_SMC_CALL";
		return "UNKNOWN_SMC";
	}
}

static const char *optee_cmd_name(u32 cmd)
{
	switch (cmd) {
	case 0: return "OPEN_SESSION";
	case 1: return "INVOKE_COMMAND";
	case 2: return "CLOSE_SESSION";
	case 3: return "CANCEL";
	case 4: return "REGISTER_SHM";
	case 5: return "UNREGISTER_SHM";
	case 6: return "DO_BOTTOM_HALF";
	case 7: return "STOP_ASYNC_NOTIF";
	default: return "UNKNOWN_CMD";
	}
}

void cpu_flight_recorder_dump_cpu(int cpu)
{
	struct cpu_flight_state *st;
	u32 waker = 0, ispendr = 0, isactiver = 0;
	bool has_gic;

	st = per_cpu_ptr(&cpu_flight_states, cpu);

	pr_err("[cpu%d state] online=%d\n", cpu, cpu_online(cpu));

	/* 1. GIC Redistributor MMIO state */
	has_gic = gic_read_rdist_state(cpu, &waker, &ispendr, &isactiver);
	if (has_gic) {
		if (!cpu_online(cpu))
			pr_err("[cpu%d state] GIC Redistributor: offline core (ProcSleep=%d ChildrenAsleep=%d, WAKER=0x%08x)\n",
				 cpu,
				 !!(waker & GICR_WAKER_ProcessorSleep),
				 !!(waker & GICR_WAKER_ChildrenAsleep),
				 waker);
		else if (waker & (GICR_WAKER_ProcessorSleep | GICR_WAKER_ChildrenAsleep))
			pr_err("[cpu%d state] GIC Hardware: Core ASLEEP / POWER-COLLAPSED (ProcSleep=%d ChildrenAsleep=%d, WAKER=0x%08x)\n",
				 cpu,
				 !!(waker & GICR_WAKER_ProcessorSleep),
				 !!(waker & GICR_WAKER_ChildrenAsleep),
				 waker);
		else
			pr_err("[cpu%d state] GIC Hardware: Core Awake (ProcSleep=0, ChildrenAsleep=0)\n",
				 cpu);

		if (ispendr & 0x7f) {
			pr_err("[cpu%d state] Pending IPIs: [%s%s%s%s%s%s%s] (ISPENDR0=0x%08x)\n",
				 cpu,
				 (ispendr & BIT(0)) ? "IPI_RESCHED " : "",
				 (ispendr & BIT(1)) ? "IPI_CALL_FUNC " : "",
				 (ispendr & BIT(2)) ? "IPI_CPU_STOP " : "",
				 (ispendr & BIT(3)) ? "IPI_CPU_STOP_NMI " : "",
				 (ispendr & BIT(4)) ? "IPI_TIMER " : "",
				 (ispendr & BIT(5)) ? "IPI_IRQ_WORK " : "",
				 (ispendr & BIT(6)) ? "IPI_CPU_BACKTRACE " : "",
				 ispendr);
		} else {
			pr_err("[cpu%d state] Pending IPIs: none\n", cpu);
		}
	}

	/* 2. In-flight IRQ */
	if (st->in_irq) {
		const char *irq_name = gic_get_irq_name(st->irq_nr);

		pr_err("[cpu%d state] Active IRQ:   %u%s%s%s\n",
			 cpu,
			 st->irq_nr,
			 irq_name ? " (" : "",
			 irq_name ? irq_name : "",
			 irq_name ? ")" : "");
	} else if (isactiver) {
		pr_err("[cpu%d state] Active IRQ:   hardware INTID in GIC (ISACTIVER0=0x%08x)\n",
			 cpu, isactiver);
	} else {
		pr_err("[cpu%d state] Active IRQ:   none\n", cpu);
	}

	/* 3. In-flight SMC */
	if (st->in_smc) {
		if (st->smc_parent)
			pr_err("[cpu%d state] [!] IN EL3 FIRMWARE: %s (SMC 0x%08x) via %pS (%pS)\n",
				 cpu, smc_name(st->smc_id), st->smc_id, st->smc_parent, st->smc_caller);
		else
			pr_err("[cpu%d state] [!] IN EL3 FIRMWARE: %s (SMC 0x%08x) via %pS\n",
				 cpu, smc_name(st->smc_id), st->smc_id, st->smc_caller);

		if (st->has_optee_info) {
			pr_err("[cpu%d state]     -> OP-TEE Msg: cmd=%u (%s) session=0x%x func=0x%x UUID=%pUl\n",
				 cpu, st->optee_cmd, optee_cmd_name(st->optee_cmd),
				 st->optee_session, st->optee_func, st->optee_uuid);
		}

		if (ispendr & 0x7f)
			pr_err("[cpu%d state]     -> Core has unserved IPIs waiting in GIC hardware but is stuck in EL3!\n",
				 cpu);
	}

	/* 4. In-flight Idle */
	if (st->in_idle) {
		pr_err("[cpu%d state] [!] CURRENTLY IN IDLE: State %d (WFI)\n",
			 cpu, st->idle_state);
		if (ispendr & 0x7f)
			pr_err("[cpu%d state]     -> Core has unserved IPIs waiting in GIC hardware but did not wake from WFI!\n",
				 cpu);
	}

	/* 5. In-flight Exception */
	if (st->in_exception)
		pr_err("[cpu%d state] [!] TRAPPED IN KERNEL EXCEPTION: ESR 0x%08x at PC %pB (%pS)\n",
			 cpu, st->exception_esr, (void *)st->exception_pc, (void *)st->exception_pc);
}
EXPORT_SYMBOL(cpu_flight_recorder_dump_cpu);

void cpu_flight_recorder_dump_mask(const struct cpumask *mask)
{
	int cpu;

	for_each_cpu(cpu, mask)
		cpu_flight_recorder_dump_cpu(cpu);
}
EXPORT_SYMBOL(cpu_flight_recorder_dump_mask);

void cpu_flight_recorder_dump_all(void)
{
	static atomic_t dumped = ATOMIC_INIT(0);
	int cpu;

	if (atomic_xchg(&dumped, 1))
		return;

	pr_err("**************** ALL-CPU FLIGHT RECORDER DUMP ****************\n");
	for_each_possible_cpu(cpu)
		cpu_flight_recorder_dump_cpu(cpu);
	pr_err("**************************************************************\n");
}
EXPORT_SYMBOL(cpu_flight_recorder_dump_all);

static int __init cpu_flight_recorder_init(void)
{
	cpu_flight_ready = true;
	pr_info("cpu_flight_recorder: initialized (scalar mode)\n");
	return 0;
}
early_initcall(cpu_flight_recorder_init);
