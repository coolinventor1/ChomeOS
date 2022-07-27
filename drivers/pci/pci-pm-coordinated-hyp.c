// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (C) 2022 - Semihalf
 * Author: Tomasz Nowicki <tn@semihalf.com>
 */

#include <linux/manatee.h>
#include <linux/pci.h>
#include <linux/pm_domain.h>
#include <linux/slab.h>
#include <linux/types.h>
#include <linux/vhost_pipe.h>
#include <linux/virtio_pipe.h>

#include <uapi/linux/virtio_pipe.h>

struct pci_pm_coord_allow_drv {
	struct list_head	list;
	struct pci_driver	*pci_drv;
};

struct pci_pm_coord_dev {
	struct vhost_dev	*vhost;
	struct list_head	node;
	u32			uid;
	u32			idx;
};

typedef int (*pm_callback_t)(struct device *);

static LIST_HEAD(pci_pm_coord_dev_list);
static DEFINE_SPINLOCK(pci_pm_coord_dev_lock);
static LIST_HEAD(pci_pm_coord_allow_drv_list);
static DEFINE_SPINLOCK(pci_pm_coord_allow_drv_lock);

static DEFINE_IDR(pci_pm_coord_dev_idr);
static DEFINE_MUTEX(pci_pm_coord_dev_mutex);

static int pci_pm_coord_alloc_uid(struct pci_dev *pdev, int uid)
{
	int ret_uid;

	mutex_lock(&pci_pm_coord_dev_mutex);
	ret_uid = idr_alloc(&pci_pm_coord_dev_idr, pdev, uid, uid + 1, GFP_KERNEL);
	mutex_unlock(&pci_pm_coord_dev_mutex);
	return ret_uid;
}

static int pci_pm_coord_release_uid(int uid)
{
	struct device *dev;

	mutex_lock(&pci_pm_coord_dev_mutex);
	dev = idr_remove(&pci_pm_coord_dev_idr, uid);
	mutex_unlock(&pci_pm_coord_dev_mutex);

	return dev == NULL ? -ENOENT : 0;
}

int pci_pm_coord_register_allowed_drv(struct pci_driver *pci_drv)
{
	struct pci_pm_coord_allow_drv *drv;

	drv = kzalloc(sizeof(*drv), GFP_ATOMIC);
	if (WARN_ON(!drv))
		return -ENOMEM;

	drv->pci_drv = pci_drv;

	spin_lock(&pci_pm_coord_allow_drv_lock);
	list_add_tail(&drv->list, &pci_pm_coord_allow_drv_list);
	spin_unlock(&pci_pm_coord_allow_drv_lock);

	return 0;
}

void pci_pm_coord_unregister_allowed_drv(struct pci_driver *pci_drv)
{
	struct pci_pm_coord_allow_drv *drv, *tmp;

	spin_lock(&pci_pm_coord_allow_drv_lock);
	list_for_each_entry_safe(drv, tmp, &pci_pm_coord_allow_drv_list, list) {
		if (drv->pci_drv == pci_drv) {
			list_del(&drv->list);
			kfree(drv);
			break;
		}
	}
	spin_unlock(&pci_pm_coord_allow_drv_lock);
}

static struct pci_pm_coord_allow_drv *pci_pm_coord_check_allowed_drv(struct pci_driver *pci_drv)
{
	struct pci_pm_coord_allow_drv *drv;

	spin_lock(&pci_pm_coord_allow_drv_lock);
	list_for_each_entry(drv, &pci_pm_coord_allow_drv_list, list) {
		if (drv->pci_drv == pci_drv) {
			spin_unlock(&pci_pm_coord_allow_drv_lock);
			return drv;
		}
	}
	spin_unlock(&pci_pm_coord_allow_drv_lock);

	return NULL;
}

int pci_pm_coord_enable(struct pci_dev *pdev)
{
	__be32 dev_id = pci_pm_coord_alloc_uid(pdev, pci_dev_id(pdev));

	if (dev_id < 0) {
		WARN(1, "%s: couldn't get idr\n", __func__);
		return dev_id == -ENOSPC ? -EBUSY : dev_id;
	}

	return 0;
}

void pci_pm_coord_disable(struct pci_dev *pdev)
{
	pci_pm_coord_release_uid(pci_dev_id(pdev));
}

static int pci_pm_coord_create_dev(struct vhost_pipe_info *info)
{
	struct pci_pm_coord_dev *vdev = kzalloc(sizeof(*vdev), GFP_KERNEL);

	if (!vdev)
		return -ENOMEM;

	vdev->vhost = info->vhost;
	vdev->uid = info->uid;
	vdev->idx = info->idx;
	list_add_tail(&vdev->node, &pci_pm_coord_dev_list);
	return 0;
}

static struct pci_pm_coord_dev *pci_pm_coord_find_dev(struct vhost_dev	*vhost, unsigned int uid,
						      unsigned int idx)
{
	struct pci_pm_coord_dev *vdev = NULL, *curr;

	list_for_each_entry(curr, &pci_pm_coord_dev_list, node) {
		if (curr->vhost == vhost && curr->uid == uid && curr->idx == idx) {
			vdev = curr;
			break;
		}
	}
	return vdev;
}

