// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2019 MediaTek Inc.
 */

#include <linux/devfreq.h>
#include <linux/devfreq_cooling.h>
#include <linux/module.h>
#include <linux/platform_device.h>

#include "apusys_power_ctl.h"
#include "apusys_power.h"
#include "apu_log.h"
#include "apu_power_table.h"

// FIXME: update vpu power table in DVT stage
/* opp, mW */
struct apu_opp_info vpu_power_table[APU_OPP_NUM] = {
	{APU_OPP_0, 361}, /* 0.775v x 832MHz */
	{APU_OPP_1, 296}, /* 0.750v x 728MHz */
	{APU_OPP_2, 221}, /* 0.700v x 624MHz */
	{APU_OPP_3, 160}, /* 0.650v x 525MHz */
	{APU_OPP_4,  93}, /* 0.600v x 358MHz */
	{APU_OPP_5,  66}, /* 0.575v x 275MHz */
};
EXPORT_SYMBOL(vpu_power_table);

// FIXME: update mdla power table in DVT stage
/* opp, mW */
struct apu_opp_info mdla_power_table[APU_OPP_NUM] = {
	{APU_OPP_0, 450}, /* 0.800v x 960MHz */
	{APU_OPP_1, 342}, /* 0.750v x 832MHz */
	{APU_OPP_2, 247}, /* 0.700v x 688MHz */
	{APU_OPP_3, 169}, /* 0.650v x 546MHz */
	{APU_OPP_4, 101}, /* 0.600v x 385MHz */
	{APU_OPP_5,  75}, /* 0.575v x 312MHz */
};
EXPORT_SYMBOL(mdla_power_table);

struct apu_opp_info top_power_table[APU_OPP_NUM] = {
	{APU_OPP_0, 258}, /* 0.775v x 728MHz */
	{APU_OPP_1, 207}, /* 0.750v x 624MHz */
	{APU_OPP_2, 144}, /* 0.700v x 500MHz */
	{APU_OPP_3,  78}, /* 0.650v x 312MHz */
	{APU_OPP_4,  50}, /* 0.600v x 238MHz */
	{APU_OPP_5,  41}, /* 0.575v x 208MHz */
};

#define TZ_DEV_NUM			(2)
#define DEVFREQ_POOLING_INTERVAL        (0) // ms, 0 means event trigger

struct apu_pwr_devfreq_st {
	struct devfreq *apu_devfreq;
	struct devfreq_dev_profile profile;
	struct devfreq_cooling_power cooling_power_ops;
	struct thermal_cooling_device *apu_devfreq_cooling;
};

static struct apu_pwr_devfreq_st apu_pwr_devfreq_arr[APUSYS_DVFS_USER_NUM];
static struct thermal_zone_device *vpu_tz_dev[TZ_DEV_NUM];

static DEFINE_MUTEX(mdla_lock);
static int mdla_monitor_cnt;
static int mdla_register_cnt;

int init_devfreq_cooling(struct device *dev)
{
	struct device_node *node = dev->of_node;
	const char *tz_name = NULL;
	int tz_cnt = 0;
	int i = 0;

	tz_cnt = of_property_count_strings(node, "apusys,thermal-zones");
	if (tz_cnt < 0) {
		LOG_ERR("[%s][%d] No thermal-zones in apusys dts\n",
			__func__, __LINE__);
		return 0;
	}

	for (i = 0; (i < tz_cnt) && (i < TZ_DEV_NUM); i++) {
		if (of_property_read_string_index(node, "apusys,thermal-zones",
						  i, &tz_name) != 0) {
			LOG_ERR("thermal-zone is not available\n");
			return -EINVAL;
		}

		vpu_tz_dev[i] = thermal_zone_get_zone_by_name(tz_name);
		if (IS_ERR(vpu_tz_dev[i])) {
			LOG_ERR("Error getting vpu thermal zone (%ld), not yet ready?\n",
				PTR_ERR(vpu_tz_dev[i]));
			vpu_tz_dev[i] = NULL;

			return -EPROBE_DEFER;
		}
	}

	pr_info("[%s][%d] tz_cnt = %d, get thermal ok!\n",
		__func__, __LINE__, tz_cnt);
	return 0;
}

