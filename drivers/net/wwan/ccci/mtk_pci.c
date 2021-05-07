// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#define pr_fmt(fmt) KBUILD_MODNAME ":pcie:%s: " fmt, __func__
#define dev_fmt(fmt) "pcie: " fmt

#include <linux/acpi.h>
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/dma-mapping.h>
#include <linux/module.h>
#include <linux/pci.h>
#include <linux/pm_runtime.h>
#include <linux/slab.h>
#include <linux/spinlock_types.h>
#include <linux/spinlock.h>
#include <linux/types.h>
#include <linux/io.h>

#include "mtk_pci.h"
#include "mtk_isr.h"
#include "hif/mhccif.h"
#include "ccci_core/ccci_core.h"
#include "ccci_core/modem_sys_1.h"

static unsigned short runtime_idle_delay = 20;
static u32 suspend_wait_timeout_sap = 1500;
static u32 resume_wait_timeout_sap = 1500;
static u32 suspend_wait_timeout = 1500;
static u32 resume_wait_timeout = 1500;
static u32 l_res_polling_period = 100;
static u32 l_res_polling_max = 10000;
static u32 l_res_delayed_unlock_timeout = 100;
static bool l_res_lock_enable = true;
static bool runtime_detect_enable = true;
static bool l_res_delayed_unlock = true;
static bool pm_suspend_enable = true;
static bool l1ss_state_logging;
static bool suspend_direct_complete = true;
static bool rpm_resume_set_powerstate;

/* PCI driver selection metadata. Used by PCI hot plug */
static const struct pci_device_id mtk_dev_ids[] = {
	{PCI_DEVICE(PCI_VENDOR_ID_MEDIATEK, MTK_DEV_T7XX), DEV_CLASS_CELLULAR_MODEM,
	 ~0},
	{0, /* end: all zeroes */ }
};
MODULE_DEVICE_TABLE(pci, mtk_dev_ids);

#ifdef CONFIG_PM
static u32 mtk_pci_get_resume_reg_state(struct mtk_pci_dev *mtk_dev)
{
	return ioread32(IREG_BASE(mtk_dev) + PCIE_DEBUG_DUMMY_3);
}

static void __mtk_dev_pci_resource_lock(struct mtk_pci_dev *mtk_dev)
{
	void __iomem *treg = IREG_BASE(mtk_dev) + PCIE_MISC_CTRL;
	union pcie_misc_ctrl ctrl = (union pcie_misc_ctrl)(ioread32(treg));

	ctrl.bits.pextp_mac_sleep_dis = 1;
	iowrite32(ctrl.raw, treg);
}

static void __mtk_dev_pci_resource_unlock(struct mtk_pci_dev *mtk_dev)
{
	void __iomem *treg = IREG_BASE(mtk_dev) + PCIE_MISC_CTRL;
	union pcie_misc_ctrl ctrl = (union pcie_misc_ctrl)(ioread32(treg));

	ctrl.bits.pextp_mac_sleep_dis = 0;
	iowrite32(ctrl.raw, treg);
}

static int mtk_pci_wait_lss_lock_done(struct mtk_pci_dev *mtk_dev)
{
	u32 polling_time = 0;
	u32 res_state = 0;

	while (polling_time < l_res_polling_max) {
		udelay(l_res_polling_period);

		res_state = ioread32(IREG_BASE(mtk_dev) + PCIE_RESOURCE_STATUS);
		if ((res_state & 0x1F) == 0x1F) {
			dev_dbg(&mtk_dev->pdev->dev, "Polling Done time %d\n", polling_time);
			return 0;
		}

		polling_time += l_res_polling_period;
	}
	dev_err(&mtk_dev->pdev->dev, "achieving max polling time %d res_state = 0x%X\n",
		l_res_polling_max, res_state);

	return -ETIMEDOUT;
}

static void mtk_l_res_unlock_work(struct work_struct *work)
{
	unsigned long flags;
	struct delayed_work *dwork = to_delayed_work(work);

	struct mtk_pci_dev *mtk_dev =
		(struct mtk_pci_dev *)container_of(dwork,
						   struct mtk_pci_dev,
						   l_res_unlock_work);

	spin_lock_irqsave(&mtk_dev->md_pm_lock, flags);

	if (!atomic_read(&mtk_dev->l_res_lock_count))
		__mtk_dev_pci_resource_unlock(mtk_dev);

	spin_unlock_irqrestore(&mtk_dev->md_pm_lock, flags);
}

static void mtk_pci_pm_init(struct mtk_pci_dev *mtk_dev)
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

	INIT_DELAYED_WORK(&mtk_dev->l_res_unlock_work, mtk_l_res_unlock_work);

	atomic_set(&mtk_dev->l_res_lock_count, 0);
	device_init_wakeup(&pdev->dev, true);

	if (!suspend_direct_complete)
		dev_pm_set_driver_flags(&pdev->dev,
					pdev->dev.power.driver_flags |
					DPM_FLAG_NO_DIRECT_COMPLETE);

	atomic_set(&mtk_dev->md_pm_init_done, 0);
	atomic_set(&mtk_dev->md_pm_resumed, 1);
	dev_dbg(&pdev->dev, "[PM] After PM Init usage_count=%d",
		atomic_read(&mtk_dev->pdev->dev.power.usage_count));

	atomic_set(&mtk_dev->pm_counter, 0);

	iowrite32(L1_DISABLE_BIT(0),
		  IREG_BASE(mtk_dev) + DIS_ASPM_LOWPWR_SET_0);
	mtk_pci_wait_lss_lock_done(mtk_dev);
}

void mtk_pci_pm_init_late(struct mtk_pci_dev *mtk_dev)
{
	struct pci_dev *pdev = mtk_dev->pdev;
	unsigned short vend_id;

	/* enable the PCIE Resource Lock only after MD deep sleep is done */
	if (likely(l_res_lock_enable)) {
		mhccif_mask_clr(mtk_dev,
				MHCCIF_D2H_INT_PCIE_DS_LOCK_ACK |
				MHCCIF_D2H_INT_PCIE_PM_SUSPEND_ACK |
				MHCCIF_D2H_INT_PCIE_PM_RESUME_ACK |
				MHCCIF_D2H_INT_PCIE_PM_SUSPEND_ACK_AP |
				MHCCIF_D2H_INT_PCIE_PM_RESUME_ACK_AP);
		iowrite32(L1_DISABLE_BIT(0),
			  IREG_BASE(mtk_dev) + DIS_ASPM_LOWPWR_CLR_0);
		atomic_inc(&mtk_dev->md_pm_init_done);
	}
	/* enable runtime PM only after CCCI HS is done */
	if (likely(runtime_detect_enable)) {
		pm_runtime_put_noidle(&pdev->dev);
		pci_read_config_word(mtk_dev->pdev, PCI_VENDOR_ID, &vend_id);
		dev_dbg(&pdev->dev, "[PM] After PM Late Init usage_count=%d, vend_id=0x%x",
			atomic_read(&mtk_dev->pdev->dev.power.usage_count),
			vend_id);
	}
}

