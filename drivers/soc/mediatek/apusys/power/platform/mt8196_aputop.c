// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2024 MediaTek Inc.
 */

#include <linux/arm-smccc.h>
#include <linux/devfreq.h>
#include <linux/io.h>
#include <linux/iopoll.h>
#include <linux/mailbox/mtk-apu-mailbox.h>
#include <linux/platform_device.h>
#include <linux/soc/mediatek/mtk_apu_secure.h>
#include <linux/soc/mediatek/mtk_apu_pwr.h>
#include <soc/mediatek/mtk_sip_svc.h>
#include "mt8196_apupwr.h"
#include "mtk_apu_top.h"
#include "mtk_apu_pwr_ipi.h"

static const char *reg_name[APUPW_MAX_REGS] = {
	"apu_rcx", "apu_vcore", "apu_rpc"
};

static struct mtk_apu_power apupw;

static int init_reg_base(struct platform_device *pdev)
{
	struct resource *res;
	int idx = 0;

	for (idx = 0; idx < APUPW_MAX_REGS; idx++) {
		res = platform_get_resource_byname(pdev, IORESOURCE_MEM, reg_name[idx]);
		if (res == NULL) {
			pr_err("%s: get resource \"%s\" fail\n", __func__, reg_name[idx]);
			return -ENODEV;
		}

		pr_debug("%s: get resource \"%s\" pass\n", __func__, reg_name[idx]);

		apupw.regs[idx] = ioremap(res->start, res->end - res->start + 1);
		if (IS_ERR_OR_NULL(apupw.regs[idx])) {
			pr_err("%s: %s remap base fail\n", __func__, reg_name[idx]);
			goto free_ioremap;
		}
		pr_debug("%s: %s remap base 0x%llx to 0x%p\n", __func__, reg_name[idx], res->start,
			 apupw.regs[idx]);
		apupw.phy_addr[idx] = res->start;
	}

	return 0;

free_ioremap:
	idx -= 1;
	for (; idx >= 0; idx--)
		iounmap(apupw.regs[idx]);

	return -ENOMEM;
}

static uint32_t apusys_pwr_smc_call(struct device *dev, uint32_t smc_id, uint32_t a2)
{
	struct arm_smccc_res res;

	dev_info(dev, "%s: smc call %d\n", __func__, smc_id);

	arm_smccc_smc(MTK_SIP_APUSYS_CONTROL, smc_id, a2, 0, 0, 0, 0, 0, &res);
	if (((int) res.a0) < 0)
		dev_info(dev, "%s: smc call %d return error(%lu)\n", __func__, smc_id, res.a0);

	return res.a0;
}

static int __apu_wake_rpc_rcx(struct device *dev)
{
	int ret = 0, val = 0;

	dev_dbg(dev, "%s before wakeup RCX MTK_APU_RPC_INTF_PWR_RDY 0x%x = 0x%x\n", __func__,
		(u32)(apupw.phy_addr[apu_rpc] + MTK_APU_RPC_INTF_PWR_RDY),
		readl(apupw.regs[apu_rpc] + MTK_APU_RPC_INTF_PWR_RDY));

	/* Used RV SMC call to wake up RPC */
	apusys_pwr_smc_call(dev, MTK_APUSYS_KERNEL_OP_APUSYS_PWR_TOP_ON, 0);

	ret = readl_relaxed_poll_timeout_atomic((apupw.regs[apu_rpc] + MTK_APU_RPC_INTF_PWR_RDY),
			val, (val & 0x1UL), 50, 10000);

	if (ret) {
		pr_err("%s polling RPC RDY timeout, ret %d\n", __func__, ret);
		dev_err(dev, "%s RCX MTK_APU_RPC_PWR_ACK 0x%x = 0x%x\n", __func__,
			(u32)(apupw.phy_addr[apu_rpc] + MTK_APU_RPC_PWR_ACK),
			readl(apupw.regs[apu_rpc] + MTK_APU_RPC_PWR_ACK));
		goto out;
	}

	dev_dbg(dev, "%s after wakeup RCX MTK_APU_RPC_INTF_PWR_RDY 0x%x = 0x%x\n", __func__,
		(u32)(apupw.phy_addr[apu_rpc] + MTK_APU_RPC_INTF_PWR_RDY),
		readl(apupw.regs[apu_rpc] + MTK_APU_RPC_INTF_PWR_RDY));

	ret |= readl_relaxed_poll_timeout_atomic((apupw.regs[apu_rpc] + MTK_APU_RPC_STATUS_1),
			val, (val & (0x1 << 13)), 50, 10000);

	if (ret) {
		pr_err("%s polling ARE FSM timeout, ret %d\n", __func__, ret);
		dev_err(dev, "%s RCX MTK_APU_RPC_PWR_ACK 0x%x = 0x%x\n", __func__,
			 (u32)(apupw.phy_addr[apu_rpc] + MTK_APU_RPC_PWR_ACK),
			 readl(apupw.regs[apu_rpc] + MTK_APU_RPC_PWR_ACK));
		goto out;
	}

	/* clear vcore/rcx cgs */
	writel(0xFFFFFFFF, apupw.regs[apu_vcore] + MTK_APU_VCORE_CG_CLR);
	writel(0xFFFFFFFF, apupw.regs[apu_rcx] + MTK_APU_RCX_CG_CLR);

out:
	return ret;
}

