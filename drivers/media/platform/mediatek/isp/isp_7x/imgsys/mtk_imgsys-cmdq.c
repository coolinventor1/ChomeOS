// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2018 MediaTek Inc.
 *
 * Author: Daniel Huang <daniel.huang@mediatek.com>
 *
 */
#include <linux/dma-mapping.h>
#include <linux/mailbox_controller.h>
#include <linux/math64.h>
#include <linux/platform_device.h>
#include <linux/soc/mediatek/mtk-cmdq.h>
#include <linux/pm_opp.h>
#include <linux/pm_runtime.h>
#include <linux/regulator/consumer.h>

#include "mtk_imgsys-engine.h"
#include "mtk_imgsys-cmdq.h"
#include "mtk_imgsys-cmdq-plat.h"

#define MAX_FRAME_IN_TASK		64
static struct workqueue_struct *imgsys_cmdq_wq;
static u32 is_stream_off;

/**
 * enum mtk_imgsys_cmd - Commands for image system operations
 * @IMGSYS_CMD_WRITE: Write operation
 * @IMGSYS_CMD_POLL: Poll operation
 * @IMGSYS_CMD_WAIT: Wait operation
 * @IMGSYS_CMD_UPDATE: Update operation
 * @IMGSYS_CMD_ACQUIRE: Acquire operation
 * @IMGSYS_CMD_STOP: Stop operation
 *
 * This enumeration defines the various commands that determine how to use the
 * cmdq API for image system operations.
 */
enum mtk_imgsys_cmd {
	IMGSYS_CMD_WRITE,
	IMGSYS_CMD_POLL,
	IMGSYS_CMD_WAIT,
	IMGSYS_CMD_UPDATE,
	IMGSYS_CMD_ACQUIRE,
	IMGSYS_CMD_STOP
};


/**
 * struct access - Access parameters for image system commands
 * @address: Memory address to access
 * @value: Value to write to the memory address
 * @mask: Mask for the value
 *
 * This structure defines the parameters for memory access operations used by
 * IMGSYS_CMD_WRITE and IMGSYS_CMD_POLL commands.
 */
struct access {
	u64 address;
	u32 value;
	u32 mask;
} __packed;

/**
 * struct event - Event parameters for image system commands
 * @event: Event identifier
 * @action: Action to perform for the event
 *
 * This structure defines the parameters for event-based operations used by
 * IMGSYS_CMD_WAIT, IMGSYS_CMD_UPDATE and IMGSYS_CMD_ACQUIRE commands.
 */
struct event {
	u32 event;
	u32 action;
} __packed;

/**
 * struct command - Command structure for image system operations
 * @opcode: Operation code (command)
 * @param: Union of parameters for different commands
 *     @write: Parameters for write command
 *     @poll: Parameters for poll command
 *     @wait: Parameters for wait command
 *     @update: Parameters for update command
 *     @acquire: Parameters for acquire command
 *
 * This structure is used to store the instructions and parameters for how to
 * use the cmdq driver.
 */
struct command {
	enum mtk_imgsys_cmd opcode;
	union {
		struct access write;
		struct access poll;
		struct event wait;
		struct event update;
		struct event acquire;
	} param;
} __packed;

/**
 * struct mtk_imgsys_cb_param - Callback parameters for image system commands
 * @cmdq_cb_work: Work structure for command queue callback
 * @pkt: Command packet
 * @frm_info: Pointer to frame information
 * @imgsys_dev: Pointer to image system device
 * @clt: Pointer to command queue client
 * @user_cmdq_cb: User-defined command queue callback function
 * @err: Error code
 * @frm_idx: Frame index
 * @frm_num: Number of frames
 * @blk_idx: Block index
 * @blk_num: Number of blocks
 * @is_earlycb: Indicates if it is an early callback
 * @group_id: Group identifier
 * @thd_idx: Thread index
 * @task_id: Task identifier
 * @task_num: Number of tasks
 * @task_cnt: Task count
 * @pkt_ofst: Array of packet offsets for frames in task
 * @is_blk_last: Indicates if it is the last block
 * @is_frm_last: Indicates if it is the last frame
 * @is_task_last: Indicates if it is the last task
 *
 * This structure defines the parameters for callbacks related to image system commands.
 */
