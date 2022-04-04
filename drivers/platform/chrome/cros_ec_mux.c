// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright 2022 Google LLC
 *
 * This driver provides the ability to configure Type C muxes and retimers which are controlled by
 * the Chrome OS EC.
 */

#include <linux/acpi.h>
#include <linux/module.h>
#include <linux/platform_data/cros_ec_commands.h>
#include <linux/platform_device.h>
#include <linux/usb/typec_mux.h>

#define DRV_NAME "cros-ec-mux"

/* Handles and other relevant data required for each port's mux/retimer. */
struct cros_ec_port {
	int port_num;
	struct typec_mux *mux;
	/* TODO(pmalani): Add handle for typec_retimer once you define it. */
};

/* Platform-specific data for the Chrome OS EC mux driver. */
struct cros_ec_mux_data {
	struct device *dev;
	struct cros_ec_device *ec;
	struct cros_ec_port *ports[EC_USB_PD_MAX_PORTS];
};

static int
cros_ec_mux_set(struct typec_mux *mux, struct typec_mux_state *state)
{
	return 0;
}

void cros_ec_mux_unregister_muxes(struct cros_ec_mux_data *mdata)
{
	int nports;
	int i;

	nports = device_get_child_node_count(mdata->dev);
	for (i = 0; i < nports; i++) {
		typec_mux_unregister(mdata->ports[i]->mux);
		/* TODO(pmalani): Unregister any retimers. */
	}
}

static int cros_ec_mux_register_muxes(struct cros_ec_mux_data *mdata)
{
	struct typec_mux_desc mux_desc = { };
	struct fwnode_handle *fwnode = NULL;
	struct cros_ec_port *port = NULL;
	struct device *dev = mdata->dev;
	int nports;
	int ret = 0;
	/* TODO(pmalani): Need to get the port number from ACPI. */
	int i = 0;

	nports = device_get_child_node_count(dev);
	if (nports == 0) {
		dev_err(dev, "No mux devices found.\n");
		return -ENODEV;
	}

	device_for_each_child_node(dev, fwnode) {
		fwnode = device_get_next_child_node(dev, fwnode);
		if (!fwnode)
			break;

		/*
		 * TODO(pmalani): Query the EC to find out the linked list of
		 * muxes and retimers.
		 */
		port = devm_kzalloc(dev, sizeof(*port), GFP_KERNEL);
		if (!port)
			return -ENOMEM;
		mdata->ports[i++] = port;

		mux_desc.fwnode = fwnode;
		mux_desc.drvdata = port;
		mux_desc.name = fwnode_get_name(fwnode);
		mux_desc.set = cros_ec_mux_set;
		port->mux = typec_mux_register(dev, &mux_desc);
		if (IS_ERR(port->mux)) {
			ret = PTR_ERR(port->mux);
			dev_err(dev, "Mux register failed\n");
			goto err_mux;
		}

		/* TODO(pmalani): This should become dev_db() */
		dev_info(dev, "PRASH: switch registered\n");

		/* TODO(pmalani): Register any retimers. */
	}

	return 0;
err_mux:
	cros_ec_mux_unregister_muxes(mdata);
	return ret;
}

static int cros_ec_mux_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct cros_ec_mux_data *mdata;

	mdata = devm_kzalloc(dev, sizeof(*mdata), GFP_KERNEL);
	if (!mdata)
		return -ENOMEM;

	mdata->dev = dev;
	mdata->ec = dev_get_drvdata(pdev->dev.parent);

	return cros_ec_mux_register_muxes(mdata);
}

#ifdef CONFIG_ACPI
static const struct acpi_device_id cros_ec_mux_acpi_id[] = {
	{ "GOOG001A", 0 },
	{}
};
MODULE_DEVICE_TABLE(acpi, cros_ec_mux_acpi_id);
#endif

static struct platform_driver cros_ec_mux_driver = {
	.driver	= {
		.name = DRV_NAME,
		.acpi_match_table = ACPI_PTR(cros_ec_mux_acpi_id),
	},
	.probe = cros_ec_mux_probe,
};

module_platform_driver(cros_ec_mux_driver);

MODULE_AUTHOR("Prashant Malani <pmalani@chromium.org>");
MODULE_DESCRIPTION("Chrome OS EC Type C Mux control");
MODULE_LICENSE("GPL");
