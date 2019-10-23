// SPDX-License-Identifier: GPL-2.0
/*
 * Driver for the Intel Integrated Type-C Sub System Mux
 *
 * Copyright (C) 2018-2020 Intel Corporation
 *
 * Based on drivers/extcon/extcon-usbc-cros-ec.c
 *
 * This driver uses Intel PMC (Power Management Controller) IPC (Inter
 * Processor Communication) to configure the required muxing for the
 * Intel TCSS (Type-C Sub System)
 */

#include <linux/extcon-provider.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/notifier.h>
#include <linux/of.h>
#include <linux/platform_data/cros_ec_commands.h>
#include <linux/platform_data/cros_ec_proto.h>
#include <linux/platform_device.h>
#include <linux/sched.h>
#include <linux/slab.h>
#include <linux/types.h>

#define PMC_IPC_USBC_CMD_ID			0xA7

/* Connection request/response */
#define PMC_IPC_CONN_REQ_RES			0x0
#define PMC_IPC_CONN_REQ_WRITE_SIZE_BYTE	2

/* Disconnection request/response */
#define PMC_IPC_DIS_REQ_RES			0x1
#define PMC_IPC_DIS_REQ_WRITE_SIZE_BYTE		2

/* Safe mode request/response */
#define PMC_IPC_SFMODE_REQ_RES			0x2
#define PMC_IPC_SFMODE_REQ_WRITE_SIZE_BYTE	1

/* Alternate mode request/response */
#define PMC_IPC_ALTMODE_REQ_RES			0x3
#define PMC_IPC_ALT_REQ_WRITE_SIZE_BYTE		8

/* Hot Plug Detect request/response */
#define PMC_IPC_HPD_REQ_RES			0x4
#define PMC_IPC_HPD_REQ_WRITE_SIZE_BYTE		2

/*
 * TCSS request in hierarchy order
 * 1. Connect
 * 2. Disconnect
 * 3. Safe
 * 4. Alternate
 * 5. Display HPD
 */
#define TO_REQ(id)		(1 << (id))

/* PMC IPC request fields */
#define PMC_IPC_CONN_REQ_UFP				BIT(4)
#define PMC_IPC_CONN_REQ_ORI				GENMASK(6, 5)
#define PMC_IPC_CONN_REQ_DBG_ACC			BIT(7)

#define PMC_IPC_ALTMODE_REQ_MODE_DP			BIT(4)
#define PMC_IPC_ALTMODE_REQ_MODE_TBT_USB4		BIT(5)

/* Mode data [7:0] */
#define PMC_IPC_ALTMODE_REQ_MODE_DATA_CONN		BIT(1)
#define PMC_IPC_ALTMODE_REQ_MODE_DATA_CABLE		BIT(2)
#define PMC_IPC_ALTMODE_REQ_MODE_DATA_UFP		BIT(3)
#define PMC_IPC_ALTMODE_REQ_MODE_DATA_ORI		GENMASK(5, 4)

/* Mode data [15:8] */
#define PMC_IPC_ALTMODE_REQ_MODE_HPD_HIGH		BIT(6)

/* Mode data [23:16] */
#define PMC_IPC_ALTMODE_REQ_MODE_TBT_TYPE		BIT(1)
#define PMC_IPC_ALTMODE_REQ_MODE_TBT_CABLE_TYPE		BIT(2)
#define PMC_IPC_ALTMODE_REQ_MODE_USB4_TBT_LINK_TR	BIT(4)
#define PMC_IPC_ALTMODE_REQ_MODE_USB4_CONN		BIT(7)

/* Mode data [23:16] */
#define PMC_IPC_ALTMODE_REQ_MODE_CABLE_SPEED_SHIFT	0x01

/* Mode data [31:24] */
#define PMC_IPC_ALTMODE_REQ_MODE_CABLE_GEN_SHIFT	0x04

/* Display HPD Request [15:8] */
#define PMC_IPC_DP_HPD_REQ_LVL				BIT(4)
#define PMC_IPC_DP_HPD_REQ_IRQ				BIT(5)

/* PMC IPC response fields */
#define PMC_IPC_CONN_RES_REQ_MASK			GENMASK(3, 0)
#define PMC_IPC_CONN_RES_USB3_PORT_MASK			GENMASK(7, 4)
#define PMC_IPC_CONN_RES_USB3_PORT_SHIFT		0x04
#define PMC_IPC_CONN_RES_USB2_PORT_MASK			GENMASK(11, 8)
#define PMC_IPC_CONN_RES_USB2_PORT_SHIFT		0x08

#define PMC_IPC_CONN_DIS_RES_STATUS_MASK		GENMASK(17, 16)
#define PMC_IPC_SAFE_ALT_HPD_RES_STATUS_MASK		GENMASK(9, 8)

/*
 * TBT Cable Speed Support
 * 0x03: 10Gb/s and 20Gb/s only
 */
#define USBC_CABLE_USB32_GEN2	0x03

/* Connection states */
enum pmc_ipc_conn_mode {
	PMC_IPC_DISCONNECT_MODE = 0,
	PMC_IPC_USB_MODE,
	PMC_IPC_ALT_MODE,
	PMC_IPC_SAFE_MODE,
	PMC_IPC_TOTAL_MODES,
};

