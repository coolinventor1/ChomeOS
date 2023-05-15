// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2020 MediaTek Inc.
 */

#include <linux/of_irq.h>
#include <linux/interrupt.h>
#include <linux/workqueue.h>
#include <linux/iommu.h>
#include <linux/delay.h>

#include <linux/remoteproc/mediatek_apusys/mtk_apu.h>
#include <linux/remoteproc/mediatek_apusys/mtk_apu_excep.h>
#include <linux/remoteproc/mediatek_apusys/mtk_apu_config.h>
#include <linux/soc/mediatek/mtk_apu_secure.h>
#include <linux/soc/mediatek/mtk_apu_hw_logger.h>

static uint32_t apusys_rv_smc_call(struct device *dev, uint32_t smc_id,
	uint32_t a2)
{
	struct arm_smccc_res res;

	dev_info(dev, "%s: smc call %d\n",
			__func__, smc_id);

	arm_smccc_smc(MTK_SIP_APUSYS_CONTROL, smc_id,
				a2, 0, 0, 0, 0, 0, &res);
	if (((int) res.a0) < 0)
		dev_info(dev, "%s: smc call %d return error(%lx)\n",
			__func__, smc_id, res.a0);

	return res.a0;
}

static irqreturn_t apu_wdt_isr(int irq, void *private_data)
{
	unsigned long flags;
	struct mtk_apu *apu = (struct mtk_apu *) private_data;
	struct device *dev = apu->dev;
	struct mtk_apu_hw_ops *hw_ops = &apu->platdata->ops;
	uint32_t val;

	if ((apu->platdata->flags & F_SECURE_BOOT)) {
		apusys_rv_smc_call(dev,
			MTK_APUSYS_KERNEL_OP_APUSYS_RV_CG_GATING, 0);

		apusys_rv_smc_call(dev,
			MTK_APUSYS_KERNEL_OP_APUSYS_RV_DISABLE_WDT_ISR, 0);

		apusys_rv_smc_call(dev,
			MTK_APUSYS_KERNEL_OP_APUSYS_RV_CLEAR_WDT_ISR, 0);
	} else {
		val = ioread32(apu->apu_wdt);
		if (val != 0x1) {
			dev_info(dev, "%s: skip abnormal isr call(status = 0x%x)\n",
				__func__, val);
			return IRQ_HANDLED;
		}
		spin_lock_irqsave(&apu->reg_lock, flags);
		/* freeze md32 by turn off cg */
		if (!hw_ops->cg_gating) {
			spin_unlock_irqrestore(&apu->reg_lock, flags);
			WARN_ON(1);
			return -EINVAL;
		}
		hw_ops->cg_gating(apu);
		/* disable apu wdt */
		iowrite32(ioread32(apu->apu_wdt + 4) &
			(~(0x1U << 31)), apu->apu_wdt + 4);
		/* clear wdt interrupt */
		iowrite32(0x1, apu->apu_wdt);
		spin_unlock_irqrestore(&apu->reg_lock, flags);
	}

	disable_irq_nosync(apu->wdt_irq_number);
	dev_info(dev, "%s: disable wdt_irq(%d)\n", __func__,
		apu->wdt_irq_number);

	dev_info(dev, "%s +\n", __func__);

	/* since exception is triggered, so bypass power off timeout check */
	apu->bypass_pwr_off_chk = true;

	return IRQ_HANDLED;
}

static int apu_wdt_irq_register(struct platform_device *pdev,
	struct mtk_apu *apu)
{
	struct device *dev = apu->dev;
	int ret = 0;

	apu->wdt_irq_number = platform_get_irq_byname(pdev, "apu_wdt");
	dev_info(dev, "%s: wdt_irq_number = %d\n", __func__, apu->wdt_irq_number);

	ret = devm_request_irq(&pdev->dev, apu->wdt_irq_number, apu_wdt_isr,
			irq_get_trigger_type(apu->wdt_irq_number),
			"apusys_wdt", apu);
	if (ret < 0)
		dev_info(dev, "%s: devm_request_irq Failed to request irq %d: %d\n",
				__func__, apu->wdt_irq_number, ret);

	return ret;
}

int apu_excep_init(struct platform_device *pdev, struct mtk_apu *apu)
{
	int ret = 0;

	ret = apu_wdt_irq_register(pdev, apu);
	if (ret < 0)
		return ret;

	return ret;
}

void apu_excep_remove(struct platform_device *pdev, struct mtk_apu *apu)
{
	struct device *dev = apu->dev;
	unsigned long flags;

	if ((apu->platdata->flags & F_SECURE_BOOT)) {
		apusys_rv_smc_call(dev,
			MTK_APUSYS_KERNEL_OP_APUSYS_RV_DISABLE_WDT_ISR, 0);
		apusys_rv_smc_call(dev,
			MTK_APUSYS_KERNEL_OP_APUSYS_RV_CLEAR_WDT_ISR, 0);
	} else {
		spin_lock_irqsave(&apu->reg_lock, flags);
		/* disable apu wdt */
		iowrite32(ioread32(apu->apu_wdt + 4) &
			(~(0x1U << 31)), apu->apu_wdt + 4);
		/* clear wdt interrupt */
		iowrite32(0x1, apu->apu_wdt);
		spin_unlock_irqrestore(&apu->reg_lock, flags);
	}

	disable_irq(apu->wdt_irq_number);
	dev_info(dev, "%s: disable wdt_irq(%d)\n", __func__,
		apu->wdt_irq_number);
}
