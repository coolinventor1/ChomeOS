/*
 * Copyright (C) 2016 MediaTek Inc.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See http://www.gnu.org/licenses/gpl-2.0.html for more details.
 */

#include <linux/atomic.h>
#include <linux/cdev.h>
#include <linux/kernel.h>
#include <linux/kthread.h>
#include <linux/of_platform.h>
#include <linux/of_irq.h>
#include <linux/platform_device.h>
#include <linux/sched.h>
#include <linux/spinlock.h>
#include <linux/types.h>
#include <linux/vmalloc.h>

#ifdef CONFIG_PM_WAKELOCKS
#include <linux/pm_wakeup.h>
#else
#include <linux/wakelock.h>
#endif

#include "camera_isp.h"
#include "camera_isp-vpu.h"
#include "mtk_vpu.h"

static void isp_composer_deinit(struct mtk_isp_p1_ctx *isp_ctx)
{
	struct mtk_isp_queue_work *framejob, *tmp_framejob;
	struct isp_p1_device *p1_dev = p1_ctx_to_dev(isp_ctx);
	struct platform_device *pdev = p1_dev->pdev;

	dev_info(&pdev->dev, "E. %s\n", __func__);

	list_for_each_entry_safe(framejob, tmp_framejob,
				 &isp_ctx->composer_eventlist.queue, list_entry) {
		list_del(&framejob->list_entry);
		kfree(framejob);
		isp_ctx->composer_eventlist.queueCnt--;
	}

	list_for_each_entry_safe(framejob, tmp_framejob,
				 &isp_ctx->composer_cmd_worklist.queue, list_entry) {
		list_del(&framejob->list_entry);
		kfree(framejob);
		isp_ctx->composer_cmd_worklist.queueCnt--;
	}
	wake_up_interruptible(&isp_ctx->composing_cmd_waitq);

	list_for_each_entry_safe(framejob, tmp_framejob,
				 &isp_ctx->composer_frame_worklist.queue, list_entry) {
		list_del(&framejob->list_entry);
		kfree(framejob);
		isp_ctx->composer_frame_worklist.queueCnt--;
	}
	wake_up_interruptible(&isp_ctx->composing_frame_waitq);

	atomic_set(&isp_ctx->num_composing, 0);
	atomic_set(&isp_ctx->num_frame_composing, 0);
	atomic_set(&isp_ctx->vpu_state, VPU_ISP_STATE_INVALID);

	flush_workqueue(isp_ctx->composer_cmd_wrkq);
	destroy_workqueue(isp_ctx->composer_cmd_wrkq);
	isp_ctx->composer_cmd_wrkq = NULL;

	flush_workqueue(isp_ctx->composer_frame_wrkq);
	destroy_workqueue(isp_ctx->composer_frame_wrkq);
	isp_ctx->composer_frame_wrkq = NULL;

	mutex_destroy(&isp_ctx->composer_tx_lock);
	mutex_destroy(&isp_ctx->composer_cmd_worklist.queuelock);
	mutex_destroy(&isp_ctx->composer_frame_worklist.queuelock);

	isp_ctx->composer_deinit_donecb(isp_ctx);

	dev_info(&pdev->dev, "X. %s\n", __func__);
}


