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
 * USB Type-C Port Controller Interface.
 */

#include <linux/delay.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/i2c.h>
#include <linux/interrupt.h>
#include <linux/regmap.h>

#include "tcpci.h"
#include "tcpm.h"
#include "../usb_pd.h"

struct tcpc_dev {
	struct device *dev;
	struct i2c_client *client;
	struct pd_port *port;

	struct regmap *regmap;
	int vbus;
	int tcpc_controls_vbus;
};

static int tcpci_read16(struct tcpc_dev *tcpci, unsigned int reg,
			unsigned int *val)
{
	return regmap_raw_read(tcpci->regmap, reg, val, sizeof(u16));
}

static int tcpci_write16(struct tcpc_dev *tcpci, unsigned int reg, u16 val)
{
	return regmap_raw_write(tcpci->regmap, reg, &val, sizeof(u16));
}

static int tcpci_get_cc(struct tcpc_dev *tcpci, int *cc1, int *cc2)
{
	int status;
	int rv;

	rv = regmap_read(tcpci->regmap, TCPC_REG_CC_STATUS, &status);

	/* If i2c read fails, return error */
	if (rv)
		return rv;

	*cc1 = TCPC_REG_CC_STATUS_CC1(status);
	*cc2 = TCPC_REG_CC_STATUS_CC2(status);

	/*
	 * If status is not open, then OR in termination to convert to
	 * enum tcpc_cc_voltage_status.
	 */
	if (*cc1 != TYPEC_CC_VOLT_OPEN)
		*cc1 |= TCPC_REG_CC_STATUS_TERM(status) << 2;
	if (*cc2 != TYPEC_CC_VOLT_OPEN)
		*cc2 |= TCPC_REG_CC_STATUS_TERM(status) << 2;

	return rv;
}

static int tcpci_get_power_status(struct tcpc_dev *tcpci, int *status)
{
	return regmap_read(tcpci->regmap, TCPC_REG_POWER_STATUS, status);
}

static int tcpci_set_cc(struct tcpc_dev *tcpci, int pull)
{
	/*
	 * Set manual control of Rp/Rd, and set both CC lines to the same
	 * pull.
	 */
	/* TODO: set desired Rp strength */
	return regmap_write(tcpci->regmap, TCPC_REG_ROLE_CTRL,
			    TCPC_REG_ROLE_CTRL_SET(0, 0, pull, pull));
}

static int tcpci_set_polarity(struct tcpc_dev *tcpci, int polarity)
{
	return regmap_write(tcpci->regmap, TCPC_REG_TCPC_CTRL,
			    TCPC_REG_TCPC_CTRL_SET(polarity));
}

static int tcpci_set_vconn(struct tcpc_dev *tcpci, int enable)
{
	return regmap_write(tcpci->regmap, TCPC_REG_POWER_CTRL,
			    TCPC_REG_POWER_CTRL_SET(enable));
}

static int tcpci_set_msg_header(struct tcpc_dev *tcpci, int power_role,
				int data_role)
{
	return regmap_write(tcpci->regmap, TCPC_REG_MSG_HDR_INFO,
			    TCPC_REG_MSG_HDR_INFO_SET(data_role, power_role));
}

static int tcpci_alert_status(struct tcpc_dev *tcpci, int *alert)
{
	/* Read TCPC Alert register */
	return tcpci_read16(tcpci, TCPC_REG_ALERT, alert);
}

static int tcpci_set_rx_enable(struct tcpc_dev *tcpci, int enable)
{
	/* If enable, then set RX detect for SOP and HRST */
	return regmap_write(tcpci->regmap, TCPC_REG_RX_DETECT,
			    enable ? TCPC_REG_RX_DETECT_SOP_HRST_MASK : 0);
}

static int tcpci_set_power_status_mask(struct tcpc_dev *tcpci, u8 mask)
{
	/* write to the Alert Mask register */
	return regmap_write(tcpci->regmap, TCPC_REG_POWER_STATUS_MASK, mask);
}

static int tcpci_alert_mask_set(struct tcpc_dev *tcpci, u16 mask)
{
	/* write to the Alert Mask register */
	return tcpci_write16(tcpci, TCPC_REG_ALERT_MASK, mask);
}

static int tcpci_get_vbus_level(struct tcpc_dev *tcpci)
{
	return tcpci->vbus;
}

static int tcpci_get_message(struct tcpc_dev *tcpci, u32 *payload, int *head)
{
	int rv, cnt;

	rv = regmap_read(tcpci->regmap, TCPC_REG_RX_BYTE_CNT, &cnt);

	rv |= tcpci_read16(tcpci, TCPC_REG_RX_HDR, (int *)head);

	if (rv >= 0 && cnt > 0) {
		rv = regmap_raw_read(tcpci->regmap, TCPC_REG_RX_DATA,
				     payload, cnt);
	}

	/* Read complete, clear RX status alert bit */
	tcpci_write16(tcpci, TCPC_REG_ALERT, TCPC_REG_ALERT_RX_STATUS);

	return rv;
}

