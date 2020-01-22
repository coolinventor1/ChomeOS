/*
 * dma-bufs for virtio exported objects
 *
 * Copyright (C) 2020 Google, Inc.
 */

#ifndef _LINUX_VIRTIO_DMA_BUF_H
#define _LINUX_VIRTIO_DMA_BUF_H

#include <linux/dma-buf.h>
#include <linux/virtio.h>

/**
 * struct virtio_dma_buf_ops - operations possible on exported object dma-buf
 * @ops: the base dma_buf_ops. ops.attach MUST be virtio_dma_buf_attach.
 * @virtio_attach: [optional] callback invoked by virtio_dma_buf_attach if
 *		   the attaching device is a virtio device. 
 * @device_attach: [optional] callback invoked by virtio_dma_buf_attach during
 *		   all attach operations.
 * @get_uid: [required] callback to get the uuid of the exported object.
 */
struct virtio_dma_buf_ops {
	struct dma_buf_ops ops;
	int (*virtio_attach)(struct dma_buf *, struct dma_buf_attachment *);
	int (*device_attach)(struct dma_buf *, struct dma_buf_attachment *);
	int (*get_uuid)(struct dma_buf *, uint64_t *, uint64_t *);
};

/**
 * struct virtio_dma_buf_export_info - see struct dma_buf_export_info
 */
struct virtio_dma_buf_export_info {
	const char *exp_name;
	struct module *owner;
	const struct virtio_dma_buf_ops *ops;
	size_t size;
	int flags;
	struct reservation_object *resv;
	void *priv;
};

/**
 * DEFINE_VIRTIO_DMA_BUF_EXPORT_INFO - helper macro for exporters
 */
#define DEFINE_VIRTIO_DMA_BUF_EXPORT_INFO(name)	\
	struct virtio_dma_buf_export_info name = { \
		.exp_name = KBUILD_MODNAME, \
		.owner = THIS_MODULE }

int virtio_dma_buf_attach(struct dma_buf *, struct dma_buf_attachment *);

struct dma_buf *virtio_dma_buf_export(
		const struct virtio_dma_buf_export_info *);
bool is_virtio_dma_buf(struct dma_buf *);
int get_virtio_dma_buf_uuid(struct dma_buf *, uint64_t *, uint64_t *);

#endif /* _LINUX_VIRTIO_DMA_BUF_H */
