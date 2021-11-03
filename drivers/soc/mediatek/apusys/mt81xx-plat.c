// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2021 MediaTek Inc.
 */

#include <linux/arm-smccc.h>
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/io.h>
#include <linux/iopoll.h>
#include <linux/of_platform.h>
#include <linux/pm_runtime.h>
#include <linux/sched/clock.h>
#include <linux/soc/mediatek/mtk_sip_svc.h>

#include "apu.h"

static const struct apu_ipi mt81xx_ipi_attrs[APU_IPI_MAX] = {
		   [APU_IPI_INIT] = {
			   .name = "init",
			   .direction = IPI_APU_INITIATE,
			   .ack = IPI_WITHOUT_ACK,
		   },
		   [APU_IPI_NS_SERVICE] = {
			   .name = "name-service",
			   .direction = IPI_APU_INITIATE,
			   .ack = IPI_WITHOUT_ACK,
		   },
		   [APU_IPI_DEEP_IDLE] = {
			   .name = "deep_idle",
			   .direction = IPI_APU_INITIATE,
			   .ack = IPI_WITH_ACK,
		   },
		   [APU_IPI_CTRL_RPMSG] = {
			   .name = "apu-ctrl-rpmsg",
			   .direction = IPI_APU_INITIATE,
			   .ack = IPI_WITH_ACK,
		   },
		   [APU_IPI_MIDDLEWARE] = {
			   .name = "apu-mdw-rpmsg",
			   .direction = IPI_HOST_INITIATE,
			   .ack = IPI_WITH_ACK,
		   },
		   [APU_IPI_REVISER_RPMSG] = {
			   .name = "apu-reviser-rpmsg",
			   .direction = IPI_HOST_INITIATE,
			   .ack = IPI_WITH_ACK,
		   },
		   [APU_IPI_PWR_TX] = {
			   .name = "apupwr-tx-rpmsg",
			   .direction = IPI_HOST_INITIATE,
			   .ack = IPI_WITH_ACK,
		   },
		   [APU_IPI_PWR_RX] = {
			   .name = "apupwr-rx-rpmsg",
			   .direction = IPI_APU_INITIATE,
			   .ack = IPI_WITH_ACK,
		   },
		   [APU_IPI_MDLA_TX] = {
			   .name = "mdla-tx-rpmsg",
			   .direction = IPI_HOST_INITIATE,
			   .ack = IPI_WITH_ACK,
		   },
		   [APU_IPI_MDLA_RX] = {
			   .name = "mdla-rx-rpmsg",
			   .direction = IPI_APU_INITIATE,
			   .ack = IPI_WITH_ACK,
		   },
		   [APU_IPI_TIMESYNC] = {
			   .name = "apu-timesync",
			   .direction = IPI_APU_INITIATE,
			   .ack = IPI_WITH_ACK,
		   },
		   [APU_IPI_EDMA_TX] = {
			   .name = "apu-edma-rpmsg",
			   .direction = IPI_HOST_INITIATE,
			   .ack = IPI_WITHOUT_ACK,
		   },
		   [APU_IPI_MNOC_TX] = {
			   .name = "apu-mnoc-rpmsg",
			   .direction = IPI_HOST_INITIATE,
			   .ack = IPI_WITHOUT_ACK,
		   },
};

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
	if (ares.a0)
		dev_err(apu->dev, "start mcu fail: %lu\n", ares.a0);

	return 0;
}

static int apu_stop_mcu(struct mtk_apu *apu)
{
	struct arm_smccc_res ares;

	arm_smccc_smc(MTK_SIP_APUSYS_CONTROL, MTK_SIP_APU_STOP_MCU,
		      0, 0, 0, 0, 0, 0, &ares);
	if (ares.a0)
		dev_err(apu->dev, "stop mcufail: %lu\n", ares.a0);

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
	iowrite32(ioread32(apu->apu_wdt + WDT_CTRL0) & ~WDT_EN,
		  apu->apu_wdt + WDT_CTRL0);
	/* clear wdt interrupt */
	iowrite32(0x1, apu->apu_wdt);
	spin_unlock_irqrestore(&apu->reg_lock, flags);

	/* Hold runstall */
	apu_stop_mcu(apu);
	return 0;
}

#if 0
static void apu_setup_iommu(struct mtk_apu *apu, int boundary, int ns,
			    int domain)
{
	/*Setup IOMMU */
	iowrite32(boundary, apu->apu_sctrl_reviser + 0x100);
	iowrite32(boundary, apu->apu_sctrl_reviser + 0x104);
	iowrite32((ns << 4) | domain, apu->apu_ao_ctl + 0x10);
}

