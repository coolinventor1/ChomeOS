/*
 * acpi_utils.h
 *
 * Internal header for ACPI helper functions.
 *
 * Copyright 2016 Google Inc.
 */

#ifndef __ACPI_UTILS_H
#define __ACPI_UTILS_H

#include <linux/acpi.h>

phys_addr_t get_address_from_acpi(acpi_string pathname);

#endif /* __ACPI_UTILS_H */
