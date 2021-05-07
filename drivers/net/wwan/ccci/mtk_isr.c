// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#define dev_fmt(fmt) "pcie: " fmt

#include <linux/interrupt.h>
#include <linux/irq.h>
#include "mtk_pci.h"
#include "mtk_isr.h"
#include "m8x75/chip_def.h"
#include "m8x75/mtk_pcie_mac.h"
#include "m8x75/mtk_ireg.h"
#include "hif/mhccif.h"

#define ISR_VECTOR_NUM		(MTK_IRQ_COUNT / 2)
#define BITMASK_SETS		5

/* The following table is used only when less than 32 ISR vectors were allocated,
 *  it maps isr vectors to the interrupts that they should handle
 */
static u32 pci_msix_map[ISR_VECTOR_NUM][BITMASK_SETS] = {
	{0xFFFFFFFF, 0x55555555, 0x11111111, 0x01010101, 0x00010001},
	{0x00000000, 0xAAAAAAAA, 0x22222222, 0x02020202, 0x00020002},
	{0x00000000, 0x00000000, 0x44444444, 0x04040404, 0x00040004},
	{0x00000000, 0x00000000, 0x88888888, 0x08080808, 0x00080008},
	{0x00000000, 0x00000000, 0x00000000, 0x10101010, 0x00100010},
	{0x00000000, 0x00000000, 0x00000000, 0x20202020, 0x00200020},
	{0x00000000, 0x00000000, 0x00000000, 0x40404040, 0x00400040},
	{0x00000000, 0x00000000, 0x00000000, 0x80808080, 0x00800080},
	{0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x01000100},
	{0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x02000200},
	{0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x04000400},
	{0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x08000800},
	{0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x10001000},
	{0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x20002000},
	{0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x40004000},
	{0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x80008000},
};

static inline void ext_int_callback(struct mtk_pci_dev *mtk_dev, int ext_int)
{
	if (likely(mtk_dev->intr_callback[ext_int]))
		mtk_dev->intr_callback[ext_int](mtk_dev->callback_param[ext_int]);
}

static irqreturn_t pcie_msix_irq(int irq, void *res)
{
	int i, mod_irq;
	struct mtk_pci_isr_res *mtk_isr_res = (struct mtk_pci_isr_res *)res;
	struct mtk_pci_dev *mtk_dev = mtk_isr_res->mtk_dev;
	unsigned int msix_status = mtk_msix_status_get(IREG_BASE(mtk_dev));
	int isr_vector = mtk_isr_res->isr_vector;
	int irq_count = mtk_dev->irq_count;
	bool swq_en = false;

	/* Check if PCIE interrupt */
	if (!mtk_dev->msix_merged) {
		if (!(msix_status & BIT(isr_vector)))
			return IRQ_NONE;
	} else {
		if (!(msix_status & pci_msix_map[isr_vector][ffs(irq_count) - 1]))
			/* Share interrupt with other device */
			return IRQ_NONE;
	}

	if (!mtk_dev->irq_count) {
		dev_err(&mtk_dev->pdev->dev, "MSIX Ext interrupt irq count is 0\n");
		return IRQ_NONE;
	}
	/* Disable interrupt with bit mask */
	mtk_enable_disable_msix_mask(mtk_dev->pdev, isr_vector, false);

	mod_irq = isr_vector % irq_count;
	dev_dbg(&mtk_dev->pdev->dev,
		"msix_status %d, mtk_isr_res->isr_vector %d, mtk_dev->irq_count %d\n",
		msix_status, isr_vector, irq_count);

	for (i = mod_irq; i < MTK_IRQ_COUNT; i += irq_count) {
		if (msix_status & BIT(i)) {
			if (i >= EXT_INT_INI) {
				PCIE_MSIX_MSK_SET(IREG_BASE(mtk_dev), i);
				ext_int_callback(mtk_dev, i - EXT_INT_INI);
			} else if (i >= P_ATR_INT_INI) {
				PCIE_MSIX_MSK_SET(IREG_BASE(mtk_dev), i);
				set_bit(PCIE_P_ATR_INT, mtk_dev->state);
				swq_en = true;
			} else if (i >= A_ATR_INT_INI)  {
				PCIE_MSIX_MSK_SET(IREG_BASE(mtk_dev), i);
				set_bit(PCIE_A_ATR_INT, mtk_dev->state);
				swq_en = true;
			} else {
				dev_dbg(&mtk_dev->pdev->dev,
					"MSIX not matched interrupt %d, mod_irq %d\n",
					isr_vector, mod_irq);
			}
		}
	}

	/* Disable int and trigger work queue */
	if (unlikely(swq_en))
		pcie_schedule_isr_service_task(mtk_dev);

	/* Enable interrupt with bit mask */
	mtk_enable_disable_msix_mask(mtk_dev->pdev, isr_vector, true);

	return IRQ_HANDLED;
}