static void apu_reset_mp(struct mtk_apu *apu)
{
	/* reset uP */
	iowrite32(0, apu->md32_sysctrl);
	mdelay(100);
	/* Enable IOMMU only(iommu_tr_en = 1/acp_en = 0) */
	iowrite32(0xEA9, apu->md32_sysctrl);
}

static void apu_setup_boot(struct mtk_apu *apu)
{
	int boot_from_tcm;

	if (TCM_OFFSET == 0)
		boot_from_tcm = 1;
	else
		boot_from_tcm = 0;

	/* Set uP boot addr to DRAM.
	 * If boot from tcm == 1, boot addr will always map to
	 * 0x1d700000 no matter what value boot_addr is
	 */
	iowrite32((u32)CODE_BUF_DA | boot_from_tcm, apu->apu_ao_ctl + 0x4);

	/* set predefined MPU region for cache access */
	iowrite32(0xAB, apu->apu_ao_ctl);
}

static void apu_start_mp(struct mtk_apu *apu)
{
	unsigned long flags;

	spin_lock_irqsave(&apu->reg_lock, flags);
	/* Release runstall */
	iowrite32(0x0, apu->apu_ao_ctl + 0x8);
	spin_unlock_irqrestore(&apu->reg_lock, flags);
}

static void apu_stop_mp(struct mtk_apu *apu)
{
	unsigned long flags;

	spin_lock_irqsave(&apu->reg_lock, flags);
	/* disable apu wdt */
	iowrite32(ioread32(apu->apu_wdt + 4) &
		(~(0x1U << 31)), apu->apu_wdt + 4);
	/* clear wdt interrupt */
	iowrite32(0x1, apu->apu_wdt);
	/* Hold runstall */
	iowrite32(0x1, apu->apu_ao_ctl + 0x8);
	spin_unlock_irqrestore(&apu->reg_lock, flags);
}

static int mt8195_rproc_start(struct mtk_apu *apu)
{
	int ns = 1; /* Non Secure */
	int domain = 0;
	int boundary = (u32)upper_32_bits(apu->code_da);

	/*Setup IOMMU */
	apu_setup_iommu(apu, boundary, ns, domain);
	apu_reset_mp(apu);
	apu_setup_boot(apu);
	apu_start_mp(apu);

	return 0;
}

static int mt8195_rproc_resume(struct mtk_apu *apu)
{
	int ns = 1; /* Non Secure */
	int domain = 0;
	int boundary = (u32)upper_32_bits(apu->code_da);

	iowrite32(0xEA9, apu->md32_sysctrl);
	apu_setup_iommu(apu, boundary, ns, domain);

	apu_setup_boot(apu);
	apu_start_mp(apu);

	return 0;
}

static int mt8195_rproc_stop(struct mtk_apu *apu)
{
	/* Hold runstall */
	apu_stop_mp(apu);
	return 0;
}
#else
static int mt81xx_rproc_start(struct mtk_apu *apu)
{
	apu_reset_mcu(apu);
	apu_start_mcu(apu);

	return 0;
}

static int mt81xx_rproc_resume(struct mtk_apu *apu)
{
	apu_start_mcu(apu);

	return 0;
}

static int mt81xx_rproc_stop(struct mtk_apu *apu)
{
	unsigned long flags;

	spin_lock_irqsave(&apu->reg_lock, flags);
	/* disable apu wdt */
	iowrite32(ioread32(apu->apu_wdt + WDT_CTRL0) & ~WDT_EN,
		  apu->apu_wdt + WDT_CTRL0);
	/* clear wdt interrupt */
	iowrite32(0x1, apu->apu_wdt);
	spin_unlock_irqrestore(&apu->reg_lock, flags);

	/* Hold runstall */
	apu_stop_mcu(apu);
	return 0;
}
#endif

