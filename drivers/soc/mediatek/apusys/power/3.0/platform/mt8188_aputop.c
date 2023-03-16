// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2020 MediaTek Inc.
 */

#include <linux/module.h>
#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/io.h>
#include <linux/iopoll.h>
#include <linux/of.h>
#include <linux/of_irq.h>
#include <linux/of_address.h>
#include <linux/of_device.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>
#include <linux/pm_runtime.h>
#include <linux/pm.h>
#include <linux/regulator/consumer.h>
#include <linux/thermal.h>
#include <linux/timer.h>
#include <linux/jiffies.h>

#include <linux/soc/mediatek/mtk_apu_secure.h>
#include "apu-pwr.h"
#include "apu_top.h"
#include "mt8188_apupwr.h"
#include "mt8188_apupwr_prot.h"

#define LOCAL_DBG	(0)

int g_pwr_log_level = APUSYS_PWR_LOG_VERBOSE;

/* Below reg_name has to 1-1 mapping DTS's name */
static const char *reg_name[APUPW_MAX_REGS] = {
	"sys_spm", "bcrm_fmem_pdn", "apu_rcx", "apu_vcore", "apu_md32_mbox",
	"apu_rpc", "apu_pcu", "apu_ao_ctl", "apu_pll", "apu_acc",
	"apu_are0", "apu_are1", "apu_are2",
	"apu_acx0", "apu_acx0_rpc_lite",
};

static void aputop_dump_pwr_res(struct apu_power *apupwr);

/* regulator id */
static struct regulator *vapu_reg_id;
static struct regulator *vsram_reg_id;

struct tiny_dvfs_opp_tbl *opp_tbl;

static uint32_t apusys_pwr_smc_call(struct device *dev, uint32_t smc_id,
		uint32_t a2)
{
	struct arm_smccc_res res;

	arm_smccc_smc(MTK_SIP_APUSYS_CONTROL, smc_id,
			a2, 0, 0, 0, 0, 0, &res);
	if (((int) res.a0) < 0)
		dev_info(dev, "%s: smc call %d return error(%ld)\n",
				__func__,
				smc_id, res.a0);
	return res.a0;
}

static int init_opp_table(struct platform_device *pdev)
{
	static const char * const pll_name[] = {"PLL_CONN", "PLL_RV33",
				   "PLL_MVPU", "PLL_MDLA"};
	static const char * const buck_name[] = {"BUCK_VAPU", "BUCK_VSRAM",
					  "BUCK_VCORE"};
	struct of_phandle_iterator it;
	struct device_node *np, *child_np = NULL;
	struct device *dev = NULL;
	int i, j;
	int ret = 0;
	int opp_num = 0, opp_idx = 0, pll_idx = 0;
	int volt = 0;
	uint64_t freq = 0;
	char buf[128] = {0};

	dev = &pdev->dev;
	of_for_each_phandle(&it, ret, dev->of_node,
			    "operating-points-v2", NULL, 0) {
		np = of_node_get(it.node);
		if (!np) {
			dev_dbg(dev, "of_node_get fail\n");
			return -1;
		}

		if (opp_tbl == NULL) {
			opp_num = of_get_child_count(np);
			opp_tbl = kzalloc(sizeof(*opp_tbl) +
				opp_num * sizeof(struct tiny_dvfs_opp_entry),
				GFP_KERNEL);
			if (IS_ERR_OR_NULL(opp_tbl))
				return -1;

			opp_tbl->tbl_size = opp_num;
		}

		opp_idx = 0;
		do {
			child_np = of_get_next_available_child(np, child_np);
			if (child_np) {
				of_property_read_u64(child_np, "opp-hz", &freq);
				of_property_read_u32(child_np,
						     "opp-microvolt", &volt);

				if (opp_tbl->opp[opp_idx].vapu == 0) {
					opp_tbl->opp[opp_idx].vapu = volt;
				} else if (opp_tbl->opp[opp_idx].vapu < volt) {
					pr_info(
						"[%s][%d] opp[%d] volt mismatch (%d, %d)\n",
						__func__, __LINE__, opp_idx,
						opp_tbl->opp[opp_idx].vapu,
						volt);
				}

				do_div(freq, 1000); /* HZ to KHZ*/
				opp_tbl->opp[opp_idx].pll_freq[pll_idx]
					= (uint32_t)freq;
				LOG_DBG(
					"[%s][%d] opp[%d] pll[%d] freq = %lld\n",
					__func__, __LINE__,
					opp_idx, pll_idx, freq);
				opp_idx++;
			}
		} while (child_np);

		pll_idx++;
		of_node_put(np);
	}

	if (opp_tbl == NULL)
		return 0;

	/* first line */
	ret = sprintf(buf, "| # | %s |", buck_name[0]);
	if (ret < 0)
		pr_info("%s sprintf fail\n", __func__);

	for (i = 0; i < PLL_NUM; i++) {
		ret = sprintf(buf + strlen(buf), " %s |", pll_name[i]);
		if (ret < 0)
			pr_info("%s sprintf fail\n", __func__);
	}
	pr_info("%s\n", buf);

	for (i = 0; i < opp_tbl->tbl_size; i++) {
		buf[0] = 0;
		ret = sprintf(buf + strlen(buf),
			"| %d |   %d  |", i, opp_tbl->opp[i].vapu);
		if (ret < 0)
			pr_info("%s sprintf fail\n", __func__);

		for (j = 0; j < PLL_NUM; j++) {
			ret = sprintf(buf + strlen(buf),
				"  %07d |", opp_tbl->opp[i].pll_freq[j]);
			if (ret < 0)
				pr_info("%s sprintf fail\n", __func__);
		}

		pr_info("%s\n", buf);
	}

	return 0;
}
#if THERMAL_TEMP_UPDATE
static void mt8188_apu_thermal_timer_func(struct timer_list *t)
{
	struct apu_power *apupwr = container_of(t,
						struct apu_power,
						thermal_timer);
	schedule_work(&apupwr->thermal_work);
	mod_timer(t, jiffies + msecs_to_jiffies(TEMP_UPDATE_TIME));
}

