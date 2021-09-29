// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2021 MediaTek Inc.
 */

#include <linux/delay.h>
#include <linux/err.h>
#include <linux/io.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/platform_device.h>
#include <linux/rpmsg.h>
#include <linux/slab.h>
#include <linux/workqueue.h>

#include "apu-pwr.h"
#include "apu-pwr-ipi.h"

#define RETRY_TIMES     (10)
#define APU_TX_MSG_TIMEOUT	(1000)

#define to_rpmsg_driver(__drv) container_of(__drv, struct rpmsg_driver, drv)
#define tx_to_apu_power(__d)	\
	container_of(__d, struct apu_power, tx_rpmsg_driver)
#define rx_to_apu_power(__d)	\
	container_of(__d, struct apu_power, rx_rpmsg_driver)

struct apu_power_rpmsg {
	struct rpmsg_device *rpdev;
	struct rpmsg_endpoint *ept;
	struct mutex lock;  /* wait remote msg */
	struct completion comp;
	int initialized;
	struct power_ipi_cmd_reply ipi_rply;
};

static int apu_power_tx_send(struct apu_power *apupwr,
			     struct power_cmd_AP *pcmd,
			     u32 *data0, u32 *data1)
{
	struct rpmsg_device *rpdev = apupwr->tx_rpmsg_device;
	struct apu_power_rpmsg *power_rpmsg = dev_get_drvdata(&rpdev->dev);
	struct power_ipi_cmd_AP ipi_cmd_send;
	struct timespec64 ts64;
	unsigned long timeout = msecs_to_jiffies(APU_TX_MSG_TIMEOUT);
	u64 timestamp;
	int ret = 0;

	if (!power_rpmsg || !power_rpmsg->initialized) {
		dev_err(&rpdev->dev, "%s: rpmsg not valid\n", __func__);
		ret = -EINVAL;
		return ret;
	}

	memset(&ipi_cmd_send, 0, sizeof(struct power_ipi_cmd_AP));
	ktime_get_real_ts64(&ts64);
	timestamp = ((ts64.tv_sec & 0xFFF) * USEC_PER_SEC) +
		    (ts64.tv_nsec / NSEC_PER_USEC);
	ipi_cmd_send.cmd_sn = (u32)timestamp;
	ipi_cmd_send.pwr_cmd = *pcmd;

	/* transport normal raw data */
	ipi_cmd_send.data0 = *data0;
	ipi_cmd_send.data1 = *data1;

	mutex_lock(&power_rpmsg->lock);
	reinit_completion(&power_rpmsg->comp);

	ret = rpmsg_send(power_rpmsg->ept,
			 (void *)&ipi_cmd_send, sizeof(ipi_cmd_send));
	if (ret) {
		dev_err(&rpdev->dev,
			"%s: failed to send msg to remote, ret=%d\n",
			__func__, ret);
		goto out;
	}

	ret = wait_for_completion_interruptible_timeout(&power_rpmsg->comp,
							timeout);
	if (ret <= 0) {
		dev_err(&rpdev->dev,
			"%s waiting for ack interrupted or timeout, ret=%d\n",
			__func__, ret);
		goto out;
	}

out:
	mutex_unlock(&power_rpmsg->lock);
	return ret;
}

void apu_power_set_ulog_level(struct apu_power *apupwr,
			      int level)
{
	struct power_cmd_AP pwr_cmd;
	u32 data0;
	u32 data1;

	memset(&pwr_cmd, 0, sizeof(struct power_cmd_AP));
	memset(&data0, 0, sizeof(u32));
	memset(&data1, 0, sizeof(u32));

	pwr_cmd.req_id = CHANGE_LOG_LEVEL;
	data0 = level;
	apu_power_tx_send(apupwr, &pwr_cmd, &data0, &data1);
}

void apu_power_notify_uP_opp_limit(struct apu_power *apupwr,
				   enum request_id_AP req)
{
	struct power_cmd_AP pwr_cmd;
	u32 data0;
	u32 data1;

	memset(&pwr_cmd, 0, sizeof(struct power_cmd_AP));
	memset(&data0, 0, sizeof(u32));
	memset(&data1, 0, sizeof(u32));

	pwr_cmd.req_id = req;
	switch (pwr_cmd.req_id) {
	case OPP_LIMIT_THERM:
	case OPP_LIMIT_FIX_OPP:
	case OPP_LIMIT_DVFS_DEBUG:
		break;
	default:
		return;
	}

	apu_power_tx_send(apupwr, &pwr_cmd, &data0, &data1);
}

