// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2021, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#include <linux/delay.h>
#include <linux/device.h>
#include <linux/iopoll.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/pci.h>
#include <linux/pm_runtime.h>
#include <linux/spinlock.h>

#include "t7xx_mhccif.h"
#include "t7xx_modem_ops.h"
#include "t7xx_monitor.h"
#include "t7xx_pci.h"
#include "t7xx_pcie_mac.h"
#include "t7xx_skb_util.h"

#define RT_IDLE_DELAY 20
#define PM_ACK_TIMEOUT 1500
#define PM_RESOURCE_POLL_TIMEOUT 10000
#define PM_RESOURCE_POLL_STEP 100

#define MTK_IRQ_COUNT 8

static void mtk_dev_sleep_ctrl(struct mtk_pci_dev *mtk_dev, bool enable)
{
	void __iomem *ctrl_reg = IREG_BASE(mtk_dev) + PCIE_MISC_CTRL;
	u32 value;

	value = ioread32(ctrl_reg);
	if (enable)
		value &= ~PCIE_MISC_MAC_SLEEP_DIS;
	else
		value |= PCIE_MISC_MAC_SLEEP_DIS;
	iowrite32(value, ctrl_reg);
}

static inline void mtk_dev_sleep_disable(struct mtk_pci_dev *mtk_dev)
{
	mtk_dev_sleep_ctrl(mtk_dev, 0);
}

static inline void mtk_dev_sleep_enable(struct mtk_pci_dev *mtk_dev)
{
	mtk_dev_sleep_ctrl(mtk_dev, 1);
}

static int mtk_wait_pm_config(struct mtk_pci_dev *mtk_dev)
{
	int ret, val;

	ret = read_poll_timeout(ioread32, val,
				(val & PCIE_RESOURCE_STATUS_MSK) == PCIE_RESOURCE_STATUS_MSK,
				PM_RESOURCE_POLL_STEP, PM_RESOURCE_POLL_TIMEOUT, true,
				IREG_BASE(mtk_dev) + PCIE_RESOURCE_STATUS);
	if (ret == -ETIMEDOUT)
		dev_err(&mtk_dev->pdev->dev, "PM config timeout\n");

	return ret;
}

static int mtk_pci_pm_init(struct mtk_pci_dev *mtk_dev)
{
	struct pci_dev *pdev = mtk_dev->pdev;

	INIT_LIST_HEAD(&mtk_dev->md_pm_entities);

	spin_lock_init(&mtk_dev->md_pm_lock);

	mutex_init(&mtk_dev->md_pm_entity_mtx);

	init_completion(&mtk_dev->l_res_acquire);

	init_completion(&mtk_dev->pm_suspend_ack);
	init_completion(&mtk_dev->pm_resume_ack);
	init_completion(&mtk_dev->pm_suspend_ack_sap);
	init_completion(&mtk_dev->pm_resume_ack_sap);

	atomic_set(&mtk_dev->l_res_lock_count, 0);
	device_init_wakeup(&pdev->dev, true);

	dev_pm_set_driver_flags(&pdev->dev, pdev->dev.power.driver_flags |
				DPM_FLAG_NO_DIRECT_COMPLETE);

	atomic_set(&mtk_dev->md_pm_init_done, 0);
	atomic_set(&mtk_dev->md_pm_resumed, 1);

	atomic_set(&mtk_dev->pm_counter, 0);

	iowrite32(L1_DISABLE_BIT(0), IREG_BASE(mtk_dev) + DIS_ASPM_LOWPWR_SET_0);

	return mtk_wait_pm_config(mtk_dev);
}

void mtk_pci_pm_init_late(struct mtk_pci_dev *mtk_dev)
{
	/* enable the PCIe Resource Lock only after MD deep sleep is done */
	mhccif_mask_clr(mtk_dev,
			D2H_INT_DS_LOCK_ACK |
			D2H_INT_SUSPEND_ACK |
			D2H_INT_RESUME_ACK |
			D2H_INT_SUSPEND_ACK_AP |
			D2H_INT_RESUME_ACK_AP);
	iowrite32(L1_DISABLE_BIT(0), IREG_BASE(mtk_dev) + DIS_ASPM_LOWPWR_CLR_0);
	atomic_inc(&mtk_dev->md_pm_init_done);

	pm_runtime_put_noidle(&mtk_dev->pdev->dev);
}

