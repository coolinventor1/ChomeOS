// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2020 MediaTek Inc.
 */

#include <linux/dma-mapping.h>
#include <linux/interrupt.h>
#include <linux/irq.h>
#include <linux/lockdep.h>
#include <linux/time64.h>

#include "apu.h"
#include "apu-config.h"
#include "apu-mbox.h"

#define IPI_BUF_SIZE (round_up(sizeof(struct mtk_share_obj) * 2, PAGE_SIZE))

static struct lock_class_key ipi_lock_key[APU_IPI_MAX];
static unsigned int tx_serial_no;
static unsigned int rx_serial_no;

#if IS_ENABLED(CONFIG_MTK_APU_DEBUG)
static inline void dump_msg_buf(struct mtk_apu *apu, void *data, u32 len)
{
	struct device *dev = apu->dev;
	u32 i;
	int size = 64, num;
	u8 buf[64], *ptr = buf;
	int ret;

	dev_info(dev, "===== dump message =====\n");
	for (i = 0; i < len; i++) {
		num = snprintf(ptr, size, "%02x ", ((u8 *)data)[i]);
		if (num <= 0) {
			dev_info(dev, "%s: snprintf return error(num = %d)\n",
				 __func__, num);
			return;
		}
		size -= num;
		ptr += num;

		if ((i + 1) % 4 == 0) {
			ret = snprintf(ptr++, size--, " ");
			if (ret <= 0) {
				dev_info(dev, "%s: snprintf return error(ret = %d)\n",
					 __func__, ret);
				return;
			}
		}

		if ((i + 1) % 16 == 0 || (i + 1) >= len) {
			dev_info(dev, "%s\n", buf);
			size = 64;
			ptr = buf;
		}
	}
	dev_info(dev, "========================\n");
}
#endif

static u32 calculate_csum(void *data, u32 len)
{
	u32 csum = 0, res = 0, i;
	u8 *ptr;

	for (i = 0; i < (len / sizeof(csum)); i++)
		csum += *(((u32 *)data) + i);

	ptr = (u8 *)data + len / sizeof(csum) * sizeof(csum);
	for (i = 0; i < (len % sizeof(csum)); i++)
		res |= *(ptr + i) << i * 8;

	csum += res;

	return csum;
}

static inline bool bypass_check(u32 id)
{
	/* whitelist IPI used in power off flow */
	return id == APU_IPI_DEEP_IDLE;
}

static void ipi_usage_cnt_update(struct mtk_apu *apu, u32 id, int diff)
{
	struct apu_ipi_desc *ipi = &apu->ipi_desc[id];

	if (apu->platdata->ipi_attrs[id].ack != IPI_WITH_ACK)
		return;

	spin_lock(&apu->usage_cnt_lock);
	ipi->usage_cnt += diff;
	spin_unlock(&apu->usage_cnt_lock);
}

int apu_ipi_send(struct mtk_apu *apu, u32 id, void *data, u32 len,
		 u32 wait_ms)
{
	struct apu_ipi_desc *ipi;
	struct timespec64 ts, te;
	struct device *dev;
	struct apu_mbox_hdr hdr;
	unsigned long timeout;
	int ret = 0;

	ktime_get_ts64(&ts);

	if (!apu ||
	    id <= APU_IPI_INIT ||
	    id >= APU_IPI_MAX ||
	    id == APU_IPI_NS_SERVICE ||
	    len > APU_SHARE_BUFFER_SIZE ||
	    !data)
		return -EINVAL;

	dev = apu->dev;
	ipi = &apu->ipi_desc[id];

	mutex_lock(&apu->send_lock);
	if (apu->platdata->ipi_attrs[id].direction == IPI_HOST_INITIATE &&
	    apu->ipi_inbound_locked == IPI_LOCKED && !bypass_check(id)) {
		dev_info(dev, "%s: ipi locked, ipi=%d\n", __func__, id);
		mutex_unlock(&apu->send_lock);
		return -EBUSY;
	}

	/* re-init inbox mask everytime for aoc */
	apu_mbox_inbox_init(apu);
	apu_deepidle_power_on_aputop(apu);
	ret = apu_mbox_wait_inbox(apu);
	if (ret) {
		dev_info(dev, "wait inbox fail, ret=%d\n", ret);
		goto unlock_mutex;
	}

	/* copy message payload to share buffer, need to do cache flush if
	 * the buffer is cacheable. currently not
	 */
	memcpy_toio(apu->send_buf, data, len);

	hdr.id = id;
	hdr.len = len;
	hdr.csum = calculate_csum(data, len);
	hdr.serial_no = tx_serial_no++;

	apu_mbox_write_inbox(apu, &hdr);
	apu->ipi_id_ack[id] = false;

	/* poll ack from remote processor if wait_ms specified */
	if (wait_ms) {
		timeout = jiffies + msecs_to_jiffies(wait_ms);
		ret = wait_event_timeout(apu->ack_wq,
					 &apu->ipi_id_ack[id],
					 timeout);

		apu->ipi_id_ack[id] = false;

		if (WARN(!ret, "apu ipi %d ack timeout!", id)) {
			ret = -EIO;
			goto unlock_mutex;
		} else {
			ret = 0;
		}
	}
	ipi_usage_cnt_update(apu, id, 1);

unlock_mutex:
	mutex_unlock(&apu->send_lock);
	ktime_get_ts64(&te);
	ts = timespec64_sub(te, ts);

	return ret;
}

