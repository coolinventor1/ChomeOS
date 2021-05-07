// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#define pr_fmt(fmt) KBUILD_MODNAME ":ccci_fsm:%s: " fmt, __func__
#define dev_fmt(fmt) "ccci_fsm: " fmt

#include <linux/kernel.h>

#include "ccci_fsm_internal.h"
#include "../port/port_t.h"
#include "../port/ccci_port.h"
#include "../hif/ccci_hif_cldma.h"
#include "../hif/mhccif.h"
#include "../fsm/ccci_fsm.h"
#include "../ccci_core/ccci_core.h"
#include "../ccci_core/modem_sys_1.h"
#include "../mtk_pci.h"
#include "../mtk_isr.h"
#include "../m8x75/mtk_pcie_mac.h"

#define HOST_EVENT_OFFSET 28
static bool da_down_stage_flag;

static struct ccci_fsm_ctl *ccci_fsm_entry;
static int count;

static void fsm_finish_command(struct ccci_fsm_ctl *ctl,
			       struct ccci_fsm_command *cmd, int result);
static void fsm_finish_event(struct ccci_fsm_ctl *ctl,
			     struct ccci_fsm_event *event);

bool get_da_down_stage_flag(void)
{
	return da_down_stage_flag;
}

static inline int send_brom_cmd(struct port_t *dl_port, u8 cmd_byte)
{
	int ret;
	struct sk_buff *skb;

	skb = ccci_alloc_skb(sizeof(u8), 1, 1);
	if (!skb)
		return -1;

	skb_put(skb, sizeof(u8));
	*skb->data = cmd_byte;
	ret = port_send_skb_to_md(dl_port, skb, 1);
	if (ret) {
		ccci_free_skb(skb);
		return -1;
	}
	return 0;
}

static inline void brom_jump_bl(struct port_t *dl_port)
{
	if (dl_port) {
		/* enter start cmd */
		send_brom_cmd(dl_port, 0xa0);
		send_brom_cmd(dl_port, 0x0a);
		send_brom_cmd(dl_port, 0x50);
		send_brom_cmd(dl_port, 0x05);
		/* jump bl cmd */
		send_brom_cmd(dl_port, 0xD6);
	}
}

int fsm_notifier_register(struct fsm_notifier_block *notifier)
{
	struct ccci_fsm_ctl *ctl;
	unsigned long flags;

	if (unlikely(!notifier)) {
		pr_err("Invalid Arguments");
		return -EINVAL;
	}

	ctl = ccci_fsm_entry;
	spin_lock_irqsave(&ctl->notifier_lock, flags);
	list_add_tail(&notifier->entry, &ctl->notifier_list);
	spin_unlock_irqrestore(&ctl->notifier_lock, flags);

	return 0;
}

int fsm_notifier_unregister(struct fsm_notifier_block *notifier)
{
	struct ccci_fsm_ctl *ctl;
	unsigned long flags;
	struct fsm_notifier_block *notifier_cur, *notifier_next;

	if (unlikely(!notifier)) {
		pr_err("Invalid Arguments");
		return -EINVAL;
	}

	ctl = ccci_fsm_entry;
	if (unlikely(!ctl)) {
		pr_err("Invalid Arguments. ctl is null");
		return -EINVAL;
	}
	spin_lock_irqsave(&ctl->notifier_lock, flags);
	list_for_each_entry_safe(notifier_cur, notifier_next, &ctl->notifier_list, entry) {
		if (notifier_cur == notifier)
			list_del(&notifier->entry);
	}
	spin_unlock_irqrestore(&ctl->notifier_lock, flags);

	return 0;
}

static int fsm_state_notify(enum MD_STATE state)
{
	struct ccci_fsm_ctl *ctl;
	unsigned long flags;
	struct fsm_notifier_block *notifier;

	if (unlikely(state >= MD_STATE_MAX)) {
		pr_err("Invalid Arguments");
		return -EINVAL;
	}

	ctl = ccci_fsm_entry;
	if (unlikely(!ctl)) {
		pr_err("Invalid Arguments");
		return -EINVAL;
	}
	spin_lock_irqsave(&ctl->notifier_lock, flags);
	list_for_each_entry(notifier, &ctl->notifier_list, entry) {
		spin_unlock_irqrestore(&ctl->notifier_lock, flags);
		if (notifier->notifier_fn)
			notifier->notifier_fn(state, notifier->data);
		spin_lock_irqsave(&ctl->notifier_lock, flags);
	}
	spin_unlock_irqrestore(&ctl->notifier_lock, flags);

	return 0;
}

void fsm_broadcast_state(struct ccci_fsm_ctl *ctl,
			 enum MD_STATE state)
{
	if (unlikely(ctl->md_state != BOOT_WAITING_FOR_HS2 && state == READY)) {
		pr_debug("ignore HS2 when md_state=%d\n", ctl->md_state);
		return;
	}
	pr_debug("md_state change from %d to %d\n", ctl->md_state, state);
	ctl->md_state = state;