static int mtk_pci_pm_reinit(struct mtk_pci_dev *mtk_dev)
{
	/* The device is kept in FSM re-init flow
	 * so just roll back PM setting to the init setting.
	 */
	atomic_set(&mtk_dev->md_pm_init_done, 0);
	atomic_set(&mtk_dev->md_pm_resumed, 1);

	pm_runtime_get_noresume(&mtk_dev->pdev->dev);

	iowrite32(L1_DISABLE_BIT(0), IREG_BASE(mtk_dev) + DIS_ASPM_LOWPWR_SET_0);
	return mtk_wait_pm_config(mtk_dev);
}

void mtk_pci_pm_exp_detected(struct mtk_pci_dev *mtk_dev)
{
	iowrite32(L1_DISABLE_BIT(0), IREG_BASE(mtk_dev) + DIS_ASPM_LOWPWR_SET_0);
	mtk_wait_pm_config(mtk_dev);
	atomic_dec(&mtk_dev->md_pm_init_done);
}

int mtk_pci_pm_entity_register(struct mtk_pci_dev *mtk_dev, struct md_pm_entity *pm_entity)
{
	struct md_pm_entity *entity;

	mutex_lock(&mtk_dev->md_pm_entity_mtx);
	list_for_each_entry(entity, &mtk_dev->md_pm_entities, entity) {
		if (entity->id == pm_entity->id) {
			mutex_unlock(&mtk_dev->md_pm_entity_mtx);
			return -EEXIST;
		}
	}
	list_add_tail(&pm_entity->entity, &mtk_dev->md_pm_entities);
	mutex_unlock(&mtk_dev->md_pm_entity_mtx);
	return 0;
}

int mtk_pci_pm_entity_unregister(struct mtk_pci_dev *mtk_dev, struct md_pm_entity *pm_entity)
{
	struct md_pm_entity *entity, *tmp_entity;

	mutex_lock(&mtk_dev->md_pm_entity_mtx);

	list_for_each_entry_safe(entity, tmp_entity, &mtk_dev->md_pm_entities, entity) {
		if (entity->id == pm_entity->id) {
			list_del(&pm_entity->entity);
			mutex_unlock(&mtk_dev->md_pm_entity_mtx);
			return 0;
		}
	}
	mutex_unlock(&mtk_dev->md_pm_entity_mtx);

	return -ENXIO;
}

void mtk_pci_l_resource_wait_complete(struct mtk_pci_dev *mtk_dev)
{
	wait_for_completion(&mtk_dev->l_res_acquire);
}

bool mtk_pci_l_resource_try_wait_complete(struct mtk_pci_dev *mtk_dev)
{
	return try_wait_for_completion(&mtk_dev->l_res_acquire);
}

void mtk_pci_l_resource_lock(struct mtk_pci_dev *mtk_dev)
{
	unsigned long flags;

	if (atomic_read(&mtk_dev->md_pm_init_done) < 1 ||
	    !atomic_read(&mtk_dev->md_pm_resumed)) {
		atomic_inc(&mtk_dev->l_res_lock_count);
		complete_all(&mtk_dev->l_res_acquire);
		return;
	}

	spin_lock_irqsave(&mtk_dev->md_pm_lock, flags);
	if (atomic_inc_return(&mtk_dev->l_res_lock_count) == 1) {
		reinit_completion(&mtk_dev->l_res_acquire);
		mtk_dev_sleep_disable(mtk_dev);

		if ((ioread32(IREG_BASE(mtk_dev) + PCIE_RESOURCE_STATUS) &
		     PCIE_RESOURCE_STATUS_MSK) == PCIE_RESOURCE_STATUS_MSK) {
			spin_unlock_irqrestore(&mtk_dev->md_pm_lock, flags);
			complete_all(&mtk_dev->l_res_acquire);
			return;
		}

		mhccif_h2d_swint_trigger(mtk_dev, H2D_CH_DS_LOCK);
	}
	spin_unlock_irqrestore(&mtk_dev->md_pm_lock, flags);
}

void mtk_pci_l_resource_unlock(struct mtk_pci_dev *mtk_dev)
{
	unsigned long flags;

	if (atomic_read(&mtk_dev->md_pm_init_done) < 1 ||
	    !atomic_read(&mtk_dev->md_pm_resumed)) {
		atomic_dec(&mtk_dev->l_res_lock_count);
		return;
	}

	if (atomic_dec_and_test(&mtk_dev->l_res_lock_count)) {
		spin_lock_irqsave(&mtk_dev->md_pm_lock, flags);
		mtk_dev_sleep_enable(mtk_dev);
		spin_unlock_irqrestore(&mtk_dev->md_pm_lock, flags);
	}
}