struct mtk_imgsys_cb_param {
	struct work_struct cmdq_cb_work;
	struct cmdq_pkt pkt;
	struct swfrm_info *frm_info;
	struct mtk_imgsys_dev *imgsys_dev;
	struct cmdq_client *clt;
	void (*user_cmdq_cb)(struct imgsys_cmdq_cb_data data);
	s32 err;
	u32 frm_idx;
	u32 frm_num;
	u32 blk_idx;
	u32 blk_num;
	u32 is_earlycb;
	s32 group_id;
	u32 thd_idx;
	u32 task_id;
	u32 task_num;
	u32 task_cnt;
	size_t pkt_ofst[MAX_FRAME_IN_TASK];
	bool is_blk_last;
	bool is_frm_last;
	bool is_task_last;
};

static void imgsys_cmdq_task_cb(struct mbox_client *cl, void *mssg);

static void imgsys_destroy_pkt(struct cmdq_pkt *pkt)
{
	struct cmdq_client *client = (struct cmdq_client *)pkt->cl;

	dma_unmap_single(client->chan->mbox->dev, pkt->pa_base, pkt->buf_size,
			 DMA_TO_DEVICE);
	kfree(pkt->va_base);
}

static int imgsys_create_pkt(struct cmdq_pkt *pkt, struct cmdq_client *client, u32 size)
{
	struct device *dev;
	dma_addr_t dma_addr;

	pkt->va_base = kzalloc(size, GFP_KERNEL);

	if (!pkt->va_base)
		return -ENOMEM;

	pkt->buf_size = size;
	pkt->cl = (void *)client;

	if (!pkt->cl || !client->chan || !client->chan->mbox)
		return -EINVAL;

	dev = client->chan->mbox->dev;
	dma_addr = dma_map_single(dev, pkt->va_base, pkt->buf_size,
				  DMA_TO_DEVICE);
	if (dma_mapping_error(dev, dma_addr)) {
		dev_err(dev, "dma map failed, size=%u\n", (u32)(u64)size);
		kfree(pkt->va_base);
		return -ENOMEM;
	}

	pkt->pa_base = dma_addr;

	return 0;
}

static struct cmdq_client *imgsys_clt[IMGSYS_ENG_MAX];

void imgsys_cmdq_init(struct mtk_imgsys_dev *imgsys_dev)
{
	struct device *dev = imgsys_dev->dev;
	u32 idx = 0;

	/* Only first user has to do init work queue */
	if ( NULL == imgsys_cmdq_wq ) {
		imgsys_cmdq_wq = alloc_ordered_workqueue("%s",
					__WQ_LEGACY | WQ_MEM_RECLAIM |
					WQ_FREEZABLE,
					"imgsys_cmdq_cb_wq");
		if (!imgsys_cmdq_wq) {
			dev_dbg(imgsys_dev->dev,
						"%s:allcate cmdq callback work queue fail!\n",__func__);
				return;
		}
	}

	/* Request mailbox channels for each IMGSYS engine */
	for (idx = 0; idx < IMGSYS_ENG_MAX; idx++) {
		imgsys_clt[idx] = kzalloc(sizeof(*imgsys_clt[idx]), GFP_KERNEL);
		if (!imgsys_clt[idx])
			return;

		imgsys_clt[idx]->client.dev = dev;
		imgsys_clt[idx]->client.tx_block = false;
		imgsys_clt[idx]->client.knows_txdone = true;
		imgsys_clt[idx]->client.rx_callback = imgsys_cmdq_task_cb;
		imgsys_clt[idx]->chan =
		mbox_request_channel(&imgsys_clt[idx]->client, idx);
	}

	/* Parse events from dts */
	for (idx = 0; idx < IMGSYS_CMDQ_EVENT_MAX; idx++)
		of_property_read_u16(dev->of_node,
						imgsys_event[idx].dts_name,
						&imgsys_event[idx].event);

}