struct mtk_pci_isr_res *pci_isr_alloc_table(int msi_count)
{
	int i;
	struct mtk_pci_isr_res *res = kcalloc(msi_count,
					      sizeof(struct mtk_pci_isr_res),
					      GFP_KERNEL);

	if (!res)
		return NULL;

	for (i = 0; i < msi_count; i++) {
		res[i].isr_vector = i;
		res[i].isr = pcie_msix_irq;
	}
	return res;
}

irqreturn_t mtk_pcie_irq(int irq, void *res)
{
	u32 i, int_status;
	bool atr_int = false;
	irqreturn_t ret = IRQ_NONE;
	struct mtk_pci_dev *mtk_dev = (struct mtk_pci_dev *)res;

	mtk_enable_disable_int(IREG_BASE(mtk_dev), false);

	int_status = mtk_get_ints_status(IREG_BASE(mtk_dev));
	dev_dbg(&mtk_dev->pdev->dev, "interrupt status 0x%x\n", int_status);
	if (unlikely(!int_status))
		goto return_ops;

	/* Check pcie ext ints*/
	for (i = 0; i < END_EXT_INT; i++) {
		if (int_status & BIT(i)) {
			mtk_clear_set_int_type(mtk_dev, i, true);
			if (likely(mtk_dev->intr_callback[i])) {
				mtk_dev->intr_callback[i](mtk_dev->callback_param[i]);
			} else {
				dev_err(&mtk_dev->pdev->dev,
					"No intr callback for ext drv %d\n", i);
				mtk_clear_set_int_type(mtk_dev, i, false);
			}
		}
	}

	if (unlikely(int_status & BIT(A_ATR_INT))) {
		mtk_clear_set_int_type(mtk_dev, A_ATR_INT, true);
		set_bit(PCIE_A_ATR_INT, mtk_dev->state);
		atr_int = true;
	}

	if (unlikely(int_status & BIT(P_ATR_INT))) {
		mtk_clear_set_int_type(mtk_dev, P_ATR_INT, true);
		set_bit(PCIE_P_ATR_INT, mtk_dev->state);
		atr_int = true;
	}

	/* Disable int and trigger work queue */
	if (unlikely(atr_int))
		pcie_schedule_isr_service_task(mtk_dev);

	ret = IRQ_HANDLED;

return_ops:
	mtk_enable_disable_int(IREG_BASE(mtk_dev), true);

	return ret;
}

void pcie_schedule_isr_service_task(struct mtk_pci_dev *mtk_dev)
{
	if (!test_and_set_bit(PCIE_SERVICE_SCHED, mtk_dev->state))
		queue_work(mtk_dev->pcie_isr_wq, &mtk_dev->service_task);
}