static int __mtk_pci_wait_suspend_ack(struct mtk_pci_dev *mtk_dev)
{
	return wait_for_completion_timeout(&mtk_dev->pm_suspend_ack,
					   msecs_to_jiffies(PM_ACK_TIMEOUT));
}

static int __mtk_pci_wait_resume_ack(struct mtk_pci_dev *mtk_dev)
{
	return wait_for_completion_timeout(&mtk_dev->pm_resume_ack,
					   msecs_to_jiffies(PM_ACK_TIMEOUT));
}

static int __mtk_pci_wait_suspend_ack_sap(struct mtk_pci_dev *mtk_dev)
{
	return wait_for_completion_timeout(&mtk_dev->pm_suspend_ack_sap,
					   msecs_to_jiffies(PM_ACK_TIMEOUT));
}

static int __mtk_pci_wait_resume_ack_sap(struct mtk_pci_dev *mtk_dev)
{
	return wait_for_completion_timeout(&mtk_dev->pm_resume_ack_sap,
					   msecs_to_jiffies(PM_ACK_TIMEOUT));
}

/* Counter to distinguish suspend/resume cycles */
static void mtk_pci_pm_counter(struct mtk_pci_dev *mtk_dev, u32 header)
{
	u32 pm_cnt = atomic_inc_return(&mtk_dev->pm_counter) & 0xffff;

	iowrite32(header | pm_cnt,
		  mtk_dev->base_addr.mhccif_rc_base + MHCCIF_H2D_REG_PCIE_PM_COUNTER);
}

static int __mtk_pci_pm_suspend(struct pci_dev *pdev)
{
	struct mtk_pci_dev *mtk_dev = pci_get_drvdata(pdev);
	struct md_pm_entity *entity;
	unsigned long wait_ret;
	enum mtk_pm_id id;
	int ret = 0;

	if (atomic_read(&mtk_dev->md_pm_init_done) < 1) {
		dev_err(&pdev->dev, "[PM] Suspend Exit Because CCCI not Handshaked or in EE\n");
		return -EBUSY;
	}

	iowrite32(L1_DISABLE_BIT(0), IREG_BASE(mtk_dev) + DIS_ASPM_LOWPWR_SET_0);
	ret = mtk_wait_pm_config(mtk_dev);
	if (ret)
		return ret;

	atomic_dec(&mtk_dev->md_pm_resumed);

	mtk_pcie_mac_clear_int(mtk_dev, SAP_RGU_INT);
	atomic_set(&mtk_dev->rgu_pci_irq_en, 0);

	list_for_each_entry(entity, &mtk_dev->md_pm_entities, entity) {
		if (entity->suspend) {
			ret = entity->suspend(mtk_dev, entity->entity_param);
			if (ret) {
				id = entity->id;
				break;
			}
		}
	}

	if (ret) {
		dev_err(&pdev->dev, "[PM] Suspend error %d, id %d\n", ret, id);

		list_for_each_entry(entity, &mtk_dev->md_pm_entities, entity) {
			if (id == entity->id)
				break;
			if (entity->resume)
				entity->resume(mtk_dev, entity->entity_param);
		}
		goto suspend_complete;
	}

	reinit_completion(&mtk_dev->pm_suspend_ack);
	reinit_completion(&mtk_dev->pm_suspend_ack_sap);
	/* Start to let device enter D3/L2 */
	mtk_pci_pm_counter(mtk_dev, PM_SUSPEND_HEADER);
	/* send D3 enter requests */
	mhccif_h2d_swint_trigger(mtk_dev, H2D_CH_SUSPEND_REQ);
	mhccif_h2d_swint_trigger(mtk_dev, H2D_CH_SUSPEND_REQ_AP);

	wait_ret = __mtk_pci_wait_suspend_ack(mtk_dev);
	if (!wait_ret)
		dev_err(&pdev->dev, "[PM] Wait for device suspend ACK timeout\n");

	wait_ret = __mtk_pci_wait_suspend_ack_sap(mtk_dev);
	if (!wait_ret)
		dev_err(&pdev->dev, "[PM] Wait for device suspend ACK timeout-SAP\n");

	/* Each HW's final work */
	list_for_each_entry(entity, &mtk_dev->md_pm_entities, entity) {
		if (entity->suspend_late) {
			ret = entity->suspend_late(mtk_dev, entity->entity_param);
			if (ret) {
				dev_err(&pdev->dev, "[PM] Suspend Late Entry error %d, id %d\n",
					ret, entity->id);
				break;
			}
		}
	}

suspend_complete:
	iowrite32(L1_DISABLE_BIT(0), IREG_BASE(mtk_dev) + DIS_ASPM_LOWPWR_CLR_0);
	if (ret) {
		atomic_inc(&mtk_dev->md_pm_resumed);
		mtk_pcie_mac_set_int(mtk_dev, SAP_RGU_INT);
	}

	return ret;
}

