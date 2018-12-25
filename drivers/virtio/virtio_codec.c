#include <linux/pci_ids.h>
#include <linux/module.h>
#include <linux/delay.h>
#include <linux/fs.h>
#include <linux/sched.h>
#include <linux/slab.h>
#include <linux/nsproxy.h>
#include <linux/net.h>

#include <linux/socket.h>
#include <linux/vm_sockets.h>

#include <linux/platform_device.h>
#include <media/v4l2-mem2mem.h>
#include <media/v4l2-device.h>
#include <media/v4l2-event.h>
#include <media/videobuf2-vmalloc.h>

#include <linux/virtio_ring.h>
#include <linux/virtio_pci.h>
#include <linux/virtio_codec.h>

#define VIRTIO_CODEC_NAME     "virtio_codec"

MODULE_DESCRIPTION("Virtio codec driver");
MODULE_AUTHOR("Keiichi Watanabe <keiichiw@chromium.org>");
MODULE_LICENSE("GPL v2");

#define DPRINT(k) do {							\
		pr_err("keiichiw: virtio_codec: %s(%d): %s\n", __func__, __LINE__, k); \
	} while(0)

static void virtio_codec_dev_release(struct device *dev)
{
}

struct virtio_codec_device {
	struct virtio_device	virtio_dev;
	struct platform_device	*pdev;

	struct v4l2_device	v4l2_dev;
	struct video_device	dec_vfd;

	struct mutex		dec_mutex;
	spinlock_t		dec_lock;


	/* a list of queues so we can dispatch IRQs */
	spinlock_t lock;

	struct mutex vq_locks[VIRTIO_CODEC_QUEUE_COUNT];
	struct virtqueue *vqs[VIRTIO_CODEC_QUEUE_COUNT];

	wait_queue_head_t out_waitq;
};

/* Convert a generic virtio device to our structure */
static inline struct virtio_codec_device *to_vc_device(struct virtio_device *virtio_dev)
{
	return container_of(virtio_dev, struct virtio_codec_device, virtio_dev);
}

struct virtio_codec_ctx {
	struct v4l2_fh			fh;
	struct virtio_codec_device	*dev;
	struct v4l2_ctrl_handler	hdl;
};

static inline struct virtio_codec_ctx *file2ctx(struct file *file)
{
	return container_of(file->private_data, struct virtio_codec_ctx, fh);
}

static int virtio_codec_open(struct file *file) {
	struct video_device *vfd = video_devdata(file);
	struct virtio_codec_device *vc_dev = video_drvdata(file);
	struct virtio_codec_ctx *ctx = NULL;
	struct v4l2_ctrl_handler *hdl;
	int rc = 0;

	DPRINT("Hi");

	if (mutex_lock_interruptible(vfd->lock))
		return -ERESTARTSYS;

	DPRINT("Hi1");
	ctx = kzalloc(sizeof(*ctx), GFP_KERNEL);
	if (!ctx) {
		rc = -ENOMEM;
		goto open_unlock;
	}

	v4l2_fh_init(&ctx->fh, video_devdata(file));
	file->private_data = &ctx->fh;

	ctx->dev = vc_dev;
	hdl = &ctx->hdl;
	v4l2_ctrl_handler_init(hdl, 4);
	if (hdl->error) {
		rc = hdl->error;
		v4l2_ctrl_handler_free(hdl);
		kfree(ctx);
		goto open_unlock;
	}

	ctx->fh.ctrl_handler = hdl;
	v4l2_ctrl_handler_setup(hdl);
	v4l2_fh_add(&ctx->fh);

open_unlock:
	mutex_unlock(vfd->lock);
	return rc;
}

static const struct v4l2_file_operations virtio_codec_fops = {
	.owner    = THIS_MODULE,
	.open     = virtio_codec_open,
	//.release  = virtio_codec_release,
	//.poll     = v4l2_m2m_fop_poll,
	.unlocked_ioctl   = video_ioctl2,
	//.mmap     = v4l2_m2m_fop_mmap,
};