static void mtk_pci_pm_deinit(struct mtk_pci_dev *mtk_dev)
{
	cancel_delayed_work_sync(&mtk_dev->l_res_unlock_work);
}

static void mtk_pci_pm_reinit(struct mtk_pci_dev *mtk_dev)
{
	/* The MTK_DEV is kept in FSM re-init flow
	 * so just roll back PM setting to the init setting
	 */
	atomic_set(&mtk_dev->md_pm_init_done, 0);
	atomic_set(&mtk_dev->md_pm_resumed, 1);

	if (likely(runtime_detect_enable))
		pm_runtime_get_noresume(&mtk_dev->pdev->dev);

	iowrite32(L1_DISABLE_BIT(0),
		  IREG_BASE(mtk_dev) + DIS_ASPM_LOWPWR_SET_0);
	mtk_pci_wait_lss_lock_done(mtk_dev);
}

void mtk_pci_pm_exp_detected(struct mtk_pci_dev *mtk_dev)
{
	iowrite32(L1_DISABLE_BIT(0),
		  IREG_BASE(mtk_dev) + DIS_ASPM_LOWPWR_SET_0);
	mtk_pci_wait_lss_lock_done(mtk_dev);
	atomic_dec(&mtk_dev->md_pm_init_done);
}

int mtk_pci_pm_entity_register(struct mtk_pci_dev *mtk_dev,
			       struct md_pm_entity *pm_entity)
{
	struct md_pm_entity *entity, *tmp_entity;

	dev_dbg(&mtk_dev->pdev->dev, "Registering PM entity %d\n", pm_entity->key);
	mutex_lock(&mtk_dev->md_pm_entity_mtx);
	list_for_each_entry_safe(entity, tmp_entity, &mtk_dev->md_pm_entities, entity) {
		if (entity->key == pm_entity->key) {
			dev_err(&mtk_dev->pdev->dev, "Registering an exist PM entity %d\n",
				pm_entity->key);
			mutex_unlock(&mtk_dev->md_pm_entity_mtx);
			return -EALREADY;
		}
	}
	list_add_tail(&pm_entity->entity, &mtk_dev->md_pm_entities);
	mutex_unlock(&mtk_dev->md_pm_entity_mtx);
	return 0;
}

int mtk_pci_pm_entity_unregister(struct mtk_pci_dev *mtk_dev,
				 struct md_pm_entity *pm_entity)
{
	struct md_pm_entity *entity;

	mutex_lock(&mtk_dev->md_pm_entity_mtx);

	list_for_each_entry(entity, &mtk_dev->md_pm_entities, entity) {
		if (entity->key == pm_entity->key) {
			list_del(&pm_entity->entity);
			mutex_unlock(&mtk_dev->md_pm_entity_mtx);
			return 0;
		}
	}
	mutex_unlock(&mtk_dev->md_pm_entity_mtx);

	return -EALREADY;
}

void mtk_pci_l_resource_wait_complete(struct mtk_pci_dev *mtk_dev, u32 lock_user)
{
	dev_dbg(&mtk_dev->pdev->dev, "[PM] user %d, caller: %ps\n",
		lock_user, __builtin_return_address(0));

	if (likely(mtk_dev->pm_enabled))
		wait_for_completion(&mtk_dev->l_res_acquire);
}

bool mtk_pci_l_resource_try_wait_complete(struct mtk_pci_dev *mtk_dev, u32 lock_user)
{
	bool ret = true;

	dev_dbg(&mtk_dev->pdev->dev, "[PM] try wait user %d, caller: %ps\n",
		lock_user, __builtin_return_address(0));

	if (likely(mtk_dev->pm_enabled))
		ret = try_wait_for_completion(&mtk_dev->l_res_acquire);

	return ret;
}

void mtk_pci_l_resource_lock(struct mtk_pci_dev *mtk_dev, u32 lock_user)
{
	unsigned long flags;

	if (unlikely(!mtk_dev->pm_enabled))
		return;

	if (unlikely((atomic_read(&mtk_dev->md_pm_init_done) < 1) ||
		     (!atomic_read(&mtk_dev->md_pm_resumed)))) {
		atomic_inc(&mtk_dev->l_res_lock_count);
		complete_all(&mtk_dev->l_res_acquire);
		return;
	}

	spin_lock_irqsave(&mtk_dev->md_pm_lock, flags);
	if (atomic_inc_return(&mtk_dev->l_res_lock_count) == 1) {
		reinit_completion(&mtk_dev->l_res_acquire);
		__mtk_dev_pci_resource_lock(mtk_dev);

		if ((ioread32(IREG_BASE(mtk_dev) + PCIE_RESOURCE_STATUS) &
		     0x1F) == 0x1F) {
			spin_unlock_irqrestore(&mtk_dev->md_pm_lock, flags);
			complete_all(&mtk_dev->l_res_acquire);
			return;
		}

		mhccif_rc2ep_swint_trigger(mtk_dev, MHCCIF_H2D_INT_PCIE_DS_LOCK);
		spin_unlock_irqrestore(&mtk_dev->md_pm_lock, flags);
		return;
	}
	spin_unlock_irqrestore(&mtk_dev->md_pm_lock, flags);
}

void mtk_pci_l_resource_unlock(struct mtk_pci_dev *mtk_dev, u32 lock_user)
{
	unsigned long flags;

	if (unlikely(!mtk_dev->pm_enabled))
		return;

	if (unlikely((atomic_read(&mtk_dev->md_pm_init_done) < 1) ||
		     (!atomic_read(&mtk_dev->md_pm_resumed)))) {
		atomic_dec(&mtk_dev->l_res_lock_count);
		return;
	}

	if (atomic_dec_and_test(&mtk_dev->l_res_lock_count)) {
		if (l_res_delayed_unlock) {
			cancel_delayed_work(&mtk_dev->l_res_unlock_work);
			schedule_delayed_work(&mtk_dev->l_res_unlock_work,
					      msecs_to_jiffies(l_res_delayed_unlock_timeout));
		} else {
			spin_lock_irqsave(&mtk_dev->md_pm_lock, flags);
			__mtk_dev_pci_resource_unlock(mtk_dev);
			spin_unlock_irqrestore(&mtk_dev->md_pm_lock, flags);
		}
	}
}

