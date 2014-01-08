/*
 * Copyright (c) 2013-2014, NVIDIA Corporation. All rights reserved.
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 *
 * This program is distributed in the hope it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <linux/clk.h>
#include <linux/debugfs.h>
#include <linux/spinlock.h>
#include <linux/workqueue.h>

#include <soc/tegra/denver-knobs.h>

#define BG_CLR_SHIFT	16
#define BG_STATUS_SHIFT	32

/* NVMSTATS_GUARD is a measure of seconds subtracted from
 * the calculated time it would take the 32bit counter
 * to roll over if unchecked. This prevents errors in calculations
 * when the register isn't checked and reset often directly.
 */
#define NVMSTATS_GUARD	2

struct tegra_denver_nvmstats {
	u64 nvmstat0_pg_agg;
	u64 nvmstat0_tot_agg;

	u64 nvmstat1_bg_agg;
	u64 nvmstat1_fg_agg;

	struct clk *sys_clk;
	u32 cycle_time;

	struct delayed_work work;

	spinlock_t nvmstat_lock;
};

static struct tegra_denver_nvmstats nvmstats;

bool tegra_denver_get_bg_allowed(int cpu)
{
	unsigned long regval;

	asm volatile("mrs %0, s3_0_c15_c0_2" : "=r" (regval) : );
	regval = (regval >> BG_STATUS_SHIFT) & 0xffff;

	return !!(regval & (1 << cpu));
}

void tegra_denver_set_bg_allowed(int cpu, bool enable)
{
	unsigned long regval;

	BUG_ON(cpu >= num_present_cpus());

	regval = 1 << cpu;
	if (!enable)
		regval <<= BG_CLR_SHIFT;

	asm volatile("msr s3_0_c15_c0_2, %0" : : "r" (regval));

	/* Flush all background work for disable */
	if (!enable)
		while (tegra_denver_get_bg_allowed(cpu))
			;
}

u64 tegra_denver_nvmstats_get_pg(void)
{
	return nvmstats.nvmstat0_pg_agg;
}

u64 tegra_denver_nvmstats_get_total(void)
{
	return nvmstats.nvmstat0_tot_agg;
}

u64 tegra_denver_nvmstats_get_bg(void)
{
	return nvmstats.nvmstat1_bg_agg;
}

u64 tegra_denver_nvmstats_get_fg(void)
{
	return nvmstats.nvmstat1_fg_agg;
}

void tegra_denver_nvmstats_get(u32 *pg, u32 *total, u32 *bg, u32 *fg, bool agg)
{
	unsigned long flags;

	u64 nvmstat0;
	u32 nvmstat0_pg;
	u32 nvmstat0_tot;

	u64 nvmstat1;
	u32 nvmstat1_bg;
	u32 nvmstat1_fg;

	spin_lock_irqsave(&nvmstats.nvmstat_lock, flags);

	asm volatile("mrs %0, s3_0_c15_c0_0" : "=r" (nvmstat0) : );
	nvmstat0_pg = (u32)(nvmstat0);
	nvmstats.nvmstat0_pg_agg += nvmstat0_pg;
	nvmstat0_tot = (u32)(nvmstat0 >> 32);
	nvmstats.nvmstat0_tot_agg += nvmstat0_tot;

	asm volatile("mrs %0, s3_0_c15_c0_1" : "=r" (nvmstat1) : );
	nvmstat1_bg = (u32)(nvmstat1);
	nvmstats.nvmstat1_bg_agg += nvmstat1_bg;
	nvmstat1_fg = (u32)(nvmstat1 >> 32);
	nvmstats.nvmstat1_fg_agg += nvmstat1_fg;

	/* reset nvmstat0 */
	nvmstat0 = 0;
	asm volatile("msr s3_0_c15_c0_0, %0" : : "r" (nvmstat0));

	if (agg) {
		if (pg)
			*pg = nvmstats.nvmstat0_pg_agg;
		if (total)
			*total = nvmstats.nvmstat0_tot_agg;
		if (bg)
			*bg = nvmstats.nvmstat1_bg_agg;
		if (fg)
			*fg = nvmstats.nvmstat1_fg_agg;
	} else {
		if (pg)
			*pg = nvmstat0_pg;
		if (total)
			*total = nvmstat0_tot;
		if (bg)
			*bg = nvmstat1_bg;
		if (fg)
			*fg = nvmstat1_fg;
	}

	spin_unlock_irqrestore(&nvmstats.nvmstat_lock, flags);
}

