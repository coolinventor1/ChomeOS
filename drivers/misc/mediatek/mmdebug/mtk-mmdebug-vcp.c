// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2025 MediaTek Inc.
 */

#include <linux/delay.h>
#include <linux/device.h>
#include <linux/err.h>
#include <linux/kthread.h>
#include <linux/module.h>
#include <linux/of_device.h>
#include <linux/platform_device.h>
#if IS_ENABLED(CONFIG_MTK_VCP_RPROC)
#include <linux/remoteproc/mtk_vcp_public.h>
#include <linux/remoteproc.h>
#endif
#include <linux/workqueue.h>
#include <soc/mediatek/smi.h>

#include "mtk-mmdebug-vcp.h"

const char *kernel_warn_type_str[] = {
	"MMDEBUG-DPSW_CHECK_VMM_OFF",
	"MMDEBUG-DPSW_CHECK_VLOGIC",
	"MMDEBUG-DPSW_TIMEOUT",
	"MMDEBUG-HFLV_CHECK_CLOCK",
	"MMDEBUG-HFLV_CHECK_SINGLE_CLOCK",
	"MMDEBUG-HFLV_CHECK_VOLTAGE",
	"MMDEBUG-HFLV_CHECK_VOLTAGE_BIN",
	"MMDEBUG-POLL_RC_TIMEOUT",
	"MMDEBUG-RPOFILE_TIMEOUT",
};

static int vcp_power_count;
static DEFINE_MUTEX(mmdebug_vcp_pwr_mutex);
static struct mmdebug_ipi_data mmdebug_vcp_ipi_data;

static struct mtk_vcp_device  *vcp_device;

static bool mmdebug_ena;
static bool mmdebug_init_done;

#define REQUEST_MAX_RETRY_COUNT 10000
#define REQUEST_VCP_MAX_RETRY_COUNT 100

struct workqueue_struct *mmdebug_workq;
struct work_struct mmdebug_work;

bool mmdebug_is_init_done(void)
{
	return !mmdebug_ena || mmdebug_init_done;
}
EXPORT_SYMBOL_GPL(mmdebug_is_init_done);

static RAW_NOTIFIER_HEAD(mmdebug_status_dump_notifier_list);
int mtk_mmdebug_status_dump_register_notifier(struct notifier_block *nb)
{
	return raw_notifier_chain_register(&mmdebug_status_dump_notifier_list, nb);
}
EXPORT_SYMBOL_GPL(mtk_mmdebug_status_dump_register_notifier);

static int mtk_mmdebug_enable_vcp(struct device *dev, const bool enable)
{
	int ret = 0;

	if (vcp_device->data->vcp_is_suspending(vcp_device))
		return -EBUSY;

	mutex_lock(&mmdebug_vcp_pwr_mutex);
	if (enable) {
		if (!vcp_power_count) {
			ret = vcp_device->data->vcp_register_feature(vcp_device,
								     MMDEBUG_FEATURE_ID);
			if (ret)
				goto enable_vcp_end;
		}
		vcp_power_count += 1;
	} else {
		if (!vcp_power_count) {
			ret = -EINVAL;
			goto enable_vcp_end;
		}
		if (vcp_power_count == 1) {
			ret = vcp_device->data->vcp_deregister_feature(vcp_device,
								       MMDEBUG_FEATURE_ID);
			if (ret)
				goto enable_vcp_end;
		}
		vcp_power_count -= 1;
	}

enable_vcp_end:
	if (ret)
		MMDEBUG_ERR(dev, "ret:%d enable:%d vcp_power:%d", ret, enable, vcp_power_count);
	mutex_unlock(&mmdebug_vcp_pwr_mutex);

	return ret;
}

static void mmdebug_work_impl(struct work_struct *work)
{
	raw_notifier_call_chain(&mmdebug_status_dump_notifier_list, 0, NULL);
}

static int mmdebug_vcp_ipi_cb(unsigned int ipi_id, void *prdata, void *data, unsigned int len)
{
	struct mmdebug_ipi_data slot;
	struct device *dev = prdata;

	if (ipi_id != IPI_IN_MMDEBUG || !data)
		return 0;

	slot = *(struct mmdebug_ipi_data *)data;

	switch (slot.func) {
	case MMDEBUG_FUNC_SMI_DUMP:
		break;
	case MMDEBUG_FUNC_KERNEL_WARN:
		if (slot.idx >= ARRAY_SIZE(kernel_warn_type_str)) {
			MMDEBUG_ERR(dev, "MMDEBUG invalid idx:%hhu ack:%hhu base:%hhu",
				    slot.idx, slot.ack, slot.base);
			break;
		}

		MMDEBUG_ERR(dev, "MMDEBUG str:%s idx:%hhu ack:%hhu base:%hhu",
			    kernel_warn_type_str[slot.idx], slot.idx, slot.ack, slot.base);

		if (!work_pending(&mmdebug_work))
			queue_work(mmdebug_workq, &mmdebug_work);
		else
			MMDEBUG_ERR(dev, "queue work fail");
		break;
	default:
		MMDEBUG_ERR(dev, "ipi_id:%u func:%hhu idx:%hhu ack:%hhu base:%hhu",
			    ipi_id, slot.func, slot.idx, slot.ack, slot.base);
		break;
	}

	return 0;
}