int apu_ipi_lock(struct mtk_apu *apu)
{
	struct apu_ipi_desc *ipi;
	int i;
	bool ready_to_lock = true;

	if (mutex_trylock(&apu->send_lock) == 0)
		return -EBUSY;

	if (apu->ipi_inbound_locked == IPI_LOCKED) {
		dev_info(apu->dev, "%s: ipi already locked\n", __func__);
		mutex_unlock(&apu->send_lock);
		return 0;
	}

	spin_lock(&apu->usage_cnt_lock);
	for (i = 0; i < APU_IPI_MAX; i++) {
		ipi = &apu->ipi_desc[i];

		if (apu->platdata->ipi_attrs[i].ack == IPI_WITH_ACK &&
		    ipi->usage_cnt != 0 &&
		    !bypass_check(i)) {
			dev_info(apu->dev, "%s: ipi %d is still in use %d\n",
				 __func__, i, ipi->usage_cnt);
			ready_to_lock = false;
		}
	}

	if (!ready_to_lock) {
		spin_unlock(&apu->usage_cnt_lock);
		mutex_unlock(&apu->send_lock);
		return -EBUSY;
	}

	apu->ipi_inbound_locked = IPI_LOCKED;
	spin_unlock(&apu->usage_cnt_lock);
	mutex_unlock(&apu->send_lock);

	return 0;
}

void apu_ipi_unlock(struct mtk_apu *apu)
{
	mutex_lock(&apu->send_lock);
	if (apu->ipi_inbound_locked == IPI_UNLOCKED)
		dev_info(apu->dev, "%s: ipi already unlocked\n", __func__);

	spin_lock(&apu->usage_cnt_lock);
	apu->ipi_inbound_locked = IPI_UNLOCKED;
	spin_unlock(&apu->usage_cnt_lock);
	mutex_unlock(&apu->send_lock);
}

int apu_ipi_register(struct mtk_apu *apu, u32 id,
		     ipi_handler_t handler, void *priv)
{
	if (!apu || id >= APU_IPI_MAX || WARN_ON(!handler)) {
		if (apu)
			dev_info(apu->dev,
				 "%s failed. apu=%p, id=%d, handler=%p, priv=%p\n",
				 __func__, apu, id, handler, priv);
		return -EINVAL;
	}

	mutex_lock(&apu->ipi_desc[id].lock);
	apu->ipi_desc[id].handler = handler;
	apu->ipi_desc[id].priv = priv;
	mutex_unlock(&apu->ipi_desc[id].lock);

	return 0;
}

void apu_ipi_unregister(struct mtk_apu *apu, u32 id)
{
	if (!apu || id >= APU_IPI_MAX) {
		if (apu)
			dev_info(apu->dev, "%s: invalid id=%d\n", __func__, id);
		return;
	}

	mutex_lock(&apu->ipi_desc[id].lock);
	apu->ipi_desc[id].handler = NULL;
	apu->ipi_desc[id].priv = NULL;
	mutex_unlock(&apu->ipi_desc[id].lock);
}

