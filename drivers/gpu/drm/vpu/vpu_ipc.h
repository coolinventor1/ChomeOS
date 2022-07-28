/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright © 2020-2022 Intel Corporation
 */

#ifndef __VPU_IPC_H__
#define __VPU_IPC_H__

#include <linux/interrupt.h>

#include "vpu_jsm_api.h"

struct vpu_bo;

/* VPU FW boot notification */
#define VPU_IPC_CHAN_BOOT_MSG	   0x3ff
#define VPU_IPC_BOOT_MSG_DATA_ADDR 0x424f4f54

/* The alignment to be used for IPC Buffers and IPC Data. */
#define VPU_IPC_ALIGNMENT	   64

#define VPU_IPC_HDR_FREE	   0
#define VPU_IPC_HDR_ALLOCATED	   0

/**
 * struct vpu_ipc_hdr - The IPC message header structure, exchanged
 * with the VPU device firmware.
 * @data_addr: The VPU address of the payload (JSM message)
 * @data_size: The size of the payload.
 * @channel: The channel used.
 * @src_node: The Node ID of the sender.
 * @dst_node: The Node ID of the intended receiver.
 * @status: IPC buffer usage status
 */
struct vpu_ipc_hdr {
	u32 data_addr;
	u32 data_size;
	u16 channel;
	u8 src_node;
	u8 dst_node;
	u8 status;
} __packed __aligned(VPU_IPC_ALIGNMENT);

struct vpu_ipc_consumer {
	struct list_head link;
	u32 channel;
	u32 tx_vpu_addr;
	u32 request_id;

	struct list_head rx_msg_list;
	wait_queue_head_t rx_msg_wq;
};

struct vpu_ipc_info {
	struct gen_pool *mm_tx;
	struct vpu_bo *mem_tx;
	struct vpu_bo *mem_rx;

	spinlock_t rx_msg_list_lock; /* Lock for consumer rx_msg list */
	atomic_t rx_msg_count;

	spinlock_t cons_list_lock; /* Lock for consumers list */
	struct list_head cons_list;

	atomic_t request_id;
	struct mutex lock; /* Lock on status */
	bool on;
};

int vpu_ipc_init(struct vpu_device *vdev);
void vpu_ipc_fini(struct vpu_device *vdev);

void vpu_ipc_enable(struct vpu_device *vdev);
void vpu_ipc_disable(struct vpu_device *vdev);

irqreturn_t vpu_ipc_irq_handler(struct vpu_device *vdev);

void vpu_ipc_consumer_add(struct vpu_device *vdev, struct vpu_ipc_consumer *cons,
			  u32 channel);
void vpu_ipc_consumer_del(struct vpu_device *vdev, struct vpu_ipc_consumer *cons);

int vpu_ipc_receive(struct vpu_device *vdev, struct vpu_ipc_consumer *cons,
		    struct vpu_ipc_hdr *ipc_buf, struct vpu_jsm_msg *ipc_payload,
		    unsigned long timeout_ms);

int vpu_ipc_send_receive(struct vpu_device *vdev, struct vpu_jsm_msg *req,
			 enum vpu_ipc_msg_type expected_resp_type,
			 struct vpu_jsm_msg *resp, u32 channel,
			 unsigned long timeout_ms);

#endif /* __VPU_IPC_H__ */
