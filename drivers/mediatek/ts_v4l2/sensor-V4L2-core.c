/*
 * Flashlight Core
 *
 * Copyright (C) 2015 MediaTek Inc.
 *
 * Author: Simon Wang <Simon-TCH.Wang@mediatek.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */

#define pr_fmt(fmt) KBUILD_MODNAME ": %s: " fmt, __func__

#include <linux/types.h>
#include <linux/init.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/device.h>
#include <linux/platform_device.h>
#include <linux/cdev.h>
#include <linux/uaccess.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/list.h>
#include <linux/errno.h>
#include <linux/slab.h>
#include <linux/string.h>

#include <media/v4l2-ioctl.h>
#include <media/v4l2-ctrls.h>
#include <media/v4l2-device.h>
#include <media/v4l2-subdev.h>
//#include <media/v4l2-of.h>
#include <linux/of_graph.h>
#include <media/v4l2-common.h>
#include <media/media-entity.h>
#include <media/v4l2-async.h>


#ifdef CONFIG_COMPAT
#include <linux/compat.h>
#endif

#include "sensor-V4L2-core.h"

//#include "mach/upmu_sw.h" /* PT */

#ifdef CONFIG_MTK_FLASHLIGHT_DLPT
#include "mtk_pbm.h" /* DLPT */
#endif


/******************************************************************************
 * Definition
 *****************************************************************************/
#if 0
#define ctrl_to_v4l2_flash(_ctrl)	\
		container_of(_ctrl->handler, struct flashlight_v4l2_device_id, flash_ctrls_hdl)

#define ctrl_to_v4l2_flash_dev(_ctrl)	\
		container_of(_ctrl->handler, struct flashlight_v4l2_dev, dev_id.flash_ctrls_hdl)
#endif
//#define V4L2_CID_FLASH_TYPE_ID		(V4L2_CID_FLASH_CLASS_BASE + 0x1101)
//#define V4L2_CID_FLASH_CT_ID		(V4L2_CID_FLASH_CLASS_BASE + 0x1102) //V4L2_CID_FLASH_CLASS_BASE  V4L2_CID_USER_BASE

#define V4L2_FLASHCORE_NAME "sensor-v4l2-1"

static int debug = 1;
module_param(debug, int, 0644);
MODULE_PARM_DESC(debug, "Debug level (0-2)");


static int
fl_async_bound(struct v4l2_async_notifier *notifier,
		 struct v4l2_subdev *subdev,
		 struct v4l2_async_subdev *asd)
{
	pr_err("fl_async_bound\n");
	//pfdev->video_dev.tvnorms |= sdinfo->inputs[0].std;
    pr_err("fl_async_bound-\n");
	return 0;
}

static int fl_probe_complete(struct sensor_v4l2_device *vpfe)
{
	//struct video_device *vdev;
	//struct vb2_queue *q;
	int err;
    struct v4l2_subdev *sd;

    pr_err("fl_probe_complete + \n");
    pr_err("@@7 \n");
	//spin_lock_init(&vpfe->dma_queue_lock);
	//mutex_init(&vpfe->lock);

	//vpfe->fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;

	/* set first sub device as current one */
	//vpfe->current_subdev = &vpfe->cfg->sub_devs[0];

    err = v4l2_device_register_subdev_nodes(&vpfe->v4l2_dev);
	if (err) {
		pr_err(
			"Unable to v4l2_device_register_subdev_nodes \n");
		goto probe_out;
	}
	list_for_each_entry(sd, &vpfe->v4l2_dev.subdevs, list) {
		if (!(sd->flags & V4L2_SUBDEV_FL_HAS_DEVNODE))
			continue;
#if defined(CONFIG_MEDIA_CONTROLLER)
        sd->entity.name = video_device_node_name(sd->devnode);
        pr_err("sd->entity.name %s \n", sd->entity.name);
#endif
	}


    pr_err("fl_probe_complete - \n");
    pr_err("@@9 \n");
	return 0;
probe_out:
	v4l2_device_unregister(&vpfe->v4l2_dev);
	return err;
}

