/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2021 Microsoft Corporation
 */

#ifndef SPI_HID_CORE_H
#define SPI_HID_CORE_H

#include <linux/completion.h>
#include <linux/hid-over-spi.h>
#include <linux/kernel.h>
#include <linux/spi/spi.h>
#include <linux/spinlock.h>
#include <linux/types.h>

#undef MICROSOFT_WORKAROUND

/* Protocol constants */
#define SPI_HID_READ_APPROVAL_CONSTANT		0xff
#define SPI_HID_INPUT_HEADER_SYNC_BYTE		0x5a
#define SPI_HID_INPUT_HEADER_VERSION		0x03
#define SPI_HID_SUPPORTED_VERSION		0x0300

/* Protocol message size constants */
#define SPI_HID_READ_APPROVAL_LEN		5
#define SPI_HID_OUTPUT_HEADER_LEN		8

#define SPI_HID_OUTPUT_REPORT_CONTENT_ID_DESC_REQUEST	0x00

/* Raw input buffer with data from the bus */
struct spi_hid_input_buf {
	u8 header[HIDSPI_INPUT_HEADER_SIZE];
	u8 body[HIDSPI_INPUT_BODY_HEADER_SIZE];
	u8 content[SZ_8K];
};

/* Processed data from  input report header */
struct spi_hid_input_header {
	u8 version;
	u16 report_length;
	u8 last_fragment_flag;
	u8 sync_const;
};

/* Raw output report buffer to be put on the bus */
struct spi_hid_output_buf {
	u8 header[SPI_HID_OUTPUT_HEADER_LEN];
	u8 content[SZ_8K];
};

/* Processed data from a device descriptor */
struct spi_hid_device_descriptor {
	u16 hid_version;
	u16 report_descriptor_length;
	u16 max_input_length;
	u16 max_output_length;
	u16 max_fragment_length;
	u16 vendor_id;
	u16 product_id;
	u16 version_id;
	u8 no_output_report_ack;
};

/* struct spihid_conf - Conf provided to the core */
struct spihid_conf {
	u32 input_report_header_address;
	u32 input_report_body_address;
	u32 output_report_address;
	u8 read_opcode;
	u8 write_opcode;
};

/* struct spihid_ops - Ops provided to the core
 *
 * @power_up: do sequencing to power up the device
 * @power_down: do sequencing to power down the device
 * @assert_reset: do sequencing to assert the reset line
 * @deassert_reset: do sequencing to deassert the reset line
 */
struct spihid_ops {
	int (*power_up)(struct spihid_ops *ops);
	int (*power_down)(struct spihid_ops *ops);
	int (*assert_reset)(struct spihid_ops *ops);
	int (*deassert_reset)(struct spihid_ops *ops);
	void (*sleep_minimal_reset_delay)(struct spihid_ops *ops);
};

/* Driver context */
struct spi_hid {
	struct spi_device	*spi;
	struct hid_device	*hid;

	struct spi_transfer	input_transfer[2];
	struct spi_message	input_message;

	struct spihid_ops	*ops;
	struct spihid_conf	*conf;
	struct spi_hid_device_descriptor desc;
	struct spi_hid_output_buf output;
	struct spi_hid_input_buf input;
	struct spi_hid_input_buf response;

	u16 response_length;

	enum hidspi_power_state power_state;

	u8 attempts;

	/*
	 * ready flag indicates that the FW is ready to accept commands and
	 * requests. The FW becomes ready after sending the report descriptor.
	 */
	bool ready;
	/*
	 * refresh_in_progress is set to true while the refresh_device worker
	 * thread is destroying and recreating the hidraw device. When this flag
	 * is set to true, the ll_close and ll_open functions will not cause
	 * power state changes.
	 */
	bool refresh_in_progress;

	bool irq_enabled;

	struct work_struct reset_response_work;
	struct work_struct create_device_work;
	struct work_struct refresh_device_work;
	struct work_struct error_work;

	struct mutex output_lock;
	struct mutex power_lock;
	/* Control lock to make sure HID device is ready and present. */
	struct mutex hid_lock;
	/* Transfer lock for a race condition when host requests a descriptor
	 * after device asserts interrupt. Host will send the output report and
	 * then process the interrupt.
	 */
	struct mutex transfer_lock;
	struct completion output_done;
	struct completion ready_done;

	u8 read_approval_header[SPI_HID_READ_APPROVAL_LEN];
	u8 read_approval_body[SPI_HID_READ_APPROVAL_LEN];

	u32 report_descriptor_crc32;

	u32 regulator_error_count;
	int regulator_last_error;
	u32 bus_error_count;
	int bus_last_error;
	u32 dir_count;
};

int spi_hid_core_probe(struct spi_device *spi, struct spihid_ops *ops,
		       struct spihid_conf *conf);
void spi_hid_core_remove(struct spi_device *spi);
#endif