int devfreq_set_target(struct device *dev, unsigned long *freq, u32 flags)
{
	struct dev_pm_opp *opp;
	uint8_t normalize_opp = 0;
	unsigned long normalize_freq = 0;
	unsigned long ori_freq;
	int dvfs_user;
	struct apu_dev_power_data *dev_pdata;
	struct apu_pwr_devfreq_st *apu_pwr_devfreq_ptr;

	dev_pdata = (struct apu_dev_power_data *)dev_get_drvdata(dev);

	dvfs_user = dev_pdata->dev_type;
	if (dvfs_user < VPU0 || dvfs_user >= APUSYS_DVFS_USER_NUM)
		return -1;

	if (dvfs_user >= MDLA0)
		dvfs_user = MDLA0;

	LOG_INF("%s, user = %d\n", __func__, dvfs_user);

	apu_pwr_devfreq_ptr = &apu_pwr_devfreq_arr[dvfs_user];

	if (!freq) {
		LOG_ERR("%s freq ptr is NULL\n", __func__);
		return -1;
	}

	/* The freq is an upper bound. opp should be lower */
	flags |= DEVFREQ_FLAG_LEAST_UPPER_BOUND;
	ori_freq = *freq;

	/*
	 * due to pm opp is not allow duplicated freq,
	 * so it is different with our freq table : pm_opp : 9 vs ours : 10
	 * we need to handle opp remap task as well.
	 * devfreq_recommended_opp will help to limit opp range (limit by therm)
	 */
	opp = devfreq_recommended_opp(dev, freq, flags);
	*freq = dev_pm_opp_get_freq(opp);
	normalize_freq = *freq / 1000;
	normalize_opp = apusys_freq_to_opp(
				apusys_user_to_buck_domain[dvfs_user],
				normalize_freq);
	dev_pm_opp_put(opp);

	pr_info("[%s] user = %d, target:%lu limit:%lu (opp:%u)\n",
					__func__, dvfs_user,
					ori_freq / 1000000,
					normalize_freq / 1000,
					normalize_opp);

	if (*freq == apu_pwr_devfreq_ptr->apu_devfreq->previous_freq) {
		LOG_DBG("%s the same freq : %lu\n",
			__func__, normalize_freq / 1000);
		return 0;
	}

	/*
	 * apusys_thermal_en_throttle_cb only distinguish VPU0 or MDLA0
	 * and apply corresponding thermal_opp to related cores.
	 */
	if (dvfs_user <= VPU1)
		dvfs_user = VPU0;
	else
		dvfs_user = MDLA0;

	if (normalize_opp == 0)
		apusys_thermal_dis_throttle_cb(dvfs_user);
	else
		apusys_thermal_en_throttle_cb(dvfs_user, normalize_opp);

	return 0;
}

int devfreq_get_status(struct device *dev, struct devfreq_dev_status *stat)
{
	int dvfs_user;
	struct apu_dev_power_data *dev_pdata;
	struct apu_pwr_devfreq_st *apu_pwr_devfreq_ptr;

	dev_pdata = (struct apu_dev_power_data *)dev_get_drvdata(dev);

	dvfs_user = dev_pdata->dev_type;
	if (dvfs_user < VPU0 || dvfs_user >= APUSYS_DVFS_USER_NUM)
		return -1;

	if (dvfs_user >= MDLA0)
		dvfs_user = MDLA0;

	apu_pwr_devfreq_ptr = &apu_pwr_devfreq_arr[dvfs_user];

	if (!stat)
		return -1;

	/* total_time = busy_time could force simple_ondemand return max freq */
	stat->total_time = 100;
	stat->busy_time = 100;
	stat->current_frequency =
		apu_pwr_devfreq_ptr->apu_devfreq->previous_freq;

	LOG_DBG("%s stat->current_frequency:%lu\n",
				__func__, stat->current_frequency / 1000000);

	return 0;
}

