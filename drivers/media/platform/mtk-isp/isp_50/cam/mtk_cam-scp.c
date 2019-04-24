// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2018 MediaTek Inc.
 * Author: Seraph Huang <seraph.huang@mediatek.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */

#include <linux/atomic.h>
#include <linux/kthread.h>
#include <linux/platform_data/mtk_scp.h>
#include <linux/remoteproc.h>
#include <linux/sched.h>
#include <linux/spinlock.h>
#include <linux/types.h>
#include <linux/vmalloc.h>

#include "mtk_cam.h"

static int isp_composer_dma_sg_init(struct mtk_isp_p1_ctx *isp_ctx)
{
	struct isp_p1_device *p1_dev = p1_ctx_to_dev(isp_ctx);
	struct device *dev = &p1_dev->pdev->dev;
	phys_addr_t scp_mem_va;
	u32 size, size_align;
	struct sg_table *sgt;
	struct page **pages;
	unsigned int n_pages, i;
	int ret;

	scp_mem_va = scp_get_reserve_mem_virt(SCP_ISP_MEM_ID);
	isp_ctx->scp_mem_pa = scp_get_reserve_mem_phys(SCP_ISP_MEM_ID);
	size = scp_get_reserve_mem_size(SCP_ISP_MEM_ID);

	dev_dbg(dev, "isp scp mem: va:0x%llx, pa:0x%llx sz:0x%x\n",
		scp_mem_va, isp_ctx->scp_mem_pa, size);

	if (scp_mem_va != 0 && size > 0)
		memset((void *)scp_mem_va, 0, size);

	/* get iova address */
	sgt = &isp_ctx->sgtable;
	sg_alloc_table(sgt, 1, GFP_KERNEL);

	size_align = round_up(size, PAGE_SIZE);
	n_pages = size_align >> PAGE_SHIFT;

	pages = kmalloc_array(n_pages, sizeof(struct page *),
			      GFP_KERNEL);
	if (!pages)
		goto fail_pages_alloc;

	for (i = 0; i < n_pages; i++)
		pages[i] = phys_to_page(isp_ctx->scp_mem_pa + i * PAGE_SIZE);

	ret = sg_alloc_table_from_pages(sgt, pages, n_pages,
					0, size_align, GFP_KERNEL);
	if (ret) {
		dev_err(dev, "failed to allocate sg table:%d\n", ret);
		goto fail_table_alloc;
	}
	sgt->nents = dma_map_sg_attrs(dev, sgt->sgl, sgt->orig_nents,
				      DMA_BIDIRECTIONAL,
				      DMA_ATTR_SKIP_CPU_SYNC);
	if (!sgt->nents) {
		dev_err(dev, "failed to dma sg map\n");
		goto fail_map;
	}

	isp_ctx->scp_mem_iova = sg_dma_address(sgt->sgl);

	return 0;

fail_map:
	sg_free_table(sgt);
fail_table_alloc:
	while (n_pages--)
		__free_page(pages[n_pages]);
fail_pages_alloc:
	kfree(pages);
	return -ENOMEM;
}

static void isp_composer_deinit(struct mtk_isp_p1_ctx *isp_ctx)
{
	struct isp_p1_device *p1_dev = p1_ctx_to_dev(isp_ctx);
	struct mtk_isp_queue_work *ipi_job, *tmp_ipi_job;

	list_for_each_entry_safe(ipi_job, tmp_ipi_job,
				 &isp_ctx->composer_txlist.queue,
				 list_entry) {
		list_del(&ipi_job->list_entry);
		kfree(ipi_job);
		atomic_dec(&isp_ctx->composer_txlist.queue_cnt);
	}

	atomic_set(&isp_ctx->ipi_occupied, 0);
	atomic_set(&isp_ctx->compose_frm, 0);
	mutex_destroy(&isp_ctx->composer_tx_lock);

	dma_unmap_sg_attrs(&p1_dev->pdev->dev, isp_ctx->sgtable.sgl,
			   isp_ctx->sgtable.orig_nents,
			   DMA_BIDIRECTIONAL, DMA_ATTR_SKIP_CPU_SYNC);
	sg_free_table(&isp_ctx->sgtable);

	if (!IS_ERR(isp_ctx->composer_tx_thread.thread)) {
		kthread_stop(isp_ctx->composer_tx_thread.thread);
		wake_up_interruptible(&isp_ctx->composer_tx_thread.wq);
		isp_ctx->composer_tx_thread.thread = NULL;
	}

	isp_ctx->composer_deinit_donecb(isp_ctx);
}