static void mt8188_apu_update_temperature_work(struct work_struct *work)
{
	struct apu_power *apupwr = container_of(work,
						struct apu_power, thermal_work);
	mt8188_apu_temperature_sync(apupwr->tz_name);
}

static void mt8188_apu_temperature_sync(struct apu_power *apupwr)
{
	struct thermal_zone_device *apu_tz;
	int temp = 0;
	int ret = 0;

	apu_tz = thermal_zone_get_zone_by_name(apupwr->tz_name);
	if (IS_ERR(apu_tz))
		temp = THERMAL_TEMP_INVALID;

	ret = thermal_zone_get_temp(apu_tz, &temp);
	if (ret)
		temp = THERMAL_TEMP_INVALID;


#if LOCAL_DBG
	LOG_DBG("%s apu current temperature: %d\n", __func__, temp);
#endif
	apu_writel(temp, apupwr->regs[apu_md32_mbox] + THERMAL_SYNC_TEMP_REG);
}

static int init_apu_thermal(struct platform_device *pdev)
{
	struct apu_power *apupwr = platform_get_drvdata(pdev);
	struct device_node *node = pdev->dev.of_node;

	INIT_WORK(&apupwr->thermal_work, &mt8188_apu_update_temperature_work);

	if (of_property_read_string(node,
				    "apusys,thermal-zones",
				    &apupwr->tz_name)) {
		pr_info("%s: parse apu thermal-zones name failed\n", __func__);
		return -EINVAL;
	}
	return 0;
}

static void destroy_apu_thermal(struct platform_device *pdev)
{
	struct apu_power *apupwr = platform_get_drvdata(pdev);

	/* make sure no work_func running after timer delete */
	cancel_work_sync(&apupwr->thermal_work);
}
#endif /* THERMAL_TEMP_UPDATE */

static int init_plat_pwr_res(struct platform_device *pdev)
{
	LOG_DBG("%s %d ++\n", __func__, __LINE__);

	/* vsram */
	vsram_reg_id = regulator_get(&pdev->dev, "vsram");
	if (!vsram_reg_id)
		pr_info("regulator_get vsram_reg_id failed\n");

	/* vapu */
	vapu_reg_id = regulator_get(&pdev->dev, "vapu");
	if (!vapu_reg_id)
		pr_info("regulator_get vapu_reg_id failed\n");

	LOG_DBG("%s %d --\n", __func__, __LINE__);
	return 0;
}

static void destroy_plat_pwr_res(void)
{
	if (vapu_reg_id)
		regulator_put(vapu_reg_id);
	if (vsram_reg_id)
		regulator_put(vsram_reg_id);

	vapu_reg_id  = NULL;
	vsram_reg_id = NULL;
}