int devfreq_get_cur_freq(struct device *dev, unsigned long *freq)
{
	int dvfs_user;
	struct apu_dev_power_data *dev_pdata;
	struct apu_pwr_devfreq_st *apu_pwr_devfreq_ptr;

	dev_pdata = (struct apu_dev_power_data *)dev_get_drvdata(dev);

	dvfs_user = dev_pdata->dev_type;
	if (dvfs_user < VPU0 || dvfs_user >= APUSYS_DVFS_USER_NUM)
		return -1;

	if (dvfs_user >= MDLA0)
		dvfs_user = MDLA0;

	apu_pwr_devfreq_ptr = &apu_pwr_devfreq_arr[dvfs_user];

	if (!freq)
		return -1;

	*freq = apu_pwr_devfreq_ptr->apu_devfreq->previous_freq;
	LOG_DBG("%s: %lu max:%lu min:%lu\n",
			__func__, *freq / 1000000,
			apu_pwr_devfreq_ptr->apu_devfreq->max_freq / 1000000,
			apu_pwr_devfreq_ptr->apu_devfreq->min_freq / 1000000);
	return 0;
}

static unsigned long apusys_static_power(struct devfreq *devfreq,
					 unsigned long voltage_mv)
{
	return 0;
}

static unsigned long apusys_dynamic_power(struct devfreq *devfreq,
			unsigned long freqHz, unsigned long voltage_mv)
{
	uint8_t opp;
	unsigned long power = 0;
	unsigned long normalize_freq = freqHz / 1000;
	int dvfs_user;
	struct apu_dev_power_data *dev_pdata;

	dev_pdata = (struct apu_dev_power_data *)dev_get_drvdata(
						devfreq->dev.parent);

	dvfs_user = dev_pdata->dev_type;

	LOG_DBG("%s usr:%d\n", __func__, dvfs_user);

	if (dvfs_user < VPU0 || dvfs_user >= APUSYS_DVFS_USER_NUM)
		return -1;

	if (dvfs_user >= MDLA0)
		dvfs_user = MDLA0;

	opp = apusys_freq_to_opp(
		apusys_user_to_buck_domain[dvfs_user], normalize_freq);
	if (opp >= APUSYS_MAX_NUM_OPPS)
		opp = APUSYS_DEFAULT_OPP;

	// need to div core number since power table is total power cross cores
	if (dvfs_user >= VPU0 && dvfs_user <= VPU1)
		power = ((unsigned int)vpu_power_table[
				(enum APU_OPP_INDEX)opp].power);
	else
		power = ((unsigned int)mdla_power_table[
				(enum APU_OPP_INDEX)opp].power);

	power += ((unsigned int)top_power_table[
				(enum APU_OPP_INDEX)opp].power) / 4;

	if (dvfs_user >= MDLA0) {
		mutex_lock(&mdla_lock);
		if (mdla_monitor_cnt == 2)
			power *= 2;
		mutex_unlock(&mdla_lock);
	}

	LOG_DBG("%s freq=%lu, volt=%lu, power=%lu\n",
				__func__, freqHz, voltage_mv, power);

	return power;
}

static int opp_tbl_to_freq_tbl(struct device *dev, enum DVFS_USER user)
{
	enum DVFS_VOLTAGE_DOMAIN buck_domain;
	int opp_num, ret = 0;
	unsigned long rate, volt;

	if (user < VPU0 || user >= APUSYS_DVFS_USER_NUM)
		return -1;

	buck_domain = apusys_user_to_buck_domain[user];

	pr_info("%s buck_domain:%d\n", __func__, buck_domain);
	for (opp_num = 0 ; opp_num < APUSYS_MAX_NUM_OPPS ; opp_num++) {
		rate = apusys_opps.opps[opp_num][buck_domain].freq * 1000;
		volt = apusys_opps.opps[opp_num][buck_domain].voltage;
		ret = dev_pm_opp_add(dev, rate, volt);

		LOG_DBG(
			"%s, dev_pm_opp_adding opp[%d] = (%lu,%lu) ret %d\n",
			__func__, opp_num, rate, volt, ret);

		/* add opp fail and break */
		if (ret)
			break;
	}

	return ret;
}