static int vq_queue_out(struct virtio_codec_device *vc_dev,
			struct scatterlist *out_sg,
			struct scatterlist *in_sg,
			struct completion *finish_completion)
{
	struct virtqueue *vq = vc_dev->vqs[VIRTIO_CODEC_VQ_OUT];
	struct mutex *vq_lock = &vc_dev->vq_locks[VIRTIO_CODEC_VQ_OUT];
	struct scatterlist *sgs[] = { out_sg, in_sg };
	int ret = 0;
	DPRINT("enter");

	mutex_lock(vq_lock);
	while ((ret = virtqueue_add_sgs(vq, sgs, 1, 1, finish_completion,
					GFP_KERNEL)) == -ENOSPC) {
		DPRINT("failed to add_sgs");
		mutex_unlock(vq_lock);
                // TODO:
                //if (!wait_event_timeout(vc_dev->out_waitq, vq->num_free > 0, HZ))
		// 	return -EBUSY;
		mutex_lock(vq_lock);
	}

	DPRINT("kick");
	if (!ret)
		virtqueue_kick(vq);
	mutex_unlock(vq_lock);

	return ret;
}

static int vidioc_querycap(struct file *file, void *priv,
			   struct v4l2_capability *cap)
{
	int ret;
	struct completion finish_completion;
	struct virtio_codec_ioctl* ioctl_ctrl;
	struct scatterlist out_sg;
	struct scatterlist in_sg;

	struct virtio_codec_device *vc_dev = file2ctx(file)->dev;
	DPRINT("querycap");

	ioctl_ctrl = kzalloc(sizeof(*ioctl_ctrl), GFP_KERNEL);
	if (!ioctl_ctrl)
		return -1;

	ioctl_ctrl->flag = 42;

	init_completion(&finish_completion);
	sg_init_one(&out_sg, ioctl_ctrl, sizeof(*ioctl_ctrl));
	sg_init_one(&in_sg, ioctl_ctrl, sizeof(*ioctl_ctrl));
	DPRINT("let's send");
	ret = vq_queue_out(vc_dev, &out_sg, &in_sg, &finish_completion);
	DPRINT("sent?");
	if (ret)
		return 0;

	DPRINT("return const");
	strncpy(cap->driver, VIRTIO_CODEC_NAME, sizeof(cap->driver) - 1);
	strncpy(cap->card, VIRTIO_CODEC_NAME, sizeof(cap->card) - 1);
	snprintf(cap->bus_info, sizeof(cap->bus_info),
		 "platform:%s", VIRTIO_CODEC_NAME);
	cap->device_caps =  V4L2_CAP_STREAMING | V4L2_CAP_VIDEO_M2M;
	cap->capabilities = cap->device_caps | V4L2_CAP_DEVICE_CAPS;
	return 0;
}

static const struct v4l2_ioctl_ops virtio_codec_ioctl_ops = {
	.vidioc_querycap  = vidioc_querycap,
};

static const struct video_device virtio_codec_videodev = {
	.name     = VIRTIO_CODEC_NAME,
	.vfl_dir  = VFL_DIR_M2M,
	.fops     = &virtio_codec_fops,
	.ioctl_ops  = &virtio_codec_ioctl_ops,
	.minor    = -1,
	.release  = video_device_release_empty,
};

static void virtio_codec_release_dev(struct device *_d)
{
	struct virtio_device *vdev = dev_to_virtio(_d);
	struct virtio_codec_device *vc_dev = to_vc_device(vdev);

	/* As struct device is a kobject, it's not safe to
	 * free the memory (including the reference counter itself)
	 * until it's release callback. */
	kfree(vc_dev);
}

static void vc_get(struct virtio_device *vdev, unsigned offset,
		   void *buf, unsigned len)
{
	DPRINT("TODO");
}