/*
 * Two kinds of flow control in isp_composer_tx_work.
 *
 * Case 1: IPI commands flow control. The maximum number of command queues is 3.
 * There are two types of IPI commands (SCP_ISP_CMD/SCP_ISP_FRAME) in P1 driver.
 * It is controlled by ipi_occupied.
 * The priority of SCP_ISP_CMD is higher than SCP_ISP_FRAME.
 *
 * Case 2: Frame buffers flow control. The maximum number of frame buffers is 3.
 * It is controlled by compose_frm.
 * Frame buffer is sent by SCP_ISP_FRAME command.
 */
static int isp_composer_tx_work(void *data)
{
	struct mtk_isp_p1_ctx *isp_ctx = (struct mtk_isp_p1_ctx *)data;
	struct isp_p1_device *p1_dev = p1_ctx_to_dev(isp_ctx);
	struct device *dev = &p1_dev->pdev->dev;
	struct mtk_isp_queue_work *isp_composer_work, *tmp_ipi_job;
	struct isp_queue *composer_txlist = &isp_ctx->composer_txlist;
	int ret;

	while (1) {
		ret = wait_event_interruptible
			(isp_ctx->composer_tx_thread.wq,
			 (atomic_read(&composer_txlist->queue_cnt) > 0 &&
			 atomic_read(&isp_ctx->ipi_occupied)
				< ISP_COMPOSING_MAX_NUM &&
			 atomic_read(&isp_ctx->compose_frm)
				< ISP_FRAME_COMPOSING_MAX_NUM) ||
			 atomic_read(&isp_ctx->cmd_queued) > 0 &&
			 atomic_read(&isp_ctx->ipi_occupied)
				< ISP_COMPOSING_MAX_NUM ||
			 kthread_should_stop());

		if (kthread_should_stop())
			break;

		if (ret == ERESTARTSYS) {
			dev_err(dev, "interrupted by a signal!\n");
			continue;
		}

		spin_lock(&composer_txlist->lock);
		if (atomic_read(&isp_ctx->cmd_queued) > 0) {
			list_for_each_entry_safe(isp_composer_work, tmp_ipi_job,
						 &composer_txlist->queue,
						 list_entry) {
				if (isp_composer_work->type == SCP_ISP_CMD) {
					dev_dbg(dev, "Found a cmd\n");
					break;
				}
			}
		} else {
			if (atomic_read(&isp_ctx->compose_frm) >=
				ISP_FRAME_COMPOSING_MAX_NUM) {
				spin_unlock(&composer_txlist->lock);
				continue;
			}
			isp_composer_work =
			    list_first_entry_or_null
				(&composer_txlist->queue,
				 struct mtk_isp_queue_work,
				 list_entry);
		}

		list_del(&isp_composer_work->list_entry);
		atomic_dec(&composer_txlist->queue_cnt);
		spin_unlock(&composer_txlist->lock);

		if (isp_composer_work->type == SCP_ISP_CMD) {
			mutex_lock(&isp_ctx->composer_tx_lock);
			scp_ipi_send
				(p1_dev->scp_pdev,
				 SCP_IPI_ISP_CMD,
				 &isp_composer_work->cmd,
				 sizeof(isp_composer_work->cmd),
				 0);
			mutex_unlock(&isp_ctx->composer_tx_lock);
			atomic_dec(&isp_ctx->cmd_queued);
			atomic_inc(&isp_ctx->ipi_occupied);
			dev_dbg(dev,
				"%s cmd id %d sent, %d ipi occupied, size(%d)",
				__func__,
				isp_composer_work->cmd.cmd_id,
				atomic_read(&isp_ctx->ipi_occupied),
				sizeof(isp_composer_work->cmd));
		} else if (isp_composer_work->type == SCP_ISP_FRAME) {
			mutex_lock(&isp_ctx->composer_tx_lock);
			scp_ipi_send
				(p1_dev->scp_pdev,
				 SCP_IPI_ISP_FRAME,
				 &isp_composer_work->frameparams,
				 sizeof(isp_composer_work->frameparams),
				 0);
			mutex_unlock(&isp_ctx->composer_tx_lock);
			atomic_inc(&isp_ctx->ipi_occupied);
			atomic_inc(&isp_ctx->compose_frm);
			dev_dbg(dev,
				"%s frame sent seq_no(%d), %d ipi, %d frames occupied, size(%d)",
				__func__,
				isp_composer_work->frameparams.frame_seq_no,
				atomic_read(&isp_ctx->ipi_occupied),
				atomic_read(&isp_ctx->compose_frm),
				sizeof(isp_composer_work->frameparams));
		} else {
			dev_err(dev,
				"ignore IPI type: %d!\n",
				isp_composer_work->type);
			kfree(isp_composer_work);
			continue;
		}
		kfree(isp_composer_work);
	}
	return ret;
}

