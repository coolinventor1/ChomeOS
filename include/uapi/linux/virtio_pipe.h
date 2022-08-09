/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * Virtio pipe platform device definition
 *
 * Copyright (C) 2022 Semihalf
 */
#ifndef _UAPI_LINUX_VIRTIO_PIPE_H
#define _UAPI_LINUX_VIRTIO_PIPE_H

#include <linux/types.h>

/* Generic status types */
#define VIRTIO_PIPE_S_OK		0x00
#define VIRTIO_PIPE_S_IOERR		0x01
#define VIRTIO_PIPE_S_UNSUPP		0x02
#define VIRTIO_PIPE_S_DEVERR		0x03
#define VIRTIO_PIPE_S_INVAL		0x04
#define VIRTIO_PIPE_S_RANGE		0x05
#define VIRTIO_PIPE_S_NODEV		0x06
#define VIRTIO_PIPE_S_UNREG		0x07

struct virtio_vpipe_req_hdr {
	__le32				backend_type;
	__le32				uid;
	__le32				index;
	__le32				req_len;
	__le32				resp_len;
	char				dev_name[20];
} __attribute__((packed));

struct virtio_pipe_resp_status {
	__u8				status;
	__u8				reserved[3];
} __attribute__((packed));

/* PCI PM coordinated backend type */
#define VIRTIO_PIPE_PCI_PM_COORDINATED		(0x00)
#define VIRTIO_PIPE_ACPI_PM_COORDINATED		(0x01)

struct virtio_pipe_pm_coord_hdr {
	__le32				req_type;
} __attribute__((packed));

/* Request types */
#define VIRTIO_PIPE_PCI_PM_COORDINATED_OPS	(0x01)
#define VIRTIO_PIPE_PCI_PM_COORDINATED_STATE	(0x02)

struct virtio_pipe_pm_op {
	struct virtio_vpipe_req_hdr	hdr;
	struct virtio_pipe_pm_coord_hdr	hdr_pm;
	__le32				op;
#define VIRTIO_PIPE_PCI_PM_FLAG_CAN_WAKEUP	(1 << 0)
#define VIRTIO_PIPE_PCI_PM_FLAG_MAY_WAKEUP	(1 << 1)
	__le32				flags;
	struct virtio_pipe_resp_status	status;
} __attribute__((packed));

#define VIRTIO_PIPE_PM_OP_NONE			~0
#define VIRTIO_PIPE_PM_OP_PREPARE		0
#define VIRTIO_PIPE_PM_OP_SUSPEND		1
#define VIRTIO_PIPE_PM_OP_SUSPEND_LATE		2
#define VIRTIO_PIPE_PM_OP_SUSPEND_NOIRQ		3
#define VIRTIO_PIPE_PM_OP_RESUME		4
#define VIRTIO_PIPE_PM_OP_RESUME_EARLY		5
#define VIRTIO_PIPE_PM_OP_RESUME_NOIRQ		6
#define VIRTIO_PIPE_PM_OP_COMPLETE		7
#define VIRTIO_PIPE_PM_OP_RPM_SUSPEND		8
#define VIRTIO_PIPE_PM_OP_RPM_RESUME		9
#define VIRTIO_PIPE_PM_OP_RPM_IDLE		10

struct virtio_pipe_pm_state {
	struct virtio_vpipe_req_hdr	hdr;
	struct virtio_pipe_pm_coord_hdr	hdr_pm;
	__le64				state;
	struct virtio_pipe_resp_status	status;
} __attribute__((packed));

#endif /* _UAPI_LINUX_VIRTIO_PIPE_H */
