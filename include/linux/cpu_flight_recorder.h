/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _LINUX_CPU_FLIGHT_RECORDER_H
#define _LINUX_CPU_FLIGHT_RECORDER_H

#include <linux/types.h>
#include <linux/cpumask.h>

struct cpu_flight_state {
	/* SMC / EL3 firmware tracking */
	u32 smc_id;
	void *smc_caller;
	void *smc_parent;
	bool in_smc;

	/* Idle C-state tracking */
	int idle_state;
	bool in_idle;

	/* Kernel exception / SError tracking */
	u32 exception_esr;
	u64 exception_pc;
	bool in_exception;

	/* In-flight IRQ tracking */
	u32 irq_nr;
	bool in_irq;

	/* In-flight OP-TEE message tracking */
	u32 optee_cmd;
	u32 optee_func;
	u32 optee_session;
	u8 optee_uuid[16];
	bool has_optee_info;
};

#ifdef CONFIG_ARM64

void cpu_flight_record_smc_enter(u32 smc_id, void *caller, void *parent);
void cpu_flight_record_smc_exit(void);
void cpu_flight_record_optee_enter(u32 cmd, u32 func, u32 session, const u8 *uuid);
void cpu_flight_record_optee_exit(void);
void cpu_flight_record_idle_enter(int state);
void cpu_flight_record_idle_exit(void);
void cpu_flight_record_exception_enter(u32 esr, u64 pc);
void cpu_flight_record_exception_exit(void);
void cpu_flight_record_irq_enter(u32 irqnr);
void cpu_flight_record_irq_exit(void);

void cpu_flight_recorder_dump_cpu(int cpu);
void cpu_flight_recorder_dump_all(void);
void cpu_flight_recorder_dump_mask(const struct cpumask *mask);

#else /* !CONFIG_ARM64 */

static inline void cpu_flight_record_smc_enter(u32 smc_id, void *caller, void *parent) {}
static inline void cpu_flight_record_smc_exit(void) {}
static inline void cpu_flight_record_optee_enter(u32 cmd, u32 func, u32 session, const u8 *uuid) {}
static inline void cpu_flight_record_optee_exit(void) {}
static inline void cpu_flight_record_idle_enter(int state) {}
static inline void cpu_flight_record_idle_exit(void) {}
static inline void cpu_flight_record_exception_enter(u32 esr, u64 pc) {}
static inline void cpu_flight_record_exception_exit(void) {}
static inline void cpu_flight_record_irq_enter(u32 irqnr) {}
static inline void cpu_flight_record_irq_exit(void) {}

static inline void cpu_flight_recorder_dump_cpu(int cpu) {}
static inline void cpu_flight_recorder_dump_all(void) {}
static inline void cpu_flight_recorder_dump_mask(const struct cpumask *mask) {}

#endif /* CONFIG_ARM64 */

#endif /* _LINUX_CPU_FLIGHT_RECORDER_H */
