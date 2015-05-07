/*
* Copyright (c) 2014 MediaTek Inc.
* Author: Tiffany Lin <tiffany.lin@mediatek.com>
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

#include <linux/errno.h>
#include <linux/wait.h>

#include "mtk_vcodec_intr.h"
#include "mtk_vcodec_drv.h"
#include "mtk_vcodec_util.h"

int mtk_vcodec_wait_for_done_ctx(void *data, int command,
				 unsigned int timeout, int interrupt)
{
	wait_queue_head_t *waitqueue;
	long timeout_jiff, ret;
	int status;
	struct mtk_vcodec_dev *dev;
	struct mtk_vcodec_ctx *ctx = (struct mtk_vcodec_ctx *)data;

	if (ctx == NULL) {
		mtk_vcodec_err("-> ctx == NULL!!\n");
		return 0;
	}
	mtk_vcodec_debug(8, "-> ++ ctx=%d\n", ctx->idx);

	dev = ctx->dev;
	if (dev == NULL) {
		mtk_vcodec_err("-> dev == NULL!!\n");
		return 0;
	}

	ctx->int_cond = 0;
	ctx->int_type = 0;

	waitqueue = (wait_queue_head_t *)&ctx->queue;
	timeout_jiff = timeout * HZ / 1000;
	ret = wait_event_interruptible_timeout(*waitqueue, (ctx->int_cond &&
							    (ctx->int_type ==
							     command)),
					       timeout_jiff);
	if (0 == ret) {
		status = 1;	/* timeout */
		mtk_vcodec_debug(1,
				 "wait_event_interruptible_timeout time out %d %d !\n",
				 ctx->int_cond,
				 ctx->int_type);

	} else if (-ERESTARTSYS == ret) {
		mtk_vcodec_debug(1,
				 "wait_event_interruptible_timeout interrupted by a signal\n");

		status = 0;
	} else if (ret > 0) {
		status = 0;
	} else {
		mtk_vcodec_debug(1,
				 "wait_event_interruptible_timeout wake up by %ld\n",
				 ret);
		status = 0;
	}

	mtk_vcodec_debug(8, "-> -- ctx=%d\n", ctx->idx);

	return 0;
}

int mtk_vcodec_wait_for_done_dev(void *data, unsigned int timeout)
{
	wait_queue_head_t *waitqueue;
	long timeout_jiff, ret;
	int status;
	struct mtk_vcodec_dev *dev = (struct mtk_vcodec_dev *)data;

	mtk_vcodec_debug(1, "->\n");

	if (dev == NULL) {
		mtk_vcodec_err("-> dev == NULL!!\n");
		return 0;
	}

	waitqueue = (wait_queue_head_t *)&dev->queue;
	timeout_jiff = timeout * HZ / 1000;

	ret =
		wait_event_interruptible_timeout(*waitqueue, dev->int_cond,
						 timeout_jiff);
	if (0 == ret) {
		status = 1;	/* timeout */
		mtk_vcodec_debug(1,
				 "wait_event_interruptible_timeout time out !\n");

	} else if (-ERESTARTSYS == ret) {
		mtk_vcodec_debug(1,
				 "wait_event_interruptible_timeout interrupted by a signal\n");
		status = 0;
	} else if (ret > 0) {
		status = 0;
	} else {
		mtk_vcodec_debug(1,
				 "wait_event_interruptible_timeout wake up by %ld\n",
				 ret);
		status = 0;
	}

	dev->int_cond = 0;
	return status;
}

