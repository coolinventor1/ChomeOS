// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#define pr_fmt(fmt) KBUILD_MODNAME ":ccci_sys1:%s: " fmt, __func__
#define dev_fmt(fmt) "ccci_sys1: " fmt

#include <linux/acpi.h>
#include <linux/list.h>
#include <linux/syscore_ops.h>

#include "ccci_common.h"
#include "ccci_core.h"
#include "modem_sys.h"
#include "modem_sys_1.h"
#include "ccci_modem.h"
#include "../hif/cldma.h"
#include "../hif/ccci_hif_cldma.h"
#include "../hif/mhccif.h"
#include "../hif/mhccif_reg.h"
#include "../fsm/ccci_fsm_internal.h"
#include "../port/ccci_port.h"
#include "../port/port_proxy.h"
#include "../ccmni/ccmni.h"
#include "../m8x75/mtk_pcie_mac.h"

#define MHCCIF_INT_MASK (EXP_ID_EXCEPTION_INIT | \
			 EXP_ID_EXCEPTION_INIT_DONE | \
			 EXP_ID_EXCEPTION_CLEARQ_DONE | \
			 EXP_ID_EXCEPTION_ALLQ_RESET | \
			 PORT_ENUM_SIGNAL | \
			 ASYNC_SAP_HK_SIGNAL | \
			 ASYNC_MD_HK_SIGNAL)

static unsigned int get_interrupt_status(struct mtk_pci_dev *mtk_dev)
{
	unsigned int ch_id;

	if (mhccif_read_sw_int_sts(mtk_dev, &ch_id))
		return 0;

	return ch_id & MHCCIF_INT_MASK;
}

static int pcie_mhccif_isr(void *data)
{
	struct ccci_modem *md = (struct ccci_modem *)data;
	struct md_sys1_info *md_info = md->md_info;
	struct ccci_fsm_ctl *ctl = fsm_get_entry();
	struct mtk_pci_dev *mtk_dev = (struct mtk_pci_dev *)md->mtk_dev;
	unsigned long flags;
	unsigned int int_sta;
	u32 mask;

	if (unlikely(!ctl)) {
		dev_err(&mtk_dev->pdev->dev, "Invalid Arguments. ccci_fsm_ctl is null");
		return -EINVAL;
	}

	spin_lock_irqsave(&md_info->exp_spinlock, flags);
	int_sta = get_interrupt_status(mtk_dev);
	md_info->exp_id |= int_sta;

	if (md_info->exp_id & PORT_ENUM_SIGNAL) {
		md_info->exp_id &= ~PORT_ENUM_SIGNAL;
		if (ctl->curr_state == CCCI_FSM_INIT ||
		    ctl->curr_state == CCCI_FSM_PRE_STARTING ||
		    ctl->curr_state == CCCI_FSM_STOPPED)
			ccci_fsm_recv_md_interrupt(MD_IRQ_PORT_ENUM);
	}

	if (md_info->exp_id & EXP_ID_EXCEPTION_INIT) {
		if (ctl->md_state == INVALID /*Added for MD early EE */ ||
		    ctl->md_state == BOOT_WAITING_FOR_HS1 ||
		    ctl->md_state == BOOT_WAITING_FOR_HS2 ||
		    ctl->md_state == READY) {
			md_info->exp_id &= ~EXP_ID_EXCEPTION_INIT;
			ccci_fsm_recv_md_interrupt(MD_IRQ_CCIF_EX);
		}
	} else {
		/* start handshake if MD not assert */
		if (ctl->md_state == BOOT_WAITING_FOR_HS1) {
			mask = mhccif_mask_get(md->mtk_dev);
			if ((md_info->exp_id & ASYNC_SAP_HK_SIGNAL) &&
			    !(mask & ASYNC_SAP_HK_SIGNAL)) {
				md_info->exp_id &= ~ASYNC_SAP_HK_SIGNAL;
				queue_work(md->core_sap.worker, &md->core_sap.core_work);
			}
			if ((md_info->exp_id & ASYNC_MD_HK_SIGNAL) &&
			    !(mask & ASYNC_MD_HK_SIGNAL)) {
				md_info->exp_id &= ~ASYNC_MD_HK_SIGNAL;
				queue_work(md->core_md.worker, &md->core_md.core_work);
			}
		}
	}

	spin_unlock_irqrestore(&md_info->exp_spinlock, flags);

	return 0;
}

static void clr_device_irq_via_pcie(struct mtk_pci_dev *mtk_dev)
{
	struct mtk_addr_base *pbase_addr = &mtk_dev->base_addr;
	void __iomem *rgu_pciesta_reg;

	rgu_pciesta_reg = pbase_addr->pcie_ext_reg_base + TOPRGU_CH_PCIE_IRQ_STA -
			  pbase_addr->pcie_dev_reg_trsl_addr;

	/* clear RGU PCIe IRQ state */
	iowrite32(ioread32(rgu_pciesta_reg), rgu_pciesta_reg);
}

void mtk_clear_rgu_irq(struct mtk_pci_dev *mtk_dev)
{
	/* clear L2 */
	clr_device_irq_via_pcie(mtk_dev);
	/* clear L1 */
	mtk_pcie_clr_ext_int_sts(mtk_dev, SAP_RGU_INT);
}

