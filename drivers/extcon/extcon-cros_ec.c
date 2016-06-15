/**
 * drivers/extcon/extcon-cros_ec - ChromeOS Embedded Controller extcon
 *
 * Copyright (C) 2015 Google, Inc
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 */

#include <linux/dmi.h>
#include <linux/extcon.h>
#include <linux/kernel.h>
#include <linux/kobject.h>
#include <linux/mfd/cros_ec.h>
#include <linux/mfd/cros_ec_commands.h>
#include <linux/mfd/cros_ec_pd_update.h>
#include <linux/module.h>
#include <linux/notifier.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/slab.h>
#include <linux/sched.h>
#include <linux/usb/pd.h>
#include <linux/usb/pd_vdo.h>
#include <linux/usb/typec.h>
#include <linux/wakelock.h>

#define CROS_EC_USB_POLLING_DELAY msecs_to_jiffies(1000)

/*
 * Timeout for a USB PD power swap execution
 * 1000 ms for tSwapRecovery : maximum time after Hard Reset to settle
 *  275 ms for tSrcTurnOn (VBUS going from 0V to 5V)
 *  650 ms for tSafe0V (VBUS going to 0V)
 *  500 ms of extra margin
 */
#define POWER_SWAP_TIMEOUT msecs_to_jiffies(2425)
/*
 * Timeout for USB PD data swap execution
 *   30 ms for tSenderResponse
 * 2x 1 ms for tReceive
 *   some margin for events and AP/EC communication
 */
#define DATA_SWAP_TIMEOUT msecs_to_jiffies(150)

struct extcon_cros_ec_config {
	enum typec_port_type type;
	struct typec_altmode *alt_modes;
};

struct cros_ec_extcon_info {
	struct device *dev;
	struct extcon_dev *edev;

	int port_id;

	struct cros_ec_device *ec;

	struct notifier_block notifier;
	struct wake_lock wakelock;
	bool wakelock_held;

	bool connected;

	wait_queue_head_t role_wait;

	struct extcon_cros_ec_config *config;

	struct typec_partner partner;
	struct typec_port *port;
	struct typec_connection con;
	struct typec_capability caps;

	int naltmodes;
	int nmodes;
	struct typec_altmode altmodes[16];
	struct typec_mode modes[32];
	bool altmodes_registered;
};

static inline struct
cros_ec_extcon_info *typec_cap_to_info(const struct typec_capability *cap)
{
	return container_of(cap, struct cros_ec_extcon_info, caps);
}

/* List of detectable cables */
enum {
	EXTCON_CABLE_USB = 0,
	EXTCON_CABLE_USB_HOST,

	EXTCON_CABLE_END,
};

static const unsigned int usb_type_c_cable[] = {
	EXTCON_USB,
	EXTCON_USB_HOST,
	EXTCON_NONE,
};

/**
 * cros_ec_pd_command() - Send a command to the EC.
 * @info: pointer to struct cros_ec_extcon_info
 * @command: EC command
 * @version: EC command version
 * @outdata: EC command output data
 * @outsize: Size of outdata
 * @indata: EC command input data
 * @insize: Size of indata
 *
 * Return: 0 on success, <0 on failure.
 */
static int cros_ec_pd_command(struct cros_ec_extcon_info *info,
			      unsigned int command,
			      unsigned int version,
			      void *outdata,
			      unsigned int outsize,
			      void *indata,
			      unsigned int insize)
{
	struct cros_ec_command *msg;
	int ret;

	msg = kzalloc(sizeof(*msg) + max(outsize, insize), GFP_KERNEL);

	msg->version = version;
	msg->command = command;
	msg->outsize = outsize;
	msg->insize = insize;

	if (outsize)
		memcpy(msg->data, outdata, outsize);

	ret = cros_ec_cmd_xfer_status(info->ec, msg);
	if (ret >= 0 && insize)
		memcpy(indata, msg->data, insize);

	kfree(msg);
	return ret;
}

/**
 * cros_ec_usb_get_power_type() - Get power type info about PD device
 * attached to given port.
 * @info: pointer to struct cros_ec_extcon_info
 *
 * Return: power type on success, <0 on failure.
 */
static int cros_ec_usb_get_power_type(struct cros_ec_extcon_info *info)
{
	struct ec_params_usb_pd_power_info req;
	struct ec_response_usb_pd_power_info resp;
	int ret;

	req.port = info->port_id;
	ret = cros_ec_pd_command(info, EC_CMD_USB_PD_POWER_INFO, 0,
				 &req, sizeof(req),
				 &resp, sizeof(resp));
	if (ret < 0)
		return ret;

	return resp.type;
}

