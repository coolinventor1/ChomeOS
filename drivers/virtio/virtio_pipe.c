// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (C) 2022 Semihalf
 */

#include <linux/virtio.h>
#include <linux/virtio_config.h>
#include <linux/virtio_pipe.h>

#include <uapi/linux/virtio_pipe.h>

#define VIRTIO_PIPE_REQUEST_VQ	0
#define VIRTIO_PIPE_EVENT_VQ	1
#define VIRTIO_PIPE_NR_VQS	2

struct virtio_pipe {
	struct device			*dev;
	struct virtio_device		*vdev;

	struct virtqueue		*vqs[VIRTIO_PIPE_NR_VQS];
	spinlock_t			req_lock;
	struct list_head		req_list;
};

struct virtio_pipe_req {
	struct list_head		list;
	void				*writeback;
	unsigned int			write_offset;
	unsigned int			len;
	char				buf[];
};

static int virtio_pipe_get_req_errno(char *buf, size_t len)
{
	struct virtio_pipe_resp_status *resp =
		(struct virtio_pipe_resp_status *)(buf + len - sizeof(*resp));

	switch (resp->status) {
	case VIRTIO_PIPE_S_OK:
		return 0;
	case VIRTIO_PIPE_S_UNSUPP:
		return -EINVAL;
	case VIRTIO_PIPE_S_INVAL:
		return -EINVAL;
	case VIRTIO_PIPE_S_RANGE:
		return -ERANGE;
	case VIRTIO_PIPE_S_NODEV:
		return -ENODEV;
	case VIRTIO_PIPE_S_UNREG:
		return -ENXIO;
	case VIRTIO_PIPE_S_IOERR:
	case VIRTIO_PIPE_S_DEVERR:
	default:
		return -EIO;
	}
}

/*
 * __virtio_pipe_sync_req - Complete all in-flight requests
 *
 * Wait for all added requests to complete. When this function returns, all requests that were
 * in-flight at the time of the call have completed.
 */
static int __virtio_pipe_sync_req(struct virtio_pipe *vpipe)
{
	struct virtqueue *vq = vpipe->vqs[VIRTIO_PIPE_REQUEST_VQ];
	struct virtio_pipe_req *req;
	unsigned int len;
	size_t write_len;
	int ret = 0;

	assert_spin_locked(&vpipe->req_lock);

	virtqueue_kick(vq);

	while (!list_empty(&vpipe->req_list)) {
		len = 0;
		req = virtqueue_get_buf(vq, &len);
		if (!req)
			continue;

		write_len = req->len - req->write_offset;
		memcpy(req->writeback, req->buf + req->write_offset, write_len);

		list_del(&req->list);
		kfree(req);
	}

	return ret;
}

/*
 * __virtio_pipe_add_req - Add one request to the queue
 * @vpipe: pointer to the vpipe layer
 * @buf: event buffer
 * @len: length of the event buffer
 *
 * Add a request to the queue. Data written by the device, including the req status, is copied into
 * @buf after the request completes.
 *
 * Return 0 if the request was successfully added to the queue.
 */
static int __virtio_pipe_add_req(struct virtio_pipe *vpipe, char *buf, size_t len)
{
	struct virtqueue *vq = vpipe->vqs[VIRTIO_PIPE_REQUEST_VQ];
	struct scatterlist top_sg, bottom_sg;
	struct scatterlist *sg[2] = { &top_sg, &bottom_sg };
	struct virtio_vpipe_req_hdr *hdr;
	struct virtio_pipe_req *req;
	off_t write_offset;
	int ret;

	assert_spin_locked(&vpipe->req_lock);

	req = kzalloc(sizeof(*req) + len, GFP_ATOMIC);
	if (!req)
		return -ENOMEM;

	hdr = (struct virtio_vpipe_req_hdr *)buf;
	write_offset = sizeof(*hdr) + hdr->req_len;

	req->len = len;
	req->writeback = buf + write_offset;
	req->write_offset = write_offset;
	memcpy(&req->buf, buf, write_offset);

	sg_init_one(&top_sg, req->buf, write_offset);
	sg_init_one(&bottom_sg, req->buf + write_offset, hdr->resp_len);

	ret = virtqueue_add_sgs(vq, sg, 1, 1, req, GFP_ATOMIC);
	if (ret == -ENOSPC) {
		/* If the queue is full, sync and retry */
		if (!__virtio_pipe_sync_req(vpipe))
			ret = virtqueue_add_sgs(vq, sg, 1, 1, req, GFP_ATOMIC);
	}
	if (ret)
		goto err_free;

	list_add_tail(&req->list, &vpipe->req_list);
	return 0;

err_free:
	kfree(req);
	return ret;
}