static void pcie_handle_sw_int(struct mtk_pci_dev *mtk_dev)
{
	u32 int_sts, i;

#ifdef CONFIG_PM
	int ds_lock_ack;
	int pm_suspend_ack;
	int pm_resume_ack;
	int pm_suspend_ap_ack;
	int pm_resume_ap_ack;
#endif

	if (!test_bit(PCIE_EP2RC_SW_INT, mtk_dev->state))
		return;

	/* Use 1*4 bits to avoid low power bits*/
	iowrite32(L1_1_DISABLE_BIT(1) | L1_2_DISABLE_BIT(1),
		  IREG_BASE(mtk_dev) + DIS_ASPM_LOWPWR_SET_0);

	if (mhccif_read_sw_int_sts(mtk_dev, &int_sts)) {
		dev_err(&mtk_dev->pdev->dev, "SW int handle cannot read register\n");
		goto done_mhccif;
	}

#ifdef CONFIG_PM
	ds_lock_ack = !!(int_sts & MHCCIF_D2H_INT_PCIE_DS_LOCK_ACK);
	pm_suspend_ack = !!(int_sts & MHCCIF_D2H_INT_PCIE_PM_SUSPEND_ACK);
	pm_resume_ack = !!(int_sts & MHCCIF_D2H_INT_PCIE_PM_RESUME_ACK);
	pm_suspend_ap_ack = !!(int_sts & MHCCIF_D2H_INT_PCIE_PM_SUSPEND_ACK_AP);
	pm_resume_ap_ack = !!(int_sts & MHCCIF_D2H_INT_PCIE_PM_RESUME_ACK_AP);
#endif

	for (i = DPMAIF_INT; i <= END_EXT_INT; i++) {
		if (int_sts & mtk_dev->mhccif_bitmask[i]) {
			if (mtk_dev->mhccif_callback[i])
				mtk_dev->mhccif_callback[i](mtk_dev->mhccif_callback_param[i]);
			else
				dev_err(&mtk_dev->pdev->dev,
					"int id %d: invalid callback & valid bitmask\n", i);
		}
	}
	/* Clear 2 & 1 level interrupts */
	mtk_pcie_clear_mhccif_int(mtk_dev, int_sts);

#ifdef CONFIG_PM
	if (ds_lock_ack)
		complete_all(&mtk_dev->l_res_acquire);
	if (pm_suspend_ack)
		complete(&mtk_dev->pm_suspend_ack);
	if (pm_resume_ack)
		complete(&mtk_dev->pm_resume_ack);
	if (pm_suspend_ap_ack)
		complete(&mtk_dev->pm_suspend_ack_sap);
	if (pm_resume_ap_ack)
		complete(&mtk_dev->pm_resume_ack_sap);
#endif
	/* Use the 1 bits to avoid low power bits */
	iowrite32(L1_DISABLE_BIT(1), IREG_BASE(mtk_dev) + DIS_ASPM_LOWPWR_CLR_0);

	if (mhccif_read_sw_int_sts(mtk_dev, &int_sts))
		dev_err(&mtk_dev->pdev->dev, "mhccif cannot read register\n");
	else if (!int_sts)
		iowrite32(L1_1_DISABLE_BIT(1) | L1_2_DISABLE_BIT(1),
			  IREG_BASE(mtk_dev) + DIS_ASPM_LOWPWR_CLR_0);

done_mhccif:
	/* Re-enable related interrupt */
	clear_bit(PCIE_EP2RC_SW_INT, mtk_dev->state);

	/* Enable corresponding interrupt */
	pcie_clear_set_ext_int(mtk_dev, MHCCIF_INT, false);
}

static void pcie_handle_a_atr_int(struct mtk_pci_dev *mtk_dev)
{
	if (!test_bit(PCIE_A_ATR_INT, mtk_dev->state))
		return;

	dev_dbg(&mtk_dev->pdev->dev, "Handle A_ATR_EVT interrupt\n");

	/* Clear interrupt */
	mtk_clear_atr_event(mtk_dev, A_ATR_INT);

	/* Re-enable related interrupt */
	clear_bit(PCIE_A_ATR_INT, mtk_dev->state);

	/* Enable corresponding interrupt */
	mtk_clear_set_int_type(mtk_dev, A_ATR_INT, false);
}

static void pcie_handle_p_atr_int(struct mtk_pci_dev *mtk_dev)
{
	if (!test_bit(PCIE_P_ATR_INT, mtk_dev->state))
		return;

	dev_dbg(&mtk_dev->pdev->dev, "Handle P_ATR_EVT interrupt\n");

	/* Clear interrupt */
	mtk_clear_atr_event(mtk_dev, P_ATR_INT);

	/* Re-enable related interrupt */
	clear_bit(PCIE_P_ATR_INT, mtk_dev->state);

	/* Enable corresponding interrupt */
	mtk_clear_set_int_type(mtk_dev, P_ATR_INT, false);
}

void pcie_isr_service_task(struct work_struct *work)
{
	struct mtk_pci_dev *mtk_dev = container_of(work,
					  struct mtk_pci_dev,
					  service_task);

	pcie_handle_sw_int(mtk_dev);
	pcie_handle_a_atr_int(mtk_dev);
	pcie_handle_p_atr_int(mtk_dev);

	/* Flush memory to sync state */
	smp_mb();
	clear_bit(PCIE_SERVICE_SCHED, mtk_dev->state);

	/* Reschedule for additinonal tasks*/
	if (test_bit(PCIE_EP2RC_SW_INT, mtk_dev->state))
		pcie_schedule_isr_service_task(mtk_dev);
}
