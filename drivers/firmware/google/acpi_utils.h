/*
 *  acpi_helper.c: Internal header for ACPI helper functions.
 *
 *  Copyright 2015 Google Inc.
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License v2.0 as published by
 *  the Free Software Foundation.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 */

#ifndef __ACPI_HELPER_H
#define __ACPI_HELPER_H

#include <linux/acpi.h>

phys_addr_t get_address_from_acpi(acpi_string pathname);

#endif /* __ACPI_HELPER_H */