static int fl_async_complete(struct v4l2_async_notifier *notifier)
{
	struct sensor_v4l2_device *pfdev = container_of(notifier->v4l2_dev,
					struct sensor_v4l2_device, v4l2_dev);

	return fl_probe_complete(pfdev);
}


static struct v4l2_async_subdev *
mtk_get_pdata(struct platform_device *pdev, struct sensor_v4l2_device *pfdev)
{
	struct device_node *endpoint = NULL;
	//struct v4l2_of_endpoint bus_cfg;
	//struct vpfe_subdev_info *sdinfo;
	//struct vpfe_config *pdata;
	struct v4l2_async_subdev *pdata[ISP_MAX_SUBDEVS];
	struct v4l2_async_notifier *notifier;
	//unsigned int flags;
	unsigned int i;
	//int err;

	dev_dbg(&pdev->dev, "vpfe_get_pdata\n");

	if (!IS_ENABLED(CONFIG_OF) || !pdev->dev.of_node)
    {
        pr_err("pdev->dev.of_node %p \n", pdev->dev.of_node);
		return pdev->dev.platform_data;
    }

	notifier = &pfdev->notifier;
    //pr_err("size %d, %d \n", sizeof(pdata[8]), sizeof(*pdata));

	for (i = 0; ; i++) {
		struct device_node *rem;

		pr_err("pdev->dev.of_node %p name %s\n", pdev->dev.of_node, pdev->dev.of_node->name);

		endpoint = of_graph_get_next_endpoint(pdev->dev.of_node,
						      endpoint);
		if (!endpoint)
			break;

		pr_err("endpoint %p name %s \n", endpoint, endpoint->name);

		rem = of_graph_get_remote_port_parent(endpoint);
		if (!rem) {
			dev_err(&pdev->dev, "Remote device at %s not found\n",
				endpoint->full_name);
			goto done;
		}

		pr_err("rem %p \n", rem);

		pdata[i] = devm_kzalloc(&pdev->dev,
					     sizeof(struct v4l2_async_subdev),
					     GFP_KERNEL);
		if (!pdata[i]) {
			of_node_put(rem);
			//pdata = NULL;
            pr_err("i %d, pdata %p \n", i, pdata[i]);
			goto done;
		}
        pr_err("rem %p, pdata[i] %p, name %s, full_name %s \n", rem, pdata[i], rem->name, rem->full_name);

		pdata[i]->match_type = V4L2_ASYNC_MATCH_FWNODE;
		pdata[i]->match.fwnode = of_fwnode_handle(rem);
		of_node_put(rem);
		notifier->num_subdevs++;
		pfdev->asd[i] = pdata[i];
	}

	of_node_put(endpoint);
	return pdata[0];

done:
	of_node_put(endpoint);
	return NULL;
}

static void sensor_unregister_entities(struct sensor_v4l2_device *isp)
{
	pr_err("+\n");
	v4l2_device_unregister(&isp->v4l2_dev);
	media_device_unregister(&isp->media_dev);
}


#define BASE_VIDIOC_PRIVATE	192		/* 192-255 are private */
#define VIDIOC_CAMERA_S_STREAM _IOWR('V', BASE_VIDIOC_PRIVATE + 1, int)

static long sensor_v4l2_core_ioctl(struct file *filp, unsigned int cmd,
			       unsigned long arg)
{
    //void __user *argp = (void __user *)arg;
    pr_err("@@v4l2 cmd %x %x",(int)cmd, (int)VIDIOC_CAMERA_S_STREAM);
    switch (cmd) {
        case VIDIOC_CAMERA_S_STREAM:
            pr_err("@@v4l2 VIDIOC_S_STREAM\n");
        break;
    }
    return 0;
}

