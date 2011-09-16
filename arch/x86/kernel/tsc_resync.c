/*
 *	TSC resynchronization / emulation support
 *
 *	Copyright 2006-2008 Google Inc.
 *	All Rights Reserved
 *
 *	Author: md@google.com
 *	Modified by: sergiu@chromium.org
 */


#include <linux/init.h>
#include <linux/smp.h>
#include <linux/notifier.h>
#ifdef CONFIG_TSC_RESYNC_DEBUG
#include <linux/debugfs.h>
#endif

#include <asm/uaccess.h>
#include <asm/hpet.h>
#include <asm/idle.h>
#include <asm/proto.h>
#include <asm/hardirq.h>


static int	tsc_resync_enabled = -1;
static int	tsc_lazy_resync;


static DEFINE_PER_CPU(int, emulate_rdtsc);


/*
 * TSC is synchronized to a reference clock which is provide by the HPET.
 * Since the HPET counter is only 32 bits we have to synthesize a 64 bit
 * value and do periodic updates to deal with 32 bit overflow.
 */
static DEFINE_SEQLOCK(ref_clock_lock);

static uint64_t		ref_clock_base;
static uint32_t		ref_clock_last;
static uint32_t		ref_clock_tsc_read_cost;

static uint64_t		ref_clock_frequency;
static unsigned long	ref_clock_update_interval;

static uint64_t		ref2cyc_scale;


/*
 * return a 64 bit HPET based clock value
 */
static uint64_t ref_clock(void)
{
	unsigned long	seq;
	uint64_t	base;
	uint32_t	offset;

	do {
		seq = read_seqbegin(&ref_clock_lock);
		base = ref_clock_base;
		offset = (uint32_t)hpet_readl(HPET_COUNTER) - ref_clock_last;
	} while (read_seqretry(&ref_clock_lock, seq));

	return base + offset;
}


static void ref_clock_update(unsigned long unused);
static DEFINE_TIMER(ref_clock_update_timer, ref_clock_update, 0, 0);
/*
 * periodic update of the reference clock to deal with 32 bit overflow
 */
static void ref_clock_update(unsigned long unused)
{
	uint32_t	ref_clock_now;

	write_seqlock(&ref_clock_lock);

	ref_clock_now = (uint32_t)hpet_readl(HPET_COUNTER);
	ref_clock_base += (ref_clock_now - ref_clock_last);
	ref_clock_last = ref_clock_now;

	write_sequnlock(&ref_clock_lock);

	mod_timer(&ref_clock_update_timer,
		  jiffies + ref_clock_update_interval);
}


#define MAX_RETRIES	5
#define	SMI_THRESHOLD	50000
/*
 * get corresponding TSC and reference clock time stamps
 * while attempting to make sure that we have not taken
 * and IRQ, NMI or SMI (based on tsc_read_refs in tsc_64.c)
 */
static int ref_clock_tsc_read(uint64_t *tsc, uint64_t *ref)
{
	unsigned long	flags;
	int		i;
	unsigned	n1, n2;
	uint64_t	r;
	uint64_t	t1, t2;

	for (i = 0; i < MAX_RETRIES; i++) {

		local_irq_save(flags);
		n1 = __get_cpu_var(irq_stat).__nmi_count;

		rdtsc_barrier();
		t1 = __native_read_tsc();
		rdtsc_barrier();
		r  = ref_clock();
		rdtsc_barrier();
		t2 = __native_read_tsc();
		rdtsc_barrier();

		n2 = __get_cpu_var(irq_stat).__nmi_count;
		local_irq_restore(flags);

		if ((t2 - t1) < SMI_THRESHOLD && n1 == n2) {
			*ref = r;
			*tsc = t2;
			return 0;
		}
	}

	return -1;
}

/*
 * calibrate the reference clock against the TSC
 *
 * we use the reference clock frequency to control the length
 * of the calibration loop. The initial calibration loop was set to 1 second
 * but since that delays the boot process we make it a lot smaller.
 */