static int isp_composer_rx_work(void *data)
{
	struct mtk_isp_vpu_cmd *ipi_msg_ptr;
	int ret, queuecnt, num;
	struct isp_vpu_param *cmdjob;
	struct mtk_isp_p1_ctx *isp_ctx = (struct mtk_isp_p1_ctx *)data;
	unsigned long flags;
	struct isp_p1_device *p1_dev = p1_ctx_to_dev(data);
	struct platform_device *pdev = p1_dev->pdev;

	dev_info(&pdev->dev, "E. %s\n", __func__);

	while (1) {
		spin_lock_irqsave(&isp_ctx->composer_eventlist.lock, flags);
		queuecnt = isp_ctx->composer_eventlist.queueCnt;
		spin_unlock_irqrestore(&isp_ctx->composer_eventlist.lock, flags);

		ret =
			wait_event_interruptible_timeout(isp_ctx->composer_event_thread.wq,
						       queuecnt, msecs_to_jiffies(16U));
		if (ret == 0) {
			/* Timeout */
			ret = -ETIME;

		} else if (-ERESTARTSYS == ret) {
			dev_err(&pdev->dev, "interrupted by a signal!\n");
		}

		if (queuecnt > 0) {
			spin_lock_irqsave(&isp_ctx->composer_eventlist.lock, flags);
			cmdjob =
			    list_first_entry(&isp_ctx->composer_eventlist.queue,
					     struct isp_vpu_param, list_entry);
			isp_ctx->composer_eventlist.queueCnt--;
			list_del(&cmdjob->list_entry);
			spin_unlock_irqrestore(&isp_ctx->composer_eventlist.lock, flags);
			ipi_msg_ptr = &cmdjob->cmd;
			dev_info(&pdev->dev, "%s %d\n", __func__,
				ipi_msg_ptr->cmd_id);
			switch (ipi_msg_ptr->cmd_id) {
			case ISP_CMD_INIT:
				break;
			case ISP_CMD_CONFIG:
				break;
			case ISP_CMD_STREAM:
				break;
			case ISP_CMD_DEINIT:
				break;
			case ISP_CMD_VPU_STATE:
				atomic_set(&isp_ctx->vpu_state, ipi_msg_ptr->cmd_data[0]);
				break;
			case ISP_CMD_ACK:
				num = atomic_dec_return(&isp_ctx->num_composing);
				dev_info(&pdev->dev, "Ipi queue size used: %d\n", num);
				if (ipi_msg_ptr->ack_cmd_id == ISP_CMD_DEINIT) {
					isp_composer_deinit(isp_ctx);
					dev_info(&pdev->dev, "X. %s deinit\n", __func__);
					kfree(cmdjob);
					return -1;
				}
				break;
			default:
				break;
			};
			kfree(cmdjob);
		}
	}
	dev_info(&pdev->dev, "X. %s\n", __func__);
	return ret;
}

static void isp_composer_handler(void *data, unsigned int len, void *priv)
{
	struct isp_vpu_param *cmdparam;
	struct mtk_isp_vpu_cmd *ipi_msg_ptr;
	struct mtk_isp_p1_ctx *isp_ctx;
	unsigned long flags;
	struct isp_p1_device *p1_dev;
	struct platform_device *pdev;

	WARN_ONCE(!data, "%s is failed due to NULL data\n", __func__);
	if (!data)
		return;

	WARN_ONCE(!data, "%s is failed due to incorrect data length\n", __func__);
	if (len != sizeof(cmdparam->cmd))
		return;

	ipi_msg_ptr = (struct mtk_isp_vpu_cmd *)data;

	cmdparam = kzalloc(sizeof(*cmdparam), GFP_ATOMIC);
	memcpy(&cmdparam->cmd, data, sizeof(cmdparam->cmd));
	WARN_ONCE(!data, "%s ipi_msg_ptr->drv_data=0x%x\n", __func__, ipi_msg_ptr->drv_data);
	isp_ctx = (struct mtk_isp_p1_ctx *)ipi_msg_ptr->drv_data;
	p1_dev = p1_ctx_to_dev(isp_ctx);
	pdev = p1_dev->pdev;

	dev_info(&pdev->dev, "IPI handler %d/0x%x, %d\n",
		ipi_msg_ptr->cmd_id, ipi_msg_ptr->cmd_data[0], len);

	spin_lock_irqsave(&isp_ctx->composer_eventlist.lock, flags);
	list_add_tail(&cmdparam->list_entry, &isp_ctx->composer_eventlist.queue);
	isp_ctx->composer_eventlist.queueCnt++;
	spin_unlock_irqrestore(&isp_ctx->composer_eventlist.lock, flags);

	wake_up(&isp_ctx->composer_event_thread.wq);
}

