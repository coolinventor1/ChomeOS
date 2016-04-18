/*
 * acpi_helper.c
 *
 * Some ACPI helper functions used by coreboot_table.c and memconsole-x86.c
 *
 * Copyright 2016 Google Inc.
 */

#include <linux/acpi.h>

phys_addr_t get_address_from_acpi(acpi_string pathname)
{
	acpi_handle handle;
	unsigned long long addr;

	if (!ACPI_SUCCESS(acpi_get_handle(NULL, pathname, &handle)))
		return 0;

	if (!ACPI_SUCCESS(acpi_evaluate_integer(handle, pathname, NULL, &addr)))
		return 0;

	return addr;
}
EXPORT_SYMBOL(get_address_from_acpi);
