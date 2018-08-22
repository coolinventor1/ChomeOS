// SPDX-License-Identifier: GPL-2.0 WITH Linux-syscall-note
/*
 * Copyright (c) 2018 MediaTek Inc.
 * Author: Holmes Chiou <holmes.chiou@mediatek.com>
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

#include <linux/of_device.h>
#include <linux/module.h>
#include <linux/device.h>
#include <linux/cdev.h>
#include <linux/uaccess.h> /* copy_from_user */
#include <linux/kthread.h> /* thread functions */
#include <linux/pm_runtime.h>
#include <linux/dma-iommu.h>
#include <linux/slab.h> /* kzalloc and kfree */

#include "soc/mediatek/smi.h"
#include "mtk_vpu.h"
#include "mtk-mdp3-cmdq.h"

#include "camera_dip.h"
#include "camera_dip_core.h"


#define DIP_DEV_NAME		"camera-dip"

#define DIP_COMPOSER_THREAD_TIMEOUT     (16U)
#define DIP_COMPOSING_WQ_TIMEOUT	(16U)
#define DIP_COMPOSING_MAX_NUM		(3)
#define DIP_FLUSHING_WQ_TIMEOUT		(16U)

#define DIP_MAX_ERR_COUNT		(188U)


#define DIP_SUB_FRM_DATA_SIZE		(160*1024)
#define DIP_COMP_DATA_OFFSET		(12*1024)
#define DIP_TUNING_DATA_OFFSET		(128*1024)


#define DIP_SUB_FRM_DATA_NUM	   (32)

#define DIP_SCP_WORKINGBUF_OFFSET	(5*1024*1024)
#define DIP_IOMMU_ENABLE		(1)

#define GET_ID_FROM_INDEX(X)	   ((X&0xFFFF0000)>>16)
/* ------------------------------------------------------------------------- */

#define MyTag "[DIP]"

#define DIP_DEBUG
#ifdef DIP_DEBUG
#define LOG_DBG(format, args...) pr_info(MyTag "[%s] " format, __func__, ##args)
#else
#define LOG_DBG(format, args...)
#endif

#define LOG_INF(format, args...) pr_info(MyTag "[%s] " format, __func__, ##args)
#define LOG_WRN(format, args...) pr_info(MyTag "[%s] " format, __func__, ##args)
#define LOG_ERR(format, args...) pr_info(MyTag "[%s] " format, __func__, ##args)

/*******************************************************************************
 *
 ********************************************************************************/
static const struct of_device_id dip_of_ids[] = {
	/* Remider: Add this device node manually in .dtsi */
	{ .compatible = "mediatek,mt8183-dip", },
	{}
};


/*******************************************************************************
 *
 ********************************************************************************/
static inline void Prepare_Enable_ccf_clock(struct dip_device *dip_dev)
{
	int ret;

	ret = mtk_smi_larb_get(dip_dev->larb_dev);
	if (ret)
		LOG_ERR("cannot get smi larb clock\n");

	ret = clk_prepare_enable(dip_dev->dip_clk.DIP_IMG_LARB5);
	if (ret)
		LOG_ERR("cannot prepare and enable DIP_IMG_LARB5 clock\n");

	ret = clk_prepare_enable(dip_dev->dip_clk.DIP_IMG_DIP);
	if (ret)
		LOG_ERR("cannot prepare and enable DIP_IMG_DIP clock\n");

}

static inline void Disable_Unprepare_ccf_clock(struct dip_device *dip_dev)
{
	clk_disable_unprepare(dip_dev->dip_clk.DIP_IMG_DIP);
	clk_disable_unprepare(dip_dev->dip_clk.DIP_IMG_LARB5);
	mtk_smi_larb_put(dip_dev->larb_dev);
}


static void mtk_dip_notify(void *data)
{
	struct mtk_dip_ctx	*dip_ctx;
	struct img_frameparam	*framejob;
	struct dip_user_id	*user_id;
	struct img_ipi_frameparam	*frameparam;
	struct dip_subframe	*buf, *tmpbuf;
	u32 num;
	bool found = false;

	frameparam = (struct img_ipi_frameparam *) data;
	dip_ctx = (struct mtk_dip_ctx *)frameparam->drv_data;
	framejob = container_of(frameparam, struct img_frameparam, frameparam);

	mutex_lock(&dip_ctx->dip_usedbufferlist.queuelock);
	list_for_each_entry_safe(buf, tmpbuf,
				 &dip_ctx->dip_usedbufferlist.queue,
				 list_entry) {
		if (buf->buffer.pa == frameparam->subfrm_data.pa) {
			list_del(&buf->list_entry);
			dip_ctx->dip_usedbufferlist.queueCnt--;
			found = true;
			LOG_DBG("Find used buffer (%x)\n", buf->buffer.pa);
			break;
		}
	}
	mutex_unlock(&dip_ctx->dip_usedbufferlist.queuelock);

	if (!found) {
		LOG_ERR("frame_no(%d) could not find matched buffer(%x), usedbuffer count(%d)\n",
			frameparam->frame_no, frameparam->subfrm_data.pa,
			dip_ctx->dip_usedbufferlist.queueCnt);

		frameparam->state = FRAME_STATE_ERROR;

	} else {

		mutex_lock(&dip_ctx->dip_freebufferlist.queuelock);
		list_add_tail(&buf->list_entry,
			      &dip_ctx->dip_freebufferlist.queue);
		dip_ctx->dip_freebufferlist.queueCnt++;
		mutex_unlock(&dip_ctx->dip_freebufferlist.queuelock);

		frameparam->state = FRAME_STATE_DONE;
	}

	if (dip_ctx->v4l2cb)
		dip_ctx->v4l2cb(frameparam, dip_ctx->v4l2_pdev);
	else
		LOG_DBG("No callback is exist\n");

	found = false;
	mutex_lock(&dip_ctx->dip_useridlist.queuelock);
	list_for_each_entry(user_id, &dip_ctx->dip_useridlist.queue, list_entry) {
		if (GET_ID_FROM_INDEX(frameparam->index) == user_id->id) {
			user_id->num--;
			LOG_DBG("user_id(%x) is found, and cnt: %d\n",
				user_id->id, user_id->num);
			found = true;
			break;
		}
	}
	mutex_unlock(&dip_ctx->dip_useridlist.queuelock);
	wake_up(&dip_ctx->flushing_wq);
	LOG_DBG("frame_no(%d) is finished\n", framejob->frameparam.frame_no);
	kfree(framejob);

	num = atomic_dec_return(&dip_ctx->num_running);
	LOG_DBG("Running count: %d\n", num);

}