int isp_composer_init(struct mtk_isp_p1_ctx *isp_ctx)
{
	int ret = 0;
	struct isp_p1_device *p1_dev = p1_ctx_to_dev(isp_ctx);
	struct platform_device *pdev = p1_dev->pdev;

	dev_info(&pdev->dev, "%s\n", __func__);

	atomic_set(&isp_ctx->vpu_state, VPU_ISP_STATE_INVALID);

	vpu_ipi_register(p1_dev->vpu_pdev, IPI_ISP_CMD, isp_composer_handler,
			"AP ISP IPI", NULL);
	mutex_init(&isp_ctx->composer_tx_lock);
	init_waitqueue_head(&isp_ctx->composing_cmd_waitq);
	isp_ctx->composer_cmd_wrkq =
		alloc_ordered_workqueue("isp_cmd_composer", WQ_MEM_RECLAIM, 0);
	if (!isp_ctx->composer_cmd_wrkq) {
		ret = -ENOMEM;
		destroy_workqueue(isp_ctx->composer_cmd_wrkq);
		return ret;

	}

	init_waitqueue_head(&isp_ctx->composing_frame_waitq);
	isp_ctx->composer_frame_wrkq =
		alloc_ordered_workqueue("isp_frame_composer", WQ_MEM_RECLAIM, 0);
	if (!isp_ctx->composer_frame_wrkq) {
		ret = -ENOMEM;
		destroy_workqueue(isp_ctx->composer_frame_wrkq);
		return ret;

	}

	INIT_LIST_HEAD(&isp_ctx->composer_cmd_worklist.queue);
	mutex_init(&isp_ctx->composer_cmd_worklist.queuelock);
	isp_ctx->composer_cmd_worklist.queueCnt = 0;

	INIT_LIST_HEAD(&isp_ctx->composer_frame_worklist.queue);
	mutex_init(&isp_ctx->composer_frame_worklist.queuelock);
	isp_ctx->composer_frame_worklist.queueCnt = 0;

	init_waitqueue_head(&isp_ctx->composer_event_thread.wq);
	INIT_LIST_HEAD(&isp_ctx->composer_eventlist.queue);
	spin_lock_init(&isp_ctx->composer_eventlist.lock);
	isp_ctx->composer_eventlist.queueCnt = 0;

	isp_ctx->composer_event_thread.thread =
	    kthread_run(isp_composer_rx_work, (void *)isp_ctx, "isp_composer_rx");
	if (IS_ERR(isp_ctx->composer_event_thread.thread)) {
		dev_err(&pdev->dev, "unable to alloc workqueue\n");
		ret = PTR_ERR(isp_ctx->composer_event_thread.thread);
		isp_ctx->composer_event_thread.thread = NULL;
		return ret;
	}

	atomic_set(&isp_ctx->num_composing, 0);
	atomic_set(&isp_ctx->num_frame_composing, 0);
	atomic_set(&isp_ctx->vpu_state, VPU_ISP_STATE_BOOTING);
	return ret;
}