static void mtk_pcie_interrupt_reinit(struct mtk_pci_dev *mtk_dev)
{
	mtk_pcie_mac_msix_cfg(mtk_dev, MTK_IRQ_COUNT);

	/* disable interrupt first and let the IPs enable them */
	iowrite32(MSIX_MSK_SET_ALL, IREG_BASE(mtk_dev) + IMASK_HOST_MSIX_CLR_GRP0_0);

	/* L2 resume device will disable PCIe interrupt, and
	 * this function can re-enable PCIe interrupt for L3,
	 * just do this with no effect.
	 */
	mtk_pcie_mac_interrupts_en(mtk_dev);
	mtk_pcie_mac_set_int(mtk_dev, MHCCIF_INT);
}

static int mtk_pcie_reinit(struct mtk_pci_dev *mtk_dev, bool is_d3)
{
	int ret = pcim_enable_device(mtk_dev->pdev);

	if (ret)
		return ret;

	mtk_pcie_mac_atr_init(mtk_dev);
	mtk_pcie_interrupt_reinit(mtk_dev);

	if (is_d3) {
		mhccif_init(mtk_dev);
		return mtk_pci_pm_reinit(mtk_dev);
	}

	return 0;
}

static int mtk_send_fsm_command(struct mtk_pci_dev *mtk_dev, u32 event)
{
	struct ccci_fsm_ctl *fsm_ctl = fsm_get_entry();
	int ret = -EINVAL;

	switch (event) {
	case CCCI_COMMAND_STOP:
		ret = fsm_append_command(fsm_ctl, CCCI_COMMAND_STOP, 1);
		break;

	case CCCI_COMMAND_PRE_START:
		mtk_pcie_mac_clear_int(mtk_dev, SAP_RGU_INT);
		mtk_pcie_mac_clear_int_status(mtk_dev, SAP_RGU_INT);
		atomic_set(&mtk_dev->rgu_pci_irq_en, 1);
		mtk_pcie_mac_set_int(mtk_dev, SAP_RGU_INT);
		ret = fsm_append_command(fsm_ctl, CCCI_COMMAND_PRE_START, 0);
		break;

	default:
		break;
	}

	if (ret)
		dev_err(&mtk_dev->pdev->dev, "handling fsm cmd %u err %d\n", event, ret);
	return ret;
}

