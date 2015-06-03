/*
* Copyright (c) 2014 MediaTek Inc.
* Author: Chiawen Lee <chiawen.lee@mediatek.com>
*
* This program is free software; you can redistribute it and/or modify
* it under the terms of the GNU General Public License version 2 as
* published by the Free Software Foundation.
*
* This program is distributed in the hope that it will be useful,
* but WITHOUT ANY WARRANTY; without even the implied warranty of
* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
* GNU General Public License for more details.
*/
#include <linux/clk.h>
#include <linux/platform_device.h>
#include <linux/delay.h>
#include <linux/regulator/consumer.h>

#include <linux/io.h>

#include "mt8173_mfgsys.h"
#include "mt8173_mfgdvfs.h"

#include "rgxdevice.h"
#include "pvrsrv_error.h"
#include "allocmem.h"
#include "osfunc.h"
#include "pvrsrv.h"
#include "power.h"
#include "rgxhwperf.h"

#define REG_GPU_POWER_CAL_EN     0x6320
#define REG_GPU_POWER_CAL_RESULT 0x6328
#define	REG_MFG_GPIO_REG_OFFSET  0x30

#define VAL_MFG_GPIO_INPUT_REG   BIT(0)
#define VAL_MFG_GPIO_OUTPUT_REG  BIT(16)
#define VAL_MFG_GPIO_OUTPUT_ACK  BIT(17)
#define VAL_MFG_GPIO_OUTPUT_DATA BIT(24)

#define HZ_TO_KHZ(x) (x / 1000)

static void mtk_gpu_dfs_mmpll(struct clk *mmpll, unsigned int freq_new)
{
	unsigned int err;

	/* mmpll setting is on mt_freghopping.c  */
	mtk_mfg_debug("mtk_gpu_dfs_mmpll set freq_new = %d\n", freq_new);

	err = clk_set_rate(mmpll, freq_new * 1000);
	if (err)
		pr_err("mmpll err %d\n", err);

	mtk_mfg_debug("mmpll get freq = %ld\n",  clk_get_rate(mmpll));
}

static void mtk_gpu_clock_switch(struct clk *mmpll,
				 unsigned int freq_old, unsigned int freq_new)
{
	if (freq_new == freq_old)
		return;

	mtk_gpu_dfs_mmpll(mmpll, freq_new);

	mtk_mfg_debug("_mtk_gpu_clock_switch, freq_new = %d\n", freq_new);
}

static void mtk_gpu_volt_switch(struct regulator *vgpu,
				unsigned int volt_old, unsigned int volt_new)
{
	int ret;

	if (volt_new == volt_old)
		return;
	ret = regulator_set_voltage(vgpu, volt_new,
				    GPU_VOLT_TO_EXTBUCK_MAXVAL(volt_new));
	if (ret != 0) {
		mtk_mfg_debug("mtk_gpu_volt_switch: fail to set 0x%X (%d -> %d)\n",
			      ret, volt_old, volt_new);
		return;
	}

	udelay(GPU_DVFS_VOLT_SETTLE_TIME(volt_old, volt_new));

	mtk_mfg_debug("mtk_gpu_volt_switch, volt_new = %d\n", volt_new);
}

/***********************************************************
* [note]
* 1. frequency ramp up need to wait voltage settle
* 2. frequency ramp down do not need to wait voltage settle
************************************************************/
static void mtk_mfg_fv_set_by_level(struct mtk_mfg_base *mfg_base, int level)
{
	unsigned int curr_freq, curr_volt;
	unsigned int target_freq, target_volt;

	curr_freq = mfg_base->curr_freq;
	curr_volt = mfg_base->curr_volt;

	target_freq = mfg_base->fv_table[level].freq;
	target_volt = mfg_base->fv_table[level].volt;

	pr_info("Setting dvfs level %d, freq %d kHz, volt %d uV\n",
		level, target_freq, target_volt);

	mutex_lock(&mfg_base->set_freq_lock);

	if (target_freq > curr_freq) {
		mtk_gpu_volt_switch(mfg_base->vgpu, curr_volt, target_volt);
		mtk_gpu_clock_switch(mfg_base->mmpll, curr_freq, target_freq);
	} else {
		mtk_gpu_clock_switch(mfg_base->mmpll, curr_freq, target_freq);
		mtk_gpu_volt_switch(mfg_base->vgpu, curr_volt, target_volt);
	}

	mfg_base->current_level = level;
	mfg_base->curr_freq = target_freq;
	mfg_base->curr_volt = target_volt;

	mutex_unlock(&mfg_base->set_freq_lock);

	if (1) {
		mfg_base->curr_freq = HZ_TO_KHZ(clk_get_rate(mfg_base->mmpll));
		mfg_base->curr_volt = regulator_get_voltage(mfg_base->vgpu);
	}

	pr_info("[MFG] mtk_gpufreq_set : freq = %d, volt = %d\n",
		mfg_base->curr_freq, mfg_base->curr_volt);
}

