/* SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __CCCI_PORT_H__
#define __CCCI_PORT_H__

#include "../ccci_core/modem_sys.h"

enum {
	CRIT_USR_FS,
	CRIT_USR_MUXD,
	CRIT_USR_MDLOG,
	CRIT_USR_META,
	CRIT_USR_MAX,
};

enum port_cfg_id {
	PORT_CFG0,
	PORT_CFG1,
};

/* This API is called by ccci_modem,
 * and used to create all ccci port instance
 */
int ccci_port_init(struct ccci_modem *md, enum port_cfg_id cfg_id);

int ccci_port_uninit(void);

/* This API is called by ccci_fsm,
 * and used to switch port configuration
 */
void switch_port_cfg(struct ccci_modem *md, enum port_cfg_id cfg_id);

/* This API is called by ccci_fsm,
 * and used to dispatch modem status for related port
 */
void ccci_port_md_status_notify(unsigned int state);

/* This API is called by HIF,
 * and used to dispatch Queue status for related port
 */
void ccci_port_queue_status_notify(int hif_id, int qno, int dir,
				   unsigned int state);

/* This API is called by ccci fsm,
 * and used to get critical user status.
 */
int ccci_port_get_critical_user(unsigned int user_id);

/* This API is called by ccci fsm,
 * and used to send a ccci msg for modem.
 */
int ccci_port_send_msg_to_md(int ch, unsigned int msg,
			     unsigned int resv, int blocking);

#endif /* __CCCI_PORT_H__ */