/**
 * cros_ec_usb_get_role() - Get role info about possible PD device attached to a
 * given port.
 * @info: pointer to struct cros_ec_extcon_info
 *
 *
 * Return: role info on success, -ENOTCONN if no cable is connected, <0 on failure.
 */
static int cros_ec_usb_get_role(struct cros_ec_extcon_info *info)
{
	struct ec_params_usb_pd_control pd_control;
	struct ec_response_usb_pd_control_v1 resp;
	int ret;

	pd_control.port = info->port_id;
	pd_control.role = USB_PD_CTRL_ROLE_NO_CHANGE;
	pd_control.mux = USB_PD_CTRL_MUX_NO_CHANGE;
	pd_control.swap = USB_PD_CTRL_SWAP_NONE;
	ret = cros_ec_pd_command(info, EC_CMD_USB_PD_CONTROL, 1,
				 &pd_control, sizeof(pd_control),
				 &resp, sizeof(resp));
	if (ret < 0)
		return ret;

	if (!(resp.enabled & PD_CTRL_RESP_ENABLED_CONNECTED))
		return -ENOTCONN;

	return resp.role;
}

/**
 * cros_ec_pd_get_num_ports() - Get number of EC charge ports.
 * @info: pointer to struct cros_ec_extcon_info
 *
 * Return: number of ports on success, <0 on failure.
 */
static int cros_ec_pd_get_num_ports(struct cros_ec_extcon_info *info)
{
	struct ec_response_usb_pd_ports resp;
	int ret;

	ret = cros_ec_pd_command(info, EC_CMD_USB_PD_PORTS,
				 0, NULL, 0,
				 &resp, sizeof(resp));

	if (ret < 0)
		return ret;

	return resp.num_ports;
}

/**
 * cros_ec_pd_get_info - Get info about a PD device attached to the port.
 *
 * Returns 0 on success, <0 on failure.
 *
 * @info: pointer to struct cros_ec_extcon_info
 * @discovery_entry: Stores received PD device USB info, if device present
 */
static int
cros_ec_pd_get_info(struct cros_ec_extcon_info *info,
		    struct ec_params_usb_pd_discovery_entry *de)
{
	struct ec_params_usb_pd_info_request info_request;
	int ret;

	info_request.port = info->port_id;
	ret = cros_ec_pd_command(info, EC_CMD_USB_PD_DISCOVERY, 0,
				 &info_request, sizeof(info_request),
				 de, sizeof(*de));
	if (ret < 0)
		return ret;

	if (de->vid == 0)
		return -ENOENT;

	return 0;
}

/**
 * cros_ec_pd_get_amode - Get alternate mode information for a partner
 *			  on a given port.
 *
 * Returns 0 on success, <0 on failure.
 *
 * @info: pointer to struct cros_ec_extcon_info
 * @amode: Stores received PD device USB info, if device present
 */
static int
cros_ec_pd_get_amode(struct cros_ec_extcon_info *info, int index,
		     struct ec_params_usb_pd_get_mode_response *amode)
{
	struct ec_params_usb_pd_get_mode_request p;
	struct ec_params_usb_pd_get_mode_response r;
	int ret;

	p.port = info->port_id;
	p.svid_idx = index;

	ret = cros_ec_pd_command(info, EC_CMD_USB_PD_GET_AMODE, 0,
				 &p, sizeof(p), &r, sizeof(r));
	if (ret < 0)
		return ret;
	if (r.svid == 0)
		return -ENOENT;

	*amode = r;
	return 0;
}

static bool cros_ec_usb_power_type_is_wall_wart(unsigned int type,
						unsigned int role)
{
	switch (type) {
	/* FIXME : Guppy, Donnettes, and other chargers will be miscategorized
	 * because they identify with USB_CHG_TYPE_C, but we can't return true
	 * here from that code because that breaks Suzy-Q and other kinds of
	 * USB Type-C cables and peripherals.
	 */
	case USB_CHG_TYPE_PROPRIETARY:
	case USB_CHG_TYPE_BC12_DCP:
		return true;
	case USB_CHG_TYPE_PD:
		return !(role & PD_CTRL_RESP_ROLE_USB_COMM);
	case USB_CHG_TYPE_C:
	case USB_CHG_TYPE_BC12_CDP:
	case USB_CHG_TYPE_BC12_SDP:
	case USB_CHG_TYPE_OTHER:
	case USB_CHG_TYPE_VBUS:
	case USB_CHG_TYPE_UNKNOWN:
	case USB_CHG_TYPE_NONE:
	default:
		return false;
	}
}