static void mdp_cb_worker(struct work_struct *work)
{
	struct mtk_mdpcb_work *mdpcb_work;

	mdpcb_work = container_of(work, struct mtk_mdpcb_work, frame_work);

	LOG_DBG("frame_no(%d) would call mtk_dip_notify\n",
		mdpcb_work->frameparams->frame_no);
	mtk_dip_notify(mdpcb_work->frameparams);
	kfree(mdpcb_work);
}

/* Maybe in IRQ context of cmdq */
void dip_mdp_cb_func(struct cmdq_cb_data data)
{
	struct img_ipi_frameparam *frameparam;
	struct mtk_dip_ctx *dip_ctx;
	struct mtk_mdpcb_work *mdpcb_work;

	frameparam = (struct img_ipi_frameparam *)data.data;
	dip_ctx =  (struct mtk_dip_ctx *)frameparam->drv_data;

	mdpcb_work = kzalloc(sizeof(*mdpcb_work), GFP_ATOMIC);
	/* This frame should be drop*/
	if (!mdpcb_work) {
		LOG_ERR("frame_no(%d) is lost", frameparam->frame_no);
		return;
	}

	INIT_WORK(&mdpcb_work->frame_work, mdp_cb_worker);
	mdpcb_work->frameparams = frameparam;

	queue_work(dip_ctx->mdpcb_workqueue, &mdpcb_work->frame_work);
}

static void dip_vpu_handler(void *data, unsigned int len, void *priv)
{
	struct img_frameparam *framejob;
	struct img_ipi_frameparam *frameparam;
	struct mtk_dip_ctx *dip_ctx;
	u32 num;


	framejob = kzalloc(sizeof(*framejob), GFP_ATOMIC);
	if (!framejob) {
		LOG_ERR("frame_no(%d) is lost",
			frameparam->frame_no);
		return;
	}

	frameparam = (struct img_ipi_frameparam *)data;

	dip_ctx = (struct mtk_dip_ctx *)frameparam->drv_data;

	wake_up(&dip_ctx->composing_wq);
	memcpy(&framejob->frameparam, data, sizeof(framejob->frameparam));
	num = atomic_dec_return(&dip_ctx->num_composing);

	mutex_lock(&dip_ctx->dip_gcejoblist.queuelock);
	list_add_tail(&framejob->list_entry, &dip_ctx->dip_gcejoblist.queue);
	dip_ctx->dip_gcejoblist.queueCnt++;
	mutex_unlock(&dip_ctx->dip_gcejoblist.queuelock);

	LOG_DBG("frame_no(%d) is back, composing num: %d\n",
		frameparam->frame_no, num);

	wake_up(&dip_ctx->dip_runner_thread.wq);


}

static int dip_send(struct platform_device *pdev, enum ipi_id id,
			void *buf, unsigned int  len, unsigned int wait)
{
#if 0   //DIP_UT
	diput_scp_ipi_send(id, buf, len, 0, SCP_A_ID);
#else
	vpu_ipi_send(pdev, id, buf, len);
#endif
	return 0;
}

static int dip_runner_func(void *data)
{
	struct img_frameparam	*framejob;
	struct mtk_dip_ctx	*dip_ctx;
	struct dip_user_id	*user_id;
	bool			found;
	u32			queuecnt, num;
	int			ret;


	dip_ctx = (struct mtk_dip_ctx *) data;

	while (1) {

		mutex_lock(&dip_ctx->dip_gcejoblist.queuelock);
		queuecnt = dip_ctx->dip_gcejoblist.queueCnt;
		mutex_unlock(&dip_ctx->dip_gcejoblist.queuelock);

		ret = wait_event_interruptible_timeout(
			dip_ctx->dip_runner_thread.wq,
			queuecnt,
			msecs_to_jiffies(DIP_COMPOSER_THREAD_TIMEOUT));

		if (ret == 0) {
			/* Timeout */
			ret = -ETIME;

		} else if (ret == -ERESTARTSYS) {
			LOG_ERR("interrupted by a signal!\n");
		}

		if (queuecnt > 0) {

			mutex_lock(&dip_ctx->dip_gcejoblist.queuelock);
			framejob = list_first_entry(
					&dip_ctx->dip_gcejoblist.queue,
					struct img_frameparam, list_entry);

			dip_ctx->dip_gcejoblist.queueCnt--;
			list_del(&framejob->list_entry);
			mutex_unlock(&dip_ctx->dip_gcejoblist.queuelock);

			found = false;
			mutex_lock(&dip_ctx->dip_useridlist.queuelock);
			list_for_each_entry(user_id,
						&dip_ctx->dip_useridlist.queue,
						list_entry) {

				if (GET_ID_FROM_INDEX(framejob->frameparam.index) == user_id->id) {
					found = true;
					break;
				}
			}
			mutex_unlock(&dip_ctx->dip_useridlist.queuelock);

			if (!found) {
				LOG_ERR("frame_no(%d) index: %x is abnormal\n",
					framejob->frameparam.frame_no,
					framejob->frameparam.index);
				/* Due to error index
				 * DIP driver could NOT
				 * notify the V4L2 common driver to return buffer
				 */
				kfree(framejob);
				continue;
			}

			mutex_lock(&dip_ctx->dip_useridlist.queuelock);
			if (user_id->state == DIP_STATE_STREAMOFF) {
				mutex_unlock(&dip_ctx->dip_useridlist.queuelock);

				framejob->frameparam.state = FRAME_STATE_STREAMOFF;
				if (dip_ctx->v4l2cb)
					dip_ctx->v4l2cb(&framejob->frameparam, dip_ctx->v4l2_pdev);
				else
					LOG_DBG("No callback is exist\n");

				mutex_lock(&dip_ctx->dip_useridlist.queuelock);
				user_id->num--;
				mutex_unlock(&dip_ctx->dip_useridlist.queuelock);

				LOG_DBG("user_id(%x) is streamoff,current num: %d and frame_no(%d) is flushed\n",
					user_id->id, user_id->num, framejob->frameparam.frame_no);

				kfree(framejob);
				continue;
			}
			mutex_unlock(&dip_ctx->dip_useridlist.queuelock);


			LOG_DBG("MDP Run frame_no(%d) and the rest joblist count: %d\n",
				framejob->frameparam.frame_no,
				dip_ctx->dip_gcejoblist.queueCnt);

			/* Call MDP/GCE API to do HW excecution */
			/* Pass the framejob to MDP driver      */
			/*				        */
			framejob->frameparam.state = FRAME_STATE_COMPOSING;

			mdp_cmdq_sendtask(dip_ctx->mdp_pdev,
			(struct img_config *) framejob->frameparam.config_data.va,
			&framejob->frameparam, NULL, false,
			dip_mdp_cb_func, (void *)&framejob->frameparam);

			num = atomic_inc_return(&dip_ctx->num_running);
			LOG_DBG("MDP Running num: %d\n", num);

		}

		if (kthread_should_stop())
			do_exit(0);

	};

	return 0;
}