	/* update to port first, otherwise sending message on HS2 may fail */
	ccci_port_md_status_notify(state);

	fsm_state_notify(state);
}

static void fsm_routine_zombie(struct ccci_fsm_ctl *ctl)
{
	struct ccci_fsm_event *event, *evt_next;
	struct ccci_fsm_command *cmd, *cmd_next;
	unsigned long flags;

	spin_lock_irqsave(&ctl->command_lock, flags);
	list_for_each_entry_safe(cmd, cmd_next, &ctl->command_queue, entry) {
		pr_err("unhandled command %d\n", cmd->cmd_id);
		list_del(&cmd->entry);
		fsm_finish_command(ctl, cmd, -1);
	}
	spin_unlock_irqrestore(&ctl->command_lock, flags);
	spin_lock_irqsave(&ctl->event_lock, flags);
	list_for_each_entry_safe(event, evt_next, &ctl->event_queue, entry) {
		pr_err("unhandled event %d\n", event->event_id);
		fsm_finish_event(ctl, event);
	}
	spin_unlock_irqrestore(&ctl->event_lock, flags);
}

/* cmd is not NULL only when reason is ordinary EE */
static void fsm_routine_exception(struct ccci_fsm_ctl *ctl,
				  struct ccci_fsm_command *cmd, enum ccci_ee_reason reason)
{
	int cnt, rec_ok_got = 0, pass_got = 0;
	struct ccci_fsm_event *event;
	unsigned long flags;
	int timeout = 0;
	struct port_t *log_port, *meta_port;

	pr_debug("exception %d, from %ps\n",
		 reason, __builtin_return_address(0));
	fsm_monitor_send_message(CCCI_MD_MSG_EXCEPTION, 0);
	/* state sanity check */
	if (ctl->curr_state != CCCI_FSM_READY && ctl->curr_state != CCCI_FSM_STARTING) {
		if (cmd)
			fsm_finish_command(ctl, cmd, -1);
		return;
	}
	ctl->last_state = ctl->curr_state;
	ctl->curr_state = CCCI_FSM_EXCEPTION;
	if (reason == EXCEPTION_WDT || reason == EXCEPTION_HS_TIMEOUT)
		mdee_set_ex_start_str(&ctl->ee_ctl, 0, NULL);

	/* check EE reason */
	switch (reason) {
	case EXCEPTION_HS_TIMEOUT:
		pr_err("BOOT_HS_FAIL!\n");
		break;
	case EXCEPTION_WDT:
		fsm_broadcast_state(ctl, EXCEPTION);
		pr_err("MD_WDT!\n");
		break;
	case EXCEPTION_EE:
		fsm_broadcast_state(ctl, EXCEPTION);
#ifdef CONFIG_PM
		mtk_pci_pm_exp_detected(ctl->md->mtk_dev);
#endif
		ccci_md_exception_handshake(ctl->md, MD_EX_CCIF_TIMEOUT);
		cnt = 0;
		pr_notice("CCCI exception handshake1... [timeout=%ds]\n",
			  MD_EX_REC_OK_TIMEOUT / 1000);
		while (cnt < MD_EX_REC_OK_TIMEOUT / EVENT_POLL_INTEVAL) {
			if (kthread_should_stop()) {
				pr_notice("Fsm thread was stopped\n");
				return;
			}
			spin_lock_irqsave(&ctl->event_lock, flags);
			if (!list_empty(&ctl->event_queue)) {
				event = list_first_entry(&ctl->event_queue,
							 struct ccci_fsm_event, entry);
				if (event->event_id == CCCI_EVENT_MD_EX) {
					pr_notice("sAP receive CCCI_EVENT_MD_EX\n");
					fsm_finish_event(ctl, event);
				} else if (event->event_id ==
					CCCI_EVENT_MD_EX_REC_OK) {
					pr_notice("sAP receive CCCI_EVENT_MD_EX_REC_OK\n");
					rec_ok_got = 1;
					fsm_finish_event(ctl, event);
				}
			}
			spin_unlock_irqrestore(&ctl->event_lock, flags);
			if (rec_ok_got) {
				pr_notice("CCCI exception handshake1 pass\n");
				timeout = 1;
				break;
			}
			cnt++;
			msleep(EVENT_POLL_INTEVAL);
		}
		if (timeout != 1)
			pr_notice("CCCI exception handshake1 timeout\n");

		fsm_md_exception_stage(&ctl->ee_ctl, 1);

		cnt = 0;
		pr_notice("CCCI exception handshake2... [timeout=%ds]\n",
			  MD_EX_PASS_TIMEOUT / 1000);
		while (cnt < MD_EX_PASS_TIMEOUT / EVENT_POLL_INTEVAL) {
			if (kthread_should_stop()) {
				pr_notice("Fsm thread was stopped\n");
				return;
			}
			spin_lock_irqsave(&ctl->event_lock, flags);
			if (!list_empty(&ctl->event_queue)) {
				event = list_first_entry(&ctl->event_queue,
							 struct ccci_fsm_event, entry);
				if (event->event_id == CCCI_EVENT_MD_EX_PASS) {
					pr_notice("sAP receive CCCI_EVENT_MD_EX_PASS\n");
					pass_got = 1;
					fsm_finish_event(ctl, event);
				}
			}
			spin_unlock_irqrestore(&ctl->event_lock, flags);
			if (pass_got) {
				pr_notice("CCCI exception handshake2 pass\n");
				timeout = 2;
				log_port = port_get_by_name("ttyCMdLog");
				if (log_port)
					log_port->ops->enable_chl(log_port);
				else
					pr_err("can't found logging port\n");
				meta_port = port_get_by_name("ttyCMdMeta");
				if (meta_port)
					meta_port->ops->enable_chl(meta_port);
				else
					pr_err("can't found meta port\n");
				break;
			}
			cnt++;
			msleep(EVENT_POLL_INTEVAL);

			if (cnt % 500 == 0)
				pr_notice("wait for the CCCI_EVENT_MD_EX_PASS\n");
		}
		if (timeout != 2)
			pr_notice("CCCI exception handshake2 timeout\n");

		fsm_md_exception_stage(&ctl->ee_ctl, 2);

		/* wait until modem memory dump is done */
		fsm_check_ee_done(&ctl->ee_ctl, ctl->md, EE_DONE_TIMEOUT);

		break;
	default:
		break;
	}

