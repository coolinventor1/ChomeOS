// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * dma-bufs for virtio exported objects
 *
 * Copyright (C) 2020 Google, Inc.
 */

#include <linux/virtio_dma_buf.h>

/**
 * export_virtio_dma_buf - Creates a new dma-buf for a virtio exported object.
 *
 * See dma_buf_export.
 */
struct dma_buf *virtio_dma_buf_export(
		const struct virtio_dma_buf_export_info *virtio_exp_info) {
	struct dma_buf_export_info exp_info;

	if (!virtio_exp_info->ops
		|| virtio_exp_info->ops->ops.attach != &virtio_dma_buf_attach
		|| !virtio_exp_info->ops->get_uuid) {
		return ERR_PTR(-EINVAL);
	}

	exp_info.exp_name = virtio_exp_info->exp_name;
	exp_info.owner = virtio_exp_info->owner;
	exp_info.ops = &virtio_exp_info->ops->ops;
	exp_info.size = virtio_exp_info->size;
	exp_info.flags = virtio_exp_info->flags;
	exp_info.resv = virtio_exp_info->resv;
	exp_info.priv = virtio_exp_info->priv;

	return dma_buf_export(&exp_info);
}
EXPORT_SYMBOL(virtio_dma_buf_export);

/**
 * virtio_dma_buf_attach - mandatory attach callback for virtio dma-bufs
 */
int virtio_dma_buf_attach(struct dma_buf *dma_buf,
			  struct dma_buf_attachment *attach) {
	int ret;
	const struct virtio_dma_buf_ops *ops = container_of(
			dma_buf->ops, const struct virtio_dma_buf_ops, ops);

	if (ops->virtio_attach && is_virtio_device(attach->dev)) {
		ret = ops->virtio_attach(dma_buf, attach);
		if (ret)
			return ret;
	}

	if (ops->device_attach) {
		ret = ops->device_attach(dma_buf, attach);
		if (ret)
			return ret;
	}
	return 0;
}
EXPORT_SYMBOL(virtio_dma_buf_attach);

/**
 * is_virtio_dma_buf - returns true if the given dma-buf is a virtio dma-buf.
 * @dma_buf: buffer to query
 */
bool is_virtio_dma_buf(struct dma_buf *dma_buf) {
	return dma_buf->ops->attach == &virtio_dma_buf_attach;
}
EXPORT_SYMBOL(is_virtio_dma_buf);

/**
 * get_virtio_dma_buf_uuid - gets the uuid for the dma-buf's exported object
 * @dma_buf: [in] buffer to query
 * @uuid_low: [out] low bytes of the uuid
 * @uuid_high: [out] high bytes of the uuid
 *
 * This function should only be called on dma_bufs attached to a virtio device.
 *
 * Returns: 0 on success, negative on failure.
 */
int get_virtio_dma_buf_uuid(struct dma_buf *dma_buf,
			    uint64_t *uuid_low,
			    uint64_t *uuid_high) {
	const struct virtio_dma_buf_ops *ops = container_of(
			dma_buf->ops, const struct virtio_dma_buf_ops, ops);

	if (!is_virtio_dma_buf(dma_buf)) {
		return -EINVAL;
	}

	return ops->get_uuid(dma_buf, uuid_low, uuid_high);
}
EXPORT_SYMBOL(get_virtio_dma_buf_uuid);
