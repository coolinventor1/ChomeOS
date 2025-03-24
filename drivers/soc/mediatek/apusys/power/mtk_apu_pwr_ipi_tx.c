// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2024 MediaTek Inc.
 */

#include <linux/completion.h>
#include <linux/cleanup.h>
#include <linux/devfreq.h>
#include <linux/device.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of_device.h>
#include <linux/rpmsg.h>
#include <linux/thermal.h>
#include <linux/soc/mediatek/mtk_apu_pwr.h>

#include "mtk_apu_pwr_ipi.h"
#include "governor.h"

#define DEVFREQ_GOV_NPUEB "npueb"

static int npueb_governor_get_target_freq(struct devfreq *df,
					  unsigned long *freq)
{
	int ret;

	ret = devfreq_update_stats(df);
	if (ret)
		return ret;

	*freq = DEVFREQ_MAX_FREQ;

	return 0;
}

static int npueb_governor_event_handler(struct devfreq *devfreq,
					unsigned int event, void *data)
{
	switch (event) {
	case DEVFREQ_GOV_START:
		devfreq_monitor_start(devfreq);
		break;

	case DEVFREQ_GOV_STOP:
		devfreq_monitor_stop(devfreq);
		break;

	case DEVFREQ_GOV_UPDATE_INTERVAL:
		devfreq_update_interval(devfreq, (unsigned int *)data);
		break;

	case DEVFREQ_GOV_SUSPEND:
		devfreq_monitor_suspend(devfreq);
		break;

	case DEVFREQ_GOV_RESUME:
		devfreq_monitor_resume(devfreq);
		break;

	default:
		break;
	}

	return 0;
}

struct devfreq_governor npueb_governor = {
	.name = DEVFREQ_GOV_NPUEB,
	.get_target_freq = npueb_governor_get_target_freq,
	.event_handler = npueb_governor_event_handler,
};

struct mtk_apu_pwr_rpmsg {
	struct device *dev;
	struct platform_device *apu_power_pdev;
	struct rpmsg_device *rpdev;
	struct mutex send_lock;
	struct completion comp;
	unsigned int curr_freq;
	enum mtk_apu_pwr_cmd curr_rpmsg_cmd;
};

static int mtk_apu_pwr_send_rpmsg(struct device *dev, struct mtk_apu_pwr_rpmsg_data *rpmsg_data,
				  unsigned int timeout)
{
	struct mtk_apu_pwr_rpmsg *power_rpmsg = dev_get_drvdata(dev);

	scoped_guard(mutex, &power_rpmsg->send_lock) {
		long ret;

		reinit_completion(&power_rpmsg->comp);

		power_rpmsg->curr_rpmsg_cmd = rpmsg_data->cmd;

		ret = rpmsg_send(power_rpmsg->rpdev->ept, rpmsg_data, sizeof(*rpmsg_data));
		if (ret) {
			dev_err(dev, "%s: failed to send msg to remote side, ret=%ld\n",
				__func__, ret);
			return ret;
		}

		if (!timeout)
			return 0;

		ret = wait_for_completion_interruptible_timeout(&power_rpmsg->comp,
								msecs_to_jiffies(timeout));

		if (ret < 0) {
			dev_err(dev, "%s: failed to wait for completion, ret=%ld\n",
				__func__, ret);
			return ret;
		} else if (ret == 0) {
			dev_err(dev, "%s: failed to wait for completion, timeout\n", __func__);
			return -ETIMEDOUT;
		}
	}

	return 0;
}

static int mtk_apu_pwr_tx_callback(struct rpmsg_device *rpdev, void *data,
				   int len, void *priv, u32 src)
{
	struct device *dev = &rpdev->dev;
	struct mtk_apu_pwr_rpmsg *power_rpmsg = dev_get_drvdata(dev);
	struct mtk_apu_pwr_rpmsg_data *rpmsg_data;

	if (len != sizeof(*rpmsg_data)) {
		dev_err(dev, "%s: invalid length %d, which should be %zu\n", __func__, len,
			sizeof(*rpmsg_data));
		return -EINVAL;
	}

	rpmsg_data = data;

	if (rpmsg_data->cmd != power_rpmsg->curr_rpmsg_cmd) {
		dev_err(dev, "%s: the current command is %d, abort unexpected command %d\n",
			__func__, power_rpmsg->curr_rpmsg_cmd, rpmsg_data->cmd);
		return -EINVAL;
	}

	switch (power_rpmsg->curr_rpmsg_cmd) {
	case MTK_APU_PWR_GET_CURR_FREQ:
		power_rpmsg->curr_freq = rpmsg_data->data0;
		break;
	default:
		break;
	}

	complete(&power_rpmsg->comp);

	return 0;
}

static int mtk_apu_set_limit_freq(struct device *dev, int max_freq)
{
	struct mtk_apu_pwr_rpmsg_data rpmsg_data = {
		.cmd = MTK_APU_PWR_SET_LIMIT_FREQ,
		.data0 = max_freq,
	};

	return mtk_apu_pwr_send_rpmsg(dev, &rpmsg_data, 100);
}

static int mtk_apu_get_remote_freq(struct device *dev)
{
	struct mtk_apu_pwr_rpmsg_data rpmsg_data = {
		.cmd = MTK_APU_PWR_GET_CURR_FREQ,
	};

	return mtk_apu_pwr_send_rpmsg(dev, &rpmsg_data, 100);
}

