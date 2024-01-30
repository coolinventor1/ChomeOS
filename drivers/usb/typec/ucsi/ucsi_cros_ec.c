// SPDX-License-Identifier: GPL-2.0
/*
 * UCSI driver for usermode implementations (for testing).
 *
 * Copyright 2024 Google LLC.
 * Author: Pavan Holla <pholla@google.com>
 */

#define DEBUG // TODO:
#include <linux/acpi.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_data/cros_ec_commands.h>
#include <linux/platform_data/cros_usbpd_notify.h>
#include <linux/platform_data/cros_ec_proto.h>
#include <linux/cdev.h>
#include <linux/container_of.h>
#include <linux/fs.h>
#include <linux/module.h>
#include <linux/mod_devicetable.h>
#include <linux/platform_device.h>
#include <linux/printk.h>
#include <linux/poll.h>
#include <linux/wait.h>

#include "ucsi.h"

#define DRV_NAME "ucsi-cros"

#define MAX_DATA_SIZE 256

struct ucsi_cros_data {
	struct device *dev;
	struct ucsi *ucsi;
	struct completion complete;
	unsigned long flags;

	struct work_struct work;

// Platform-specific data for the Chrome OS EC Type C controller. */
	struct cros_ec_device *ec;
	struct notifier_block nb;

	bool ucsi_cmd_supported;
	unsigned int pd_ctrl_ver;
};

static int ucsi_cros_read(struct ucsi *ucsi, unsigned int offset, void *val,
			     size_t val_len)
{
	struct ucsi_cros_data *udata = ucsi_get_drvdata(ucsi);
	struct ec_response_usb_pd_mux_info resp;
	struct ec_params_usb_pd_mux_info req = {
		.port = 0,
	};
	int ret = 0;
	// TODO: populate EC cmd
	ret = cros_ec_cmd(udata->ec, 0, EC_CMD_USB_PD_MUX_INFO,
			  &req, sizeof(req), &resp, sizeof(resp));
	if (ret < 0) {
		dev_warn(udata->dev, "Failed to send EC message");
		return ret;
	}
	memcpy(val, &resp, val_len);

	return ret;
}

static int ucsi_cros_async_write(struct ucsi *ucsi, unsigned int offset,
				    const void *val, size_t val_len)
{
	struct ucsi_cros_data *udata = ucsi_get_drvdata(ucsi);
	struct ec_response_usb_pd_mux_info resp;
	struct ec_params_usb_pd_mux_info req;
	int ret;

	if (val_len > MAX_DATA_SIZE) {
		pr_err("Can't write %d bytes. Too big.\n", (int)val_len);
		return -EINVAL;
	}

	ret = cros_ec_cmd(udata->ec, 0, EC_CMD_USB_PD_MUX_INFO,
			  &req, sizeof(req), &resp, sizeof(resp));
	if (ret < 0) {
		dev_warn(udata->dev, "Failed to send EC message");
		return ret;
	}

	return 0;
}

static int ucsi_cros_sync_write(struct ucsi *ucsi, unsigned int offset,
				   const void *val, size_t val_len)
{
	struct ucsi_cros_data *udata = ucsi_get_drvdata(ucsi);
	int ret;

	set_bit(COMMAND_PENDING, &udata->flags);

	ret = ucsi_cros_async_write(ucsi, offset, val, val_len);
	if (ret)
		goto out;

	if (!wait_for_completion_timeout(&udata->complete, 60 * HZ))
		ret = -ETIMEDOUT;

out:
	clear_bit(COMMAND_PENDING, &udata->flags);
	return ret;
}

struct ucsi_operations ucsi_cros_ops = {
	.read = ucsi_cros_read,
	.async_write = ucsi_cros_async_write,
	.sync_write = ucsi_cros_sync_write,
};

static int ucsi_cros_get_cmd_version(struct ucsi_cros_data *udata)
{
	struct ec_params_get_cmd_versions_v1 req_v1;
	struct ec_response_get_cmd_versions resp;
	int ret;

	/* We're interested in the PD control command version. */
	req_v1.cmd = EC_CMD_USB_PD_CONTROL;
	ret = cros_ec_cmd(udata->ec, 1, EC_CMD_GET_CMD_VERSIONS,
			  &req_v1, sizeof(req_v1), &resp, sizeof(resp));
	if (ret < 0)
		return ret;

	if (resp.version_mask & EC_VER_MASK(2))
		udata->pd_ctrl_ver = 2;
	else if (resp.version_mask & EC_VER_MASK(1))
		udata->pd_ctrl_ver = 1;
	else
		udata->pd_ctrl_ver = 0;

	dev_dbg(udata->dev, "PD Control has version mask 0x%02x\n",
		udata->pd_ctrl_ver & 0xff);

	return 0;
}

