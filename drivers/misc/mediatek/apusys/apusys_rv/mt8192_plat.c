// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2021 MediaTek Inc.
 */

#include <linux/delay.h>
#include <linux/device.h>
#include <linux/io.h>
#include <linux/iopoll.h>
#include <linux/sched/clock.h>
#include <linux/of_platform.h>
#include <linux/pm_runtime.h>
#include <linux/arm-smccc.h>
#include <linux/soc/mediatek/mtk_sip_svc.h>

#include "apu.h"
#include "apu_hw.h"
#include "apu_config.h"

static void apu_reset_mcu(struct mtk_apu *apu)
{
	u32 reg;

	/* assert mcu reset */
	reg = ioread32(apu->md32_sysctrl);
	iowrite32(reg & ~0x1, apu->md32_sysctrl);

	mdelay(10);

	iowrite32(reg | 0x1, apu->md32_sysctrl);
}

static int apu_start_mcu(struct mtk_apu *apu)
{
	struct arm_smccc_res ares;

	/* initialize IOMMU and ACP config (iommu_tr_en=1, acp_en=0) */
	iowrite32(0xEA9, apu->md32_sysctrl);

	arm_smccc_smc(MTK_SIP_APUSYS_CONTROL, MTK_SIP_APU_START_MCU,
				0, 0, 0, 0, 0, 0, &ares);
	if (ares.a0) {
		dev_err(apu->dev, "start mcu fail: %lu\n", ares.a0);
	}

	return 0;
}

static int apu_stop_mcu(struct mtk_apu *apu)
{
	struct arm_smccc_res ares;

	arm_smccc_smc(MTK_SIP_APUSYS_CONTROL, MTK_SIP_APU_STOP_MCU,
				0, 0, 0, 0, 0, 0, &ares);
	if (ares.a0) {
		dev_err(apu->dev, "stop mcufail: %lu\n", ares.a0);
	}

	return 0;
}

static int mt8192_rproc_init(struct mtk_apu *apu)
{
	return 0;
}

static int mt8192_rproc_exit(struct mtk_apu *apu)
{
	return 0;
}

static int mt8192_rproc_start(struct mtk_apu *apu)
{
	apu_reset_mcu(apu);
	apu_start_mcu(apu);

	return 0;
}

static int mt8192_rproc_resume(struct mtk_apu *apu)
{
	apu_start_mcu(apu);

	return 0;
}

static int mt8192_rproc_stop(struct mtk_apu *apu)
{
	unsigned long flags;

	spin_lock_irqsave(&apu->reg_lock, flags);
	/* disable apu wdt */
	iowrite32(ioread32(apu->apu_wdt + 4) &
		(~(0x1U << 31)), apu->apu_wdt + 4);
	/* clear wdt interrupt */
	iowrite32(0x1, apu->apu_wdt);
	spin_unlock_irqrestore(&apu->reg_lock, flags);

	/* Hold runstall */
	apu_stop_mcu(apu);
	return 0;
}

static int mt8192_apu_power_init(struct mtk_apu *apu)
{
	struct device *dev = apu->dev;
	struct device_node *np;
	struct platform_device *pdev;

	/* power dev */
	np = of_parse_phandle(dev->of_node, "mediatek,apusys_power", 0);
	if (!np) {
		dev_info(dev, "failed to parse apusys_power node\n");
		return -EINVAL;
	}

	if (!of_device_is_available(np)) {
		dev_info(dev, "unable to find apusys_power node\n");
		of_node_put(np);
		return -ENODEV;
	}

	pdev = of_find_device_by_node(np);
	if (!pdev) {
		dev_info(dev, "apusys_power is not ready yet\n");
		of_node_put(np);
		return -EPROBE_DEFER;
	}

	dev_info(dev, "%s: get power_dev, name=%s\n", __func__, pdev->name);

	apu->power_dev = &pdev->dev;
	of_node_put(np);

	return 0;
}

static int mt8192_apu_power_on(struct mtk_apu *apu)
{
	int ret;

	ret = pm_runtime_get_sync(apu->dev);
	if (ret < 0) {
		dev_info(apu->dev,
			 "%s: call to get_sync(dev) failed, ret=%d\n",
			 __func__, ret);
		return ret;
	}

	return 0;
}

static int mt8192_apu_power_off(struct mtk_apu *apu)
{
	int ret, timeout;
	u32 val;

	/* wait remote power state */
	ret = readl_relaxed_poll_timeout(apu->apu_mbox + 0x64C,
					 val,
					 (val & BIT(0)),
					 10, 25000);
	if (ret) {
		dev_err(apu->dev, "Remote WFI not ready\n");
		return ret;
	}

	ret = pm_runtime_put_sync(apu->dev);
	if (ret) {
		dev_info(apu->dev,
			 "%s: call to put_sync(dev) failed, ret=%d\n",
			 __func__, ret);
		return ret;
	}

	/* polling APU TOP rpm state till suspended */
	dev_info(apu->dev, "start polling power off\n");
	timeout = 500;
	while (!pm_runtime_suspended(apu->power_dev) && timeout-- > 0)
		msleep(20);
	if (timeout <= 0) {
		dev_info(apu->dev, "%s: polling power off timeout!!\n",
			 __func__);
		apu_ipi_unlock(apu);
		WARN_ON(0);
		ret = -ETIMEDOUT;
		goto error_get_power_dev;
	}

	dev_info(apu->dev, "polling power done\n");

	return 0;

error_get_power_dev:
	pm_runtime_get_sync(apu->power_dev);

	return ret;
}