static int __init ref_clock_calibrate(void)
{
	uint64_t	ref_base, ref_start, ref_now, ref_diff;
	cycles_t	tsc_base, tsc_start, tsc_now;
	uint64_t	loop_count = ref_clock_frequency;	/* 1 sec */

#if 0
	if (ref_clock_tsc_read(&tsc_start, &ref_start) != 0)
		return -1;

	do {
		ref_now = ref_clock();
	} while ((ref_now - ref_start) < loop_count);

	if (ref_clock_tsc_read(&tsc_now, &ref_now) != 0)
		return -1;
#else
	/*
	 * Scale factor requires we get the tick boundary for the lower
	 * resolution clock
	 */
	if (ref_clock_tsc_read(&tsc_base, &ref_base) != 0)
		return -1;

	if (ref_clock_tsc_read(&tsc_start, &ref_base) != 0)
		return -1;

	/* ref_clock_tsc_read_cost = (tsc_start - tsc_base) */
	ref_clock_tsc_read_cost = (tsc_start - tsc_base);

	do {
		if (ref_clock_tsc_read(&tsc_start, &ref_start) != 0)
			return -1;
	} while (ref_start == ref_base);
	/* TICK! */
	do {
		if (ref_clock_tsc_read(&tsc_now, &ref_now) != 0)
			return -1;
	} while ((ref_now - ref_start) < loop_count);
	/* TOCK! */
#endif

	ref2cyc_scale = (tsc_now - tsc_start) << 32;
	ref_diff = ref_now - ref_start;
	do_div(ref2cyc_scale, ref_diff);

	printk(KERN_DEBUG "ref_clock_tsc_read_cost = %lld\n",
		(int64_t)(ref_clock_tsc_read_cost));

	return 0;
}


/*
 * convert reference clock to TSC cycles
 * Initially in ASM, but the low number of registers on x86 makes it hard
 * to implement so hopefully the compiler will optimize it properly.
 */
inline uint64_t ref2cycles(uint64_t ref)
{
	uint64_t	cycles;

	register unsigned int ref_high = ref >> 32;
	register unsigned int ref_low = ref & 0xFFFFFFFF;
	register unsigned int r2c_high = ref2cyc_scale >> 32;
	register unsigned int r2c_low = ref2cyc_scale & 0xFFFFFFFF;
	cycles = ((uint64_t)r2c_low * ref_low) >> 32;
	cycles += (uint64_t)r2c_low * ref_high + (uint64_t)r2c_high * ref_low;
	cycles += ((uint64_t)r2c_high * ref_high & 0xFFFFFFFF) << 32;

	return cycles;
}


/*
 * ref_clock_early_init()
 *
 * This is called via tsc_resync_init() from time_init()
 * very early in system startup so that the TSC resync
 * code is intialized as early as possible.
 *
 * Lots of kernel subsystems are not fully initialized
 * at this point so we have to be very careful what we do.
 */

#define FEMPTOSECONDS_PER_SECOND	1000000000000000ULL	/* 10^15 */

/*
 * ref_clock_early_init()
 */
static int __init ref_clock_early_init(void)
{
	uint32_t	hpet_period;
	uint32_t	hpet_counter;

	if (!is_hpet_enabled())
		return -1;

	ref_clock_frequency  = FEMPTOSECONDS_PER_SECOND;
	hpet_period = (uint32_t)hpet_readl(HPET_PERIOD);
	do_div(ref_clock_frequency, hpet_period);

	hpet_counter = (uint32_t)hpet_readl(HPET_COUNTER);
	ref_clock_base = hpet_counter;
	ref_clock_last = hpet_counter;

	/*
	 * Set the update interval to an eighth of the time needed
	 * for the  32 bit HPET counter to wrap. For a 25MHz HPET
	 * this will be approximately 20 seconds.
	 */
	ref_clock_update_interval = ((uint64_t)HZ << 32);
	do_div(ref_clock_update_interval, ref_clock_frequency);
	ref_clock_update_interval = ref_clock_update_interval >> 3;

	/*
	 * Do the initial update of the reference clock
	 */
	ref_clock_update(0);
	return 0;
}


/*
 * update the TSC by delta clock cycles
 *
 * The update is protected against interrupts.
 *
 * If we detect that the update may have been interrupted
 * by an NMI we return 1 so that our caller can try again.
 *
 * We could, however still be disrupted by an SMI.
 * Unfortunately the cost of attempting to detect an SMI is
 * high since it would require an additional HPET read so,
 * for now, we just live with that possibility while trying
 * to keep the window of vulnerability as small as possible.
 */