void imgsys_cmdq_release(struct mtk_imgsys_dev *imgsys_dev)
{
	u32 idx = 0;

	/* Destroy cmdq client */
	for (idx = 0; idx < IMGSYS_ENG_MAX; idx++) {
		cmdq_mbox_destroy(imgsys_clt[idx]);
		imgsys_clt[idx] = NULL;
	}

	/* Release work_quque */
	flush_workqueue(imgsys_cmdq_wq);
	destroy_workqueue(imgsys_cmdq_wq);
	imgsys_cmdq_wq = NULL;
}

void imgsys_cmdq_streamon(struct mtk_imgsys_dev *imgsys_dev)
{
	dev_info(imgsys_dev->dev, "%s: cmdq stream on (%d)\n", __func__, is_stream_off);
	is_stream_off = 0;
}

void imgsys_cmdq_streamoff(struct mtk_imgsys_dev *imgsys_dev)
{
	dev_info(imgsys_dev->dev, "%s: cmdq stream off (%d)\n", __func__, is_stream_off);
	is_stream_off = 1;
}

static void imgsys_cmdq_cmd_dump(struct swfrm_info *frm_info, u32 frm_idx)
{
	struct gce_recorder *cmd_buf = NULL;
	struct command *cmd = NULL;
	u32 cmd_num = 0;
	u32 cmd_idx = 0;

	cmd_buf = (struct gce_recorder *)frm_info->user_info[frm_idx].g_swbuf;
	cmd_num = cmd_buf->curr_length / sizeof(struct command);

	if (sizeof(struct gce_recorder) != (u64)cmd_buf->cmd_offset) {
		pr_info("%s: [ERROR]cmd offset is not match (0x%x/0x%zu)!\n",
			__func__, cmd_buf->cmd_offset, sizeof(struct gce_recorder));
		return;
	}

	cmd = (struct command *)((unsigned long)(frm_info->user_info[frm_idx].g_swbuf) +
		(unsigned long)(cmd_buf->cmd_offset));

	for (cmd_idx = 0; cmd_idx < cmd_num; cmd_idx++) {
		switch (cmd[cmd_idx].opcode) {
		case IMGSYS_CMD_WRITE:
			pr_info("WRITE with addr(0x%08llx) value(0x%08x) mask(0x%08x)\n",
				 cmd[cmd_idx].param.write.address, cmd[cmd_idx].param.write.value, cmd[cmd_idx].param.write.mask);
			break;
		case IMGSYS_CMD_POLL:
			pr_info("POLL with addr(0x%08llx) value(0x%08x) mask(0x%08x)\n",
				cmd[cmd_idx].param.poll.address, cmd[cmd_idx].param.poll.value, cmd[cmd_idx].param.poll.mask);
			break;
		case IMGSYS_CMD_WAIT:
			pr_info("WAIT event(%d/%d) action(%d)\n",
				cmd[cmd_idx].param.wait.event, imgsys_event[cmd[cmd_idx].param.wait.event].event,
				cmd[cmd_idx].param.wait.action);
			break;
		case IMGSYS_CMD_UPDATE:
			pr_info("UPDATE event(%d/%d) action(%d)\n",
				cmd[cmd_idx].param.update.event, imgsys_event[cmd[cmd_idx].param.update.event].event,
				cmd[cmd_idx].param.update.action);
			break;
		case IMGSYS_CMD_ACQUIRE:
			pr_info("ACQUIRE event(%d/%d) action(%d)\n",
				cmd[cmd_idx].param.acquire.event, imgsys_event[cmd[cmd_idx].param.acquire.event].event,
				cmd[cmd_idx].param.acquire.action);
			break;
		case IMGSYS_CMD_STOP:
			pr_info("%s: End Of Cmd!\n", __func__);
			break;
		default:
			pr_info("%s: [ERROR]Not Support Cmd(%d)!\n", __func__, cmd[cmd_idx].opcode);
			break;
		}
	}
}

