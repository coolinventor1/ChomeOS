// SPDX-License-Identifier: GPL-2.0

#include "../decoder/mtk_vcodec_dec_drv.h"
#include "../encoder/mtk_vcodec_enc_drv.h"
#include "../decoder/vdec_ipi_msg.h"

#include "mtk_vcodec_fw_priv.h"
#include "mtk_vcodec_fw_vcp.h"
#include <linux/soc/mediatek/mtk_tinysys_ipi.h>
#include <linux/delay.h>
#include <linux/dma-direction.h>
#include <linux/dma-mapping.h>
#include <linux/iommu.h>

#include "vcp_helper.h"
#include "vcp_status.h"
#include "vcp.h"

#define IPI_SEND_TIMEOUT_MS	1000U
#define IPI_FIRST_DEC_START_TIMEOUT_MS     (60000U)
#define IPI_POLLING_INTERVAL_US    10
#define IPI_TIMEOUT_MS          (10000U)

void *mtk_vcodec_vcp_get_vsi(struct mtk_vcodec_fw *fw, int is_lat)
{
	 if (is_lat)
		return fw->vcp->vsi_addr;
	 else
		return fw->vcp->vsi_core_addr;
}
EXPORT_SYMBOL_GPL(mtk_vcodec_vcp_get_vsi);

void vcp_ipi_lock(struct mtk_vcp *vcp, u32 id)
{
	if (WARN_ON(id >= VCP_IPI_MAX))
		return;
	mutex_lock(&vcp->ipi_desc[id].lock);
}

void vcp_ipi_unlock(struct mtk_vcp *vcp, u32 id)
{
	if (WARN_ON(id >= VCP_IPI_MAX))
		return;
	mutex_unlock(&vcp->ipi_desc[id].lock);
}

static int vcp_vdec_notify_callback(struct notifier_block *this, unsigned long event,
	void *ptr)
{
	return NOTIFY_DONE;
}

static void vdec_vcp_free_mq_node(struct mtk_vcodec_fw *fw,
	struct mtk_vcodec_msg_node *mq_node)
{
	unsigned long flags;

	spin_lock_irqsave(&fw->vcp->mq.lock, flags);
	list_add(&mq_node->list, &fw->vcp->mq.nodes);
	spin_unlock_irqrestore(&fw->vcp->mq.lock, flags);
}

int vcp_ipi_register(struct mtk_vcp *vcp, u32 id, vcp_ipi_handler_t handler, void *priv)
{
	if (!vcp)
		return -EPROBE_DEFER;

	if (WARN_ON(id >= VCP_IPI_MAX) || WARN_ON(handler == NULL))
		return -EINVAL;

	vcp_ipi_lock(vcp, id);
	vcp->ipi_desc[id].handler = handler;
	vcp->ipi_desc[id].priv = priv;
	vcp_ipi_unlock(vcp, id);

	return 0;
}

int vcp_dec_ipi_handler(void *arg)
{
	struct mtk_vcodec_fw *fw = arg;
	struct vdec_vpu_ipi_ack *msg = NULL;
	struct share_obj *obj;
	int ret = 0;
	struct mtk_vcodec_msg_node *mq_node;
	unsigned long flags;
	vcp_ipi_handler_t handler;

	do {
		ret = wait_event_interruptible(fw->vcp->mq.wq, atomic_read(&fw->vcp->mq.cnt) > 0);
		if (ret < 0) {
			dev_err(&fw->pdev->dev, "wait event return %d (suspending %d)\n",
				ret, atomic_read(&fw->vcp->mq.cnt));
			continue;
		}


		spin_lock_irqsave(&fw->vcp->mq.lock, flags);
		mq_node = list_entry(fw->vcp->mq.head.next, struct mtk_vcodec_msg_node, list);
		list_del(&(mq_node->list));
		atomic_dec(&fw->vcp->mq.cnt);
		spin_unlock_irqrestore(&fw->vcp->mq.lock, flags);

		obj = &mq_node->ipi_data;
		msg = (struct vdec_vpu_ipi_ack *)obj->share_buf;

		dev_dbg(&fw->pdev->dev, "%s %d id %d len %d 0x%x\n", __FUNCTION__, __LINE__,
			obj->id, obj->len, msg->msg_id);

		if (msg == NULL || !msg->ap_inst_addr) {
			dev_err(&fw->pdev->dev, " msg invalid %lx (msg 0x%x)\n", (unsigned long)msg, msg ? msg->msg_id : 0);
			vdec_vcp_free_mq_node(fw, mq_node);
			continue;
		}

		vcp_ipi_lock(fw->vcp, obj->id);
		handler = fw->vcp->ipi_desc[obj->id].handler;
		if (!handler) {
			dev_err(&fw->pdev->dev, "No such ipi id = %d\n", obj->id);
			vcp_ipi_unlock(fw->vcp, obj->id);
			return -EINVAL;
		}

		handler(msg, obj->len, fw->vcp->ipi_desc[obj->id].priv);
		vcp_ipi_unlock(fw->vcp, obj->id);

		fw->vcp->msg_signaled= true;
		wake_up(&fw->vcp->msg_wq);

		vdec_vcp_free_mq_node(fw, mq_node);
	} while (!kthread_should_stop());

	return ret;
}

