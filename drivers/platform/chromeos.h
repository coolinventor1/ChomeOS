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
extern ssize_t (*chromeos_vbc_read)(void *buf, size_t count);

/**
 * Write vboot context from buffer
 *
 * @param buf		Pointer to buffer of new vboot context content
 * @param count		Size of buffer
 * @return	on success, the number of bytes written is returned and
 *		on error, -err is returned.
 */
extern ssize_t (*chromeos_vbc_write)(const void *buf, size_t count);

struct device_node;

#ifdef CONFIG_ACPI_CHROMEOS
int chromeos_vbc_nvram_probe(struct device_node *of_node);
#else /* !CONFIG_ACPI_CHROMEOS */
static inline int chromeos_vbc_nvram_probe(struct device_node *of_node)
{
	return -ENOSYS;
}
#endif /* !CONFIG_ACPI_CHROMEOS */

#ifdef CONFIG_CHROMEOS_VBC_BLK
int chromeos_vbc_blk_probe(struct device_node *of_node);
#else /* !CONFIG_CHROMEOS_VBC_BLK */
static inline int chromeos_vbc_blk_probe(struct device_node *of_node)
{
	return -ENOSYS;
}
#endif /* !CONFIG_CHROMEOS_VBC_BLK */

#ifdef CONFIG_CHROMEOS_VBC_EC
int chromeos_vbc_ec_probe(struct device_node *of_node);
#else /* !CONFIG_CHROMEOS_VBC_EC */
static inline int chromeos_vbc_ec_probe(struct device_node *of_node)
{
	return -ENOSYS;
}
#endif /* !CONFIG_CHROMEOS_VBC_EC */

#endif /* _DRIVERS_PLATFORM_CHROMEOS_H */
