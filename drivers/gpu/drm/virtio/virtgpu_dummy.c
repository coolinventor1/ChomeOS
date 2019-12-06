#include <linux/module.h>
#include <linux/virtio.h>
#include <linux/virtio_ids.h>
#include <linux/virtio_config.h>
#include <linux/virtio_ring.h>
#include <linux/virtio_gpu.h>

#include "virtgpu_drv.h"

static int virtgpu_dummy_width = 1024;
static int virtgpu_dummy_height = 768;

MODULE_PARM_DESC(width, "Dummy VGA width");
module_param_named(width, virtgpu_dummy_width, int, 0400);
MODULE_PARM_DESC(height, "Dummy VGA height");
module_param_named(height, virtgpu_dummy_height, int, 0400);

static u64 dummy_get_features(struct virtio_device *vdev)
{
	return 1ULL << VIRTIO_F_VERSION_1;
}

static int dummy_finalize_features(struct virtio_device *vdev)
{
	return 0;
}

static void dummy_get(struct virtio_device *vdev, unsigned int offset,
		      void *buf, unsigned len)
{
	static struct virtio_gpu_config config = {
		.num_scanouts = 1,
	};
	BUG_ON(offset + len > sizeof(config));
	memcpy(buf, (char *)&config + offset, len);
}

// FIXME, move it inside a struct
static char status;

static u8 dummy_get_status(struct virtio_device *vdev)
{
	return status;
}

static void dummy_set_status(struct virtio_device *vdev, u8 st)
{
	BUG_ON(!st);
	status = st;
}

void process_cmd(struct vring_desc *desc, int idx)
{
	// FIXME, use chain to get resp buffer addr
	char *buf = __va(desc[idx].addr);
	struct virtio_gpu_vbuffer *vbuf =
	    (struct virtio_gpu_vbuffer *)(buf - sizeof(*vbuf));
	struct virtio_gpu_ctrl_hdr *cmd_p = (struct virtio_gpu_ctrl_hdr *)buf;
	struct virtio_gpu_resp_display_info *resp;
	BUG_ON(vbuf->buf != buf);
	if (cmd_p->type != cpu_to_le32(VIRTIO_GPU_CMD_GET_DISPLAY_INFO))
		return;
	BUG_ON(vbuf->resp_size != sizeof(struct virtio_gpu_resp_display_info));
	resp = (struct virtio_gpu_resp_display_info *)vbuf->resp_buf;
	resp->pmodes[0].r.width = virtgpu_dummy_width;
	resp->pmodes[0].r.height = virtgpu_dummy_height;
	resp->pmodes[0].enabled = 1;
}

static bool dummy_notify(struct virtqueue *vq)
{
	struct vring *r = (struct vring *)(vq + 1);
	int used, avail;
	// FIXME, handle multiple avail
	// cpu to le 
	used = r->used->idx & (r->num - 1);
	avail = (r->avail->idx - 1) & (r->num - 1);
	r->used->ring[used].id = r->avail->ring[avail];
	r->used->idx++;
	if (!strcmp(vq->name, "control"))
		process_cmd(r->desc, r->avail->ring[avail]);
	vq->callback(vq);
	return true;
}

static int dummy_find_vqs(struct virtio_device *vdev, unsigned nvqs,
			  struct virtqueue *vqs[],
			  vq_callback_t * callbacks[],
			  const char *const names[],
			  const bool *ctx, struct irq_affinity *desc)
{
	int i;
	if (nvqs != 2)
		return -EINVAL;
	for (i = 0; i < nvqs; ++i) {
		vqs[i] = vring_create_virtqueue(i, 64, 32, vdev,
						true, false, false,
						dummy_notify, callbacks[i],
						names[i]);
	}
	return 0;
}

static void dummy_reset(struct virtio_device *vdev)
{
}

static const struct virtio_config_ops dummy_vq_ops = {
	.get_features = dummy_get_features,
	.finalize_features = dummy_finalize_features,
	.get = dummy_get,
	.get_status = dummy_get_status,
	.set_status = dummy_set_status,
	.reset = dummy_reset,
	.find_vqs = dummy_find_vqs,
};

static struct bus_type dummy_bus = {
	.name = "",
};

static struct device *dummy_root;

static int __init virtio_gpu_dummy_init(void)
{
	int ret;
	struct virtio_device *vdev = kzalloc(sizeof(*vdev), GFP_KERNEL);
	if (!vdev) {
		return -ENOMEM;
	}
	dummy_root = root_device_register("dummy-gpu");
	dummy_root->bus = &dummy_bus;
	vdev->dev.parent = dummy_root;
	vdev->id.device = VIRTIO_ID_GPU;
	vdev->config = &dummy_vq_ops;
	ret = register_virtio_device(vdev);
	if (ret) {
		printk(KERN_ERR "Failed to register dummy gpu");
		kfree(vdev);
		return ret;
	}
	return 0;
}

static void virtio_gpu_dummy_exit(void)
{
	//FIXME
}

module_init(virtio_gpu_dummy_init);
module_exit(virtio_gpu_dummy_exit);