static int mmdebug_vcp_init_thread(void *data)
{
	struct platform_device *pdev = data;
	int retry = 0, ret = 0;
	phandle  vcp_phandle;

	while (request_module("mtk-vcp")) {
		if (++retry > REQUEST_MAX_RETRY_COUNT) {
			MMDEBUG_ERR(&pdev->dev, "failed to load mtk-vcp module");
			return -ENODEV;
		}
		ssleep(1);
	}

	if (of_property_read_u32(pdev->dev.of_node, "mediatek,vcp", &vcp_phandle)) {
		MMDEBUG_ERR(&pdev->dev, "can't get vcp handle.\n");
		return -ENODEV;
	}

	vcp_device = mtk_vcp_get_by_phandle(vcp_phandle);
	while (!vcp_device) {
		MMDEBUG_ERR(&pdev->dev, "get vcp device failed\n");
		return -ENODEV;
	}

	while (!vcp_device->data->vcp_is_ready(MMDEBUG_FEATURE_ID)) {
		if (++retry > REQUEST_VCP_MAX_RETRY_COUNT) {
			MMDEBUG_ERR(&pdev->dev, "mmup is not ready yet");
			return -ETIMEDOUT;
		}
		ssleep(1);
	}

	retry = 0;
	while (mtk_mmdebug_enable_vcp(&pdev->dev, true)) {
		if (++retry > REQUEST_VCP_MAX_RETRY_COUNT) {
			MMDEBUG_ERR(&pdev->dev, "vcp is not powered on yet");
			return -ETIMEDOUT;
		}
		ssleep(1);
	}

	ret = vcp_device->ipi_ops->ipi_register(vcp_device->ipi_dev, IPI_IN_MMDEBUG,
						mmdebug_vcp_ipi_cb, &pdev->dev,
						&mmdebug_vcp_ipi_data);
	if (ret) {
		MMDEBUG_ERR(&pdev->dev, "ipi register failed:%d ipi_id:%d", ret, IPI_IN_MMDEBUG);
		return ret;
	}

	mtk_mmdebug_enable_vcp(&pdev->dev, false);

	mmdebug_init_done = true;
	MMDEBUG_DBG(&pdev->dev, "mmdebug_init_done:%d", mmdebug_init_done);

	return 0;
}

static int mmdebug_vcp_probe(struct platform_device *pdev)
{
	struct task_struct *kthr_vcp;

	mmdebug_ena = true;

	kthr_vcp = kthread_run(mmdebug_vcp_init_thread, pdev, "mmdebug-vcp");
	if (IS_ERR(kthr_vcp))
		MMDEBUG_ERR(&pdev->dev, "create kthread mmdebug_vcp_init_thread failed");

	mmdebug_workq = create_singlethread_workqueue("mmdebug_workq");
	INIT_WORK(&mmdebug_work, mmdebug_work_impl);

	MMDEBUG_DBG(&pdev->dev, "probe success");
	return 0;
}

static const struct of_device_id of_mmdebug_vcp_match_tbl[] = {
	{
		.compatible = "mediatek,mmdebug-vcp",
	},
	{}
};

static struct platform_driver mmdebug_vcp_drv = {
	.probe = mmdebug_vcp_probe,
	.driver = {
		.name = "mtk-mmdebug-vcp",
		.of_match_table = of_mmdebug_vcp_match_tbl,
	},
};

static int __init mmdebug_vcp_init(void)
{
	int ret;

	ret = platform_driver_register(&mmdebug_vcp_drv);
	if (ret)
		pr_err("[mmdebug] vcp init failed:%d", ret);

	return ret;
}

static void __exit mmdebug_vcp_exit(void)
{
	platform_driver_unregister(&mmdebug_vcp_drv);
}

module_init(mmdebug_vcp_init);
module_exit(mmdebug_vcp_exit);
MODULE_DESCRIPTION("MMDEBUG vcp Driver");
MODULE_LICENSE("GPL");