static int apu_power_rx_callback(struct rpmsg_device *rpdev, void *data,
				 int len, void *priv, u32 src)
{
	struct apu_power_rpmsg *power_rpmsg = dev_get_drvdata(&rpdev->dev);
	struct rpmsg_driver *rpdrv = to_rpmsg_driver(rpdev->dev.driver);
	struct apu_power *apupwr = rx_to_apu_power(rpdrv);
	int ret = 0;
	struct device *dev = &rpdev->dev;
	struct power_ipi_cmd_uP *received_data = NULL;
	struct power_ipi_cmd_reply reply_data;
	static u32 prev_cmd_sn;
	u32 cmd_sn;
	struct power_cmd_uP pwr_cmd;
	u32 data0;
	u32 data1;

	if (!len) {
		dev_warn(dev, "apu power rpmsg received empty cmd");
		return -EINVAL;
	}

	received_data = data;
	cmd_sn = received_data->cmd_sn;
	pwr_cmd = received_data->pwr_cmd;
	data0 = received_data->data0;
	data1 = received_data->data1;

	dev_dbg(dev, "%s cmd=%d, sn:(0x%08x,0x%08x), d1/d2(0x%08x,0x%08x)\n",
		__func__, pwr_cmd.req_id, cmd_sn, prev_cmd_sn, data0, data1);

	if (cmd_sn != prev_cmd_sn)
		prev_cmd_sn = cmd_sn;
	else
		return -1;

	switch (pwr_cmd.req_id) {
	case CHANGE_DEV_CLKSRC:
		/*
		 * received_data.data0 : user
		 * received_data.data1 : on
		 */
		if (data1 == 1)
			ret = apu_enable_dev_clksrc(apupwr->dev, data0);
		else
			apu_disable_dev_clksrc(apupwr->dev, data0);
		break;
	case CHANGE_DEV_CLOCK:
		/*
		 * received_data.data0 : target_freq
		 * received_data.data1 : volt_domain
		 */
		ret = apu_set_clk_freq(apupwr->dev, data0, data1);
		break;
	case CHANGE_SYS_VCORE:
		/*
		 * received_data.data0 : user
		 * received_data.data1 : vcore_opp
		 */
		ret = apu_config_vcore_volt(apupwr->dev, data1);
		break;
	default:
		dev_err(dev, "invalid request id:%d (cmd_sn:0x%08x)\n",
			pwr_cmd.req_id,
			cmd_sn);
		break;
	}

	/* prepare reply data to remote */
	memset(&reply_data, 0, sizeof(struct power_ipi_cmd_reply));
	reply_data.cmd_sn = cmd_sn;
	reply_data.data0 = 0xaabb;
	reply_data.data1 = 0xccdd;

	dev_dbg(dev, "%s end sn:0x%08x d0:0x%08x d1:0x%08x, size:%d\n",
		__func__,
		reply_data.cmd_sn, reply_data.data0, reply_data.data1,
		sizeof(reply_data));

	/* send reply data to remote (no blocking) */
	ret = rpmsg_send(power_rpmsg->ept,
			 (void *)&reply_data, sizeof(reply_data));
	if (ret)
		dev_err(dev, "%s: failed to send msg to remote, ret=%d\n",
			__func__, ret);

	return 0;
}

static int apu_power_rx_probe(struct rpmsg_device *rpdev)
{
	struct device *dev = &rpdev->dev;
	struct rpmsg_channel_info chinfo = {};
	struct rpmsg_endpoint *ept;
	struct apu_power_rpmsg *power_rpmsg;
	struct rpmsg_driver *rpdrv = to_rpmsg_driver(rpdev->dev.driver);
	struct apu_power *apupwr = rx_to_apu_power(rpdrv);

	power_rpmsg = devm_kzalloc(dev,
				   sizeof(struct apu_power_rpmsg), GFP_KERNEL);
	if (!power_rpmsg)
		return -ENOMEM;

	strscpy(chinfo.name, rpdev->id.name, RPMSG_NAME_SIZE);
	chinfo.src = rpdev->src;
	chinfo.dst = RPMSG_ADDR_ANY;
	ept = rpmsg_create_ept(rpdev, apu_power_rx_callback, NULL, chinfo);
	if (!ept) {
		dev_err(dev, "failed to create ept\n");
		return -ENODEV;
	}

	init_completion(&power_rpmsg->comp);
	mutex_init(&power_rpmsg->lock);
	power_rpmsg->ept = ept;
	power_rpmsg->rpdev = rpdev;
	power_rpmsg->initialized = 1;
	memset(&power_rpmsg->ipi_rply, 0x0,
	       sizeof(struct power_ipi_cmd_reply));
	dev_set_drvdata(dev, power_rpmsg);
	apupwr->rx_rpmsg_device = rpdev;

	return 0;
}

static void apu_power_rx_remove(struct rpmsg_device *rpdev)
{
	struct apu_power_rpmsg *power_rpmsg = dev_get_drvdata(&rpdev->dev);
	struct rpmsg_driver *rpdrv = to_rpmsg_driver(rpdev->dev.driver);
	struct apu_power *apupwr = rx_to_apu_power(rpdrv);

	rpmsg_destroy_ept(power_rpmsg->ept);
	apupwr->rx_rpmsg_device = NULL;
}