static int mt8196_apu_top_on(struct device *dev)
{
	int ret = 0;

	ret = __apu_wake_rpc_rcx(dev);
	if (ret) {
		pr_err("%s fail to wakeup RPC, ret %d\n", __func__, ret);
		return -1;
	}

	dev_dbg(dev, "%s RCX before Spare RG 0x%x = 0x%x\n", __func__,
		(u32)(apupw.phy_addr[apu_rcx] + 0x110), readl(apupw.regs[apu_rcx] + 0x110));

	writel(0x12345678, apupw.regs[apu_rcx] + 0x110);

	dev_dbg(dev, "%s RCX after Spare RG 0x%x = 0x%x\n", __func__,
		(u32)(apupw.phy_addr[apu_rcx] + 0x110), readl(apupw.regs[apu_rcx] + 0x110));

	return 0;
}

static int mtk_apu_set_limit_freq(int max_freq)
{
	struct mtk_apu_pwr_rpmsg_data rpmsg_data;

	memset(&rpmsg_data, 0, sizeof(struct mtk_apu_pwr_rpmsg_data));

	rpmsg_data.cmd = MTK_APU_PWR_SET_LIMIT_FREQ;
	rpmsg_data.data0 = max_freq;
	return mtk_apu_pwr_send_rpmsg(&rpmsg_data, 100);
}

static int mtk_apu_get_remote_freq(void)
{
	struct mtk_apu_pwr_rpmsg_data rpmsg_data;

	memset(&rpmsg_data, 0, sizeof(struct mtk_apu_pwr_rpmsg_data));

	rpmsg_data.cmd = MTK_APU_PWR_GET_CURR_FREQ;
	return mtk_apu_pwr_send_rpmsg(&rpmsg_data, 100);
}

static int mtk_apu_freq_target(struct device *dev, unsigned long *freq, u32 flags)
{
	struct dev_pm_opp *opp;
	unsigned long rate;

	rcu_read_lock();

	flags |= DEVFREQ_FLAG_LEAST_UPPER_BOUND;

	opp = devfreq_recommended_opp(dev, freq, flags);
	if (IS_ERR(opp)) {
		rcu_read_unlock();
		dev_err(dev, "%s: failed to get recommended opp for %lu hz\n", __func__, *freq);
		return PTR_ERR(opp);
	}
	rate = dev_pm_opp_get_freq(opp);

	rcu_read_unlock();

	rate /= 1000; /* to KHz */

	if (mtk_apu_set_limit_freq(rate) == -EPROBE_DEFER)
		dev_warn(dev, "Device is not ready, skip setting limit freq\n");

	return 0;
}

static int mtk_apu_get_cur_freq(struct device *dev, unsigned long *freq)
{
	int ret;

	ret = mtk_apu_get_remote_freq();

	if (ret == -EPROBE_DEFER) {
		dev_warn(dev, "Device is not ready, use default frequency\n");
		*freq = 1800000;
	} else if (ret) {
		dev_err(dev, "Failed to get current frequency, ret = %d\n", ret);
		*freq = 0;
		return ret;
	} else {
		*freq = mtk_apu_get_curr_freq();
	}

	return 0;
}

static struct devfreq_dev_profile devfreq_dev_profile = {
	.initial_freq = 1800000000,
	.polling_ms = 0,
	.target = mtk_apu_freq_target,
	.get_cur_freq = mtk_apu_get_cur_freq,
};

static int mt8196_apu_top_pb(struct platform_device *pdev)
{
	int ret = 0, val = 0;
	struct devfreq *devfreq;

	ret = init_reg_base(pdev);
	if (ret) {
		dev_err(&pdev->dev, "%s: fail to init reg base\n", __func__);
		return ret;
	}

	mt8196_apu_top_on(&pdev->dev);

	ret = readl_relaxed_poll_timeout_atomic((apupw.regs[apu_rpc] + MTK_APU_RPC_INTF_PWR_RDY),
			val, (val & 0x1UL), 50, 10000);
	if (ret) {
		dev_err(&pdev->dev, "%s: RPC not ready\n", __func__);
		return ret;
	}

	/* release hw sema before smmu driver init */
	pr_debug("%s release hw sema before smmu driver init\n", __func__);
	ret = mtk_apu_mbox_write(0x2, 0xA0);
	if (ret) {
		dev_err(&pdev->dev, "%s: Failed to release hw sema (%d)\n", __func__, ret);
		return ret;
	}

	ret = dev_pm_opp_of_add_table(&pdev->dev);
	if (ret)
		dev_err(&pdev->dev, "%s: failed to add opp table (%d)\n", __func__, ret);

	devfreq = devm_devfreq_add_device(&pdev->dev, &devfreq_dev_profile, DEVFREQ_GOV_PERFORMANCE, NULL);
	if (IS_ERR(devfreq))
		dev_err(&pdev->dev, "%s: failed to register devfreq (%ld)\n", __func__, PTR_ERR(devfreq));
	else
		dev_info(&pdev->dev, "%s: registered devfreq\n", __func__);

	dev_set_drvdata(&pdev->dev, &apupw);

	return ret;
}

static int mt8196_apu_top_rm(struct platform_device *pdev)
{
	int idx;

	for (idx = 0; idx < APUPW_MAX_REGS; idx++) {
		if (apupw.regs[idx])
			iounmap(apupw.regs[idx]);
	}

	return 0;
}

int mtk_apu_get_rpc_status(void)
{
	return readl(apupw.regs[apu_rpc] + MTK_APU_RPC_STATUS_1);
}
EXPORT_SYMBOL_NS(mtk_apu_get_rpc_status, MTK_APU_PWR);

int mtk_apu_get_rpc_pwr_status(void)
{
	return readl(apupw.regs[apu_rpc] + MTK_APU_RPC_INTF_PWR_RDY);
}
EXPORT_SYMBOL_NS(mtk_apu_get_rpc_pwr_status, MTK_APU_PWR);

const struct apupwr_plat_data mt8196_plat_data = {
	.plat_aputop_pb = mt8196_apu_top_pb,
	.plat_aputop_rm = mt8196_apu_top_rm,
};
