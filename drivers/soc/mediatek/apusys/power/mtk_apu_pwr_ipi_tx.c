// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2024 MediaTek Inc.
 */

#include <linux/completion.h>
#include <linux/device.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of_device.h>
#include <linux/rpmsg.h>
#include <linux/thermal.h>

#include "mtk_apu_pwr_ipi.h"

struct mtk_apu_pwr_rpmsg {
	struct device *dev;
	struct rpmsg_endpoint *ept;
	struct rpmsg_device *rpdev;
	struct mutex send_lock;
	struct completion comp;
	unsigned int curr_freq;
	enum mtk_apu_pwr_cmd curr_rpmsg_cmd;
};

static struct mtk_apu_pwr_rpmsg *power_rpmsg;

int mtk_apu_pwr_send_rpmsg(struct mtk_apu_pwr_rpmsg_data *rpmsg_data, int timeout)
{
	int ret;

	if (!power_rpmsg) {
		pr_warn("%s: not initialized yet!\n", __func__);
		return -EPROBE_DEFER;
	}

	mutex_lock(&power_rpmsg->send_lock);

	reinit_completion(&power_rpmsg->comp);

	power_rpmsg->curr_rpmsg_cmd = rpmsg_data->cmd;

	/* power on */
	ret = rpmsg_sendto(power_rpmsg->ept, NULL, 1, 0);
	if (ret && ret != -EOPNOTSUPP) {
		dev_err(power_rpmsg->dev, "%s: failed to power on APU, ret=%d\n", __func__, ret);
		goto unlock_mutex;
	}

	ret = rpmsg_send(power_rpmsg->ept, (void *)rpmsg_data, sizeof(struct mtk_apu_pwr_rpmsg_data));
	if (ret) {
		dev_err(power_rpmsg->dev, "%s: failed to send msg to remote side, ret=%d\n", __func__, ret);
		goto poweroff;
	}

	if (timeout > 0) {
		ret = wait_for_completion_interruptible_timeout(
			&power_rpmsg->comp, msecs_to_jiffies(timeout));

		if (ret < 0) {
			dev_err(power_rpmsg->dev, "%s: failed to wait for completion, ret=%d\n", __func__, ret);
			goto poweroff;
		} else if (ret == 0) {
			dev_err(power_rpmsg->dev, "%s: failed to wait for completion, timeout\n", __func__);
			ret = -ETIMEDOUT;
			goto poweroff;
		}
		ret = 0;
	}

	goto unlock_mutex;

poweroff:
	ret = rpmsg_sendto(power_rpmsg->ept, NULL, 0, 1);
	if (ret && ret != -EOPNOTSUPP)
		dev_err(power_rpmsg->dev, "%s: failed to power off APU, ret=%d\n", __func__, ret);
unlock_mutex:
	mutex_unlock(&power_rpmsg->send_lock);

	return ret;
}
EXPORT_SYMBOL_NS(mtk_apu_pwr_send_rpmsg, MTK_APU_PWR_IPI_TX);

unsigned int mtk_apu_get_curr_freq(void)
{
	return power_rpmsg->curr_freq;
}
EXPORT_SYMBOL_NS(mtk_apu_get_curr_freq, MTK_APU_PWR_IPI_TX);

static int mtk_apu_pwr_tx_callback(struct rpmsg_device *rpdev, void *data,
				   int len, void *priv, u32 src)
{
	int ret = 0;
	struct device *dev = &rpdev->dev;
	unsigned int *val;

	if (!power_rpmsg) {
		dev_err(dev, "%s: not initialized yet!\n", __func__);
		ret = -EINVAL;
		goto out;
	}

	switch (power_rpmsg->curr_rpmsg_cmd) {
	case MTK_APU_PWR_GET_CURR_FREQ:
		val = data;
		power_rpmsg->curr_freq = *val;
		break;
	default:
		break;
	}

out:
	complete(&power_rpmsg->comp);

	ret = rpmsg_sendto(power_rpmsg->ept, NULL, 0, 1);
	if (ret && ret != -EOPNOTSUPP)
		dev_err(dev, "%s: failed to power off APU, ret=%d\n", __func__, ret);

	return ret;
}

static int mtk_apu_pwr_tx_probe(struct rpmsg_device *rpdev)
{
	struct device *dev = &rpdev->dev;
	struct rpmsg_channel_info chinfo = {};

	power_rpmsg = devm_kzalloc(dev, sizeof(struct mtk_apu_pwr_rpmsg), GFP_KERNEL);
	if (!power_rpmsg)
		return -ENOMEM;

	power_rpmsg->rpdev = rpdev;
	init_completion(&power_rpmsg->comp);
	mutex_init(&power_rpmsg->send_lock);

	power_rpmsg->dev = dev;
	dev_set_drvdata(dev, power_rpmsg);

	strscpy(chinfo.name, rpdev->id.name, RPMSG_NAME_SIZE);
	chinfo.src = rpdev->src;
	chinfo.dst = RPMSG_ADDR_ANY;
	power_rpmsg->ept = rpmsg_create_ept(rpdev, mtk_apu_pwr_tx_callback, power_rpmsg, chinfo);
	if (!power_rpmsg->ept) {
		dev_err(dev, "failed to create ept\n");
		return -ENODEV;
	}

	return 0;
}

static void mtk_apu_pwr_tx_remove(struct rpmsg_device *rpdev)
{
	struct mtk_apu_pwr_rpmsg *power_rpmsg = dev_get_drvdata(&rpdev->dev);

	rpmsg_destroy_ept(power_rpmsg->ept);
}

static const struct of_device_id mtk_apu_pwr_tx_rpmsg_of_match[] = {
	{ .compatible = "mediatek,aputop-rpmsg", },
	{ /* end of list */ },
};

static struct rpmsg_driver apu_pwr_tx_rpmsg_drv = {
	.drv	= {
		.name	= "apu_top_3_rpmsg",
		.owner = THIS_MODULE,
		.of_match_table = mtk_apu_pwr_tx_rpmsg_of_match,
	},
	.probe = mtk_apu_pwr_tx_probe,
	.remove = mtk_apu_pwr_tx_remove,
};

module_rpmsg_driver(apu_pwr_tx_rpmsg_drv);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("MediaTek apu-tx-ipi rpmsg driver");