	/* always end in exception state */
	if (cmd)
		fsm_finish_command(ctl, cmd, 1);
}

static void brom_event_monitor(struct timer_list *timer)
{
	unsigned int dummy_reg;
	struct coprocessor_ctl *co_ctl;
	struct ccci_fsm_ctl *ctl;

	co_ctl = container_of(timer, struct coprocessor_ctl, event_check_timer);
	ctl = container_of(co_ctl, struct ccci_fsm_ctl, sap_state_ctl);

	/* store dummy register */
	dummy_reg = mtk_dummy_reg_get(ctl->md->mtk_dev) & ~HOST_EVENT_MASK;
	if (dummy_reg != co_ctl->last_dummy_reg)
		fsm_append_command(ctl, CCCI_COMMAND_PRE_START, 0);
	mod_timer(timer, jiffies + HZ / 20);
}

static inline void start_brom_event_start_timer(struct ccci_fsm_ctl *ctl)
{
	if (!ctl->sap_state_ctl.event_check_timer.function) {
		timer_setup(&ctl->sap_state_ctl.event_check_timer,
			    brom_event_monitor, 0);
		ctl->sap_state_ctl.event_check_timer.expires =
			jiffies + (HZ / 20); /* 50ms */
		add_timer(&ctl->sap_state_ctl.event_check_timer);
	} else {
		mod_timer(&ctl->sap_state_ctl.event_check_timer,
			  jiffies + HZ / 20);
	}
}

static inline void stop_brom_event_start_timer(struct ccci_fsm_ctl *ctl)
{
	if (ctl->sap_state_ctl.event_check_timer.function) {
		del_timer(&ctl->sap_state_ctl.event_check_timer);
		ctl->sap_state_ctl.event_check_timer.expires = 0;
		ctl->sap_state_ctl.event_check_timer.function = NULL;
	}
}

static inline void host_event_notify(struct ccci_modem *md,
				     enum host_event_e event_id) {
	u32 val;

	val = mtk_dummy_reg_get(md->mtk_dev) & ~HOST_EVENT_MASK;
	val |= event_id << HOST_EVENT_OFFSET;
	mtk_dummy_reg_set(md->mtk_dev, val);
}

static inline void brom_stage_event_handling(struct ccci_fsm_ctl *ctl,
					     unsigned int dummy_reg)
{
	unsigned char brom_event;
	struct port_t *dl_port;

	/* get brom event id */
	brom_event = (dummy_reg & BROM_EVENT_MASK) >> 4;
	pr_debug("device event: %x\n", brom_event);
	switch (brom_event) {
	case BROM_EVENT_NORMAL:
		pr_notice("Non Download Mode\n");
		fallthrough;
	case BROM_EVENT_JUMP_BL:
	case BROM_EVENT_TIME_OUT:
		pr_notice("jump next stage\n");
		dl_port = port_get_by_name("brom_download");
		if (dl_port)
			dl_port->ops->disable_chl(dl_port);
		else
			pr_err("can't found DL port\n");

		pr_notice("Device enter next stage from Brom stage\n");
		break;
	case BROM_EVENT_JUMP_DA:
		pr_notice("jump DA and wait reset signal\n");
		da_down_stage_flag = false;
		host_event_notify(ctl->md, BROM_DLPT_NOTY);
		start_brom_event_start_timer(ctl);
		pr_notice("Device enter DA from Brom stage\n");
		break;
	case BROM_EVENT_CREATE_DL_PORT:
		pr_notice("create DL port,brom_dl_flag:%d\n", get_brom_dl_flag());
		da_down_stage_flag = true;
		ccci_cldma_hif_hw_init(ID_CLDMA0);
		ccci_cldma_stop(ID_CLDMA0);
		ccci_cldma_switch_cfg(ID_CLDMA0, HIF_CFG2);
		switch_port_cfg(ctl->md, PORT_CFG1);
		dl_port = port_get_by_name("brom_download");
		if (dl_port) {
			if (get_brom_dl_flag()) {
				dl_port->ops->enable_chl(dl_port);
				ccci_cldma_start(ID_CLDMA0);
			} else {
				ccci_cldma_start(ID_CLDMA0);
				brom_jump_bl(dl_port);
			}
		} else {
			pr_err("can't found DL port\n");
		}

		/* start brom event check thread */
		start_brom_event_start_timer(ctl);
		break;
	case BROM_EVENT_RESET:
		host_event_notify(ctl->md, BROM_REBOOT_ACK);
		break;
	default:
		pr_err("Brom Event region content error\n");
		break;
	}
}

