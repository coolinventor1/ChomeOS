/*
 * cros_ec_pd_eth_link - Chrome OS EC Power Delivery Device Ethernet Link
 * Status Driver
 *
 * Copyright (C) 2016 Google, Inc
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
 * This driver communicates with a Chrome OS PD device and detects link
 * status of its Ethernet interfaces.
 */

#include <linux/delay.h>
#include <linux/etherdevice.h>
#include <linux/firmware.h>
#include <linux/kernel.h>
#include <linux/kobject.h>
#include <linux/mfd/cros_ec.h>
#include <linux/module.h>
#include <linux/netdevice.h>
#include <linux/of.h>
#include <linux/platform_device.h>

struct cros_ec_pd_eth_link_data {
  struct device *dev;
  struct net_device *net_dev;

  struct delayed_work work;
  struct workqueue_struct *workqueue;
  struct notifier_block notifier;

  uint32_t prev_link_status;

  int is_suspending;

  u32 msg_enable;
};

/* Store our PD device pointer so we can send related commands. */
static struct cros_ec_dev *pd_ec;

/**
 * cros_ec_pd_command - Send a command to the EC. Returns 0 on success,
 * <0 on failure.
 *
 * @dev: PD device
 * @pd_dev: EC PD device
 * @command: EC command
 * @outdata: EC command output data
 * @outsize: Size of outdata
 * @indata: EC command input data
 * @insize: Size of indata
 */
static int cros_ec_pd_command(struct device *dev,
			      struct cros_ec_dev *pd_dev,
			      int command,
			      uint8_t *outdata,
			      int outsize,
			      uint8_t *indata,
			      int insize)
{
	struct cros_ec_command msg = {0};
	int ret;

	if (!pd_dev) {
		dev_err(dev, "No ec_dev device\n");
		return -1;
	}

	msg.command = pd_dev->cmd_offset + command;
	msg.outdata = outdata;
	msg.outsize = outsize;
	msg.indata = indata;
	msg.insize = insize;

	ret = cros_ec_cmd_xfer_status(pd_dev->ec_dev, &msg);
	return ret >= 0 ? EC_RES_SUCCESS : ret;
}

/**
 * cros_ec_pd_get_status - Get info about a possible PD device attached to a
 * given port. Returns 0 on success, <0 on failure.
 *
 * @dev: PD device
 * @pd_dev: EC PD device
 * @port: Port # on device
 * @hash_entry: Stores received PD device RW FW info, on success
 * @discovery_entry: Stores received PD device USB info, if device present
 */
static int cros_ec_pd_get_status(struct device *dev,
				 struct cros_ec_dev *pd_dev,
				 int port,
				 struct ec_params_usb_pd_rw_hash_entry
					*hash_entry,
				 struct ec_params_usb_pd_discovery_entry
					*discovery_entry)
{
	struct ec_params_usb_pd_info_request info_request;
	int ret;

	info_request.port = port;
	ret = cros_ec_pd_command(dev, pd_dev, EC_CMD_USB_PD_DEV_INFO,
				 (uint8_t *)&info_request, sizeof(info_request),
				 (uint8_t *)hash_entry, sizeof(*hash_entry));
	/* Skip getting USB discovery data if no device present on port */
	if (ret < 0)
		return ret;

	return cros_ec_pd_command(dev, pd_dev, EC_CMD_USB_PD_DISCOVERY,
				  (uint8_t *)&info_request,
				  sizeof(info_request),
				  (uint8_t *)discovery_entry,
				  sizeof(*discovery_entry));
}

/**
 * cros_ec_pd_get_host_event_status - Get host event status and return.  If
 * failure return 0.
 *
 * @dev: PD device
 * @pd_dev: EC PD device
 */
static uint32_t cros_ec_pd_get_host_event_status(struct device *dev,
						 struct cros_ec_dev *pd_dev)
{
	int ret;
	struct ec_response_host_event_status host_event_status;

	/* Check for host events on EC. */
	ret = cros_ec_pd_command(dev, pd_dev, EC_CMD_PD_HOST_EVENT_STATUS,
				 NULL, 0,
				 (uint8_t *)&host_event_status,
				 sizeof(host_event_status));
	if (ret) {
		dev_err(dev, "Can't get host event status (err: %d)\n", ret);
		return 0;
	}
	dev_dbg(dev, "Got host event status %x\n", host_event_status.status);
	return host_event_status.status;
}

/**
 * cros_ec_pd_check_eth_link - Probe the status of attached PD devices and
 * check the link status of Ethernet interfaces.
 *
 * @work: Delayed work pointer
 */
