/*
 *  Copyright (C) 2011 The Chromium OS Authors
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */
#ifndef _DRIVERS_PLATFORM_CHROMEOS_H
#define _DRIVERS_PLATFORM_CHROMEOS_H

#include <linux/platform_device.h>

#define MAX_VBOOT_CONTEXT_BUFFER_SIZE 64  /* Should be enough for anything. */

#ifdef CONFIG_ACPI_CHROMEOS
extern int chromeos_legacy_set_need_recovery(void);
#else
static inline int chromeos_legacy_set_need_recovery(void) { return -ENODEV; }
#endif

/**
 * Read vboot context to buffer
 *
 * @param buf		Pointer to buffer for storing vboot context
 * @param count		Size of buffer
 * @return	on success, the number of bytes read is returned and
 *		on error, -err is returned.
 */
ssize_t chromeos_platform_read_vboot_context(void *buf, size_t count);

/**
 * Write vboot context from buffer
 *
 * @param buf		Pointer to buffer of new vboot context content
 * @param count		Size of buffer
 * @return	on success, the number of bytes written is returned and
 *		on error, -err is returned.
 */
ssize_t chromeos_platform_write_vboot_context(const void *buf, size_t count);

struct chromeos_vboot_context_driver {
	/**
	 * Read vboot context of device to buffer
	 *
	 * @param dev		Device pointer
	 * @param buf		Pointer to buffer for storing vboot context
	 * @param count		Size of buffer
	 * @return	on success, the number of bytes read is returned and
	 *		on error, -err is returned.
	 */
	ssize_t (*read)(struct device *dev, void *buf, size_t count);

	/**
	 * Write vboot context of device from buffer
	 *
	 * @param dev		Device pointer
	 * @param buf		Pointer to buffer of new vboot context content
	 * @param count		Size of buffer
	 * @return	on success, the number of bytes written is returned and
	 *		on error, -err is returned.
	 */
	ssize_t (*write)(struct device *dev, const void *buf, size_t count);

	struct platform_driver pdrv;
};

#define to_chromeos_vboot_context_driver(pdrv) \
	container_of((pdrv), struct chromeos_vboot_context_driver, pdrv)

extern struct class chromeos_vboot_context_class;

#endif /* _DRIVERS_PLATFORM_CHROMEOS_H */