static inline void lk_stage_event_handling(struct ccci_fsm_ctl *ctl,
					   unsigned int dummy_reg)
{
	unsigned char lk_event_id = (dummy_reg & LK_EVENT_MASK) >> 8;

	switch (lk_event_id) {
	case LK_EVENT_NORMAL:
		pr_notice("Device enter next stage from LK stage\n");
		break;
	case LK_EVENT_CREATE_PD_PORT:
	case LK_EVENT_RESET:
		break;
	default:
		pr_err("Brom Event region content error\n");
		break;
	}
}

static void fsm_stopped_handler(struct ccci_fsm_ctl *ctl)
{
	ctl->last_state = ctl->curr_state;
	ctl->curr_state = CCCI_FSM_STOPPED;

	fsm_broadcast_state(ctl, STOPPED);
	ccci_modem_reset(ctl->md->mtk_dev);
}

static void fsm_routine_stopped(struct ccci_fsm_ctl *ctl,
				struct ccci_fsm_command *cmd)
{
	/* state sanity check */
	if (ctl->curr_state == CCCI_FSM_STOPPED) {
		pr_err("state %d\n", ctl->curr_state);
		fsm_finish_command(ctl, cmd, -1);
		return;
	}

	fsm_stopped_handler(ctl);
	fsm_finish_command(ctl, cmd, 1);
}

static void fsm_routine_stopping(struct ccci_fsm_ctl *ctl,
				 struct ccci_fsm_command *cmd)
{
	struct mtk_pci_dev *mtk_dev = ctl->md->mtk_dev;
	int err;

	/* remove timer to avoid pre start again */
	stop_brom_event_start_timer(ctl);

	/* state sanity check */
	if (ctl->curr_state == CCCI_FSM_STOPPED ||
	    ctl->curr_state == CCCI_FSM_STOPPING) {
		fsm_finish_command(ctl, cmd, -1);
		return;
	}
	ctl->last_state = ctl->curr_state;
	ctl->curr_state = CCCI_FSM_STOPPING;

	fsm_broadcast_state(ctl, WAITING_TO_STOP);
	/* stop hw */
	ccci_cldma_stop(ID_CLDMA1);
	ccci_cldma_stop(ID_CLDMA0);

	if (atomic_read(&ctl->md->rgu_irq_asserted) == 0) {
		pci_ignore_hotplug(mtk_dev->pdev);
		/* To disable DRM before FLDR */;
		mhccif_rc2ep_swint_trigger(mtk_dev, MHCCIF_H2D_INT_DRM_DISABLE_AP);
		msleep(200);
		/* try fldr first */
		err = mtk_acpi_fldr_func(mtk_dev);
		if (err)
			mhccif_rc2ep_swint_trigger(mtk_dev,
						   MHCCIF_H2D_INT_DEVICE_RESET);
	}

	/* auto jump to stopped state handler */
	fsm_stopped_handler(ctl);

	fsm_finish_command(ctl, cmd, 1);
}

static void fsm_routine_pre_start(struct ccci_fsm_ctl *ctl,
				  struct ccci_fsm_command *cmd)
{
	u32 dummy_reg;
	unsigned char device_stage;
	struct ccci_modem *md = ctl->md;
	int err;

	if (!md)
		return;

