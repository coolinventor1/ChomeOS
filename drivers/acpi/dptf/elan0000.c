// SPDX-License-Identifier: GPL-2.0-only
/*
 * ACPI support for int340x thermal drivers
 *
 * Copyright (C) 2014, Intel Corporation
 * Authors: Zhang Rui <rui.zhang@intel.com>
 */

#include <linux/acpi.h>
#include <linux/module.h>

#include "../internal.h"

#define INT3401_DEVICE 0X01
static const struct acpi_device_id elan0000_device_ids[] = {
	{"ELAN0000",0},
	{ },
};

static int elan0000_handler_attach(struct acpi_device *adev,
					const struct acpi_device_id *id)
{
	
	acpi_create_platform_device(adev, NULL);
	return 1;
}

static struct acpi_scan_handler elan0000_handler = {
	.ids = elan0000_device_ids,
	.attach = elan0000_handler_attach,
};

void __init acpi_elan0000_init(void)
{
	acpi_scan_add_handler(&elan0000_handler);
}