static void cros_ec_pd_check_eth_link(struct work_struct *work)
{
	struct cros_ec_pd_eth_link_data *drv_data =
		container_of(to_delayed_work(work),
		struct cros_ec_pd_eth_link_data, work);
	struct device *dev = drv_data->dev;
	int ret;
	uint32_t pd_status;
  uint32_t pd_link_status, changed_link_status;

	if (!pd_ec) {
		dev_err(dev, "No pd_ec device found\n");
		return;
	}

	pd_status = cros_ec_pd_get_host_event_status(dev, pd_ec);
  if (pd_status & PD_EVENT_ACC_ETH_LINK) {
    ret = cros_ec_pd_command(dev, pd_ec, EC_CMD_PD_ETH_LINK_STATUS,
        NULL, 0,
        (uint8_t *)&pd_link_status,
        sizeof(pd_link_status));
    if (ret) {
      dev_err(dev, "Can't get Ethernet link status (err: %d)\n", ret);
      return;
    }

    changed_link_status = pd_link_status ^ drv_data->prev_link_status;
    drv_data->prev_link_status = pd_link_status;
  }
}

/**
 * cros_ec_pd_notify - Called upon receiving a PD MCU event. Queue a delayed
 * task to check whether there is a PD device Ethernet interface link change.
 */
static void cros_ec_pd_notify(struct device *dev, u32 event)
{
	struct cros_ec_pd_eth_link_data *drv_data =
		(struct cros_ec_pd_eth_link_data *)
		dev_get_drvdata(dev);

	if (drv_data)
		queue_delayed_work(drv_data->workqueue, &drv_data->work, 0);
	else
		dev_warn(dev, "PD notification skipped due to missing drv_data\n");
}

static netdev_tx_t cros_ec_pd_start_xmit(struct sk_buff *skb,
    struct net_device *netdev)
{
  return NETDEV_TX_OK;
}

static u32 cros_ec_pd_get_link(struct net_device *net_dev)
{
  struct cros_ec_pd_eth_link_data *drv_data = netdev_priv(net_dev);
  return drv_data->prev_link_status & BIT(0);
}

static const struct net_device_ops cros_ec_pd_netdev_ops = {
  .ndo_start_xmit		= cros_ec_pd_start_xmit,
};

static const struct ethtool_ops cros_ec_pd_ethtool_ops = {
  .get_link		= cros_ec_pd_get_link,
};

static int cros_ec_pd_add(struct device *dev)
{
  struct net_device *net_dev;
	struct cros_ec_pd_eth_link_data *drv_data;
	int ret;

  net_dev = alloc_etherdev (sizeof (*drv_data));
	if (net_dev == NULL) {
		ret = -ENOMEM;
		goto fail;
	}

  SET_NETDEV_DEV(net_dev, dev);
  drv_data = netdev_priv(net_dev);

  drv_data->net_dev = net_dev;
	drv_data->dev = dev;
	INIT_DELAYED_WORK(&drv_data->work, cros_ec_pd_check_eth_link);
	drv_data->workqueue =
		create_singlethread_workqueue("cros_ec_pd_eth_link");
	dev_set_drvdata(dev, drv_data);

  drv_data->msg_enable = 0x7FFF;

  strcpy(net_dev->name, "pd-eth%d");
  net_dev->netdev_ops = &cros_ec_pd_netdev_ops;
  net_dev->ethtool_ops = &cros_ec_pd_ethtool_ops;

  printk("register net device\n");
  ret = register_netdev(net_dev);
  printk("register net device (%d)\n", ret);
  if (ret != 0) {
    netif_err(drv_data, probe, net_dev, "couldn't register the device\n");
    goto fail;
  }

	queue_delayed_work(drv_data->workqueue, &drv_data->work,
		msecs_to_jiffies(200));
	return 0;

fail:
	if (net_dev)
    free_netdev(net_dev);
	return ret;
}

static int cros_ec_pd_resume(struct device *dev)
{
	struct cros_ec_pd_eth_link_data *drv_data =
		(struct cros_ec_pd_eth_link_data *)dev_get_drvdata(dev);

	if (drv_data) {
		queue_delayed_work(drv_data->workqueue, &drv_data->work, 0);
	}
	return 0;
}

static int cros_ec_pd_remove(struct device *dev)
{
	struct cros_ec_pd_eth_link_data *drv_data =
		(struct cros_ec_pd_eth_link_data *)
		dev_get_drvdata(dev);

	if (drv_data) {
		drv_data->is_suspending = 1;
		cancel_delayed_work_sync(&drv_data->work);
	}
	return 0;
}