static void pci_pm_coord_remove_dev(struct vhost_pipe_info *info)
{
	struct pci_pm_coord_dev *vdev, *tmp;

	list_for_each_entry_safe(vdev, tmp, &pci_pm_coord_dev_list, node) {
		if (vdev->vhost == info->vhost && vdev->uid == info->uid &&
		    vdev->idx == info->idx) {
			list_del(&vdev->node);
			kfree(vdev);
			break;
		}
	}
}

static int pci_pm_coord_register_dev(struct vhost_pipe_info *info)
{
	struct pci_pm_coord_dev *vdev;
	bool add = !!info->add;
	struct pci_dev *pdev;
	int ret = 0;

	if (info->backend_type != VIRTIO_PIPE_PCI_PM_COORDINATED) {
		pr_err("Unsupported device type\n");
		return -EINVAL;
	}

	/* Check if PCI devices entered PM coordinated state */
	mutex_lock(&pci_pm_coord_dev_mutex);
	pdev = idr_find(&pci_pm_coord_dev_idr, info->uid);
	mutex_unlock(&pci_pm_coord_dev_mutex);
	if (!pdev)
		return -ENXIO;

	spin_lock(&pci_pm_coord_dev_lock);

	vdev = pci_pm_coord_find_dev(info->vhost, info->uid, info->idx);
	/*
	 * Return with error if:
	 * 1. We are registering but the same device already exist or
	 * 2. We are deregistering but such a device does not exist.
	 */
	if ((add && vdev) || (!add && !vdev)) {
		ret = vdev ? -EEXIST : -ENXIO;
		goto out;
	}

	if (add)
		ret = pci_pm_coord_create_dev(info);
	else
		pci_pm_coord_remove_dev(info);
out:
	spin_unlock(&pci_pm_coord_dev_lock);
	return ret;
}

static int pci_pm_coord_resp(struct vhost_pipe_req *req, int errno, int vhost_err)
{
	VPIPE_STATUS_LOAD(req, (uint8_t)vhost_err);
	return errno;
}

static int pci_pm_coord_handle_req_ops(struct pci_dev *pdev, struct vhost_pipe_req *req)
{
	struct virtio_pipe_pm_op *req_pm = (struct virtio_pipe_pm_op *)req->vq_req;
	pm_callback_t callback = NULL;
	const struct dev_pm_ops *ops;
	bool can_wakeup, may_wakeup;
	struct device *dev;
	int ret = 0;

	if (req_pm->hdr.req_len < (sizeof(*req_pm) - VPIPE_HDR_SZ -
	    sizeof(struct virtio_pipe_resp_status)))
		return -EINVAL;

	can_wakeup = !!(req_pm->flags & VIRTIO_PIPE_PCI_PM_FLAG_CAN_WAKEUP);
	may_wakeup = !!(req_pm->flags & VIRTIO_PIPE_PCI_PM_FLAG_MAY_WAKEUP);

	pci_cfg_access_lock(pdev);
	device_lock(&pdev->dev);
	dev = &pdev->dev;

	if (!dev->bus || !dev->bus->pm) {
		ret = -ENODEV;
		goto unlock;
	}
	ops = dev->bus->pm;


	if (can_wakeup) {
		if (!device_can_wakeup(dev))
			device_set_wakeup_capable(dev, true);
		if (may_wakeup && !device_may_wakeup(dev))
			device_wakeup_enable(dev);
		else if (!may_wakeup && device_may_wakeup(dev))
			device_wakeup_disable(dev);
	} else {
		if (device_may_wakeup(dev))
			device_wakeup_disable(dev);
		if (device_can_wakeup(dev))
			device_set_wakeup_capable(dev, false);
	}

	switch (req_pm->op) {
#ifdef CONFIG_SUSPEND
	case VIRTIO_PIPE_PM_OP_PREPARE:
		callback = ops->prepare;
		break;
	case VIRTIO_PIPE_PM_OP_SUSPEND:
		callback = ops->suspend;
		break;
	case VIRTIO_PIPE_PM_OP_SUSPEND_LATE:
		callback = ops->suspend_late;
		break;
	case VIRTIO_PIPE_PM_OP_SUSPEND_NOIRQ:
		callback = ops->suspend_noirq;
		break;
	case VIRTIO_PIPE_PM_OP_RESUME:
		callback = ops->resume;
		break;
	case VIRTIO_PIPE_PM_OP_RESUME_EARLY:
		callback = ops->resume_early;
		break;
	case VIRTIO_PIPE_PM_OP_RESUME_NOIRQ:
		callback = ops->resume_noirq;
		break;
#endif
	case VIRTIO_PIPE_PM_OP_RPM_SUSPEND:
		callback = ops->runtime_suspend;
		break;
	case VIRTIO_PIPE_PM_OP_RPM_RESUME:
		callback = ops->runtime_resume;
		break;
	case VIRTIO_PIPE_PM_OP_RPM_IDLE:
		callback = ops->runtime_idle;
		break;
	default:
		/* Special case */
		if (VIRTIO_PIPE_PM_OP_COMPLETE && ops->complete) {
			ops->complete(dev);
			ret = 0;
			goto unlock;
		} else {
			ret = -EINVAL;
			dev_err(dev, "%s: unknown id %u\n", __func__, req_pm->op);
		}
	}

	if (callback)
		ret = callback(dev);

unlock:
	device_unlock(&pdev->dev);
	pci_cfg_access_unlock(pdev);
	return ret;
}