static void mtk_mfg_fv_set_initial(struct mtk_mfg_base *mfg_base,
				   unsigned int freq, unsigned int volt)
{
	unsigned int curr_freq, curr_volt;

	curr_freq = HZ_TO_KHZ(clk_get_rate(mfg_base->mmpll));
	curr_volt = regulator_get_voltage(mfg_base->vgpu);

	mutex_lock(&mfg_base->set_freq_lock);

	mtk_gpu_volt_switch(mfg_base->vgpu, curr_volt, volt);
	mtk_gpu_clock_switch(mfg_base->mmpll, curr_freq, freq);
	mfg_base->curr_freq = curr_freq;
	mfg_base->curr_volt = curr_volt;

	mutex_unlock(&mfg_base->set_freq_lock);

	if (1) {
		mfg_base->curr_freq = HZ_TO_KHZ(clk_get_rate(mfg_base->mmpll));
		mfg_base->curr_volt = regulator_get_voltage(mfg_base->vgpu);
	}

	pr_info("[MFG] Set GPU Initial Freq. : freq = %d, volt = %d\n",
		mfg_base->curr_freq, mfg_base->curr_volt);
}

static u32 mtk_mfg_get_rgx_device_idx(void)
{
	static u32 device_idx = -1;
	PVRSRV_DATA *psPVRSRVData = PVRSRVGetPVRSRVData();
	PVRSRV_DEVICE_NODE *node;
	int i;

	if (device_idx != -1)
		return device_idx;

	for (i = 0; i < psPVRSRVData->ui32RegisteredDevices; i++) {
		node = psPVRSRVData->apsRegisteredDevNodes[i];
		if (node && node->psDevConfig &&
		    node->psDevConfig->eDeviceType == PVRSRV_DEVICE_TYPE_RGX) {
			device_idx = i;
			break;
		}
	}
	return device_idx;
}

static PVRSRV_DEVICE_NODE *mtk_mfg_get_rgx_device_node(void)
{
	int i;
	PVRSRV_DATA *psPVRSRVData = PVRSRVGetPVRSRVData();
	PVRSRV_DEVICE_NODE *node;

	for (i = 0; i < psPVRSRVData->ui32RegisteredDevices; i++) {
		node = psPVRSRVData->apsRegisteredDevNodes[i];
		if (node && node->psDevConfig &&
		    node->psDevConfig->eDeviceType == PVRSRV_DEVICE_TYPE_RGX) {
			return node;
		}
	}
	return NULL;
}

static void mtk_gpu_writeback_freq_to_rgx(u32 freq)
{
	PVRSRV_DEVICE_NODE *psDeviceNode = mtk_mfg_get_rgx_device_node();
	RGX_DATA *psRGXData = (RGX_DATA *)psDeviceNode->psDevConfig->hDevData;

	psRGXData->psRGXTimingInfo->ui32CoreClockSpeed = freq * 1000;
}

static void __iomem *mtk_gpu_get_reg_base_km(void)
{
	static void __iomem *reg_base;

	if (!reg_base) {
		PVRSRV_DEVICE_NODE *psDevNode;

		psDevNode = mtk_mfg_get_rgx_device_node();
		if (psDevNode) {
			PVRSRV_RGXDEV_INFO *psDevInfo = psDevNode->pvDevice;

			if (psDevInfo)
				reg_base = psDevInfo->pvRegsBaseKM;
		}
	}
	return reg_base;
}