int mtk_acpi_fldr_func(struct mtk_pci_dev *mtk_dev)
{
	int ret = 0;
#ifdef CONFIG_ACPI
	struct device *dev = &mtk_dev->pdev->dev;
	struct acpi_buffer buffer = { ACPI_ALLOCATE_BUFFER, NULL };
	acpi_handle handle;
	acpi_status acpi_ret;

	if (acpi_disabled) {
		dev_err(&mtk_dev->pdev->dev, "acpi function isn't enable\n");
		ret = -1;
	} else {
		handle = ACPI_HANDLE(dev);
		if (!handle) {
			dev_err(&mtk_dev->pdev->dev, "acpi handle isn't found\n");
			ret = -1;
		} else {
			/* check if _RST method exists */
			if (acpi_has_method(handle, "_RST")) {
				/* execute method */
				acpi_ret = acpi_evaluate_object(handle, "_RST", NULL, &buffer);
				if (ACPI_FAILURE(acpi_ret)) {
					dev_err(&mtk_dev->pdev->dev, "FLDR _RST method fail: %s\n",
						acpi_format_exception(acpi_ret));
					ret = -1;
				}
			} else {
				dev_err(&mtk_dev->pdev->dev, "_RST method isn't found\n");
				ret = -1;
			}
		}
	}
#else
	dev_dbg(&mtk_dev->pdev->dev, "CONFIG ACPI isn't set to 'y'\n");
#endif
	return ret;
}

int mtk_acpi_pldr_func(struct mtk_pci_dev *mtk_dev)
{
	int ret = 0;
#ifdef CONFIG_ACPI
	struct device *dev = &mtk_dev->pdev->dev;
	struct acpi_buffer buffer = { ACPI_ALLOCATE_BUFFER, NULL };
	acpi_handle handle;
	acpi_status acpi_ret;

	if (acpi_disabled) {
		dev_err(&mtk_dev->pdev->dev, "acpi function isn't enable\n");
		ret = -1;
	} else {
		handle = ACPI_HANDLE(dev);
		if (!handle) {
			dev_err(&mtk_dev->pdev->dev, "acpi handle isn't found\n");
			ret = -1;
		} else {
			/* check if _OFF method exists */
			if (acpi_has_method(handle, "MRST._RST")) {
				acpi_ret = acpi_evaluate_object(handle, "MRST._RST", NULL, &buffer);
				if (ACPI_FAILURE(acpi_ret)) {
					dev_err(&mtk_dev->pdev->dev, "PLDR MRST._RST method fail: %s\n",
						acpi_format_exception(acpi_ret));
					return -1;
				}
			} else {
				dev_err(&mtk_dev->pdev->dev, "pldr method isn't supported\n");
				ret = -1;
			}
		}
	}
#else
	dev_dbg(&mtk_dev->pdev->dev, "CONFIG ACPI isn't set to 'y'\n");
#endif
	return ret;
}

static void reset_device_via_pmic(struct mtk_pci_dev *mtk_dev)
{
	unsigned int val;

	/*[27:26] 1:cold reset, 2: warm reset, others: cold reset */
	val = mtk_dummy_reg_get(mtk_dev);
	val >>= 26;
	val &= 0x03;

	switch (val) {
	case 1:
		mtk_acpi_pldr_func(mtk_dev);
		break;
	case 2:
		mtk_acpi_fldr_func(mtk_dev);
		break;
	default:
		/* fix me, cold reset */
		break;
	}
}

static void rgu_irq_work_fn(struct work_struct *work)
{
	struct mtk_pci_dev *mtk_dev;
	struct ccci_modem *modem;
	struct delayed_work *irq_work;

	irq_work = to_delayed_work(work);
	modem = container_of(irq_work, struct ccci_modem, rgu_irq_work);
	mtk_dev = (struct mtk_pci_dev *)modem->mtk_dev;

	msleep(20);
	reset_device_via_pmic(mtk_dev);
	if (!mtk_dev->hp_enable) {
		dev_dbg(&mtk_dev->pdev->dev, "Re-Scan after RGU IRQ arrived\n");
	} else {
		dev_dbg(&mtk_dev->pdev->dev,
			"HotPlug Enabled,Not Re-Scan after RGU IRQ arrived\n");
	}
}

static int rgu_handler_func(void *data)
{
	struct mtk_pci_dev *mtk_dev;
	struct ccci_modem *modem;

	mtk_dev = (struct mtk_pci_dev *)data;
	if (unlikely(!mtk_dev)) {
		pr_err("Invalid arguments!\n");
		return -EINVAL;
	}

	modem = mtk_dev->md;

	dev_notice(&mtk_dev->pdev->dev, "device RGU IRQ arrived\n");
	mtk_clear_rgu_irq(mtk_dev);

	if (atomic_read(&mtk_dev->rgu_pci_irq_en) == 0) {
		atomic_set(&modem->rgu_irq_asserted_in_suspend, 1);
		goto exit;
	}

	atomic_set(&modem->rgu_irq_asserted, 1);
	pcie_clear_set_ext_int(mtk_dev, SAP_RGU_INT, true);
	queue_delayed_work(modem->rgu_workqueue, &modem->rgu_irq_work,
			   msecs_to_jiffies(0));

exit:
	return IRQ_HANDLED;
}