static int pci_pm_coord_handle_req_state(struct pci_dev *pdev, struct vhost_pipe_req *req)
{
	int err;

	pci_cfg_access_lock(pdev);
	device_lock(&pdev->dev);
	err = VPIPE_RESP_LOAD(req, pdev->current_state);
	device_unlock(&pdev->dev);
	pci_cfg_access_unlock(pdev);
	return err;
}

static int pci_pm_coord_handle_req(struct vhost_pipe_req *req)
{
	struct virtio_vpipe_req_hdr *hdr = VPIPE_HDR(req->vq_req);
	struct virtio_pipe_pm_coord_hdr *hdr_pm;
	struct pci_pm_coord_dev *vdev;
	struct pci_dev *pdev;
	int ret = 0;

	if (hdr->req_len < sizeof(*hdr_pm))
		return pci_pm_coord_resp(req, -EINVAL, VIRTIO_PIPE_S_INVAL);

	if (hdr->backend_type != VIRTIO_PIPE_PCI_PM_COORDINATED) {
		pr_err("Unsupported backend type\n");
		return pci_pm_coord_resp(req, -EINVAL, VIRTIO_PIPE_S_UNSUPP);
	}

	/* op calls are only allowed for devices that are skipped during normal PM */
	mutex_lock(&pci_pm_coord_dev_mutex);
	pdev = idr_find(&pci_pm_coord_dev_idr, hdr->uid);
	mutex_unlock(&pci_pm_coord_dev_mutex);
	if (!pdev)
		return pci_pm_coord_resp(req, 0, VIRTIO_PIPE_S_NODEV);

	vdev = pci_pm_coord_find_dev(req->vhost, hdr->uid, hdr->index);
	if (!vdev) {
		dev_err(&pdev->dev, "PCI device did not registered, UID: 0x%x\n", hdr->uid);
		return pci_pm_coord_resp(req, -ENXIO, VIRTIO_PIPE_S_UNREG);
	}

	hdr_pm = (struct virtio_pipe_pm_coord_hdr *)(hdr + 1);
	switch (hdr_pm->req_type) {
	case VIRTIO_PIPE_PCI_PM_COORDINATED_OPS:
		ret = pci_pm_coord_handle_req_ops(pdev, req);
		break;
	case VIRTIO_PIPE_PCI_PM_COORDINATED_STATE:
		ret = pci_pm_coord_handle_req_state(pdev, req);
		break;
	default:
		ret = -EINVAL;
		dev_err(&pdev->dev, "Unknown request type %u for backend %u\n",
			hdr_pm->req_type, hdr->backend_type);
	}

	return pci_pm_coord_resp(req, ret, ret ? VIRTIO_PIPE_S_IOERR : 0);

}

static inline int pci_pm_domain_dummy_func(struct device *dev) { return 0; }
static inline void pci_pm_domain_dummy_void_func(struct device *dev) {}
static struct dev_pm_domain manatee_hyp_pci_dev_pm_ops = {
	.ops = {
		.prepare = pci_pm_domain_dummy_func,
		.complete = pci_pm_domain_dummy_void_func,
		.suspend = pci_pm_domain_dummy_func,
		.suspend_late = pci_pm_domain_dummy_func,
		.resume = pci_pm_domain_dummy_func,
		.resume_early = pci_pm_domain_dummy_func,
		.suspend_noirq = pci_pm_domain_dummy_func,
		.resume_noirq = pci_pm_domain_dummy_func,
		.runtime_suspend = pci_pm_domain_dummy_func,
		.runtime_resume = pci_pm_domain_dummy_func,
		.runtime_idle = pci_pm_domain_dummy_func,
	},
};

static void pci_pm_coord_pm_detach(struct device *dev, bool power_off)
{
	dev_pm_domain_set(dev, NULL);
}

int pci_pm_coord_probe_hyp(struct device *dev, struct pci_driver *drv)
{
	if (!manatee_hyp_domain() || pci_pm_coord_check_allowed_drv(drv) == NULL)
		return -ENXIO;

	dev_pm_domain_set(dev, &manatee_hyp_pci_dev_pm_ops);
	dev->pm_domain->detach = pci_pm_coord_pm_detach;
	return 0;
}

static const struct vhost_pipe_device_ops pm_coord_ops = {
	.register_dev	= pci_pm_coord_register_dev,
	.handle_req	= pci_pm_coord_handle_req,
};

static int __init pci_pm_coord_init(void)
{
	vhost_pipe_register_backend(VIRTIO_PIPE_PCI_PM_COORDINATED, &pm_coord_ops);
	return 0;
}

subsys_initcall(pci_pm_coord_init);
