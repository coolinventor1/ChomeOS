// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2021, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#include <linux/bitfield.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/netlink.h>
#include <linux/skbuff.h>
#include <linux/spinlock.h>
#include <linux/string.h>

#include "t7xx_dev.h"
#include "t7xx_hif_cldma.h"
#include "t7xx_modem_ops.h"
#include "t7xx_monitor.h"
#include "t7xx_port_proxy.h"
#include "t7xx_skb_util.h"

#define CCCI_DEV_NAME				"CCCI_PORT"
#define PORT_NETLINK_MSG_MAX_PAYLOAD		64
#define PORT_NOTIFY_PROTOCOL			NETLINK_USERSOCK
#define PORT_STATE_BROADCAST_GROUP		21
#define CHECK_RX_SEQ_MASK			0x7fff
#define DATA_AT_CMD_Q				5

static struct port_proxy *port_prox;

#define for_each_proxy_port(i, p, proxy)	\
	for (i = 0, p = &(proxy)->ports[i];	\
	     i < (proxy)->port_number;		\
	     i++, p = &(proxy)->ports[i])

static struct t7xx_port md1_ccci_ports[] = {
	{CCCI_UART2_TX, CCCI_UART2_RX, DATA_AT_CMD_Q, DATA_AT_CMD_Q, 0xff,
	 0xff, ID_CLDMA1, PORT_F_WITH_CHAR_NODE, &wwan_sub_port_ops, 0, "ttyC0", WWAN_PORT_AT},
	{CCCI_MIPC_TX, CCCI_MIPC_RX, 2, 2, 0, 0, ID_CLDMA1,
	 PORT_F_WITH_CHAR_NODE, &tty_port_ops, 1, "ttyCMIPC0", WWAN_PORT_AT},
	{CCCI_MD_LOG_TX, CCCI_MD_LOG_RX, 7, 7, 7, 7, ID_CLDMA1,
	 PORT_F_WITH_CHAR_NODE, &char_port_ops, 2, "ttyCMdLog", WWAN_PORT_AT},
	{CCCI_LB_IT_TX, CCCI_LB_IT_RX, 0, 0, 0xff, 0xff, ID_CLDMA1,
	 PORT_F_WITH_CHAR_NODE, &char_port_ops, 3, "ccci_lb_it",},
	{CCCI_MIPC_TX, CCCI_MIPC_RX, 2, 2, 0, 0, ID_CLDMA1,
	 PORT_F_WITH_CHAR_NODE, &tty_port_ops, 1, "ttyCMIPC0",},
	{CCCI_MBIM_TX, CCCI_MBIM_RX, 2, 2, 0, 0, ID_CLDMA1,
	 PORT_F_WITH_CHAR_NODE, &wwan_sub_port_ops, 10, "ttyCMBIM0", WWAN_PORT_MBIM},
	{CCCI_UART1_TX, CCCI_UART1_RX, 1, 1, 1, 1, ID_CLDMA1,
	 PORT_F_WITH_CHAR_NODE, &char_port_ops, 11, "ttyCMdMeta",},
	{CCCI_DSS0_TX, CCCI_DSS0_RX, 3, 3, 3, 3, ID_CLDMA1,
	 PORT_F_WITH_CHAR_NODE, &char_port_ops, 13, "ttyCMBIMDSS0",},
	{CCCI_DSS1_TX, CCCI_DSS1_RX, 3, 3, 3, 3, ID_CLDMA1,
	 PORT_F_WITH_CHAR_NODE, &char_port_ops, 14, "ttyCMBIMDSS1",},
	{CCCI_DSS2_TX, CCCI_DSS2_RX, 3, 3, 3, 3, ID_CLDMA1,
	 PORT_F_WITH_CHAR_NODE, &char_port_ops, 15, "ttyCMBIMDSS2",},
	{CCCI_DSS3_TX, CCCI_DSS3_RX, 3, 3, 3, 3, ID_CLDMA1,
	 PORT_F_WITH_CHAR_NODE, &char_port_ops, 16, "ttyCMBIMDSS3",},
	{CCCI_DSS4_TX, CCCI_DSS4_RX, 3, 3, 3, 3, ID_CLDMA1,
	 PORT_F_WITH_CHAR_NODE, &char_port_ops, 17, "ttyCMBIMDSS4",},
	{CCCI_DSS5_TX, CCCI_DSS5_RX, 3, 3, 3, 3, ID_CLDMA1,
	 PORT_F_WITH_CHAR_NODE, &char_port_ops, 18, "ttyCMBIMDSS5",},
	{CCCI_DSS6_TX, CCCI_DSS6_RX, 3, 3, 3, 3, ID_CLDMA1,
	 PORT_F_WITH_CHAR_NODE, &char_port_ops, 19, "ttyCMBIMDSS6",},
	{CCCI_DSS7_TX, CCCI_DSS7_RX, 3, 3, 3, 3, ID_CLDMA1,
	 PORT_F_WITH_CHAR_NODE, &char_port_ops, 20, "ttyCMBIMDSS7",},
	{CCCI_CONTROL_TX, CCCI_CONTROL_RX, 0, 0, 0, 0, ID_CLDMA1,
	 0, &ctl_port_ops, 0xff, "ccci_ctrl",},
};