#if DEBUG_DUMP_REG
static void aputop_dump_all_reg(struct apu_power *apupwr)
{
	int idx = 0;
	char buf[32];

	for (idx = 0; idx < APUPW_MAX_REGS; idx++) {
		memset(buf, 0, sizeof(buf));
		snprintf(buf, 32, "phys 0x%08x ", (u32)(apupwr->phy_addr[idx]));
		print_hex_dump(KERN_ERR, buf, DUMP_PREFIX_OFFSET, 16, 4,
				apupwr->regs[idx], 0x1000, true);
	}
}
#endif

void mt8188_apu_dump_rpc_status(struct apu_power *apupwr,
				enum t_acx_id id, struct rpc_status_dump *dump)
{
	uint32_t status1 = 0x0;
	uint32_t status2 = 0x0;
	uint32_t status3 = 0x0;

	if (id == ACX0) {
		status1 = apu_readl(apupwr->regs[apu_acx0_rpc_lite]
				+ APU_RPC_INTF_PWR_RDY);
		status2 = apu_readl(apupwr->regs[apu_acx0]
				+ APU_ACX_CONN_CG_CON);
		pr_info(
		"%s ACX0 APU_RPC_INTF_PWR_RDY:0x%08x APU_ACX_CONN_CG_CON:0x%08x\n",
				__func__, status1, status2);
	} else {
		status1 = apu_readl(apupwr->regs[apu_rpc]
				+ APU_RPC_INTF_PWR_RDY);
		status2 = apu_readl(apupwr->regs[apu_vcore]
				+ APUSYS_VCORE_CG_CON);
		status3 = apu_readl(apupwr->regs[apu_rcx]
				+ APU_RCX_CG_CON);
		pr_info(
		"%s RCX APU_RPC_INTF_PWR_RDY:0x%08x APU_VCORE_CG_CON:0x%08x APU_RCX_CG_CON:0x%08x\n",
				__func__, status1, status2, status3);
		/*
		 * print_hex_dump(KERN_ERR, "rpc: ", DUMP_PREFIX_OFFSET,
		 *		16, 4, apupwr->regs[apu_rpc], 0x100, 1);
		 */
	}

	if (!IS_ERR_OR_NULL(dump)) {
		dump->rpc_reg_status = status1;
		dump->conn_reg_status = status2;
		if (id == RCX)
			dump->vcore_reg_status = status3;
	}
}

#if APUPW_DUMP_FROM_APMCU
static void are_dump_entry(struct apu_power *apupwr, int are_hw)
{
	int are_id, are_entry_max_id;
	uint32_t reg, data;
	uint32_t target_data = 0x0;
	void *target_addr = 0x0;
	int entry, err_flag;

	if (are_hw == 0) {
		are_id = apu_are0;
		are_entry_max_id = 238;
	} else if (are_hw == 1) {
		are_id = apu_are1;
		are_entry_max_id = 210;
	} else {
		are_id = apu_are2;
		are_entry_max_id = 237;
	}

	pr_info("APU_ARE_DUMP are_hw:%d offset: 0x%03x = 0x%08x\n",
			are_hw, 0x4, readl(apupwr->regs[are_id] + 0x4));
	pr_info("APU_ARE_DUMP are_hw:%d offset: 0x%03x = 0x%08x\n",
			are_hw, 0x40, readl(apupwr->regs[are_id] + 0x40));
	pr_info("APU_ARE_DUMP are_hw:%d offset: 0x%03x = 0x%08x\n",
			are_hw, 0x44, readl(apupwr->regs[are_id] + 0x44));
	pr_info("APU_ARE_DUMP are_hw:%d offset: 0x%03x = 0x%08x\n",
			are_hw, 0x48, readl(apupwr->regs[are_id] + 0x48));
	pr_info("APU_ARE_DUMP are_hw:%d offset: 0x%03x = 0x%08x\n",
			are_hw, 0x4C, readl(apupwr->regs[are_id] + 0x4C));

	for (entry = 0 ; entry <= 2 ; entry++) {
		pr_info(
		"APU_ARE_DUMP are_hw:%d cfg entry %d = H:0x%08x L:0x%08x\n",
			are_hw, entry,
			readl(apupwr->regs[are_id] +
				APU_ARE_ETRY0_SRAM_H + entry * 4),
			readl(apupwr->regs[are_id] +
				APU_ARE_ETRY0_SRAM_L + entry * 4));
	}

	for (entry = 3 ; entry <= are_entry_max_id ; entry++) {
		reg = readl(apupwr->regs[are_id] +
				APU_ARE_ETRY0_SRAM_H + entry * 4);
		data = readl(apupwr->regs[are_id] +
				APU_ARE_ETRY0_SRAM_L + entry * 4);
		err_flag = 0;
		target_addr = 0x0;
		target_data = 0x0;

		if (reg != 0x0) {
			//pr_info("%s: remapping 0x%08x\n", __func__, reg);
			target_addr = ioremap(reg, PAGE_SIZE);

			if (IS_ERR((void const *)target_addr)) {
				pr_info("%s: remap fail 0x%08x\n",
						__func__, reg);
			} else {
				target_data = readl(target_addr);
				iounmap(target_addr);
				if (target_data != data)
					err_flag = 1;

				pr_info(
					"APU_ARE_DUMP %d-%03d 0x%08x 0x%08x 0x%08lx 0x%08x %d\n",
					are_hw, entry, reg, data,
					(uintptr_t)target_addr, target_data, err_flag);
			}
		}

	}
}
#endif

