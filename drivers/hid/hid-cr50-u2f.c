/*
 * Copyright 2017 Google Inc.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation, version 2 of the
 * License.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

/*
 * HID emulation for cr50 integrated U2F feature.
 */

#include <linux/hid.h>
#include <linux/of.h>
#include <linux/workqueue.h>
#include "hid-ids.h"
#include "../char/tpm/tpm.h"

/* Command code for Cr50 vendor-specific extensions (vendor bit set). */
#define TPM2_CC_VENDOR_CR50 (BIT(29) | 0)

/* Subcommand code for Cr50 vendor command. */
#define CR50_CC_U2FHID_REPORT 25

#define CR50_COMMAND_HEADER(sub_cc, len) \
{ \
	.common = { \
		.tag = cpu_to_be16(TPM2_ST_NO_SESSIONS), \
		.ordinal = cpu_to_be32(TPM2_CC_VENDOR_CR50), \
		.length = cpu_to_be32(len) \
	}, \
	.sub_command = cpu_to_be16(sub_cc) \
}

struct u2fhid {
	struct tpm_chip *chip;
	struct device *dev;
	struct hid_device *hid;
	struct work_struct rx_work;
	int rx_remaining;
};

/* HID report descriptor for U2F */
static const u8 u2f_report_desc[] = {
	0x06, 0xD0, 0xF1, /* Usage Page (FIDO Alliance), FIDO_USAGE_PAGE */
	0x09, 0x01,       /* Usage (U2F HID Auth. Device) FIDO_USAGE_U2FHID */
	0xA1, 0x01,       /* Collection (Application), HID_APPLICATION */
	0x09, 0x20,       /*  Usage (Input Report Data), FIDO_USAGE_DATA_IN */
	0x15, 0x00,       /*  Logical Minimum (0) */
	0x26, 0xFF, 0x00, /*  Logical Maximum (255) */
	0x75, 0x08,       /*  Report Size (8) */
	0x95, 0x40,       /*  Report Count (64), HID_INPUT_REPORT_BYTES */
	0x81, 0x02,       /*  Input (Data, Var, Abs), Usage */
	0x09, 0x21,       /*  Usage (Output Report Data), FIDO_USAGE_DATA_OUT */
	0x15, 0x00,       /*  Logical Minimum (0) */
	0x26, 0xFF, 0x00, /*  Logical Maximum (255) */
	0x75, 0x08,       /*  Report Size (8) */
	0x95, 0x40,       /*  Report Count (64), HID_OUTPUT_REPORT_BYTES */
	0x91, 0x02,       /*  Output (Data, Var, Abs), Usage */
	0xC0              /* End Collection */
};

#define U2F_REPORT_SIZE 64

struct u2f_report_cmd {
	struct cr50_command_header {
		struct tpm_input_header common;
		__be16 sub_command;
	} header __packed;
	u8 u2f_report[U2F_REPORT_SIZE];
} __packed;

static int cr50_hid_parse(struct hid_device *hid)
{
	return hid_parse_report(hid, (__u8 *)u2f_report_desc,
				sizeof(u2f_report_desc));
}

static void cr50_u2fhid_rx_cont(struct work_struct *work)
{
	struct u2fhid *u2f = container_of(work, struct u2fhid, rx_work);
	int rc;
	u32 rlen;
	struct u2f_report_cmd cont = {
		.header = CR50_COMMAND_HEADER(CR50_CC_U2FHID_REPORT,
				      sizeof(struct cr50_command_header)),
	};

	rc = tpm_transmit_cmd(u2f->chip, &cont, sizeof(cont), 0, "U2FHID cont");
	rlen = be32_to_cpu(cont.header.common.length);

	dev_dbg(u2f->dev, "RX CNT/%d [%*phC] =0x%x\n", rlen,
		U2F_REPORT_SIZE, &cont.u2f_report, rc);

	if (!rc && rlen == sizeof(struct u2f_report_cmd)) {
		/* we got this input report as answer */
		hid_input_report(u2f->hid, HID_INPUT_REPORT,
				 cont.u2f_report, U2F_REPORT_SIZE, 1);
		u2f->rx_remaining--;
		if (u2f->rx_remaining)
			schedule_work(&u2f->rx_work);
	} else {
		u2f->rx_remaining = 0;
	}
}