static void imgsys_cmdq_cb_work(struct work_struct *work)
{
	struct mtk_imgsys_cb_param *cb_param = NULL;
	struct mtk_imgsys_dev *imgsys_dev = NULL;
	u32 cb_frm_cnt;

	cb_param = container_of(work, struct mtk_imgsys_cb_param, cmdq_cb_work);
	imgsys_dev = cb_param->imgsys_dev;

	dev_dbg(imgsys_dev->dev,
		"%s: cb(%p) gid(%d) in block(%d/%d) for frm(%d/%d) lst(%d/%d/%d) task(%d/%d/%d) ofst(%zx/%zx/%zx/%zx/%zx)\n",
		__func__, cb_param, cb_param->group_id,
		cb_param->blk_idx,  cb_param->blk_num,
		cb_param->frm_idx, cb_param->frm_num,
		cb_param->is_blk_last, cb_param->is_frm_last, cb_param->is_task_last,
		cb_param->task_id, cb_param->task_num, cb_param->task_cnt,
		cb_param->pkt_ofst[0], cb_param->pkt_ofst[1], cb_param->pkt_ofst[2],
		cb_param->pkt_ofst[3], cb_param->pkt_ofst[4]);

	if (cb_param->err != 0)
		dev_info(imgsys_dev->dev,
			 "%s: [ERROR] cb(%p) error(%d) gid(%d) for frm(%d/%d) blk(%d/%d) lst(%d/%d) earlycb(%d) task(%d/%d/%d) ofst(%zx/%zx/%zx/%zx/%zx)",
			 __func__, cb_param, cb_param->err, cb_param->group_id,
			 cb_param->frm_idx, cb_param->frm_num,
			 cb_param->blk_idx, cb_param->blk_num,
			 cb_param->is_blk_last, cb_param->is_frm_last,
			 cb_param->is_earlycb,
			 cb_param->task_id, cb_param->task_num, cb_param->task_cnt,
			 cb_param->pkt_ofst[0], cb_param->pkt_ofst[1], cb_param->pkt_ofst[2],
			 cb_param->pkt_ofst[3], cb_param->pkt_ofst[4]);
	if (is_stream_off == 1)
		pr_info("%s: [ERROR] cb(%p) pipe already streamoff(%d)!\n",
			__func__, cb_param, is_stream_off);

	dev_dbg(imgsys_dev->dev,
		"%s: req fd/no(%d/%d) frame no(%d) cb(%p)frm_info(%p) is_blk_last(%d) is_frm_last(%d) isECB(%d) isGPECB(%d) for frm(%d/%d)\n",
		__func__, cb_param->frm_info->request_fd,
		cb_param->frm_info->request_no, cb_param->frm_info->frame_no,
		cb_param, cb_param->frm_info, cb_param->is_blk_last,
		cb_param->is_frm_last, cb_param->is_earlycb,
		cb_param->frm_info->user_info[cb_param->frm_idx].is_earlycb,
		cb_param->frm_idx, cb_param->frm_num);

	cb_param->frm_info->cb_frmcnt++;
	cb_frm_cnt = cb_param->frm_info->cb_frmcnt;

	dev_dbg(imgsys_dev->dev,
		"%s: req fd/no(%d/%d) frame no(%d) cb(%p)frm_info(%p) is_blk_last(%d) cb_param->frm_num(%d) cb_frm_cnt(%d)\n",
		__func__, cb_param->frm_info->request_fd,
		cb_param->frm_info->request_no, cb_param->frm_info->frame_no,
		cb_param, cb_param->frm_info, cb_param->is_blk_last, cb_param->frm_num,
		cb_frm_cnt);

	if (cb_param->is_blk_last && cb_param->user_cmdq_cb &&
	    (cb_param->frm_info->total_taskcnt == cb_frm_cnt || cb_param->is_earlycb)) {
		struct imgsys_cmdq_cb_data user_cb_data;

		user_cb_data.cmdq_data.sta = cb_param->err;
		user_cb_data.cmdq_data.pkt = NULL;
		user_cb_data.data = (void *)cb_param->frm_info;
		cb_param->user_cmdq_cb(user_cb_data);
	}

	imgsys_destroy_pkt(&cb_param->pkt);
	vfree(cb_param);
}