/* Send a request and wait for it to complete. Return the request status (as an errno) */
int virtio_pipe_send_req_sync(struct virtio_pipe *vpipe, void *buf, size_t len)
{
	unsigned long flags;
	int ret;

	spin_lock_irqsave(&vpipe->req_lock, flags);
	ret = __virtio_pipe_add_req(vpipe, buf, len);
	if (ret) {
		dev_err(vpipe->dev, "could not add request (%d)\n", ret);
		goto out_unlock;
	}

	ret = __virtio_pipe_sync_req(vpipe);
	if (ret) {
		dev_err(vpipe->dev, "could not sync requests (%d)\n", ret);
		/* Fall-through (get the actual request status) */
	}

	ret = virtio_pipe_get_req_errno(buf, len);
out_unlock:
	spin_unlock_irqrestore(&vpipe->req_lock, flags);
	return ret;
}

static int virtio_pipe_init_vqs(struct virtio_pipe *vpipe, vq_callback_t *evt)
{
	struct virtio_device *vdev = dev_to_virtio(vpipe->dev);
	static const char * const names[] = { "request", "event" };
	vq_callback_t *callbacks[] = {
		NULL, /* No async requests */
		evt,
	};

	return virtio_find_vqs(vdev, VIRTIO_PIPE_NR_VQS, vpipe->vqs, callbacks, names, NULL);
}

/*
 * In order to have synchronous host to guest event notification we ever expect to manage only one
 * descriptor at a time which means that guest prepares only one descriptor upfront and refill when
 * consumed.
 */
static int virio_pipe_fill_evtq(struct virtio_pipe *vpipe, size_t evt_sz, size_t evt_status_sz)
{
	struct virtqueue *vq = vpipe->vqs[VIRTIO_PIPE_EVENT_VQ];
	struct scatterlist top_sg, bottom_sg;
	struct scatterlist *sg[2] = { &top_sg, &bottom_sg };
	uint8_t *buf;

	buf = devm_kzalloc(vpipe->dev, evt_sz + evt_status_sz, GFP_KERNEL);
	if (!buf)
		return -ENOMEM;

	sg_init_one(&top_sg, buf, evt_status_sz);
	sg_init_one(&bottom_sg, buf + evt_status_sz, evt_sz);
	return virtqueue_add_sgs(vq, sg, 1, 1, buf, GFP_ATOMIC);
}

static void virtio_pm_no_evt_handler(struct virtqueue *vq)
{
	struct scatterlist top_sg, bottom_sg;
	struct scatterlist *sg[2] = { &top_sg, &bottom_sg };
	uint32_t *evt_status;
	unsigned int len;
	void *buf;
	int ret;

	/* Event queue is still disabled */
	if (!vq->vdev->priv)
		return;

	/* Keep the same buffer in the ring and make sure the caller sees unsupported error code */
	while ((buf = virtqueue_get_buf(vq, &len)) != NULL) {
		evt_status = buf;
		*evt_status = -EOPNOTSUPP;

		sg_init_one(&top_sg, buf, sizeof(uint32_t));
		sg_init_one(&bottom_sg, buf + sizeof(uint32_t), sizeof(uint32_t));
		ret = virtqueue_add_sgs(vq, sg, 1, 1, buf, GFP_ATOMIC);
		if (ret)
			pr_err("could not add event buffer\n");
	}

	virtqueue_kick(vq);
}

struct virtio_pipe *virtio_pipe_init(struct virtio_device *vdev, vq_callback_t *evt_cb,
				     size_t evt_sz, size_t evt_status_sz)
{
	struct device *dev = &vdev->dev;
	struct virtio_pipe *vpipe;
	int ret;

	vpipe = devm_kzalloc(dev, sizeof(*vpipe), GFP_KERNEL);
	if (!vpipe)
		return ERR_PTR(-ENOMEM);

	vpipe->vdev = vdev;
	vpipe->dev = dev;
	spin_lock_init(&vpipe->req_lock);
	INIT_LIST_HEAD(&vpipe->req_list);

	ret = virtio_pipe_init_vqs(vpipe, evt_cb);
	if (ret)
		return ERR_PTR(ret);

	ret = virio_pipe_fill_evtq(vpipe, evt_sz, evt_status_sz);
	if (ret) {
		vdev->config->del_vqs(vdev);
		return ERR_PTR(ret);
	}

	virtio_device_ready(vdev);
	return vpipe;
}

struct virtio_pipe *virtio_pipe_init_simple(struct virtio_device *vdev)
{
	return virtio_pipe_init(vdev, virtio_pm_no_evt_handler, sizeof(uint32_t), sizeof(uint32_t));
}

void virtio_pipe_deinit(struct virtio_device *vdev)
{
	vdev->config->reset(vdev);
	vdev->config->del_vqs(vdev);
}
