/* SPDX-License-Identifier: (GPL-2.0 OR MIT) */
/*
 * Copyright (c) 2024 MediaTek Inc.
 */

#ifndef __MTK_VCP_IPI_H__
#define __MTK_VCP_IPI_H__

#include <linux/completion.h>
#include <linux/mailbox_client.h>
#include <linux/mailbox/mtk-vcp-mailbox.h>
#include <linux/mutex.h>
#include <linux/platform_device.h>
#include <linux/spinlock.h>

/* IPI result definition */
#define IPI_ACTION_DONE	  0
#define IPI_DEV_ILLEGAL	 -1 /* ipi device is not initialized */
#define IPI_DUPLEX		 -2 /* the ipi has be registered */
#define IPI_UNAVAILABLE	 -3 /* the ipi can't be found */
#define IPI_NO_MSGBUF		 -4 /* receiver doesn't have message buffer */
#define IPI_NO_MEMORY		 -5 /* message length is larger than defined */
#define IPI_PIN_BUSY		 -6 /* send message timeout */
#define IPI_COMPL_TIMEOUT	 -7 /* polling or wait for ack ipi timeout */
#define IPI_PRE_CB_FAIL	 -8 /* pre-callback fail */
#define IPI_POST_CB_FAIL	 -9 /* post-callback fail */
#define IPI_MBOX_ERR		-99 /* some error from rpmsg layer */

/* mbox recv action definition */
enum mtk_ipi_recv_opt {
	MBOX_RECV_MESSAGE  = 0,
	MBOX_RECV_ACK      = 1,
};

/* mbox table item number definition */
#define send_item_num	3
#define recv_item_num	4
#define VCP_MBOX_NUM	5

/* mbox slot size definition: 1 slot for 4 bytes */
#define MBOX_SLOT_SIZE	0x4
#define VCP_MBOX_NUM	5
#define MBOX_SLOT_ALIGN	2

struct mtk_ipi_chan_table;

typedef int (*ipi_tx_cb_t)(void *);
typedef int (*mbox_rx_cb_t)(void *);
typedef int (*mbox_pin_cb_t)(u32 ipi_id, void *prdata, void *data, u32 len);
typedef void (*mbox_ipi_cb_t)(struct mtk_ipi_chan_table *);

/**
 * struct mtk_ipi_chan_table - channel table that belong to mtk_ipi_device
 * @mbox: the mbox channel number
 * @mbox_pin_cb: callback function
 * @holder: keep 1 if there are ipi waiters (to wait the reply)
 * @ipi_record: timestamp of each ipi transmission stage
 * @pin_buf: buffer point
 * @prdata: private data
 * @recv_opt: recv option,  0:receive ,1: response
 * @notify: completion notify process
 * @send_ofs: message offset in the slots of a mbox
 * @send_index: bit offset in the mbox
 *
 * All of these data should be initialized by mtk_ipi_device_register()
 */
struct mtk_ipi_chan_table {
	u32 mbox;
	mbox_pin_cb_t mbox_pin_cb;
	atomic_t holder;
	void *pin_buf;
	void *prdata;
	u32 recv_opt;
	struct completion notify;
	/* define a mutex for remote response */
	struct mutex mutex_send;
	u32 send_ofs;
	u32 send_index;
};

/**
 * mbox pin structure, this is for send definition,
 * ipi=endpoint=pin
 * @offset: message offset in the slots of a mbox
 * @msg_size: message used slots in the mbox, 4 bytes alignment
 * @pin_index: bit offset in the mbox
 * @ipi_id: ipi enum number
 * @mbox_id: mbox number id
 */
struct mtk_mbox_send_table {
	u32 offset;
	u32 msg_size;
	u32 pin_index;
	u32 ipi_id;
	u32 mbox_id;
};

/**
 * mbox pin structure, this is for receive definition,
 * ipi=endpoint=pin
 * @offset: message offset in the slots of a mbox
 * @recv_opt: recv option,  0:receive ,1: response
 * @msg_size: message used slots in the mbox, 4 bytes alignment
 * @pin_index: bit offset in the mbox
 * @ipi_id: ipi enum number
 * @mbox_id: mbox number id
 */
struct mtk_mbox_recv_table {
	u32 offset;
	u32 recv_opt;
	u32 msg_size;
	u32 pin_index;
	u32 ipi_id;
	u32 mbox_id;
};

