// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright 2022 Google LLC
 *
 * This driver provides the ability to configure Type C muxes and retimers which are controlled by
 * the Chrome OS EC.
 */

#include <linux/acpi.h>
#include <linux/delay.h>
#include <linux/jiffies.h>
#include <linux/module.h>
#include <linux/platform_data/cros_ec_commands.h>
#include <linux/platform_data/cros_ec_proto.h>
#include <linux/platform_device.h>
#include <linux/usb/typec_altmode.h>
#include <linux/usb/typec_dp.h>
#include <linux/usb/typec_mux.h>
#include <linux/usb/typec_retimer.h>

#define DRV_NAME "cros-typec-mux"

/* Handles and other relevant data required for each port's mux/retimer. */
struct cros_typec_port {
	int port_num;
	struct typec_mux *mux;
	struct typec_retimer *retimer;
	struct cros_typec_mux_data *mdata;
};

/* Driver-specific data. */
struct cros_typec_mux_data {
	struct device *dev;
	struct cros_ec_device *ec;
	struct cros_typec_port *ports[EC_USB_PD_MAX_PORTS];
};

static int cros_typec_cmd_mux_set(struct cros_typec_mux_data *mdata, int port_num, u8 index,
				  u8 state)
{
	struct typec_usb_mux_set params = {
		.mux_index = index,
		.mux_flags = state,
	};

	struct ec_params_typec_control req = {
		.port = port_num,
		.command = TYPEC_CONTROL_COMMAND_USB_MUX_SET,
		.mux_params = params,
	};

	return cros_ec_command(mdata->ec, 0, EC_CMD_TYPEC_CONTROL, &req,
			       sizeof(req), NULL, 0);
}

static int cros_typec_get_mux_state(unsigned long mode, struct typec_altmode *alt)
{
	int ret = -EOPNOTSUPP;

	if (mode == TYPEC_STATE_SAFE)
		ret = USB_PD_MUX_SAFE_MODE;
	else if (mode == TYPEC_STATE_USB)
		ret = USB_PD_MUX_USB_ENABLED;
	else if (alt && alt->svid == USB_TYPEC_DP_SID)
		ret = USB_PD_MUX_DP_ENABLED;

	return ret;
}

static int cros_typec_send_clear_event(struct cros_typec_mux_data *mdata, int port_num,
				       u32 events_mask)
{
	struct ec_params_typec_control req = {
		.port = port_num,
		.command = TYPEC_CONTROL_COMMAND_CLEAR_EVENTS,
		.clear_events_mask = events_mask,
	};

	return cros_ec_command(mdata->ec, 0, EC_CMD_TYPEC_CONTROL, &req,
			       sizeof(req), NULL, 0);
}

bool cros_typec_check_event(struct cros_typec_mux_data *mdata, int port_num, u32 mask)
{
	struct ec_response_typec_status resp;
	struct ec_params_typec_status req = {
		.port = port_num,
	};
	int ret;

	ret = cros_ec_command(mdata->ec, 0, EC_CMD_TYPEC_STATUS, &req, sizeof(req),
			      &resp, sizeof(resp));
	if (ret < 0) {
		dev_warn(mdata->dev, "EC_CMD_TYPEC_STATUS failed for port: %d\n", port_num);
		return false;
	}

	if (resp.events & mask)
		return true;

	return false;
}

/*
 * The Chrome EC treats both mode-switches and retimers as "muxes" for the purposes of the
 * host command API. This common function configures and verifies the retimer/mode-switch
 * according to the provided setting.
 */
static int cros_typec_configure_mux(struct cros_typec_mux_data *mdata, int port_num, int index,
				    unsigned long mode, struct typec_altmode *alt)
{
	unsigned long end;
	u32 event_mask;
	u8 mux_state;
	int ret;

	ret = cros_typec_get_mux_state(mode, alt);
	if (ret < 0)
		return ret;
	mux_state = (u8)ret;

	/* Clear any old mux set done event. */
	if (index == 0)
		event_mask = PD_STATUS_EVENT_MUX_0_SET_DONE;
	else
		event_mask = PD_STATUS_EVENT_MUX_1_SET_DONE;
	ret = cros_typec_send_clear_event(mdata, port_num, event_mask);
	if (ret < 0)
		return ret;

	/* Send the event */
	ret = cros_typec_cmd_mux_set(mdata, port_num, index, mux_state);
	if (ret < 0)
		return ret;

	/* Check for the mux set done event. */
	end = jiffies + msecs_to_jiffies(200);
	do {
		if (cros_typec_check_event(mdata, port_num, event_mask))
			return 0;

		usleep_range(50, 100);
	} while (time_before(jiffies, end));

	dev_err(mdata->dev, "Timed out waiting for mux set done from EC.\n");

	return -ETIMEDOUT;
}

static int
cros_typec_mux_set(struct typec_mux *mux, struct typec_mux_state *state)
{
	struct cros_typec_port *port = typec_mux_get_drvdata(mux);
	struct cros_typec_mux_data *mdata = port->mdata;

	/* TODO(pmalani): Get the actual mode-switch index, don't assume it is 0. */
	return cros_typec_configure_mux(mdata, port->port_num, 0, state->mode, state->alt);
}