static int __mtk_pci_pm_resume(struct pci_dev *pdev, bool state_check, bool is_runtime)
{
	struct mtk_pci_dev *mtk_dev = pci_get_drvdata(pdev);
	struct md_pm_entity *entity;
	unsigned long wait_ret;
	u32 resume_reg_state;
	int ret = 0;

	pci_set_master(pdev);

	if (atomic_read(&mtk_dev->md_pm_init_done) < 1)
		goto resume_complete;

	/* Get the previous state */
	resume_reg_state = ioread32(IREG_BASE(mtk_dev) + PCIE_PM_RESUME_STATE);

	if (state_check) {
		/* For D3/L3 resume, the device could boot so quickly that the
		 * initial value of the dummy register might be overwritten.
		 * Identify new boots if the ATR src address register is not initialized.
		 */
		u32 atr_reg_val = ioread32(IREG_BASE(mtk_dev) +
					   ATR_PCIE_WIN0_T0_ATR_PARAM_SRC_ADDR);

		if (resume_reg_state == PM_RESUME_REG_STATE_L3 ||
		    (resume_reg_state == PM_RESUME_REG_STATE_INIT &&
		     atr_reg_val == ATR_SRC_ADDR_INVALID)) {
			ret = mtk_send_fsm_command(mtk_dev, CCCI_COMMAND_STOP);
			if (ret)
				return ret;
			ret = mtk_pcie_reinit(mtk_dev, true);
			if (ret)
				return ret;
			mtk_clear_rgu_irq(mtk_dev);
			return mtk_send_fsm_command(mtk_dev, CCCI_COMMAND_PRE_START);
		} else if (resume_reg_state == PM_RESUME_REG_STATE_EXP ||
			   resume_reg_state == PM_RESUME_REG_STATE_L2_EXP) {
			if (resume_reg_state == PM_RESUME_REG_STATE_L2_EXP) {
				ret = mtk_pcie_reinit(mtk_dev, false);
				if (ret)
					return ret;
			}
			atomic_dec(&mtk_dev->md_pm_init_done);
			atomic_set(&mtk_dev->rgu_pci_irq_en, 1);
			mtk_pcie_mac_set_int(mtk_dev, SAP_RGU_INT);

			mhccif_mask_clr(mtk_dev,
					D2H_INT_EXCEPTION_INIT |
					D2H_INT_EXCEPTION_INIT_DONE |
					D2H_INT_EXCEPTION_CLEARQ_DONE |
					D2H_INT_EXCEPTION_ALLQ_RESET |
					D2H_INT_PORT_ENUM);

			return ret;
		} else if (resume_reg_state == PM_RESUME_REG_STATE_L2) {
			ret = mtk_pcie_reinit(mtk_dev, false);
			if (ret)
				return ret;
		} else if (resume_reg_state != PM_RESUME_REG_STATE_L1 &&
			   resume_reg_state != PM_RESUME_REG_STATE_INIT) {
			ret = mtk_send_fsm_command(mtk_dev, CCCI_COMMAND_STOP);
			if (ret)
				return ret;

			mtk_clear_rgu_irq(mtk_dev);
			atomic_dec(&mtk_dev->md_pm_init_done);
			return 0;
		}
	}

	iowrite32(L1_DISABLE_BIT(0), IREG_BASE(mtk_dev) + DIS_ASPM_LOWPWR_SET_0);
	mtk_wait_pm_config(mtk_dev);

	list_for_each_entry(entity, &mtk_dev->md_pm_entities, entity) {
		if (entity->resume_early) {
			ret = entity->resume_early(mtk_dev, entity->entity_param);
			if (ret)
				dev_err(&pdev->dev, "[PM] Resume early Key %d ret %d\n",
					entity->id, ret);
		}
	}

	reinit_completion(&mtk_dev->pm_resume_ack);
	reinit_completion(&mtk_dev->pm_resume_ack_sap);

	mtk_pci_pm_counter(mtk_dev, PM_RESUME_HEADER);
	/* send D3 exit requests */
	mhccif_h2d_swint_trigger(mtk_dev, H2D_CH_RESUME_REQ);
	mhccif_h2d_swint_trigger(mtk_dev, H2D_CH_RESUME_REQ_AP);

	wait_ret = __mtk_pci_wait_resume_ack(mtk_dev);
	if (!wait_ret)
		dev_err(&pdev->dev, "[PM] Wait for device resume ACK timeout\n");

	wait_ret = __mtk_pci_wait_resume_ack_sap(mtk_dev);
	if (!wait_ret)
		dev_err(&pdev->dev, "[PM] Wait for device resume ACK timeout-SAP\n");

	/* Each HW final restore works */
	list_for_each_entry(entity, &mtk_dev->md_pm_entities, entity) {
		if (entity->resume) {
			ret = entity->resume(mtk_dev, entity->entity_param);
			if (ret)
				dev_err(&pdev->dev, "[PM] Resume entry id %d ret %d\n",
					entity->id, ret);
		}
	}

	atomic_set(&mtk_dev->rgu_pci_irq_en, 1);
	mtk_pcie_mac_set_int(mtk_dev, SAP_RGU_INT);

	if (is_runtime)
		pm_runtime_mark_last_busy(&pdev->dev);

resume_complete:
	iowrite32(L1_DISABLE_BIT(0), IREG_BASE(mtk_dev) + DIS_ASPM_LOWPWR_CLR_0);
	atomic_inc(&mtk_dev->md_pm_resumed);

	return ret;
}

