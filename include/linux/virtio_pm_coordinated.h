/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _LINUX_VIRTIO_PM_COORDINATED_H
#define _LINUX_VIRTIO_PM_COORDINATED_H

#include <linux/pci.h>
#include <linux/types.h>

#ifdef CONFIG_VIRTIO_PM_COORDINATED
int virtio_pci_pm_coord_send_op(int dev_id, int op_code, bool can_wakeup, bool may_wakeup);
int virtio_pci_pm_coord_get_current_state(int dev_id, pci_power_t *state);
int virtio_acpi_pm_coord_send_op(const char *d_name, int op_code, bool can_wakeup, bool may_wakeup);
#else
static inline int virtio_pci_pm_coord_send_op(int dev_id, int op_code, bool can_wakeup,
					      bool may_wakeup)
{ return -ENXIO; }
static inline  int virtio_pci_pm_coord_get_current_state(int dev_id, pci_power_t *state)
{ return -ENXIO; }
int virtio_acpi_pm_coord_send_op(const char *d_name, int op_code, bool can_wakeup, bool may_wakeup)
{ return -ENXIO; }
#endif

#endif /* _LINUX_VIRTIO_PM_COORDINATED_H */