static void mtk_mfg_get_gpu_utilisation(unsigned long *utilisation,
					unsigned long *block,
					unsigned long *idle)
{
	PVRSRV_DEVICE_NODE *psDevNode;
	PVRSRV_RGXDEV_INFO *psDevInfo;
	PVRSRV_ERROR eError = PVRSRV_OK;

	static IMG_HANDLE ghDebugFS;

	psDevNode = mtk_mfg_get_rgx_device_node();
	if (!psDevNode)
		return;

	psDevInfo = psDevNode->pvDevice;

	if (psDevInfo && psDevInfo->pfnRegisterGpuUtilStats &&
	    (ghDebugFS == NULL))
		eError = psDevInfo->pfnRegisterGpuUtilStats(&ghDebugFS);

	if (psDevInfo && psDevInfo->pfnGetGpuUtilStats &&
	    (ghDebugFS != NULL)) {
		RGXFWIF_GPU_UTIL_STATS sGpuUtilStats = {0};

		eError = psDevInfo->pfnGetGpuUtilStats(psDevInfo->psDeviceNode,
						       ghDebugFS,
						       &sGpuUtilStats);
		if ((eError == PVRSRV_OK) &&
		    ((u32)sGpuUtilStats.ui64GpuStatCumulative)) {
			u32 rem;
			u64 util = 100 * (sGpuUtilStats.ui64GpuStatActiveHigh +
					  sGpuUtilStats.ui64GpuStatActiveLow);
			rem = do_div(util, sGpuUtilStats.ui64GpuStatCumulative);
			*utilisation = util;
			*block = sGpuUtilStats.ui64GpuStatBlocked;
			*idle = sGpuUtilStats.ui64GpuStatIdle;
			pr_info("utilisation = %lu, block = %lu, idle = %lu\n",
				      *utilisation, *block, *idle);
		}
	}
}

static void mtk_gpu_set_power_index(bool force, bool start)
{
	static bool power_index_start;
	void __iomem *reg_base = mtk_gpu_get_reg_base_km();
	int value = start ? 1 : 0;

	if (!reg_base)
		return;
	if (force || (!force && (power_index_start != start)))
		writel(value, reg_base + REG_GPU_POWER_CAL_EN);

	power_index_start = start;
}

static u32 mtk_gpu_calc_power_index(struct mtk_mfg_base *mfg_base)
{
	PVRSRV_DEV_POWER_STATE  ePowerState;

	u32 result = 0;
	unsigned long timeout;
	u32 value;
	void __iomem *mfg_gpio_addr = mfg_base->reg_base
				      + REG_MFG_GPIO_REG_OFFSET;
	void __iomem *gpu_reg_base = mtk_gpu_get_reg_base_km();

	if (PVRSRVGetInitServerState(PVRSRV_INIT_SERVER_SUCCESSFUL))
		mtk_gpu_set_power_index(false, true);

	if ((!mfg_gpio_addr) || (!gpu_reg_base)) {
		pr_err("addr %p %p\n", mfg_gpio_addr, gpu_reg_base);
		return 0;
	}

	if (PVRSRVPowerLock() != PVRSRV_OK) {
		pr_err("PVRSRVPowerLock fail\n");
		return 0;
	}

	PVRSRVGetDevicePowerState(mtk_mfg_get_rgx_device_idx(), &ePowerState);
	if (ePowerState != PVRSRV_DEV_POWER_STATE_ON)
		goto error_ret;

	value = readl(mfg_gpio_addr);
	writel(value | VAL_MFG_GPIO_INPUT_REG, mfg_gpio_addr);

	timeout = jiffies + msecs_to_jiffies(5);
	while (1) {
		if (VAL_MFG_GPIO_OUTPUT_REG & readl(mfg_gpio_addr))
			break;
		if (time_after(jiffies, timeout)) {
			value = readl(mfg_gpio_addr);
			writel(value & (~VAL_MFG_GPIO_INPUT_REG),
			       mfg_gpio_addr);
			goto error_ret;
		}
	}

	value = readl(mfg_gpio_addr);
	writel(value & (~VAL_MFG_GPIO_INPUT_REG), mfg_gpio_addr);

	value = readl(mfg_gpio_addr) & VAL_MFG_GPIO_OUTPUT_DATA;
	if (value)
		result = readl(gpu_reg_base + REG_GPU_POWER_CAL_RESULT);
	pr_info("check[%x] result = %d\n", value, result);

	value = readl(mfg_gpio_addr);
	writel(value | VAL_MFG_GPIO_OUTPUT_ACK, mfg_gpio_addr);

	timeout = jiffies + msecs_to_jiffies(5);
	while (1) {
		if (!(VAL_MFG_GPIO_OUTPUT_REG & readl(mfg_gpio_addr)))
			break;
		if (time_after(jiffies, timeout)) {
			value = readl(mfg_gpio_addr);
			writel(value & (~VAL_MFG_GPIO_OUTPUT_ACK),
			       mfg_gpio_addr);
			goto error_ret;
		}
	}

	value = readl(mfg_gpio_addr);
	writel(value & (~VAL_MFG_GPIO_OUTPUT_ACK), mfg_gpio_addr);

	/* restart */
	mtk_gpu_set_power_index(true, true);
	PVRSRVPowerUnlock();
	return result;

error_ret:
	PVRSRVPowerUnlock();
	return 0;
}