static int port_netlink_send_msg(struct t7xx_port *port, int grp,
				 const char *buf, size_t len)
{
	struct port_proxy *pprox;
	struct sk_buff *nl_skb;
	struct nlmsghdr *nlh;

	nl_skb = nlmsg_new(len, GFP_KERNEL);
	if (!nl_skb) {
		dev_err(port->dev, "Could not alloc netlink msg\n");
		return -ENOMEM;
	}

	nlh = nlmsg_put(nl_skb, 0, 1, NLMSG_DONE, len, 0);
	if (!nlh) {
		dev_err(port->dev, "Could not release netlink\n");
		nlmsg_free(nl_skb);
		return -EFAULT;
	}

	memcpy(nlmsg_data(nlh), buf, len);

	pprox = port->port_proxy;
	return netlink_broadcast(pprox->netlink_sock, nl_skb,
				 0, grp, GFP_KERNEL);
}

static int port_netlink_init(void)
{
	port_prox->netlink_sock = netlink_kernel_create(&init_net,
							PORT_NOTIFY_PROTOCOL,
							NULL);

	if (!port_prox->netlink_sock) {
		dev_err(port_prox->dev, "failed to create netlink socket\n");
		return -ENOMEM;
	}
	return 0;
}

static void port_netlink_uninit(void)
{
	if (port_prox->netlink_sock) {
		netlink_kernel_release(port_prox->netlink_sock);
		port_prox->netlink_sock = NULL;
	}
}

static struct t7xx_port *proxy_get_port(int minor, enum ccci_ch ch)
{
	struct t7xx_port *port;
	int i;

	if (!port_prox)
		return NULL;

	for_each_proxy_port(i, port, port_prox) {
		if (minor >= 0 && port->minor == minor)
			return port;

		if (ch != CCCI_INVALID_CH_ID &&
		    (port->rx_ch == ch || port->tx_ch == ch))
			return port;
	}
	return NULL;
}

static struct t7xx_port *port_get_by_node(int major, int minor)
{
	if (port_prox && port_prox->major == major)
		return proxy_get_port(minor, CCCI_INVALID_CH_ID);

	return NULL;
}

static inline struct t7xx_port *port_get_by_ch(enum ccci_ch ch)
{
	return proxy_get_port(CCCI_TTY_MINOR_INVALID, ch);
}

static inline void proxy_set_critical_user(int user_id, bool enabled)
{
	if (enabled)
		port_prox->critical_user_active |= BIT(user_id);
	else
		port_prox->critical_user_active &= ~BIT(user_id);
}

/* Sequence numbering to track for lost packets */
void port_inc_tx_seq_num(struct t7xx_port *port, struct ccci_header *ccci_h)
{
	if (ccci_h && port) {
		ccci_h->status &= ~HDR_FLD_SEQ;
		ccci_h->status |= FIELD_PREP(HDR_FLD_SEQ, port->seq_nums[MTK_OUT]);
		ccci_h->status &= ~HDR_FLD_AST;
		ccci_h->status |= FIELD_PREP(HDR_FLD_AST, 1);
	}
}

static inline void port_update_rx_seq_num(struct t7xx_port *port, u16 seq_num)
{
	port->seq_nums[MTK_IN] = seq_num;
}

static u16 port_check_rx_seq_num(struct t7xx_port *port, struct ccci_header *ccci_h)
{
	u16 channel, seq_num, assert_bit;

	channel = FIELD_GET(HDR_FLD_CHN, ccci_h->status);
	seq_num = FIELD_GET(HDR_FLD_SEQ, ccci_h->status);
	assert_bit = FIELD_GET(HDR_FLD_AST, ccci_h->status);
	if (assert_bit && port->seq_nums[MTK_IN] &&
	    ((seq_num - port->seq_nums[MTK_IN]) & CHECK_RX_SEQ_MASK) != 1) {
		dev_err(port->dev, "channel %d seq number out-of-order %d->%d (data: %X, %X)\n",
			channel, seq_num, port->seq_nums[MTK_IN],
			ccci_h->data[0], ccci_h->data[1]);
	}
	return seq_num;
}

void port_reset(struct device *dev)
{
	struct t7xx_port *port;
	int i;

	if (!port_prox) {
		dev_err(dev, "invalid port proxy\n");
		return;
	}

	for_each_proxy_port(i, port, port_prox) {
		port->tx_busy_count = 0;
		port->rx_busy_count = 0;
		port->seq_nums[MTK_IN] = -1;
		port->seq_nums[MTK_OUT] = 0;
	}
}