static void imgsys_cmdq_task_cb(struct mbox_client *cl, void *mssg)
{
	struct cmdq_cb_data *data = mssg;
	struct mtk_imgsys_cb_param *cb_param =
		container_of(data->pkt, struct mtk_imgsys_cb_param, pkt);

	struct mtk_imgsys_pipe *pipe;
	u32 frm_idx = 0;

	cb_param->err = data->sta;

	pr_debug("%s: Receive cb(%p) with sta(%d) for frm(%d/%d)\n",
		 __func__, cb_param, data->sta, cb_param->frm_idx, cb_param->frm_num);

	if (cb_param->err != 0) {

		frm_idx = cb_param->frm_idx;
		pr_info("%s: [ERROR] cb(%p) error(%d) gid(%d) for frm(%d/%d) blk(%d/%d) lst(%d/%d/%d) earlycb(%d) frm_idx(%d) task(%d/%d/%d) ofst(%zx/%zx/%zx/%zx/%zx)",
			__func__, cb_param, cb_param->err, cb_param->group_id,
			cb_param->frm_idx, cb_param->frm_num,
			cb_param->blk_idx, cb_param->blk_num,
			cb_param->is_blk_last, cb_param->is_frm_last, cb_param->is_task_last,
			cb_param->is_earlycb,
			frm_idx,
			cb_param->task_id, cb_param->task_num, cb_param->task_cnt,
			cb_param->pkt_ofst[0], cb_param->pkt_ofst[1], cb_param->pkt_ofst[2],
			cb_param->pkt_ofst[3], cb_param->pkt_ofst[4]);

		if (is_stream_off == 1)
			pr_info("%s: [ERROR] cb(%p) pipe had been turned off(%d)!\n",
				__func__, cb_param, is_stream_off);

		pipe = (struct mtk_imgsys_pipe *)cb_param->frm_info->pipe;
		if (!pipe->streaming) {
			pr_info("%s: [ERROR] cb(%p) pipe already streamoff(%d)\n",
				__func__, cb_param, is_stream_off);
		}

		imgsys_cmdq_cmd_dump(cb_param->frm_info, frm_idx);
	}

	INIT_WORK(&cb_param->cmdq_cb_work, imgsys_cmdq_cb_work);
	queue_work(imgsys_cmdq_wq, &cb_param->cmdq_cb_work);
}