static int __mtk_pci_wait_suspend_ack(struct mtk_pci_dev *mtk_dev)
{
	return wait_for_completion_timeout(&mtk_dev->pm_suspend_ack,
					   msecs_to_jiffies(suspend_wait_timeout));
}

static int __mtk_pci_wait_resume_ack(struct mtk_pci_dev *mtk_dev)
{
	return wait_for_completion_timeout(&mtk_dev->pm_resume_ack,
					   msecs_to_jiffies(resume_wait_timeout));
}

static int __mtk_pci_wait_suspend_ack_sap(struct mtk_pci_dev *mtk_dev)
{
	return wait_for_completion_timeout(&mtk_dev->pm_suspend_ack_sap,
					   msecs_to_jiffies(suspend_wait_timeout_sap));
}

static int __mtk_pci_wait_resume_ack_sap(struct mtk_pci_dev *mtk_dev)
{
	return wait_for_completion_timeout(&mtk_dev->pm_resume_ack_sap,
					   msecs_to_jiffies(resume_wait_timeout_sap));
}

/* Counter to distinguish suspend/resume cycles */
static void mtk_pci_pm_counter(struct mtk_pci_dev *mtk_dev, u32 header)
{
	u32 pm_cnt, cnt_reg;

	pm_cnt = atomic_inc_return(&mtk_dev->pm_counter) & 0xFFFF;
	cnt_reg = header | pm_cnt;
	iowrite32(cnt_reg,
		  mtk_dev->base_addr.mhccif_rc_base + MHCCIF_H2D_REG_PCIE_PM_COUNTER);
}