static int mtk_pci_pm_resume_noirq(struct device *dev)
{
	struct pci_dev *pdev = to_pci_dev(dev);
	struct mtk_pci_dev *mtk_dev = pci_get_drvdata(pdev);
	void __iomem *pbase = IREG_BASE(mtk_dev);

	/* disable interrupt first and let the IPs enable them */
	iowrite32(MSIX_MSK_SET_ALL, pbase + IMASK_HOST_MSIX_CLR_GRP0_0);

	return 0;
}

static void mtk_pci_shutdown(struct pci_dev *pdev)
{
	__mtk_pci_pm_suspend(pdev);
}

static int mtk_pci_pm_suspend(struct device *dev)
{
	return __mtk_pci_pm_suspend(to_pci_dev(dev));
}

static int mtk_pci_pm_resume(struct device *dev)
{
	return __mtk_pci_pm_resume(to_pci_dev(dev), true, false);
}

static int mtk_pci_pm_thaw(struct device *dev)
{
	return __mtk_pci_pm_resume(to_pci_dev(dev), false, false);
}

static int mtk_pci_pm_runtime_suspend(struct device *dev)
{
	return __mtk_pci_pm_suspend(to_pci_dev(dev));
}

static int mtk_pci_pm_runtime_resume(struct device *dev)
{
	return __mtk_pci_pm_resume(to_pci_dev(dev), true, true);
}

static int mtk_pci_pm_runtime_idle(struct device *dev)
{
	pm_schedule_suspend(dev, RT_IDLE_DELAY * MSEC_PER_SEC);

	return -EBUSY;
}

static const struct dev_pm_ops mtk_pci_pm_ops = {
	.suspend = mtk_pci_pm_suspend,
	.resume = mtk_pci_pm_resume,
	.resume_noirq = mtk_pci_pm_resume_noirq,
	.freeze = mtk_pci_pm_suspend,
	.thaw = mtk_pci_pm_thaw,
	.poweroff = mtk_pci_pm_suspend,
	.restore = mtk_pci_pm_resume,
	.restore_noirq = mtk_pci_pm_resume_noirq,
	.runtime_suspend = mtk_pci_pm_runtime_suspend,
	.runtime_resume = mtk_pci_pm_runtime_resume,
	.runtime_idle = mtk_pci_pm_runtime_idle
};

static int mtk_pcie_bar_init(struct mtk_pci_dev *mtk_dev)
{
	struct device *dev = &mtk_dev->pdev->dev;
	unsigned long res_0_start, res_0_len;
	unsigned long res_2_start, res_2_len;

	res_0_start = pci_resource_start(mtk_dev->pdev, 0);
	res_0_len = pci_resource_len(mtk_dev->pdev, 0);
	res_2_start = pci_resource_start(mtk_dev->pdev, 2);
	res_2_len = pci_resource_len(mtk_dev->pdev, 2);

	if (!devm_request_mem_region(dev, res_0_start, res_0_len, dev->driver->name)) {
		dev_err(dev, "BAR0 already in use\n");
		return -EBUSY;
	}

	IREG_BASE(mtk_dev) = devm_ioremap(dev, res_0_start, res_0_len);
	if (!IREG_BASE(mtk_dev)) {
		dev_err(dev, "error mapping memory for BAR0\n");
		return -ENOMEM;
	}

	if (!devm_request_mem_region(dev, res_2_start, res_2_len, dev->driver->name)) {
		dev_err(dev, "BAR2 already in use\n");
		return -EBUSY;
	}

	mtk_dev->base_addr.pcie_ext_reg_base = devm_ioremap(dev, res_2_start, res_2_len);
	if (!mtk_dev->base_addr.pcie_ext_reg_base) {
		dev_err(dev, "error mapping memory for BAR2\n");
		return -ENOMEM;
	}

	return 0;
}

static int mtk_request_irq(struct pci_dev *pdev)
{
	struct mtk_pci_dev *mtk_dev = pci_get_drvdata(pdev);
	int ret, i;

	for (i = 0; i < MTK_IRQ_COUNT; i++) {
		const char *irq_descr;

		if (!mtk_dev->intr_handler[i])
			continue;
		irq_descr = devm_kasprintf(&pdev->dev, GFP_KERNEL, "%s_%d", pdev->driver->name, i);
		if (!irq_descr)
			return -ENOMEM;

		ret = request_threaded_irq(pci_irq_vector(pdev, i), mtk_dev->intr_handler[i],
					   mtk_dev->intr_thread[i], IRQF_SHARED, irq_descr,
					   mtk_dev->callback_param[i]);
		if (ret) {
			dev_err(&pdev->dev, "failed to request_irq %d: int num %d: %d\n",
				pci_irq_vector(pdev, i), i, ret);
			while (i--) {
				if (!mtk_dev->intr_handler[i])
					continue;
				free_irq(pci_irq_vector(pdev, i), mtk_dev->callback_param[i]);
			}
			return ret;
		}
	}

	return 0;
}