static void port_user_register(struct t7xx_port *port)
{
	int rx_ch = port->rx_ch;

	if (rx_ch == CCCI_UART2_RX)
		proxy_set_critical_user(CRIT_USR_MUXD, true);
	if (rx_ch == CCCI_MD_LOG_RX)
		proxy_set_critical_user(CRIT_USR_MDLOG, true);
	if (rx_ch == CCCI_UART1_RX)
		proxy_set_critical_user(CRIT_USR_META, true);
}

static void port_user_unregister(struct t7xx_port *port)
{
	int rx_ch = port->rx_ch;

	if (!port_prox) {
		dev_err(port->dev, "proxy has been free\n");
		return;
	}

	if (rx_ch == CCCI_UART2_RX)
		proxy_set_critical_user(CRIT_USR_MUXD, false);
	if (rx_ch == CCCI_MD_LOG_RX)
		proxy_set_critical_user(CRIT_USR_MDLOG, false);
	if (rx_ch == CCCI_UART1_RX)
		proxy_set_critical_user(CRIT_USR_META, false);
}

static inline int port_get_queue_no(struct t7xx_port *port)
{
	return ccci_fsm_get_md_state() == MD_STATE_EXCEPTION ?
					port->txq_exp_index : port->txq_index;
}

/**
 * port_dev_open() - open device port
 * @inode: default fs indoe
 * @file: default fs file
 *
 * default char device operation definition for node,
 * which export node for userspace
 *
 * Return: 0
 */
int port_dev_open(struct inode *inode, struct file *file)
{
	int major = imajor(inode);
	int minor = iminor(inode);
	struct t7xx_port *port;

	port = port_get_by_node(major, minor);
	if (!port)
		return -EINVAL;

	atomic_inc(&port->usage_cnt);
	file->private_data = port;
	nonseekable_open(inode, file);
	port_user_register(port);
	return 0;
}

int port_dev_close(struct inode *inode, struct file *file)
{
	struct t7xx_port *port = file->private_data;
	struct sk_buff *skb;
	unsigned long flags;
	int clear_cnt = 0;

	/* 0. decrease usage count, so when we ask more,
	 * the packet can be dropped in recv_request
	 */
	atomic_dec(&port->usage_cnt);
	/* 1. purge Rx request list */
	spin_lock_irqsave(&port->rx_skb_list.lock, flags);
	while ((skb = __skb_dequeue(&port->rx_skb_list)) != NULL) {
		ccci_free_skb(skb);
		clear_cnt++;
	}
	spin_unlock_irqrestore(&port->rx_skb_list.lock, flags);
	port_user_unregister(port);
	return 0;
}

ssize_t port_dev_read(struct file *file, char __user *buf, size_t count, loff_t *ppos)
{
	struct t7xx_port *port = file->private_data;
	int ret = 0, read_len, full_req_done = 0;
	struct sk_buff *skb;

	if (count == 0 || !buf)
		return -EINVAL;

read_start:
	if (skb_queue_empty(&port->rx_skb_list)) {
		if (file->f_flags & O_NONBLOCK)
			return -EAGAIN;
		spin_lock_irq(&port->rx_wq.lock);
		ret = wait_event_interruptible_locked_irq(port->rx_wq,
							  !skb_queue_empty(&port->rx_skb_list));
		spin_unlock_irq(&port->rx_wq.lock);
		if (ret == -ERESTARTSYS)
			return -EINTR;
	}

	spin_lock_irq(&port->rx_skb_list.lock);
	if (skb_queue_empty(&port->rx_skb_list)) {
		spin_unlock_irq(&port->rx_skb_list.lock);
		if (file->f_flags & O_NONBLOCK)
			return -EAGAIN;
		goto read_start;
	}

	skb = skb_peek(&port->rx_skb_list);

	if (count >= skb->len) {
		read_len = skb->len;
		full_req_done = 1;
		__skb_unlink(skb, &port->rx_skb_list);
	} else {
		read_len = count;
	}
	spin_unlock_irq(&port->rx_skb_list.lock);
	if (copy_to_user(buf, skb->data, read_len)) {
		dev_err(port->dev, "read on %s, copy to user failed, %d/%zu\n",
			port->name, read_len, count);
		ret = -EFAULT;
	}
	skb_pull(skb, read_len);
	if (full_req_done)
		ccci_free_skb(skb);

	return ret ? ret : read_len;
}