void mtk_mfg_gpu_get_current_power(struct mtk_mfg_base *mfg_base)
{
	struct power_mapping_table {
		u32 index;
		u32 power;
		u32 diff_index;
		u32 diff_power;
	};
	struct power_mapping_table mapping[4] = {
		{10000,  50,     1,   0},
		{30000, 430, 20000, 380},
		{50000, 750, 20000, 320},
		{50000, 750,     1,   0},
	};

	u32 value;
	int idx = 0;
	u32 start_index = mapping[0].index;
	u32 start_power = mapping[0].power;

	mfg_base->gpu_power_index = mtk_gpu_calc_power_index(mfg_base);
	for (idx = 0; idx < 3; idx++) {
		if (mfg_base->gpu_power_index < mapping[idx].index)
			break;
		start_index = mapping[idx].index;
		start_power = mapping[idx].power;
	}

	value = (mfg_base->gpu_power_index - start_index);
	value = value * mapping[idx].diff_power / mapping[idx].diff_index;
	mfg_base->gpu_power_current = start_power + value;

	pr_info("gpu_power_index %d, gpu_power_current %d mW\n",
		mfg_base->gpu_power_index, mfg_base->gpu_power_current);

	if (1)	{
		unsigned long util, block, idle;

		mtk_mfg_get_gpu_utilisation(&util, &block, &idle);
	}
}

#if MTK_MFG_DEBUG_SYS

static struct mtk_mfg_base *debug_sys_mfg_base;

static ssize_t show_available_frequencies(struct device *dev,
					  struct device_attribute *attr,
					  char *buf)
{
	ssize_t ret = 0;
	u32 i;

	for (i = 0; i < debug_sys_mfg_base->fv_table_length; i++)
		ret += scnprintf(buf + ret, PAGE_SIZE - ret, "%d\n",
				 debug_sys_mfg_base->fv_table[i].freq);

	return ret;
}

static ssize_t show_gpu_current_power(struct device *dev,
				      struct device_attribute *attr,
				      char *buf)
{
	mtk_mfg_gpu_get_current_power(debug_sys_mfg_base);
	return scnprintf(buf, PAGE_SIZE, "%d\n",
			 debug_sys_mfg_base->gpu_power_current);
}

static ssize_t show_clock(struct device *dev,
			  struct device_attribute *attr, char *buf)
{
	return scnprintf(buf, PAGE_SIZE, "%lu\n",
			 clk_get_rate(debug_sys_mfg_base->mmpll) / 1000);
}

static ssize_t set_clock(struct device *dev, struct device_attribute *attr,
			 const char *buf, size_t count)
{
	unsigned long freq;
	int level;
	ssize_t ret;

	ret = kstrtoul(buf, 10, &freq);
	if (ret)
		return ret;

	if (debug_sys_mfg_base->fv_table_length == 0)
		return count;

	for (level = debug_sys_mfg_base->max_level; level > 0; level--) {
		if (debug_sys_mfg_base->fv_table[level].freq <= freq)
			break;
	}

	mtk_mfg_fv_set_by_level(debug_sys_mfg_base, level);
	freq = debug_sys_mfg_base->fv_table[level].freq;
	mtk_gpu_writeback_freq_to_rgx(freq);
	return count;
}

static ssize_t show_dvfs_enable(struct device *dev,
				struct device_attribute *attr, char *buf)
{
	return scnprintf(buf, PAGE_SIZE, "%u\n",
			 debug_sys_mfg_base->dvfs_enable);
}

static ssize_t set_dvfs_enable(struct device *dev,
			       struct device_attribute *attr, const char *buf,
			       size_t count)
{
	unsigned long enable;
	ssize_t ret;

	ret = kstrtoul(buf, 0, &enable);
	if (ret)
		return ret;

	if (enable == 0)
		debug_sys_mfg_base->dvfs_enable = false;
	else
		return -EINVAL;

	return count;
}