static int cr50_send_u2fhid_report(struct u2fhid *u2f, __u8 *buf, size_t count)
{
	int rc;
	u32 rlen;
	struct u2f_report_cmd cmd = {
		.header = CR50_COMMAND_HEADER(CR50_CC_U2FHID_REPORT,
					      sizeof(struct u2f_report_cmd)),
	};

	dev_dbg(u2f->dev, "TX RPT/%ld [%*phC]\n", count, (int)count, buf);
	if (count != U2F_REPORT_SIZE + 1) /* Invalid U2FHID report */
		return -EINVAL;

	/* skip the report ID */
	memcpy(&cmd.u2f_report, buf + 1, U2F_REPORT_SIZE);
	rc = tpm_transmit_cmd(u2f->chip, &cmd, sizeof(cmd), 0, "U2FHID report");
	rlen = be32_to_cpu(cmd.header.common.length);

	dev_dbg(u2f->dev, "RX RPT/%d [%*phC] =0x%x\n", rlen,
		U2F_REPORT_SIZE,  &cmd.u2f_report, rc);

	if (!rc) {
		rc = U2F_REPORT_SIZE + 1; /* Transferred length */
		/* we got this input report as answer */
		if (rlen == sizeof(struct u2f_report_cmd)) {
			/* compute the total length and the number of packets */
			long bcnt = (cmd.u2f_report[5] << 8)
				   + cmd.u2f_report[6];
			u2f->rx_remaining = max(0L, ((bcnt - 57) + 58) / 59);
			hid_input_report(u2f->hid, HID_INPUT_REPORT,
					 cmd.u2f_report, U2F_REPORT_SIZE, 1);
			if (u2f->rx_remaining)
				schedule_work(&u2f->rx_work);
		}
	} else {
		u2f->rx_remaining = 0;
		/* do not return TPM error codes ie 0x50x */
		if (rc > 0)
			rc = U2F_REPORT_SIZE + 1; /* Transferred length */
	}
	return rc;
}

static int cr50_hid_output_report(struct hid_device *hid, __u8 *buf,
		size_t count)
{
	struct u2fhid *u2f = hid->driver_data;

	return cr50_send_u2fhid_report(u2f, buf, count);
}

static int cr50_hid_raw_request(struct hid_device *hid, unsigned char reportnum,
			       __u8 *buf, size_t len, unsigned char rtype,
			       int reqtype)
{
	struct u2fhid *u2f = hid->driver_data;

	switch (reqtype) {
	case HID_REQ_SET_REPORT:
		if ((buf[0] != reportnum) || (rtype != HID_OUTPUT_REPORT))
			return -EINVAL;
		return cr50_send_u2fhid_report(u2f, buf, len);
	case HID_REQ_GET_REPORT:
	default:
		return -EIO;
	}

	return 0;
}

static int cr50_hid_start(struct hid_device *hid)
{
	return 0;
}

static void cr50_hid_stop(struct hid_device *hid)
{
}

static int cr50_hid_open(struct hid_device *hid)
{
	struct u2fhid *u2f = hid->driver_data;

	dev_dbg(u2f->dev, "%s:\n", __func__);
	return 0;
}

static void cr50_hid_close(struct hid_device *hid)
{
	struct u2fhid *u2f = hid->driver_data;

	dev_dbg(u2f->dev, "%s:\n", __func__);
	cancel_work_sync(&u2f->rx_work);
}

static struct hid_ll_driver cr50_hid_ll_driver = {
	.parse = cr50_hid_parse,
	.start = cr50_hid_start,
	.stop = cr50_hid_stop,
	.open = cr50_hid_open,
	.close = cr50_hid_close,
	.output_report = cr50_hid_output_report,
	.raw_request = cr50_hid_raw_request,
};

static int cr50_u2fhid_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct hid_device *hid;
	int ret;
	struct tpm_chip *chip;
	struct u2fhid *u2f;

	dev_dbg(dev, "Adding U2F HID interface\n");
	chip = dev_get_drvdata(dev->parent);

	u2f = devm_kzalloc(dev, sizeof(struct u2fhid), GFP_KERNEL);
	if (!u2f)
		return -ENOMEM;
	u2f->chip = chip;
	u2f->dev = dev;
	INIT_WORK(&u2f->rx_work, cr50_u2fhid_rx_cont);

	hid = hid_allocate_device();
	if (IS_ERR(hid)) {
		dev_warn(dev, "can't allocate HID device: %ld\n",
			 PTR_ERR(hid));
		return -ENOMEM;
	}

	u2f->hid = hid;
	hid->driver_data = u2f;
	hid->ll_driver = &cr50_hid_ll_driver;
	hid->dev.parent = dev;
	hid->bus = BUS_SPI; /*TODO ? BUS_I2C or actually TPM */
	hid->version = le16_to_cpu(0x0100);
#if 0
	/* TODO: Fake Cr50 HG */
	hid->vendor = le16_to_cpu(USB_VENDOR_ID_GOOGLE);
	hid->product = le16_to_cpu(0x5026);
#else
	/* TODO: Fake Gnubby nano for now */
	hid->vendor = le16_to_cpu(0x1050);
	hid->product = le16_to_cpu(0x0211);
#endif
	snprintf(hid->name, sizeof(hid->name), "cr50 U2F %04hX:%04hX",
		 hid->vendor, hid->product);
	strlcpy(hid->phys, dev_name(&chip->dev), sizeof(hid->phys));

	ret = hid_add_device(hid);
	if (ret) {
		dev_warn(dev, "can't add HID device: %d\n", ret);
		hid_destroy_device(hid);
	}
	dev_info(dev, "cr50 U2FHID Added.\n");

	return 0;
}

static const struct of_device_id cr50_u2fhid_match[] = {
	{
		.compatible = "google,u2f-hid",
	},
	{},
};
MODULE_DEVICE_TABLE(of, cr50_u2fhid_match);

static struct platform_driver cr50_u2fhid_driver = {
	.driver = {
		.name = "u2f-hid",
		.of_match_table = cr50_u2fhid_match,
	},
	.probe = cr50_u2fhid_probe,
};

module_platform_driver(cr50_u2fhid_driver);