ssize_t port_dev_write(struct file *file,
		       const char __user *buf, size_t count, loff_t *ppos)
{
	bool blocking = !(file->f_flags & O_NONBLOCK);
	struct t7xx_port *port = file->private_data;
	size_t actual_count, alloc_size, txq_mtu;
	int i, multi_packet = 1;
	struct sk_buff *skb;
	int md_state;
	int ret;

	if (count == 0 || !buf)
		return -EINVAL;

	md_state = ccci_fsm_get_md_state();
	if (md_state == MD_STATE_WAITING_FOR_HS1 ||
	    md_state == MD_STATE_WAITING_FOR_HS2) {
		dev_err(port->dev, "port %s ch%d write fail when md_state=%d\n",
			port->name, port->tx_ch, md_state);
		return -ENODEV;
	}

	if (port_write_room_to_md(port) <= 0 && !blocking)
		return -EAGAIN;

	txq_mtu = ccci_cldma_txq_mtu(port->txq_index);
	if (port->flags & PORT_F_RAW_DATA || port->flags & PORT_F_USER_HEADER) {
		if (port->flags & PORT_F_USER_HEADER && count > txq_mtu) {
			dev_err(port->dev, "packet size %zu larger than MTU on %s\n",
				count, port->name);
			return -ENOMEM;
		}
		actual_count = count > txq_mtu ? txq_mtu : count;
		alloc_size = actual_count;
	} else {
		actual_count = (count + CCCI_H_ELEN) > txq_mtu ?
			(txq_mtu - CCCI_H_ELEN) : count;
		alloc_size = actual_count + CCCI_H_ELEN;
		if ((count + CCCI_H_ELEN) > txq_mtu && (port->tx_ch == CCCI_MBIM_TX ||
							(port->tx_ch >= CCCI_DSS0_TX &&
							 port->tx_ch <= CCCI_DSS7_TX))) {
			multi_packet = (count + txq_mtu - CCCI_H_ELEN - 1) /
					(txq_mtu - CCCI_H_ELEN);
		}
	}
	mutex_lock(&port->tx_mutex_lock);
	for (i = 0; i < multi_packet; i++) {
		struct ccci_header *ccci_h = NULL;

		if (multi_packet > 1 && multi_packet == i + 1) {
			actual_count = count % (txq_mtu - CCCI_H_ELEN);
			alloc_size = actual_count + CCCI_H_ELEN;
		}
		skb = ccci_alloc_skb_from_pool(alloc_size, blocking);
		if (!skb) {
			ret = -ENOMEM;
			goto err_out;
		}

		if (port->flags & PORT_F_RAW_DATA) {
			ret = copy_from_user(skb_put(skb, actual_count),
					     buf, actual_count);
			if (port->flags & PORT_F_USER_HEADER) {
			/* ccci_header provided by user,
			 * For only send ccci_header without additional data
			 * case, data[0]=CCCI_MAGIC_NUM, data[1]=user_data,
			 * ch=tx_channel, reserved=no_use For send ccci_header
			 * with additional data case, data[0]=0,
			 * data[1]=data_size, ch=tx_channel, reserved=user_data
			 */
				ccci_h = (struct ccci_header *)skb->data;
				if (actual_count == CCCI_H_LEN)
					ccci_h->data[0] = CCCI_MAGIC_NUM;
				else
					ccci_h->data[1] = actual_count;

				ccci_h->status &= ~HDR_FLD_CHN;
				ccci_h->status |= FIELD_PREP(HDR_FLD_CHN, port->tx_ch);
			}
		} else {
			/* ccci_header is provided by driver */
			ccci_h = skb_put(skb, CCCI_H_LEN);
			ccci_h->data[0] = 0;
			ccci_h->data[1] = actual_count + CCCI_H_LEN;
			ccci_h->status &= ~HDR_FLD_CHN;
			ccci_h->status |= FIELD_PREP(HDR_FLD_CHN, port->tx_ch);
			ccci_h->reserved = 0;

			ret = copy_from_user(skb_put(skb, actual_count),
					     buf + i * (txq_mtu - CCCI_H_ELEN), actual_count);
		}
		if (ret)
			goto err_out;

		/* send out */
		port_inc_tx_seq_num(port, ccci_h);
		ret = port_send_skb_to_md(port, skb, blocking);
		if (ret) {
			if (ret == -EBUSY && !blocking)
				ret = -EAGAIN;
			goto err_out;
		} else {
			/* record the port seq_num after the data is sent to HIF*/
			port->seq_nums[MTK_OUT]++;
		}
		if (multi_packet == 1) {
			mutex_unlock(&port->tx_mutex_lock);
			return actual_count;
		} else if (multi_packet == i + 1) {
			mutex_unlock(&port->tx_mutex_lock);
			return count;
		}
	}

err_out:
	mutex_unlock(&port->tx_mutex_lock);
	dev_err(port->dev, "write error done on %s, size=%zu, ret=%d\n",
		port->name, actual_count, ret);
	ccci_free_skb(skb);
	return ret;
}