static int tcpci_transmit(struct tcpc_dev *tcpci, enum tcpm_transmit_type type,
			  u16 header, const u32 *data)
{
	int rv, cnt = 4*PD_HEADER_CNT(header);

	rv = regmap_write(tcpci->regmap, TCPC_REG_TX_BYTE_CNT, cnt);

	rv |= tcpci_write16(tcpci, TCPC_REG_TX_HDR, header);

	/* If i2c read fails, return error */
	if (rv)
		return rv;

	if (cnt > 0)
		rv = regmap_raw_write(tcpci->regmap, TCPC_REG_TX_DATA,
				      data, cnt);

	/* If i2c read fails, return error */
	if (rv)
		return rv;

	rv = regmap_write(tcpci->regmap, TCPC_REG_TRANSMIT,
			 TCPC_REG_TRANSMIT_SET(type));

	return rv;
}

static irqreturn_t tcpci_alert(int irq, void *dev_id)
{
	struct tcpc_dev *tcpci = dev_id;
	int status;

	/* Read the Alert register from the TCPC */
	tcpci_alert_status(tcpci, &status);

	/*
	 * Clear alert status for everything except RX_STATUS, which shouldn't
	 * be cleared until we have successfully retrieved message.
	 */
	if (status & ~TCPC_REG_ALERT_RX_STATUS)
		tcpci_write16(tcpci, TCPC_REG_ALERT,
			      status & ~TCPC_REG_ALERT_RX_STATUS);

	if (status & TCPC_REG_ALERT_CC_STATUS) {
		/* CC status changed */
		pd_tcpm_event(tcpci->port, PD_EVENT_CC);
	}
	if (status & TCPC_REG_ALERT_POWER_STATUS) {
		int reg = 0;

		regmap_read(tcpci->regmap, TCPC_REG_POWER_STATUS_MASK, &reg);

		if (reg == TCPC_REG_POWER_STATUS_MASK_ALL) {
			/*
			 * If power status mask has been reset, then the TCPC
			 * has reset.
			 */
			pd_tcpm_event(tcpci->port, PD_EVENT_TCPC_RESET);
		} else {
			/* Read Power Status register */
			tcpci_get_power_status(tcpci, &reg);
			/* Update VBUS status */
			tcpci->vbus = reg & TCPC_REG_POWER_STATUS_VBUS_PRES
				    ? 1 : 0;
#if defined(CONFIG_USB_PD_TCPM_VBUS) && defined(CONFIG_USB_CHARGER)
			/* Update charge manager with new VBUS state */
			usb_charger_vbus_change(port, tcpci->vbus);
#endif /* CONFIG_USB_PD_TCPM_VBUS && CONFIG_USB_CHARGER */
			pd_tcpm_event(tcpci->port, 0);
		}
	}
	if (status & TCPC_REG_ALERT_RX_STATUS) {
		/* message received */
		pd_tcpm_event(tcpci->port, PD_EVENT_RX);
	}
	if (status & TCPC_REG_ALERT_RX_HARD_RST) {
		/* hard reset received */
		pd_execute_hard_reset(tcpci->port);
		pd_tcpm_event(tcpci->port, 0);
	}
	if (status & TCPC_REG_ALERT_TX_COMPLETE) {
		/* transmit complete */
		pd_transmit_complete(tcpci->port,
				     status & TCPC_REG_ALERT_TX_SUCCESS ?
				     TCPC_TX_COMPLETE_SUCCESS :
				     TCPC_TX_COMPLETE_FAILED);
	}

	return IRQ_HANDLED;
}

static int init_alert_mask(struct tcpc_dev *tcpci)
{
	u16 mask;
	int rv;

	/*
	 * Create mask of alert events that will cause the TCPC to
	 * signal the TCPM via the Alert# gpio line.
	 */
	mask = TCPC_REG_ALERT_TX_SUCCESS | TCPC_REG_ALERT_TX_FAILED |
		TCPC_REG_ALERT_TX_DISCARDED | TCPC_REG_ALERT_RX_STATUS |
		TCPC_REG_ALERT_RX_HARD_RST | TCPC_REG_ALERT_CC_STATUS
		| tcpci->tcpc_controls_vbus ? TCPC_REG_ALERT_POWER_STATUS : 0;
	/* Set the alert mask in TCPC */
	rv = tcpci_alert_mask_set(tcpci, mask);

	return rv;
}

static int init_power_status_mask(struct tcpc_dev *tcpci)
{
	u8 mask;
	int rv;

	mask = tcpci->tcpc_controls_vbus ? TCPC_REG_POWER_STATUS_VBUS_PRES : 0;
	rv = tcpci_set_power_status_mask(tcpci, mask);

	return rv;
}

