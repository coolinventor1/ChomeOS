/*
 * ACPI regulator support routines
 *
 * Copyright (C) 2016 Google Inc.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#ifndef __LINUX_ACPI_REG_H
#define __LINUX_ACPI_REG_H

struct regulator_desc;

#if defined(CONFIG_ACPI)
extern struct regulator_init_data
	*acpi_get_regulator_init_data(struct device *dev,
				const struct regulator_desc *desc);
#else
static inline struct regulator_init_data
	*acpi_get_regulator_init_data(struct device *dev,
				const struct regulator_desc *desc)
{
	return NULL;
}
#endif /* CONFIG_ACPI */

#endif /* __LINUX_ACPI_REG_H */