static inline void port_struct_init(struct t7xx_port *port)
{
	INIT_LIST_HEAD(&port->entry);
	INIT_LIST_HEAD(&port->queue_entry);
	skb_queue_head_init(&port->rx_skb_list);
	init_waitqueue_head(&port->rx_wq);
	port->tx_busy_count = 0;
	port->rx_busy_count = 0;
	port->seq_nums[MTK_IN] = -1;
	port->seq_nums[MTK_OUT] = 0;
	atomic_set(&port->usage_cnt, 0);
	port->port_proxy = port_prox;
}

static void port_adjust_skb(struct t7xx_port *port, struct sk_buff *skb)
{
	struct ccci_header *ccci_h;

	ccci_h = (struct ccci_header *)skb->data;
	if (port->flags & PORT_F_USER_HEADER) { /* header provide by user */
		/* CCCI_MON_CH should fall in here, as header must be
		 * send to md_init
		 */
		if (ccci_h->data[0] == CCCI_MAGIC_NUM) {
			if (skb->len > sizeof(struct ccci_header)) {
				dev_err_ratelimited(port->dev,
						    "recv unexpected data for %s, skb->len=%d\n",
						    port->name, skb->len);
				skb_trim(skb, sizeof(struct ccci_header));
			}
		}
	} else {
		/* remove CCCI header */
		skb_pull(skb, sizeof(struct ccci_header));
	}
}

/**
 * port_recv_skb_from_dedicatedq() - receive raw data from dedicated queue
 * @hif_id: hw interface id
 * @qno: queue number
 * @skb: socket buffer
 *
 * Return: 0 for success or error code for drops
 */
int port_recv_skb_from_dedicatedq(enum cldma_id hif_id,
				  unsigned char qno, struct sk_buff *skb)
{
	struct t7xx_port *port;
	int ret = 0;

	port = port_prox->dedicated_ports[hif_id][qno];

	if (skb && port->ops->recv_skb)
		ret = port->ops->recv_skb(port, skb);

	if (ret < 0 && ret != -ENOBUFS) {
		dev_err(port->dev, "drop on rx ch %d, ret %d\n", port->rx_ch, ret);
		ccci_free_skb(skb);
		return -ENETDOWN;
	}
	return ret;
}

/**
 * port_recv_skb() - receive skb from modem or HIF
 * @port: port to use
 * @skb: skb to use
 *
 * Used to receive native HIF RX data,
 * which have same RX receive flow.
 *
 * Return: 0 for success or error code
 */
int port_recv_skb(struct t7xx_port *port, struct sk_buff *skb)
{
	unsigned long flags;

	spin_lock_irqsave(&port->rx_skb_list.lock, flags);

	if (port->rx_skb_list.qlen < port->rx_length_th) {
		struct ccci_header *ccci_h = (struct ccci_header *)skb->data;

		port->flags &= ~PORT_F_RX_FULLED;
		if (port->flags & PORT_F_ADJUST_HEADER)
			port_adjust_skb(port, skb);
		if (!(port->flags & PORT_F_RAW_DATA) &&
		    FIELD_GET(HDR_FLD_CHN, ccci_h->status) == CCCI_STATUS_RX) {
			port->skb_handler(port, skb);
		} else {
			if (port->mtk_wwan_port)
				wwan_port_rx(port->mtk_wwan_port, skb);
			else
				__skb_queue_tail(&port->rx_skb_list, skb);
		}
		spin_unlock_irqrestore(&port->rx_skb_list.lock, flags);
		wake_up_all(&port->rx_wq);
		return 0;
	}

	port->flags |= PORT_F_RX_FULLED;
	spin_unlock_irqrestore(&port->rx_skb_list.lock, flags);
	if (port->flags & PORT_F_ALLOW_DROP) {
		dev_err(port->dev, "port %s Rx full, drop packet\n", port->name);
		return -ENETDOWN;
	}
	return -ENOBUFS;
}

/**
 * port_kthread_handler() - kthread handler for specific port
 * @arg: port pointer
 *
 * Receive native HIF RX data,
 * which have same RX receive flow.
 *
 * Return: Always 0 to kthread_run
 */
int port_kthread_handler(void *arg)
{
	while (!kthread_should_stop()) {
		struct t7xx_port *port = arg;
		struct sk_buff *skb;
		unsigned long flags;
		int ret;

		if (skb_queue_empty(&port->rx_skb_list)) {
			ret = wait_event_interruptible(port->rx_wq,
						       !skb_queue_empty(&port->rx_skb_list) ||
						       kthread_should_stop());

			if (ret)
				continue;
		}
		if (kthread_should_stop())
			break;

		/* 1. dequeue */
		spin_lock_irqsave(&port->rx_skb_list.lock, flags);
		skb = __skb_dequeue(&port->rx_skb_list);
		spin_unlock_irqrestore(&port->rx_skb_list.lock, flags);

		/* 2. process port skb */
		if (port->skb_handler)
			port->skb_handler(port, skb);
	}

	return 0;
}

