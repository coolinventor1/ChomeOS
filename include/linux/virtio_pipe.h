/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _LINUX_VIRTIO_PIPE_H
#define _LINUX_VIRTIO_PIPE_H

#include <linux/types.h>
#include <linux/vringh.h>
#include <linux/virtio_config.h>

struct virtio_pipe;
int virtio_pipe_send_req_sync(struct virtio_pipe *vtrans, void *buf,
			      size_t len);
struct virtio_pipe *virtio_pipe_init(struct virtio_device *vdev,
				     vq_callback_t *evt_cb, size_t evt_sz,
				     size_t evt_status_sz);
struct virtio_pipe *virtio_pipe_init_simple(struct virtio_device *vdev);
void virtio_pipe_deinit(struct virtio_device *vdev);

#endif /* _LINUX_VIRTIO_PIPE_H */