static const struct media_file_operations sensor_v4l2_core_fops = {
	.ioctl = sensor_v4l2_core_ioctl,
#ifdef CONFIG_COMPAT
	.compat_ioctl = sensor_v4l2_core_ioctl,
#endif
};

static const struct v4l2_async_notifier_operations fl_async_ops = {
	.bound = fl_async_bound,
	.complete = fl_async_complete,
};

static int sensor_V4L2_probe(struct platform_device *dev)
{
	struct sensor_v4l2_device *pfdev;
    //struct media_device *tpmdev = NULL;
	int rc = 0;
	v4l2_dbg(1, debug, dev, "Probe start 2 \n");
	pr_err("+\n");

	pfdev = devm_kzalloc(&dev->dev, sizeof(*pfdev), GFP_KERNEL);
	if (!pfdev) {
		dev_err(&dev->dev, "could not allocate memory\n");
		return -ENOMEM;
	}

	pfdev->vdev = video_device_alloc();
	if (WARN_ON(!pfdev->vdev)) {
		rc = -ENOMEM;
		pr_err("failed: video_device_alloc \n");
		goto vdec_end;
	}

	//rc = sensor_of_parse_nodes(&dev->dev, &pfdev->notifier);
	pfdev->asd[0] = mtk_get_pdata(dev, pfdev);
	pr_err("asd %p %p %p \n", pfdev->asd[0], pfdev->asd[1], pfdev->asd[2]);

pr_err("@@9 \n");

#if defined(CONFIG_MEDIA_CONTROLLER)
    pfdev->v4l2_dev.mdev = kzalloc(sizeof(struct media_device),
        GFP_KERNEL);
    if (!pfdev->v4l2_dev.mdev) {
        rc = -ENOMEM;
        pr_err("failed: alloc  media_device\n");
        goto mdev_end;
    }
    strlcpy(pfdev->v4l2_dev.mdev->model, "mtk_V4L2_misc_core",
            sizeof(pfdev->v4l2_dev.mdev->model));
    pfdev->v4l2_dev.mdev->dev = &(dev->dev);

    rc = media_device_register(pfdev->v4l2_dev.mdev);
    if (WARN_ON(rc < 0)){
        pr_err("failed: 5 no memory s_init %p", NULL);
        //goto mdev_fail;
    }

    /* Initialize mutex */
    mutex_init(&pfdev->v4l2_dev.mdev->graph_mutex);
    //if(media_entity_enum_init(&pfdev->mEntityEnum, &pfdev->media_dev)){
    if(media_entity_enum_init(&pfdev->mEntityEnum, pfdev->v4l2_dev.mdev)){
        pr_err("failed: 6 no memory s_init %p", NULL);
        //goto entity_fail;
        return -1;
    }
    pr_err("@@10 \n");
    pfdev->vdev->entity.obj_type = MEDIA_ENTITY_TYPE_VIDEO_DEVICE; //MEDIA_ENTITY_TYPE_BASE;//MEDIA_ENT_T_DEVNODE_V4L;
    pfdev->vdev->entity.graph_obj.id = 2;
    pfdev->vdev->entity.graph_obj.mdev = pfdev->v4l2_dev.mdev;
    media_entity_pads_init(&pfdev->vdev->entity, 0, NULL);
    media_device_init(pfdev->v4l2_dev.mdev);

#endif


    rc = v4l2_device_register(&dev->dev, &pfdev->v4l2_dev);
    if (rc) {
        pr_err(
            "Unable to register v4l2 device.\n");
        //return rc;
    }
    platform_set_drvdata(dev, pfdev);
    pr_err("@@11 \n");

    pr_err("platform_set_drvdata num_subdevs %d\n", pfdev->notifier.num_subdevs);

    pfdev->sd = devm_kzalloc(&dev->dev, sizeof(struct v4l2_subdev *) *
                ARRAY_SIZE(pfdev->asd), GFP_KERNEL);
    if (!pfdev->sd) {
        rc = -ENOMEM;
        pr_err(
            "Unable to devm_kzalloc.\n");
        //goto probe_out_v4l2_unregister;
    }

    pfdev->notifier.subdevs = pfdev->asd;
    //pfdev->notifier.num_subdevs = 2;//ARRAY_SIZE(pfdev->asd);
    pfdev->notifier.ops = &fl_async_ops;

    pr_err("v4l2_async_notifier_register num_subdevs %d \n", pfdev->notifier.num_subdevs);
    pr_err("subdevs %p %p %p \n", pfdev->notifier.subdevs[0], pfdev->notifier.subdevs[1],
		pfdev->notifier.subdevs[2]);
    pr_err("@@12 \n");

    rc = v4l2_async_notifier_register(&pfdev->v4l2_dev,&pfdev->notifier);
    if (rc) {
        pr_err("Error registering async notifier\n");
        rc = -EINVAL;
        //goto probe_out_v4l2_unregister;
    }

	pr_err("+\n");

	v4l2_dbg(1, debug, dev, "Probe done 2 \n");

	return 0;

mdev_end:
	kzfree(pfdev->vdev);
vdec_end:
	kzfree(pfdev);
//probe_end:

	return -1;
}