static int __mtk_pci_pm_suspend(struct mtk_pci_dev *mtk_dev, bool is_runtime)
{
	struct md_pm_entity *entity;
	int ret = 0;
	unsigned long wait_ret;
	unsigned int key = 255;

	if (unlikely(!mtk_dev->pm_enabled))
		return 0;

	if (unlikely(atomic_read(&mtk_dev->md_pm_init_done) < 1)) {
		dev_err(&mtk_dev->pdev->dev,
			"[PM] Suspend Exit Because CCCI not Handshaked or in EE\n");
		return -EFAULT;
	}

	iowrite32(L1_DISABLE_BIT(0),
		  IREG_BASE(mtk_dev) + DIS_ASPM_LOWPWR_SET_0);
	mtk_pci_wait_lss_lock_done(mtk_dev);

	atomic_dec(&mtk_dev->md_pm_resumed);

	mtk_clear_set_int_type(mtk_dev, SAP_RGU_INT, true);
	atomic_set(&mtk_dev->rgu_pci_irq_en, 0);

	list_for_each_entry(entity, &mtk_dev->md_pm_entities, entity) {
		if (entity->suspend) {
			ret = entity->suspend(mtk_dev, entity->entity_param);
			if (ret) {
				key = entity->key;
				break;
			}
		}
	}

	if (ret) {
		dev_err(&mtk_dev->pdev->dev,
			"[PM] Suspend Entry Key %d Fail ret %d, Resume what we have suspended\n",
			key, ret);

		list_for_each_entry(entity, &mtk_dev->md_pm_entities, entity) {
			if (key == entity->key)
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
	/* send d3 enter requests */
	mhccif_rc2ep_swint_trigger(mtk_dev, MHCCIF_H2D_INT_PCIE_PM_SUSPEND_REQ);
	mhccif_rc2ep_swint_trigger(mtk_dev, MHCCIF_H2D_INT_PCIE_PM_SUSPEND_REQ_AP);

	wait_ret = __mtk_pci_wait_suspend_ack(mtk_dev);
	if (!wait_ret)
		dev_err(&mtk_dev->pdev->dev, "[PM] Wait for device suspend ACK timeout\n");

	wait_ret = __mtk_pci_wait_suspend_ack_sap(mtk_dev);
	if (!wait_ret)
		dev_err(&mtk_dev->pdev->dev, "[PM] Wait for device suspend ACK timeout-SAP\n");

	/* Each HW's final work */
	list_for_each_entry(entity, &mtk_dev->md_pm_entities, entity) {
		if (entity->suspend_late) {
			ret = entity->suspend_late(mtk_dev, entity->entity_param);
			if (ret) {
				key = entity->key;
				break;
			}
		}
	}

	if (l_res_delayed_unlock) {
		unsigned long flags = 0;

		cancel_delayed_work_sync(&mtk_dev->l_res_unlock_work);
		if (!atomic_read(&mtk_dev->l_res_lock_count)) {
			spin_lock_irqsave(&mtk_dev->md_pm_lock, flags);
			__mtk_dev_pci_resource_unlock(mtk_dev);
			spin_unlock_irqrestore(&mtk_dev->md_pm_lock, flags);
		} else {
			dev_err(&mtk_dev->pdev->dev, "[PM] resource lock count is not zero.\n");
		}
	}

	if (ret)
		dev_err(&mtk_dev->pdev->dev,
			"[PM] Suspend Late Entry Key %d Failure ret %d\n",
			key, ret);

suspend_complete:
	if (ret || !l1ss_state_logging)
		iowrite32(L1_DISABLE_BIT(0),
			  IREG_BASE(mtk_dev) + DIS_ASPM_LOWPWR_CLR_0);

	if (ret) {
		atomic_inc(&mtk_dev->md_pm_resumed);
		mtk_clear_set_int_type(mtk_dev, SAP_RGU_INT, false);
	}

	return ret;
}

static void mtk_pcie_interrupt_reinit(struct mtk_pci_dev *mtk_dev)
{
	void __iomem *pbase = IREG_BASE(mtk_dev);

	dev_dbg(&mtk_dev->pdev->dev, "MSIX interrupt number %d\n", mtk_dev->irq_count);

	if (mtk_dev->irq_count > 1) {
		if (mtk_dev->irq_count < MTK_IRQ_COUNT)
			mtk_msix_ctrl_cfg(pbase, mtk_dev->irq_count);

		/* disable interrupt first and let the IPs enable them */
		iowrite32(MSIX_MSK_SET_ALL, pbase + IMASK_HOST_MSIX_CLR_GRP0_0);

		/* L2 resume device will disable PCIe interrupt, and
		 * this function can re-enable PCIe interrupt for L3,
		 * just do this with no effect.
		 */
		mtk_enable_disable_int(pbase, true);

		mtk_clear_set_int_type(mtk_dev, MHCCIF_INT, false);
	} else if (mtk_dev->irq_count == 1) {
		union int_hst istat;

		/* Legacy interrupt - unmask interrupt except ATR doorbell */
		mtk_set_host_int_en_mask(pbase);

		/* Enable MHCCIF interrupt and enable it to receive MHCCIF interrupt */
		istat = (union int_hst)(ioread32(pbase + ISTAT_HST));
		istat.bits.MHCCIF_INT = 1;
		iowrite32(istat.raw, pbase + ISTAT_HST);
	}
}

static int mtk_pcie_reinit(struct mtk_pci_dev *mtk_dev, bool pcie_only)
{
	if (pci_enable_device(mtk_dev->pdev) < 0) {
		dev_err(&mtk_dev->pdev->dev, "pci_enable_device return fail\n");
		goto err_dev;
	}

	mtk_atr_init(mtk_dev);

	/* interrupt re-init, in case this is MSIX interrupt with merged entries.*/
	mtk_pcie_interrupt_reinit(mtk_dev);

	/* Enable PCIE bus master */
	pci_set_master(mtk_dev->pdev);

	if (!pcie_only) {
		mhccif_init(mtk_dev);
		mtk_pci_pm_reinit(mtk_dev);
	}

	return 0;
err_dev:
	pci_disable_device(mtk_dev->pdev);
	return -1;
}

static int __mtk_pci_pm_resume(struct mtk_pci_dev *mtk_dev, bool state_check,
			       bool is_runtime, bool from_s4)
{
	struct md_pm_entity *entity;
	int ret = 0;
	unsigned long wait_ret;
	unsigned int key = 255;
	u32 resume_reg_state;

	pci_set_master(mtk_dev->pdev);

	if (unlikely(!mtk_dev->pm_enabled))
		return 0;

	if (unlikely(atomic_read(&mtk_dev->md_pm_init_done) < 1))
		goto resume_complete;

	/* Check where resume from */
	resume_reg_state = mtk_pci_get_resume_reg_state(mtk_dev);

	dev_dbg(&mtk_dev->pdev->dev,
		"[PM] Resume from 0x%x, no_state_check: %d, is_runtime: %d\n",
		resume_reg_state, state_check, is_runtime);

	if (state_check) {
		u32 atr_reg_val;

		/* For D3/L3 resume, the device could boot so quickly that the
		 * initial value of the dummy register might be overwritten.
		 * We use atr_reg_val to help identify new boots.
		 * If it is not set by Host Driver, the value is 0x7F
		 */
		atr_reg_val = ioread32(ATR_PCIE_WIN0_T0_ATR_PARAM_SRC_ADDR_LSB +
					      IREG_BASE(mtk_dev));

		if (resume_reg_state == PM_RESUME_REG_STATE_L3 ||
		    (resume_reg_state == PM_RESUME_REG_STATE_INIT &&  atr_reg_val == 0x7f)) {
			if (mtk_dev->event_callback)
				mtk_dev->event_callback(PCIE_EVENT_L3ENTER,
							mtk_dev->event_callback_param);
			else
				dev_warn(&mtk_dev->pdev->dev, "No fsm_callback\n");
			ret = mtk_pcie_reinit(mtk_dev, false);

			if (ret < 0) {
				dev_err(&mtk_dev->pdev->dev, "PCI reinit fail\n");
				return ret;
			}

			mtk_clear_rgu_irq(mtk_dev);
			if (mtk_dev->event_callback)
				mtk_dev->event_callback(PCIE_EVENT_L3EXIT,
							mtk_dev->event_callback_param);
			return ret;
		} else if (resume_reg_state == PM_RESUME_REG_STATE_EXP ||
			   resume_reg_state == PM_RESUME_REG_STATE_L2_EXP) {
			if (resume_reg_state == PM_RESUME_REG_STATE_L2_EXP) {
				ret = mtk_pcie_reinit(mtk_dev, true);
				if (ret < 0) {
					dev_err(&mtk_dev->pdev->dev, "PCI reinit fail\n");
					return ret;
				}
			}
			atomic_dec(&mtk_dev->md_pm_init_done);
			atomic_set(&mtk_dev->rgu_pci_irq_en, 1);
			mtk_clear_set_int_type(mtk_dev, SAP_RGU_INT, false);

			mhccif_mask_clr(mtk_dev,
					MHCCIF_D2H_INT_EXCEPT_INIT |
					MHCCIF_D2H_INT_EXCEPT_INIT_DONE |
					MHCCIF_D2H_INT_EXCEPT_CLEARQ_DONE |
					MHCCIF_D2H_INT_EXCEPT_ALLQ_RESET |
					MHCCIF_BOOT_FLOW_SYNC);

			return ret;
		} else if (resume_reg_state == PM_RESUME_REG_STATE_L2) {
			ret = mtk_pcie_reinit(mtk_dev, true);
			if (ret < 0) {
				dev_err(&mtk_dev->pdev->dev, "PCI reinit fail\n");
				return ret;
			}
		} else if (resume_reg_state != PM_RESUME_REG_STATE_L1 &&
			   resume_reg_state != PM_RESUME_REG_STATE_INIT) {
			if (mtk_dev->event_callback)
				mtk_dev->event_callback(PCIE_EVENT_L3ENTER,
							mtk_dev->event_callback_param);
			else
				dev_warn(&mtk_dev->pdev->dev, "FSM Callback not registered\n");

			mtk_clear_rgu_irq(mtk_dev);
			atomic_dec(&mtk_dev->md_pm_init_done);
			return ret;
		}
	}

	if (likely(!l1ss_state_logging)) {
		iowrite32(L1_DISABLE_BIT(0),
			  IREG_BASE(mtk_dev) + DIS_ASPM_LOWPWR_SET_0);
		mtk_pci_wait_lss_lock_done(mtk_dev);
	}

	list_for_each_entry(entity, &mtk_dev->md_pm_entities, entity) {
		if (entity->resume_early) {
			ret = entity->resume_early(mtk_dev, entity->entity_param);
			if (ret) {
				key = entity->key;
				dev_err(&mtk_dev->pdev->dev,
					"[PM] Resume early Key %d ret %d\n",
					key, ret);
			}
		}
	}

	reinit_completion(&mtk_dev->pm_resume_ack);
	reinit_completion(&mtk_dev->pm_resume_ack_sap);

	mtk_pci_pm_counter(mtk_dev, PM_RESUME_HEADER);
	/* send d3 exit requests */
	mhccif_rc2ep_swint_trigger(mtk_dev, MHCCIF_H2D_INT_PCIE_PM_RESUME_REQ);
	mhccif_rc2ep_swint_trigger(mtk_dev, MHCCIF_H2D_INT_PCIE_PM_RESUME_REQ_AP);

	wait_ret = __mtk_pci_wait_resume_ack(mtk_dev);
	if (!wait_ret)
		dev_err(&mtk_dev->pdev->dev, "[PM] Wait for device resume ACK timeout\n");

	wait_ret = __mtk_pci_wait_resume_ack_sap(mtk_dev);
	if (!wait_ret)
		dev_err(&mtk_dev->pdev->dev, "[PM] Wait for device resume ACK timeout-SAP\n");

	/* Each HW final restore works */
	list_for_each_entry(entity, &mtk_dev->md_pm_entities, entity) {
		if (entity->resume) {
			ret = entity->resume(mtk_dev, entity->entity_param);
			if (ret) {
				key = entity->key;
				dev_err(&mtk_dev->pdev->dev,
					"[PM] Resume entry key %d ret %d\n",
					key, ret);
			}
		}
	}

	atomic_set(&mtk_dev->rgu_pci_irq_en, 1);
	mtk_clear_set_int_type(mtk_dev, SAP_RGU_INT, false);

	if (is_runtime)
		pm_runtime_mark_last_busy(&mtk_dev->pdev->dev);

resume_complete:
	iowrite32(L1_DISABLE_BIT(0),
		  IREG_BASE(mtk_dev) + DIS_ASPM_LOWPWR_CLR_0);
	atomic_inc(&mtk_dev->md_pm_resumed);
	return ret;
}

static void mtk_pci_shutdown(struct pci_dev *pdev)
{
	struct mtk_pci_dev *mtk_dev;

	mtk_dev = (struct mtk_pci_dev *)pci_get_drvdata(pdev);
	__mtk_pci_pm_suspend(mtk_dev, false);
}

#else
void mtk_pci_l_resource_wait_complete(struct mtk_pci_dev *mtk_dev, u32 lock_user)
{
}

bool mtk_pci_l_resource_try_wait_complete(struct mtk_pci_dev *mtk_dev, u32 lock_user)
{
	return true;
}

void mtk_pci_l_resource_lock(struct mtk_pci_dev *mtk_dev, u32 lock_user)
{
}

void mtk_pci_l_resource_unlock(struct mtk_pci_dev *mtk_dev, u32 lock_user)
{
}

#endif

void mtk_pm_runtime_get(struct mtk_pci_dev *mtk_dev)
{
	if (unlikely(!mtk_dev->pm_enabled))
		return;

	pm_runtime_get(&mtk_dev->pdev->dev);
}

int mtk_pm_runtime_get_sync(struct mtk_pci_dev *mtk_dev)
{
	if (unlikely(!mtk_dev->pm_enabled))
		return 0;

	return pm_runtime_get_sync(&mtk_dev->pdev->dev);
}

void mtk_pm_runtime_put(struct mtk_pci_dev *mtk_dev)
{
	if (unlikely(!mtk_dev->pm_enabled))
		return;

	pm_runtime_put(&mtk_dev->pdev->dev);
}

void mtk_pm_runtime_put_sync(struct mtk_pci_dev *mtk_dev)
{
	if (unlikely(!mtk_dev->pm_enabled))
		return;

	pm_runtime_put_sync(&mtk_dev->pdev->dev);
}

static int mtk_pcie_bar_init(struct mtk_pci_dev *mtk_dev)
{
	unsigned long res_0_start = pci_resource_start(mtk_dev->pdev, 0);
	unsigned long res_0_len = pci_resource_len(mtk_dev->pdev, 0);
	unsigned long res_2_start = pci_resource_start(mtk_dev->pdev, 2);
	unsigned long res_2_len = pci_resource_len(mtk_dev->pdev, 2);
	struct device *dev = &mtk_dev->pdev->dev;

	/* Allocate BAR0 memory */
	if (!devm_request_mem_region(dev, res_0_start, res_0_len,
				     dev->driver->name)) {
		dev_err(dev, "BAR0 already in use\n");
		return -1;
	}

	IREG_BASE(mtk_dev) = devm_ioremap(dev, res_0_start, res_0_len);
	if (!IREG_BASE(mtk_dev)) {
		dev_err(dev, "error mapping memory for BAR0\n");
		goto err_map_bar0;
	}

	/* Allocate BAR2 memory */
	if (!devm_request_mem_region(dev, res_2_start, res_2_len,
				     dev->driver->name)) {
		dev_err(dev, "BAR2 already in use\n");
		goto err_req_bar2;
	}

	mtk_dev->base_addr.pcie_ext_reg_base = devm_ioremap(dev,
							    res_2_start, res_2_len);
	if (!mtk_dev->base_addr.pcie_ext_reg_base) {
		dev_err(dev, "error mapping memory for BAR2\n");
		goto err_map_bar2;
	}

	return 0;

err_map_bar2:
	devm_release_mem_region(dev, res_2_start, res_2_len);
err_req_bar2:
	devm_iounmap(dev, IREG_BASE(mtk_dev));
err_map_bar0:
	devm_release_mem_region(dev, res_0_start, res_0_len);

	return -1;
}

static void mtk_pcie_bar_deinit(struct mtk_pci_dev *mtk_dev)
{
	struct device *dev = &mtk_dev->pdev->dev;

	/* Release BAR0 memory */
	devm_iounmap(dev, IREG_BASE(mtk_dev));
	devm_release_mem_region(dev, pci_resource_start(mtk_dev->pdev, 0),
				pci_resource_len(mtk_dev->pdev, 0));
	/* Release BAR2 memory */
	devm_iounmap(dev, mtk_dev->base_addr.pcie_ext_reg_base);
	devm_release_mem_region(dev, pci_resource_start(mtk_dev->pdev, 2),
				pci_resource_len(mtk_dev->pdev, 2));
}

#ifdef CONFIG_PM_SLEEP
static int mtk_pci_pm_suspend(struct device *dev)
{
	struct mtk_pci_dev *mtk_dev;
	struct pci_dev *pdev = to_pci_dev(dev);

	mtk_dev = (struct mtk_pci_dev *)pci_get_drvdata(pdev);

	return __mtk_pci_pm_suspend(mtk_dev, false);
}

static int mtk_pci_pm_freeze(struct device *dev)
{
	struct mtk_pci_dev *mtk_dev;
	struct pci_dev *pdev = to_pci_dev(dev);

	mtk_dev = (struct mtk_pci_dev *)pci_get_drvdata(pdev);

	return __mtk_pci_pm_suspend(mtk_dev, false);
}

static int mtk_pci_pm_poweroff(struct device *dev)
{
	struct mtk_pci_dev *mtk_dev;
	struct pci_dev *pdev = to_pci_dev(dev);

	mtk_dev = (struct mtk_pci_dev *)pci_get_drvdata(pdev);

	return __mtk_pci_pm_suspend(mtk_dev, false);
}

static int mtk_pci_pm_resume(struct device *dev)
{
	struct mtk_pci_dev *mtk_dev;
	struct pci_dev *pdev = to_pci_dev(dev);

	mtk_dev = (struct mtk_pci_dev *)pci_get_drvdata(pdev);

	return __mtk_pci_pm_resume(mtk_dev, true, false, false);
}

static int mtk_pci_pm_restore(struct device *dev)
{
	struct mtk_pci_dev *mtk_dev;
	struct pci_dev *pdev = to_pci_dev(dev);

	mtk_dev = (struct mtk_pci_dev *)pci_get_drvdata(pdev);

	return __mtk_pci_pm_resume(mtk_dev, true, false, true);
}

static int mtk_pci_pm_thaw(struct device *dev)
{
	struct mtk_pci_dev *mtk_dev;
	struct pci_dev *pdev = to_pci_dev(dev);

	mtk_dev = (struct mtk_pci_dev *)pci_get_drvdata(pdev);

	return __mtk_pci_pm_resume(mtk_dev, false, false, false);
}

static int mtk_pci_pm_runtime_suspend(struct device *dev)
{
	struct mtk_pci_dev *mtk_dev;
	struct pci_dev *pdev = to_pci_dev(dev);

	mtk_dev = (struct mtk_pci_dev *)pci_get_drvdata(pdev);

	return __mtk_pci_pm_suspend(mtk_dev, true);
}

static int mtk_pci_pm_runtime_resume(struct device *dev)
{
	struct mtk_pci_dev *mtk_dev;
	struct pci_dev *pdev = to_pci_dev(dev);

	mtk_dev = (struct mtk_pci_dev *)pci_get_drvdata(pdev);

	if (rpm_resume_set_powerstate) {
		pdev->current_state = PCI_D3cold;
		pci_set_power_state(pdev, 0);
	}

	return __mtk_pci_pm_resume(mtk_dev, true, true, false);
}

static int mtk_pci_pm_runtime_idle(struct device *dev)
{
	pm_schedule_suspend(dev, runtime_idle_delay * MSEC_PER_SEC);

	return -EBUSY;
}

static const struct dev_pm_ops mtk_pci_pm_ops = {
	.suspend = mtk_pci_pm_suspend,
	.resume = mtk_pci_pm_resume,
	.freeze = mtk_pci_pm_freeze,
	.thaw = mtk_pci_pm_thaw,
	.poweroff = mtk_pci_pm_poweroff,
	.restore = mtk_pci_pm_restore,
	SET_RUNTIME_PM_OPS(mtk_pci_pm_runtime_suspend, mtk_pci_pm_runtime_resume,
			   mtk_pci_pm_runtime_idle)
};
#endif

static pci_ers_result_t mtk_pci_error_detected(struct pci_dev *pdev,
					       pci_channel_state_t state)
{
	switch (state) {
	case pci_channel_io_normal:
		return PCI_ERS_RESULT_CAN_RECOVER;
	/* Frozen channel requesting a controller reset*/
	case pci_channel_io_frozen:
		dev_warn(&pdev->dev,
			 "frozen state error detected, request to reset controller\n");
		return PCI_ERS_RESULT_NEED_RESET;
	/* Permanent failure will request disconnect */
	case pci_channel_io_perm_failure:
		dev_err(&pdev->dev,
			"failure state error detected, request disconnect\n");
		return PCI_ERS_RESULT_DISCONNECT;
	}
	return PCI_ERS_RESULT_NEED_RESET;
}

static pci_ers_result_t mtk_pci_slot_reset(struct pci_dev *pdev)
{
	pci_restore_state(pdev);
	pci_save_state(pdev);
	return PCI_ERS_RESULT_RECOVERED;
}

static pci_ers_result_t mtk_pcie_mmio_enabled(struct pci_dev *pdev)
{
	return PCI_ERS_RESULT_RECOVERED;
}

static const struct pci_error_handlers mtk_pci_err_handler = {
	.error_detected =	mtk_pci_error_detected,
	.slot_reset =		mtk_pci_slot_reset,
	.mmio_enabled =		mtk_pcie_mmio_enabled,
};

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
	u32 slot_cap;
	u16 ctl, cap;

	/* check hotplug capability */
	bridge = pci_upstream_bridge(pdev);
	if (!bridge) {
		dev_err(&mtk_dev->pdev->dev, "Bridge is not found\n");
		return;
	}

	pcie_capability_read_dword(bridge, PCI_EXP_SLTCAP, &slot_cap);
	if (slot_cap & PCI_EXP_SLTCAP_HPC) {
		mtk_dev->hp_enable = true;
		dev_dbg(&pdev->dev, "Slot has hotplug capability\n");
	}

	/* disable dpc capability */
	dpc_cap = pci_find_ext_capability(bridge, PCI_EXT_CAP_ID_DPC);
	if (dpc_cap) {
		pci_read_config_word(bridge, dpc_cap + PCI_EXP_DPC_CAP, &cap);
		pci_read_config_word(bridge, dpc_cap + PCI_EXP_DPC_CTL, &ctl);
		ctl &= ~(PCI_EXP_DPC_CTL_INT_EN | 0x3);
		pci_write_config_word(bridge, dpc_cap + PCI_EXP_DPC_CTL, ctl);
	} else {
		ctl = ~0;
		cap = ~0;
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

static int mtk_request_irq(struct pci_dev *pdev, int irq_count)
{
	struct mtk_pci_dev *mtk_dev;
	char strirqbdf[64];
	int ret;
	int i;

	mtk_dev = pci_get_drvdata(pdev);

	if (irq_count == 1) {
		sprintf(strirqbdf, "%s(bdf:%d-%x-%x)",
			pdev->driver->name,
			mtk_dev->pdev->bus->number,
			(mtk_dev->pdev->devfn) >> 12,
			(mtk_dev->pdev->devfn) & 0xfff);
		/* Initialize ISR */
		ret = devm_request_irq(&pdev->dev, pdev->irq,
				       mtk_pcie_irq, IRQF_SHARED,
				       strirqbdf, mtk_dev);
		if (ret) {
			dev_err(&pdev->dev, "failed to request_irq %d: %d\n", pdev->irq, ret);
			return ret;
		}
	} else {
		mtk_dev->msix_res = pci_isr_alloc_table(irq_count);
		if (!mtk_dev->msix_res)
			return -ENOMEM;

		for (i = 0; i < irq_count; i++) {
			mtk_dev->msix_res[i].mtk_dev = mtk_dev;

			mtk_dev->msix_res[i].irq = pci_irq_vector(pdev, i);
			sprintf(mtk_dev->msix_res[i].irq_descr,
				"%s(intr_num:%d,bdf:%d-%x-%x)",
				MTK_PCI_MSIX_IRQ_DESCR,
				i, mtk_dev->pdev->bus->number,
				(mtk_dev->pdev->devfn) >> 12,
				(mtk_dev->pdev->devfn) & 0xfff);
			ret = devm_request_irq(&pdev->dev, pci_irq_vector(pdev, i),
					       mtk_dev->msix_res[i].isr,
					       IRQF_SHARED,
					       mtk_dev->msix_res[i].irq_descr,
					       &mtk_dev->msix_res[i]);

			if (ret) {
				dev_err(&pdev->dev, "failed to request_irq %d: %d\n",
					pci_irq_vector(pdev, i), ret);
				for (i--; i >= 0; i--) {
					if (mtk_dev->msix_res[i].isr)
						devm_free_irq(&pdev->dev,
							      pci_irq_vector(pdev, i),
							      &mtk_dev->msix_res[i]);
				}
				kfree(mtk_dev->msix_res);

				return ret;
			}
		}
	}

	mtk_dev->irq_count = irq_count;

	return 0;
}

static void mtk_free_irq(struct pci_dev *pdev)
{
	struct mtk_pci_dev *mtk_dev;
	int i;

	mtk_dev = pci_get_drvdata(pdev);

	if (mtk_dev->irq_count == 1) {
		devm_free_irq(&pdev->dev, pdev->irq, mtk_dev);
	} else {
		for (i = 0; i < mtk_dev->irq_count; i++) {
			if (mtk_dev->msix_res[i].isr) {
				mtk_dev->msix_res[i].irq = 0;
				devm_free_irq(&pdev->dev,
					      pci_irq_vector(pdev, i),
					      &mtk_dev->msix_res[i]);
			}
		}
		kfree(mtk_dev->msix_res);
		pci_free_irq_vectors(mtk_dev->pdev);
	}

	mtk_dev->irq_count = 0;
}

static int mtk_setup_msix(struct mtk_pci_dev *mtk_dev)
{
	int ret;
	int msix_count = MTK_IRQ_COUNT;

	do {
		ret = pci_alloc_irq_vectors(mtk_dev->pdev,
					    MTK_IRQ_MSIX_MIN_COUNT, msix_count, PCI_IRQ_MSIX);
		if (ret <= 0) {
			dev_err(&mtk_dev->pdev->dev,
				"failed to allocate MSI-X entry, errno %d\n", ret);
			return -ENOMEM;
		}
		if (ret == msix_count)
			break;

		/* Got less irq vectors than requested */
		pci_free_irq_vectors(mtk_dev->pdev);
		if (msix_count == 2) {
			dev_err(&mtk_dev->pdev->dev,
				"Could not allocate enough MSI-X entries\n");
			return -ENOMEM;
		}
		msix_count = 1 << (fls(ret) - 1);
	} while (1);

	ret = mtk_request_irq(mtk_dev->pdev, msix_count);
	if (ret) {
		pci_free_irq_vectors(mtk_dev->pdev);
		return ret;
	}

	if (msix_count != MTK_IRQ_COUNT) {
		/* Set MSIX merge config */
		mtk_msix_ctrl_cfg(IREG_BASE(mtk_dev), msix_count);
		mtk_dev->msix_merged = 1;
	}

	return 0;
}

static int mtk_interrupt_init(struct mtk_pci_dev *mtk_dev)
{
	int i;

	if (mtk_dev->pdev->msix_cap) {
		if (mtk_setup_msix(mtk_dev))
			/* use INTX if msi-x request fails */
			if (mtk_request_irq(mtk_dev->pdev, 1))
				return -1;

		/* let the IPs enable interrupts when they are ready */
		for (i = EXT_INT_INI; i < EXT_INT_INI + END_EXT_INT; i++)
			PCIE_MSIX_MSK_SET(IREG_BASE(mtk_dev), i);
	} else { /* INTX */
		if (mtk_request_irq(mtk_dev->pdev, 1))
			return -1;
	}

	return 0;
}

static int mtk_pci_probe(struct pci_dev *pdev, const struct pci_device_id *id)
{
	struct mtk_pci_dev *mtk_dev;
	char strwqbdf[128];
	int ret;
	u16 old_cmd;

	mtk_dev = devm_kzalloc(&pdev->dev, sizeof(struct mtk_pci_dev), GFP_KERNEL);
	if (!mtk_dev)
		return -ENOMEM;

	dev_set_drvdata(&pdev->dev, mtk_dev);

	mtk_pci_bridge_configure(mtk_dev, pdev);

	if (pci_enable_device(pdev) < 0) {
		dev_err(&pdev->dev, "pci_enable_device error\n");
		devm_kfree(&pdev->dev, mtk_dev);
		return -1;
	}

	if (!pdev->irq) {
		dev_err(&pdev->dev, "No irq\n");
		goto err_dev;
	}

	ret = pci_set_dma_mask(pdev, DMA_BIT_MASK(64));
	if (ret) {
		dev_err(&pdev->dev, "Set DMA mask error %d\n", ret);
		goto err_dev;
	}

	ret = pci_set_consistent_dma_mask(pdev, DMA_BIT_MASK(64));
	if (ret) {
		dev_err(&pdev->dev, "Set Coherent DMA mask error %d\n", ret);
		goto err_dev;
	}

	dev_dbg(&pdev->dev, "Probe, Device id: %x, msix_cap: %x, irq : %d\n",
		id->device, pdev->msix_cap, pdev->irq);

	pdev->dma_mask = DMA_BIT_MASK(64);
	pdev->current_state = PCI_D0;
	mtk_dev->pdev = pdev;

	if (mtk_pcie_bar_init(mtk_dev))
		goto err_dev;

#ifdef CONFIG_PM
	if (id->device == DEV_CLASS_CELLULAR_MODEM && pm_suspend_enable)
		mtk_dev->pm_enabled = 1;
	mtk_pci_pm_init(mtk_dev);
#endif

	/* Create irq service work queue */
	sprintf(strwqbdf, MTK_PCI_WQ_DESCR "(bdf:%d-%x-%x)", mtk_dev->pdev->bus->number,
		(mtk_dev->pdev->devfn) >> 12, (mtk_dev->pdev->devfn) & 0xfff);

	mtk_dev->pcie_isr_wq = create_singlethread_workqueue(strwqbdf);
	if (!mtk_dev->pcie_isr_wq) {
		dev_err(&pdev->dev, "Failed to create workqueue: %s\n", strwqbdf);
		goto err_dev;
	}

	/* Disable the interrupt to avoid unexpected interrupts */
	mtk_enable_disable_int(IREG_BASE(mtk_dev), false);

	if (mtk_interrupt_init(mtk_dev))
		goto fail_wq_create;

	/* Address translation table configuration */
	mtk_atr_init(mtk_dev);
	/* Initial infra ao base addr */
	mtk_pci_infracfg_ao_calc(mtk_dev);
	/* Initialize mhccif */
	mhccif_init((void *)mtk_dev);
	/* Initialize work queue */
	INIT_WORK(&mtk_dev->service_task, pcie_isr_service_task);

	ret = common_sysfs_init(&pdev->dev);
	if (ret) {
		dev_err(&pdev->dev, "sysfs_init fail\n");
		goto err_irq;
	}

	ret = ccci_modem_init(mtk_dev);
	if (ret) {
		dev_err(&pdev->dev, "register ccci device fail\n");
		goto err_irq;
	}

	if (mtk_dev->irq_count > 1)
		/* MSIX should enable mhccif */
		pcie_clear_set_ext_int(mtk_dev, MHCCIF_INT, false);
	else
		/* Unmask interrupt except ATR doorbell */
		mtk_set_host_int_en_mask(IREG_BASE(mtk_dev));

	/* Enable interrupt */
	mtk_enable_disable_int(IREG_BASE(mtk_dev), true);

	pci_read_config_word(pdev, PCI_COMMAND, &old_cmd);
	/* Enable PCIE bus master */
	pci_set_master(pdev);
	if (!mtk_dev->hp_enable)
		pci_ignore_hotplug(pdev);

	mtk_pci_configure_ltr(pdev);
	return 0;
err_irq:
	mtk_free_irq(pdev);
fail_wq_create:
	destroy_workqueue(mtk_dev->pcie_isr_wq);
	mtk_pcie_bar_deinit(mtk_dev);
err_dev:
	pci_disable_device(pdev);
	devm_kfree(&pdev->dev, mtk_dev);
	return -1;
}

static void mtk_pci_remove(struct pci_dev *pdev)
{
	struct mtk_pci_dev *mtk_dev;

	mtk_dev = pci_get_drvdata(pdev);
	if (!mtk_dev)
		return;
	ccci_modem_exit(mtk_dev);
#ifdef CONFIG_PM
	mtk_pci_pm_deinit(mtk_dev);
#endif
	mhccif_deinit(mtk_dev);
	mtk_free_irq(pdev);
	mtk_pcie_bar_deinit(mtk_dev);
	cancel_work_sync(&mtk_dev->service_task);
	destroy_workqueue(mtk_dev->pcie_isr_wq);
	mtk_dev->pcie_isr_wq = NULL;
	devm_kfree(&pdev->dev, mtk_dev);
	pci_disable_device(pdev);
}

static struct pci_driver mtk_pci_driver = {
	.name =		"ccci",
	.id_table =	mtk_dev_ids,
	.probe =	mtk_pci_probe,
#ifdef CONFIG_PM_SLEEP
	.driver.pm =	&mtk_pci_pm_ops,
	.shutdown =	mtk_pci_shutdown,
#endif
	.err_handler =	&mtk_pci_err_handler,
	.remove =	mtk_pci_remove,
};

static int __init mtk_drv_init(void)
{
	int retval;

	retval = ccci_init();
	if (retval) {
		pr_err("Failed to ccci init\n");
		return retval;
	}

	retval = pci_register_driver(&mtk_pci_driver);
	if (retval) {
		pr_err("Failed to register pci driver\n");
		ccci_uninit();
		return retval;
	}

	return retval;
}

static void __exit mtk_drv_cleanup(void)
{
	pci_unregister_driver(&mtk_pci_driver);
	ccci_uninit();
}

module_init(mtk_drv_init);
module_exit(mtk_drv_cleanup);

module_param(runtime_detect_enable, bool, 0644);
MODULE_PARM_DESC(runtime_detect_enable,
		 "Whether to enable Runtime PM for this device");

module_param(runtime_idle_delay, ushort, 0644);
MODULE_PARM_DESC(runtime_idle_delay,
		 "The waiting time for Runtime Suspend to be executed after Idle detection, the unit is second");

module_param(suspend_wait_timeout, uint, 0644);
MODULE_PARM_DESC(suspend_wait_timeout,
		 "The timeout in microsecond to wait for Device execute Suspend flow");

module_param(resume_wait_timeout, uint, 0644);
MODULE_PARM_DESC(resume_wait_timeout,
		 "The timeout in microsecond to wait for Device execute Resume flow");

module_param(suspend_wait_timeout_sap, uint, 0644);
MODULE_PARM_DESC(suspend_wait_timeout_sap,
		 "The timeout in microsecond to wait for Device sAP execute Suspend flow");

module_param(resume_wait_timeout_sap, uint, 0644);
MODULE_PARM_DESC(resume_wait_timeout_sap,
		 "The timeout in millisecond to wait for Device sAP execute Resume flow");

module_param(l_res_lock_enable, bool, 0644);
MODULE_PARM_DESC(l_res_lock_enable,
		 "Whether to enable Runtime PM for this device");

module_param(l_res_delayed_unlock, bool, 0644);
MODULE_PARM_DESC(l_res_delayed_unlock,
		 "Whether to enable delayed unlock");

module_param(l_res_delayed_unlock_timeout, uint, 0644);
MODULE_PARM_DESC(l_res_delayed_unlock_timeout,
		 "The timeout in millisecond to wait for Device execute Suspend flow");

module_param(pm_suspend_enable, bool, 0644);
MODULE_PARM_DESC(pm_suspend_enable,
		 "Whether to enable PM Suspend, debug purpose only(sometimes we want to disable it)");

module_param(l1ss_state_logging, bool, 0644);
MODULE_PARM_DESC(l1ss_state_logging,
		 "Debug purpose only, when we want to check L1.2 sub state change log from MD, we should enable it, then after suspend the L1SS is only disabled for D0");

module_param(suspend_direct_complete, bool, 0644);
MODULE_PARM_DESC(suspend_direct_complete,
		 "When the value is true, when Runtime PM is enabled, the S1/S2/S3 suspend will skip and reuse the result of Runtime suspend");

module_param(rpm_resume_set_powerstate, bool, 0644);
MODULE_PARM_DESC(rpm_resume_set_powerstate,
		 "Fix the power resource reference count in rpm resume flow, which may not be correct in some BIOSs");

MODULE_AUTHOR("mediatek corporation");
MODULE_DESCRIPTION("Cross Core Communincation Interface driver");
MODULE_LICENSE("GPL v2");