static void dip_submit_worker(struct work_struct *work)
{
	struct mtk_dip_work *dip_work =
			container_of(work, struct mtk_dip_work, frame_work);

	struct mtk_dip_ctx  *dip_ctx = dip_work->dip_ctx;
	struct dip_subframe *buf;
	u32 len, num;
	int ret;

	num  = atomic_read(&dip_ctx->num_composing);

	mutex_lock(&dip_ctx->dip_useridlist.queuelock);
	if (dip_work->user_id->state == DIP_STATE_STREAMOFF) {
		mutex_unlock(&dip_ctx->dip_useridlist.queuelock);

		dip_work->frameparams.state = FRAME_STATE_STREAMOFF;
		if (dip_ctx->v4l2cb)
			dip_ctx->v4l2cb(&dip_work->frameparams, dip_ctx->v4l2_pdev);
		else
			LOG_DBG("No callback is exist\n");

		mutex_lock(&dip_ctx->dip_useridlist.queuelock);
		dip_work->user_id->num--;
		LOG_DBG("user_id(%x) is streamoff and num: %d, frame_no(%d) index: %x\n",
			dip_work->user_id->id, dip_work->user_id->num,
			dip_work->frameparams.frame_no, dip_work->frameparams.index);
		mutex_unlock(&dip_ctx->dip_useridlist.queuelock);

		goto free_work_list;
	}
	mutex_unlock(&dip_ctx->dip_useridlist.queuelock);

	while (num >= DIP_COMPOSING_MAX_NUM) {
		ret = wait_event_interruptible_timeout(dip_ctx->composing_wq,
				(num < DIP_COMPOSING_MAX_NUM),
				msecs_to_jiffies(DIP_COMPOSING_WQ_TIMEOUT));

		if (ret == -ERESTARTSYS)
			LOG_ERR("interrupted by a signal!\n");
		else if (ret == 0)
			LOG_DBG("timeout frame_no(%d), num: %d\n",
				dip_work->frameparams.frame_no, num);
		else
			LOG_DBG("wakeup frame_no(%d), num: %d\n",
				dip_work->frameparams.frame_no, num);

		num = atomic_read(&dip_ctx->num_composing);
	};

	mutex_lock(&dip_ctx->dip_freebufferlist.queuelock);
	if (list_empty(&dip_ctx->dip_freebufferlist.queue)) {

		mutex_unlock(&dip_ctx->dip_freebufferlist.queuelock);

		LOG_ERR("frame_no(%d) index: %x no free buffer: %d\n", dip_work->frameparams.frame_no,
			dip_work->frameparams.index,
			dip_ctx->dip_freebufferlist.queueCnt);

		/* Call callback to notify V4L2 common framework for failure of enqueue */
		dip_work->frameparams.state = FRAME_STATE_ERROR;
		if (dip_ctx->v4l2cb)
			dip_ctx->v4l2cb(&dip_work->frameparams, dip_ctx->v4l2_pdev);
		else
			LOG_DBG("No callback is exist\n");


		mutex_lock(&dip_ctx->dip_useridlist.queuelock);
		dip_work->user_id->num--;
		mutex_unlock(&dip_ctx->dip_useridlist.queuelock);

		goto free_work_list;
	}

	buf = list_first_entry(&dip_ctx->dip_freebufferlist.queue,
				struct dip_subframe,
				list_entry);
	list_del(&buf->list_entry);
	dip_ctx->dip_freebufferlist.queueCnt--;
	mutex_unlock(&dip_ctx->dip_freebufferlist.queuelock);

	mutex_lock(&dip_ctx->dip_usedbufferlist.queuelock);
	list_add_tail(&buf->list_entry, &dip_ctx->dip_usedbufferlist.queue);
	dip_ctx->dip_usedbufferlist.queueCnt++;
	mutex_unlock(&dip_ctx->dip_usedbufferlist.queuelock);

	memcpy(&dip_work->frameparams.subfrm_data,
		&buf->buffer, sizeof(buf->buffer));

	memcpy(&dip_work->frameparams.config_data,
		&buf->config_data, sizeof(buf->config_data));

	if (dip_work->frameparams.tuning_data.pa == 0) {
		LOG_DBG("frame_no(%d) has no tuning_data\n",
			dip_work->frameparams.frame_no);

		memcpy(&dip_work->frameparams.tuning_data,
			&buf->tuning_buf, sizeof(buf->tuning_buf));
	}

	dip_work->frameparams.drv_data = (u64)dip_ctx;
	dip_work->frameparams.state = FRAME_STATE_COMPOSING;
	/* LOG_DBG("drv_data: %llx buf pa: %x\n", dip_work->frameparams.drv_data, buf->buffer.pa); */

	dip_send(dip_ctx->vpu_pdev, IPI_DIP_FRAME, (void *)&dip_work->frameparams, sizeof(dip_work->frameparams), 0);
	num = atomic_inc_return(&dip_ctx->num_composing);

free_work_list:

	mutex_lock(&dip_ctx->dip_worklist.queuelock);
	list_del(&dip_work->list_entry);
	dip_ctx->dip_worklist.queueCnt--;
	len = dip_ctx->dip_worklist.queueCnt;
	mutex_unlock(&dip_ctx->dip_worklist.queuelock);


	LOG_DBG("frame_no(%d) index: %x, worklist count: %d, composing num: %d\n",
		dip_work->frameparams.frame_no, dip_work->frameparams.index,
		len, num);

	kfree(dip_work);

}
/*****************************************************************************
 *
 *****************************************************************************/
