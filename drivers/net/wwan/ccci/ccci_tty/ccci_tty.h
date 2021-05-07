/* SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#ifndef __CCCI_TTY_H__
#define __CCCI_TTY_H__

#include "../ccci_core/ccci_common.h"
#include "../ccci_core/ccci_config.h"
#include "../port/port_proxy.h"
#include "../port/port_cfg.h"

struct tty_ccci_ops {
	int                tty_num;
	unsigned char      name[16];
	unsigned int       md_ability;
	int (*send_pkt)(int tty_idx, const void *data, int len);
};

struct tty_ctl_block {
	struct tty_driver	*driver;
	struct tty_ccci_ops	*ccci_ops;
	unsigned int		md_sta;
};

struct tty_dev_ops {
	/* tty port information */
	bool		tty_driver_status;
	atomic_t	port_installed_num;
	int (*init)(struct tty_ccci_ops *ccci_info, struct port_t *port);
	int (*tty_port_create)(int minor, char *port_name);
	int (*tty_port_destroy)(int minor);
	int (*rx_callback)(int tty_idx, void *data, int len);
	void (*exit)(void);
};
#endif