static int imgsys_cmdq_parser(struct cmdq_pkt *pkt, struct command *cmd, u32 cmd_num)
{
	bool stop = 0;
	int count = 0;

	do {
		switch (cmd->opcode) {
		case IMGSYS_CMD_WRITE:
			if (cmd->param.write.address < IMGSYS_REG_START ||
			    cmd->param.write.address > IMGSYS_REG_END) {
				pr_info("%s: [ERROR] WRITE with addr(0x%08llx) value(0x%08x) mask(0x%08x)\n",
					__func__, cmd->param.write.address, cmd->param.write.value, cmd->param.write.mask);
				return -1;
			}
			pr_debug("%s: WRITE with addr(0x%08llx) value(0x%08x) mask(0x%08x)\n",
				 __func__, cmd->param.write.address, cmd->param.write.value, cmd->param.write.mask);
			/* assign address high bit to temp SPR0 */
			cmdq_pkt_assign(pkt, CMDQ_THR_SPR_IDX0,
					CMDQ_ADDR_HIGH(cmd->param.write.address));
			if (cmd->param.write.mask != GENMASK(31, 0))
				cmdq_pkt_write_s_mask_value(pkt, CMDQ_THR_SPR_IDX0,
							    CMDQ_ADDR_LOW(cmd->param.write.address),
							    cmd->param.write.value, cmd->param.write.mask);
			else
				cmdq_pkt_write_s_value(pkt, CMDQ_THR_SPR_IDX0,
						       CMDQ_ADDR_LOW(cmd->param.write.address),
						       cmd->param.write.value);
			break;
		case IMGSYS_CMD_POLL:
			if (cmd->param.poll.address < IMGSYS_REG_START ||
			    cmd->param.poll.address > IMGSYS_REG_END) {
				pr_info("%s: [ERROR] POLL with addr(0x%08llx) value(0x%08x) mask(0x%08x)\n",
					__func__, cmd->param.poll.address, cmd->param.poll.value, cmd->param.poll.mask);
				return -1;
			}
			pr_debug("%s: POLL with addr(0x%08llx) value(0x%08x) mask(0x%08x)\n",
				 __func__, cmd->param.poll.address, cmd->param.poll.value, cmd->param.poll.mask);
			cmdq_pkt_poll_addr(pkt, cmd->param.poll.address, cmd->param.poll.value, cmd->param.poll.mask);
			break;
		case IMGSYS_CMD_WAIT:
			if (cmd->param.wait.event >= IMGSYS_CMDQ_EVENT_MAX) {
				pr_info("%s: [ERROR] WAIT event(%d) index is over maximum(%d) with action(%d)!\n",
					__func__, cmd->param.wait.event, IMGSYS_CMDQ_EVENT_MAX,
					cmd->param.wait.action);
				return -1;
			}
			pr_debug("%s: WAIT event(%d/%d) action(%d)\n",
				 __func__, cmd->param.wait.event, imgsys_event[cmd->param.wait.event].event,
				 cmd->param.wait.action);
			if (cmd->param.wait.action == 1) {
				cmdq_pkt_wfe(pkt, imgsys_event[cmd->param.wait.event].event, true);
			} else if (cmd->param.wait.action == 0) {
				cmdq_pkt_wfe(pkt, imgsys_event[cmd->param.wait.event].event, false);
			}
			break;
		case IMGSYS_CMD_UPDATE:
			if (cmd->param.update.event >= IMGSYS_CMDQ_EVENT_MAX) {
				pr_info("%s: [ERROR] UPDATE event(%d) index is over maximum(%d) with action(%d)!\n",
					__func__, cmd->param.update.event, IMGSYS_CMDQ_EVENT_MAX,
					cmd->param.update.action);
				return -1;
			}
			pr_debug("%s: UPDATE event(%d/%d) action(%d)\n",
				 __func__, cmd->param.update.event, imgsys_event[cmd->param.update.event].event,
				 cmd->param.update.action);
			if (cmd->param.update.action == 1) {
				cmdq_pkt_set_event(pkt, imgsys_event[cmd->param.update.event].event);
			} else if (cmd->param.update.action == 0) {
				cmdq_pkt_clear_event(pkt, imgsys_event[cmd->param.update.event].event);
			}
			break;
		case IMGSYS_CMD_ACQUIRE:
			if (cmd->param.acquire.event >= IMGSYS_CMDQ_EVENT_MAX) {
				pr_info("%s: [ERROR] ACQUIRE event(%d) index is over maximum(%d) with action(%d)!\n",
					__func__, cmd->param.acquire.event, IMGSYS_CMDQ_EVENT_MAX,
					cmd->param.acquire.action);
				return -1;
			}
			pr_debug("%s: ACQUIRE event(%d/%d) action(%d)\n", __func__,
				 cmd->param.acquire.event, imgsys_event[cmd->param.acquire.event].event, cmd->param.acquire.action);
			cmdq_pkt_acquire_event(pkt, imgsys_event[cmd->param.acquire.event].event);
			break;
		case IMGSYS_CMD_STOP:
			pr_debug("%s: End Of Cmd!\n", __func__);
			stop = 1;
			break;
		default:
			pr_info("%s: [ERROR]Not Support Cmd(%d)!\n", __func__, cmd->opcode);
			return -1;
		}
		cmd++;
		count++;
	} while ((stop == 0) && (count < cmd_num));

	return count;
}