/* TCSS Multiplexing data for a Type-C port */
struct tcss_mux {
	bool dp;
	bool usb;
	bool ufp;
	bool polarity;
	bool hpd_lvl;
	bool hpd_irq;
	bool dbg_acc;
	bool cable;
	bool tbt;
	bool usb4;
	bool tbt_type;
	bool tbt_cable_type;
	bool tbt_usb4_link;

	u8 dp_mode;
	u8 tbt_usb4_cable_gen;
	u8 tbt_usb4_cable_speed;
};

/* Per Type-C Port data */
struct cros_ec_tcss_data {
	enum pmc_ipc_conn_mode conn_mode;
	u8 usb3_port;
	u8 usb2_port;
	struct tcss_mux mux_info;
};

/* Driver specific structure that holds info on all its dependencies */
struct cros_ec_tcss_info {
	u8 num_ports;
	struct work_struct tcss_work;
	struct notifier_block notifier;
	struct device *dev;
	struct cros_ec_device *ec;
	struct cros_ec_tcss_data *tcss;
};

static const u8 tcss_requests[] = {
	TO_REQ(PMC_IPC_DIS_REQ_RES),
	TO_REQ(PMC_IPC_CONN_REQ_RES),
	TO_REQ(PMC_IPC_SFMODE_REQ_RES),
	TO_REQ(PMC_IPC_ALTMODE_REQ_RES),
	TO_REQ(PMC_IPC_HPD_REQ_RES),
};

/*
 * This look up table retrieves the request given previous mode and
 * the next mode.
 * [Previous mode] [next mode]
 */
static const u8 tcss_mode_states[][PMC_IPC_TOTAL_MODES] = {
	/* From Disconnect mode -> USB mode */
	{ 0, TO_REQ(PMC_IPC_CONN_REQ_RES), 0, 0, },

	/* From USB mode -> Disconnect mode
	 *               -> Alternate mode
	 *               -> Safe mode
	 */
	{ TO_REQ(PMC_IPC_DIS_REQ_RES), 0, TO_REQ(PMC_IPC_SFMODE_REQ_RES),
	  TO_REQ(PMC_IPC_SFMODE_REQ_RES), },

	/*
	 * From Alternate mode -> Disconnect mode
	 *                     -> Alternate mode with HPD
	 *                     -> Alternate mode without HPD
	 */
	{ TO_REQ(PMC_IPC_DIS_REQ_RES), 0, TO_REQ(PMC_IPC_ALTMODE_REQ_RES), 0, },

	/* From Safe mode -> Disconnect mode -> Alternate mode */
	{ TO_REQ(PMC_IPC_DIS_REQ_RES), 0, TO_REQ(PMC_IPC_ALTMODE_REQ_RES), 0, },

};

static int cros_ec_tcss_remove(struct platform_device *pdev)
{
	return 0;
}

static int cros_ec_tcss_probe(struct platform_device *pdev)
{
	struct cros_ec_device *ec = dev_get_drvdata(pdev->dev.parent);
	struct device *dev = &pdev->dev;
	struct cros_ec_tcss_info *info;

	info = devm_kzalloc(dev, sizeof(*info), GFP_KERNEL);
	if (!info)
		return -ENOMEM;

	info->ec = ec;
	info->dev = dev;

	info->tcss = devm_kzalloc(dev, sizeof(*info->tcss) * info->num_ports,
				  GFP_KERNEL);
	if (!info->tcss)
		return -ENOMEM;

	platform_set_drvdata(pdev, info);

	return 0;

}

#ifdef CONFIG_PM_SLEEP
static int cros_ec_tcss_suspend(struct device *dev)
{
	return 0;
}

static int cros_ec_tcss_resume(struct device *dev)
{
	return 0;
}

static const struct dev_pm_ops tcss_cros_ec_dev_pm_ops = {
	SET_SYSTEM_SLEEP_PM_OPS(cros_ec_tcss_suspend, cros_ec_tcss_resume)
};

#define DEV_PM_OPS	(&tcss_cros_ec_dev_pm_ops)
#else
#define DEV_PM_OPS	NULL
#endif /* CONFIG_PM_SLEEP */

static const struct of_device_id cros_ec_tcss_of_match[] = {
	{.compatible = "google,extcon-tcss-cros-ec"},
	{ /* sentinel */ }
};

MODULE_DEVICE_TABLE(of, cros_ec_tcss_of_match);

static struct platform_driver tcss_cros_ec_driver = {
	.driver = {
		   .name = "extcon-tcss-cros-ec",
		   .of_match_table = cros_ec_tcss_of_match,
		   .pm = DEV_PM_OPS,
	},
	.remove = cros_ec_tcss_remove,
	.probe = cros_ec_tcss_probe,
};

module_platform_driver(tcss_cros_ec_driver);

MODULE_DESCRIPTION("ChromeOS Embedded Controller Intel TCSS driver");
MODULE_AUTHOR("Vijay P Hiremath <vijay.p.hiremath@intel.com>");
MODULE_AUTHOR("Divya Sasidharan <divya.s.sasidharan@intel.com>");
MODULE_AUTHOR("Utkarsh Patel <utkarsh.h.patel@intel.com>");
MODULE_LICENSE("GPL v2");