static void mtk_pcie_register_rgu_isr(void *param)
{
	struct mtk_pci_dev *mtk_dev;
	struct ccci_modem *modem;

	mtk_dev = (struct mtk_pci_dev *)param;
	modem = mtk_dev->md;

	modem->rgu_workqueue = create_singlethread_workqueue("rgu_workqueue");
	INIT_DELAYED_WORK(&modem->rgu_irq_work, rgu_irq_work_fn);

	/* registers RGU callback isr with PCIE driver */
	pcie_clear_set_ext_int(mtk_dev, SAP_RGU_INT, true);
	mtk_pcie_clr_ext_int_sts(mtk_dev, SAP_RGU_INT);
	mtk_pcie_register_ext_int_callback(mtk_dev, SAP_RGU_INT,
					   rgu_handler_func, (void *)mtk_dev);
	pcie_clear_set_ext_int(mtk_dev, SAP_RGU_INT, false);
}

static int mhccif_ex_handshake(struct mtk_pci_dev *mtk_dev, enum hif_ex_stage stage)
{
	switch (stage) {
	case HIF_EX_INIT:
		mhccif_rc2ep_swint_trigger(mtk_dev, MHCCIF_H2D_INT_EXCEPT_ACK);
		break;
	case HIF_EX_ACK:
		break;
	case HIF_EX_INIT_DONE:
		break;
	case HIF_EX_CLEARQ_DONE:
		mhccif_rc2ep_swint_trigger(mtk_dev, MHCCIF_H2D_INT_EXCEPT_CLEARQ_ACK);
		break;
	case HIF_EX_CLEARQ_ACK:
		break;
	case HIF_EX_ALLQ_RESET:
		break;
	}

	return 0;
}

static void md_exception(struct ccci_modem *md, enum hif_ex_stage stage)
{
	dev_dbg(&md->mtk_dev->pdev->dev, "EX CCIF HS state:%d\n", stage);

	switch (stage) {
	case HIF_EX_INIT:
	case HIF_EX_INIT_DONE:
		break;
	case HIF_EX_CLEARQ_DONE:
		/* give DHL some time to flush data */
		msleep(2000);
		port_reset();
		break;
	case HIF_EX_ALLQ_RESET:
		break;
	default:
		return;
	}

	ccci_cldma_exception(ID_CLDMA1, stage);
	ccci_cldma_exception(ID_CLDMA0, stage);
	mhccif_ex_handshake(md->mtk_dev, stage);
}

static int wait_hif_ex_hk_event(struct ccci_modem *md, int event_id)
{
	int cnt = 500; /* MD timeout is 10s */
	int time_once = 10;
	struct md_sys1_info *md_info = md->md_info;

	while (cnt > 0) {
		if (md_info->exp_id & event_id)
			return 0;
		msleep(time_once);
		cnt--;
	}
	return -1;
}

static int md_ee_handshake(struct ccci_modem *md, int timeout)
{
	struct mtk_pci_dev *mtk_dev = (struct mtk_pci_dev *)md->mtk_dev;
	int ret;

	dev_notice(&mtk_dev->pdev->dev, "EX CCIF HS start\n");
	md_exception(md, HIF_EX_INIT);
	ret = wait_hif_ex_hk_event(md, EXP_ID_EXCEPTION_INIT_DONE);
	if (ret)
		dev_err(&mtk_dev->pdev->dev, "EX CCIF HS timeout, RCH 0x%lx\n",
			EXP_ID_EXCEPTION_INIT_DONE);

	md_exception(md, HIF_EX_INIT_DONE);

	ret = wait_hif_ex_hk_event(md, EXP_ID_EXCEPTION_CLEARQ_DONE);
	if (ret)
		dev_err(&mtk_dev->pdev->dev, "EX CCIF HS timeout, RCH 0x%lx\n",
			EXP_ID_EXCEPTION_CLEARQ_DONE);

	md_exception(md, HIF_EX_CLEARQ_DONE);

	ret = wait_hif_ex_hk_event(md, EXP_ID_EXCEPTION_ALLQ_RESET);
	if (ret)
		dev_err(&mtk_dev->pdev->dev, "EX CCIF HS timeout, RCH 0x%lx\n",
			EXP_ID_EXCEPTION_ALLQ_RESET);

	md_exception(md, HIF_EX_ALLQ_RESET);

	dev_notice(&mtk_dev->pdev->dev, "EX CCIF HS DONE\n");
	return 0;
}

