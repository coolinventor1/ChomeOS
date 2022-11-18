// SPDX-License-Identifier: GPL-2.0
/*
 * IPU PSYS KCAM
 *
 * Copyright (C) 2022 Google LLC
 */

#include <linux/cam/cam-device.h>
#include <linux/cam/cam-entity.h>
#include <linux/dma-buf.h>
#include <linux/rhashtable.h>
#include <linux/anon_inodes.h>

#include <uapi/linux/cam.h>
#include <uapi/linux/ipu-psys.h>

#include "ipu.h"
#include "ipu-bus.h"
#include "ipu-psys.h"
#include "ipu-cpd.h"


static struct ipu_psys_fh *kcam_psys_open(struct ipu_psys *psys)
{
	struct ipu_psys_fh *fh;
	int rval;

	fh = kzalloc(sizeof(*fh), GFP_KERNEL);
	if (!fh)
		return ERR_PTR(-ENOMEM);

	fh->psys = psys;

	mutex_init(&fh->mutex);
	INIT_LIST_HEAD(&fh->bufmap);
	init_waitqueue_head(&fh->wait);

	rval = ipu_psys_fh_init(fh);
	if (rval)
		goto fh_init_failed;

	mutex_lock(&psys->mutex);
	list_add_tail(&fh->list, &psys->fhs);
	mutex_unlock(&psys->mutex);

	return fh;

fh_init_failed:
	mutex_destroy(&fh->mutex);
	kfree(fh);

	return ERR_PTR(rval);
}

static void kcam_psys_release(struct ipu_psys *psys, struct ipu_psys_fh *fh)
{
	struct ipu_psys_kbuffer *kbuf, *kbuf0;
	struct dma_buf_attachment *db_attach;

	mutex_lock(&fh->mutex);
	/* clean up buffers */
	if (!list_empty(&fh->bufmap)) {
		list_for_each_entry_safe(kbuf, kbuf0, &fh->bufmap, list) {
			list_del(&kbuf->list);
			db_attach = kbuf->db_attach;

			/* Unmap and release buffers */
			if (kbuf->dbuf && db_attach) {

				ipu_psys_kbuf_unmap(kbuf);
			} else {
				if (db_attach)
					ipu_psys_put_userpages(db_attach->priv);
				kfree(kbuf);
			}
		}
	}
	mutex_unlock(&fh->mutex);

	mutex_lock(&psys->mutex);
	list_del(&fh->list);

	mutex_unlock(&psys->mutex);
	ipu_psys_fh_deinit(fh);

	mutex_lock(&psys->mutex);
	if (list_empty(&psys->fhs))
		psys->power_gating = 0;
	mutex_unlock(&psys->mutex);
	mutex_destroy(&fh->mutex);
	kfree(fh);
}

static void *ipu6_kcam_instance_create(void *dev)
{
	struct ipu_bus_device *adev = dev;
	struct ipu_device *isp = adev->isp;
	struct ipu_psys *psys = ipu_bus_get_drvdata(adev);
	struct ipu_psys_fh *fh;

	if (isp->flr_done)
		return NULL;

	fh = kcam_psys_open(psys);
	if (IS_ERR(fh)) {
		dev_info(&adev->dev, "kcam_psys_open failed\n");
		return NULL;
	}

	return fh;
}

static void ipu6_kcam_instance_destroy(void *dev, void *instance_data)
{
	struct ipu_bus_device *adev = dev;
	struct ipu_psys *psys = ipu_bus_get_drvdata(adev);
	struct ipu_psys_fh *fh = instance_data;

	kcam_psys_release(psys, fh);
}

static int ipu6_kcam_instance_read(void *dev,
				   struct cam_obj_instance *instance,
				   struct cam_read_instruction *inst)
{
	struct ipu_bus_device *adev = dev;
	union {
		struct ipu_psys_capability caps;
		struct ipu_psys_event ev;
	} karg;
	struct ipu_psys_fh *fh = cam_instance_driver_data(instance);
	void __user *up = (void __user *)inst->ptr;
	unsigned int cmd = inst->reg;
	int err = 0;

	if (!fh)
		return -EINVAL;

	if (_IOC_SIZE(cmd) > sizeof(karg))
		return -ENOTTY;

	switch (cmd) {
	case IPU_IOC_QUERYCAP:
		karg.caps = fh->psys->caps;
		break;
	case IPU_IOC_DQEVENT:
		// dev_info(&adev->dev, "dqevent\n");
		err = ipu_ioctl_dqevent(&karg.ev, fh, 0);
		break;
	default:
		dev_err(&adev->dev, "unsupported reg for read %x\n", cmd);
		err = -ENOTTY;
	}

	if (err)
		return err;

	if (copy_to_user(up, &karg, _IOC_SIZE(cmd)))
		return -EFAULT;

	return 0;
}