static int isp_composer_rx_work(void *data)
{
	struct mtk_isp_p1_ctx *isp_ctx = (struct mtk_isp_p1_ctx *)data;
	struct isp_p1_device *p1_dev = p1_ctx_to_dev(data);
	struct device *dev = &p1_dev->pdev->dev;
	struct mtk_isp_scp_p1_cmd ipi_msg;
	int ret;
	unsigned int ipi_queue_occupied, i;
	unsigned long flags;
	atomic_t *evts_end = &isp_ctx->composer_evts_end;
	atomic_t *evts_start = &isp_ctx->composer_evts_start;
	u8 ack_cmd_id;

	while (1) {
		ret = wait_event_interruptible(isp_ctx->composer_rx_thread.wq,
					       (atomic_read(evts_end) !=
					       atomic_read(evts_start)) ||
					       kthread_should_stop());

		if (kthread_should_stop())
			break;

		if (ret == ERESTARTSYS) {
			dev_err(dev, "interrupted by a signal!\n");
			continue;
		}

		spin_lock_irqsave(&isp_ctx->composer_evts_lock, flags);
		i = atomic_read(evts_start);
		memcpy(&ipi_msg,
		       &isp_ctx->composer_evts[i],
		       sizeof(struct mtk_isp_scp_p1_cmd));
		atomic_set(evts_start, ++i & 0x3);
		spin_unlock_irqrestore(&isp_ctx->composer_evts_lock, flags);

		switch (ipi_msg.cmd_id) {
		case ISP_CMD_ACK:
			ipi_queue_occupied =
				atomic_dec_return(&isp_ctx->ipi_occupied);
			if (ipi_queue_occupied >= ISP_COMPOSING_MAX_NUM)
				wake_up_interruptible
					(&isp_ctx->composer_tx_thread.wq);

			ack_cmd_id = ipi_msg.ack_info.cmd_id;
			if (ack_cmd_id == ISP_CMD_FRAME_ACK) {
				int composed_frame_seq_no =
					atomic_read(&isp_ctx->composed_frm_seq);
				int pending_frame_cnt =
					atomic_read(&isp_ctx->pending_frm_cnt);
				int num =
					atomic_dec_return(&isp_ctx->compose_frm
					);

				if (composed_frame_seq_no <
						ipi_msg.ack_info.frame_seq_no)
					atomic_inc(&isp_ctx->pending_frm_cnt);

				atomic_set(&isp_ctx->composed_frm_seq,
					   ipi_msg.ack_info.frame_seq_no);

				composed_frame_seq_no =
					atomic_read(&isp_ctx->composed_frm_seq);
				pending_frame_cnt =
					atomic_read(&isp_ctx->pending_frm_cnt);

				dev_dbg(dev,
					"%s frame %d ack, pending(%d), composing(%d)\n",
					__func__,
					composed_frame_seq_no,
					pending_frame_cnt,
					num);
			} else {
				dev_dbg(dev, "%s cmd id: %d",
					__func__,
					ack_cmd_id);
				if (ack_cmd_id == ISP_CMD_DEINIT) {
					isp_composer_deinit(isp_ctx);
					isp_ctx->composer_rx_thread.thread =
						NULL;
					return -1;
				}
			}
			break;
		default:
			break;
		};
	}
	return ret;
}