static int mt8188_apu_top_on(struct device *dev)
{
#if THERMAL_TEMP_UPDATE
	struct apu_power *apupwr = dev_get_drvdata(dev);
#endif
	LOG_DBG("%s +\n", __func__);

#if THERMAL_TEMP_UPDATE
	/* always update apu temp once aputop pwr on */
	mt8188_apu_temperature_sync(apupwr);

	/* use timer to schedule timer to get apu temperature periodically */
	if (apupwr->plat_apu_thermal_timer_func) {
		timer_setup(&apupwr->thermal_timer,
				apupwr->plat_apu_thermal_timer_func, 0);
		apupwr->thermal_timer.expires =
			jiffies + msecs_to_jiffies(TEMP_UPDATE_TIME);

		add_timer(&apupwr->thermal_timer);
	}
#endif
	pr_info("%s -\n", __func__);
	return 0;
}

static int mt8188_apu_top_off(struct device *dev)
{
#if THERMAL_TEMP_UPDATE
	struct apu_power *apupwr = dev_get_drvdata(dev);
#endif
	LOG_DBG("%s +\n", __func__);

#if THERMAL_TEMP_UPDATE
	if (apupwr->plat_apu_thermal_timer_func)
		del_timer_sync(&apupwr->thermal_timer);
#endif

	/* mt8188_apu_dump_rpc_status(apupwr, RCX, NULL); */

	pr_info("%s -\n", __func__);
	return 0;
}

static int mt8188_chip_data_remote_sync(struct apu_power *apupwr,
				 struct plat_cfg_data *plat_cfg)
{
	uint32_t reg_data = 0x0;

	LOG_DBG("%s %d ++\n", __func__, __LINE__);

	reg_data = (plat_cfg->aging_flag & 0xf)
		| ((plat_cfg->hw_id & 0xf) << 4);

	LOG_DBG("%s 0x%08x\n", __func__, reg_data);
	apu_writel(reg_data, apupwr->regs[apu_md32_mbox] + PLAT_CFG_SYNC_REG);

	reg_data = (plat_cfg->freq[0] & 0xFFFF)
			| ((plat_cfg->freq[1] & 0xFFFF) << 16);
	apu_writel(reg_data, apupwr->regs[apu_md32_mbox] + OPP_SYNC_REG0);

	reg_data = (plat_cfg->freq[2] & 0xFFFF)
			| ((plat_cfg->freq[3] & 0xFFFF) << 16);
	apu_writel(reg_data, apupwr->regs[apu_md32_mbox] + OPP_SYNC_REG1);

	reg_data = (plat_cfg->fix_volt & 0xF);
	apu_writel(reg_data, apupwr->regs[apu_md32_mbox] + OPP_SYNC_REG2);

	LOG_DBG("%s %d --\n", __func__, __LINE__);

	return 0;
}

static int init_plat_chip_data(struct platform_device *pdev)
{
	struct plat_cfg_data plat_cfg;
	struct apu_power *apupwr;
	uint32_t aging_attr = 0x0;
	int i;

	apupwr = platform_get_drvdata(pdev);

	memset(&plat_cfg, 0, sizeof(plat_cfg));

	of_property_read_u32(pdev->dev.of_node, "aging_load", &aging_attr);

	plat_cfg.aging_flag = (aging_attr & 0xf);
	plat_cfg.hw_id = 0x0;

	for (i = 0; i < PLL_NUM; i++)
		plat_cfg.freq[i] = opp_tbl->opp[0].pll_freq[i] / 1000; /* MHZ */

	for (i = 1; i < opp_tbl->tbl_size; i++)
		if (opp_tbl->opp[0].vapu != opp_tbl->opp[i].vapu)
			break;

	plat_cfg.fix_volt = (i == opp_tbl->tbl_size) ? 1 : 0;
	LOG_DBG("%s 0x%08x 0x%08x 0x%08x\n", __func__,
		plat_cfg.aging_flag,
		plat_cfg.hw_id,
		aging_attr);

	return mt8188_chip_data_remote_sync(apupwr, &plat_cfg);
}