	dummy_reg = mtk_dummy_reg_get(md->mtk_dev) & ~HOST_EVENT_MASK;
	if (dummy_reg == (0xFFFFFFFF & ~HOST_EVENT_MASK)) {
		pr_err("invalid PCIe register value\n");
		fsm_finish_command(ctl, cmd, -1);
		ctl->sap_state_ctl.last_dummy_reg = dummy_reg;
		return;
	}
	/* state sanity check */
	if (ctl->curr_state != CCCI_FSM_INIT &&
	    ctl->curr_state != CCCI_FSM_PRE_STARTING &&
	    ctl->curr_state != CCCI_FSM_STOPPED) {
		fsm_finish_command(ctl, cmd, -1);
		return;
	}
	ctl->last_state = ctl->curr_state;
	ctl->curr_state = CCCI_FSM_PRE_STARTING;
	if (!md->ops->md_event_notify) {
		pr_err("Invalid md_event_notify function pointer\n");
		fsm_finish_command(ctl, cmd, -1);
		return;
	}
	md->ops->md_event_notify(md, FSM_PRE_START);
	switch_port_cfg(md, PORT_CFG1);

	if (dummy_reg != ctl->sap_state_ctl.last_dummy_reg) {
		device_stage = dummy_reg & DEV_STAGE_MASK;
		switch (device_stage) {
		case INIT_STAGE:
			fsm_append_command(ctl,
					   CCCI_COMMAND_PRE_START, 0);
			break;
		case BROM_STAGE_PRE:
		case BROM_STAGE_POST:
			brom_stage_event_handling(ctl, dummy_reg);
			break;
		case LK_STAGE:
			da_down_stage_flag = false;
			stop_brom_event_start_timer(ctl);
			lk_stage_event_handling(ctl, dummy_reg);
			break;
		case LINUX_STAGE:
			da_down_stage_flag = false;
			stop_brom_event_start_timer(ctl);
			err = ccci_cldma_hif_hw_init(ID_CLDMA1);
			if (!err)
				ccci_cldma_hif_hw_init(ID_CLDMA0);
			fsm_append_command(ctl, CCCI_COMMAND_START, 0);
			break;
		default:
			pr_err("PCIe register content error\n");
			break;
		}
		/* store dummy_register */
		ctl->sap_state_ctl.last_dummy_reg = dummy_reg;
		count = 0;
	} else {
		if (dummy_reg == 0) {
			if (count++ >= 200) {
				pr_notice("CCCI_COMMAND_PRE_START 200 times\n");
				count = 0;
			} else {
				msleep(100);
				fsm_append_command(ctl, CCCI_COMMAND_PRE_START, 0);
			}
		} else {
			count = 0;
		}
	}
	fsm_finish_command(ctl, cmd, 1);
}

static void async_hk_timer_handle(struct timer_list *timer)
{
	struct ccci_fsm_ctl *fsm_ctl =
		container_of(timer, struct ccci_fsm_ctl, async_hk_timer);
	atomic_set(&fsm_ctl->async_hk_timeout, 1);
	wake_up(&fsm_ctl->async_hk_wq);
}

static void fsm_routine_ready(struct ccci_fsm_ctl *ctl,
			      struct ccci_fsm_command *cmd)
{
	struct ccci_modem *md = ctl->md;

	/* State sanity check */
	if (ctl->curr_state != CCCI_FSM_STARTING) {
		fsm_finish_command(ctl, cmd, -1);
		return;
	}
	ctl->last_state = ctl->curr_state;
	ctl->curr_state = CCCI_FSM_READY;
	fsm_broadcast_state(ctl, READY);
	if (!md || !md->ops->md_event_notify) {
		pr_err("invalid md or md_event_notify function pointer\n");
		fsm_finish_command(ctl, cmd, -1);
		return;
	}
	md->ops->md_event_notify(md, FSM_READY);
	fsm_finish_command(ctl, cmd, 1);
}

static inline void start_hk_timer(struct ccci_fsm_ctl *ctl)
{
	timer_setup(&ctl->async_hk_timer, async_hk_timer_handle, 0);
	ctl->async_hk_timer.expires = jiffies + (HZ * 60); /* 60s */
	add_timer(&ctl->async_hk_timer);
}

static void fsm_routine_starting(struct ccci_fsm_ctl *ctl,
				 struct ccci_fsm_command *cmd)
{
	struct ccci_modem *md = ctl->md;
	struct device *dev;
	int ret;

	/* State sanity check */
	if (ctl->curr_state != CCCI_FSM_PRE_STARTING) {
		fsm_finish_command(ctl, cmd, -1);
		return;
	}
	switch_port_cfg(md, PORT_CFG0);
	ctl->last_state = ctl->curr_state;
	ctl->curr_state = CCCI_FSM_STARTING;