static void isp_composer_cmd_tx_work(struct work_struct *work)
{
	struct mtk_isp_queue_work *isp_composer_work =
	    container_of(work, struct mtk_isp_queue_work, frame_work);
	struct mtk_isp_p1_ctx *isp_ctx = isp_composer_work->isp_ctx;
	u32 num, usercount;
	int ret;
	struct isp_p1_device *p1_dev = p1_ctx_to_dev(isp_ctx);
	struct platform_device *pdev = p1_dev->pdev;

	num = atomic_read(&isp_ctx->num_composing);
	usercount = atomic_read(&isp_ctx->isp_user_cnt);

	while (num >= ISP_COMPOSING_MAX_NUM && usercount > 0) {
		ret =
		    wait_event_interruptible_timeout(isp_ctx->composing_cmd_waitq,
						     (num < ISP_COMPOSING_MAX_NUM),
						     msecs_to_jiffies(16U));
		num = atomic_read(&isp_ctx->num_composing);
		usercount = atomic_read(&isp_ctx->isp_user_cnt);

		if (-ERESTARTSYS == ret)
			dev_err(&pdev->dev, "interrupted by a signal!\n");
		else if (ret == 0)
			dev_info(&pdev->dev, "timeout queue used: %d\n", num);
		else
			dev_info(&pdev->dev, "wakeup  queue used: %d\n", num);
	};

	mutex_lock(&isp_ctx->composer_cmd_worklist.queuelock);
	isp_composer_work =
	    list_first_entry_or_null(&isp_ctx->composer_cmd_worklist.queue,
			struct mtk_isp_queue_work,
			list_entry);
	if (isp_composer_work == NULL) {
		mutex_unlock(&isp_ctx->composer_cmd_worklist.queuelock);
		return;
	}

	list_del(&isp_composer_work->list_entry);
	isp_ctx->composer_cmd_worklist.queueCnt--;
	mutex_unlock(&isp_ctx->composer_cmd_worklist.queuelock);

	if (atomic_read(&isp_ctx->vpu_state) == VPU_ISP_STATE_INVALID) {
		dev_err(&pdev->dev,
			"ignore IPI tyoe: %d, VPU state %d!\n",
			isp_composer_work->type,
			atomic_read(&isp_ctx->vpu_state));
		return;
	}

	dev_info(&pdev->dev,
		"IPI send cmd_id %d, %ld\n", isp_composer_work->cmd.cmd_id,
		sizeof(struct mtk_isp_vpu_cmd));
	mutex_lock(&isp_ctx->composer_tx_lock);
	vpu_ipi_send(p1_dev->vpu_pdev,
		IPI_ISP_CMD,
		&isp_composer_work->cmd,
		sizeof(isp_composer_work->cmd));
	mutex_unlock(&isp_ctx->composer_tx_lock);

	num = atomic_inc_return(&isp_ctx->num_composing);

	dev_info(&pdev->dev, "%s Ipi queue size used: %d", __func__, num);
	kfree(isp_composer_work);
}

static void isp_composer_frame_tx_work(struct work_struct *work)
{
	struct mtk_isp_queue_work *isp_composer_work =
	    container_of(work, struct mtk_isp_queue_work, frame_work);
	struct mtk_isp_p1_ctx *isp_ctx = isp_composer_work->isp_ctx;
	u32 num, frame_num, usercount;
	int ret;
	struct isp_p1_device *p1_dev = p1_ctx_to_dev(isp_ctx);
	struct platform_device *pdev = p1_dev->pdev;

	frame_num = atomic_read(&isp_ctx->num_frame_composing);
	num = atomic_read(&isp_ctx->num_composing);
	usercount = atomic_read(&isp_ctx->isp_user_cnt);

	while ((frame_num >= ISP_FRAME_COMPOSING_MAX_NUM ||
			num >= ISP_COMPOSING_MAX_NUM) && usercount > 0) {
		ret =
			wait_event_interruptible_timeout(isp_ctx->composing_frame_waitq,
							 (frame_num < ISP_FRAME_COMPOSING_MAX_NUM) &&
							 (num < ISP_COMPOSING_MAX_NUM),
							 msecs_to_jiffies(16U));

		num = atomic_read(&isp_ctx->num_composing);
		frame_num = atomic_read(&isp_ctx->num_frame_composing);
		usercount = atomic_read(&isp_ctx->isp_user_cnt);

		if (-ERESTARTSYS == ret)
			dev_err(&pdev->dev,
				"interrupted by a signal!\n");
		else if (ret == 0)
			dev_info(&pdev->dev,
				"timeout frame_num:%d,  queue used: %d\n", frame_num, num);
		else
			dev_info(&pdev->dev,
				"wakeup frame_num:%d,  queue used: %d\n", frame_num, num);
	};

	mutex_lock(&isp_ctx->composer_frame_worklist.queuelock);
	isp_composer_work =
	    list_first_entry_or_null(&isp_ctx->composer_frame_worklist.queue,
			struct mtk_isp_queue_work,
			list_entry);
	if (isp_composer_work == NULL) {
		mutex_unlock(&isp_ctx->composer_frame_worklist.queuelock);
		return;
	}

	list_del(&isp_composer_work->list_entry);
	isp_ctx->composer_frame_worklist.queueCnt--;
	mutex_unlock(&isp_ctx->composer_frame_worklist.queuelock);

	if (atomic_read(&isp_ctx->vpu_state) == VPU_ISP_STATE_INVALID) {
		dev_err(&pdev->dev, "ignore IPI tyoe: %d, VPU state %d!\n",
			isp_composer_work->type,
			atomic_read(&isp_ctx->vpu_state));
		return;
	}

	dev_info(&pdev->dev, "IPI send magic_num %d, %ld\n",
		isp_composer_work->frameparams.magic_num,
		sizeof(struct p1_frame_param));
	mutex_lock(&isp_ctx->composer_tx_lock);
	vpu_ipi_send(p1_dev->vpu_pdev,
		IPI_ISP_FRAME,
		&isp_composer_work->frameparams,
		sizeof(isp_composer_work->frameparams));
	mutex_unlock(&isp_ctx->composer_tx_lock);

	frame_num = atomic_inc_return(&isp_ctx->num_frame_composing);
	num = atomic_inc_return(&isp_ctx->num_composing);

	dev_info(&pdev->dev, "%s Ipi queue size used: %d", __func__, num);
	kfree(isp_composer_work);
}