static int init_reg_base(struct platform_device *pdev, struct apu_power *apupwr)
{
	struct resource *res;
	int idx = 0;

	LOG_DBG("%s %d APUPW_MAX_REGS = %d\n",
			__func__, __LINE__, APUPW_MAX_REGS);

	for (idx = 0; idx < APUPW_MAX_REGS; idx++) {

		res = platform_get_resource_byname(
				pdev, IORESOURCE_MEM, reg_name[idx]);

		if (res == NULL) {
			pr_info("%s: get resource \"%s\" fail\n",
					__func__, reg_name[idx]);
			return -ENODEV;
		}

		LOG_DBG("%s: get resource \"%s\" pass\n",
				__func__, reg_name[idx]);

		apupwr->regs[idx] = ioremap(res->start,
				res->end - res->start + 1);

		if (IS_ERR_OR_NULL(apupwr->regs[idx])) {
			pr_info("%s: %s remap base fail\n",
					__func__, reg_name[idx]);
			return -ENOMEM;
		}

		LOG_DBG("%s: %s remap base 0x%llx to 0x%p\n",
				__func__, reg_name[idx],
				res->start, apupwr->regs[idx]);

		apupwr->phy_addr[idx] = res->start;
	}

	return 0;
}

static int mt8188_init_remote_data_sync(struct apu_power *apupwr)
{
	int i;
	uint32_t reg_offset = 0x0;

	LOG_DBG("%s %d ++\n", __func__, __LINE__);

	for (i = 0 ; i < CLUSTER_NUM ; i++) {
		memset(&apupwr->opp_lmt_tbl[i].dev_opp_lmt, -1,
			sizeof(struct device_opp_limit));
		reg_offset = apupwr->opp_lmt_tbl[i].opp_lmt_reg;
#if LOCAL_DBG
		LOG_DBG("%s apu_md32_mbox:0x%llx, offset:0x%08x\n",
			__func__, (u64)apupwr->regs[apu_md32_mbox], reg_offset);
#endif
		apu_writel(0xffffffff, apupwr->regs[apu_md32_mbox] + reg_offset);
	}

	apu_writel(0x0, apupwr->regs[apu_md32_mbox] + DRV_CFG_SYNC_REG);
	apu_writel(0x0, apupwr->regs[apu_md32_mbox] + PLAT_CFG_SYNC_REG);

	apu_writel(0x0, apupwr->regs[apu_md32_mbox] + OPP_SYNC_REG0);
	apu_writel(0x0, apupwr->regs[apu_md32_mbox] + OPP_SYNC_REG1);
	apu_writel(0x0, apupwr->regs[apu_md32_mbox] + OPP_SYNC_REG2);

	LOG_DBG("%s %d --\n", __func__, __LINE__);

	return 0;
}

