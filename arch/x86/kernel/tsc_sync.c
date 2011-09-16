/*
 * check TSC synchronization.
 *
 * Copyright (C) 2006, Red Hat, Inc., Ingo Molnar
 *
 * We check whether all boot CPUs have their TSC's synchronized,
 * print a warning if not and turn off the TSC clock-source.
 *
 * The warp-check is point-to-point between two CPUs, the CPU
 * initiating the bootup is the 'source CPU', the freshly booting
 * CPU is the 'target CPU'.
 *
 * Only two CPUs may participate - they can enter in any order.
 * ( The serial nature of the boot logic and the CPU hotplug lock
 *   protects against more than 2 CPUs entering this code. )
 */
#include <linux/spinlock.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/smp.h>
#include <linux/nmi.h>
#include <asm/tsc.h>
#include <asm/tsc_sync.h>
#include <asm/idle.h>

/*
 * Entry/exit counters that make sure that both CPUs
 * run the measurement code at once:
 */
static __cpuinitdata atomic_t start_count;
static __cpuinitdata atomic_t stop_count;

/*
 * We use a raw spinlock in this exceptional case, because
 * we want to have the fastest, inlined, non-debug version
 * of a critical section, to be able to prove TSC time-warps:
 */
static __cpuinitdata arch_spinlock_t sync_lock = __ARCH_SPIN_LOCK_UNLOCKED;

static __cpuinitdata cycles_t last_tsc;
static __cpuinitdata cycles_t max_warp;
static __cpuinitdata int nr_warps;
static __cpuinitdata cycles_t master_tsc_2;
static __cpuinitdata cycles_t latency;

/*
 * We only want to sync the TSC between CPUs at boot time, not at sleep events
 * so we define a per cpu flag to keep count of that
 */
DEFINE_PER_CPU(unsigned int, tsc_synced);

/*
 * TSC-warp measurement loop running on both CPUs:
 */
static __cpuinit void check_tsc_warp(void)
{
	cycles_t start, now, prev, end;
	int i;

	rdtsc_barrier();
	start = get_cycles();
	rdtsc_barrier();
	/*
	 * The measurement runs for 20 msecs:
	 */
	end = start + tsc_khz * 20ULL;
	now = start;

	for (i = 0; ; i++) {
		/*
		 * We take the global lock, measure TSC, save the
		 * previous TSC that was measured (possibly on
		 * another CPU) and update the previous TSC timestamp.
		 */
		arch_spin_lock(&sync_lock);
		prev = last_tsc;
		rdtsc_barrier();
		now = get_cycles();
		rdtsc_barrier();
		last_tsc = now;
		/*
		 * printk(KERN_DEBUG "TSC cpu: %d prev %llu now %llu - %lld\n",
		 *	smp_processor_id(), prev, now, prev-now);
		 */
		arch_spin_unlock(&sync_lock);

		/*
		 * Be nice every now and then (and also check whether
		 * measurement is done [we also insert a 10 million
		 * loops safety exit, so we dont lock up in case the
		 * TSC readout is totally broken]):
		 */
		if (unlikely(!(i & 7))) {
			if (now > end || i > 10000000)
				break;
			cpu_relax();
			touch_nmi_watchdog();
		}
		/*
		 * Outside the critical section we can now see whether
		 * we saw a time-warp of the TSC going backwards:
		 */
		if (unlikely(prev > now + 400)) {
			arch_spin_lock(&sync_lock);

			max_warp = max(max_warp, prev - now);
			printk(KERN_DEBUG "Warped %lld, max_warp now %d,"
				"nr_warps %d\n", prev - now,
				(int)max_warp, (int)nr_warps);
			nr_warps++;
			arch_spin_unlock(&sync_lock);
		}
	}
	WARN(!(now-start),
		"Warning: zero tsc calibration delta: %Ld [max: %Ld]\n",
			now-start, end-start);
}

/*
 * Source CPU calls into this - it waits for the freshly booted
 * target CPU to arrive and then starts the measurement:
 */