void isp_composer_enqueue(struct mtk_isp_p1_ctx *isp_ctx,
			void *data,
			enum mtk_isp_vpu_ipi_type type)
{
	struct mtk_isp_queue_work *isp_composer_work = NULL;
	struct isp_p1_device *p1_dev = p1_ctx_to_dev(isp_ctx);
	struct platform_device *pdev = p1_dev->pdev;

	isp_composer_work = kzalloc(sizeof(*isp_composer_work), GFP_KERNEL);
	isp_composer_work->isp_ctx = isp_ctx;
	isp_composer_work->type = type;
	switch (type) {
	case VPU_ISP_CMD:
		memcpy(&isp_composer_work->cmd, data, sizeof(isp_composer_work->cmd));

		mutex_lock(&isp_ctx->composer_cmd_worklist.queuelock);
		list_add_tail(&isp_composer_work->list_entry,
				&isp_ctx->composer_cmd_worklist.queue);
		isp_ctx->composer_cmd_worklist.queueCnt++;
		mutex_unlock(&isp_ctx->composer_cmd_worklist.queuelock);

		INIT_WORK(&isp_composer_work->frame_work, isp_composer_cmd_tx_work);
		queue_work(isp_ctx->composer_cmd_wrkq, &isp_composer_work->frame_work);
		break;
	case VPU_ISP_FRAME:
		memcpy(&isp_composer_work->frameparams, data,
		       sizeof(isp_composer_work->frameparams));

		mutex_lock(&isp_ctx->composer_frame_worklist.queuelock);
		list_add_tail(&isp_composer_work->list_entry,
			&isp_ctx->composer_frame_worklist.queue);
		isp_ctx->composer_frame_worklist.queueCnt++;
		mutex_unlock(&isp_ctx->composer_frame_worklist.queuelock);

		INIT_WORK(&isp_composer_work->frame_work, isp_composer_frame_tx_work);
		queue_work(isp_ctx->composer_frame_wrkq,
			&isp_composer_work->frame_work);
		break;
	default:
		dev_err(&pdev->dev, "Unknown ipi type(%d)\n", type);
		break;
	}
}