static int mt8188_apu_top_pb(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct apu_power *apupwr;
	int i;
	int ret = 0;

	apupwr = devm_kzalloc(dev, sizeof(struct apu_power), GFP_KERNEL);
	if (!apupwr)
		return -ENOMEM;

	platform_set_drvdata(pdev, apupwr);

	apupwr->dev = dev;
	apupwr->plat_data = device_get_match_data(dev);

	for (i = 0; i < CLUSTER_NUM; i++) {
		apupwr->opp_lmt_tbl[i].opp_lmt_reg = ACX0_LIMIT_OPP_REG;
		pr_info("[john] set reg: 0x%08x\n", apupwr->opp_lmt_tbl[i].opp_lmt_reg);
	}


	init_reg_base(pdev, apupwr);
	init_opp_table(pdev);
#if THERMAL_TEMP_UPDATE
	init_apu_thermal(pdev);
#endif
	init_plat_pwr_res(pdev);

	/* enable vsram buck */
	if (vsram_reg_id) {
		ret = regulator_enable(vsram_reg_id);
		if (ret)
			pr_info("[%s][%d] enable vsram regulator failed\n",
				__func__, __LINE__);
		udelay(300);
	}

	/* enable vapu buck */
	if (vapu_reg_id) {
		ret = regulator_enable(vapu_reg_id);
		if (ret)
			pr_info("[%s][%d] enable vapu regulator failed\n",
				__func__, __LINE__);
		udelay(300);
	}

	/* set vsram to default voltage */
	if (vsram_reg_id) {
		regulator_set_voltage(vsram_reg_id, VSRAM_DEF_VOLT,
							VSRAM_DEF_VOLT);
		LOG_DBG("%s vapu sram:%d (en:%d)\n", __func__,
				regulator_get_voltage(vsram_reg_id),
				regulator_is_enabled(vsram_reg_id));
	}

	/* set vapu to default voltage */
	if (vapu_reg_id) {
		regulator_set_voltage(vapu_reg_id, VAPU_DEF_VOLT,
							VAPU_DEF_VOLT);
		LOG_DBG("%s vapu:%d (en:%d)\n", __func__,
				regulator_get_voltage(vapu_reg_id),
				regulator_is_enabled(vapu_reg_id));
	}

	/* set vapu to default voltage */
	if (vapu_reg_id)
		regulator_set_voltage(vapu_reg_id,
				      VAPU_DEF_VOLT, VAPU_DEF_VOLT);

	/* disable vapu buck */
	if (vapu_reg_id) {
		ret = regulator_disable(vapu_reg_id);
		if (ret)
			return ret;
		udelay(10);
	}

	/* disable vsram buck */
	if (vsram_reg_id) {
		ret = regulator_disable(vsram_reg_id);
		if (ret)
			return ret;
		udelay(10);
	}

	//----------------------------------------------------------------------
	// john: below ok

	mt8188_init_remote_data_sync(apupwr);
	init_plat_chip_data(pdev);

	aputop_dump_pwr_res(apupwr);

	/* debugfs */
	pr_info("%s apu_power_debugfs_init +\n", __func__);
	apupwr->dbg_root = NULL;
	apu_power_debugfs_init(apupwr);

	/* init remote ipi channel */
	pr_info("%s register rpmsg driver...\n", __func__);
	ret = apu_power_ipi_init(apupwr);
	if (ret) {
		dev_err(dev, "failed to rpmsg channel\n");
		goto err_exit;
	}
	return 0;

err_exit:
	apu_power_ipi_exit(apupwr);
	apu_power_debugfs_exit();

	return ret;
}

static int mt8188_apu_top_rm(struct platform_device *pdev)
{
	struct apu_power *apupwr = platform_get_drvdata(pdev);
	int idx;

	LOG_DBG("%s +\n", __func__);

#if THERMAL_TEMP_UPDATE
	destroy_apu_thermal(pdev);
#endif
	destroy_plat_pwr_res();

	for (idx = 0; idx < APUPW_MAX_REGS; idx++)
		iounmap(apupwr->regs[idx]);

	kfree(opp_tbl);
	opp_tbl = NULL;

	apu_power_ipi_exit(apupwr);
	apu_power_debugfs_exit();

	LOG_DBG("%s -\n", __func__);

	return 0;
}

static void aputop_dump_pwr_res(struct apu_power *apupwr)
{
	int vapu_en = 0, vapu_mode = 0;
	uint32_t vapu = 0;
	uint32_t vsram = 0;

	if (vapu_reg_id) {
		vapu = regulator_get_voltage(vapu_reg_id);
		vapu_en = regulator_is_enabled(vapu_reg_id);
		vapu_mode = regulator_get_mode(vapu_reg_id);
	}

	if (vsram_reg_id)
		vsram = regulator_get_voltage(vsram_reg_id);

	pr_info("%s vapu:%u(en:%d,mode:%d) vsram:%u\n",
			__func__, vapu, vapu_en, vapu_mode, vsram);

	/* mt8188_apu_dump_rpc_status(apupwr, RCX, NULL); */

#if APU_POWER_BRING_UP
	mt8188_apu_dump_rpc_status(apupwr, ACX0, NULL);
#endif
}

static int mt8188_drv_cfg_remote_sync(struct apu_power *apupwr,
			       struct aputop_func_param *aputop)
{
	struct drv_cfg_data cfg;
	uint32_t reg_data = 0x0;

	cfg.log_level = aputop->param1 & 0xf;
	cfg.dvfs_debounce = aputop->param2 & 0xf;
	cfg.disable_hw_meter = aputop->param3 & 0xf;

	reg_data = cfg.log_level |
		(cfg.dvfs_debounce << 8) |
		(cfg.disable_hw_meter << 16);

	LOG_DBG("%s 0x%08x\n", __func__, reg_data);
	apu_writel(reg_data, apupwr->regs[apu_md32_mbox] + DRV_CFG_SYNC_REG);

	return 0;
}