static inline int md_sys1_sw_init(struct ccci_modem *md)
{
	int ret;
	struct mtk_pci_dev *mtk_dev;

	mtk_dev = md->mtk_dev;

	/* register the mhccif isr for md exception, port enum and
	 * async handshake notifications
	 */
	mhccif_mask_set(md->mtk_dev, MHCCIF_INT_MASK);
	ret = mtk_pcie_register_mhccif_ext_int_callback(mtk_dev, CLDMA1_INT,
							0x1803E, pcie_mhccif_isr, md);
	if (ret)
		dev_err(&mtk_dev->pdev->dev, "failed to register the mhccif isr!\n");
	else
		mhccif_mask_clr(md->mtk_dev, PORT_ENUM_SIGNAL);

	/* register rgu irq handler for sAP exception notification */
	atomic_set(&mtk_dev->rgu_pci_irq_en, 1);
	mtk_pcie_register_rgu_isr((void *)mtk_dev);
	return ret;
}

struct feature_query {
	u32 head_pattern;
	struct ccci_feature_support feature_set[FEATURE_COUNT];
	u32 tail_pattern;
};

static void prepare_host_rt_data_requry(struct core_sys_info *core)
{
	struct ccci_header *ccci_h;
	struct sk_buff *skb;
	struct ctrl_msg_header *ctrl_msg_h;
	struct feature_query *ft_query;
	int packet_size;

	packet_size = sizeof(struct ccci_header) +
		      sizeof(struct ctrl_msg_header) +
		      sizeof(struct feature_query);
	skb = ccci_alloc_skb(packet_size, 0, 1);
	if (!skb)
		return;
	skb_put(skb, packet_size);
	/* fill ccci header */
	ccci_h = (struct ccci_header *)skb->data;
	ccci_h->data[0] = 0;
	ccci_h->data[1] = packet_size;
	ccci_h->channel = core->ctl_port->tx_ch;
	ccci_h->seq_num = 0;
	ccci_h->reserved = 0;
	/* fill control message */
	ctrl_msg_h = (struct ctrl_msg_header *)(skb->data +
						sizeof(struct ccci_header));
	ctrl_msg_h->ctrl_msg_id = CTL_ID_HS1_MSG;
	ctrl_msg_h->reserved = 0;
	ctrl_msg_h->data_length = sizeof(struct feature_query);
	/* fill feature query */
	ft_query = (struct feature_query *)(skb->data +
					    sizeof(struct ccci_header) +
					    sizeof(struct ctrl_msg_header));
	ft_query->head_pattern = MD_FEATURE_QUERY_PATTERN;
	memcpy(ft_query->feature_set, core->feature_set,
	       sizeof(struct ccci_feature_support) * FEATURE_COUNT);
	ft_query->tail_pattern = MD_FEATURE_QUERY_PATTERN;
	/* send HS1 msg to device */
	ccci_port_send_hif(core->ctl_port, skb, 0, 1);
}

static int prepare_device_rt_data(struct core_sys_info *core, void *data,
				  int data_length)
{
	struct feature_query *md_feature;
	struct sk_buff *skb;
	struct ccci_runtime_feature rt_feature;
	struct ccci_header *ccci_h;
	struct ctrl_msg_header *ctrl_msg_h;
	int packet_size = 0;
	int i;
	char *rt_data;

	skb = ccci_alloc_skb(SKB_4K, 0, 1);
	if (!skb)
		return -1;

	/* fill ccci header */
	ccci_h = (struct ccci_header *)skb->data;
	ccci_h->data[0] = 0;
	ccci_h->channel = core->ctl_port->tx_ch;
	ccci_h->seq_num = 0;
	ccci_h->reserved = 0;
	/* fill control message header */
	ctrl_msg_h = (struct ctrl_msg_header *)
				 (skb->data + sizeof(struct ccci_header));
	ctrl_msg_h->ctrl_msg_id = CTL_ID_HS3_MSG;
	ctrl_msg_h->reserved = 0;
	rt_data = (skb->data + sizeof(struct ccci_header) +
		   sizeof(struct ctrl_msg_header));

	/* parse md runtime data requry */
	md_feature = (struct feature_query *)data;
	if (md_feature->head_pattern != MD_FEATURE_QUERY_PATTERN ||
	    md_feature->tail_pattern != MD_FEATURE_QUERY_PATTERN) {
		pr_err("md_feature pattern is wrong: head 0x%x, tail 0x%x\n",
		       md_feature->head_pattern, md_feature->tail_pattern);
		return -1;
	}
	/* fill runtime feature */
	for (i = 0; i < FEATURE_COUNT; i++) {
		memset(&rt_feature, 0, sizeof(struct ccci_runtime_feature));
		rt_feature.feature_id = i;
		if (md_feature->feature_set[i].support_mask ==
			CCCI_FEATURE_NOT_EXIST) {
			rt_feature.support_info = md_feature->feature_set[i];
		} else if (md_feature->feature_set[i].support_mask ==
			CCCI_FEATURE_MUST_SUPPORT) {
			rt_feature.support_info = md_feature->feature_set[i];
		} else if (md_feature->feature_set[i].support_mask ==
			CCCI_FEATURE_OPTIONAL_SUPPORT) {
			if (md_feature->feature_set[i].version ==
				core->support_feature_set[i].version &&
				core->support_feature_set[i].support_mask >=
				CCCI_FEATURE_MUST_SUPPORT) {
				rt_feature.support_info.support_mask =
					CCCI_FEATURE_MUST_SUPPORT;
				rt_feature.support_info.version =
					core->support_feature_set[i].version;
			} else {
				rt_feature.support_info.support_mask =
					CCCI_FEATURE_NOT_SUPPORT;
				rt_feature.support_info.version =
					core->support_feature_set[i].version;
			}
		} else if (md_feature->feature_set[i].support_mask ==
			CCCI_FEATURE_SUPPORT_BACKWARD_COMPAT) {
			if (md_feature->feature_set[i].version >=
				core->support_feature_set[i].version) {
				rt_feature.support_info.support_mask =
					CCCI_FEATURE_MUST_SUPPORT;
				rt_feature.support_info.version =
					core->support_feature_set[i].version;
			} else {
				rt_feature.support_info.support_mask =
					CCCI_FEATURE_NOT_SUPPORT;
				rt_feature.support_info.version =
					core->support_feature_set[i].version;
			}
		}
		if (rt_feature.support_info.support_mask !=
			CCCI_FEATURE_MUST_SUPPORT) {
			rt_feature.data_len = 0;
			memcpy(rt_data, &rt_feature, sizeof(struct ccci_runtime_feature));
			rt_data += sizeof(struct ccci_runtime_feature);
		}
		packet_size += (sizeof(struct ccci_runtime_feature) + rt_feature.data_len);
	}
	ctrl_msg_h->data_length = packet_size;
	ccci_h->data[1] = packet_size + sizeof(struct ctrl_msg_header) +
			  sizeof(struct ccci_header);
	skb_put(skb, ccci_h->data[1]);
	/* send HS3 msg to device */
	ccci_port_send_hif(core->ctl_port, skb, 0, 1);
	return 0;
}