static int extcon_cros_ec_register_altmodes(struct cros_ec_extcon_info *info)
{
	int ret = 0;

	if (!info->altmodes_registered && info->port) {
		struct ec_params_usb_pd_discovery_entry de;
		int i;

		ret = cros_ec_pd_get_info(info, &de);
		if (ret < 0)
			return ret;

		dev_info(info->dev, "Partner %04x:%04x type %d\n",
			 de.vid, de.pid, de.ptype);

		info->naltmodes = 0;
		info->nmodes = 0;
		memset(info->altmodes, 0, sizeof(info->altmodes));
		for (i = 0; i < ARRAY_SIZE(info->altmodes) - 1; i++) {
			struct ec_params_usb_pd_get_mode_response amode;
			int j;

			ret = cros_ec_pd_get_amode(info, i, &amode);
			if (ret < 0)
				break;

			info->altmodes[info->naltmodes].svid = amode.svid;
			info->altmodes[info->naltmodes].modes =
						&info->modes[info->nmodes];

			for (j = 0; j < ARRAY_SIZE(amode.vdo) &&
				    info->nmodes < ARRAY_SIZE(info->modes);
			     j++) {
				struct typec_mode *pmode;

				pmode = &info->modes[info->nmodes];
				if (amode.vdo[j] == 0)
					break;
				memset(pmode, 0, sizeof(*pmode));
				pmode->vdo = amode.vdo[j];
				pmode->index = j - 1;
				info->altmodes[info->naltmodes].n_modes++;
				info->nmodes++;
			}
			info->naltmodes++;
		}

		if (info->naltmodes) {
			ret = typec_register_altmodes(&info->partner.dev,
						      info->altmodes);
			if (!ret)
				info->altmodes_registered = true;
		}
	}
	return ret;
}

static int extcon_cros_ec_detect_cable(struct cros_ec_extcon_info *info)
{
	struct device *dev = info->dev;
	bool connected, state_change = false;
	enum typec_pwr_opmode pwr_opmode;
	enum typec_data_role dr;
	enum typec_role pr, vr;
	int power_type, role;

	power_type = cros_ec_usb_get_power_type(info);
	if (power_type < 0) {
		dev_err(dev, "failed getting power type err = %d\n",
			power_type);
		return power_type;
	}

	pwr_opmode = power_type == USB_CHG_TYPE_PD ? TYPEC_PWR_MODE_PD
						   : TYPEC_PWR_MODE_USB;

	role = cros_ec_usb_get_role(info);
	if (role < 0) {
		if (role != -ENOTCONN) {
			dev_err(dev, "failed getting role err = %d\n", role);
			return role;
		}
		connected = false;
		dev_info(dev, "disconnected\n");
	} else {
		connected = true;
		dr = (role & PD_CTRL_RESP_ROLE_DATA) ?
						TYPEC_HOST : TYPEC_DEVICE;
		pr = (role & PD_CTRL_RESP_ROLE_POWER) ?
						TYPEC_SOURCE : TYPEC_SINK;
		vr = (role & PD_CTRL_RESP_ROLE_VCONN) ?
						TYPEC_SOURCE : TYPEC_SINK;
		dev_info(dev, "connected role 0x%x opmode %d dr %d pr %d vr %d\n",
			 role, pwr_opmode, dr, pr, vr);
	}

	if (!connected && info->connected) {
		if (info->port) {
			if (info->altmodes_registered) {
				info->altmodes_registered = false;
				typec_unregister_altmodes(&info->partner.dev);
			}
			typec_disconnect(info->port);
		}
		state_change = true;
	} else if (connected && !info->connected) {
		memset(&info->partner, 0, sizeof(info->partner));
		info->con.vconn_role = vr;
		info->con.data_role = dr;
		info->con.pwr_role = pr;
		info->con.pwr_opmode = pwr_opmode;
		if (info->port)
			typec_connect(info->port, &info->con);
		state_change = true;
	} else if (connected) {
		if (vr != info->con.vconn_role) {
			info->con.vconn_role = vr;
			if (info->port)
				typec_set_vconn_role(info->port, vr);
			state_change = true;
		}
		if (dr != info->con.data_role) {
			info->con.data_role = dr;
			if (info->port)
				typec_set_data_role(info->port, dr);
			state_change = true;
		}
		if (pr != info->con.pwr_role) {
			info->con.pwr_role = pr;
			if (info->port)
				typec_set_pwr_role(info->port, pr);
			state_change = true;
		}
		if (pwr_opmode != info->con.pwr_opmode) {
			info->con.pwr_opmode = pwr_opmode;
			if (info->port)
				typec_set_pwr_opmode(info->port, pwr_opmode);
			state_change = true;
		}
	}
	info->connected = connected;

	if (connected)
		extcon_cros_ec_register_altmodes(info);

	if (state_change) {
		bool host_connected, device_connected;

		host_connected = connected && dr == TYPEC_HOST;
		device_connected = connected && dr == TYPEC_DEVICE &&
			!cros_ec_usb_power_type_is_wall_wart(power_type, role);

		/* Set a wakelock if device is connected, otherwise release */
		if (device_connected && !info->wakelock_held) {
			wake_lock(&info->wakelock);
			info->wakelock_held = true;
		} else if (!device_connected && info->wakelock_held) {
			wake_unlock(&info->wakelock);
			info->wakelock_held = false;
		}

		extcon_set_cable_state_(info->edev, EXTCON_USB_HOST,
					host_connected);
		extcon_set_cable_state_(info->edev, EXTCON_USB,
					device_connected);
		wake_up_all(&info->role_wait);
	}
	return 0;
}