static int mtk_setup_msix(struct mtk_pci_dev *mtk_dev)
{
	int ret;

	ret = pci_alloc_irq_vectors(mtk_dev->pdev, MTK_IRQ_COUNT, MTK_IRQ_COUNT, PCI_IRQ_MSIX);
	if (ret < 0) {
		dev_err(&mtk_dev->pdev->dev, "failed to allocate MSI-X entry, errno %d\n", ret);
		return ret;
	}

	ret = mtk_request_irq(mtk_dev->pdev);
	if (ret) {
		pci_free_irq_vectors(mtk_dev->pdev);
		return ret;
	}

	/* Set MSIX merge config */
	mtk_pcie_mac_msix_cfg(mtk_dev, MTK_IRQ_COUNT);
	return 0;
}

static int mtk_interrupt_init(struct mtk_pci_dev *mtk_dev)
{
	int ret, i;

	if (!mtk_dev->pdev->msix_cap)
		return -EINVAL;

	ret = mtk_setup_msix(mtk_dev);
	if (ret)
		return ret;

	/* let the IPs enable interrupts when they are ready */
	for (i = EXT_INT_START; i < EXT_INT_START + TOTAL_EXT_INT; i++)
		PCIE_MAC_MSIX_MSK_SET(mtk_dev, i);

	return 0;
}

static inline void mtk_pci_infracfg_ao_calc(struct mtk_pci_dev *mtk_dev)
{
	mtk_dev->base_addr.infracfg_ao_base = mtk_dev->base_addr.pcie_ext_reg_base +
					      INFRACFG_AO_DEV_CHIP -
					      mtk_dev->base_addr.pcie_dev_reg_trsl_addr;
}

static void mtk_pci_bridge_configure(struct mtk_pci_dev *mtk_dev, struct pci_dev *pdev)
{
	struct pci_dev *bridge;
	int dpc_cap;
	u16 ctl;

	/* check hotplug capability */
	bridge = pci_upstream_bridge(pdev);
	if (!bridge) {
		dev_err(&pdev->dev, "Bridge is not found\n");
		return;
	}

	/* disable dpc capability */
	dpc_cap = pci_find_ext_capability(bridge, PCI_EXT_CAP_ID_DPC);
	if (dpc_cap) {
		pci_read_config_word(bridge, dpc_cap + PCI_EXP_DPC_CTL, &ctl);
		ctl &= ~(PCI_EXP_DPC_CTL_INT_EN | PCI_EXP_DPC_CTL_EN_FATAL |
			 PCI_EXP_DPC_CTL_EN_NONFATAL);
		pci_write_config_word(bridge, dpc_cap + PCI_EXP_DPC_CTL, ctl);
	}
}

static void mtk_pci_configure_ltr(struct pci_dev *pdev)
{
#ifdef CONFIG_PCIEASPM
	struct pci_dev *bridge;
	u32 cap, ctl;

	if (!pci_is_pcie(pdev))
		return;

	pcie_capability_read_dword(pdev, PCI_EXP_DEVCAP2, &cap);
	if (!(cap & PCI_EXP_DEVCAP2_LTR))
		return;

	bridge = pci_upstream_bridge(pdev);
	if (!bridge) {
		dev_err(&pdev->dev, "Bridge is not found\n");
		return;
	}
	/* re-configure bridge ltr to satisfy remove-rescan case */
	if (bridge->ltr_path == 1) {
		pcie_capability_read_dword(bridge, PCI_EXP_DEVCTL2, &ctl);
		if (!(ctl & PCI_EXP_DEVCTL2_LTR_EN))
			pcie_capability_set_word(bridge, PCI_EXP_DEVCTL2,
						 PCI_EXP_DEVCTL2_LTR_EN);
	}

	/* re-configure device ltr to satisfy remove-rescan case */
	if (pdev->ltr_path == 1) {
		pcie_capability_clear_word(pdev, PCI_EXP_DEVCTL2,
					   PCI_EXP_DEVCTL2_LTR_EN);
		pcie_capability_set_word(pdev, PCI_EXP_DEVCTL2,
					 PCI_EXP_DEVCTL2_LTR_EN);
	}
#endif
}