	ret = ccci_md_start(md);
	if (ret) {
		pr_err("fail to start MD\n");
		fsm_finish_command(ctl, cmd, -1);
		return;
	}
	fsm_broadcast_state(ctl, BOOT_WAITING_FOR_HS1);
	if (!md || !md->ops->md_event_notify) {
		pr_err("invalid md or md_event_notify function pointer\n");
		fsm_finish_command(ctl, cmd, -1);
		return;
	}
	dev = &md->mtk_dev->pdev->dev;
	md->ops->md_event_notify(md, FSM_START);
	start_hk_timer(ctl);
	pr_debug("start handshake flow\n");
	do {
		ret = wait_event_interruptible(ctl->async_hk_wq,
					       (atomic_read(&md->core_md.ready) &&
						atomic_read(&md->core_sap.ready)) ||
					       atomic_read(&ctl->async_hk_timeout) ||
					       atomic_read(&ctl->exp_flg));
	} while (ret); /* ret == -ERESTARTSYS */
	del_timer(&ctl->async_hk_timer);
	if (atomic_read(&ctl->async_hk_timeout)) {
		if (atomic_read(&md->core_md.ready) == 0) {
			dev_err(dev, "MD handshake timeout\n");
			if (atomic_read(&md->core_md.handshake_ongoing) == 1)
				fsm_append_event(ctl, CCCI_EVENT_MD_HS2_EXIT, NULL, 0);
		}
		if (atomic_read(&md->core_sap.ready) == 0) {
			dev_err(dev, "AP handshake timeout\n");
			if (atomic_read(&md->core_sap.handshake_ongoing) == 1)
				fsm_append_event(ctl, CCCI_EVENT_AP_HS2_EXIT, NULL, 0);
		}
		fsm_routine_exception(ctl, NULL, EXCEPTION_HS_TIMEOUT);
		fsm_finish_command(ctl, cmd, -1);
	} else if (atomic_read(&ctl->exp_flg)) {
		dev_err(dev, "md exception is captured during handshake\n");
		if (atomic_read(&md->core_md.ready) == 0 &&
		    atomic_read(&md->core_md.handshake_ongoing) == 1)
			fsm_append_event(ctl, CCCI_EVENT_MD_HS2_EXIT, NULL, 0);
		if (atomic_read(&md->core_sap.ready) == 0 &&
		    atomic_read(&md->core_sap.handshake_ongoing) == 1)
			fsm_append_event(ctl, CCCI_EVENT_AP_HS2_EXIT, NULL, 0);

		ccci_cldma_switch_cfg(ID_CLDMA1, HIF_CFG1);
		ccci_cldma_switch_cfg(ID_CLDMA0, HIF_CFG_DEF);
		fsm_finish_command(ctl, cmd, -1);
	} else {
		pr_notice("ccci boot handshake done, md status:%d, sAP status:%d\n",
			  atomic_read(&md->core_md.ready),
			  atomic_read(&md->core_sap.ready));
#ifdef CONFIG_PM
		mtk_pci_pm_init_late(md->mtk_dev);
#endif
		fsm_append_command(ctl, CCCI_COMMAND_READY, 0);
		fsm_finish_command(ctl, cmd, 1);
	}
}

static int fsm_main_thread(void *data)
{
	struct ccci_fsm_ctl *ctl = (struct ccci_fsm_ctl *)data;
	struct ccci_fsm_command *cmd;
	unsigned long flags;
	int reason;
	int ret;

	while (1) {
		ret = wait_event_interruptible(ctl->command_wq,
					       (!list_empty(&ctl->command_queue) ||
					       kthread_should_stop()));
			if (ret == -ERESTARTSYS)
				continue;	/* FIXME */
		if (kthread_should_stop())
			break;

		spin_lock_irqsave(&ctl->command_lock, flags);
		cmd = list_first_entry(&ctl->command_queue,
				       struct ccci_fsm_command, entry);
		/* delete first, otherwise hard to peek next command in routine */
		list_del(&cmd->entry);
		spin_unlock_irqrestore(&ctl->command_lock, flags);

		pr_debug("command %d process\n", cmd->cmd_id);
		switch (cmd->cmd_id) {
		case CCCI_COMMAND_PRE_START:
			fsm_routine_pre_start(ctl, cmd);
			break;
		case CCCI_COMMAND_START:
			fsm_routine_starting(ctl, cmd);
			break;
		case CCCI_COMMAND_READY:
			fsm_routine_ready(ctl, cmd);
			break;
		case CCCI_COMMAND_EXCEPTION:
			reason = ((cmd->flag) >> 16) & 0xFF;
			fsm_routine_exception(ctl, cmd, reason);
			break;
		case CCCI_COMMAND_PRE_STOP:
			fsm_routine_stopping(ctl, cmd);
			break;
		case CCCI_COMMAND_STOP:
			fsm_routine_stopped(ctl, cmd);
			break;
		default:
			pr_err("Invalid command %d\n", cmd->cmd_id);
			fsm_finish_command(ctl, cmd, -1);
			fsm_routine_zombie(ctl);
			break;
		}
	}
	return 0;
}

static int fsm_append_ex_cmd(struct ccci_fsm_ctl *ctl,
			     enum ccci_fsm_cmd_state cmd_id, unsigned int flag,
			     unsigned int reason)
{
	unsigned int cmd_flag;

	cmd_flag = (((reason & 0xFF) << 16) | (flag & 0xFF));
	return fsm_append_command(ctl, cmd_id, cmd_flag);
}