static int vdec_vcp_ipi_isr(unsigned int id, void *prdata, void *data, unsigned int len)
{
	struct mtk_vcodec_fw *fw = prdata;
	struct vdec_vpu_ipi_ack *msg = NULL;
	struct share_obj *obj = data;
	struct mtk_vcodec_msg_node *mq_node;
	unsigned long flags;

	msg = (struct vdec_vpu_ipi_ack *)obj->share_buf;

	// add to ipi msg list
	spin_lock_irqsave(&fw->vcp->mq.lock, flags);
	if (!list_empty(&fw->vcp->mq.nodes)) {
		mq_node = list_entry(fw->vcp->mq.nodes.next, struct mtk_vcodec_msg_node, list);
		memcpy(&mq_node->ipi_data, obj, sizeof(struct share_obj));
		list_move_tail(&mq_node->list, &fw->vcp->mq.head);
		atomic_inc(&fw->vcp->mq.cnt);
		spin_unlock_irqrestore(&fw->vcp->mq.lock, flags);
		dev_dbg(&fw->pdev->dev,"push ipi_id %x msg_id %x, ml_cnt %d\n",
			obj->id, msg->msg_id, atomic_read(&fw->vcp->mq.cnt));
		wake_up(&fw->vcp->mq.wq);
	} else {
		spin_unlock_irqrestore(&fw->vcp->mq.lock, flags);
		dev_err(&fw->pdev->dev,"mq no free nodes\n");
	}

	return 0;
}