static void dip_setclock(struct dip_device *dip_dev, bool En)
{

	if (En) {
		LOG_DBG("CCF:prepare_enable clk\n");
		Prepare_Enable_ccf_clock(dip_dev); /* !!cannot be used in spinlock!! */
	} else {		/* Disable clock. */
		LOG_DBG("CCF:disable_unprepare clk\n");
		Disable_Unprepare_ccf_clock(dip_dev); /* !!cannot be used in spinlock!! */
	}
}

int dip_open_context(struct dip_device *dip_dev)
{
	u32 i;
	phys_addr_t scp_mem_pa;
	u64 scp_mem_va;
	int ret = 0;
	struct mtk_dip_ctx *dip_ctx;

	dip_ctx = &dip_dev->dip_ctx;

	dip_ctx->mdp_pdev = mdp_get_plat_device(dip_dev->pdev);
	if (!dip_ctx->mdp_pdev) {
		LOG_DBG("Failed to get MDP device\n");
		return -EINVAL;
	}

	dip_ctx->vpu_pdev = vpu_get_plat_device(dip_dev->pdev);
	if (!dip_ctx->vpu_pdev) {
		LOG_DBG("Failed to get VPU device\n");
		return -EINVAL;
	}

	init_waitqueue_head(&dip_ctx->dip_runner_thread.wq);

	/*  All lists in DIP initialization */
	INIT_LIST_HEAD(&dip_ctx->dip_gcejoblist.queue);
	mutex_init(&dip_ctx->dip_gcejoblist.queuelock);
	dip_ctx->dip_gcejoblist.queueCnt = 0;

	INIT_LIST_HEAD(&dip_ctx->dip_freebufferlist.queue);
	mutex_init(&dip_ctx->dip_freebufferlist.queuelock);
	dip_ctx->dip_freebufferlist.queueCnt = 0;

	INIT_LIST_HEAD(&dip_ctx->dip_usedbufferlist.queue);
	mutex_init(&dip_ctx->dip_usedbufferlist.queuelock);
	dip_ctx->dip_usedbufferlist.queueCnt = 0;


	dip_ctx->mdpcb_workqueue = create_singlethread_workqueue("mdp_callback");
	if (!dip_ctx->mdpcb_workqueue) {
		dev_err(&dip_dev->pdev->dev, "unable to alloc mdpcb workqueue\n");
		ret = -ENOMEM;
		goto err_alloc_mdpcb_wq;
	}

	dip_ctx->composer_wq = create_singlethread_workqueue("dip_composer");
	if (!dip_ctx->composer_wq) {
		dev_err(&dip_dev->pdev->dev, "unable to alloc composer workqueue\n");
		ret = -ENOMEM;
		goto err_alloc_composer_wq;
	}
	init_waitqueue_head(&dip_ctx->composing_wq);
	init_waitqueue_head(&dip_ctx->flushing_wq);

	INIT_LIST_HEAD(&dip_ctx->dip_worklist.queue);
	mutex_init(&dip_ctx->dip_worklist.queuelock);
	dip_ctx->dip_worklist.queueCnt = 0;


	INIT_LIST_HEAD(&dip_ctx->dip_useridlist.queue);
	mutex_init(&dip_ctx->dip_useridlist.queuelock);
	dip_ctx->dip_useridlist.queueCnt = 0;

	dip_ctx->dip_runner_thread.thread =
		kthread_run(dip_runner_func, (void *)dip_ctx, "dip_runner");

	if (IS_ERR(dip_ctx->dip_runner_thread.thread)) {
		dev_err(&dip_dev->pdev->dev, "unable to alloc workqueue\n");
		ret = PTR_ERR(dip_ctx->dip_runner_thread.thread);
		dip_ctx->dip_runner_thread.thread = NULL;
		goto err_create_thread;
	}

	scp_mem_va = vpu_get_reserve_mem_virt(ISP_MEM_ID);
	scp_mem_pa = vpu_get_reserve_mem_phys(ISP_MEM_ID);
	dip_ctx->scp_workingbuf_addr = scp_mem_pa + DIP_SCP_WORKINGBUF_OFFSET;
	LOG_DBG("scp_mem_va: %llx, pa: %llx\n", scp_mem_va, (u64)scp_mem_pa);


	vpu_ipi_register(dip_ctx->vpu_pdev, IPI_DIP_FRAME, dip_vpu_handler,
			"dip_vpu_handler", NULL);
	/* Add debug ID  */

	for (i = 0; i < DIP_SUB_FRM_DATA_NUM; i++) {
		u32 size_align;
		struct dip_subframe *buf;
		struct sg_table *sgt;

		buf = kzalloc(sizeof(*buf), GFP_KERNEL);
		if (!buf) {
			LOG_ERR("Failed to allocate due to no memory");
			ret = -ENOMEM;
			goto err_create_thread;
		}


		/* Total: 0 ~ 160 KB */
		buf->buffer.pa = scp_mem_pa + i * DIP_SUB_FRM_DATA_SIZE;
		buf->buffer.va = scp_mem_va + i * DIP_SUB_FRM_DATA_SIZE;

		/* Total: 12 ~ 128 KB */
		buf->config_data.pa = buf->buffer.pa + DIP_COMP_DATA_OFFSET;
		buf->config_data.va = buf->buffer.va + DIP_COMP_DATA_OFFSET;

		/* Tuning: 128 ~ 160 KB */
		buf->tuning_buf.pa = buf->buffer.pa + DIP_TUNING_DATA_OFFSET;
		/* no va for tuning_buf, va should be 0 */

		/* get iova */
		sgt = &buf->table;
		sg_alloc_table(sgt, 1, GFP_KERNEL);
		size_align = round_up(DIP_SUB_FRM_DATA_SIZE, PAGE_SIZE);
		sg_dma_address(sgt->sgl) = buf->buffer.pa;
		sg_dma_len(sgt->sgl) = size_align;
#if DIP_IOMMU_ENABLE
		dma_map_sg_attrs(&dip_dev->pdev->dev, sgt->sgl, 1,
				 DMA_BIDIRECTIONAL, DMA_ATTR_SKIP_CPU_SYNC);
		buf->buffer.iova = sg_dma_address(buf->table.sgl);
		buf->tuning_buf.iova = buf->buffer.iova + DIP_TUNING_DATA_OFFSET;
#endif
		LOG_DBG("buf pa (%d): %x, %x\n", i,
			buf->buffer.pa,
			buf->buffer.iova);

		LOG_DBG("config_data pa (%d): %x, %llx\n", i,
			buf->config_data.pa,
			buf->config_data.va);

		LOG_DBG("tuning_buf pa (%d): %x, %x\n", i,
			buf->tuning_buf.pa,
			buf->tuning_buf.iova);

		list_add_tail(&buf->list_entry,
				&dip_ctx->dip_freebufferlist.queue);
		dip_ctx->dip_freebufferlist.queueCnt++;
	}


	return 0;

err_create_thread:
	mutex_destroy(&dip_ctx->dip_useridlist.queuelock);
	mutex_destroy(&dip_ctx->dip_worklist.queuelock);
	mutex_destroy(&dip_ctx->dip_usedbufferlist.queuelock);
	mutex_destroy(&dip_ctx->dip_freebufferlist.queuelock);
	mutex_destroy(&dip_ctx->dip_gcejoblist.queuelock);

err_alloc_composer_wq:
	destroy_workqueue(dip_ctx->composer_wq);

err_alloc_mdpcb_wq:
	destroy_workqueue(dip_ctx->mdpcb_workqueue);

	return ret;
}

