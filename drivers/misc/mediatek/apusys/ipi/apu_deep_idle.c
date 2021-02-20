// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2020 MediaTek Inc.
 */

#include <linux/kernel.h>
#include <linux/mutex.h>
#include <linux/pm_runtime.h>

#include "apu.h"
#include "apu_ctrl_rpmsg.h"
#include "apu_deep_idle.h"
#include "mdw_export.h"

#define APU_IPI_PREFIX	"[apu_dpidle]"

#define ipi_drv_info(x, args...) \
	pr_info(APU_IPI_PREFIX "%s " x, __func__, ##args)
#define ipi_drv_warn(x, args...) \
	pr_warn(APU_IPI_PREFIX "[warn] %s " x, __func__, ##args)
#define ipi_drv_err(x, args...) \
	pr_err(APU_IPI_PREFIX "[error] %s " x, __func__, ##args)


enum {
	DPIDLE_UNLOCK_MDW	= 0x5a5a0000,
	DPIDLE_LOCK_MDW		= 0x5a5a0001,
	DPIDLE_POWEROFF_APUTOP	= 0x5a5a0002,
};

struct dpidle_msg {
	uint32_t cmd;
	uint32_t ack;
};

#define DPIDLE_MDW_LOCKED	(0x1)
#define DPIDLE_POWER_ON		(0x2)
#define DPIDLE_SUSPENDING	(0x4)
#define DPIDLE_GOING_IDLE	(0x8)

static struct dpidle_msg dpidle_msg_recv, suspend_msg_recv;

static struct {
	uint32_t state;
	struct mutex lock;
} dpidle_state;


static struct device *power_dev; // FIXME

void apu_dpidle_power_on_aputop(void)
{
	mutex_lock(&dpidle_state.lock);
	if ((dpidle_state.state & DPIDLE_POWER_ON) == 0) {
		ipi_drv_info("power on\n");
		pm_runtime_get(power_dev);
		dpidle_state.state |= DPIDLE_POWER_ON;
	}
	mutex_unlock(&dpidle_state.lock);
}

static void apu_dpidle_msg_handler(u32 id, void *priv, void *data, u32 len)
{
	struct device *dev = priv;
	struct dpidle_msg dpidle_msg_send;
	int ret, status = 0;

	mutex_lock(&dpidle_state.lock);

	switch (dpidle_msg_recv.cmd) {
	case DPIDLE_LOCK_MDW:
		/* TODO: lock sysfs(rpmsg) also here ? */
		ipi_drv_info("receive lock mdw cmd\n");

		if (dpidle_state.state & DPIDLE_SUSPENDING) {
			ipi_drv_info("system suspending. stop idle flow.");
			status = -1;
			goto stop_idle_flow;
		}

		dpidle_state.state |= DPIDLE_GOING_IDLE;

		if ((dpidle_state.state & DPIDLE_MDW_LOCKED) == 0)
			status = mdw_dev_lock();

		if (status == 0)
			dpidle_state.state |= DPIDLE_MDW_LOCKED;

stop_idle_flow:
		dpidle_msg_send.cmd = DPIDLE_LOCK_MDW;
		dpidle_msg_send.ack = status;
		ret = apu_ctrl_send_msg(DEEP_IDLE_ID, &dpidle_msg_send,
					sizeof(dpidle_msg_send), 0);
		if (ret) {
			ipi_drv_err("failed to reply mdw lock msg, ret=%d\n",
				    ret);
			if (status == 0) {
				mdw_dev_unlock();
				dpidle_state.state &= ~DPIDLE_MDW_LOCKED;
			}
		}

		break;

	case DPIDLE_UNLOCK_MDW:
		ipi_drv_info("receive unlock mdw cmd\n");

		if (dpidle_state.state & DPIDLE_MDW_LOCKED)
			status = mdw_dev_unlock();

		if (status == 0)
			dpidle_state.state &= ~DPIDLE_MDW_LOCKED;

		dpidle_msg_send.cmd = DPIDLE_UNLOCK_MDW;
		dpidle_msg_send.ack = status;
		ret = apu_ctrl_send_msg(DEEP_IDLE_ID, &dpidle_msg_send,
					sizeof(dpidle_msg_send), 0);
		if (ret) {
			ipi_drv_err("failed to reply mdw unlock msg, ret=%d\n",
				    ret);
			mdw_dev_lock();
			dpidle_state.state |= DPIDLE_MDW_LOCKED;
		}

		if (dpidle_state.state & DPIDLE_GOING_IDLE)
			dpidle_state.state &= DPIDLE_GOING_IDLE;

		break;

	case DPIDLE_POWEROFF_APUTOP:
		ipi_drv_info("receive power off aputop cmd\n");

		if ((dpidle_state.state & DPIDLE_MDW_LOCKED) == 0) {
			ipi_drv_err("try to power off top when mdw unlocked(%d)\n",
				    dpidle_state.state);
			break;
		}

		ret = pm_runtime_put_sync(dev);
		if (ret) {
			ipi_drv_err("aputop power off failed, ret=%d\n", ret);
			/* error handling ? */
			break;
		}

		ret = mdw_dev_unlock();
		if (ret) {
			ipi_drv_err("failed to unlock middleware, ret=%d\n",
				    ret);
			break;
		}

		dpidle_state.state &= ~DPIDLE_POWER_ON;
		dpidle_state.state &= ~DPIDLE_MDW_LOCKED;
		dpidle_state.state &= ~DPIDLE_GOING_IDLE;

		break;

	default:
		ipi_drv_err("unrecognized deep idle cmd (0x%08x)\n",
			    dpidle_msg_send.cmd);
	}

	mutex_unlock(&dpidle_state.lock);
}

int apu_dpidle_suspend(void)
{
	int ret;
	struct dpidle_msg suspend_msg;

	mutex_lock(&dpidle_state.lock);

	if (dpidle_state.state & DPIDLE_GOING_IDLE) {
		ret = -1;
		goto out;
	}

	dpidle_state.state |= DPIDLE_SUSPENDING;

	if ((dpidle_state.state & DPIDLE_POWER_ON) == 0) {
		ret = 0;
		goto out;
	}

	if ((dpidle_state.state & DPIDLE_MDW_LOCKED) == 0) {
		ret = mdw_dev_lock();
		if (ret) {
			ipi_drv_info("mdw can't be locked, ret=%d\n", ret);
			goto out;
		}

		dpidle_state.state |= DPIDLE_MDW_LOCKED;
	}

	/* trigger uP suspend flow */
	ret = apu_ctrl_send_msg(SYSTEM_SUSPEND_ID, &suspend_msg,
				sizeof(suspend_msg), 1000);
	if (ret) {
		mdw_dev_unlock();
		dpidle_state.state &= ~DPIDLE_MDW_LOCKED;
		ipi_drv_err("failed to send suspend msg to uP, ret=%d\n", ret);
	} /*else {
		dpidle_state.state &= ~DPIDLE_POWER_ON;
	}*/

out:
	mutex_unlock(&dpidle_state.lock);

	return ret;
}

int apu_dpidle_resume(void)
{
	int ret = 0;

	mutex_lock(&dpidle_state.lock);

	if (dpidle_state.state & DPIDLE_MDW_LOCKED) {
		mdw_dev_unlock();
		dpidle_state.state &= ~DPIDLE_MDW_LOCKED;
	}

	//dpidle_state.state |= DPIDLE_POWER_ON;

	if ((dpidle_state.state & DPIDLE_POWER_ON) == 0) {
		pm_runtime_get(power_dev);
		dpidle_state.state |= DPIDLE_POWER_ON;
	}

	dpidle_state.state &= ~DPIDLE_SUSPENDING;

	mutex_unlock(&dpidle_state.lock);

	return ret;
}

int apu_dpidle_init(struct rpmsg_device *rpdev)
{
	struct device *dev = &rpdev->dev, *apupower_dev;
	struct mtk_apu *apu = dev_get_drvdata(dev->parent);
	int ret;

	apu = dev_get_drvdata(dev->parent);
	apupower_dev = apu->power_dev;

	pr_info("%s: apu=%p, power_dev=%p\n", __func__, apu, apu->power_dev);

	mutex_init(&dpidle_state.lock);
	dpidle_state.state |= DPIDLE_POWER_ON;
	dpidle_state.state &= ~DPIDLE_MDW_LOCKED;

	ret = apu_ctrl_register_channel(DEEP_IDLE_ID, apu_dpidle_msg_handler,
					apu->power_dev,
					(void *)&dpidle_msg_recv,
					sizeof(dpidle_msg_recv));
	if (ret) {
		ipi_drv_err("failed to register power down message, ret=%d\n",
			    ret);
	}

	ret = apu_ctrl_register_channel(SYSTEM_SUSPEND_ID, NULL, NULL,
					(void *)&suspend_msg_recv,
					sizeof(suspend_msg_recv));
	if (ret) {
		ipi_drv_err("failed to register suspend message, ret=%d\n",
			    ret);
	}

	power_dev = apu->power_dev;

	return ret;
}

void apu_dpidle_exit(void)
{
	apu_ctrl_unregister_channel(DEEP_IDLE_ID);
}