static int apu_power_tx_callback(struct rpmsg_device *rpdev, void *data,
				 int len, void *priv, u32 src)
{
	struct device *dev = &rpdev->dev;
	struct apu_power_rpmsg *power_rpmsg = dev_get_drvdata(&rpdev->dev);

	if (!len) {
		dev_err(dev, "apu power rpmsg received empty rply");
		complete(&power_rpmsg->comp);
		return -EINVAL;
	}

	memcpy(&power_rpmsg->ipi_rply, data,
	       sizeof(struct power_ipi_cmd_reply));
	complete(&power_rpmsg->comp);

	return 0;
}

static int apu_power_tx_probe(struct rpmsg_device *rpdev)
{
	struct device *dev = &rpdev->dev;
	struct rpmsg_channel_info chinfo = {};
	struct rpmsg_endpoint *ept;
	struct apu_power_rpmsg *power_rpmsg;
	struct rpmsg_driver *rpdrv = to_rpmsg_driver(rpdev->dev.driver);
	struct apu_power *apupwr = tx_to_apu_power(rpdrv);

	power_rpmsg = devm_kzalloc(dev,
				   sizeof(struct apu_power_rpmsg), GFP_KERNEL);
	if (!power_rpmsg)
		return -ENOMEM;

	strscpy(chinfo.name, rpdev->id.name, RPMSG_NAME_SIZE);
	chinfo.src = rpdev->src;
	chinfo.dst = RPMSG_ADDR_ANY;
	ept = rpmsg_create_ept(rpdev, apu_power_tx_callback, NULL, chinfo);
	if (!ept) {
		dev_err(dev, "failed to create ept\n");
		return -ENODEV;
	}

	init_completion(&power_rpmsg->comp);
	mutex_init(&power_rpmsg->lock);
	power_rpmsg->ept = ept;
	power_rpmsg->rpdev = rpdev;
	power_rpmsg->initialized = 1;
	memset(&power_rpmsg->ipi_rply, 0x0,
	       sizeof(struct power_ipi_cmd_reply));
	dev_set_drvdata(dev, power_rpmsg);
	apupwr->tx_rpmsg_device = rpdev;

	return 0;
}

static void apu_power_tx_remove(struct rpmsg_device *rpdev)
{
	struct apu_power_rpmsg *power_rpmsg = dev_get_drvdata(&rpdev->dev);
	struct rpmsg_driver *rpdrv = to_rpmsg_driver(rpdev->dev.driver);
	struct apu_power *apupwr = tx_to_apu_power(rpdrv);

	rpmsg_destroy_ept(power_rpmsg->ept);
	apupwr->tx_rpmsg_device = NULL;
}

static const struct of_device_id apupwr_tx_rpmsg_of_match[] = {
	{ .compatible = "mediatek,apupwr-tx-rpmsg"},
	{},
};

static const struct of_device_id apupwr_rx_rpmsg_of_match[] = {
	{ .compatible = "mediatek,apupwr-rx-rpmsg"},
	{},
};

static struct rpmsg_driver pwr_tx_rpmsg_drv = {
	.drv = {
		.name = "apupwr-tx-rpmsg",
		.owner = THIS_MODULE,
		.of_match_table = apupwr_tx_rpmsg_of_match,
	},
	.probe = apu_power_tx_probe,
	.remove = apu_power_tx_remove,
};

static struct rpmsg_driver pwr_rx_rpmsg_drv = {
	.drv = {
		.name = "apupwr-rx-rpmsg",
		.owner = THIS_MODULE,
		.of_match_table = apupwr_rx_rpmsg_of_match,
	},
	.probe = apu_power_rx_probe,
	.remove = apu_power_rx_remove,
};

int apu_power_ipi_init(struct apu_power *apupwr)
{
	int ret;

	apupwr->tx_rpmsg_driver = pwr_tx_rpmsg_drv;
	ret = register_rpmsg_driver(&apupwr->tx_rpmsg_driver);
	if (ret)
		dev_err(apupwr->dev, "failed to register tx_rpmsg_drv\n");

	apupwr->rx_rpmsg_driver = pwr_rx_rpmsg_drv;
	ret = register_rpmsg_driver(&apupwr->rx_rpmsg_driver);
	if (ret)
		dev_err(apupwr->dev, "failed to register rx_rpmsg_drv\n");

	return 0;
}

void apu_power_ipi_exit(struct apu_power *apupwr)
{
	unregister_rpmsg_driver(&apupwr->tx_rpmsg_driver);
	unregister_rpmsg_driver(&apupwr->rx_rpmsg_driver);
}