#ifdef CONFIG_DEBUG_FS

static struct dentry *denver_debugfs_root;

static int bgallowed_get(void *data, u64 *val)
{
	int cpu = (int)((s64)data);
	*val = tegra_denver_get_bg_allowed(cpu);
	return 0;
}

static int bgallowed_set(void *data, u64 val)
{
	int cpu = (int)((s64)data);
	tegra_denver_set_bg_allowed(cpu, (bool)val);
	pr_debug("CPU%d: BGALLOWED is %s.\n",
			cpu, val ? "enabled" : "disabled");
	return 0;
}

DEFINE_SIMPLE_ATTRIBUTE(bgallowed_fops, bgallowed_get,
			bgallowed_set, "%llu\n");

static int __init create_denver_bgallowed(void)
{
	int cpu;
	char name[30];

	for_each_present_cpu(cpu) {
		snprintf(name, 30, "bgallowed_cpu%d", cpu);
		if (!debugfs_create_file(
			name, S_IRUGO, denver_debugfs_root,
			(void *)((s64)cpu), &bgallowed_fops))
			return -ENOMEM;
	}

	return 0;
}

static int nvmstats_show(struct seq_file *s, void *data)
{
	u32 pg, pg_time;
	u32 total, total_time;
	u32 bg, bg_time;
	u32 fg, fg_time;

	tegra_denver_nvmstats_get(&pg, &total, &bg, &fg, true);

	pg_time = pg / nvmstats.cycle_time;
	total_time = total / nvmstats.cycle_time;
	bg_time = bg / nvmstats.cycle_time;
	fg_time = fg / nvmstats.cycle_time;

	seq_printf(s, "nvmstat0_pg = %u - %u ns\n", pg, pg_time);
	seq_printf(s, "nvmstat0_tot = %u - %u ns\n", total, total_time);

	seq_printf(s, "nvmstat1_bg = %u - %u ns\n", bg, bg_time);
	seq_printf(s, "nvmstat1_fg = %u - %u ns\n", fg, fg_time);

	return 0;
}

static int nvmstats_open(struct inode *inode, struct file *file)
{
	return single_open(file, nvmstats_show, inode->i_private);
}

static const struct file_operations nvmstats_fops = {
	.open		= nvmstats_open,
	.read		= seq_read,
	.llseek		= seq_lseek,
	.release	= single_release,
};

static int tegra_denver_calculate_delay(void)
{
	unsigned long rate = clk_get_rate(nvmstats.sys_clk);
	int num_cpus = num_present_cpus();
	u32 max = 0xffffffff;

	return (max / (rate * num_cpus)) - NVMSTATS_GUARD;
}

static void tegra_denver_nvmstats_work(struct work_struct *work)
{
	int delay;

	tegra_denver_nvmstats_get(NULL, NULL, NULL, NULL, false);

	delay = tegra_denver_calculate_delay();

	schedule_delayed_work(&nvmstats.work, delay * HZ);
}
static int __init create_denver_nvmstats(void)
{
	int delay;

	if (!debugfs_create_file("denver_microcode_stats",
				S_IRUGO,
				denver_debugfs_root,
				NULL,
				&nvmstats_fops)) {
		pr_err("%s: Couldn't create the \"nvmstats\" debugfs node.\n",
			__func__);
		return -1;
	}

	spin_lock_init(&nvmstats.nvmstat_lock);
	INIT_DELAYED_WORK(&nvmstats.work, tegra_denver_nvmstats_work);

	delay = tegra_denver_calculate_delay();
	schedule_delayed_work(&nvmstats.work, delay * HZ);

	return 0;
}

static int __init denver_knobs_init(void)
{
	unsigned long rate;
	int num_cpus;
	int error;

	denver_debugfs_root = debugfs_create_dir("tegra_denver", NULL);

	error = create_denver_bgallowed();
	if (error)
		return error;

	error = create_denver_nvmstats();
	if (error)
		return error;

	nvmstats.sys_clk = clk_get(NULL, "clk_m");
	rate = clk_get_rate(nvmstats.sys_clk);
	num_cpus = num_present_cpus();
	nvmstats.cycle_time = (u32)rate * num_cpus;

	return 0;
}
device_initcall(denver_knobs_init);

#endif