static int extcon_cros_ec_event(struct notifier_block *nb,
				unsigned long event, void *_notify)
{
	struct cros_ec_extcon_info *info;

	info = container_of(nb, struct cros_ec_extcon_info, notifier);

#ifndef CONFIG_ACPI
	event = cros_ec_get_host_event(info->ec);
#endif
	if (event & EC_HOST_EVENT_MASK(EC_HOST_EVENT_PD_MCU)) {
		extcon_cros_ec_detect_cable(info);
		return NOTIFY_OK;
	}
	return NOTIFY_DONE;
}

static int extcon_cros_ec_swap_role(struct cros_ec_extcon_info *info,
				    u8 swap_cmd)
{
	struct ec_params_usb_pd_control pd_control;
	struct ec_response_usb_pd_control_v1 resp;
	int ret;

	pd_control.port = info->port_id;
	pd_control.role = USB_PD_CTRL_ROLE_NO_CHANGE;
	pd_control.mux = USB_PD_CTRL_MUX_NO_CHANGE;
	pd_control.swap = swap_cmd;

	ret = cros_ec_pd_command(info, EC_CMD_USB_PD_CONTROL, 1,
				 &pd_control, sizeof(pd_control),
				 &resp, sizeof(resp));
	if (ret < 0)
		return ret;

	return 0;
}

static int extcon_cros_ec_vconn_set(const struct typec_capability *cap,
				    enum typec_role role)
{
	struct cros_ec_extcon_info *info = typec_cap_to_info(cap);
	int ret = 0;

	if (role != info->con.vconn_role) {
		ret = extcon_cros_ec_swap_role(info, USB_PD_CTRL_SWAP_VCONN);

		/* wait for the swap to happen or timeout */
		ret = wait_event_timeout(info->role_wait,
					 role == info->con.vconn_role,
					 POWER_SWAP_TIMEOUT);
		if (ret == 0)
			ret = -ETIMEDOUT;
	}

	return ret;
}

static int extcon_cros_ec_dr_set(const struct typec_capability *cap,
				 enum typec_data_role data)
{
	struct cros_ec_extcon_info *info = typec_cap_to_info(cap);
	int ret = 0;

	if (data != info->con.data_role) {
		ret = extcon_cros_ec_swap_role(info, USB_PD_CTRL_SWAP_DATA);

		/* wait for the swap to happen or timeout */
		ret = wait_event_timeout(info->role_wait,
					 data == info->con.data_role,
					 DATA_SWAP_TIMEOUT);
		if (ret == 0)
			ret = -ETIMEDOUT;
	}

	return ret;
}

static int extcon_cros_ec_pr_set(const struct typec_capability *cap,
				 enum typec_role role)
{
	struct cros_ec_extcon_info *info = typec_cap_to_info(cap);
	int ret = 0;

	if (role != info->con.pwr_role) {
		ret = extcon_cros_ec_swap_role(info, USB_PD_CTRL_SWAP_POWER);

		/* wait for the swap to happen or timeout */
		ret = wait_event_timeout(info->role_wait,
					 role == info->con.pwr_role,
					 POWER_SWAP_TIMEOUT);
		if (ret == 0)
			ret = -ETIMEDOUT;
	}

	return ret;
}

static struct extcon_cros_ec_config chell_board_config = {
	.type = TYPEC_PORT_DRP,
};

static const struct dmi_system_id extcon_cros_ec_dmi_table[] = {
	{
		.ident = "Chell",
		.matches = {
			DMI_MATCH(DMI_SYS_VENDOR, "Hewlett-Packard"),
			DMI_MATCH(DMI_PRODUCT_NAME, "Chell"),
		},
		.driver_data = &chell_board_config,
	},
	{ }
};

