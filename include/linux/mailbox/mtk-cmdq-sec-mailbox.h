/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2019 MediaTek Inc.
 */

#ifndef __MTK_CMDQ_SEC_MAILBOX_H__
#define __MTK_CMDQ_SEC_MAILBOX_H__

#include <linux/kernel.h>

#include <linux/mailbox/mtk-cmdq-mailbox.h>
#include <linux/mailbox/mtk-cmdq-sec-iwc-common.h>
#include <linux/mailbox/mtk-cmdq-sec-tee.h>
#include <linux/soc/mediatek/mtk-cmdq.h>

#define CMDQ_INVALID_THREAD		(-1)
#define CMDQ_MAX_TASK_IN_SECURE_THREAD	(16)
#define CMDQ_SEC_IRQ_THREAD		(15)

/**
 * CMDQ_MAX_COOKIE_VALUE - max value of CMDQ_THR_EXEC_CNT_PA (value starts from 0)
 */
#define CMDQ_MAX_COOKIE_VALUE           (0xffff)

/**
 * enum cmdq_sec_scenario - scenario settings for cmdq TA.
 * @CMDQ_SEC_SCNR_PRIMARY_DISP: primary display vdo mode enable.
 * @CMDQ_SEC_SCNR_SUB_DISP: external display vdo mode enable.
 * @CMDQ_SEC_SCNR_PRIMARY_DISP_DISABLE: primary display vdo mode disable.
 * @CMDQ_SEC_SCNR_SUB_DISP_DISABLE: external display vdo mode disable.
 * @CMDQ_SEC_SCNR_MAX: the end of enum.
 *
 * These states are used to record the state of IWC message structure.
 */
enum cmdq_sec_scenario {
	CMDQ_SEC_SCNR_PRIMARY_DISP		= 1,
	CMDQ_SEC_SCNR_SUB_DISP			= 4,
	CMDQ_SEC_SCNR_PRIMARY_DISP_DISABLE	= 18,
	CMDQ_SEC_SCNR_SUB_DISP_DISABLE		= 19,
	CMDQ_SEC_SCNR_MAX,
};

/**
 * enum cmdq_iwc_state_enum - state of Inter-world Communication(IWC) message
 * @IWC_INIT: state of initializing tee context, means tee context has not initialized.
 * @IWC_CONTEXT_INITED: tee context has initialized.
 * @IWC_WSM_ALLOCATED: world share memory has allocated.
 * @IWC_SES_OPENED: session to the tee context has opend.
 * @IWC_SES_ON_TRANSACTED: session to the tee context has transacted.
 * @IWC_STATE_MAX: the end of enum.
 *
 * These states are used to record the state of IWC message structure.
 */
enum cmdq_iwc_state_enum {
	IWC_INIT,
	IWC_CONTEXT_INITED,
	IWC_WSM_ALLOCATED,
	IWC_SES_OPENED,
	IWC_SES_ON_TRANSACTED,
	IWC_STATE_MAX,
};

/**
 * struct gce_sec_plat - used to pass platform data from cmdq driver.
 * @mbox: pointer to mbox controller.
 * @base: GCE register base va.
 * @hwid: GCE core id.
 * @secure_thread_nr: number of secure thread.
 * @secure_thread_min: min index of secure thread.
 * @cmdq_event: secure EOF event id.
 */
struct gce_sec_plat {
	struct mbox_controller *mbox;
	void __iomem *base;
	u32 hwid;
	u8 secure_thread_nr;
	u8 secure_thread_min;
	u32 cmdq_event;
};

struct cmdq_sec_mailbox {
	const struct mbox_chan_ops *ops;
};

extern struct cmdq_sec_mailbox cmdq_sec_mbox;

/**
 * struct cmdq_sec_data - used to translate secure buffer PA related instruction
 * @addr_metadata_cnt: count of element in addr_list.
 * @addr_metadatas: array of iwc_cmdq_addr_metadata_t.
 * @addr_metadata_max_cnt: Reserved.
 * @scenario: scenario config for secure world.
 * @engs_need_dapc: engine falgs that need to config dapc in secure world.
 * @engs_need_sec_port: engine falgs that need to config secure larb port in secure world.
 * @response: return value from secure world.
 * @sec_status: current iwc message status from secure world.
 *
 */
struct cmdq_sec_data {
	u32 addr_metadata_cnt;
	u64 addr_metadatas;
	u32 addr_metadata_max_cnt;
	enum cmdq_sec_scenario scenario;
	u64 engs_need_dapc;
	u64 engs_need_sec_port;
	s32 response;
	struct iwc_cmdq_sec_status_t sec_status;
};

/**
 * cmdq_sec_pkt_free_sec_data() - free sec_data for CMDQ packet.
 * @pkt:	the CMDQ packet.
 */
void cmdq_sec_pkt_free_sec_data(struct cmdq_pkt *pkt);

/**
 * cmdq_sec_pkt_alloc_sec_data() - allocate sec_data for CMDQ packet.
 * @pkt:	the CMDQ packet.
 *
 * Return: 0 for success; else the error code is returned
 */
int cmdq_sec_pkt_alloc_sec_data(struct cmdq_pkt *pkt);

/**
 * cmdq_sec_insert_backup_cookie() - append backup cookie related instructions.
 * @pkt:	the CMDQ packet.
 *
 * Return: 0 for success; else the error code is returned
 */
int cmdq_sec_insert_backup_cookie(struct cmdq_pkt *pkt);

/**
 * cmdq_sec_pkt_set_data() - set secure configuration to sec_data in CDMQ packet.
 * @pkt:	the CMDQ packet.
 * @dapc_engine:	the engine flag for dapc protection.
 * @port_sec_engine:	the engine flag for secure larb prot protection.
 * @scenario:		the scenario to CMDQ TA.
 *
 * Return: 0 for success; else the error code is returned
 */
int cmdq_sec_pkt_set_data(struct cmdq_pkt *pkt, const u64 dapc_engine,
			  const u64 port_sec_engine, const enum cmdq_sec_scenario scenario);

/**
 * cmdq_sec_pkt_write() - append write secure buffer related instructions.
 * @pkt:	  the CMDQ packet.
 * @addr:	the register to be configured.
 * @base:	the secure handle of secure buffer.
 * @type:	the address metadata conversion type.
 * @offset:	the address offset of secure buffer.
 * @size:	the secure buffer size.
 * @port:	the HW port id to M4U TA.
 *
 * Return: 0 for success; else the error code is returned
 */
int cmdq_sec_pkt_write(struct cmdq_pkt *pkt, u32 addr, u64 base,
		       const enum cmdq_iwc_addr_metadata_type type,
		       const u32 offset, const u32 size, const u32 port);

#endif /* __MTK_CMDQ_SEC_MAILBOX_H__ */