static int tcpci_init(struct tcpc_dev *tcpci)
{
	int rv;
	int power_status;

	while (1) {
		rv = regmap_read(tcpci->regmap,	TCPC_REG_POWER_STATUS,
				 &power_status);
		/*
		 * If i2c succeeds and the uninitialized bit is clear, then
		 * initalization is complete, clear all alert bits and write
		 * the initial alert mask.
		 */
		if (rv >= 0 &&
		    !(power_status & TCPC_REG_POWER_STATUS_UNINIT)) {
			tcpci_write16(tcpci, TCPC_REG_ALERT, 0xffff);
			/* Initialize power_status_mask */
			init_power_status_mask(tcpci);
			/* Update VBUS status */
			tcpci->vbus = power_status &
				TCPC_REG_POWER_STATUS_VBUS_PRES ? 1 : 0;
			return init_alert_mask(tcpci);
		}
		usleep_range(10000, 20000); /* TODO FIXME */
	}
}

static struct tcpm_ops tcpci_ops = {
	.init = tcpci_init,
	.alert_status = tcpci_alert_status,
	.alert_mask_set = tcpci_alert_mask_set,
	.get_cc = tcpci_get_cc,
	.get_vbus_level = tcpci_get_vbus_level,
	.set_cc = tcpci_set_cc,
	.set_polarity = tcpci_set_polarity,
	.set_power_status_mask = tcpci_set_power_status_mask,
	.set_vconn = tcpci_set_vconn,
	.set_msg_header = tcpci_set_msg_header,
	.set_rx_enable = tcpci_set_rx_enable,
	.get_message = tcpci_get_message,
	.transmit = tcpci_transmit,
};

static const struct regmap_config tcpci_regmap_config = {
	.reg_bits = 8,
	.val_bits = 8,

	.max_register = 0x7F, /* 0x80 .. 0xFF are vendor defined */
};

static int tcpci_probe(struct i2c_client *client,
		       const struct i2c_device_id *i2c_id)
{
	struct tcpc_dev *tcpci;
	int err;

	tcpci = devm_kzalloc(&client->dev, sizeof(*tcpci), GFP_KERNEL);
	if (!tcpci)
		return -ENOMEM;

	tcpci->client = client;
	tcpci->dev = &client->dev;
	i2c_set_clientdata(client, tcpci);
	tcpci->regmap = devm_regmap_init_i2c(client, &tcpci_regmap_config);
	if (IS_ERR(tcpci->regmap)) {
		err = PTR_ERR(tcpci->regmap);
		dev_err(tcpci->dev, "Failed to initialise regmap: %d\n", err);
		return err;
	}
	tcpci->tcpc_controls_vbus = 1 /*TODO:CONFIG_USB_PD_TCPM_VBUS*/;

	err = devm_request_threaded_irq(tcpci->dev, client->irq, NULL,
					tcpci_alert, IRQF_TRIGGER_FALLING,
					dev_name(tcpci->dev), tcpci);
	if (err < 0) {
		dev_err(tcpci->dev, "Failed to register IRQ: %d\n", err);
		return err;
	}

	tcpci->port = pd_register_tcpm(tcpci->dev, &tcpci_ops, tcpci);
	if (IS_ERR(tcpci->port)) {
		err = PTR_ERR(tcpci->port);
		dev_err(tcpci->dev, "Failed to register TCPCI: %d\n", err);
		return err;
	}

	return 0;
}

static int tcpci_remove(struct i2c_client *client)
{
	struct tcpc_dev *tcpci = i2c_get_clientdata(client);

	pd_unregister_tcpm(tcpci->port);

	return 0;
}

#ifdef CONFIG_PM_SLEEP
static int tcpci_i2c_suspend(struct device *dev)
{
	struct i2c_client *client = to_i2c_client(dev);
	struct tcpc_dev __maybe_unused *tcpci = i2c_get_clientdata(client);

	/* TODO */

	return 0;
}

static int tcpci_i2c_resume(struct device *dev)
{
	struct i2c_client *client = to_i2c_client(dev);
	struct tcpc_dev __maybe_unused *tcpci = i2c_get_clientdata(client);

	/* TODO */

	return 0;
}
#endif

static SIMPLE_DEV_PM_OPS(tcpci_i2c_pm_ops, tcpci_i2c_suspend,
		tcpci_i2c_resume);

static const struct i2c_device_id tcpci_id[] = {
	{ "tcpci", 0 },
	{ }
};
MODULE_DEVICE_TABLE(i2c, tcpci_id);

#ifdef CONFIG_OF
static const struct of_device_id tcpci_of_match[] = {
	{ .compatible = "usb,tcpci", },
	{},
};
MODULE_DEVICE_TABLE(of, tcpci_of_match);
#endif

static struct i2c_driver tcpci_i2c_driver = {
	.driver = {
		.name = "tcpci",
		.pm = &tcpci_i2c_pm_ops,
		.of_match_table = of_match_ptr(tcpci_of_match),
	},
	.probe		= tcpci_probe,
	.remove		= tcpci_remove,
	.id_table	= tcpci_id,
};

module_i2c_driver(tcpci_i2c_driver);

MODULE_DESCRIPTION("USB Type-C Port Controller driver");
MODULE_LICENSE("GPL");
