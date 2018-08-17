/*
 * Copyright (c) 2018 MediaTek Inc.
 * Author: Ping-Hsun Wu <ping-hsun.wu@mediatek.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include "mtk-mdp3-vpu.h"
#include "mtk_vpu.h"

static void set_vpu_status(struct mdp_vpu *vpu, uint32_t status)
{
	vpu->failure = status;
	if (vpu->failure)
		dev_dbg(&vpu->pdev->dev, "VPU MDP failure:%d\n", vpu->failure);
}

static void mdp_vpu_ipi_handle_init_ack(void *data, unsigned int len,
	void *priv)
{
	struct mdp_ipi_init_msg *msg = (struct mdp_ipi_init_msg *)data;
	struct mdp_vpu *vpu = (struct mdp_vpu *)(unsigned long)msg->drv_data;

	if (!msg->status) {
		/* Mapping VPU address to kernel virtual address */
		vpu->config = (struct img_config *)
			vpu_mapping_dm_addr(vpu->pdev, msg->inst_addr);
		vpu->inst_addr = msg->inst_addr;
	}
	set_vpu_status(vpu, msg->status);
}

static void mdp_vpu_ipi_handle_deinit_ack(void *data, unsigned int len,
	void *priv)
{
	struct mdp_ipi_deinit_msg *msg = (struct mdp_ipi_deinit_msg *)data;
	struct mdp_vpu *vpu = (struct mdp_vpu *)(unsigned long)msg->drv_data;

	set_vpu_status(vpu, msg->status);
}

static void mdp_vpu_ipi_handle_frame_ack(void *data, unsigned int len,
	void *priv)
{
	struct img_ipi_frameparam *param = (struct img_ipi_frameparam *)data;
	struct mdp_vpu *vpu = (struct mdp_vpu *)(unsigned long)param->drv_data;

	set_vpu_status(vpu, param->state);
}

int mdp_vpu_register(struct platform_device *pdev)
{
	int err;

	err = vpu_ipi_register(pdev, IPI_MDP_INIT,
		mdp_vpu_ipi_handle_init_ack, "mdp-vpu", NULL);
	if (err) {
		dev_err(&pdev->dev, "vpu_ipi_register failed %d\n", err);
		goto err_ipi_init;
	}
	err = vpu_ipi_register(pdev, IPI_MDP_DEINIT,
		mdp_vpu_ipi_handle_deinit_ack, "mdp-vpu", NULL);
	if (err) {
		dev_err(&pdev->dev, "vpu_ipi_register failed %d\n", err);
		goto err_ipi_deinit;
	}
	err = vpu_ipi_register(pdev, IPI_MDP_FRAME,
		mdp_vpu_ipi_handle_frame_ack, "mdp-vpu", NULL);
	if (err) {
		dev_err(&pdev->dev, "vpu_ipi_register failed %d\n", err);
		goto err_ipi_frame;
	}
	return 0;

err_ipi_frame:
	/* vpu_ipi_unregister(IPI_MDP_DEINIT); */
err_ipi_deinit:
	/* vpu_ipi_unregister(IPI_MDP_INIT); */
err_ipi_init:

	return err;
}

void mdp_vpu_unregister(struct platform_device *pdev)
{
	/* vpu_ipi_unregister(IPI_MDP_INIT); */
	/* vpu_ipi_unregister(IPI_MDP_DEINIT); */
	/* vpu_ipi_unregister(IPI_MDP_FRAME); */
}

static int mdp_vpu_sendmsg(struct mdp_vpu *vpu, enum ipi_id id,
	void *buf, unsigned int len)
{
	int err;

	if (!vpu->pdev) {
		/* mdp_dbg(1, "vpu pdev is NULL"); */
		return -EINVAL;
	}

	if (vpu->lock)
		mutex_lock(vpu->lock);
	err = vpu_ipi_send(vpu->pdev, id, buf, len);
	if (err)
		dev_err(&vpu->pdev->dev, "scp_ipi_send failed %d\n", err);
	else if (vpu->failure)
		err = -EINVAL;
	if (vpu->lock)
		mutex_unlock(vpu->lock);

	return err;
}

int mdp_vpu_init(struct mdp_vpu *vpu, struct platform_device *pdev,
	struct mutex *lock)
{
	struct mdp_ipi_init_msg msg = {
		.drv_data = (unsigned long)vpu,
	};

	vpu->pdev = pdev;
	vpu->lock = lock;
	return mdp_vpu_sendmsg(vpu, IPI_MDP_INIT, &msg, sizeof(msg));
}

int mdp_vpu_deinit(struct mdp_vpu *vpu)
{
	struct mdp_ipi_deinit_msg msg = {
		.drv_data = (unsigned long)vpu,
		.ap_inst_addr = (unsigned long)vpu->config,
		.inst_addr = vpu->inst_addr,
	};

	return mdp_vpu_sendmsg(vpu, IPI_MDP_DEINIT, &msg, sizeof(msg));
}

int mdp_vpu_process(struct mdp_vpu *vpu, struct img_ipi_frameparam *param)
{
	param->drv_data = (unsigned long)vpu;
	return mdp_vpu_sendmsg(vpu, IPI_MDP_FRAME, param, sizeof(*param));
}