static void apu_init_ipi_handler(void *data, unsigned int len, void *priv)
{
	struct mtk_apu *apu = priv;
	struct apu_run *run = data;
	struct device *dev = apu->dev;

	strscpy(apu->run.fw_ver, data, APU_FW_VER_LEN);
	apu->run.signaled = 1;
	wake_up_interruptible(&apu->run.wq);
	dev_info(dev, "fw_ver: %s\n", run->fw_ver);
}

static irqreturn_t apu_ipi_handler(int irq, void *priv)
{
	struct timespec64 ts, te;
	struct mtk_apu *apu = priv;
	struct apu_ipi_desc *ipi;
	struct apu_mbox_hdr hdr;
	struct mtk_share_obj *recv_obj = apu->recv_buf;
	ipi_handler_t handler;
	u32 id, len, calc_csum;
	u32 temp_buf[APU_SHARE_BUFFER_SIZE / 4] = {0};

	hdr.id = 0;
	hdr.len = 0;
	hdr.serial_no = 0;
	hdr.csum = 0;

	ktime_get_ts64(&ts);
	apu_mbox_read_outbox(apu, &hdr);
	id = hdr.id;
	len = hdr.len;
	ipi = &apu->ipi_desc[id];
	if (hdr.serial_no != rx_serial_no) {
		dev_info(apu->dev, "unmatched serial_no: curr=%u, recv=%u\n",
			 rx_serial_no, hdr.serial_no);
		dev_info(apu->dev, "outbox irq=%x\n",
			 ioread32(apu->apu_mbox + 0xc4));
		if (ioread32(apu->apu_mbox + 0xc4) == 0) {
			dev_info(apu->dev, "abnormal isr call, skip\n");
			goto ack_irq;
		}
	}
	rx_serial_no++;

	if (len > APU_SHARE_BUFFER_SIZE) {
		dev_info(apu->dev, "IPI message too long(len %d, max %d)",
			 len, APU_SHARE_BUFFER_SIZE);
		goto ack_irq;
	}

	if (id >= APU_IPI_MAX) {
		dev_info(apu->dev, "no such IPI id = %d", id);
		goto ack_irq;
	}

	mutex_lock(&apu->ipi_desc[id].lock);
	handler = apu->ipi_desc[id].handler;
	if (!handler) {
		dev_info(apu->dev, "IPI id=%d is not registered", id);
		mutex_unlock(&apu->ipi_desc[id].lock);
		goto ack_irq;
	}

	memcpy_fromio(temp_buf, &recv_obj->share_buf, len);

	calc_csum = calculate_csum(temp_buf, len);
	if (calc_csum != hdr.csum) {
		dev_info(apu->dev, "csum error: recv=0x%08x, calc=0x%08x\n",
			 hdr.csum, calc_csum);
#if IS_ENABLED(CONFIG_MTK_APU_DEBUG)
		dump_msg_buf(apu, temp_buf, hdr.len);
#endif
	}

	handler(temp_buf, len, apu->ipi_desc[id].priv);
	ipi_usage_cnt_update(apu, id, -1);
	mutex_unlock(&apu->ipi_desc[id].lock);

	apu->ipi_id_ack[id] = true;
	wake_up(&apu->ack_wq);

ack_irq:
	apu_mbox_ack_outbox(apu);
	ktime_get_ts64(&te);
	ts = timespec64_sub(te, ts);

	return IRQ_HANDLED;
}

static int apu_send_ipi(struct platform_device *pdev, u32 id, void *buf,
			unsigned int len, unsigned int wait)
{
	struct mtk_apu *apu = platform_get_drvdata(pdev);

	return apu_ipi_send(apu, id, buf, len, wait);
}

static int apu_register_ipi(struct platform_device *pdev, u32 id,
			    ipi_handler_t handler, void *priv)
{
	struct mtk_apu *apu = platform_get_drvdata(pdev);

	return apu_ipi_register(apu, id, handler, priv);
}

static void apu_unregister_ipi(struct platform_device *pdev, u32 id)
{
	struct mtk_apu *apu = platform_get_drvdata(pdev);

	apu_ipi_unregister(apu, id);
}

static struct mtk_rpmsg_info apu_rpmsg_info = {
	.send_ipi = apu_send_ipi,
	.register_ipi = apu_register_ipi,
	.unregister_ipi = apu_unregister_ipi,
	.ns_ipi_id = APU_IPI_NS_SERVICE,
};