static int
cros_typec_retimer_set(struct typec_retimer *retimer, struct typec_retimer_state *state)
{
	struct cros_typec_port *port = typec_retimer_get_drvdata(retimer);
	struct cros_typec_mux_data *mdata = port->mdata;

	/* TODO(pmalani): Get the actual retimer index, don't assume it is 1. */
	return cros_typec_configure_mux(mdata, port->port_num, 1, state->mode, state->alt);
}

void cros_typec_unregister_switches(struct cros_typec_mux_data *mdata)
{
	int i;

	for (i = 0; i < EC_USB_PD_MAX_PORTS; i++) {
		if (!mdata->ports[i])
			continue;
		typec_mux_unregister(mdata->ports[i]->mux);
		typec_retimer_unregister(mdata->ports[i]->retimer);
	}
}

static int cros_typec_register_muxes(struct cros_typec_mux_data *mdata)
{
	struct typec_retimer_desc rt_desc = { };
	struct typec_mux_desc mux_desc = { };
	struct cros_typec_port *port = NULL;
	struct device *dev = mdata->dev;
	struct fwnode_handle *fwnode;
	struct acpi_device *adev;
	unsigned long long index;
	int ret = 0;
	int nports;

	nports = device_get_child_node_count(dev);
	if (nports == 0) {
		dev_err(dev, "No mux devices found.\n");
		return -ENODEV;
	}

	device_for_each_child_node(dev, fwnode) {
		/*
		 * TODO(pmalani): Query the EC to find out the linked list of
		 * muxes and retimers.
		 */
		port = devm_kzalloc(dev, sizeof(*port), GFP_KERNEL);
		if (!port) {
			ret = -ENOMEM;
			goto err_mux;
		}

		adev = to_acpi_device_node(fwnode);
		if (!adev) {
			dev_err(fwnode->dev, "Couldn't get ACPI device handle\n");
			ret = -ENODEV;
			goto err_mux;
		}

		ret = acpi_evaluate_integer(adev->handle, "_ADR", NULL, &index);
		if (ACPI_FAILURE(ret)) {
			dev_err(fwnode->dev, "_ADR wasn't evaluated\n");
			ret = -ENODATA;
			goto err_mux;
		}

		if (index < 0 || index >= EC_USB_PD_MAX_PORTS) {
			dev_err(fwnode->dev, "Invalid port index number: %llu", index);
			ret = -EINVAL;
			goto err_mux;
		}
		port->mdata = mdata;
		port->port_num = index;
		mdata->ports[index] = port;

		/* TODO(pmalani): Get the index of the retimer and mux. */

		mux_desc.fwnode = fwnode;
		mux_desc.drvdata = port;
		mux_desc.name = fwnode_get_name(fwnode);
		mux_desc.set = cros_typec_mux_set;
		port->mux = typec_mux_register(dev, &mux_desc);
		if (IS_ERR(port->mux)) {
			ret = PTR_ERR(port->mux);
			dev_err(dev, "Mux register failed\n");
			goto err_mux;
		}

		dev_info(dev, "Mux registered for index %llu\n", index);

		rt_desc.fwnode = fwnode;
		rt_desc.drvdata = port;
		rt_desc.name = fwnode_get_name(fwnode);
		rt_desc.set = cros_typec_retimer_set;
		port->retimer = typec_retimer_register(dev, &rt_desc);
		if (IS_ERR(port->retimer)) {
			ret = PTR_ERR(port->retimer);
			dev_err(dev, "Retimer register failed\n");
			goto err_mux;
		}

		dev_info(dev, "Retimer registered for index %llu\n", index);
	}

	return 0;
err_mux:
	cros_typec_unregister_switches(mdata);
	return ret;
}

static int cros_typec_mux_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct cros_typec_mux_data *mdata;

	mdata = devm_kzalloc(dev, sizeof(*mdata), GFP_KERNEL);
	if (!mdata)
		return -ENOMEM;

	mdata->dev = dev;
	mdata->ec = dev_get_drvdata(pdev->dev.parent);

	return cros_typec_register_muxes(mdata);
}

#ifdef CONFIG_ACPI
static const struct acpi_device_id cros_typec_mux_acpi_id[] = {
	{ "GOOG001A", 0 },
	{}
};
MODULE_DEVICE_TABLE(acpi, cros_typec_mux_acpi_id);
#endif

static struct platform_driver cros_typec_mux_driver = {
	.driver	= {
		.name = DRV_NAME,
		.acpi_match_table = ACPI_PTR(cros_typec_mux_acpi_id),
	},
	.probe = cros_typec_mux_probe,
};

module_platform_driver(cros_typec_mux_driver);

MODULE_AUTHOR("Prashant Malani <pmalani@chromium.org>");
MODULE_DESCRIPTION("Chrome OS EC Type C Mux control");
MODULE_LICENSE("GPL");