int vdec_vcp_ipi_send(struct mtk_vcodec_fw *fw, int id, void *buf,
			     unsigned int len, unsigned int wait)
{
	struct mtk_vcp *vcp = fw->vcp;
	struct mutex *msg_mutex = &vcp->ipi_mutex;
	unsigned int *msg_signaled = &vcp->msg_signaled;
	wait_queue_head_t *msg_wq = &vcp->msg_wq;
	int ipi_wait_type = IPI_SEND_WAIT;
	int ret, ipi_size;
	unsigned long timeout = 0;
	struct share_obj obj;
	unsigned int *data;

	mutex_lock(msg_mutex);
	while (!is_vcp_ready_ex(VDEC_FEATURE_ID)) {
		dev_err(&fw->pdev->dev, "[VCP] wait ready %lu ms", timeout);
		mdelay(1);
		timeout++;
		if (timeout > VCP_SYNC_TIMEOUT_MS) {
			dev_err(&fw->pdev->dev, "VCP is not ready: %d\n", fw->type);
			vcp->ipi_id_ack[id]= -EINVAL;
			goto error;
		}
	}

	if (len > (sizeof(struct share_obj) - sizeof(int32_t) - sizeof(uint32_t))) {
		dev_err(&fw->pdev->dev, "ipi data size wrong %d > %lu\n", len, sizeof(struct share_obj));
		vcp->ipi_id_ack[id] = -EINVAL;
		goto error;
	}

	memset(&obj, 0, sizeof(obj));
	memcpy(obj.share_buf, buf, len);

	obj.id = id;
	obj.len = len;

	ipi_size = ((sizeof(u32) * 2) + len + 3) / 4;
	data = (unsigned int*)obj.share_buf;
	dev_dbg(&fw->pdev->dev, "%s %d => begin to send message id %d len %d data 0x%x\n",
		__FUNCTION__, __LINE__, obj.id, obj.len, data[0]);

	ret = mtk_ipi_send(vcp_get_ipidev(VDEC_FEATURE_ID), IPI_OUT_VDEC_1, ipi_wait_type, &obj,
		ipi_size, IPI_SEND_TIMEOUT_MS);

	if (ret != IPI_ACTION_DONE) {
		dev_err(&fw->pdev->dev, "mtk_ipi_send fail %d\n", ret);
		vcp->ipi_id_ack[id] = -EIO;
		goto error;
	}

wait_ack:
	/* wait for VCP's ACK */
	timeout = msecs_to_jiffies(IPI_TIMEOUT_MS);
	ret = wait_event_timeout(*msg_wq, *msg_signaled, timeout);
	dev_dbg(&fw->pdev->dev, "%s %d => end to receive message: id %d len %d data 0x%x\n",
		__FUNCTION__, __LINE__, obj.id, obj.len, data[0]);

	if (ret == 0) {
		vcp->ipi_id_ack[id] = VDEC_IPI_MSG_STATUS_FAIL;
		dev_err(&fw->pdev->dev, "wait vcp ipi ack time out! %d %d\n", ret, vcp->ipi_id_ack[id]);
	} else if (-ERESTARTSYS == ret) {
		dev_err(&fw->pdev->dev, "wait vcp ipi ack ret %d RESTARTSYS retry! (%d)\n",
			ret, vcp->ipi_id_ack[id]);
		goto wait_ack;
	} else if (ret < 0) {
		dev_err(&fw->pdev->dev, "wait vcp ipi ack fail ret %d! (%d)\n",
			ret, vcp->ipi_id_ack[id]);
		vcp->ipi_id_ack[id] = VDEC_IPI_MSG_STATUS_FAIL;
	}
	*msg_signaled = false;

error:
	mutex_unlock(msg_mutex);
	return vcp->ipi_id_ack[id];
}

static int mtk_vcodec_vcp_load_firmware(struct mtk_vcodec_fw *fw)
{
	void *ipi_device;
	int ret;

	if (fw->vcp->is_init_done) {
		dev_err(&fw->pdev->dev, "vcp has already been initialized done.\n");
		return 0;
	}

	ipi_device = vcp_get_ipidev(VDEC_FEATURE_ID);
	if (!ipi_device) {
		dev_dbg(&fw->pdev->dev, "vcodec ipi_device is NULL.\n");
		return -EINVAL;
	}

	ret = mtk_ipi_register(ipi_device, IPI_IN_VDEC_1, vdec_vcp_ipi_isr, fw, &fw->vcp->dec_ipi_data);
	if (ret)
		dev_dbg(&fw->pdev->dev, "vcodec ipi_register fail %d\n", ret);

	kthread_run(vcp_dec_ipi_handler, fw, "vdec_ipi_recv");

	fw->vcp->vcp_notify.notifier_call = vcp_vdec_notify_callback;
	fw->vcp->vcp_notify.priority = 1;
	vcp_A_register_notify_ex(VDEC_FEATURE_ID, &fw->vcp->vcp_notify);

	fw->vcp->is_init_done = true;

	mutex_init(&fw->vcp->ipi_mutex);
	init_waitqueue_head(&fw->vcp->msg_wq);

	fw->vcp->vsi_addr = (char *)vcp_get_reserve_mem_virt(VDEC_MEM_ID);

	fw->vcp->vsi_core_addr = fw->vcp->vsi_addr + SZ_4K;;

	fw->vcp->size = vcp_get_reserve_mem_size(VDEC_MEM_ID);

	fw->vcp->iova_addr = (char *)vcp_get_reserve_mem_phys(VDEC_MEM_ID);

	dev_dbg(&fw->pdev->dev, "vcp address init done => va: 0x%llx size:0x%x iova:0x%llx.\n",
		(u64)fw->vcp->vsi_addr, fw->vcp->size, fw->vcp->iova_addr);

	return 0;
}