static inline int over_range_check(int opp)
{
	/* we treat opp -1 as a special hint regard to unlimit opp ! */
	if (opp == -1)
		return -1;
	else if (opp < USER_MAX_OPP_VAL)
		return USER_MAX_OPP_VAL;
	else if (opp > opp_tbl->tbl_size - 1)
		return opp_tbl->tbl_size - 1;
	else
		return opp;
}

static void _opp_limiter(struct apu_power *apupwr,
			 int vpu_max, int vpu_min, int dla_max, int dla_min,
			 enum apu_opp_limit_type type)
{
	int i;
	unsigned int reg_data;
	unsigned int reg_offset;

	vpu_max = over_range_check(vpu_max);
	vpu_min = over_range_check(vpu_min);
	dla_max = over_range_check(dla_max);
	dla_min = over_range_check(dla_min);

	for (i = 0 ; i < CLUSTER_NUM ; i++) {
		apupwr->opp_lmt_tbl[i].dev_opp_lmt.vpu_max = vpu_max & 0x3f;
		apupwr->opp_lmt_tbl[i].dev_opp_lmt.vpu_min = vpu_min & 0x3f;
		apupwr->opp_lmt_tbl[i].dev_opp_lmt.dla_max = dla_max & 0x3f;
		apupwr->opp_lmt_tbl[i].dev_opp_lmt.dla_min = dla_min & 0x3f;
		apupwr->opp_lmt_tbl[i].dev_opp_lmt.lmt_type = type & 0xff;

		reg_data = 0x0;
		reg_data = (((vpu_max & 0x3f) << 0) |	/* [5:0] */
			    ((vpu_min & 0x3f) << 6) |	/* [11:6] */
			    ((dla_max & 0x3f) << 12) |	/* [17:12] */
			    ((dla_min & 0x3f) << 18) |	/* [23:18] */
			    ((type & 0xff) << 24));	/* dedicate 1 byte */

		reg_offset = apupwr->opp_lmt_tbl[i].opp_lmt_reg;

		apu_writel(reg_data, apupwr->regs[apu_md32_mbox] + reg_offset);
	}

}

static void mt8188_aputop_opp_limit(struct apu_power *apupwr,
			     struct aputop_func_param *aputop,
			     enum apu_opp_limit_type type)
{
	int vpu_max, vpu_min, dla_max, dla_min;

	vpu_max = aputop->param1;
	vpu_min = aputop->param2;
	dla_max = aputop->param3;
	dla_min = aputop->param4;

	_opp_limiter(apupwr, vpu_max, vpu_min, dla_max, dla_min, type);
}


static int mt8188_apu_top_func(struct platform_device *pdev,
		enum apu_power_func_id func_id, struct aputop_func_param *aputop)
{
	struct apu_power *apupwr = platform_get_drvdata(pdev);
	char buf[32];
	int ret = 0;

	pr_info("%s func_id : %d\n", __func__, aputop->func_id);

	switch (aputop->func_id) {
	case APUPWR_FUNC_PWR_OFF:
		pm_runtime_put_sync(&pdev->dev);
		break;
	case APUPWR_FUNC_PWR_ON:
		pm_runtime_get_sync(&pdev->dev);
		break;
	case APUPWR_FUNC_OPP_LIMIT_HAL:
		mt8188_aputop_opp_limit(apupwr, aputop, OPP_LIMIT_HAL);
		break;
	case APUPWR_FUNC_OPP_LIMIT_DBG:
		mt8188_aputop_opp_limit(apupwr, aputop, OPP_LIMIT_DEBUG);
		break;
	case APUPWR_FUNC_DUMP_REG:
		aputop_dump_pwr_res(apupwr);

		memset(buf, 0, sizeof(buf));
		ret = snprintf(buf, 32, "phys 0x%08x: ",
				(u32)(apupwr->phy_addr[apu_rpc]));
		if (ret <= 0)
			pr_info("%s: snprintf fail\n", __func__);
		print_hex_dump(KERN_ERR, buf, DUMP_PREFIX_OFFSET, 16, 4,
				apupwr->regs[apu_rpc], 0x300, true);

		memset(buf, 0, sizeof(buf));
		ret = snprintf(buf, 32, "phys 0x%08x: ",
				(u32)(apupwr->phy_addr[apu_pcu]));
		if (ret <= 0)
			pr_info("%s: snprintf fail\n", __func__);
		print_hex_dump(KERN_ERR, buf, DUMP_PREFIX_OFFSET, 16, 4,
				apupwr->regs[apu_pcu], 0x100, true);

		apusys_pwr_smc_call(&pdev->dev,
				MTK_APUSYS_KERNEL_OP_APUSYS_PWR_DUMP, 0);
#if DEBUG_DUMP_REG
		aputop_dump_all_reg(apupwr);
#endif
		break;
	case APUPWR_FUNC_DRV_CFG:
		mt8188_drv_cfg_remote_sync(apupwr, aputop);
		break;
	case APUPWR_FUNC_IPI_TEST:
		test_ipi_wakeup_apu(apupwr);
		break;
	case APUPWR_FUNC_ARE_DUMP1:
#if APUPW_DUMP_FROM_APMCU
		are_dump_entry(apupwr, 0);
		are_dump_entry(apupwr, 1);
#endif
		break;
	case APUPWR_FUNC_ARE_DUMP2:
#if APUPW_DUMP_FROM_APMCU
		are_dump_entry(apupwr, 2);
#endif
		break;
	default:
		pr_info("%s invalid func_id : %d\n", __func__, aputop->func_id);
		return -EINVAL;
	}

