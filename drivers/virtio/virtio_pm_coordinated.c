// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (C) 2022 Semihalf
 */

#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

#include <linux/module.h>
#include <linux/virtio.h>
#include <linux/virtio_config.h>
#include <linux/virtio_ids.h>
#include <linux/virtio_pipe.h>
#include <linux/virtio_pm_coordinated.h>

#include <uapi/linux/virtio_pipe.h>

struct virtio_pm_coordinated_dev {
	struct device		*dev;
	struct virtio_device	*vdev;
	struct virtio_pipe	*vpipe;
};

/* Only one instance (by design) over which all devices are sending requests using unique ID */
static struct virtio_pm_coordinated_dev *pipe;

#define INIT_REQ_BASE(rtype, dev_id, reqlen, resplen) {				\
	.hdr.backend_type = VIRTIO_PIPE_PCI_PM_COORDINATED,			\
	.hdr.uid = (dev_id),							\
	.hdr.index = 0,								\
	.hdr.req_len = (reqlen) + sizeof(struct virtio_pipe_pm_coord_hdr),	\
	.hdr.resp_len = (resplen) + sizeof(struct virtio_pipe_resp_status),	\
	.hdr_pm.req_type = (rtype),						\
}

int virtio_pci_pm_coord_send_op(int dev_id, int op_code, bool can_wakeup, bool may_wakeup)
{
	struct virtio_pipe_pm_op msg = INIT_REQ_BASE(VIRTIO_PIPE_PCI_PM_COORDINATED_OPS,
						     dev_id,
						     sizeof(op_code) + sizeof(uint32_t),
						     0);
	int ret;

	if (!pipe) {
		pr_err("Virtio PM not instantiated!\n");
		return -ENODEV;
	}

	msg.op = op_code;
	msg.flags |= can_wakeup ? VIRTIO_PIPE_PCI_PM_FLAG_CAN_WAKEUP : 0;
	msg.flags |= may_wakeup ? VIRTIO_PIPE_PCI_PM_FLAG_MAY_WAKEUP : 0;

	ret = virtio_pipe_send_req_sync(pipe->vpipe, &msg, sizeof(msg));
	return WARN_ON(ret != -ENODEV ? ret : 0);
}

int virtio_pci_pm_coord_get_current_state(int dev_id, pci_power_t *state)
{
	struct virtio_pipe_pm_state msg = INIT_REQ_BASE(VIRTIO_PIPE_PCI_PM_COORDINATED_STATE,
						     dev_id,
						     0,
						     sizeof(*state));
	int ret;

	if (!pipe) {
		pr_err("Virtio PM not instantiated!\n");
		return -ENODEV;
	}

	ret = virtio_pipe_send_req_sync(pipe->vpipe, &msg, sizeof(msg));
	if (!ret)
		*state = (pci_power_t)msg.state;
	return WARN_ON(ret);
}

#define INIT_REQ_BASE_ACPI(rtype, reqlen, resplen) {				\
	.hdr.backend_type = VIRTIO_PIPE_ACPI_PM_COORDINATED,			\
	.hdr.index = 0,								\
	.hdr.req_len = (reqlen) + sizeof(struct virtio_pipe_pm_coord_hdr),	\
	.hdr.resp_len = (resplen) + sizeof(struct virtio_pipe_resp_status),	\
	.hdr_pm.req_type = (rtype),						\
}

int virtio_acpi_pm_coord_send_op(const char *d_name, int op_code, bool can_wakeup, bool may_wakeup)
{
	struct virtio_pipe_pm_op msg = INIT_REQ_BASE_ACPI(VIRTIO_PIPE_PCI_PM_COORDINATED_OPS,
						     sizeof(op_code) + sizeof(uint32_t),
						     0);
	int ret;

	if (!pipe) {
		pr_err("Virtio PM not instantiated!\n");
		return -ENODEV;
	}

	strscpy(msg.hdr.dev_name, d_name, sizeof(msg.hdr.dev_name));

	msg.op = op_code;
	msg.flags |= can_wakeup ? VIRTIO_PIPE_PCI_PM_FLAG_CAN_WAKEUP : 0;
	msg.flags |= may_wakeup ? VIRTIO_PIPE_PCI_PM_FLAG_MAY_WAKEUP : 0;

	ret = virtio_pipe_send_req_sync(pipe->vpipe, &msg, sizeof(msg));

	return WARN_ON(ret != -ENODEV ? ret : 0);
}

static int virtio_pm_coordinated_probe(struct virtio_device *vdev)
{
	struct device *dev = &vdev->dev;
	struct virtio_pm_coordinated_dev *p;

	if (WARN(pipe, "Virtio PM driver already initialized, one instance permitted !"))
		return -EEXIST;

	p = devm_kzalloc(dev, sizeof(*p), GFP_KERNEL);
	if (!p)
		return -ENOMEM;

	p->vdev = vdev;
	p->dev = dev;
	p->vpipe = virtio_pipe_init_simple(vdev);
	if (IS_ERR(p->vpipe))
		return PTR_ERR(p->vpipe);

	vdev->priv = p;
	pipe = p;
	return 0;
}

static void virtio_pm_coordinated_remove(struct virtio_device *vdev)
{
	virtio_pipe_deinit(vdev);
}

static void virtio_pm_coordinated_config_changed(struct virtio_device *vdev)
{
	dev_dbg(&vdev->dev, "config changed\n");
}

static struct virtio_device_id id_table[] = {
	{ VIRTIO_ID_PM_COORDINATED, VIRTIO_DEV_ANY_ID },
	{ 0 },
};

static unsigned int features[] = {
};

static struct virtio_driver virtio_pm_coordinated_drv = {
	.driver.name		= KBUILD_MODNAME,
	.driver.owner		= THIS_MODULE,
	.id_table		= id_table,
	.feature_table		= features,
	.feature_table_size	= ARRAY_SIZE(features),
	.probe			= virtio_pm_coordinated_probe,
	.remove			= virtio_pm_coordinated_remove,
	.config_changed		= virtio_pm_coordinated_config_changed,
};

module_virtio_driver(virtio_pm_coordinated_drv);

MODULE_VERSION("0.0.1");
MODULE_LICENSE("GPL v2");
MODULE_AUTHOR("Tomasz Nowicki <tn@semihalf.com>");
MODULE_DESCRIPTION("Virtio PM coordinated driver");