/**
 * struct mtk_ipi_device - device for represent the tinysys using mtk ipi
 * @name: name of tinysys device
 * @id: device id (used to match between rpmsg drivers and devices)
 * @mbdev: mtk mbox device
 * @table: channel table with endpoint & channel_info & mbox_pin info
 * @chinfo: rpmsg channel information for tinysys device
 * @pre_cb: the callback handler before ipi send data
 * @post_cb: the callback handler after ipi send data
 * @prdata: private data for the callback use
 * @ipi_inited: set when vcp_ipi_device_register() done
 *
 * Tinysys platform has necessary to define the vcalue of 'name', 'id', 'mbdev';
 * and optional to define the 'pre_cb', 'post_cb', 'prdata'.
 * Othes would be initialized by vcp_ipi_device_register().
 */
struct mtk_ipi_device  {
	const char *name;
	int id;
	struct mtk_vcp_ipc *vcp_ipc;
	struct mtk_ipi_chan_table *table;
	struct rpmsg_channel_info *chinfo;
	ipi_tx_cb_t pre_cb;
	ipi_tx_cb_t post_cb;
	void *prdata;
	int ipi_inited;
};

/**
 * mbox information
 *
 * @mbdev: mbox device
 * @mbox_id: mbox id
 * @slot: how many slots that mbox used
 * @opt: option for tx mode, 0:mbox, 1:share memory 2:queue
 * @base: mbox base address
 * @mbox_client: mbox client
 * @mbox_chan: mbox channel
 */
struct mtk_mbox_info {
	struct mtk_vcp_ipc *vcp_ipc;
	u32 mbox_id;
	u32 slot;
	u32 opt;
	/* lock of mbox */
	spinlock_t mbox_lock;
	struct mbox_client cl;
	struct mbox_chan *ch;
	struct mtk_ipi_info ipi_info;
};

/**
 * The mtk_mbox_table is a structure used to record the send
 * table and recv table. The send table is used to record
 * the feature ID and size of the sent data. The recv table
 * is used to record the feature ID and size of the received
 * data, and whether a callback needs to be invoked.
 *
 * Following are platform specific interfacer
 * @recv_table: structure mtk_mbox_recv_table
 * @send_table: structure mtk_mbox_send_table
 * @recv_count: receive feature number in this channel
 * @send_count: send feature number in this channel
 */
struct mtk_mbox_table {
	struct mtk_mbox_recv_table recv_table[32];
	struct mtk_mbox_send_table send_table[32];
	u32 recv_count;
	u32 send_count;
};

/**
 * Mbox is a dedicate hardware of a tinysys consists of:
 * 1) a share memory tightly coupled to the tinysys
 * 2) several IRQs
 *
 * Following are platform specific interface
 * @dev: vcp device
 * @name: identity of the device
 * @ipi_cb: the callback handler for synchronization layer
 * @ipi_priv: private data for synchronization layer
 * @pre_cb: the callback handler in the begin of mbox receiving ipi
 * @post_cb: the callback handler in the end of mbox receiving ipi
 * @prdata: private data for the callback use
 */
struct mtk_vcp_ipc {
	struct device *dev;
	const char *name;
	struct mtk_mbox_info *info_table;
	u32 count;
	mbox_ipi_cb_t ipi_cb;
	void *ipi_priv;
	mbox_rx_cb_t pre_cb;
	mbox_rx_cb_t post_cb;
	void *prdata;
	void *mbox_id;
	struct mtk_mbox_table *mbdev;
};

struct mtk_vcp_ipc *vcp_ipc_get(struct platform_device *pdev);
int vcp_ipi_device_register(struct mtk_ipi_device *ipidev, u32 ipi_chan_count,
			    struct mtk_vcp_ipc *vcp_ipc);
int vcp_ipi_send(struct mtk_ipi_device *ipidev, u32 ipi_id,
		 void *data, u32 len);
int vcp_ipi_send_compl(struct mtk_ipi_device *ipidev, u32 ipi_id,
		       void *data, u32 len, u32 timeout_ms);
int vcp_mbox_ipi_register(struct mtk_ipi_device *ipidev, int ipi_id,
			  mbox_pin_cb_t cb, void *prdata, void *msg);
int vcp_mbox_ipi_unregister(struct mtk_ipi_device *ipidev, int ipi_id);

#endif