int port_write_room_to_md(struct t7xx_port *port)
{
	return ccci_cldma_write_room(port->path_id, port_get_queue_no(port));
}

int ccci_port_send_hif(struct t7xx_port *port, struct sk_buff *skb,
		       bool from_pool)
{
	struct ccci_header *ccci_h;
	unsigned char tx_qno;
	int ret;

	ccci_h = (struct ccci_header *)(skb->data);
	tx_qno = port_get_queue_no(port);
	port_inc_tx_seq_num(port, (struct ccci_header *)ccci_h);
	ret = ccci_cldma_send_skb(port->path_id, tx_qno, skb, from_pool, true);
	if (ret)
		dev_err(port->dev, "failed to send skb,ret = %d\n", ret);
	else
		/* record the port seq_num after the data is sent to HIF */
		port->seq_nums[MTK_OUT]++;

	return ret;
}

int port_send_skb_to_md(struct t7xx_port *port, struct sk_buff *skb, bool blocking)
{
	unsigned int md_state, fsm_state;

	md_state = ccci_fsm_get_md_state();
	fsm_state = ccci_fsm_get_current_state();
	if (fsm_state != CCCI_FSM_PRE_STARTING) {
		if (md_state == MD_STATE_WAITING_FOR_HS1 ||
		    md_state == MD_STATE_WAITING_FOR_HS2) {
			return -ENODEV;
		}
		if (md_state == MD_STATE_EXCEPTION &&
		    port->tx_ch != CCCI_MD_LOG_TX &&
		    port->tx_ch != CCCI_UART1_TX) {
			return -ETXTBSY;
		}
		if (md_state == MD_STATE_STOPPED ||
		    md_state == MD_STATE_WAITING_TO_STOP ||
		    md_state == MD_STATE_INVALID) {
			return -ENODEV;
		}
	}
	return ccci_cldma_send_skb(port->path_id, port_get_queue_no(port),
				   skb, port->skb_from_pool, blocking);
}

static void proxy_setup_channel_mapping(void)
{
	struct t7xx_port *port;
	int i, j;

	/* Init RX_CH=>port list mapping */
	for (i = 0; i < ARRAY_SIZE(port_prox->rx_ch_ports); i++)
		INIT_LIST_HEAD(&port_prox->rx_ch_ports[i]);
	/* Init queue_id=>port list mapping per HIF */
	for (j = 0; j < ARRAY_SIZE(port_prox->queue_ports); j++) {
		for (i = 0; i < ARRAY_SIZE(port_prox->queue_ports[j]); i++)
			INIT_LIST_HEAD(&port_prox->queue_ports[j][i]);
	}

	/* setup port mapping */
	for_each_proxy_port(i, port, port_prox) {
		/* setup RX_CH=>port list mapping */
		list_add_tail(&port->entry,
			      &port_prox->rx_ch_ports[port->rx_ch & CCCI_CH_ID_MASK]);
		/* setup QUEUE_ID=>port list mapping */
		list_add_tail(&port->queue_entry,
			      &port_prox->queue_ports[port->path_id][port->rxq_index]);
	}
}

/* kernel inject CCCI message to modem */
void proxy_send_msg_to_md(int ch, unsigned int msg, unsigned int resv)
{
	struct ctrl_msg_header *ctrl_msg_h;
	struct ccci_header *ccci_h;
	struct t7xx_port *port;
	struct sk_buff *skb;
	int ret;

	port = port_get_by_ch(ch);
	if (!port)
		return;

	skb = ccci_alloc_skb_from_pool(sizeof(struct ccci_header), true);
	if (!skb)
		return;

	if (ch == CCCI_CONTROL_TX) {
		ccci_h = (struct ccci_header *)(skb->data);
		ccci_h->data[0] = CCCI_MAGIC_NUM;
		ccci_h->data[1] = sizeof(struct ctrl_msg_header) + CCCI_H_LEN;
		ccci_h->status &= ~HDR_FLD_CHN;
		ccci_h->status |= FIELD_PREP(HDR_FLD_CHN, ch);
		ccci_h->reserved = 0;
		ctrl_msg_h = (struct ctrl_msg_header *)(skb->data + CCCI_H_LEN);
		ctrl_msg_h->data_length = 0;
		ctrl_msg_h->reserved = resv;
		ctrl_msg_h->ctrl_msg_id = msg;
		skb_put(skb, CCCI_H_LEN + sizeof(struct ctrl_msg_header));
	} else {
		ccci_h = skb_put(skb, sizeof(struct ccci_header));
		ccci_h->data[0] = CCCI_MAGIC_NUM;
		ccci_h->data[1] = msg;
		ccci_h->status &= ~HDR_FLD_CHN;
		ccci_h->status |= FIELD_PREP(HDR_FLD_CHN, ch);
		ccci_h->reserved = resv;
	}

	ret = ccci_port_send_hif(port, skb, port->skb_from_pool);
	if (ret) {
		dev_err(port->dev, "port%s send to md fail\n", port->name);
		ccci_free_skb(skb);
	}
}