static int cros_ec_pd_suspend(struct device *dev)
{
	struct cros_ec_pd_eth_link_data *drv_data =
		(struct cros_ec_pd_eth_link_data *)dev_get_drvdata(dev);

	if (drv_data) {
		drv_data->is_suspending = 1;
		cancel_delayed_work_sync(&drv_data->work);
	}
	return 0;
}

static umode_t cros_ec_pd_attrs_are_visible(struct kobject *kobj,
					    struct attribute *a, int n)
{
	struct device *dev = container_of(kobj, struct device, kobj);
	struct cros_ec_dev *ec = container_of(dev, struct cros_ec_dev,
					      class_dev);
	struct ec_params_usb_pd_rw_hash_entry hash_entry;
	struct ec_params_usb_pd_discovery_entry discovery_entry;

	/* Check if a PD MCU is present */
	if (cros_ec_pd_get_status(dev,
				  ec,
				  0,
				  &hash_entry,
				  &discovery_entry) == EC_RES_SUCCESS) {
		/*
		 * Save our ec pointer so we can conduct transactions.
		 * TODO(shawnn): Find a better way to access the ec pointer.
		 */
		if (!pd_ec)
			pd_ec = ec;
		return a->mode;
	}

	return 0;
}

static DEVICE_ATTR(null, S_IRUGO, NULL, NULL);

static struct attribute *__pd_attrs[] = {
  &dev_attr_null.attr,
  NULL,
};

struct attribute_group cros_ec_pd_eth_link_attr_group = {
	.name = "pd_eth_link",
  .attrs = __pd_attrs,
	.is_visible = cros_ec_pd_attrs_are_visible,
};

static SIMPLE_DEV_PM_OPS(cros_ec_pd_pm,
	cros_ec_pd_suspend, cros_ec_pd_resume);

static int _ec_pd_notify(struct notifier_block *nb,
	unsigned long queued_during_suspend, void *_notify)
{
	struct cros_ec_pd_eth_link_data *drv_data;
	struct device *dev;
	struct cros_ec_device *ec;
	u32 host_event;

	drv_data = container_of(nb, struct cros_ec_pd_eth_link_data, notifier);
	dev = drv_data->dev;
	ec = dev_get_drvdata(dev->parent);

	host_event = cros_ec_get_host_event(ec);
	if (host_event & EC_HOST_EVENT_MASK(EC_HOST_EVENT_PD_MCU)) {
		cros_ec_pd_notify(dev, host_event);
		return NOTIFY_OK;
	} else {
		return NOTIFY_DONE;
	}
}

static int plat_cros_ec_pd_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct cros_ec_device *ec = dev_get_drvdata(dev->parent);
	struct cros_ec_pd_eth_link_data *drv_data;
	int ret;

	ret = cros_ec_pd_add(dev);
	if (ret < 0)
		return ret;

	drv_data = (struct cros_ec_pd_eth_link_data *)dev_get_drvdata(dev);
	/* Get PD events from the EC */
	drv_data->notifier.notifier_call = _ec_pd_notify;
	ret = blocking_notifier_chain_register(&ec->event_notifier,
					       &drv_data->notifier);
	if (ret < 0)
		dev_warn(dev, "failed to register notifier\n");

	return 0;
}

static int plat_cros_ec_pd_remove(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct cros_ec_device *ec = dev_get_drvdata(dev->parent);
	struct cros_ec_pd_eth_link_data *drv_data =
		(struct cros_ec_pd_eth_link_data *)dev_get_drvdata(dev);

	blocking_notifier_chain_unregister(&ec->event_notifier,
					   &drv_data->notifier);

	return cros_ec_pd_remove(dev);
}

static const struct of_device_id cros_ec_pd_of_match[] = {
	{ .compatible = "google,cros-ec-pd-eth-link" },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, cros_ec_pd_of_match);

static struct platform_driver cros_ec_pd_driver = {
	.driver = {
		.name  = "cros-ec-pd-eth-link",
		.of_match_table = of_match_ptr(cros_ec_pd_of_match),
		.pm = &cros_ec_pd_pm,
	},
	.remove  = plat_cros_ec_pd_remove,
	.probe   = plat_cros_ec_pd_probe,
};

module_platform_driver(cros_ec_pd_driver);

MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("ChromeOS power device Ethernet link status driver");