static void isp_composer_handler(void *data, unsigned int len, void *priv)
{
	struct mtk_isp_p1_ctx *isp_ctx;
	struct mtk_isp_scp_p1_cmd *ipi_msg_ptr;
	unsigned long flags;
	unsigned int i;

	ipi_msg_ptr = (struct mtk_isp_scp_p1_cmd *)data;
	isp_ctx = (struct mtk_isp_p1_ctx *)priv;

	spin_lock_irqsave(&isp_ctx->composer_evts_lock, flags);
	i = atomic_read(&isp_ctx->composer_evts_end);
	memcpy(&isp_ctx->composer_evts[i], data,
	       sizeof(struct mtk_isp_scp_p1_cmd));
	atomic_set(&isp_ctx->composer_evts_end, ++i & 0x3);
	spin_unlock_irqrestore(&isp_ctx->composer_evts_lock, flags);

	wake_up_interruptible(&isp_ctx->composer_rx_thread.wq);
}

int isp_composer_init(struct mtk_isp_p1_ctx *isp_ctx)
{
	struct isp_p1_device *p1_dev = p1_ctx_to_dev(isp_ctx);
	struct device *dev = &p1_dev->pdev->dev;
	int ret;

	ret = scp_ipi_register(p1_dev->scp_pdev,
			       SCP_IPI_ISP_CMD,
			       isp_composer_handler,
			       isp_ctx);
	if (ret)
		return ret;

	if (!isp_ctx->composer_tx_thread.thread) {
		mutex_init(&isp_ctx->composer_tx_lock);
		init_waitqueue_head(&isp_ctx->composer_tx_thread.wq);
		INIT_LIST_HEAD(&isp_ctx->composer_txlist.queue);
		spin_lock_init(&isp_ctx->composer_txlist.lock);
		isp_ctx->composer_tx_thread.thread =
			kthread_run(isp_composer_tx_work, (void *)isp_ctx,
				    "isp_composer_tx");
		if (IS_ERR(isp_ctx->composer_tx_thread.thread)) {
			dev_err(dev, "unable to start kthread\n");
			isp_ctx->composer_tx_thread.thread = NULL;
			return -ENOMEM;
		}
	}
	atomic_set(&isp_ctx->composer_txlist.queue_cnt, 0);

	if (!isp_ctx->composer_rx_thread.thread) {
		init_waitqueue_head(&isp_ctx->composer_rx_thread.wq);
		isp_ctx->composer_rx_thread.thread =
			kthread_run(isp_composer_rx_work, (void *)isp_ctx,
				    "isp_composer_rx");
		if (IS_ERR(isp_ctx->composer_rx_thread.thread)) {
			dev_err(dev, "unable to start kthread\n");
			isp_ctx->composer_rx_thread.thread = NULL;
			return -ENOMEM;
		}
	}

	atomic_set(&isp_ctx->composer_evts_start, 0);
	atomic_set(&isp_ctx->composer_evts_end, 0);
	spin_lock_init(&isp_ctx->composer_evts_lock);

	atomic_set(&isp_ctx->ipi_occupied, 0);
	atomic_set(&isp_ctx->compose_frm, 0);
	atomic_set(&isp_ctx->cmd_queued, 0);

	return 0;
}

void isp_composer_enqueue(struct mtk_isp_p1_ctx *isp_ctx,
			  void *data,
			  enum mtk_isp_scp_ipi_type type)
{
	struct mtk_isp_queue_work *isp_composer_work;
	struct isp_p1_device *p1_dev = p1_ctx_to_dev(isp_ctx);
	struct device *dev = &p1_dev->pdev->dev;