int register_devfreq_cooling(struct platform_device *pdev, enum DVFS_USER user)
{
	struct device *dev = &pdev->dev;
	struct device_node *of_node;
	int ret = 0;
	struct dev_pm_opp *opp;
	unsigned long rate;
	struct apu_dev_power_data *dev_pdata;
	struct apu_pwr_devfreq_st *apu_pwr_devfreq_ptr;

	/*
	 * only VPU cores and MDLA cores need to be cooling
	 */
	if (user < VPU0 || user >= APUSYS_DVFS_USER_NUM)
		return -1;

	if (user >= MDLA0) {
		mutex_lock(&mdla_lock);
		mdla_register_cnt++;
		if (mdla_register_cnt > 1) {
			mutex_unlock(&mdla_lock);
			return 0;
		}

		user = MDLA0;
		mdla_monitor_cnt++;
		mutex_unlock(&mdla_lock);
	}

	apu_pwr_devfreq_ptr = &apu_pwr_devfreq_arr[user];
	if (!apu_pwr_devfreq_ptr) {
		LOG_ERR("%s, apu_pwr_devfreq_ptr is NULL\n", __func__);
		return -1;
	}

	ret = opp_tbl_to_freq_tbl(dev, user);
	if (ret)
		return ret;

	apu_pwr_devfreq_ptr->profile.initial_freq = 0;
	apu_pwr_devfreq_ptr->profile.polling_ms = DEVFREQ_POOLING_INTERVAL;
	apu_pwr_devfreq_ptr->profile.target = devfreq_set_target;
	apu_pwr_devfreq_ptr->profile.get_dev_status = devfreq_get_status;
	apu_pwr_devfreq_ptr->profile.get_cur_freq = devfreq_get_cur_freq;
	apu_pwr_devfreq_ptr->cooling_power_ops.get_static_power =
						apusys_static_power;
	apu_pwr_devfreq_ptr->cooling_power_ops.get_dynamic_power =
						apusys_dynamic_power;

	apu_pwr_devfreq_ptr->apu_devfreq = devm_devfreq_add_device(
			dev,
			&apu_pwr_devfreq_ptr->profile,
			DEVFREQ_GOV_SIMPLE_ONDEMAND,
			NULL);

	if (IS_ERR(apu_pwr_devfreq_ptr->apu_devfreq)) {
		LOG_ERR("%s error in devm_devfreq_add_device, user = %d\n", __func__, user);
		return PTR_ERR(apu_pwr_devfreq_ptr->apu_devfreq);
	}

	/* set devfreq's min freq */
	rate = 0;
	opp = dev_pm_opp_find_freq_ceil(dev, &rate);
	if (IS_ERR(opp)) {
		ret = PTR_ERR(opp);
		goto remove_devfreq;
	}
	apu_pwr_devfreq_ptr->apu_devfreq->min_freq = rate;
	dev_pm_opp_put(opp);

	/* set devfreq's max freq */
	rate = ULONG_MAX;
	opp = dev_pm_opp_find_freq_floor(dev, &rate);
	if (IS_ERR(opp)) {
		ret = PTR_ERR(opp);
		goto remove_devfreq;
	}
	apu_pwr_devfreq_ptr->apu_devfreq->max_freq = rate;
	dev_pm_opp_put(opp);

	dev_pdata = (struct apu_dev_power_data *)dev_get_drvdata(dev);
	LOG_INF("%s for usr:%d %d\n",
				__func__, user, dev_pdata->dev_type);

	ret = devm_devfreq_register_opp_notifier(
			dev, apu_pwr_devfreq_ptr->apu_devfreq);
	if (ret) {
		LOG_ERR("%s failed to register OPP notifier (%d)\n",
							__func__, ret);
		goto remove_devfreq;
	}

	of_node = of_node_get(dev->of_node);
	apu_pwr_devfreq_ptr->apu_devfreq_cooling =
		of_devfreq_cooling_register_power(
				of_node,
				apu_pwr_devfreq_ptr->apu_devfreq,
				&apu_pwr_devfreq_ptr->cooling_power_ops);
	of_node_put(of_node);

	if (IS_ERR(apu_pwr_devfreq_ptr->apu_devfreq_cooling)) {
		LOG_ERR("%s error in of_devfreq_cooling_register_power\n",
				__func__);
		ret = PTR_ERR(apu_pwr_devfreq_ptr->apu_devfreq_cooling);
		goto unregister_opp_notifier;
	}

	pr_info("[%s][%d] user = %d, register cooling dev ok!\n",
		__func__, __LINE__, user);
	return ret;


unregister_opp_notifier:
	devm_devfreq_unregister_opp_notifier(dev,
					apu_pwr_devfreq_ptr->apu_devfreq);

remove_devfreq:
	devm_devfreq_remove_device(dev, apu_pwr_devfreq_ptr->apu_devfreq);

	LOG_INF("[%s][%d] user = %d, register cooling dev ng!\n",
		__func__, __LINE__, user);
	return ret;
}