static int tsc_resync_update_tsc(int64_t delta)
{
	unsigned long flags;
	unsigned nmi_before, nmi_after;
	uint64_t tsc;

	local_irq_save(flags);
	nmi_before = __get_cpu_var(irq_stat).__nmi_count;
	rmb();

	asm __volatile__ (
		"xorl %%eax, %%eax\n\t"
		"cpuid\n\t"
		"movl $0x10, %%ecx\n\t"
		"rdmsr\n\t"
		"addl %%edi, %%eax\n\t"
		"adcl %%esi, %%edx\n\t"
		"wrmsr\n"
		: /* no outputs */
		: "D" ((u32)delta), "S" ((u32)(delta >> 32))
		: "ax", "bx", "cx", "dx", "cc"
	);

	rmb();
	nmi_after = __get_cpu_var(irq_stat).__nmi_count;
	local_irq_restore(flags);

	return (nmi_before != nmi_after);
}

/*
 * resync the TSC to ref_clock() scaled to CPU cycles
 *
 * The actual TSC update is protected against interrsupts
 * and NMIs but could still be disrupted by an SMI.
 */
inline void tsc_resync(void)
{
	uint64_t	ref, ref_start, ref_base;
	uint64_t	tsc;

	do {
		ref_base = ref_clock();
		do {
			ref_start = ref_clock();
		} while (ref_start == ref_base);
		if (ref_clock_tsc_read(&tsc, &ref) != 0)
			return;
	} while (tsc_resync_update_tsc(ref2cycles(ref) - tsc) != 0);
	/*
	 * printk(KERN_DEBUG "Updated the TSC on processor %d by %lld\n",
	 *	 smp_processor_id(), (ref2cycles(ref) - tsc));
	 */
}



/*
 * Called from default_idle() immediately before calling safe_halt()
 *
 * If we are doing "lazy" TSC resynchronization we disable user space
 * access to the TSC as soon as we enter idle. The next user space
 * access to the TSC will trap into tsc_resync_handle_rdtsc() which
 * will resync the TSC and re-enable user space access to it.
 *
 * If we are not doing "lazy" resynchronization then we just resync
 * the TSC every time we come out of idle.
 */
static int tsc_resync_idle_notifier(struct notifier_block *nb,
				    unsigned long event, void *data)
{
	if (!tsc_resync_enabled)
		return NOTIFY_DONE;

	if (event == IDLE_END && !tsc_lazy_resync)
		tsc_resync();

	return NOTIFY_DONE;
}


static struct notifier_block tsc_resync_idle_notifier_block = {
	.notifier_call = tsc_resync_idle_notifier,
};

/*
 * TSC resync initialization.
 *
 * This is called early from time_init() and returns 1 if TSC resync is
 * enabled.
 *
 * Note that not very much is set up at this stage so that some of
 * the initialization has to be done later in ref_clock_init()
 */
int  __init tsc_resync_init(void)
{
	tsc_lazy_resync = 0;

	/*
	 * If the TSC is non-stop then we don't need any synchronization
	 */
	if (boot_cpu_has(X86_FEATURE_NONSTOP_TSC)) {
		printk(KERN_INFO "Nonstop TSC, no synchronization needed");
		return 0;
	}

	/*
	 * If nothing was explicitly specified on the command line
	 * enable TSC resynchronization.
	 */
	if (tsc_resync_enabled < 0) {
		if (boot_cpu_has(X86_FEATURE_CONSTANT_TSC)) {
			tsc_resync_enabled = 1;
		} else {
			tsc_resync_enabled = 0;
			printk(KERN_INFO "Constant TSC support not present, "
			       "TSC resynchronization disabled\n");
			return 0;
		}
	}

	if (!tsc_resync_enabled) {
		printk(KERN_INFO "TSC resynchronization disabled\n");
		return 0;
	}

	if (ref_clock_early_init() != 0) {
		tsc_resync_enabled = 0;
		printk(KERN_INFO "TSC resynchronization not enabled: no HPET\n");
		return 0;
	}

	if (ref_clock_calibrate() != 0) {
		tsc_resync_enabled = 0;
		printk(KERN_INFO "TSC resynchronization not enabled: "
			"reference clock calibration failed\n");
		return 0;
	}

	idle_notifier_register(&tsc_resync_idle_notifier_block);

	tsc_resync();

	if (tsc_lazy_resync)
		printk(KERN_INFO "TSC lazy resynchronization enabled\n");
	else
		printk(KERN_INFO "TSC resynchronization enabled\n");

	return 1;
}

static int __init tsc_resync_setup(char *str)
{
	if (str) {
		if (!strncmp("enable", str, 6))
			tsc_resync_enabled = 1;
		else if (!strncmp("lazy", str, 4))
			tsc_lazy_resync = tsc_resync_enabled = 1;
		else if (!strncmp("disable", str, 7))
			tsc_resync_enabled = 0;
	}
	return 1;
}