static void ucsi_cros_work(struct work_struct *work)
{
	struct ucsi_cros_data *udata= container_of(work, struct ucsi_cros_data, work);
	u32 cci;
	int ret;

	ret = ucsi_cros_read(udata->ucsi, UCSI_CCI, &cci, sizeof(cci));
	if (ret)
		return;

	if (UCSI_CCI_CONNECTOR(cci))
		ucsi_connector_change(udata->ucsi, UCSI_CCI_CONNECTOR(cci));

	if (test_bit(COMMAND_PENDING, &udata->flags) &&
	    cci & (UCSI_CCI_ACK_COMPLETE | UCSI_CCI_COMMAND_COMPLETE))
		complete(&udata->complete);
}

static int ucsi_cros_event(struct notifier_block *nb,
			       unsigned long host_event, void *_notify)
{
	struct ucsi_cros_data *udata= container_of(nb, struct ucsi_cros_data, nb);

	dev_dbg(udata->dev,"ucsi notification received");
	flush_work(&udata->work);
	schedule_work(&udata->work);

	return NOTIFY_OK;
}

#ifdef CONFIG_ACPI
static const struct acpi_device_id ucsi_cros_acpi_id[] = {
	{ "GOOG0014", 0 },
	{}
};
MODULE_DEVICE_TABLE(acpi, ucsi_cros_acpi_id);
#endif

#ifdef CONFIG_OF
static const struct of_device_id ucsi_cros_of_match[] = {
	{ .compatible = "google,cros-ec-ucsi", },
	{}
};
MODULE_DEVICE_TABLE(of, ucsi_cros_of_match);
#endif

static int ucsi_cros_probe(struct platform_device *pdev)
{
	struct cros_ec_dev *ec_dev = NULL;
	struct device *dev = &pdev->dev;
	struct ucsi_cros_data *udata;
	int ret;
	
	pr_info("ucsi_cros Compiled:00:09:");
	udata = devm_kzalloc(dev, sizeof(*udata), GFP_KERNEL);
	if (!udata)
		return -ENOMEM;

	udata->dev = dev;

	udata->ec = dev_get_drvdata(pdev->dev.parent);
	if (!udata->ec) {
		dev_err(dev, "couldn't find parent EC device\n");
		return -ENODEV;
	}

	platform_set_drvdata(pdev, udata);

	ret = ucsi_cros_get_cmd_version(udata);
	if (ret < 0) {
		dev_err(dev, "failed to get PD command version info\n");
		return ret;
	}

	ec_dev = dev_get_drvdata(&udata->ec->ec->dev);
	udata->ucsi_cmd_supported = !!cros_ec_check_features(ec_dev, EC_FEATURE_TYPEC_CMD);

	INIT_WORK(&udata->work, ucsi_cros_work);
	init_completion(&udata->complete);

	udata->ucsi = ucsi_create(udata->dev, &ucsi_cros_ops);
	if (IS_ERR(udata->ucsi))
		return PTR_ERR(udata->ucsi);

	ucsi_set_drvdata(udata->ucsi, udata);

	ret = ucsi_register(udata->ucsi);
	if (ret) {
		ucsi_destroy(udata->ucsi);
		udata->ucsi = NULL;
		return ret;
	}

	udata->nb.notifier_call = ucsi_cros_event;
	ret = cros_usbpd_register_notify(&udata->nb);
	return ret;
}

static int __maybe_unused ucsi_cros_unregister(struct device *dev) {
	struct ucsi_cros_data *udata= dev_get_drvdata(dev);
	if (udata->ucsi) {
		ucsi_unregister(udata->ucsi);
		ucsi_destroy(udata->ucsi);
		udata->ucsi = NULL;
	}
	return 0;
}

static int __maybe_unused ucsi_cros_suspend(struct device *dev)
{
	struct ucsi_cros_data *udata= dev_get_drvdata(dev);

	cancel_work_sync(&udata->work);

	return 0;
}

static int __maybe_unused ucsi_cros_resume(struct device *dev)
{
	struct ucsi_cros_data *udata= dev_get_drvdata(dev);

	return ucsi_resume(udata->ucsi);
}

static const struct dev_pm_ops ucsi_cros_pm_ops = {
	SET_SYSTEM_SLEEP_PM_OPS(ucsi_cros_suspend, ucsi_cros_resume)
};

static struct platform_driver ucsi_cros_driver = {
	.driver	= {
		.name = DRV_NAME,
		.acpi_match_table = ACPI_PTR(ucsi_cros_acpi_id),
		.of_match_table = of_match_ptr(ucsi_cros_of_match),
		.pm = &ucsi_cros_pm_ops,
	},
	.probe = ucsi_cros_probe,
};

module_platform_driver(ucsi_cros_driver);

MODULE_AUTHOR("Pavan Holla <pholla@google.com>");
MODULE_DESCRIPTION("UCSI ChromeOS EC Interface Driver");
MODULE_LICENSE("GPL v2");