int fsm_append_command(struct ccci_fsm_ctl *ctl,
		       enum ccci_fsm_cmd_state cmd_id, unsigned int flag)
{
	struct ccci_fsm_command *cmd;
	int result = 0;
	unsigned long flags;

	if (cmd_id <= CCCI_COMMAND_INVALID || cmd_id >= CCCI_COMMAND_MAX) {
		pr_err("invalid command %d\n", cmd_id);
		return -EINVAL;
	}

	cmd = kmalloc(sizeof(*cmd),
		      (in_irq() || in_softirq() || irqs_disabled()) ? GFP_ATOMIC : GFP_KERNEL);
	if (!cmd)
		return -ENOMEM;

	INIT_LIST_HEAD(&cmd->entry);
	init_waitqueue_head(&cmd->complete_wq);
	cmd->cmd_id = cmd_id;
	cmd->complete = 0;
	if (in_irq() || irqs_disabled())
		flag &= ~FSM_CMD_FLAG_WAIT_FOR_COMPLETE;
	cmd->flag = flag;

	spin_lock_irqsave(&ctl->command_lock, flags);
	list_add_tail(&cmd->entry, &ctl->command_queue);
	spin_unlock_irqrestore(&ctl->command_lock, flags);
	/* after this line, only dereference cmd when "wait-for-complete" */
	wake_up(&ctl->command_wq);
	if (flag & FSM_CMD_FLAG_WAIT_FOR_COMPLETE) {
		if (in_irq() || in_softirq())
			pr_err("Not to block in atomic context!\n");
		wait_event(cmd->complete_wq, cmd->complete);
		if (cmd->complete != 1)
			result = -1;
		spin_lock_irqsave(&ctl->cmd_complete_lock, flags);
		kfree(cmd);
		spin_unlock_irqrestore(&ctl->cmd_complete_lock, flags);
	}
	return result;
}

static void fsm_finish_command(struct ccci_fsm_ctl *ctl,
			       struct ccci_fsm_command *cmd, int result)
{
	unsigned long flags;

	if (cmd->flag & FSM_CMD_FLAG_WAIT_FOR_COMPLETE) {
		spin_lock_irqsave(&ctl->cmd_complete_lock, flags);
		cmd->complete = result;
		/* do not dereference cmd after this line */
		wake_up_all(&cmd->complete_wq);
		/* after cmd in list, processing thread may see
		 * it without being awaken, so spinlock is needed
		 */
		spin_unlock_irqrestore(&ctl->cmd_complete_lock, flags);
	} else {
		/* no one is waiting for this, free */
		kfree(cmd);
	}
}

int fsm_append_event(struct ccci_fsm_ctl *ctl, enum ccci_fsm_event_state event_id,
		     unsigned char *data, unsigned int length)
{
	struct ccci_fsm_event *event;
	unsigned long flags;

	if (event_id <= CCCI_EVENT_INVALID || event_id >= CCCI_EVENT_MAX) {
		pr_err("invalid event %d\n", event_id);
		return -EINVAL;
	}
	event = kmalloc(struct_size(event, data, length),
			in_interrupt() ? GFP_ATOMIC : GFP_KERNEL);
	if (!event)
		return -ENOMEM;

	INIT_LIST_HEAD(&event->entry);
	event->event_id = event_id;
	event->length = length;
	if (data && length)
		memcpy(event->data, data, flex_array_size(event, data, event->length));

	spin_lock_irqsave(&ctl->event_lock, flags);
	list_add_tail(&event->entry, &ctl->event_queue);
	spin_unlock_irqrestore(&ctl->event_lock, flags);
	wake_up_all(&ctl->event_wq);
	return 0;
}

/* call only with protection of event_lock */
static void fsm_finish_event(struct ccci_fsm_ctl *ctl,
			     struct ccci_fsm_event *event)
{
	list_del(&event->entry);
	kfree(event);
}

void fsm_clear_event(struct ccci_fsm_ctl *ctl, enum ccci_fsm_event_state event_id)
{
	struct ccci_fsm_event *event, *evt_next;
	unsigned long flags;

	spin_lock_irqsave(&ctl->event_lock, flags);
	list_for_each_entry_safe(event, evt_next, &ctl->event_queue, entry) {
		pr_err("unhandled event %d\n", event->event_id);
		if (event->event_id == event_id)
			fsm_finish_event(ctl, event);
	}
	spin_unlock_irqrestore(&ctl->event_lock, flags);
}

struct ccci_fsm_ctl *fsm_get_entity_by_device_number(dev_t dev_n)
{
	if (ccci_fsm_entry && ccci_fsm_entry->monitor_ctl.dev_n == dev_n)
		return ccci_fsm_entry;

	return NULL;
}

struct ccci_fsm_ctl *fsm_get_entry(void)
{
	return ccci_fsm_entry;
}

enum MD_STATE ccci_fsm_get_md_state(void)
{
	struct ccci_fsm_ctl *ctl = ccci_fsm_entry;