int dip_release_context(struct dip_device *dip_dev)
{
	u32 i = 0;
	struct dip_subframe *buf, *tmpbuf;
	struct mtk_dip_work *dip_work, *tmp_work;
	struct dip_user_id  *dip_userid, *tmp_id;
	struct mtk_dip_ctx *dip_ctx;

	dip_ctx = &dip_dev->dip_ctx;
	LOG_DBG("composer work queue = %d\n", dip_ctx->dip_worklist.queueCnt);

	list_for_each_entry_safe(dip_work, tmp_work,
			&dip_ctx->dip_worklist.queue,
			list_entry) {

		list_del(&dip_work->list_entry);
		LOG_DBG("dip work frame no: %d\n",
			dip_work->frameparams.frame_no);
		kfree(dip_work);
		dip_ctx->dip_worklist.queueCnt--;
	}

	if (dip_ctx->dip_worklist.queueCnt != 0)
		LOG_DBG("dip_worklist is not empty (%d)\n",
		dip_ctx->dip_worklist.queueCnt);


	list_for_each_entry_safe(dip_userid, tmp_id,
				&dip_ctx->dip_useridlist.queue,
				list_entry) {

		list_del(&dip_userid->list_entry);
		LOG_DBG("dip user id: %x\n", dip_userid->id);
		kfree(dip_userid);
		dip_ctx->dip_useridlist.queueCnt--;
	}

	if (dip_ctx->dip_useridlist.queueCnt != 0)
		LOG_DBG("dip_useridlist is not empty (%d)\n",
			dip_ctx->dip_useridlist.queueCnt);

	flush_workqueue(dip_ctx->mdpcb_workqueue);
	destroy_workqueue(dip_ctx->mdpcb_workqueue);
	dip_ctx->mdpcb_workqueue = NULL;

	flush_workqueue(dip_ctx->composer_wq);
	destroy_workqueue(dip_ctx->composer_wq);
	dip_ctx->composer_wq = NULL;

	atomic_set(&dip_ctx->num_composing, 0);
	atomic_set(&dip_ctx->num_running, 0);


	kthread_stop(dip_ctx->dip_runner_thread.thread);
	dip_ctx->dip_runner_thread.thread = NULL;

	atomic_set(&dip_ctx->dip_user_cnt, 0);
	atomic_set(&dip_ctx->dip_stream_cnt, 0);
	atomic_set(&dip_ctx->dip_enque_cnt, 0);


	/* All the buffer should be in the freebufferlist when release */
	list_for_each_entry_safe(buf, tmpbuf, &dip_ctx->dip_freebufferlist.queue, list_entry) {
		struct sg_table *sgt = &buf->table;

		LOG_DBG("buf pa (%d): %x\n", i, buf->buffer.pa);
		dip_ctx->dip_freebufferlist.queueCnt--;
#if DIP_IOMMU_ENABLE
		dma_unmap_sg_attrs(&dip_dev->pdev->dev, sgt->sgl,
				sgt->orig_nents,
				DMA_BIDIRECTIONAL, DMA_ATTR_SKIP_CPU_SYNC);
#endif
		sg_free_table(sgt);
		list_del(&buf->list_entry);
		kfree(buf);
		buf = NULL;
		i++;
	}

	if ((dip_ctx->dip_freebufferlist.queueCnt != 0) &&
			(i != DIP_SUB_FRM_DATA_NUM))
		LOG_ERR("dip_freebufferlist is not empty (%d/%d)\n",
			dip_ctx->dip_freebufferlist.queueCnt, i);

	mutex_destroy(&dip_ctx->dip_useridlist.queuelock);
	mutex_destroy(&dip_ctx->dip_worklist.queuelock);
	mutex_destroy(&dip_ctx->dip_usedbufferlist.queuelock);
	mutex_destroy(&dip_ctx->dip_freebufferlist.queuelock);
	mutex_destroy(&dip_ctx->dip_gcejoblist.queuelock);

	return 0;
}

