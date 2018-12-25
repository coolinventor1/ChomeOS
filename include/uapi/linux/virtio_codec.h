#ifndef _LINUX_VIRTIO_CODEC_H
#define _LINUX_VIRTIO_CODEC_H
/*
 * This header is BSD licensed so anyone can use the definitions to implement
 * compatible drivers/servers.
 */
#include <media/v4l2-ioctl.h>
#include <media/v4l2-ctrls.h>
#include <linux/virtio_ids.h>
#include <linux/virtio_config.h>

#define VIRTIO_CODEC_VQ_IN 0
#define VIRTIO_CODEC_VQ_OUT 1
#define VIRTIO_CODEC_QUEUE_COUNT 2


enum virtio_codec_ioctl_ctrl_type {
	VIRTIO_CODEC_IOCTL_VIDIOC_QUERYCAP,
};

struct virtio_codec_ioctl_ctrl {
	__u32 ctrl_type; /* VIRTIO_CODEC_IOCTL_* */
	__u32 flag;
	union {
		struct v4l2_capability capability;
	};
};

struct virtio_codec_config {

};

#endif /* _LINUX_VIRTIO_CODEC_H */