static int extcon_cros_ec_parse_config(struct cros_ec_extcon_info *info)
{
	const struct dmi_system_id *id;

	id = dmi_first_match(extcon_cros_ec_dmi_table);
	if (!id || !id->driver_data)
		return -ENODEV;

	info->config = id->driver_data;

	return 0;
}

static int extcon_cros_ec_probe(struct platform_device *pdev)
{
	struct cros_ec_device *ec = dev_get_drvdata(pdev->dev.parent);
	struct cros_ec_extcon_info *info;
	struct device *dev = &pdev->dev;
	struct device_node *np = dev->of_node;
	int numports, ret;

	info = devm_kzalloc(dev, sizeof(*info), GFP_KERNEL);
	if (!info)
		return -ENOMEM;

	info->dev = dev;
	info->ec = ec;

	if (np) {
		u32 port;

		ret = of_property_read_u32(np, "google,usb-port-id", &port);
		if (ret < 0) {
			dev_err(dev, "Missing google,usb-port-id property\n");
			return ret;
		}
		info->port_id = port;
		info->config = &chell_board_config;	/* FIXME */
	} else {
		info->port_id = pdev->id;
		extcon_cros_ec_parse_config(info);
	}

	numports = cros_ec_pd_get_num_ports(info);
	if (numports < 0) {
		dev_err(dev, "failed getting number of ports! ret = %d\n",
			numports);
		return numports;
	}

	if (numports <= info->port_id) {
		dev_err(dev, "This system only supports %d ports (port ID = %d)\n",
			numports, info->port_id);
		return -ENODEV;
	}

	info->edev = devm_extcon_dev_allocate(dev, usb_type_c_cable);
	if (IS_ERR(info->edev)) {
		dev_err(dev, "failed to allocate extcon device\n");
		return -ENOMEM;
	}

	ret = devm_extcon_dev_register(dev, info->edev);
	if (ret < 0) {
		dev_err(dev, "failed to register extcon device\n");
		return ret;
	}

	info->connected = false;
	init_waitqueue_head(&info->role_wait);

	platform_set_drvdata(pdev, info);

	if (info->config) {
		info->caps.type = info->config->type;
		info->caps.usb_pd = 1;
		info->caps.dr_set = extcon_cros_ec_dr_set;
		info->caps.pr_set = extcon_cros_ec_pr_set;
		info->caps.vconn_set = extcon_cros_ec_vconn_set;
		info->caps.alt_modes = NULL;	/* XXX get from EC */

		info->con.partner = &info->partner;

		info->port = typec_register_port(dev, &info->caps);
		if (IS_ERR(info->port))
			return PTR_ERR(info->port);
	}

	/* Initialize wakelock to hold off suspend when USB is attached */
	wake_lock_init(&info->wakelock, WAKE_LOCK_SUSPEND,
		       dev_name(&pdev->dev));
	info->wakelock_held = false;

	/* Perform initial detection */
	ret = extcon_cros_ec_detect_cable(info);
	if (ret < 0) {
		dev_err(dev, "failed to detect initial cable state\n");
		return ret;
	}

	/* Get PD events from the EC */
	info->notifier.notifier_call = extcon_cros_ec_event;

#ifdef CONFIG_ACPI
	ret = blocking_notifier_chain_register(&cros_ec_pd_notifier,
					       &info->notifier);
#else
	ret = blocking_notifier_chain_register(&info->ec->event_notifier,
					       &info->notifier);
#endif
	if (ret < 0)
		dev_warn(dev, "failed to register notifier\n");

	return 0;
}

static int extcon_cros_ec_remove(struct platform_device *pdev)
{
	struct cros_ec_extcon_info *info = platform_get_drvdata(pdev);

	blocking_notifier_chain_unregister(&info->ec->event_notifier,
					   &info->notifier);

	if (info->port)
		typec_unregister_port(info->port);

	if (info->wakelock_held)
		wake_unlock(&info->wakelock);

	return 0;
}

#ifdef CONFIG_OF
static const struct of_device_id extcon_cros_ec_of_match[] = {
	{ .compatible = "google,extcon-cros-ec" },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, extcon_cros_ec_of_match);
#endif /* CONFIG_OF */

static struct platform_driver extcon_cros_ec_driver = {
	.driver = {
		.name  = "extcon-cros-ec",
		.of_match_table = of_match_ptr(extcon_cros_ec_of_match),
	},
	.remove  = extcon_cros_ec_remove,
	.probe   = extcon_cros_ec_probe,
};

module_platform_driver(extcon_cros_ec_driver);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("ChromeOS Embedded Controller extcon driver");