static int mtk_dip_flush_by_id(struct platform_device *pdev, u16 id, struct dip_user_id	*user_id)
{
	struct mtk_dip_ctx	*dip_ctx;
	struct dip_device	*dip_dev;

	u32			num, err_cnt;
	int			ret;

	dip_dev = dev_get_drvdata(&pdev->dev);
	dip_ctx = &dip_dev->dip_ctx;

	err_cnt = 0;
	do {

		mutex_lock(&dip_ctx->dip_useridlist.queuelock);
		num = user_id->num;
		mutex_unlock(&dip_ctx->dip_useridlist.queuelock);


		ret = wait_event_interruptible_timeout(dip_ctx->flushing_wq, (num == 0),
							msecs_to_jiffies(DIP_FLUSHING_WQ_TIMEOUT));
		if (ret == -ERESTARTSYS)
			LOG_ERR("interrupted by a signal! num: %d\n", num);
		else if (ret == 0)
			LOG_DBG("timeout num: %d\n", num);
		else
			LOG_DBG("wakeup  num: %d\n", num);

		err_cnt++;

		if ((num > 0) && (err_cnt >= DIP_MAX_ERR_COUNT)) {
			LOG_ERR("Flushing is aborted num: %d, err_cnt: %d\n", num, err_cnt);
			return -EINVAL;
		}

	} while (num > 0);

	LOG_DBG("Flushing is done num: %d\n", num);
	return 0;
}

int mtk_dip_open(struct platform_device *pdev)
{
	int ret = 0;
	s32 usercount;
	struct dip_device *dip_dev;
	struct mtk_dip_ctx *dip_ctx;

	if (!pdev) {

		LOG_ERR("platform device is NULL\n");
		return -EINVAL;
	}

	dip_dev = dev_get_drvdata(&pdev->dev);
	dip_ctx = &dip_dev->dip_ctx;
	LOG_DBG("open dip_dev = 0x%p\n", dip_dev);

	usercount = atomic_inc_return(&dip_dev->dip_ctx.dip_user_cnt);

	if (usercount == 1) {
		struct img_ipi_frameparam frameparam;
		/* Enable clock */
		//pm_runtime_get_sync(&pdev->dev);
		dip_setclock(dip_dev, true);
		dip_open_context(dip_dev);
		/*DIP HW INIT */
		frameparam.subfrm_data.pa = (u32) dip_ctx->scp_workingbuf_addr;
		/* SCP only support 32bits address */
		frameparam.drv_data = (u64)dip_ctx;
		frameparam.state = FRAME_STATE_INIT;
		dip_send(dip_ctx->vpu_pdev, IPI_DIP_INIT,
			(void *)&frameparam, sizeof(frameparam), 0);
	}

	LOG_DBG("usercount = %d\n", usercount);
	return ret;
}
EXPORT_SYMBOL(mtk_dip_open);

int mtk_dip_release(struct platform_device *pdev)
{
	int ret = 0;
	struct dip_device *dip_dev;

	if (!pdev) {

		LOG_ERR("platform device is NULL\n");
		return -EINVAL;
	}

	dip_dev = dev_get_drvdata(&pdev->dev);

	LOG_DBG("release dip_dev = 0x%p\n", dip_dev);

	if (atomic_dec_and_test(&dip_dev->dip_ctx.dip_user_cnt)) {

		dip_release_context(dip_dev);
		//pm_runtime_put_sync(&pdev->dev);
		dip_setclock(dip_dev, false);

	}
	LOG_DBG("usercount = %d\n", atomic_read(&dip_dev->dip_ctx.dip_user_cnt));

	return ret;
}
EXPORT_SYMBOL(mtk_dip_release);

int mtk_dip_streamon(struct platform_device *pdev, u16 id)
{
	struct dip_device *dip_dev;
	struct dip_user_id *user_id;
	struct mtk_dip_ctx *dip_ctx;
	s32 count, len;

	dip_dev = dev_get_drvdata(&pdev->dev);
	dip_ctx = &dip_dev->dip_ctx;
	count = atomic_inc_return(&dip_ctx->dip_stream_cnt);

	user_id = kzalloc(sizeof(*user_id), GFP_KERNEL);

	if (!user_id) {
		LOG_ERR("id: %x streamon failed\n", id);
		return -ENOMEM;
	}

	user_id->id = id;
	user_id->state = DIP_STATE_STREAMON;

	mutex_lock(&dip_ctx->dip_useridlist.queuelock);
	list_add_tail(&user_id->list_entry, &dip_ctx->dip_useridlist.queue);
	dip_ctx->dip_useridlist.queueCnt++;
	len = dip_ctx->dip_useridlist.queueCnt;
	mutex_unlock(&dip_ctx->dip_useridlist.queuelock);

	LOG_DBG("stream count = %d,  id: %x len: %d\n", count, id, len);

	return 0;

}
EXPORT_SYMBOL(mtk_dip_streamon);