static int mtk_pci_probe(struct pci_dev *pdev, const struct pci_device_id *id)
{
	struct mtk_pci_dev *mtk_dev;
	int ret;

	mtk_dev = devm_kzalloc(&pdev->dev, sizeof(*mtk_dev), GFP_KERNEL);
	if (!mtk_dev)
		return -ENOMEM;

	dev_set_drvdata(&pdev->dev, mtk_dev);
	mtk_pci_bridge_configure(mtk_dev, pdev);
	ret = pcim_enable_device(pdev);
	if (ret)
		return ret;

	if (!pdev->irq) {
		dev_err(&pdev->dev, "No irq\n");
		return -EINVAL;
	}

	ret = pci_set_dma_mask(pdev, DMA_BIT_MASK(64));
	if (ret) {
		ret = pci_set_dma_mask(pdev, DMA_BIT_MASK(32));
		if (ret) {
			dev_err(&pdev->dev, "couldn't set PCI DMA mask %d\n", ret);
			return ret;
		}
	}
	ret = pci_set_consistent_dma_mask(pdev, DMA_BIT_MASK(64));
	if (ret) {
		ret = pci_set_consistent_dma_mask(pdev, DMA_BIT_MASK(32));
		if (ret) {
			dev_err(&pdev->dev, "couldn't set consistent PCI DMA mask %d\n", ret);
			return ret;
		}
	}
	mtk_dev->pdev = pdev;

	ret = mtk_pcie_bar_init(mtk_dev);
	if (ret)
		return ret;

	ret = mtk_pci_pm_init(mtk_dev);
	if (ret)
		return ret;

	mtk_pcie_mac_atr_init(mtk_dev);
	mtk_pci_infracfg_ao_calc(mtk_dev);
	mhccif_init(mtk_dev);

	ret = ccci_modem_init(mtk_dev);
	if (ret)
		return ret;

	mtk_pcie_mac_interrupts_dis(mtk_dev);
	ret = mtk_interrupt_init(mtk_dev);
	if (ret)
		return ret;

	mtk_pcie_mac_set_int(mtk_dev, MHCCIF_INT);
	mtk_pcie_mac_interrupts_en(mtk_dev);
	pci_set_master(pdev);

	mtk_pci_configure_ltr(pdev);
	return 0;
}

static void mtk_pci_remove(struct pci_dev *pdev)
{
	struct mtk_pci_dev *mtk_dev = pci_get_drvdata(pdev);
	int i;

	ccci_modem_exit(mtk_dev);

	for (i = 0; i < MTK_IRQ_COUNT; i++) {
		if (!mtk_dev->intr_handler[i])
			continue;
		free_irq(pci_irq_vector(pdev, i), mtk_dev->callback_param[i]);
	}

	pci_free_irq_vectors(mtk_dev->pdev);
}

static const struct pci_device_id t7xx_pci_table[] = {
	{ PCI_DEVICE(PCI_VENDOR_ID_MEDIATEK, 0x4d75) },
	{ }
};
MODULE_DEVICE_TABLE(pci, t7xx_pci_table);

static struct pci_driver mtk_pci_driver = {
	.name = "mtk_t7xx",
	.id_table = t7xx_pci_table,
	.probe = mtk_pci_probe,
	.remove = mtk_pci_remove,
	.driver.pm = &mtk_pci_pm_ops,
	.shutdown = mtk_pci_shutdown,
};

static int __init mtk_pci_init(void)
{
	int ret;

	ret = ccci_skb_pool_alloc();
	if (ret)
		return ret;

	ret = pci_register_driver(&mtk_pci_driver);
	if (ret)
		ccci_skb_pool_free();

	return ret;
}
module_init(mtk_pci_init);

static void __exit mtk_pci_cleanup(void)
{
	pci_unregister_driver(&mtk_pci_driver);
	ccci_skb_pool_free();
}
module_exit(mtk_pci_cleanup);

MODULE_AUTHOR("MediaTek Inc");
MODULE_DESCRIPTION("MediaTek PCIe 5G WWAN modem T7XX driver");
MODULE_LICENSE("GPL");