static int parse_host_rt_data(struct core_sys_info *core,
			      void *data, int data_length)
{
	struct ccci_runtime_feature *rt_feature;
	unsigned char *rt_ft_data, *ft_data;
	int ft_id_index, offset;
	unsigned char ft_spt_st, ft_spt_cfg, cur_ft_spt = 0;
	int ret = 0;

	offset = sizeof(struct feature_query);
	for (ft_id_index = 0;
		 ft_id_index < FEATURE_COUNT && offset < data_length;
		 ft_id_index++) {
		rt_ft_data = data + offset;
		rt_feature = (struct ccci_runtime_feature *)rt_ft_data;
		ft_spt_st = rt_feature->support_info.support_mask;
		ft_spt_cfg = core->feature_set[ft_id_index].support_mask;
		ft_data = rt_feature->data;
		pr_debug("runtime feature%d (%d,%d)\n", ft_id_index, ft_spt_cfg, ft_spt_st);
		if (ft_spt_cfg == CCCI_FEATURE_NOT_EXIST ||
		    ft_spt_cfg == CCCI_FEATURE_NOT_SUPPORT) {
			offset += sizeof(struct ccci_runtime_feature)
				+ rt_feature->data_len;
			continue;
		}
		if (ft_spt_cfg == CCCI_FEATURE_MUST_SUPPORT) {
			if (ft_spt_st != CCCI_FEATURE_MUST_SUPPORT) {
				pr_err("mismatch: runtime feature%d (%d,%d)\n",
				       ft_id_index, ft_spt_cfg, ft_spt_st);
				ret = -1;
				break;
			}
			cur_ft_spt = CCCI_FEATURE_MUST_SUPPORT;
		} else if (ft_spt_cfg == CCCI_FEATURE_OPTIONAL_SUPPORT) {
			cur_ft_spt = ft_spt_cfg;
		} else if (ft_spt_cfg == CCCI_FEATURE_SUPPORT_BACKWARD_COMPAT) {
			if (ft_spt_st == CCCI_FEATURE_MUST_SUPPORT) {
				cur_ft_spt = CCCI_FEATURE_MUST_SUPPORT;
			} else {
				pr_err("mismatch: runtime feature%d (%d,%d)\n",
				       ft_id_index, ft_spt_cfg, ft_spt_st);
				ret = -1;
				break;
			}
		}

		if (cur_ft_spt == CCCI_FEATURE_MUST_SUPPORT) {
			switch (ft_id_index) {
			case RT_ID_MD_PORT_ENUM:
			case RT_ID_SAP_PORT_ENUM:
				ccci_port_node_control(ft_data);
				break;
			default:
				break;
			}
		}
		offset += sizeof(struct ccci_runtime_feature) + rt_feature->data_len;
	}
	return ret;
}

static struct core_ops ops_dec[CORE_ID_MAX] = {
	[CORE_ID_MD] = {
		.prepare_requry = &prepare_host_rt_data_requry,
		.parse_host_rtdata = &parse_host_rt_data,
		.prepare_rt_data = &prepare_device_rt_data,
	},
	[CORE_ID_SAP] = {
		.prepare_requry = &prepare_host_rt_data_requry,
		.parse_host_rtdata = &parse_host_rt_data,
		.prepare_rt_data = &prepare_device_rt_data,
	},
};