void unregister_devfreq_cooling(enum DVFS_USER user)
{
	struct apu_pwr_devfreq_st *apu_pwr_devfreq_ptr;

	if (user < VPU0 || user >= APUSYS_DVFS_USER_NUM)
		return;

	if (user >= MDLA0) {
		mutex_lock(&mdla_lock);
		mdla_register_cnt--;
		if (mdla_register_cnt > 0) {
			mutex_unlock(&mdla_lock);
			return;
		}

		user = MDLA0;
		mutex_unlock(&mdla_lock);
	}

	LOG_INF("%s for usr:%d\n", __func__, user);

	apu_pwr_devfreq_ptr = &apu_pwr_devfreq_arr[user];
	if (!apu_pwr_devfreq_ptr) {
		LOG_ERR("%s, apu_pwr_devfreq_ptr is NULL\n", __func__);
		return;
	}

	if (apu_pwr_devfreq_ptr->apu_devfreq_cooling)
		devfreq_cooling_unregister(
			apu_pwr_devfreq_ptr->apu_devfreq_cooling);

	if (apu_pwr_devfreq_ptr->apu_devfreq) {
		devm_devfreq_unregister_opp_notifier(
			apu_pwr_devfreq_ptr->apu_devfreq->dev.parent,
			apu_pwr_devfreq_ptr->apu_devfreq);

		devm_devfreq_remove_device(
			apu_pwr_devfreq_ptr->apu_devfreq->dev.parent,
			apu_pwr_devfreq_ptr->apu_devfreq);
	}
}

void start_monitor_devfreq_cooling(enum DVFS_USER user)
{
	struct apu_pwr_devfreq_st *apu_pwr_devfreq_ptr;

	if (user < VPU0 || user >= APUSYS_DVFS_USER_NUM)
		return;

	if (user >= MDLA0) {
		mutex_lock(&mdla_lock);
		mdla_monitor_cnt++;
		if (mdla_monitor_cnt > 1) {
			mutex_unlock(&mdla_lock);
			return;
		}

		user = MDLA0;
		mutex_unlock(&mdla_lock);
	}

	LOG_INF("%s for usr:%d\n", __func__, user);
	apu_pwr_devfreq_ptr = &apu_pwr_devfreq_arr[user];
	if (!apu_pwr_devfreq_ptr) {
		LOG_ERR("%s, apu_pwr_devfreq_ptr is NULL\n", __func__);
		return;
	}

	devfreq_resume_device(apu_pwr_devfreq_ptr->apu_devfreq);
}

void stop_monitor_devfreq_cooling(enum DVFS_USER user)
{
	struct apu_pwr_devfreq_st *apu_pwr_devfreq_ptr;

	if (user < VPU0 || user >= APUSYS_DVFS_USER_NUM)
		return;

	if (user >= MDLA0) {
		mutex_lock(&mdla_lock);
		if (mdla_monitor_cnt == 0) {
			mutex_unlock(&mdla_lock);
			return;
		}

		mdla_monitor_cnt--;
		if (mdla_monitor_cnt > 0) {
			mutex_unlock(&mdla_lock);
			return;
		}

		user = MDLA0;
		mutex_unlock(&mdla_lock);
	}

	LOG_INF("%s for usr:%d\n", __func__, user);
	apu_pwr_devfreq_ptr = &apu_pwr_devfreq_arr[user];
	if (!apu_pwr_devfreq_ptr) {
		LOG_ERR("%s, apu_pwr_devfreq_ptr is NULL\n", __func__);
		return;
	}

	devfreq_suspend_device(apu_pwr_devfreq_ptr->apu_devfreq);
}