	if (ctl)
		return ctl->md_state;
	else
		return INVALID;
}

unsigned int ccci_fsm_get_current_state(void)
{
	struct ccci_fsm_ctl *ctl = ccci_fsm_entry;

	if (ctl)
		return ctl->curr_state;
	else
		return CCCI_FSM_STOPPED;
}

int ccci_fsm_recv_md_interrupt(enum md_irq_type type)
{
	struct ccci_fsm_ctl *ctl = ccci_fsm_entry;

	if (!ctl)
		return -EINVAL;

	if (type == MD_IRQ_PORT_ENUM) {
		fsm_append_command(ctl, CCCI_COMMAND_PRE_START, 0);
	} else if (type == MD_IRQ_CCIF_EX) {
		/* interrupt handshake flow */
		atomic_set(&ctl->exp_flg, 1);
		wake_up(&ctl->async_hk_wq);
		fsm_md_exception_stage(&ctl->ee_ctl, 0);
		fsm_append_ex_cmd(ctl, CCCI_COMMAND_EXCEPTION, 0, EXCEPTION_EE);
	}
	return 0;
}

int ccci_fsm_recv_control_packet(unsigned int ctrl_msg_id, struct sk_buff *skb)
{
	struct ccci_fsm_ctl *ctl = ccci_fsm_entry;

	if (!ctl)
		return -EINVAL;

	switch (ctrl_msg_id) {
	/* exception handshake message */
	case CTL_ID_MD_EX:
	case CTL_ID_MD_EX_REC_OK:
	case CTL_ID_MD_EX_PASS:
	case CCCI_DRV_VER_ERROR:
		fsm_ee_message_handler(&ctl->ee_ctl, skb);
		break;
	default:
		pr_err("unknown control message to fsm %x\n", ctrl_msg_id);
		break;
	}

	ccci_free_skb(skb);

	return 0;
}

int ccci_fsm_reset(void)
{
	struct ccci_fsm_ctl *ctl = ccci_fsm_entry;

	if (!ctl) {
		pr_err("Invalid value for ccci_fsm_ctl\n");
		return -EINVAL;
	}

	/* Clear event and command queues */
	fsm_routine_zombie(ctl);

	ctl->last_state = CCCI_FSM_INIT;
	ctl->curr_state = CCCI_FSM_STOPPED;
	atomic_set(&ctl->fs_ongoing, 0);
	atomic_set(&ctl->async_hk_timeout, 0);
	atomic_set(&ctl->exp_flg, 0);
	ctl->sap_state_ctl.last_dummy_reg = 0;

	fsm_ee_reset(&ctl->ee_ctl);
	fsm_monitor_reset(&ctl->monitor_ctl);
	return 0;
}

int ccci_fsm_init(struct ccci_modem *md)
{
	struct ccci_fsm_ctl *ctl;
	int ret;

	ctl = kzalloc(sizeof(*ctl), GFP_KERNEL);
	if (unlikely(!ctl))
		return -ENOMEM;
	ccci_fsm_entry = ctl;
	ctl->md = md;
	ctl->last_state = CCCI_FSM_INIT;
	ctl->curr_state = CCCI_FSM_INIT;
	atomic_set(&ctl->fs_ongoing, 0);
	ctl->sap_state_ctl.last_dummy_reg = 0;
	INIT_LIST_HEAD(&ctl->command_queue);
	INIT_LIST_HEAD(&ctl->event_queue);
	init_waitqueue_head(&ctl->async_hk_wq);
	init_waitqueue_head(&ctl->event_wq);
	INIT_LIST_HEAD(&ctl->notifier_list);
	init_waitqueue_head(&ctl->command_wq);
	spin_lock_init(&ctl->event_lock);
	spin_lock_init(&ctl->command_lock);
	spin_lock_init(&ctl->cmd_complete_lock);
	atomic_set(&ctl->fs_ongoing, 0);
	atomic_set(&ctl->async_hk_timeout, 0);
	atomic_set(&ctl->exp_flg, 0);
	spin_lock_init(&ctl->notifier_lock);

	ctl->fsm_thread = kthread_run(fsm_main_thread, ctl, "ccci_fsm");
	fsm_ee_reset(&ctl->ee_ctl);
	spin_lock_init(&ctl->ee_ctl.ctrl_lock);
	ret = fsm_monitor_init(&ctl->monitor_ctl);
	if (ret)
		goto error;

	return 0;

error:
	ccci_fsm_uninit();
	return ret;
}

void ccci_fsm_uninit(void)
{
	struct ccci_fsm_ctl *ctl = ccci_fsm_entry;

	if (!ctl)
		return;

	if (ctl->fsm_thread) {
		stop_brom_event_start_timer(ctl);
		kthread_stop(ctl->fsm_thread);
	}
	fsm_monitor_uninit(&ctl->monitor_ctl);
	fsm_routine_zombie(ctl);
	kfree_sensitive(ctl);
}