int mt8192_apu_memmap_init(struct mtk_apu *apu)
{
	struct platform_device *pdev = apu->pdev;
	struct device *dev = apu->dev;
	struct resource *res;

	res = platform_get_resource_byname(pdev, IORESOURCE_MEM, "apu_mbox");
	if (res == NULL) {
		dev_info(dev, "%s: apu_mbox get resource fail\n", __func__);
		return -ENODEV;
	}
	apu->apu_mbox = ioremap(res->start, res->end - res->start + 1);
	if (IS_ERR((void const *)apu->apu_mbox)) {
		dev_info(dev, "%s: apu_mbox remap base fail\n", __func__);
		return -ENOMEM;
	}

	res = platform_get_resource_byname(
		pdev, IORESOURCE_MEM, "md32_sysctrl");
	if (res == NULL) {
		dev_info(dev, "%s: md32_sysctrl get resource fail\n", __func__);
		return -ENODEV;
	}
	apu->md32_sysctrl = ioremap(
		res->start, res->end - res->start + 1);
	if (IS_ERR((void const *)apu->md32_sysctrl)) {
		dev_info(dev, "%s: md32_sysctrl remap base fail\n", __func__);
		return -ENOMEM;
	}

	apu->md32_debug_apb = ioremap(0x0d19c000, 0x1000);
	if (IS_ERR((void const *)apu->md32_debug_apb)) {
		dev_info(dev, "%s: md32_debug_apb remap base fail\n", __func__);
		return -ENOMEM;
	}

	res = platform_get_resource_byname(pdev, IORESOURCE_MEM, "apu_wdt");
	if (res == NULL) {
		dev_info(dev, "%s: apu_wdt get resource fail\n", __func__);
		return -ENODEV;
	}
	apu->apu_wdt = ioremap(res->start, res->end - res->start + 1);
	if (IS_ERR((void const *)apu->apu_wdt)) {
		dev_info(dev, "%s: apu_wdt remap base fail\n", __func__);
		return -ENOMEM;
	}

	res = platform_get_resource_byname(
		pdev, IORESOURCE_MEM, "apu_sctrl_reviser");
	if (res == NULL) {
		dev_info(dev, "%s: apu_sctrl_reviser get resource fail\n", __func__);
		return -ENODEV;
	}
	apu->apu_sctrl_reviser = ioremap(
		res->start, res->end - res->start + 1);
	if (IS_ERR((void const *)apu->apu_sctrl_reviser)) {
		dev_info(dev, "%s: apu_sctrl_reviser remap base fail\n", __func__);
		return -ENOMEM;
	}

	res = platform_get_resource_byname(pdev, IORESOURCE_MEM, "apu_ao_ctl");
	if (res == NULL) {
		dev_info(dev, "%s: apu_ao_ctl get resource fail\n", __func__);
		return -ENODEV;
	}
	apu->apu_ao_ctl = ioremap(
		res->start, res->end - res->start + 1);
	if (IS_ERR((void const *)apu->apu_ao_ctl)) {
		dev_info(dev, "%s: apu_ao_ctl remap base fail\n", __func__);
		return -ENOMEM;
	}

	res = platform_get_resource_byname(pdev, IORESOURCE_MEM, "md32_tcm");
	if (res == NULL) {
		dev_info(dev, "%s: md32_tcm get resource fail\n", __func__);
		return -ENODEV;
	}

	apu->md32_tcm = ioremap_wc(res->start, res->end - res->start + 1);
	if (IS_ERR((void const *)apu->md32_tcm)) {
		dev_info(dev, "%s: md32_tcm remap base fail\n", __func__);
		return -ENOMEM;
	}

	return 0;
}

static void mt8192_apu_memmap_remove(struct mtk_apu *apu)
{
	iounmap(apu->md32_tcm);
	iounmap(apu->apu_ao_ctl);
	iounmap(apu->apu_wdt);
	iounmap(apu->md32_sysctrl);
	iounmap(apu->md32_debug_apb);
	iounmap(apu->apu_sctrl_reviser);
	iounmap(apu->apu_mbox);
}

static void mt8192_rv_cg_gating(struct mtk_apu *apu)
{
}

static void mt8192_rv_cg_ungating(struct mtk_apu *apu)
{
}

static void mt8192_rv_cachedump(struct mtk_apu *apu)
{
}

const struct mtk_apu_platdata mt8192_platdata = {
	.flags		= F_AUTO_BOOT,
	.ops		= {
		.init	= mt8192_rproc_init,
		.exit	= mt8192_rproc_exit,
		.start	= mt8192_rproc_start,
		.stop	= mt8192_rproc_stop,
		.resume	= mt8192_rproc_resume,
		.apu_memmap_init = mt8192_apu_memmap_init,
		.apu_memmap_remove = mt8192_apu_memmap_remove,
		.cg_gating = mt8192_rv_cg_gating,
		.cg_ungating = mt8192_rv_cg_ungating,
		.rv_cachedump = mt8192_rv_cachedump,
		.power_init = mt8192_apu_power_init,
		.power_on = mt8192_apu_power_on,
		.power_off = mt8192_apu_power_off,
	},
};