DEVICE_ATTR(available_frequencies, S_IRUGO, show_available_frequencies, NULL);
DEVICE_ATTR(gpu_current_power, S_IRUGO, show_gpu_current_power, NULL);
DEVICE_ATTR(clock, S_IRUGO | S_IWUSR, show_clock, set_clock);
DEVICE_ATTR(dvfs_enable, S_IRUGO | S_IWUSR, show_dvfs_enable, set_dvfs_enable);


static struct attribute *mfgsys_sysfs_entries[] = {
	&dev_attr_available_frequencies.attr,
	&dev_attr_gpu_current_power.attr,
	&dev_attr_clock.attr,
	&dev_attr_dvfs_enable.attr,
	NULL,
};

static const struct attribute_group mgfsys_attr_group = {
	.attrs	= mfgsys_sysfs_entries,
};

static int mtk_mfg_create_sysfs(struct mtk_mfg_base *mfg_base)
{
	int ret;
	struct device *dev = &mfg_base->pdev->dev;

	ret = sysfs_create_group(&dev->kobj, &mgfsys_attr_group);
	if (ret)
		dev_err(dev, "create sysfs group error, %d\n", ret);

	/* backup mfg_base */
	debug_sys_mfg_base = mfg_base;
	return ret;
}

void mtk_mfg_remove_sysfs(struct mtk_mfg_base *mfg_base)
{
	struct device *dev = &mfg_base->pdev->dev;

	sysfs_remove_group(&dev->kobj, &mgfsys_attr_group);
}
#else
static int mtk_mfg_create_sysfs(struct mtk_mfg_base *mfg_base)
{
	return 0;
}

static void mtk_mfg_remove_sysfs(struct mtk_mfg_base *mfg_base)
{
}
#endif

void mtk_mfg_gpu_calc_power_on(struct mtk_mfg_base *mfg_base)
{
	if (PVRSRVGetInitServerState(PVRSRV_INIT_SERVER_SUCCESSFUL))
		mtk_gpu_set_power_index(false, true);
}

void mtk_mfg_gpu_calc_power_off(struct mtk_mfg_base *mfg_base)
{
	if (PVRSRVGetInitServerState(PVRSRV_INIT_SERVER_SUCCESSFUL))
		mtk_gpu_set_power_index(false, false);
}

void mtk_mfg_gpu_dvfs_init(struct mtk_mfg_base *mfg_base)
{
	int index = GPU_DVFS_INIT_LVL;
	unsigned int curr_freq, curr_volt;

	mutex_init(&mfg_base->set_freq_lock);

	if (mfg_base->fv_table)	{
		curr_freq = mfg_base->fv_table[index].freq;
		curr_volt = mfg_base->fv_table[index].volt;
		mfg_base->current_level = index;
		mfg_base->max_level =  mfg_base->fv_table_length - 1;
	} else {
		curr_freq = GPU_DVFS_FREQ3;
		curr_volt = GPU_DVFS_VOLT2 * 1000;
		mfg_base->current_level = -1;
	}

	mtk_mfg_fv_set_initial(mfg_base, curr_freq, curr_volt);

	if (mtk_mfg_create_sysfs(mfg_base))
		return;
}

void mtk_mfg_gpu_dvfs_deinit(struct mtk_mfg_base *mfg_base)
{
	mtk_mfg_remove_sysfs(mfg_base);
}

void MTKSysSetFreq(struct mtk_mfg_base *base, u32 freq)
{
	/* freq : khz */
	mtk_gpu_clock_switch(base->mmpll, base->curr_freq, freq);
	base->curr_freq = freq;

	if (1) {
		base->curr_freq = HZ_TO_KHZ(clk_get_rate(base->mmpll));
		pr_info("MTKSysSetFreq: freq = %d  %d\n",
			freq, base->curr_freq);
	}
}

void MTKSysSetVolt(struct mtk_mfg_base *base, u32 volt)
{
	/* volt : uV */
	mtk_gpu_volt_switch(base->vgpu, base->curr_volt, volt);
	base->curr_volt = volt;
	if (1) {
		base->curr_volt = regulator_get_voltage(base->vgpu);
		pr_info("MTKSysSetVolt: freq = %d  %d\n",
			volt, base->curr_volt);
	}
}