static int mtk_apu_freq_target(struct device *dev, unsigned long *freq, u32 flags)
{
	struct dev_pm_opp *opp;
	unsigned long rate;

	flags |= DEVFREQ_FLAG_LEAST_UPPER_BOUND;

	opp = devfreq_recommended_opp(dev, freq, flags);
	if (IS_ERR(opp)) {
		dev_err(dev, "%s: failed to get recommended opp for %lu hz\n", __func__, *freq);
		return PTR_ERR(opp);
	}
	dev_pm_opp_put(opp);

	rate = *freq / 1000; /* to KHz */

	return mtk_apu_set_limit_freq(dev, rate);
}

static int mtk_apu_get_cur_freq(struct device *dev, unsigned long *freq)
{
	int ret;
	struct mtk_apu_pwr_rpmsg *power_rpmsg = dev_get_drvdata(dev);

	ret = mtk_apu_get_remote_freq(dev);

	if (ret) {
		dev_err(dev, "Failed to get current frequency, ret = %d\n", ret);
		*freq = 0;
		return ret;
	}

	*freq = power_rpmsg->curr_freq * 1000;

	return ret;
}

static int mtk_apu_get_dev_status(struct device *dev, struct devfreq_dev_status *stat)
{
	/*
	 *	MediaTek NPU does not support dynamic adjustment of OPP level
	 *	on the kernel side, so this function is bypassed.
	 */
	struct dev_pm_opp *opp;
	unsigned long freq;
	struct mtk_apu_pwr_rpmsg *power_rpmsg = dev_get_drvdata(dev);
	int status;
	int ret = 0;

	status = mtk_apu_get_rpc_pwr_status(power_rpmsg->apu_power_pdev);
	if (status < 0) {
		dev_err(dev, "Failed to get APU power status, ret = %d\n", status);
		return -EINVAL;
	}
	if (!(status & 1)) {
		stat->total_time = 1;
		stat->busy_time = 0;
		stat->current_frequency = 385000000;
		return 0;
	}

	ret = mtk_apu_get_cur_freq(dev, &freq);
	if (ret)
		return ret;
	opp = devfreq_recommended_opp(dev, &freq, DEVFREQ_FLAG_LEAST_UPPER_BOUND);
	if (IS_ERR(opp))
		return PTR_ERR(opp);
	dev_pm_opp_put(opp);
	stat->total_time = 1;
	stat->busy_time = 1;
	stat->current_frequency = freq;
	return 0;
}

static struct devfreq_dev_profile devfreq_dev_profile = {
	.initial_freq = 1800000000,
	.polling_ms = 1000,
	.target = mtk_apu_freq_target,
	.get_dev_status = mtk_apu_get_dev_status,
	.get_cur_freq = mtk_apu_get_cur_freq,
	.is_cooling_device	= true,
};

static int mtk_apu_pwr_tx_probe(struct rpmsg_device *rpdev)
{
	struct device *dev = &rpdev->dev;
	struct device_node *np = dev->of_node;
	struct device_node *apu_power_np;
	struct mtk_apu_pwr_rpmsg *power_rpmsg;
	struct devfreq *devfreq;
	int ret = 0;

	power_rpmsg = devm_kzalloc(dev, sizeof(struct mtk_apu_pwr_rpmsg), GFP_KERNEL);
	if (!power_rpmsg)
		return -ENOMEM;

	power_rpmsg->rpdev = rpdev;
	init_completion(&power_rpmsg->comp);
	mutex_init(&power_rpmsg->send_lock);

	power_rpmsg->dev = dev;
	dev_set_drvdata(dev, power_rpmsg);

	apu_power_np = of_parse_phandle(np, "mediatek,apu-power", 0);
	if (!apu_power_np) {
		dev_err(dev, "failed to get mediatek,apu-power phandle\n");
		return -ENODEV;
	}

	power_rpmsg->apu_power_pdev = of_find_device_by_node(apu_power_np);
	of_node_put(apu_power_np);
	if (!power_rpmsg->apu_power_pdev)
		return dev_err_probe(dev, -EPROBE_DEFER,
				     "failed to find power device for mtk_apu\n");

	ret = dev_pm_opp_of_add_table(dev);
	if (ret)
		dev_err(dev, "%s: failed to add opp table (%d)\n", __func__, ret);

	ret = devfreq_add_governor(&npueb_governor);
	if (ret) {
		dev_err(dev, "%s: failed to add npueb devfreq governor (%d)\n", __func__, ret);
		return ret;
	}

	devfreq = devm_devfreq_add_device(dev, &devfreq_dev_profile,
					  DEVFREQ_GOV_NPUEB, NULL);
	if (IS_ERR(devfreq))
		dev_err(dev, "%s: failed to register devfreq (%ld)\n", __func__, PTR_ERR(devfreq));
	else
		dev_info(dev, "%s: registered devfreq\n", __func__);

	return 0;
}

static const struct of_device_id mtk_apu_pwr_tx_rpmsg_of_match[] = {
	{ .compatible = "mediatek,aputop-rpmsg", },
	{ /* end of list */ },
};
MODULE_DEVICE_TABLE(of, mtk_apu_pwr_tx_rpmsg_of_match);

static struct rpmsg_driver apu_pwr_tx_rpmsg_drv = {
	.drv	= {
		.name	= "mtk_apu_pwr_ipi_tx",
		.owner = THIS_MODULE,
		.of_match_table = mtk_apu_pwr_tx_rpmsg_of_match,
	},
	.callback = mtk_apu_pwr_tx_callback,
	.probe = mtk_apu_pwr_tx_probe,
};

module_rpmsg_driver(apu_pwr_tx_rpmsg_drv);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("MediaTek apu-tx-ipi rpmsg driver");
MODULE_IMPORT_NS(MTK_APU_PWR);