/**
 * proxy_dispatch_recv_skb() - dispatch received skb
 * @hif_id: hw interface id
 * @skb: socket buffer
 *
 * If recv_request returns 0 or -ENETDOWN, then it's port's duty
 * to free the request, and caller should NOT reference the request any more
 * but if it returns other error, caller should be responsible to
 * free the request.
 *
 * Return: 0 or greater for success or error
 */
int proxy_dispatch_recv_skb(enum cldma_id hif_id, struct sk_buff *skb)
{
	struct list_head *port_list;
	struct ccci_header *ccci_h;
	struct t7xx_port *port;
	u16 seq_num, channel;
	char matched = '\0';
	int ret = -EINVAL;

	if (!skb)
		return ret;

	ccci_h = (struct ccci_header *)skb->data;
	channel = FIELD_GET(HDR_FLD_CHN, ccci_h->status);

	if (channel >= CCCI_MAX_CH_NUM)
		goto err_exit;

	if (ccci_fsm_get_md_state() == MD_STATE_INVALID) {
		ret = -ENODEV;
		goto err_exit;
	}
	/* bit 15~12 is used as peer_id */
	port_list = &port_prox->rx_ch_ports[channel & CCCI_CH_ID_MASK];
	list_for_each_entry(port, port_list, entry) {
		/* Multi-cast is not supported, because one port may be freed
		 * and can modify this request before another port can process it.
		 * However we still can use req->state to achieve some kind of
		 * multi-cast if needed.
		 */
		matched = (hif_id == port->path_id) &&
			  ((!port->ops->recv_match) ?
			   (channel == port->rx_ch) : port->ops->recv_match(port, skb));
		if (matched) {
			if (port->ops->recv_skb) {
				seq_num = port_check_rx_seq_num(port, ccci_h);
				ret = port->ops->recv_skb(port, skb);
				/* If the packet is stored to rx buffer
				 * successfully or drop, the sequence
				 * num will be updated
				 */
				if (ret != -ENOBUFS) {
					port_update_rx_seq_num(port, seq_num);
				} else {
					port->rx_busy_count++;
					return ret;
				}
			} else {
				dev_err(port->dev, "port->ops->recv_skb is null\n");
				ret = -EINVAL;
			}
			break;
		}
	}

err_exit:
	if (ret < 0) {
		ccci_free_skb(skb);
		ret = -ENETDOWN;
	}
	return ret;
}

/**
 * ccci_port_md_status_notify() - notify all ports of state
 * @state: state
 *
 * Called by ccci_fsm,
 * Used to dispatch modem status for all ports,
 * which want to know md state transition.
 */
void ccci_port_md_status_notify(unsigned int state)
{
	struct t7xx_port *port;
	int i;

	if (!port_prox)
		return;

	for_each_proxy_port(i, port, port_prox)
		if (port->ops->md_state_notify)
			port->ops->md_state_notify(port, state);
}

static int proxy_register_char_dev(void)
{
	char tmp_buf[30];
	dev_t dev = 0;
	int ret;

	snprintf(tmp_buf, 30, CCCI_DEV_NAME);
	if (port_prox->major) {
		dev = MKDEV(port_prox->major, port_prox->minor_base);
		ret = register_chrdev_region(dev, CCCI_IPC_MINOR_BASE, tmp_buf);
	} else {
		ret = alloc_chrdev_region(&dev, port_prox->minor_base,
					  CCCI_IPC_MINOR_BASE, tmp_buf);
		if (ret)
			dev_err(port_prox->dev, "failed to alloc chrdev region,ret=%d\n", ret);
		port_prox->major = MAJOR(dev);
	}
	return ret;
}

static void proxy_init_all_ports(struct ccci_modem *md)
{
	struct t7xx_port *port;
	int i;

	/* init port */
	for_each_proxy_port(i, port, port_prox) {
		port_struct_init(port);
		if (port->tx_ch == CCCI_CONTROL_TX) {
			port_prox->ctl_port = port;
			md->core_md.ctl_port = port;
		}

		port->major = port_prox->major;
		port->minor_base = port_prox->minor_base;
		port->dev = &md->mtk_dev->pdev->dev;
		spin_lock_init(&port->port_update_lock);
		spin_lock(&port->port_update_lock);
		mutex_init(&port->tx_mutex_lock);
		if (port->flags & PORT_F_CHAR_NODE_SHOW)
			port->chan_enable = CCCI_CHAN_ENABLE;
		else
			port->chan_enable = CCCI_CHAN_DISABLE;

		port->chn_crt_stat = CCCI_CHAN_DISABLE;
		spin_unlock(&port->port_update_lock);
		if (port->ops->init)
			port->ops->init(port);
		if (port->flags & PORT_F_RAW_DATA)
			port_prox->dedicated_ports[port->path_id][port->rxq_index] = port;
	}
	proxy_setup_channel_mapping();
}