int imgsys_cmdq_sendtask(struct mtk_imgsys_dev *imgsys_dev,
			 struct swfrm_info *frm_info,
			 void (*cmdq_cb)(struct imgsys_cmdq_cb_data data))
{
	struct cmdq_client *clt = NULL;
	struct gce_recorder *cmd_buf = NULL;
	struct command *cmd = NULL;
	struct mtk_imgsys_cb_param *cb_param = NULL;
	u32 cmd_num = 0;
	u32 cmd_idx = 0;
	u32 blk_idx = 0; /* For Vss block cnt */
	u32 thd_idx = 0;
	u32 hw_comb = 0;
	int ret = 0, ret_flush = 0;
	u32 frm_num = 0, frm_idx = 0;
	bool is_pack = 0;
	u32 task_idx = 0;
	u32 task_id = 0;
	u32 task_num = 0;
	u32 task_cnt = 0;
	size_t pkt_ofst[MAX_FRAME_IN_TASK] = {0};


	frm_num = frm_info->total_frmnum;
	frm_info->cb_frmcnt = 0;
	frm_info->total_taskcnt = 0;

	for (frm_idx = 0; frm_idx < frm_num; frm_idx++) {
		cmd_buf = (struct gce_recorder *)frm_info->user_info[frm_idx].g_swbuf;

		/* check guard words in the GCE recorder structure */
		if (cmd_buf->header_code != 0x5A5A5A5A ||
		    cmd_buf->check_pre != 0x55AA55AA ||
		    cmd_buf->check_post != 0xAA55AA55 ||
		    cmd_buf->footer_code != 0xA5A5A5A5) {
			pr_info("%s: Incorrect guard word: %08x/%08x/%08x/%08x", __func__,
				cmd_buf->header_code, cmd_buf->check_pre, cmd_buf->check_post,
				cmd_buf->footer_code);
			return -1;
		}

		cmd_num = cmd_buf->curr_length / sizeof(struct command);
		cmd = (struct command *)((unsigned long)frm_info->user_info[frm_idx].g_swbuf +
			(unsigned long)cmd_buf->cmd_offset);
		hw_comb = frm_info->user_info[frm_idx].hw_comb;

		if (is_pack == 0) {
			if (frm_info->group_id == -1) {
				/* Choose cmdq_client base on hw scenario */
				for (thd_idx = 0; thd_idx < IMGSYS_ENG_MAX; thd_idx++) {
					if (hw_comb & 0x1) {
						clt = imgsys_clt[thd_idx];
						pr_debug("%s: chosen mbox thread (%d, %p) for frm(%d/%d)\n",
							 __func__, thd_idx, clt, frm_idx, frm_num);
						break;
					}
					hw_comb = hw_comb >> 1;
				}
				/* This segment can be removed since user had set dependency */
				if (frm_info->user_info[frm_idx].hw_comb & IMGSYS_ENG_DIP) {
					thd_idx = 4;
					clt = imgsys_clt[thd_idx];
				}
			} else {
				if (frm_info->group_id >= 0 &&
				    frm_info->group_id < IMGSYS_NOR_THD) {
					thd_idx = frm_info->group_id;
					clt = imgsys_clt[thd_idx];
				} else {
					pr_info("%s: [ERROR] group_id(%d) is not in range(%d) for hw_comb(0x%x) frm(%d/%d)!\n",
						__func__, frm_info->group_id, IMGSYS_NOR_THD,
						frm_info->user_info[frm_idx].hw_comb,
						frm_idx, frm_num);
					return -1;
				}
			}

			/* This is work around for low latency flow.		*/
			/* If we change to request base,			*/
			/* we don't have to take this condition into account.	*/
			if (frm_info->sync_id != -1) {
				thd_idx = 0;
				clt = imgsys_clt[thd_idx];
			}

			if (!clt) {
				pr_info("%s: [ERROR] No HW Found (0x%x) for frm(%d/%d)!\n",
					__func__, frm_info->user_info[frm_idx].hw_comb,
					frm_idx, frm_num);
				return -1;
			}
		}

		cmd_idx = 0;

		for (blk_idx = 0; blk_idx < cmd_buf->frame_block; blk_idx++) {
			if (is_pack == 0) {
				/* Prepare cb param */
				cb_param = vzalloc(sizeof(*cb_param));
				if (!cb_param)
					return -1;

				dev_dbg(imgsys_dev->dev,
					"%s: cb_param vzalloc success cb(%p) in block(%d) for frm(%d/%d)!\n",
					__func__, cb_param, blk_idx, frm_idx, frm_num);

				/* create pkt and hook clt as pkt's private data */
				if (imgsys_create_pkt(&cb_param->pkt, clt, 0x00004000)) {
					vfree(cb_param);
					pr_info("%s: [ERROR] imgsys_create_pkt fail in block(%d)!\n",
						__func__, blk_idx);
					return -1;
				}

				dev_dbg(imgsys_dev->dev,
					"%s: imgsys_create_pkt success(%p) in block(%d) for frm(%d/%d)\n",
					__func__, &cb_param->pkt, blk_idx, frm_idx, frm_num);
			}

			ret = imgsys_cmdq_parser(&cb_param->pkt, &cmd[cmd_idx], cmd_num);

			if (ret < 0) {
				pr_info("%s: [ERROR] parsing idx(%d) with cmd(%d) in block(%d) for frm(%d/%d) fail\n",
					__func__, cmd_idx, cmd[cmd_idx].opcode,
					blk_idx, frm_idx, frm_num);
				imgsys_destroy_pkt(&cb_param->pkt);
				vfree(cb_param);
				goto sendtask_done;
			}
			cmd_idx += ret;

			/* Check for packing gce task */
			pkt_ofst[task_cnt] = cb_param->pkt.cmd_buf_size - CMDQ_INST_SIZE;
			task_cnt++;
			if (frm_info->user_info[frm_idx].is_time_shared ||
			    frm_info->user_info[frm_idx].is_earlycb ||
			    frm_idx + 1 == frm_num) {
				task_num++;
				cb_param->frm_info = frm_info;
				cb_param->frm_idx = frm_idx;
				cb_param->frm_num = frm_num;
				cb_param->user_cmdq_cb = cmdq_cb;
				if ((blk_idx + 1) == cmd_buf->frame_block)
					cb_param->is_blk_last = 1;
				else
					cb_param->is_blk_last = 0;
				if ((frm_idx + 1) == frm_num)
					cb_param->is_frm_last = 1;
				else
					cb_param->is_frm_last = 0;
				cb_param->blk_idx = blk_idx;
				cb_param->blk_num = cmd_buf->frame_block;
				cb_param->is_earlycb = frm_info->user_info[frm_idx].is_earlycb;
				cb_param->group_id = frm_info->group_id;
				cb_param->imgsys_dev = imgsys_dev;
				cb_param->thd_idx = thd_idx;
				cb_param->clt = clt;
				cb_param->task_cnt = task_cnt;
				for (task_idx = 0; task_idx < task_cnt; task_idx++)
					cb_param->pkt_ofst[task_idx] = pkt_ofst[task_idx];
				task_cnt = 0;
				cb_param->task_id = task_id;
				task_id++;
				if (cb_param->is_blk_last && cb_param->is_frm_last) {
					cb_param->is_task_last = 1;
					cb_param->task_num = task_num;
					frm_info->total_taskcnt = task_num;
				} else {
					cb_param->is_task_last = 0;
					cb_param->task_num = 0;
				}

				dev_dbg(imgsys_dev->dev,
					"%s: cb(%p) gid(%d) in block(%d/%d) for frm(%d/%d) lst(%d/%d/%d) task(%d/%d/%d) ofst(%zx/%zx/%zx/%zx/%zx) earlycb(%d) vss(%d)\n",
					__func__, cb_param, cb_param->group_id,
					cb_param->blk_idx,  cb_param->blk_num,
					cb_param->frm_idx, cb_param->frm_num,
					cb_param->is_blk_last, cb_param->is_frm_last,
					cb_param->is_task_last, cb_param->task_id,
					cb_param->task_num, cb_param->task_cnt,
					cb_param->pkt_ofst[0], cb_param->pkt_ofst[1],
					cb_param->pkt_ofst[2], cb_param->pkt_ofst[3],
					cb_param->pkt_ofst[4], cb_param->is_earlycb,
					frm_info->user_info[frm_idx].is_time_shared);

				/* flush synchronized, block API */
				cmdq_pkt_finalize(&cb_param->pkt);
				dma_sync_single_for_device(clt->chan->mbox->dev,
							   cb_param->pkt.pa_base,
							   cb_param->pkt.cmd_buf_size,
							   DMA_TO_DEVICE);

				mbox_send_message(clt->chan, &cb_param->pkt);
				mbox_client_txdone(clt->chan, 0);
				if (ret_flush < 0)
					pr_info("%s: [ERROR] cmdq_pkt_flush_async fail(%d) for frm(%d/%d)!\n",
						__func__, ret_flush, frm_idx, frm_num);
				is_pack = 0;
			} else {
				dev_info(imgsys_dev->dev,"%s:is_pack = 1",__func__);
				is_pack = 1;
			}
		}
	}

sendtask_done:
	return 0;
}