void isp_composer_hw_init(struct mtk_isp_p1_ctx *isp_ctx)
{
	struct img_buffer frameparam;
	u32 size;
	struct mtk_isp_vpu_cmd composer_tx_cmd;
	struct isp_p1_device *p1_dev = p1_ctx_to_dev(isp_ctx);
	struct platform_device *pdev = p1_dev->pdev;

	dev_info(&pdev->dev, "%s\n", __func__);

	isp_ctx->isp_hw_module = ISP_CAM_B_IDX;
	isp_ctx->scp_mem_va = vpu_get_reserve_mem_virt(ISP_MEM_ID);
	isp_ctx->scp_mem_pa = vpu_get_reserve_mem_phys(ISP_MEM_ID);
	size = (u32) vpu_get_reserve_mem_size(ISP_MEM_ID);

	dev_info(&pdev->dev, "isp scp mem: va:0x%llx, pa:0x%llx\n",
			isp_ctx->scp_mem_va, isp_ctx->scp_mem_pa);

	frameparam.pa = (u32) isp_ctx->scp_mem_pa;

	dev_info(&pdev->dev,
		"isp scp mem: pa:0x%0x, sz:0x%x\n", frameparam.pa, size);
	if (isp_ctx->scp_mem_va != 0 && size > 0)
		memset((void *)isp_ctx->scp_mem_va, 0, size);

	memset(&composer_tx_cmd, 0, sizeof(composer_tx_cmd));
	composer_tx_cmd.cmd_id = ISP_CMD_INIT;
	composer_tx_cmd.drv_data = (__u64) isp_ctx;
	composer_tx_cmd.frameparam.hwModule = isp_ctx->isp_hw_module;
	memcpy(&composer_tx_cmd.frameparam.cq_addr,
			&frameparam, sizeof(struct img_buffer));
	isp_composer_enqueue(isp_ctx, &composer_tx_cmd, VPU_ISP_CMD);
}

void isp_composer_hw_config(struct mtk_isp_p1_ctx *isp_ctx,
				struct p1_config_param *config_param)
{
	struct mtk_isp_vpu_cmd composer_tx_cmd;
	struct isp_p1_device *p1_dev = p1_ctx_to_dev(isp_ctx);
	struct platform_device *pdev = p1_dev->pdev;

	dev_info(&pdev->dev, "%s\n", __func__);

	memset(&composer_tx_cmd, 0, sizeof(composer_tx_cmd));
	composer_tx_cmd.cmd_id = ISP_CMD_CONFIG;
	composer_tx_cmd.drv_data = (__u64) isp_ctx;
	memcpy(&composer_tx_cmd.cmd_data[0],
		config_param,
		sizeof(struct p1_config_param));
	isp_composer_enqueue(isp_ctx, &composer_tx_cmd, VPU_ISP_CMD);
}

void isp_composer_stream(struct mtk_isp_p1_ctx *isp_ctx, int on)
{
	struct mtk_isp_vpu_cmd composer_tx_cmd;

	memset(&composer_tx_cmd, 0, sizeof(composer_tx_cmd));
	composer_tx_cmd.cmd_id = ISP_CMD_STREAM;
	composer_tx_cmd.drv_data = (__u64) isp_ctx;
	memcpy(&composer_tx_cmd.cmd_data[0], &on, sizeof(on));
	isp_composer_enqueue(isp_ctx, &composer_tx_cmd, VPU_ISP_CMD);
}

void isp_composer_hw_deinit(struct mtk_isp_p1_ctx *isp_ctx,
				void (*donecb)(void *data))
{
	int dummy_val = 0;
	struct isp_p1_device *p1_dev = p1_ctx_to_dev(isp_ctx);
	struct platform_device *pdev = p1_dev->pdev;

	struct mtk_isp_vpu_cmd composer_tx_cmd;

	dev_info(&pdev->dev, "%s\n", __func__);

	memset(&composer_tx_cmd, 0, sizeof(composer_tx_cmd));
	composer_tx_cmd.cmd_id = ISP_CMD_DEINIT;
	composer_tx_cmd.drv_data = (__u64) isp_ctx;
	memcpy(&composer_tx_cmd.cmd_data[0], &dummy_val, sizeof(dummy_val));
	isp_ctx->composer_deinit_donecb = donecb;
	isp_composer_enqueue(isp_ctx, &composer_tx_cmd, VPU_ISP_CMD);
}