__setup("tsc_resync=", tsc_resync_setup);


#ifdef CONFIG_TSC_RESYNC_PERIODIC
/*
 * In addition to doing a TSC resync whenever a CPU has been
 * through the idle loop it turns out that we also need to
 * do a periodic resync to cover those cases when the CPU
 * has *not* been idle for a long time. The calibration of the
 * HPET based reference clock is not perfect and, if the interval
 * between TSC resyncs is too great, there can be a significant
 * jump in the TSC value when the next resync does occur.
 * From 2.6.18 onwards the scheduler is sufficiently good at
 * keeping the CPUs busy that without a periodic resync it is
 * possible for the interval between resyncs to be many tens
 * of seconds.
 *
 * Results from running the monotonic time test in user space
 * indicate that a resync every 200ms appears to be sufficient
 * to ensure that a TSC based gettimeofday() is monotonic and
 * that the TSCs appear to remain synchronized to within better
 * than 500 cycles of each other. To be safe, the default resync
 * interval is set to 100ms.
 */

/* Resync was set initially to 1/10 sec, now set to 20 sec for debugging */
static unsigned long tsc_resync_interval = HZ*20;

static DEFINE_PER_CPU(struct timer_list, tsc_periodic_resync_timer);

static void tsc_periodic_resync(unsigned long unused)
{
	struct timer_list *t = &__get_cpu_var(tsc_periodic_resync_timer);

	tsc_resync();

	mod_timer(t, jiffies + tsc_resync_interval);
}

static int __init tsc_periodic_resync_init(void)
{
	int	cpu;

	if (tsc_resync_enabled <= 0 || tsc_resync_interval == 0)
		return 0;

	for_each_online_cpu(cpu) {
		struct timer_list *t = &per_cpu(tsc_periodic_resync_timer,
						cpu);

		setup_timer(t, tsc_periodic_resync, 0);
		t->expires = jiffies + tsc_resync_interval;
		add_timer_on(t, cpu);
	}
	return 0;
}
late_initcall(tsc_periodic_resync_init);

static int __init tsc_resync_interval_setup(char *str)
{
	unsigned long interval;

	interval = simple_strtol(str, NULL, 0);
	if (str && interval > 0)
		tsc_resync_interval = interval;
	return 1;
}

__setup("tsc_resync_interval=", tsc_resync_interval_setup);
#endif

#ifdef CONFIG_TSC_RESYNC_DEBUG

#ifdef CONFIG_TSC_RESYNC_PERIODIC
static ssize_t tsc_resync_interval_read(struct file *filp,
		char __user *ubuf, size_t cnt, loff_t *ppos)
{
	char	buf[32];
	int	ret;

	ret = sprintf(buf, "%lu\n", tsc_resync_interval);
	return simple_read_from_buffer(ubuf, cnt, ppos, buf, ret);
}

static ssize_t tsc_resync_interval_write(struct file *filp,
		const char __user *ubuf, size_t cnt, loff_t *ppos)
{
	char	buf[32];
	int	ret;
	unsigned long val;

	if (cnt >= sizeof buf)
		return -EINVAL;

	if (copy_from_user(buf, ubuf, cnt))
		return -EFAULT;

	buf[cnt] = 0;
	ret = strict_strtoul(buf, 0, &val);
	if (ret < 0)
		return ret;
	tsc_resync_interval = val;

	return cnt;
}

static struct file_operations tsc_resync_interval_file_ops = {
	.read	= tsc_resync_interval_read,
	.write	= tsc_resync_interval_write,
};
#endif /* CONFIG_TSC_RESYNC_PERIODIC */

static int __init tsc_resync_debug_init(void)
{
	struct dentry *tsc_resync_dir;

	if (tsc_resync_enabled <= 0)
		return 0;

	tsc_resync_dir = debugfs_create_dir("tsc_resync", NULL);
	if (!tsc_resync_dir) {
		printk(KERN_ERROR
			"Failed to create tsc_resync dir in debugfs");
		return 0;
	}

#ifdef CONFIG_TSC_RESYNC_PERIODIC
	if (!debugfs_create_file("tsc_resync_interval", 0644, tsc_resync_dir,
		NULL, &tsc_resync_interval_file_ops))
		printk("Failed to create tsc_resync_interval file in debugfs");
#endif
	return 0;
}
late_initcall(tsc_resync_debug_init);

#endif /* CONFIG_TSC_RESYNC_DEBUG */