static void vc_set(struct virtio_device *vdev, unsigned offset,
		   const void *buf, unsigned len)
{
	DPRINT("TODO");
}

static u8 vc_get_status(struct virtio_device *vdev)
{
	DPRINT("TODO");
	return 0;
}


static void vc_set_status(struct virtio_device *vdev, u8 status)
{
	DPRINT("TODO");
}

static void vc_reset(struct virtio_device *vdev)
{
	DPRINT("TODO");
}

static void vc_del_vqs(struct virtio_device *vdev)
{
	DPRINT("TODO");
}

bool vc_notify(struct virtqueue *vq)
{
	DPRINT("Notify");
	return true;
}

static int vc_find_vqs(struct virtio_device *vdev, unsigned nvqs,
		       struct virtqueue *vqs[],
		       vq_callback_t *callbacks[],
		       const char * const names[],
		       const bool *ctx,
		       struct irq_affinity *desc)
{
	struct virtio_codec_device *vc_dev = to_vc_device(vdev);
	int i, err;
	DPRINT("enter");

	for (i = 0; i < VIRTIO_CODEC_QUEUE_COUNT; ++i) {
		vqs[i] = vring_create_virtqueue(i, VIRTIO_CODEC_QUEUE_COUNT,
						VIRTIO_PCI_VRING_ALIGN, &vc_dev->virtio_dev,
						true, false, ctx ? ctx[i] : false,
						vc_notify, callbacks[i], names[i]);

		if (vqs[i] == NULL) {
			err = -1; //TODO
			goto out_del_vqs;
		}
	}
	DPRINT("succeed to create_virtqueue");

	return 0;
out_del_vqs:
	vc_del_vqs(vdev);
	return err;
}

static u64 vc_get_features(struct virtio_device *vdev)
{
	DPRINT("TODO");
	return 0;
}

static int vc_finalize_features(struct virtio_device *vdev)
{
	DPRINT("TODO");
	return 0;
}

static const char *vc_bus_name(struct virtio_device *vdev)
{
	struct virtio_codec_device *vc_dev = to_vc_device(vdev);
	DPRINT("TODO");
	return vc_dev->pdev->name;
}

static const struct virtio_config_ops virtio_codec_config_ops = {
	.get		= vc_get,
	.set		= vc_set,
	.get_status	= vc_get_status,
	.set_status	= vc_set_status,
	.reset		= vc_reset,
	.find_vqs	= vc_find_vqs,
	.del_vqs	= vc_del_vqs,
	.get_features	= vc_get_features,
	.finalize_features = vc_finalize_features,
	.bus_name	= vc_bus_name,
};

static void vq_in_cb(struct virtqueue *vq)
{
	DPRINT("Hi");
}

static void vq_out_cb(struct virtqueue *vq)
{
	DPRINT("Hi");
}