int mtk_dip_streamoff(struct platform_device *pdev, u16 id)
{
	struct dip_device  *dip_dev;
	struct dip_user_id *user_id;
	struct mtk_dip_ctx *dip_ctx;
	s32 count = -1;
	bool found = false;
	int ret;

	dip_dev = dev_get_drvdata(&pdev->dev);
	dip_ctx = &dip_dev->dip_ctx;
	LOG_DBG("streamoff id (%x)\n", id);

	mutex_lock(&dip_ctx->dip_useridlist.queuelock);
	list_for_each_entry(user_id, &dip_ctx->dip_useridlist.queue, list_entry) {
		if (user_id->id == id) {
			user_id->state = DIP_STATE_STREAMOFF;
			found = true;
			break;
		}
	}
	mutex_unlock(&dip_ctx->dip_useridlist.queuelock);

	if (found) {

		ret = mtk_dip_flush_by_id(pdev, id, user_id);
		if (ret != 0) {
			LOG_ERR("stream id(%x) streamoff error: %d\n", id, ret);
			WARN_ON(ret);
		}

		mutex_lock(&dip_ctx->dip_useridlist.queuelock);
		list_del(&user_id->list_entry);
		dip_ctx->dip_useridlist.queueCnt--;
		LOG_DBG("id(%x) user_id count: %d\n", id, dip_ctx->dip_useridlist.queueCnt);
		mutex_unlock(&dip_ctx->dip_useridlist.queuelock);

		kfree(user_id);
		user_id = NULL;
		count = atomic_dec_return(&dip_ctx->dip_stream_cnt);

		LOG_DBG("stream id(%x) count = %d\n", id, count);
	} else
		LOG_DBG("stream id(%x) is not found\n", id);

	if (count < 0)
		return -EINVAL;

	return 0;

}
EXPORT_SYMBOL(mtk_dip_streamoff);

int mtk_dip_register_cb(struct platform_device *pdev,
			struct platform_device *v4l2_pdev,
			void (*func)(void *, struct platform_device *))
{
	struct dip_device *dip_dev;

	dip_dev = dev_get_drvdata(&pdev->dev);
	dip_dev->dip_ctx.v4l2cb = func;
	dip_dev->dip_ctx.v4l2_pdev = v4l2_pdev;
	return 0;
}
EXPORT_SYMBOL(mtk_dip_register_cb);

int mtk_dip_enqueue(struct platform_device *pdev, struct img_ipi_frameparam *frameparams)
{
	struct mtk_dip_work	*framework = NULL;
	struct mtk_dip_ctx	*dip_ctx = NULL;
	struct dip_device	*dip_dev = NULL;
	struct dip_user_id	*user_id = NULL;
	bool	found = false;
	u32	tmpcount;

	dip_dev = dev_get_drvdata(&pdev->dev);
	dip_ctx = &dip_dev->dip_ctx;

	mutex_lock(&dip_ctx->dip_useridlist.queuelock);
	list_for_each_entry(user_id, &dip_ctx->dip_useridlist.queue, list_entry) {
		if (GET_ID_FROM_INDEX(frameparams->index) == user_id->id) {
			user_id->num++;
			LOG_DBG("user_id(%x) is found and current num: %d\n", user_id->id, user_id->num);
			found = true;
			break;
		}
	}
	mutex_unlock(&dip_ctx->dip_useridlist.queuelock);

	if (!found) {
		LOG_ERR("user_id(%x) can NOT be found, index: %x\n",
			GET_ID_FROM_INDEX(frameparams->index), frameparams->index);
		return -EINVAL;
	}

	framework = kzalloc(sizeof(*framework), GFP_KERNEL);
	if (!framework) {
		LOG_ERR("index: %x enqueue failed\n", frameparams->index);
		return -ENOMEM;
	}

	memcpy(&framework->frameparams, frameparams, sizeof(*frameparams));
	framework->dip_ctx = dip_ctx;
	framework->frameparams.state = FRAME_STATE_INIT;
	framework->frameparams.frame_no = atomic_inc_return(&dip_ctx->dip_enque_cnt);
	/* Should be protected? */
	framework->user_id = user_id;

	mutex_lock(&dip_dev->dip_ctx.dip_worklist.queuelock);
	list_add_tail(&framework->list_entry, &dip_ctx->dip_worklist.queue);
	dip_ctx->dip_worklist.queueCnt++;
	tmpcount = dip_ctx->dip_worklist.queueCnt;
	mutex_unlock(&dip_ctx->dip_worklist.queuelock);
	LOG_DBG("frame_no(%d) into worklist count: %d\n",
		framework->frameparams.frame_no, tmpcount);

	INIT_WORK(&framework->frame_work, dip_submit_worker);
	queue_work(dip_ctx->composer_wq, &framework->frame_work);

	return 0;
}
EXPORT_SYMBOL(mtk_dip_enqueue);

/*******************************************************************************
 *
 ********************************************************************************/
static inline void dip_unregcdev(struct dip_device *dip_dev)
{
	LOG_DBG("- E.\n");
	/*      */
	/* Release char driver */
	if (dip_dev->dip_class) {
		device_destroy(dip_dev->dip_class, dip_dev->dip_devno);
		class_destroy(dip_dev->dip_class);
		dip_dev->dip_class = NULL;
	}

	cdev_del(&dip_dev->dip_cdev);
	unregister_chrdev_region(dip_dev->dip_devno, 1);
}



/*******************************************************************************
 *
 ********************************************************************************/
static inline int dip_regcdev(struct dip_device *dip_dev)
{
	int ret = 0;
	struct device *dev;
	/*  */
	LOG_DBG("- E.\n");
	/*  */
	ret = alloc_chrdev_region(&dip_dev->dip_devno, 0, 1, DIP_DEV_NAME);
	if (ret < 0) {
		LOG_ERR("alloc_chrdev_region failed, %d\n", ret);
		return ret;
	}

	/* Attatch file operation. */
	cdev_init(&dip_dev->dip_cdev, NULL);
	/*  */
	dip_dev->dip_cdev.owner = THIS_MODULE;
	/* Add to system */
	ret = cdev_add(&dip_dev->dip_cdev, dip_dev->dip_devno, 1);
	if (ret < 0) {
		LOG_ERR("Attatch file operation failed, %d\n", ret);
		goto err_cdev_add;
	}

	/*  */
	/* Create class register */
	dip_dev->dip_class = class_create(THIS_MODULE, "dipdrv");
	if (IS_ERR(dip_dev->dip_class)) {
		ret = PTR_ERR(dip_dev->dip_class);
		LOG_ERR("Unable to create class, err = %d\n", ret);
		goto err_class_create;
	}


	dev = device_create(dip_dev->dip_class, NULL, dip_dev->dip_devno, NULL, DIP_DEV_NAME);
	if (IS_ERR(dev)) {
		ret = PTR_ERR(dev);
		dev_err(&dip_dev->pdev->dev, "Failed to create device: /dev/%s, err = %d\n", DIP_DEV_NAME, ret);
		goto err_device_create;
	}

	LOG_DBG("- X.\n");
	return ret;

err_device_create:
	device_destroy(dip_dev->dip_class, dip_dev->dip_devno);

err_class_create:
	class_destroy(dip_dev->dip_class);
	dip_dev->dip_class = NULL;

err_cdev_add:
	cdev_del(&dip_dev->dip_cdev);
	unregister_chrdev_region(dip_dev->dip_devno, 1);

	LOG_DBG("- X - err.\n");
	return ret;
}