static int proxy_alloc(struct ccci_modem *md)
{
	int ret;

	/* Allocate port_proxy obj and set all member zero */
	port_prox = devm_kzalloc(&md->mtk_dev->pdev->dev, sizeof(*port_prox), GFP_KERNEL);
	if (!port_prox)
		return -ENOMEM;

	ret = proxy_register_char_dev();
	if (ret)
		return ret;

	port_prox->dev = &md->mtk_dev->pdev->dev;
	port_prox->ports = md1_ccci_ports;
	port_prox->port_number = ARRAY_SIZE(md1_ccci_ports);
	proxy_init_all_ports(md);

	return 0;
};

struct t7xx_port *port_get_by_minor(int minor)
{
	return proxy_get_port(minor, CCCI_INVALID_CH_ID);
}

struct t7xx_port *port_get_by_name(char *port_name)
{
	struct t7xx_port *port;
	int i;

	if (!port_prox)
		return NULL;

	for_each_proxy_port(i, port, port_prox)
		if (strncmp(port->name, port_name, strlen(port->name)) == 0)
			return port;

	return NULL;
}

int port_broadcast_state(struct t7xx_port *port, int state)
{
	char msg[PORT_NETLINK_MSG_MAX_PAYLOAD];

	if (state >= PORT_STATE_INVALID)
		return -EINVAL;

	switch (state) {
	case PORT_STATE_ENABLE:
		snprintf(msg, PORT_NETLINK_MSG_MAX_PAYLOAD,
			 "enable %s", port->name);
		break;

	case PORT_STATE_DISABLE:
		snprintf(msg, PORT_NETLINK_MSG_MAX_PAYLOAD,
			 "disable %s", port->name);
		break;

	default:
		snprintf(msg, PORT_NETLINK_MSG_MAX_PAYLOAD,
			 "invalid operation");
		break;
	}
	return port_netlink_send_msg(port, PORT_STATE_BROADCAST_GROUP,
				    msg, strlen(msg) + 1);
}

/**
 * ccci_port_init() - init ports
 * @md: modem
 *
 * Called by ccci modem,
 * Used to create all ccci port instances
 *
 * Return: 0 for success or error
 */
int ccci_port_init(struct ccci_modem *md)
{
	int ret;

	ret = proxy_alloc(md);
	if (ret)
		return ret;

	ret = port_netlink_init();
	if (ret)
		ccci_port_uninit();

	return ret;
}

int ccci_port_uninit(void)
{
	struct t7xx_port *port;
	int i;

	/* port uninit */
	for_each_proxy_port(i, port, port_prox)
		if (port->ops->uninit)
			port->ops->uninit(port);

	/* free the char device number */
	unregister_chrdev_region(MKDEV(port_prox->major, port_prox->minor_base),
				 CCCI_IPC_MINOR_BASE);
	port_netlink_uninit();
	return 0;
}

/**
 * ccci_port_node_control() - create/remove node
 * @dev: device
 * @port_msg: message
 *
 * Used to control create/remove device node
 *
 * Returns bit mask of critical user
 */
int ccci_port_node_control(struct device *dev, struct port_msg *port_msg)
{
	unsigned int version = FIELD_GET(PORT_MSG_VERSION, port_msg->info);
	struct t7xx_port *port;
	unsigned int ports, i;

	if (version != PORT_ENUM_VER ||
	    port_msg->head_pattern != PORT_ENUM_HEAD_PATTERN ||
	    port_msg->tail_pattern != PORT_ENUM_TAIL_PATTERN) {
		dev_err(dev, "port msg enumeration invalid %x:%x:%x\n",
			version, port_msg->head_pattern, port_msg->tail_pattern);
		return -EFAULT;
	}

	ports = FIELD_GET(PORT_MSG_PRT_CNT, port_msg->info);

	for (i = 0; i < ports; i++) {
		u32 *port_info = (u32 *)(port_msg->data + (sizeof(*port_info) * i));
		unsigned int en_flag = FIELD_GET(PORT_INFO_ENFLG, *port_info);
		unsigned int ch_id = FIELD_GET(PORT_INFO_CH_ID, *port_info);

		port = port_get_by_ch(ch_id);

		if (!port) {
			dev_err(dev, "Port:%x not found\n", ch_id);
			continue;
		}
		if (ccci_fsm_get_md_state() == MD_STATE_READY) {
			if (en_flag == CCCI_CHAN_ENABLE) {
				if (port->ops->enable_chl)
					port->ops->enable_chl(port);
			} else {
				if (port->ops->disable_chl)
					port->ops->disable_chl(port);
			}
		} else {
			port->chan_enable = en_flag;
		}
	}
	return 0;
}