static unsigned int mtk_vcodec_vcp_get_vdec_capa(struct mtk_vcodec_fw *fw)
{
	return 0xC1F20;
}

static unsigned int mtk_vcodec_vcp_get_venc_capa(struct mtk_vcodec_fw *fw)
{
	return 0x1F20;
}

static void *mtk_vcodec_vpu_vcp_dm_addr(struct mtk_vcodec_fw *fw,
					u32 dtcm_dmem_addr)
{
	return scp_mapping_dm_addr(fw->scp, dtcm_dmem_addr);
}

static int mtk_vcodec_vcp_set_ipi_register(struct mtk_vcodec_fw *fw, int id,
					   mtk_vcodec_ipi_handler handler,
					   const char *name, void *priv)
{
	return vcp_ipi_register(fw->vcp, id, handler, priv);;
}

int mtk_vcodec_vcp_ipi_send(struct mtk_vcodec_fw *fw, int id, void *buf,
				   unsigned int len, unsigned int wait)
{
	return vdec_vcp_ipi_send(fw, id, buf, len, wait);
}

static void mtk_vcodec_vcp_release(struct mtk_vcodec_fw *fw)
{

}

static const struct mtk_vcodec_fw_ops mtk_vcodec_vcp_msg = {
	.load_firmware = mtk_vcodec_vcp_load_firmware,
	.get_vdec_capa = mtk_vcodec_vcp_get_vdec_capa,
	.get_venc_capa = mtk_vcodec_vcp_get_venc_capa,
	.map_dm_addr = mtk_vcodec_vpu_vcp_dm_addr,
	.ipi_register = mtk_vcodec_vcp_set_ipi_register,
	.ipi_send = mtk_vcodec_vcp_ipi_send,
	.release = mtk_vcodec_vcp_release,
};

struct mtk_vcodec_fw *mtk_vcodec_fw_vcp_init(void *priv, enum mtk_vcodec_fw_use fw_use)
{
	struct mtk_vcodec_fw *fw;
	struct platform_device *plat_dev;
	struct mtk_vcodec_msg_node *mq_node;
	int i;

	if (fw_use == ENCODER) {
		struct mtk_vcodec_enc_dev *enc_dev = priv;

		plat_dev = enc_dev->plat_dev;
	} else if (fw_use == DECODER) {
		struct mtk_vcodec_dec_dev *dec_dev = priv;

		plat_dev = dec_dev->plat_dev;
	} else {
		pr_err("Invalid fw_use %d (use a reasonable fw id here)\n", fw_use);
		return ERR_PTR(-EINVAL);
	}

	//return ERR_PTR(-EPROBE_DEFER);
	fw = devm_kzalloc(&plat_dev->dev, sizeof(*fw), GFP_KERNEL);
	if (!fw)
		return -ENOMEM;

	fw->type = VCP;
	fw->pdev = plat_dev;
	fw->ops = &mtk_vcodec_vcp_msg;
	fw->vcp = devm_kzalloc(&plat_dev->dev, sizeof(*(fw->vcp)), GFP_KERNEL);;
	if (!fw->vcp) {
		dev_dbg(&fw->pdev->dev, "vcodec vcp initialized fail.\n");
		return -ENOMEM;
	}

	INIT_LIST_HEAD(&fw->vcp->mq.head);
	spin_lock_init(&fw->vcp->mq.lock);
	init_waitqueue_head(&fw->vcp->mq.wq);
	atomic_set(&fw->vcp->mq.cnt, 0);

	INIT_LIST_HEAD(&fw->vcp->mq.nodes);
	for (i = 0; i < MTK_VCODEC_MAX_MQ_NODE_CNT; i++) {
		mq_node = devm_kzalloc(&plat_dev->dev, sizeof(struct mtk_vcodec_msg_node), GFP_KERNEL);
		if (!mq_node)
			dev_dbg(&fw->pdev->dev, "vcp messsage queue initialized fail %d\n", i);
		list_add(&mq_node->list, &fw->vcp->mq.nodes);
	}

	return fw;
}
