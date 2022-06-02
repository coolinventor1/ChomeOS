// SPDX-License-Identifier: GPL-2.0
/*
 * PCI scanning exceptions for Chromium OS
 *
 * Copyright 2022 Google Inc. All Rights Reserved
 *
 * Authors:
 *      Daniil Lunev  <dlunev@chromium.org>
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include <linux/module.h>
#include <linux/pci.h>

static int __init pci_init_exceptions(void)
{
	struct pci_bus *b = NULL;

	pci_register_rescan_exception(0, 0, PCI_DEVFN(0x12, 0x7));
	pci_lock_rescan_remove();
	while ((b = pci_find_next_bus(b)) != NULL)
		pci_rescan_bus(b);
	pci_unlock_rescan_remove();
	return 0;
}

module_init(pci_init_exceptions);
