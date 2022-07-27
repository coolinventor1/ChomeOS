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
} __attribute__((packed));

struct virtio_pipe_resp_status {
	__u8				status;
	__u8				reserved[3];
} __attribute__((packed));

#endif /* _UAPI_LINUX_VIRTIO_PIPE_H */