static void apu_add_rpmsg_subdev(struct mtk_apu *apu)
{
	struct platform_device *pdev = to_platform_device(apu->dev);

	apu->rpmsg_subdev = mtk_rpmsg_create_rproc_subdev(pdev,
							  &apu_rpmsg_info);
	if (apu->rpmsg_subdev)
		rproc_add_subdev(apu->rproc, apu->rpmsg_subdev);
}

static void apu_remove_rpmsg_subdev(struct mtk_apu *apu)
{
	if (apu->rpmsg_subdev) {
		rproc_remove_subdev(apu->rproc, apu->rpmsg_subdev);
		mtk_rpmsg_destroy_rproc_subdev(apu->rpmsg_subdev);
		apu->rpmsg_subdev = NULL;
	}
}

void apu_ipi_config_remove(struct mtk_apu *apu)
{
	dma_free_coherent(apu->dev, IPI_BUF_SIZE,
			  apu->recv_buf, apu->recv_buf_da);
}

int apu_ipi_config_init(struct mtk_apu *apu)
{
	struct device *dev = apu->dev;
	struct apu_ipi_config *ipi_config;
	void *ipi_buf = NULL;
	dma_addr_t ipi_buf_da = 0;

	ipi_config = (struct apu_ipi_config *)
		get_apu_config_user_ptr(apu->conf_buf, APU_IPI_CONFIG);

	/* initialize shared buffer */
	ipi_buf = dma_alloc_coherent(dev, IPI_BUF_SIZE,
				     &ipi_buf_da, GFP_KERNEL);
	if (!ipi_buf || !ipi_buf_da) {
		dev_info(dev, "failed to allocate ipi share memory\n");
		return -ENOMEM;
	}

	memset_io(ipi_buf, 0, sizeof(struct mtk_share_obj) * 2);
	apu->recv_buf = ipi_buf;
	apu->recv_buf_da = ipi_buf_da;
	apu->send_buf = ipi_buf + sizeof(struct mtk_share_obj);
	apu->send_buf_da = ipi_buf_da + sizeof(struct mtk_share_obj);
	ipi_config->in_buf_da = apu->send_buf_da;
	ipi_config->out_buf_da = apu->recv_buf_da;

	return 0;
}

void apu_ipi_remove(struct mtk_apu *apu)
{
	apu_mbox_hw_exit(apu);
	apu_remove_rpmsg_subdev(apu);
	apu_ipi_unregister(apu, APU_IPI_INIT);
}

int apu_ipi_init(struct platform_device *pdev, struct mtk_apu *apu)
{
	struct device *dev = apu->dev;
	int i, ret;

	tx_serial_no = 0;
	rx_serial_no = 0;

	mutex_init(&apu->send_lock);
	spin_lock_init(&apu->usage_cnt_lock);
	for (i = 0; i < APU_IPI_MAX; i++) {
		mutex_init(&apu->ipi_desc[i].lock);
		lockdep_set_class_and_name(&apu->ipi_desc[i].lock,
					   &ipi_lock_key[i],
					   apu->platdata->ipi_attrs[i].name);
	}

	init_waitqueue_head(&apu->run.wq);
	init_waitqueue_head(&apu->ack_wq);

	/* APU initialization IPI register */
	ret = apu_ipi_register(apu, APU_IPI_INIT, apu_init_ipi_handler, apu);
	if (ret) {
		dev_err(dev, "failed to register ipi for init, ret=%d\n",
			ret);
		return ret;
	}

	/* add rpmsg subdev */
	apu_add_rpmsg_subdev(apu);

	/* register mailbox IRQ */
	apu->mbox0_irq_number = platform_get_irq_byname(pdev, "mbox0_irq");
	dev_info(&pdev->dev, "%s: mbox0_irq = %d\n", __func__,
		 apu->mbox0_irq_number);

	ret = devm_request_threaded_irq(&pdev->dev, apu->mbox0_irq_number,
					NULL, apu_ipi_handler, IRQF_ONESHOT,
					"apu_ipi", apu);
	if (ret < 0)
		goto remove_rpmsg_subdev;

	apu_mbox_hw_init(apu);

	return 0;

remove_rpmsg_subdev:
	apu_remove_rpmsg_subdev(apu);
	apu_ipi_unregister(apu, APU_IPI_INIT);

	return ret;
}