void __cpuinit check_tsc_sync_source(int cpu)
{
	int cpus = 2;
	cycles_t master_tsc;

	printk(KERN_DEBUG "check tsc sync source\n");
	/*
	 * No need to check if we already know that the TSC is not
	 * synchronized:
	 */
	if (unsynchronized_tsc())
		return;

	if (boot_cpu_has(X86_FEATURE_TSC_RELIABLE)) {
		if (cpu == (nr_cpu_ids-1) || system_state != SYSTEM_BOOTING)
			pr_info(
			"Skipped synchronization checks as TSC is reliable.\n");
		return;
	}

	/*
	 * Reset it - in case this is a second bootup:
	 */
	atomic_set(&stop_count, 0);

	/*
	 * Wait for the target to arrive:
	 */
	while (atomic_read(&start_count) != 1)
		cpu_relax();

	/*
	 * Save the current tsc in the variable
	 */
	/* printk(KERN_DEBUG "updating tsc value\n"); */
	rdtsc_barrier();
	master_tsc = get_cycles();
	rdtsc_barrier();
	/*
	 * printk(KERN_DEBUG "TSC: Saving tsc in master tsc: %llu, cpu %d\n",
	 *	master_tsc, smp_processor_id());
	 */

	/*
	 * Trigger the target to continue into the measurement too:
	 */
	atomic_inc(&start_count); /* 2 */

	/*
	 * Wait for the target to arrive after reading and writing the tsc
	 */
	while (atomic_read(&start_count) != 3)
		cpu_relax();


	rdtsc_barrier();
	master_tsc_2 = get_cycles();
	rdtsc_barrier();

	latency = (master_tsc_2 - master_tsc)>>1;
	last_tsc = master_tsc_2;

	atomic_inc(&start_count); /* 4 */

	/*
	 * Update last tsc to current tsc so that it won't be out of sync
	 * the first time we check it.
	 */

	check_tsc_warp();
	printk(KERN_DEBUG "TSC Latency was %llu cycles, %llu\n",
		(uint64_t)latency, master_tsc_2);

	while (atomic_read(&stop_count) != cpus-1)
		cpu_relax();

	if (nr_warps) {
		pr_warning("TSC sync : nr warps = %d\n", nr_warps);
	}
	if (nr_warps) {
		pr_warning("TSC synchronization [CPU#%d -> CPU#%d]:\n",
			smp_processor_id(), cpu);
		pr_warning("Measured %Ld cycles TSC warp between CPUs, "
			   "turning off TSC clock.\n", max_warp);
		mark_tsc_unstable("check_tsc_sync_source failed");
	} else {
		pr_debug("TSC synchronization [CPU#%d -> CPU#%d]: passed\n",
			smp_processor_id(), cpu);
	}

	/*
	 * Reset it - just in case we boot another CPU later:
	 */
	atomic_set(&start_count, 0);
	nr_warps = 0;
	max_warp = 0;
	last_tsc = master_tsc_2;

	/*
	 * Let the target continue with the bootup:
	 */
	atomic_inc(&stop_count);
}

/*
 * Freshly booted CPUs call into this:
 */
void __cpuinit check_tsc_sync_target(void)
{
	int cpus = 2;
	int i;
	cycles_t my_tsc;

	printk(KERN_DEBUG "check tsc sync target cpu %d\n", smp_processor_id());

	if (unsynchronized_tsc() || boot_cpu_has(X86_FEATURE_TSC_RELIABLE))
		return;

	atomic_inc(&start_count);  /* 1 */

	while (atomic_read(&start_count) != 2)
		cpu_relax();

	/*
	 * Read and write the TSC twice to record how long it takes
	 */
	for (i = 0; i < 2; i++) {
		rdtsc_barrier();
		my_tsc = get_cycles();
		rdtsc_barrier();
		write_tsc(my_tsc & 0xFFFFFFFF, (my_tsc) >> 32);
	}

	atomic_inc(&start_count);  /* 3 */

	/*
	 * Wait while the source computes the latency
	 */
	while (atomic_read(&start_count) != 4)
		cpu_relax();

	/*
	 * Update TSC from master
	 */

	my_tsc = master_tsc_2 + latency;
	write_tsc(my_tsc & 0xFFFFFFFF, (my_tsc) >> 32);

	printk(KERN_DEBUG "Updated TSC to %llu in target\n", my_tsc);

	/*
	 * printk(KERN_DEBUG "TSC: Wrote tsc: %llu on cpu %d\n",
	 *	master_tsc, smp_processor_id());
	 */
	/*
	 * Check the TSC sync only once, since after the CPU comes back we
	 * will sync it anyway
	 */
	check_tsc_warp();

	/*
	 * Ok, we are done:
	 */
	atomic_inc(&stop_count);

	/*
	 * Wait for the source CPU to print stuff:
	 */
	while (atomic_read(&stop_count) != cpus)
		cpu_relax();
}