static int mt81xx_apu_power_init(struct mtk_apu *apu)
{
	struct device *dev = apu->dev;
	struct device_node *np;
	struct platform_device *pdev;

	/* power dev */
	np = of_parse_phandle(dev->of_node, "mediatek,apusys-power", 0);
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

static int mt81xx_apu_power_on(struct mtk_apu *apu)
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

static int mt81xx_apu_power_off(struct mtk_apu *apu)
{
	int ret, timeout;
	u32 val;

	/* wait remote power state */
	ret = readl_relaxed_poll_timeout(apu->apu_mbox + MBOX6_SPARE3,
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
	struct device *dev = apu->dev;
	struct platform_device *pdev = to_platform_device(dev);
	struct resource *res;

	res = platform_get_resource_byname(pdev, IORESOURCE_MEM, "apu_mbox");
	if (!res) {
		dev_info(dev, "%s: apu_mbox get resource fail\n", __func__);
		return -ENODEV;
	}
	apu->apu_mbox = ioremap(res->start, res->end - res->start + 1);
	if (IS_ERR((void const *)apu->apu_mbox)) {
		dev_info(dev, "%s: apu_mbox remap base fail\n", __func__);
		return -ENOMEM;
	}

	res = platform_get_resource_byname(pdev,
					   IORESOURCE_MEM, "md32_sysctrl");
	if (!res) {
		dev_info(dev, "%s: md32_sysctrl get resource fail\n", __func__);
		return -ENODEV;
	}
	apu->md32_sysctrl = ioremap(res->start, res->end - res->start + 1);
	if (IS_ERR((void const *)apu->md32_sysctrl)) {
		dev_info(dev, "%s: md32_sysctrl remap base fail\n", __func__);
		return -ENOMEM;
	}

	res = platform_get_resource_byname(pdev, IORESOURCE_MEM, "apu_wdt");
	if (!res) {
		dev_info(dev, "%s: apu_wdt get resource fail\n", __func__);
		return -ENODEV;
	}
	apu->apu_wdt = ioremap(res->start, res->end - res->start + 1);
	if (IS_ERR((void const *)apu->apu_wdt)) {
		dev_info(dev, "%s: apu_wdt remap base fail\n", __func__);
		return -ENOMEM;
	}

#if IS_ENABLED(CONFIG_MTK_APU_DEBUG)
	apu->md32_debug_apb = ioremap(0x0d19c000, 0x1000);
	if (IS_ERR((void const *)apu->md32_debug_apb)) {
		dev_info(dev, "%s: md32_debug_apb remap base fail\n", __func__);
		return -ENOMEM;
	}

	res = platform_get_resource_byname(pdev, IORESOURCE_MEM, "md32_tcm");
	if (!res) {
		dev_info(dev, "%s: md32_tcm get resource fail\n", __func__);
		return -ENODEV;
	}
	apu->md32_tcm = ioremap_wc(res->start, res->end - res->start + 1);
	if (IS_ERR((void const *)apu->md32_tcm)) {
		dev_info(dev, "%s: md32_tcm remap base fail\n", __func__);
		return -ENOMEM;
	}
#endif

	return 0;
}

static void mt8192_apu_memmap_remove(struct mtk_apu *apu)
{
#if IS_ENABLED(CONFIG_MTK_APU_DEBUG)
	iounmap(apu->md32_tcm);
	iounmap(apu->md32_debug_apb);
#endif
	iounmap(apu->apu_wdt);
	iounmap(apu->md32_sysctrl);
	iounmap(apu->apu_mbox);
}

int mt8195_apu_memmap_init(struct mtk_apu *apu)
{
	struct device *dev = apu->dev;
	struct platform_device *pdev = to_platform_device(dev);
	struct resource *res;

	res = platform_get_resource_byname(pdev, IORESOURCE_MEM, "apu_mbox");
	if (!res) {
		dev_info(dev, "%s: apu_mbox get resource fail\n", __func__);
		return -ENODEV;
	}
	apu->apu_mbox = ioremap(res->start, res->end - res->start + 1);
	if (IS_ERR((void const *)apu->apu_mbox)) {
		dev_info(dev, "%s: apu_mbox remap base fail\n", __func__);
		return -ENOMEM;
	}

	res = platform_get_resource_byname(pdev,
					   IORESOURCE_MEM, "md32_sysctrl");
	if (!res) {
		dev_info(dev, "%s: md32_sysctrl get resource fail\n", __func__);
		return -ENODEV;
	}
	apu->md32_sysctrl = ioremap(res->start, res->end - res->start + 1);
	if (IS_ERR((void const *)apu->md32_sysctrl)) {
		dev_info(dev, "%s: md32_sysctrl remap base fail\n", __func__);
		return -ENOMEM;
	}

	res = platform_get_resource_byname(pdev, IORESOURCE_MEM, "apu_wdt");
	if (!res) {
		dev_info(dev, "%s: apu_wdt get resource fail\n", __func__);
		return -ENODEV;
	}
	apu->apu_wdt = ioremap(res->start, res->end - res->start + 1);
	if (IS_ERR((void const *)apu->apu_wdt)) {
		dev_info(dev, "%s: apu_wdt remap base fail\n", __func__);
		return -ENOMEM;
	}

	res = platform_get_resource_byname(pdev,
					   IORESOURCE_MEM,
					   "apu_sctrl_reviser");
	if (!res) {
		dev_info(dev, "%s: apu_sctrl_reviser get resource fail\n",
			 __func__);
		return -ENODEV;
	}
	apu->apu_sctrl_reviser = ioremap(res->start, res->end - res->start + 1);
	if (IS_ERR((void const *)apu->apu_sctrl_reviser)) {
		dev_info(dev, "%s: apu_sctrl_reviser remap base fail\n",
			 __func__);
		return -ENOMEM;
	}

	res = platform_get_resource_byname(pdev, IORESOURCE_MEM, "apu_ao_ctl");
	if (!res) {
		dev_info(dev, "%s: apu_ao_ctl get resource fail\n", __func__);
		return -ENODEV;
	}
	apu->apu_ao_ctl = ioremap(res->start, res->end - res->start + 1);
	if (IS_ERR((void const *)apu->apu_ao_ctl)) {
		dev_info(dev, "%s: apu_ao_ctl remap base fail\n", __func__);
		return -ENOMEM;
	}

#if IS_ENABLED(CONFIG_MTK_APU_DEBUG)
	apu->md32_debug_apb = ioremap(0x0d19c000, 0x1000);
	if (IS_ERR((void const *)apu->md32_debug_apb)) {
		dev_info(dev, "%s: md32_debug_apb remap base fail\n", __func__);
		return -ENOMEM;
	}

	res = platform_get_resource_byname(pdev, IORESOURCE_MEM, "md32_tcm");
	if (!res) {
		dev_info(dev, "%s: md32_tcm get resource fail\n", __func__);
		return -ENODEV;
	}
	apu->md32_tcm = ioremap_wc(res->start, res->end - res->start + 1);
	if (IS_ERR((void const *)apu->md32_tcm)) {
		dev_info(dev, "%s: md32_tcm remap base fail\n", __func__);
		return -ENOMEM;
	}
#endif

	return 0;
}

static void mt8195_apu_memmap_remove(struct mtk_apu *apu)
{
#if IS_ENABLED(CONFIG_MTK_APU_DEBUG)
	iounmap(apu->md32_tcm);
	iounmap(apu->md32_debug_apb);
#endif
	iounmap(apu->apu_ao_ctl);
	iounmap(apu->apu_sctrl_reviser);
	iounmap(apu->apu_wdt);
	iounmap(apu->md32_sysctrl);
	iounmap(apu->apu_mbox);
}

const struct mtk_apu_platdata mt8192_platdata = {
	.flags		= F_AUTO_BOOT,
	.ipi_attrs = mt81xx_ipi_attrs,
	.ops		= {
		.init	= NULL,
		.exit	= NULL,
		.start	= mt8192_rproc_start,
		.stop	= mt8192_rproc_stop,
		.resume	= mt8192_rproc_resume,
		.apu_memmap_init = mt8192_apu_memmap_init,
		.apu_memmap_remove = mt8192_apu_memmap_remove,
		.cg_gating = NULL,
		.cg_ungating = NULL,
		.rv_cachedump = NULL,
		.power_init = mt81xx_apu_power_init,
		.power_on = mt81xx_apu_power_on,
		.power_off = mt81xx_apu_power_off,
	},
};

const struct mtk_apu_platdata mt8195_platdata = {
	.flags		= F_AUTO_BOOT,
	.ipi_attrs = mt81xx_ipi_attrs,
	.ops		= {
		.init	= NULL,
		.exit	= NULL,
		.start	= mt81xx_rproc_start,
		.stop	= mt81xx_rproc_stop,
		.resume	= mt81xx_rproc_resume,
		.apu_memmap_init = mt8195_apu_memmap_init,
		.apu_memmap_remove = mt8195_apu_memmap_remove,
		.cg_gating = NULL,
		.cg_ungating = NULL,
		.rv_cachedump = NULL,
		.power_init = mt81xx_apu_power_init,
		.power_on = mt81xx_apu_power_on,
		.power_off = mt81xx_apu_power_off,
	},
};