	return 0;
}

// john: tmp add below marco
#define to_rpmsg_driver(__drv) container_of(__drv, struct rpmsg_driver, drv)
#define tx_to_apu_power(__d) \
	container_of(__d, struct apu_power, tx_rpmsg_driver)
static int mt8188_apu_top_rpmsg_cb(struct rpmsg_device *rpdev,
			    int cmd, void *data, int len, void *priv, u32 src)
{
	struct device *dev = &rpdev->dev;
	struct rpmsg_driver *rpdrv = to_rpmsg_driver(rpdev->dev.driver);
	struct apu_power *apupwr = tx_to_apu_power(rpdrv);
	int ret = 0;
	int tbl_size = 0;
	int total_tbl_size = 0;
	struct tiny_dvfs_opp_tbl *tmp_opp_tbl;

	switch ((enum apupwr_rpmsg_cmd)cmd) {
	case APUPWR_DEV_CTL:
	case APUPWR_DEV_SET_OPP:
	case APUPWR_PWR_PROFILING:
	case APUPWR_DPIDLE_SKIP:
		/* do nothing */
		break;
	case APUPWR_DUMP_OPP_TBL:
		tbl_size = ((struct tiny_dvfs_opp_tbl *)data)->tbl_size;
		total_tbl_size = sizeof(*opp_tbl) +
				tbl_size * sizeof(struct tiny_dvfs_opp_entry);
		if (len != total_tbl_size) {
			dev_err(dev, "%s: invalid size: len=%d, total_tbl_size=%d\n",
				__func__, len, total_tbl_size);
			ret = -EINVAL;
			break;
		}

		if (opp_tbl == NULL)
			opp_tbl = kzalloc(sizeof(*opp_tbl) + total_tbl_size,
					  GFP_KERNEL);
		else if (opp_tbl->tbl_size < tbl_size) {
			dev_info(dev, "%s: size mismatch, opp_tbl->tbl_size=%d, tbl_size=%d\n",
				__func__, opp_tbl->tbl_size, tbl_size);
			tmp_opp_tbl = kzalloc(total_tbl_size, GFP_KERNEL);
			memcpy(tmp_opp_tbl, opp_tbl, sizeof(*opp_tbl));
			kfree(opp_tbl);
			opp_tbl = tmp_opp_tbl;
		}

		if (IS_ERR_OR_NULL(opp_tbl))
			return -EINVAL;

		memcpy(opp_tbl, data, total_tbl_size);

		break;
	case APUPWR_CURR_STATUS:
		if (len == sizeof(apupwr->curr_info)) {
			memcpy(&apupwr->curr_info,
			       (struct apu_power_curr_info *)data, len);
		} else {
			dev_err(dev, "%s: invalid size: %d/%ld\n",
				__func__, len, sizeof(apupwr->curr_info));
			ret = -EINVAL;
		}
		break;
	default:
		dev_err(dev, "%s: invalid cmd: %d\n", __func__, cmd);
		ret = -EINVAL;
		break;
	}

	return ret;
}

const struct apupwr_plat_data mt8188_plat_data = {
	.plat_name             = "mt8188_apupwr",
	.plat_aputop_on        = mt8188_apu_top_on,
	.plat_aputop_off       = mt8188_apu_top_off,
	.plat_aputop_pb        = mt8188_apu_top_pb,
	.plat_aputop_rm        = mt8188_apu_top_rm,
	.plat_aputop_func      = mt8188_apu_top_func,
	.plat_rpmsg_callback   = mt8188_apu_top_rpmsg_cb,

#if THERMAL_TEMP_UPDATE
	.plat_apu_thermal_timer_func            =
				mt8188_apu_thermal_timer_func,
#endif
};
