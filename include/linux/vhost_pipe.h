/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _LINUX_VHOST_PIPE_H
#define _LINUX_VHOST_PIPE_H

#include <linux/types.h>

/* Arbitrary MAX payload size */
#define VHOST_PIPE_MAX_BUF_SIZE	(1024 * 64)
struct vhost_pipe_req {
	struct vhost_dev	*vhost;
	uint8_t			vq_req[VHOST_PIPE_MAX_BUF_SIZE];
	uint8_t			vq_resp[VHOST_PIPE_MAX_BUF_SIZE];
};

struct vhost_pipe_info {
	struct vhost_dev	*vhost;
	unsigned int		backend_type;
	bool			add;
	unsigned int		uid;
	unsigned int		idx;
};

struct vhost_pipe_device_ops {
	int	(*register_dev)(struct vhost_pipe_info *info);
	int	(*handle_req)(struct vhost_pipe_req *req);
};

#define	VPIPE_HDR(ptr)			((struct virtio_vpipe_req_hdr *)ptr)
#define	VPIPE_HDR_SZ			(sizeof(struct virtio_vpipe_req_hdr))
#define VPIPE_RESP_SZ(hdr)		((hdr)->resp_len - sizeof(struct virtio_pipe_resp_status))

/* Response payload handling */
#define VPIPE_RESP_PAYLOAD_INVAL(hdr, payload_sz) (VPIPE_RESP_SZ(hdr) < (payload_sz))
#define _VPIPE_LOAD(addr, data)	({					\
	typeof(data) *data_ptr = (typeof(data) *)addr;			\
	*data_ptr = data;						\
})
#define VPIPE_RESP_LOAD(req, data)	({				\
	int err = 0;							\
	if (VPIPE_RESP_PAYLOAD_INVAL(VPIPE_HDR(req->vq_req), sizeof(typeof(data)))) {	\
		err = -EINVAL;						\
	} else {							\
		_VPIPE_LOAD(req->vq_resp, data);			\
	}								\
	err;								\
})

/* Response status handling - status is placed at the end of payload */
#define VPIPE_STATUS_PTR(hdr, resp)		((uint8_t *)(resp) + VPIPE_RESP_SZ(hdr))
#define VPIPE_STATUS_LOAD(req, data)	\
	_VPIPE_LOAD(VPIPE_STATUS_PTR(VPIPE_HDR(req->vq_req), req->vq_resp), data)

struct vhost_dev;
#ifdef CONFIG_VHOST_PIPE
int vhost_pipe_register_backend(unsigned int type, const struct vhost_pipe_device_ops *ops);
void vhost_pipe_remove_backend(unsigned int type);
int vhost_pipe_send_evt(struct vhost_dev *dev, void *buf, ssize_t size);
#else
static inline int vhost_pipe_register_backend(unsigned int type,
					      const struct vhost_pipe_device_ops *ops)
{ return -ENXIO; }
static inline void vhost_pipe_remove_backend(unsigned int type) {}
static inline int vhost_pipe_send_evt(struct vhost_dev *dev, void *buf, ssize_t size)
{ return -ENXIO; }
#endif

#endif /* _LINUX_VHOST_PIPE_H */