static void core_reset(struct core_sys_info *core_info)
{
	struct ccci_fsm_ctl *fsm_ctl;

	atomic_set(&core_info->ready, 0);
	fsm_ctl = fsm_get_entry();

	if (!fsm_ctl) {
		pr_err("fsm ctrl isn't initialized\n");
		return;
	}
	/* Append HS2 EXIT event to exit the work "core_hk_handler" if the last
	 * handshake wasn't done yet.
	 * Remember to clear this event before entering the work "core_hk_handler".
	 */
	if (atomic_read(&core_info->handshake_ongoing) == 1) {
		switch (core_info->index) {
		case CORE_ID_MD:
			fsm_append_event(fsm_ctl, CCCI_EVENT_MD_HS2_EXIT, NULL, 0);
			break;
		case CORE_ID_SAP:
			fsm_append_event(fsm_ctl, CCCI_EVENT_AP_HS2_EXIT, NULL, 0);
			break;
		default:
			break;
		}
	}
	atomic_set(&core_info->handshake_ongoing, 0);
}

static void core_init(struct core_sys_info *core_info,
		      const char *name, void (*func)(struct work_struct *work))
{
	atomic_set(&core_info->ready, 0);
	atomic_set(&core_info->handshake_ongoing, 0);
	core_info->worker =
		alloc_workqueue("%s", WQ_UNBOUND | WQ_MEM_RECLAIM | WQ_HIGHPRI, 0, name);
	INIT_WORK(&core_info->core_work, func);
	switch (core_info->index) {
	case CORE_ID_MD:
		core_info->feature_set[RT_ID_MD_PORT_ENUM].support_mask =
			CCCI_FEATURE_MUST_SUPPORT;
		core_info->ops = &ops_dec[CORE_ID_MD];
		break;
	case CORE_ID_SAP:
		core_info->feature_set[RT_ID_SAP_PORT_ENUM].support_mask =
			CCCI_FEATURE_MUST_SUPPORT;
		core_info->ops = &ops_dec[CORE_ID_SAP];
		break;
	default:
		break;
	}
}

static void core_hk_handler(struct core_sys_info *core_info,
			    struct ccci_fsm_ctl *ctl, enum ccci_fsm_event_state event_id,
			    enum ccci_fsm_event_state err_detect)
{
	struct ccci_fsm_event *event;
	unsigned long flags;
	int ret;

	core_info->ops->prepare_requry(core_info);
	pr_notice("core%d handshake 1 done", core_info->index);
	while (1) {
		spin_lock_irqsave(&ctl->event_lock, flags);
		if (!list_empty(&ctl->event_queue)) {
			event = list_first_entry(&ctl->event_queue,
						 struct ccci_fsm_event, entry);
			if (event->event_id == err_detect) {
				list_del(&event->entry);
				pr_err("core:%d handshake 2 exit\n", core_info->index);
				spin_unlock_irqrestore(&ctl->event_lock, flags);
				kfree(event);
				return;
			}
			if (event->event_id == event_id) {
				list_del(&event->entry);
				spin_unlock_irqrestore(&ctl->event_lock, flags);
				if (atomic_read(&ctl->exp_flg))
					return;
				ret = core_info->ops->parse_host_rtdata(core_info,
									event->data,
									event->length);
				if (ret == 0) {
					pr_notice("core:%d handshake 2 done:%d\n",
						  core_info->index, ret);
					if (atomic_read(&ctl->exp_flg))
						return;
					ret = core_info->ops->prepare_rt_data(core_info,
									      event->data,
									      event->length);
				} else {
					pr_err("core:%d handshake 2 fail:%d\n",
					       core_info->index, ret);
				}
				if (ret == 0) {
					pr_notice("core:%d handshake 3 done",
						  core_info->index);
					atomic_set(&core_info->ready, 1);
					atomic_set(&core_info->handshake_ongoing, 0);
					wake_up(&ctl->async_hk_wq);
				} else {
					pr_err("core:%d handshake 3 fail:%d",
					       core_info->index, ret);
				}
				kfree(event);
				break;
			}
			spin_unlock_irqrestore(&ctl->event_lock, flags);
		} else {
			spin_unlock_irqrestore(&ctl->event_lock, flags);
			wait_event_interruptible(ctl->event_wq,
						 !list_empty(&ctl->event_queue));
		}
	}
}

static void md_hk_wq(struct work_struct *work)
{
	struct core_sys_info *core_info = container_of(work,
			struct core_sys_info, core_work);
	struct ccci_fsm_ctl *ctl = fsm_get_entry();

	if (unlikely(!ctl)) {
		pr_err("Invalid Arguments. ccci_fsm_ctl is null");
		return;
	}

	/* Clear the HS2 EXIT event appended in core_reset(). */
	fsm_clear_event(ctl, CCCI_EVENT_MD_HS2_EXIT);
	ccci_cldma_switch_cfg(ID_CLDMA1, HIF_CFG1);
	ccci_cldma_start(ID_CLDMA1);
	fsm_broadcast_state(ctl, BOOT_WAITING_FOR_HS2);
	atomic_set(&core_info->handshake_ongoing, 1);
	core_hk_handler(core_info, ctl, CCCI_EVENT_MD_HS2, CCCI_EVENT_MD_HS2_EXIT);
}