/***************************************************************************
 *
 ***************************************************************************/
static int mtk_dip_probe(struct platform_device *pdev)
{
	struct dip_device *dip_dev;
	struct mtk_dip_ctx *dip_ctx;
	struct device_node *node;
	struct platform_device *larb_pdev;

	int ret = 0;

	LOG_DBG("- E. DIP driver probe.\n");
	dip_dev = devm_kzalloc(&pdev->dev, sizeof(*dip_dev), GFP_KERNEL);
	if (!dip_dev) {
		dev_err(&pdev->dev, "Unable to allocate dip_dev\n");
		return -ENOMEM;
	}
	LOG_DBG("open dip_dev = 0x%p\n", dip_dev);

	dip_dev->pdev = pdev;
	dev_set_drvdata(&pdev->dev, dip_dev);

	dip_ctx = &dip_dev->dip_ctx;

	/* Only register char driver in the 1st time */
	/* Register char driver */
	ret = dip_regcdev(dip_dev);
	if (ret) {
		dev_err(&pdev->dev, "register char failed\n");
		return ret;
	}

	node = of_parse_phandle(pdev->dev.of_node, "mediatek,larb", 0);
	if (!node) {
		LOG_ERR("no mediatek,larb found");
		return -EINVAL;
	}
	larb_pdev = of_find_device_by_node(node);
	if (!larb_pdev) {
		LOG_ERR("no mediatek,larb device found");
		return -EINVAL;
	}
	dip_dev->larb_dev = &larb_pdev->dev;


	/*CCF: Grab clock pointer (struct clk*) */
	dip_dev->dip_clk.DIP_IMG_LARB5 = devm_clk_get(&pdev->dev,
							"DIP_CG_IMG_LARB5");
	dip_dev->dip_clk.DIP_IMG_DIP = devm_clk_get(&pdev->dev,
							"DIP_CG_IMG_DIP");
	if (IS_ERR(dip_dev->dip_clk.DIP_IMG_LARB5)) {
		LOG_ERR("cannot get DIP_IMG_LARB5 clock\n");
		return PTR_ERR(dip_dev->dip_clk.DIP_IMG_LARB5);
	}
	if (IS_ERR(dip_dev->dip_clk.DIP_IMG_DIP)) {
		LOG_ERR("cannot get DIP_IMG_DIP clock\n");
		return PTR_ERR(dip_dev->dip_clk.DIP_IMG_DIP);
	}

	pm_runtime_enable(&pdev->dev);

	atomic_set(&dip_ctx->dip_user_cnt, 0);
	atomic_set(&dip_ctx->dip_stream_cnt, 0);
	atomic_set(&dip_ctx->dip_enque_cnt, 0);

	atomic_set(&dip_ctx->num_composing, 0);
	atomic_set(&dip_ctx->num_running, 0);

	dip_ctx->dip_worklist.queueCnt = 0;

	LOG_DBG("- X. DIP driver probe.\n");

	return ret;
}

/**************************************************************************
 * Called when the device is being detached from the driver
 ***************************************************************************/
static int mtk_dip_remove(struct platform_device *pdev)
{
	struct dip_device *dip_dev = dev_get_drvdata(&pdev->dev);
	/*  */
	LOG_DBG("- E.\n");
	/* unregister char driver. */
	dip_unregcdev(dip_dev);


	pm_runtime_disable(&pdev->dev);

	/*  */
	return 0;
}


static int __maybe_unused mtk_dip_pm_suspend(struct device *dev)
{
	struct dip_device *dip = dev_get_drvdata(dev);

	if (atomic_read(&dip->dip_ctx.dip_user_cnt) > 0) {
		dip_setclock(dip, false);
		LOG_DBG("Disable clock\n");
	}

	return 0;
}

static int __maybe_unused mtk_dip_pm_resume(struct device *dev)
{
	struct dip_device *dip = dev_get_drvdata(dev);

	if (atomic_read(&dip->dip_ctx.dip_user_cnt) > 0) {
		dip_setclock(dip, true);
		LOG_DBG("Enable clock\n");
	}

	return 0;
}


static int __maybe_unused mtk_dip_suspend(struct device *dev)
{
	if (pm_runtime_suspended(dev))
		return 0;

	return mtk_dip_pm_suspend(dev);
}

static int __maybe_unused mtk_dip_resume(struct device *dev)
{
	if (pm_runtime_suspended(dev))
		return 0;

	return mtk_dip_pm_resume(dev);
}


static const struct dev_pm_ops mtk_dip_pm_ops = {
	SET_SYSTEM_SLEEP_PM_OPS(mtk_dip_suspend, mtk_dip_resume)
	SET_RUNTIME_PM_OPS(mtk_dip_suspend, mtk_dip_resume, NULL)
};



/***************************************************************************
 *
 ***************************************************************************/
static struct platform_driver mtk_dip_driver = {
	.probe   = mtk_dip_probe,
	.remove  = mtk_dip_remove,
	.driver  = {
		.name  = DIP_DEV_NAME,
		.owner = THIS_MODULE,
		.of_match_table = dip_of_ids,
		.pm     = &mtk_dip_pm_ops,
	}
};
module_platform_driver(mtk_dip_driver);
/***************************************************************************
 *
 ***************************************************************************/
MODULE_DESCRIPTION("Camera DIP driver");
MODULE_AUTHOR("MM3/SW7");
MODULE_LICENSE("GPL");