static int ipu6_kcam_instance_write(void *dev,
				    struct cam_obj_instance *instance,
				    struct cam_write_instruction *inst)
{
	struct ipu_bus_device *adev = dev;
	union {
		struct ipu_psys_buffer buf;
		struct ipu_psys_command cmd;
		struct ipu_psys_manifest m;
	} karg;
	struct ipu_psys_fh *fh;
	void __user *up = (void __user *)inst->ptr;
	unsigned int cmd = inst->reg;
	bool copy = (cmd != IPU_IOC_MAPBUF && cmd != IPU_IOC_UNMAPBUF);
	bool expecting_signal = false;
	int err = 0;

	if (!cam_instance_get(instance)) {
		return -EINVAL;
	}

	fh = cam_instance_driver_data(instance);
	if (!fh) {
		err = -EINVAL;
		goto put_instance;
	}

	if (copy) {
		if (_IOC_SIZE(cmd) > sizeof(karg)) {
			err = -ENOTTY;
			goto put_instance;
		}

		if (_IOC_DIR(cmd) & _IOC_WRITE) {
			err = copy_from_user(&karg, up, _IOC_SIZE(cmd));
			if (err) {
				err = -EFAULT;
				goto put_instance;
			}
		}
	}

	switch (cmd) {
	case IPU_IOC_MAPBUF:
		// dev_info(&adev->dev, "mapbuf\n");
		err = ipu_psys_mapbuf(inst->ptr, fh);
		break;
	case IPU_IOC_UNMAPBUF:
		// dev_info(&adev->dev, "unmapbuf\n");
		err = ipu_psys_unmapbuf(inst->ptr, fh);
		break;
	case IPU_IOC_GETBUF:
		// dev_info(&adev->dev, "getbuf\n");
		err = ipu_psys_getbuf(&karg.buf, fh);
		break;
	case IPU_IOC_PUTBUF:
		// dev_info(&adev->dev, "putbuf\n");
		err = ipu_psys_putbuf(&karg.buf, fh);
		break;
	case IPU_IOC_QCMD:
		// dev_info(&adev->dev, "qcmd\n");
		expecting_signal = true;
		err = ipu_psys_kcmd_new(&karg.cmd, fh, instance);
		break;
	case IPU_IOC_GET_MANIFEST:
		// dev_info(&adev->dev, "getmanifest\n");
		err = ipu_get_manifest(&karg.m, fh);
		break;
	default:
		dev_err(&adev->dev, "unsupported reg for write\n");
		err = -ENOTTY;
	}

	if (!expecting_signal) {
		cam_instance_put(instance);
	}

	if (copy && _IOC_DIR(cmd) & _IOC_READ)
		if (copy_to_user(up, &karg, _IOC_SIZE(cmd)))
			return -EFAULT;

	if (err)
		return err;

	return 0;

put_instance:
	cam_instance_put(instance);
	return err;
}

static struct device *ipu6_kcam_device(void *dev)
{
	struct ipu_bus_device *adev = dev;
	return &adev->dev;
}

static struct cam_entity_ops kcam_entity_ops = {
	.instance_read		= ipu6_kcam_instance_read,
	.instance_write		= ipu6_kcam_instance_write,
	.device			= ipu6_kcam_device,
	.instance_create	= ipu6_kcam_instance_create,
	.instance_destroy	= ipu6_kcam_instance_destroy,
};

int ipu_kcam_init(struct ipu_bus_device *adev, unsigned int minor)
{
	struct cam_device *kcam;
	struct cam_obj_entity *kcam_entity;
	struct cam_obj_event *kcam_event;
	struct ipu_psys *psys;
	u32 entries;
	int ret;

	dev_info(&adev->dev, "adding kcam entity");
	kcam = cam_device_get();
	if (!kcam) {
		dev_err(&adev->dev, "%s: kcam device initialization failed\n",
			__func__);
		return -ENOMEM;
	}

	psys = ipu_bus_get_drvdata(adev);
	entries = ipu_cpd_pkg_dir_get_num_entries(psys->pkg_dir);
	kcam_entity = cam_entity_register(kcam,
				        CAM_OBJ_ID_ROOT,
				        adev,
				        &kcam_entity_ops,
					entries,
				        "PSYS%d",
					minor);
	if (!kcam_entity) {
		ret = -ENOMEM;
		goto out_kcam_put;
	}

	kcam_event = cam_event_register(kcam,
					cam_entity_id(kcam_entity),
					"PSYS%d",
					minor);

	if (!kcam_event) {
		ret = -ENOMEM;
		goto out_kcam_unregister_entity;
	}

	psys->kcam = kcam;
	psys->kcam_entity = kcam_entity;
	psys->kcam_event = kcam_event;

	cam_device_put(kcam);
	//dev_info(&adev->dev, "success");

	return 0;

out_kcam_unregister_entity:
	cam_entity_unregister(kcam_entity);

out_kcam_put:
	cam_device_put(kcam);
	dev_info(&adev->dev, "failure");
	return ret;
}

void ipu_kcam_exit(struct ipu_bus_device *adev)
{
	struct ipu_psys *psys;

	psys = ipu_bus_get_drvdata(adev);
	cam_entity_unregister(psys->kcam_entity);
	cam_event_unregister(psys->kcam_event);
}