// Based on vicodec and virtio_pci_common
static int virtio_codec_probe(struct platform_device *pdev)
{
	int i;
	int ret;
	struct virtio_codec_device *vc_dev;
	struct video_device *vfd;
	vq_callback_t *vq_callbacks[] = { vq_in_cb, vq_out_cb };
	static const char * const vq_names[] = { "in", "out" };
	DPRINT("probe");

	/* allocate our structure and fill it out */
	vc_dev = kzalloc(sizeof(struct virtio_codec_device), GFP_KERNEL);
	if (!vc_dev)
		return -ENOMEM;

	spin_lock_init(&vc_dev->dec_lock);

	DPRINT("v4l2_device_register");
	ret = v4l2_device_register(&pdev->dev, &vc_dev->v4l2_dev);
	if (ret)
		goto err_v4l2_register;

	//TODO: INIT_WORK(&vc_dev->in_vq_work, vq_in_work_handler);
//INIT_WORK(&vc_dev->out_vq_work, vq_out_work_handler);
	//init_waitqueue_head(&vi->out_waitq);

	mutex_init(&vc_dev->dec_mutex);

	platform_set_drvdata(pdev, vc_dev);

	// Initialize video-related fields
	vc_dev->dec_vfd = virtio_codec_videodev;
	vfd = &vc_dev->dec_vfd;
	vfd->lock = &vc_dev->dec_mutex;
	vfd->v4l2_dev = &vc_dev->v4l2_dev;
	strscpy(vfd->name, "virtio_codec-dec", sizeof(vfd->name));
	v4l2_disable_ioctl(vfd, VIDIOC_ENCODER_CMD);
	v4l2_disable_ioctl(vfd, VIDIOC_TRY_ENCODER_CMD);
	video_set_drvdata(vfd, vc_dev);

	DPRINT("video_register_device");
	ret = video_register_device(vfd, VFL_TYPE_GRABBER, 0);
	if (ret) {
		v4l2_err(&vc_dev->v4l2_dev, "Failed to register video device\n");
		goto err_video_register;
	}
	v4l2_info(&vc_dev->v4l2_dev,
		  "Device registered as /dev/video%d\n", vfd->num);

	// Initialize virtio-related fievlds
	vc_dev->virtio_dev.dev.parent = &pdev->dev;
	vc_dev->virtio_dev.dev.release = virtio_codec_release_dev;
	vc_dev->pdev = pdev;

	vc_dev->virtio_dev.id.vendor = PCI_VENDOR_ID_REDHAT_QUMRANET;
	vc_dev->virtio_dev.id.device = 0x1040 + VIRTIO_ID_CODEC;
	vc_dev->virtio_dev.config = &virtio_codec_config_ops;

	spin_lock_init(&vc_dev->lock);

	DPRINT("register_virtio_device");
	ret = register_virtio_device(&vc_dev->virtio_dev);
	if (ret)
		goto err_virtio_register;

	// From virtio_wl
	for (i = 0; i < VIRTIO_CODEC_QUEUE_COUNT; i++)
		mutex_init(&vc_dev->vq_locks[i]);

	ret = virtio_find_vqs(&vc_dev->virtio_dev, VIRTIO_CODEC_QUEUE_COUNT,
			      vc_dev->vqs, vq_callbacks, vq_names, NULL);
	if (ret) {
		pr_err("virtio_codec: failed to find virtio codec queues: %d\n",
			ret);
		goto err_find_vqs;
	}

	return 0;

err_find_vqs:
	unregister_virtio_device(&vc_dev->virtio_dev);
err_virtio_register:
	video_unregister_device(&vc_dev->dec_vfd);
err_video_register:
	v4l2_device_unregister(&vc_dev->v4l2_dev);
err_v4l2_register:
	kfree(vc_dev);

	return ret;
}

static int virtio_codec_remove(struct platform_device *pdev)
{
	return 0;
}

static struct platform_device virtio_codec_pdev = {
	.name     = VIRTIO_CODEC_NAME,
	.dev.release  = virtio_codec_dev_release,
};

static struct platform_driver virtio_codec_pdrv = {
	.probe    = virtio_codec_probe,
	.remove     = virtio_codec_remove,
	.driver     = {
		.name   = VIRTIO_CODEC_NAME,
	},
};

static void __exit virtio_codec_exit(void)
{
	printk("virtio_codec: exit");
	platform_driver_unregister(&virtio_codec_pdrv);
	platform_device_unregister(&virtio_codec_pdev);
}

static int __init virtio_codec_init(void)
{
	int ret;
	printk("virtio_codec: init");

	ret = platform_device_register(&virtio_codec_pdev);
	if (ret)
		return ret;

	ret = platform_driver_register(&virtio_codec_pdrv);
	if (ret)
		platform_device_unregister(&virtio_codec_pdev);

	printk("virtio_codec: init: registered");
	return ret;
}

module_init(virtio_codec_init);
module_exit(virtio_codec_exit);