static void sap_hk_wq(struct work_struct *work)
{
	struct core_sys_info *core_info = container_of(work,
			struct core_sys_info, core_work);
	struct ccci_fsm_ctl *ctl = fsm_get_entry();

	if (unlikely(!ctl)) {
		pr_err("Invalid Arguments. ccci_fsm_ctl is null");
		return;
	}
	/* Clear the HS2 EXIT event appended in core_reset(). */
	fsm_clear_event(ctl, CCCI_EVENT_AP_HS2_EXIT);
	ccci_cldma_stop(ID_CLDMA0);
	ccci_cldma_switch_cfg(ID_CLDMA0, HIF_CFG_DEF);
	ccci_cldma_start(ID_CLDMA0);
	atomic_set(&core_info->handshake_ongoing, 1);
	core_hk_handler(core_info, ctl, CCCI_EVENT_SAP_HS2, CCCI_EVENT_AP_HS2_EXIT);
}

static int md_init(struct ccci_modem *md)
{
	md->core_md.index = CORE_ID_MD;
	md->core_sap.index = CORE_ID_SAP;
	core_init(&md->core_md, "md_hk_wq", md_hk_wq);
	core_init(&md->core_sap, "sap_hk_wq", sap_hk_wq);
	return 0;
}

static int md_uninit(struct ccci_modem *md)
{
	destroy_workqueue(md->core_sap.worker);
	destroy_workqueue(md->core_md.worker);
	destroy_workqueue(md->rgu_workqueue);
	return 0;
}

static int md_start(struct ccci_modem *md)
{
	atomic_set(&md->reset_on_going, 0);

	return 0;
}

static int md_evt_notify_hd(struct ccci_modem *md, enum md_event_id evt_id)
{
	struct ccci_fsm_ctl *ctl = fsm_get_entry();
	struct md_sys1_info *md_info = md->md_info;
	unsigned long flags;
	unsigned int int_sta;
	void __iomem *mhccif_base;

	switch (evt_id) {
	case FSM_PRE_START:
		mhccif_mask_clr(md->mtk_dev, PORT_ENUM_SIGNAL);
		break;
	case FSM_START:
		mhccif_mask_set(md->mtk_dev, PORT_ENUM_SIGNAL);
		spin_lock_irqsave(&md_info->exp_spinlock, flags);
		int_sta = get_interrupt_status(md->mtk_dev);
		md_info->exp_id |= int_sta;
		if (md_info->exp_id & EXP_ID_EXCEPTION_INIT) {
			atomic_set(&ctl->exp_flg, 1);
			md_info->exp_id &= ~EXP_ID_EXCEPTION_INIT;
			md_info->exp_id &= ~ASYNC_MD_HK_SIGNAL;
			md_info->exp_id &= ~ASYNC_SAP_HK_SIGNAL;

		} else if (atomic_read(&ctl->exp_flg)) {
			md_info->exp_id &= ~ASYNC_MD_HK_SIGNAL;
			md_info->exp_id &= ~ASYNC_SAP_HK_SIGNAL;

		} else {
			/* start handshake if MD not assert */
			if (md_info->exp_id & ASYNC_SAP_HK_SIGNAL) {
				queue_work(md->core_sap.worker, &md->core_sap.core_work);
				md_info->exp_id &= ~ASYNC_SAP_HK_SIGNAL;
				mhccif_base = md->mtk_dev->base_addr.mhccif_rc_base;
				iowrite32(ASYNC_SAP_HK_SIGNAL,
					  mhccif_base + REG_EP2RC_SW_INT_ACK);
				mhccif_mask_set(md->mtk_dev, ASYNC_SAP_HK_SIGNAL);
			} else {
				/* unmask async handshake interrupt */
				mhccif_mask_clr(md->mtk_dev, ASYNC_SAP_HK_SIGNAL);
			}

			if (md_info->exp_id & ASYNC_MD_HK_SIGNAL) {
				queue_work(md->core_md.worker, &md->core_md.core_work);
				md_info->exp_id &= ~ASYNC_MD_HK_SIGNAL;
				mhccif_base = md->mtk_dev->base_addr.mhccif_rc_base;
				iowrite32(ASYNC_MD_HK_SIGNAL,
					  mhccif_base + REG_EP2RC_SW_INT_ACK);
				mhccif_mask_set(md->mtk_dev, ASYNC_MD_HK_SIGNAL);
			} else {
				/* unmask async handshake interrupt */
				mhccif_mask_clr(md->mtk_dev, ASYNC_MD_HK_SIGNAL);
			}
		}

		spin_unlock_irqrestore(&md_info->exp_spinlock, flags);
		/* unmask exception interrupt */
		mhccif_mask_clr(md->mtk_dev,
				EXP_ID_EXCEPTION_INIT |
				EXP_ID_EXCEPTION_INIT_DONE |
				EXP_ID_EXCEPTION_CLEARQ_DONE |
				EXP_ID_EXCEPTION_ALLQ_RESET);
		break;
	case FSM_READY:
		/* mask async handshake interrupt */
		mhccif_mask_set(md->mtk_dev,
				ASYNC_SAP_HK_SIGNAL | ASYNC_MD_HK_SIGNAL);
		break;
	}
	return 0;
}

