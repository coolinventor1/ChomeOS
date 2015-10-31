/*
 * Copyright 2015 Google, Inc
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 * USB Type-C Port Manager
 */

#ifndef __LINUX_USB_PD_TCPM_H
#define __LINUX_USB_PD_TCPM_H

/* Default retry count for transmitting */
#define PD_RETRY_COUNT 3

/* Time to wait for TCPC to complete transmit */
#define PD_T_TCPC_TX_TIMEOUT  (100*MSEC)

enum tcpc_cc_voltage_status {
	TYPEC_CC_VOLT_OPEN = 0,
	TYPEC_CC_VOLT_RA = 1,
	TYPEC_CC_VOLT_RD = 2,
	TYPEC_CC_VOLT_SNK_DEF = 5,
	TYPEC_CC_VOLT_SNK_1_5 = 6,
	TYPEC_CC_VOLT_SNK_3_0 = 7,
};

enum tcpc_cc_pull {
	TYPEC_CC_RA = 0,
	TYPEC_CC_RP = 1,
	TYPEC_CC_RD = 2,
	TYPEC_CC_OPEN = 3,
};

enum tcpm_transmit_type {
	TCPC_TX_SOP = 0,
	TCPC_TX_SOP_PRIME = 1,
	TCPC_TX_SOP_PRIME_PRIME = 2,
	TCPC_TX_SOP_DEBUG_PRIME = 3,
	TCPC_TX_SOP_DEBUG_PRIME_PRIME = 4,
	TCPC_TX_HARD_RESET = 5,
	TCPC_TX_CABLE_RESET = 6,
	TCPC_TX_BIST_MODE_2 = 7
};

enum tcpc_transmit_complete {
	TCPC_TX_COMPLETE_SUCCESS =   0,
	TCPC_TX_COMPLETE_DISCARDED = 1,
	TCPC_TX_COMPLETE_FAILED =    2,
};

struct tcpc_dev;

/**
 * Primitives controlling a TCPC implementation.
 *
 * @init: Initialize TCPM driver and wait for TCPC readiness.
 * @alert_status: Read TCPC alert status.
 * @alert_mask_set: Write TCPC Alert Mask register.
 * @get_cc: Read the CC line status.
 * @get_vbus_level: Read VBUS.
 * @set_cc: Set the CC pull resistor as either source or sink role.
 * @set_polarity: Set polarity.
 * @set_power_status_mask: Set TCPC Power Status Mask.
 * @set_vconn: Set Vconn.
 * @set_msg_header: Set PD message header to use for goodCRC.
 * @set_rx_enable: Set RX enable flag.
 * @get_message: Read last received PD message.
 * @transmit: Transmit PD message.
 */
struct tcpm_ops {
	int (*init)(struct tcpc_dev *dev);
	int (*alert_status)(struct tcpc_dev *dev, int *alert);
	int (*alert_mask_set)(struct tcpc_dev *dev, uint16_t mask);
	int (*get_cc)(struct tcpc_dev *dev, int *cc1, int *cc2);
	int (*get_vbus_level)(struct tcpc_dev *dev);
	int (*set_cc)(struct tcpc_dev *dev, int pull);
	int (*set_polarity)(struct tcpc_dev *dev, int polarity);
	int (*set_power_status_mask)(struct tcpc_dev *dev, uint8_t mask);
	int (*set_vconn)(struct tcpc_dev *dev, int enable);
	int (*set_msg_header)(struct tcpc_dev *dev, int power_role,
			      int data_role);
	int (*set_rx_enable)(struct tcpc_dev *dev, int enable);
	int (*get_message)(struct tcpc_dev *dev, u32 *payload, int *head);
	int (*transmit)(struct tcpc_dev *dev, enum tcpm_transmit_type type,
			uint16_t header, const u32 *data);
};

struct device;
struct pd_port;

struct pd_port *pd_register_tcpm(struct device *, struct tcpm_ops *,
				 struct tcpc_dev *);
void pd_unregister_tcpm(struct pd_port *);
void pd_tcpm_event(struct pd_port *, int);

#endif /* __LINUX_USB_PD_TCPM_H */