static int sensor_V4L2_remove(struct platform_device *dev)
{
	struct sensor_v4l2_device *isp = platform_get_drvdata(dev);

	v4l2_dbg(1, debug, dev, "remove +\n");

	v4l2_async_notifier_unregister(&isp->notifier);
	sensor_unregister_entities(isp);
	v4l2_dbg(1, debug, dev, "remove -\n");
	return 0;
}

static void sensor_V4L2_shutdown(struct platform_device *dev)
{
	v4l2_dbg(1, debug, dev, "shutdown +\n");
	//fl_uninit();
	v4l2_dbg(1, debug, dev, "shutdown -\n");
}

#ifdef CONFIG_OF
static const struct of_device_id sensor_V4L2_of_match[] = {
	{.compatible = "mediatek,sensor_v4l2_1"},
    //{.name = V4L2_FLASHCORE_NAME},
	{},
};
MODULE_DEVICE_TABLE(of, sensor_V4L2_of_match);

#else
static struct platform_device sensor_V4L2_platform_device[] = {
	{
		.name = V4L2_FLASHCORE_NAME,
		.id = 0,
		.dev = {}
	},
	{}
};
MODULE_DEVICE_TABLE(platform, sensor_V4L2_platform_device);
#endif

static struct platform_driver sensor_V4L2_platform_driver = {
	.probe = sensor_V4L2_probe,
	.remove = sensor_V4L2_remove,
	.shutdown = sensor_V4L2_shutdown,
	.driver = {
		   .name = V4L2_FLASHCORE_NAME,
		   .owner = THIS_MODULE,
#ifdef CONFIG_OF
		   .of_match_table = sensor_V4L2_of_match,
#endif
	},
};

static int __init Sensor_V4L2_init(void)
{
	int ret;

	pr_err("Init start\n");
    pr_info("@@@ Init start\n");

#ifndef CONFIG_OF
	pr_debug("Init start  11\n");
	ret = platform_device_register(&sensor_V4L2_platform_device);
	if (ret) {
		pr_err("Failed to register platform device\n");
		return ret;
	}
#endif

	ret = platform_driver_register(&sensor_V4L2_platform_driver);
	if (ret) {
		pr_err("Failed to register platform driver\n");
		return ret;
	}

	pr_err("Init done\n");

	return 0;
}

static void __exit Sensor_V4L2_exit(void)
{
	pr_debug("Exit start\n");

	platform_driver_unregister(&sensor_V4L2_platform_driver);

	pr_debug("Exit done\n");
}

late_initcall(Sensor_V4L2_init);
module_exit(Sensor_V4L2_exit);


MODULE_LICENSE("GPL");
MODULE_AUTHOR("Gary Wu <Gary.Wu@mediatek.com>");
MODULE_DESCRIPTION("MTK Sensor Core Driver");