static struct ccci_modem_ops md_ops = {
	.init = &md_init,
	.uninit = &md_uninit,
	.start = &md_start,
	.ee_handshake = &md_ee_handshake,
	.md_event_notify = &md_evt_notify_hd,
};

static inline void start_device(struct ccci_modem *md)
{
	struct ccci_fsm_ctl *fsm_ctl = fsm_get_entry();
	u32 dummy_register;

	if (!fsm_ctl) {
		pr_err("fsm ctrl isn't initialized\n");
		return;
	}

	/* read PCIe Dummy Register */
	dummy_register = mtk_dummy_reg_get(md->mtk_dev);

	if (dummy_register == 0xffffffff) {
		pr_err("failed to read PCIe register\n");
		return;
	}

	ccci_port_init(md, PORT_CFG1);
	fsm_append_command(fsm_ctl, CCCI_COMMAND_PRE_START, 0);
}

static void md_structure_reset(struct ccci_modem *md)
{
	struct md_sys1_info *md_info;

	md->ops = &md_ops;
	/* initial modem private data */
	md_info = md->md_info;
	md_info->exp_id = 0;
	spin_lock_init(&md_info->exp_spinlock);
	atomic_set(&md->reset_on_going, 1);
	/* IRQ is default enabled after request_irq */
	atomic_set(&md->wdt_enabled, 1);
}

static void md_structure_init(struct ccci_modem *md)
{
	md->capability = 0x6;
	md_structure_reset(md);
}

static int pci_event_callback(u32 event, void *data)
{
	int ret = 0;
	struct mtk_pci_dev *mtk_dev = data;
	struct ccci_fsm_ctl *fsm_ctl;

	if (unlikely(!mtk_dev)) {
		pr_err("Invalid Arguments\n");
		return -EINVAL;
	}

	fsm_ctl = fsm_get_entry();

	switch (event) {
	case PCIE_EVENT_L3ENTER:
		ret = fsm_append_command(fsm_ctl, CCCI_COMMAND_STOP, 1);
		break;
	case PCIE_EVENT_L3EXIT:
		pcie_clear_set_ext_int(mtk_dev, SAP_RGU_INT, true);
		mtk_pcie_clr_ext_int_sts(mtk_dev, SAP_RGU_INT);
		atomic_set(&mtk_dev->rgu_pci_irq_en, 1);
		pcie_clear_set_ext_int(mtk_dev, SAP_RGU_INT, false);
		ret = fsm_append_command(fsm_ctl, CCCI_COMMAND_PRE_START, 0);
		break;
	default:
		break;
	}
	return ret;
}

int ccci_modem_reset(struct mtk_pci_dev *mtk_dev)
{
	struct ccci_modem *md;

	if (unlikely(!mtk_dev)) {
		pr_err("Invalid arguments");
		return -EINVAL;
	}
	md = mtk_dev->md;
	md->mtk_dev = mtk_dev;
	mtk_dev->md = md;

	ccci_md_reset(md);
	md_structure_reset(md);
	ccci_fsm_reset();
	ccci_cldma_reset();
	port_reset();
	md->md_init_finish = 1;
	core_reset(&md->core_md);
	core_reset(&md->core_sap);

	return 0;
}

int ccci_modem_init(struct mtk_pci_dev *mtk_dev)
{
	struct ccci_modem *md;
	int err;

	/* allocate and initialize md ctrl memory */
	md = ccci_md_alloc(mtk_dev);
	if (!md)
		return -ENOMEM;

	err = ccci_cldma_alloc(mtk_dev);
	if (err) {
		kfree(md->md_info);
		kfree(md);
		return err;
	}

	/* initialize md ctrl block */
	md_structure_init(md);
	err = ccci_md_register(&mtk_dev->pdev->dev, md);
	if (err) {
		ccci_cldma_exit();
		kfree(md->md_info);
		kfree(md);
		return err;
	}

	/* init the data path */
	ccmni_init(mtk_dev);
	ccci_cldma_init();
	start_device(md);
	md_sys1_sw_init(md);
	/* register event callback to PCIE */
	mtk_pcie_register_event_callback(mtk_dev,
					 pci_event_callback, (void *)mtk_dev);

	md->md_init_finish = 1;
	return 0;
}

int ccci_modem_exit(struct mtk_pci_dev *mtk_dev)
{
	struct ccci_fsm_ctl *fsm_ctl;
	struct ccci_modem *md = mtk_dev->md;

	if (!md)
		return 0;

	pcie_clear_set_ext_int(mtk_dev, SAP_RGU_INT, true);

	if (md->md_init_finish) {
		fsm_ctl = fsm_get_entry();
		/* change fsm state, stopping will auto jump to stopped */
		fsm_append_command(fsm_ctl, CCCI_COMMAND_PRE_STOP, 1);

		/* remove the data path */
		ccmni_exit(mtk_dev);

		ccci_md_unregister(md);

		ccci_cldma_exit();
	}

	md->mtk_dev->md = NULL;
	kfree_sensitive(md->md_info);
	kfree_sensitive(md);

	return 0;
}