	isp_composer_work = kzalloc(sizeof(*isp_composer_work), GFP_KERNEL);
	isp_composer_work->type = type;
	switch (type) {
	case SCP_ISP_CMD:
		memcpy(&isp_composer_work->cmd, data,
		       sizeof(isp_composer_work->cmd));

		spin_lock(&isp_ctx->composer_txlist.lock);
		list_add_tail(&isp_composer_work->list_entry,
			      &isp_ctx->composer_txlist.queue);
		atomic_inc(&isp_ctx->composer_txlist.queue_cnt);
		spin_unlock(&isp_ctx->composer_txlist.lock);

		dev_dbg(dev, "Enq ipi cmd id:%d\n",
			isp_composer_work->cmd.cmd_id);
		atomic_inc(&isp_ctx->cmd_queued);
		wake_up_interruptible(&isp_ctx->composer_tx_thread.wq);
		break;
	case SCP_ISP_FRAME:
		memcpy(&isp_composer_work->frameparams, data,
		       sizeof(isp_composer_work->frameparams));

		spin_lock(&isp_ctx->composer_txlist.lock);
		list_add_tail(&isp_composer_work->list_entry,
			      &isp_ctx->composer_txlist.queue);
		atomic_inc(&isp_ctx->composer_txlist.queue_cnt);
		spin_unlock(&isp_ctx->composer_txlist.lock);

		dev_dbg(dev, "Enq ipi frame frame_num:%d\n",
			isp_composer_work->frameparams.frame_seq_no);
		wake_up_interruptible(&isp_ctx->composer_tx_thread.wq);
		break;
	default:
		break;
	}
}

int isp_composer_hw_init(struct mtk_isp_p1_ctx *isp_ctx)
{
	struct img_buffer frameparam;
	struct mtk_isp_scp_p1_cmd composer_tx_cmd;
	int ret;

	ret = isp_composer_dma_sg_init(isp_ctx);
	if (ret)
		return ret;

	frameparam.scp_addr = isp_ctx->scp_mem_pa;
	frameparam.iova = isp_ctx->scp_mem_iova;

	composer_tx_cmd.cmd_id = ISP_CMD_INIT;
	composer_tx_cmd.frameparam.hw_module = isp_ctx->isp_hw_module;
	memcpy(&composer_tx_cmd.frameparam.cq_addr, &frameparam,
	       sizeof(struct img_buffer));
	isp_composer_enqueue(isp_ctx, &composer_tx_cmd, SCP_ISP_CMD);

	return 0;
}

void isp_composer_meta_config(struct mtk_isp_p1_ctx *isp_ctx,
			      unsigned int dma)
{
	struct mtk_isp_scp_p1_cmd composer_tx_cmd;

	memset(&composer_tx_cmd, 0, sizeof(composer_tx_cmd));
	composer_tx_cmd.cmd_id = ISP_CMD_CONFIG_META;
	memcpy(&composer_tx_cmd.cfg_meta_out_param, &dma, sizeof(dma));
	isp_composer_enqueue(isp_ctx, &composer_tx_cmd, SCP_ISP_CMD);
}

void isp_composer_hw_config(struct mtk_isp_p1_ctx *isp_ctx,
			    struct p1_config_param *config_param)
{
	struct mtk_isp_scp_p1_cmd composer_tx_cmd;

	memset(&composer_tx_cmd, 0, sizeof(composer_tx_cmd));
	composer_tx_cmd.cmd_id = ISP_CMD_CONFIG;
	memcpy(&composer_tx_cmd.frameparam,
	       config_param,
	       sizeof(*config_param));
	isp_composer_enqueue(isp_ctx, &composer_tx_cmd, SCP_ISP_CMD);
}

void isp_composer_stream(struct mtk_isp_p1_ctx *isp_ctx, int on)
{
	struct mtk_isp_scp_p1_cmd composer_tx_cmd;

	memset(&composer_tx_cmd, 0, sizeof(composer_tx_cmd));
	composer_tx_cmd.cmd_id = ISP_CMD_STREAM;
	memcpy(&composer_tx_cmd.is_stream_on, &on, sizeof(on));
	isp_composer_enqueue(isp_ctx, &composer_tx_cmd, SCP_ISP_CMD);
}

void isp_composer_hw_deinit(struct mtk_isp_p1_ctx *isp_ctx,
			    void (*donecb)(void *data))
{
	struct mtk_isp_scp_p1_cmd composer_tx_cmd;

	memset(&composer_tx_cmd, 0, sizeof(composer_tx_cmd));
	composer_tx_cmd.cmd_id = ISP_CMD_DEINIT;
	isp_ctx->composer_deinit_donecb = donecb;
	isp_composer_enqueue(isp_ctx, &composer_tx_cmd, SCP_ISP_CMD);
}
