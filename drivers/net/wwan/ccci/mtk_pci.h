/* SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __MTK_PCI_H__
#define __MTK_PCI_H__

#include <linux/pci.h>

struct mtk_pci_dev;
#include "m8x75/chip_def.h"
#include "m8x75/mtk_pcie_mac.h"

#define MTK_PCI_WQ_DESCR	"ccci_wq"
#define MTK_PCI_MSIX_IRQ_DESCR	"ccci_msix_irq"

enum mtk_pcie_state_t {
	PCIE_EP2RC_SW_INT,
	PCIE_A_ATR_INT,
	PCIE_P_ATR_INT,
	PCIE_SERVICE_SCHED,
};

enum mtk_pcie_event_t {
	PCIE_EVENT_L3ENTER,
	PCIE_EVENT_L3EXIT,
};

#define L_RES_USER_CTRL			0
#define L_RES_USER_RESERVE		1
#define L_RES_USER_DATA			2
#define L_RES_USER_MHCCIF		3
#define L_RES_USER_PM			4
#define L_RES_USER_MAX			255

#define PM_RESUME_REG_STATE_L3		0
#define PM_RESUME_REG_STATE_L1		1
#define PM_RESUME_REG_STATE_INIT	2
#define PM_RESUME_REG_STATE_EXP		3
#define PM_RESUME_REG_STATE_L2		4
#define PM_RESUME_REG_STATE_L2_EXP	5

#define PM_ENTITY_KEY_CTRL		1U	/* Control Path */
#define PM_ENTITY_KEY_CTRL2		2U	/* Control Path */
#define PM_ENTITY_KEY_DATA		3U	/* Data Path */
#define PM_ENTITY_KEY_RESERVE0		4U	/* Reserved */
#define PM_ENTITY_KEY_RESERVE1		5U	/* Reserved */

#define PM_RESUME_HEADER		0x52450000
#define PM_SUSPEND_HEADER		0x53550000

#define MSIX_MSK_SET_ALL		0xFF000000

typedef int (*mtk_pci_sw_intr_callback)(void *param);
typedef int (*mtk_pci_intr_callback)(void *param);
typedef int (*mtk_pci_event_callback)(u32 pci_event, void *param);

/* struct md_pm_entity - MTK PCIE device Power Management Entity
 *	Use self defined suspend callbacks
 *	instead of dev_pm_ops for each PM entity
 * @entity:	List of PM Entities.
 * @suspend: Called by MTK PCI Driver's PM FWK,
 *	before send PM_D3_Enter_REQ to device
 * @suspend_late: Called by MTK PCI Driver's PM FWK,
 *	after get PM_D3_Enter_ACK from device
 * @resume_early: Called by MTK PCI Driver's PM FWK,
 *	before send PM_D3_Exit_REQ to device
 * @resume: Called by MTK PCI Driver's PM FWK,
 *	after get PM_D3_Exit_ACK from device
 * @key: Unique number represents one PM Entity
 */
struct md_pm_entity {
	struct list_head entity;
	int (*suspend)(struct mtk_pci_dev *mtk_dev, void *entity_param);
	int (*suspend_late)(struct mtk_pci_dev *mtk_dev, void *entity_param);
	int (*resume_early)(struct mtk_pci_dev *mtk_dev, void *entity_param);
	int (*resume)(struct mtk_pci_dev *mtk_dev, void *entity_param);
	unsigned int		key;
	void			*entity_param;
};

struct mtk_pci_dev {
	unsigned long		state[1];
	int			irq_count;
	int			msix_merged;
	struct mtk_pci_isr_res	*msix_res;
	mtk_pci_intr_callback	intr_callback[TOTAL_EXT_INT];
	void			*callback_param[TOTAL_EXT_INT];
	mtk_pci_sw_intr_callback mhccif_callback[TOTAL_EXT_INT];
	u32			mhccif_bitmask[TOTAL_EXT_INT];
	void			*mhccif_callback_param[TOTAL_EXT_INT];
	mtk_pci_event_callback	event_callback;
	void			*event_callback_param;
	struct pci_dev		*pdev;
	struct work_struct	service_task;
	struct mtk_addr_base	base_addr;
	struct workqueue_struct	*pcie_isr_wq;
	struct ccci_modem	*md;

#ifdef CONFIG_PM
	/* Low Power Items */
	struct list_head	md_pm_entities;
	spinlock_t		md_pm_lock;		/* protects PCI resource lock */
	struct mutex		md_pm_entity_mtx;	/* protects md_pm_entities list */
	atomic_t		l_res_lock_count;	/* PCIE L1.2 lock counter */
	struct completion	l_res_acquire;
	struct completion	pm_suspend_ack;
	struct completion	pm_resume_ack;
	struct completion	pm_suspend_ack_sap;
	struct completion	pm_resume_ack_sap;
	atomic_t		md_pm_init_done;
	atomic_t		md_pm_resumed;
	struct delayed_work	l_res_unlock_work;
	atomic_t		pm_counter;
#endif

	struct ccmni_ctl_block	*ccmni_ctlb;
	bool			mhccif_init_done;
	bool			hp_enable;
	u32			pm_enabled:1;
	atomic_t		rgu_pci_irq_en;
};

void mtk_pci_l_resource_lock(struct mtk_pci_dev *mtk_dev, u32 lock_user);
void mtk_pci_l_resource_unlock(struct mtk_pci_dev *mtk_dev, u32 lock_user);
void mtk_pci_l_resource_wait_complete(struct mtk_pci_dev *mtk_dev, u32 lock_user);
/* Non-blocking function for interrupt context to check the wait status
 * return value:
 * @true, wait is completed
 * @false, wait is in progress
 */
bool mtk_pci_l_resource_try_wait_complete(struct mtk_pci_dev *mtk_dev, u32 lock_user);
#ifdef CONFIG_PM
int mtk_pci_pm_entity_register(struct mtk_pci_dev *mtk_dev, struct md_pm_entity *pm_entity);
int mtk_pci_pm_entity_unregister(struct mtk_pci_dev *mtk_dev, struct md_pm_entity *pm_entity);
void mtk_pci_pm_init_late(struct mtk_pci_dev *mtk_dev);
void mtk_pci_pm_exp_detected(struct mtk_pci_dev *mtk_dev);
#endif
void  mtk_pm_runtime_get(struct mtk_pci_dev *mtk_dev);
int mtk_pm_runtime_get_sync(struct mtk_pci_dev *mtk_dev);
void mtk_pm_runtime_put(struct mtk_pci_dev *mtk_dev);
void mtk_pm_runtime_put_sync(struct mtk_pci_dev *mtk_dev);

int mtk_pcie_register_mhccif_ext_int_callback(struct mtk_pci_dev *mtk_dev,
					      enum pcie_int ext_int, u32 bitmask,
					      mtk_pci_sw_intr_callback intr_callback,
					      void *param);
int mtk_pcie_register_ext_int_callback(struct mtk_pci_dev *mtk_dev,
				       enum pcie_int ext_int,
				       mtk_pci_intr_callback intr_callback,
				       void *param);
int mtk_pcie_register_event_callback(struct mtk_pci_dev *mtk_dev,
				     mtk_pci_event_callback event_callback,
				     void *param);
int pcie_clear_set_ext_int(struct mtk_pci_dev *mtk_dev, enum pcie_int ext_int, bool clear);
int mtk_pcie_clr_ext_int_sts(struct mtk_pci_dev *mtk_dev, enum pcie_int ext_int);

#endif /* __MTK_PCI_H__ */
