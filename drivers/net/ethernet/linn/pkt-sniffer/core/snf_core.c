/*
 * The Linn packet sniffer allows incoming or outgoing data packets
 * to be parsed, matched against a user-defined data pattern and
 * timestamped.
 *
 * Packet filtering is driven by a user-supplied command string
 * which consists of a series of interleaved command and data bytes.
 * ie. the command string has the following format:
 *  --------------------------------
 *  | CMD | DATA | CMD | DATA | ....
 *  --------------------------------
 * The supported commands and their function is documented in the
 * corresponding backend driver.
 * Data returned to the user for each matched packet include selected
 * data bytes from the packet and optionally a timestamp.
 *
 * This module is the packet sniffer core driver that handles
 * the interface between the H/W backend modules and user space:
 *
 * - Each backend sniffer channel is registered as a netdev, eg. Ethernet
 *   TX and RX are two different channels.
 *
 * - Access from user space is through AF_PACKET sockets bound to
 *   the netdev
 *
 * - User space supplies the command string by writing a packet to a socket.
 *   The packet will contain interleaved commands and data values as
 *   shown above.
 *
 * - Data from each packet match event are also returned through an AF_PACKET
 *   socket. Timestamps use the existing kernel timestamping framework,
 *   ie. they are returned to the user through a socket control message
 *   (ancillary data).
 *
 * Example usage:
 *    - Open a socket
 *         fd = socket(AF_PACKET, SOCK_RAW, htons(ETH_P_ALL));
 *    - Bind it to the netdev
 *         strcpy(ifr.ifr_name, "snfethrx0");
 *         ioctl(fd, SIOCGIFINDEX, &ifr);
 *         ll.sll_family = AF_PACKET;
 *         ll.sll_ifindex = ifr.ifr_ifindex;
 *         bind(fd, (struct sockaddr *) &ll, sizeof(ll));
 *    - Enable timestamping at the driver and socket level
 *         ioctl(fd, SIOCSHWTSTAMP, &ifr);
 *         opt = SOF_TIMESTAMPING_RX_HARDWARE | SOF_TIMESTAMPING_RAW_HARDWARE;
 *         setsockopt(fd, SOL_SOCKET, SO_TIMESTAMPING, &opt, sizeof(opt));
 *    - Configure a command string
 *         char buf[4] = {0x03, 0xAB, 0x4, 0x00};
 *         write(fd, buf, 4);
 *    - Wait for a packet match
 *         select(fd+1, &rfds, NULL, NULL, NULL);
 *    - Read data
 *         recvmsg(fd, &msg, 0);
 *    - Timestamp will be available through a control message
 *	   cmsg = CMSG_FIRSTHDR(&msg);
 *         if (cmsg->cmsg_type == SO_TIMESTAMPING)
 *		struct timespec *scmt = CMSG_DATA(cmsg);
 *
 * Copyright (C) 2015 Linn Products Ltd
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2
 * as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * Written by:
 * Stathis Voukelatos <stathis.voukelatos@linn.co.uk>
 */
#include <linux/module.h>
#include <linux/init.h>
#include <linux/string.h>
#include <linux/netdevice.h>
#include <linux/skbuff.h>
#include <linux/net_tstamp.h>
#include <linux/if_arp.h>
#include <linux/spinlock.h>
#include "snf_core.h"

struct snf_ndev_state {
	struct snf_chan *chan;
	bool rx_tstamp_enabled;
	spinlock_t lock;
};

static int hw_timestamp_set(struct net_device *dev, struct ifreq *ifr)
{
	struct snf_ndev_state *priv = netdev_priv(dev);
	struct hwtstamp_config tconf;

	if (copy_from_user(&tconf, ifr->ifr_data, sizeof(tconf)))
		return -EFAULT;

	/* No TX timestamping supported.
	 * This interface only receives packets from the sniffer backend
	 */
	if (tconf.tx_type != HWTSTAMP_TX_OFF)
		return -ERANGE;

	if (tconf.rx_filter != HWTSTAMP_FILTER_NONE) {
		/* If timestamping is not enabled in the command string then
		 * we cannot return any RX timestamps
		 */
		if (!priv->chan->ts_enabled(priv->chan))
			return -ERANGE;
		priv->rx_tstamp_enabled = true;
		tconf.rx_filter = HWTSTAMP_FILTER_ALL;
	} else {
		priv->rx_tstamp_enabled = false;
	}

	return copy_to_user(ifr->ifr_data, &tconf, sizeof(tconf)) ? -EFAULT : 0;
}

static int hw_timestamp_get(struct net_device *dev, struct ifreq *ifr)
{
	struct snf_ndev_state *priv = netdev_priv(dev);
	struct hwtstamp_config tconf;

	memset(&tconf, 0, sizeof(tconf));
	tconf.tx_type = HWTSTAMP_TX_OFF;
	/* We also need to check here that the current command string
	 * will cause timestamps to be generated
	 */
	tconf.rx_filter = (priv->rx_tstamp_enabled &&
			   priv->chan->ts_enabled(priv->chan)) ?
			   HWTSTAMP_FILTER_ALL : HWTSTAMP_FILTER_NONE;

	return copy_to_user(ifr->ifr_data, &tconf, sizeof(tconf)) ? -EFAULT : 0;
}

static int snf_init(struct net_device *dev)
{
	struct snf_ndev_state *priv = netdev_priv(dev);

	/* Two bytes per command string entry */
	dev->mtu = priv->chan->max_ptn_entries(priv->chan) * 2;
	return 0;
}

static int snf_open(struct net_device *dev)
{
	struct snf_ndev_state *priv = netdev_priv(dev);
	unsigned long flags;
	int ret;

	spin_lock_irqsave(&priv->lock, flags);
	ret = priv->chan->start(priv->chan);
	spin_unlock_irqrestore(&priv->lock, flags);
	return ret;
}

static int snf_stop(struct net_device *dev)
{
	struct snf_ndev_state *priv = netdev_priv(dev);
	unsigned long flags;
	int ret;

	spin_lock_irqsave(&priv->lock, flags);
	ret = priv->chan->stop(priv->chan);
	spin_unlock_irqrestore(&priv->lock, flags);
	return ret;
}

static int snf_ioctl(struct net_device *dev, struct ifreq *ifr, int cmd)
{
	switch (cmd) {
	case SIOCSHWTSTAMP:
		return hw_timestamp_set(dev, ifr);

	case SIOCGHWTSTAMP:
		return hw_timestamp_get(dev, ifr);

	default:
		return -EINVAL;
	}
}

static int snf_start_xmit(struct sk_buff *skb, struct net_device *dev)
{
	struct snf_ndev_state *priv = netdev_priv(dev);
	struct snf_chan *sch = priv->chan;
	unsigned long flags;
	int ret;

	/* When a packet is sent to the netdev it is assumed to
	 * contain a new command string. So apply it.
	 */
	spin_lock_irqsave(&priv->lock, flags);
	sch->stop(sch);
	ret = sch->set_pattern(sch, skb->data, skb->len / 2);
	sch->start(sch);
	spin_unlock_irqrestore(&priv->lock, flags);

	if (ret < 0) {
		dev->stats.tx_dropped++;
	} else {
		dev->stats.tx_packets++;
		dev->stats.tx_bytes += skb->len;
	}

	dev_kfree_skb(skb);
	return NETDEV_TX_OK;
}

static const struct net_device_ops snf_netdev_ops = {
	.ndo_init       = snf_init,
	.ndo_open       = snf_open,
	.ndo_stop       = snf_stop,
	.ndo_start_xmit	= snf_start_xmit,
	.ndo_do_ioctl   = snf_ioctl
};

static void snf_setup(struct net_device *dev)
{
	dev->netdev_ops   = &snf_netdev_ops;
	dev->tx_queue_len = 1;
	dev->flags        = IFF_NOARP;
	dev->type         = ARPHRD_NONE;
}

/* Initialise netdev for a sniffer channel */
int snf_channel_add(struct snf_chan *sch, const char *name)
{
	int ret;
	struct net_device *ndev;
	struct snf_ndev_state *priv;

	ndev = alloc_netdev(sizeof(*priv), name, snf_setup);
	if (!ndev)
		return -ENOMEM;

	priv = netdev_priv(ndev);
	priv->chan = sch;
	priv->rx_tstamp_enabled = false;
	spin_lock_init(&priv->lock);

	ret = register_netdev(ndev);
	if (ret < 0) {
		free_netdev(ndev);
		return ret;
	}

	sch->cstate = ndev;
	return 0;
}
EXPORT_SYMBOL(snf_channel_add);

/* Release netdev for a sniffer channel and free resources */
int snf_channel_remove(struct snf_chan *sch)
{
	struct net_device *ndev = (struct net_device *)sch->cstate;

	unregister_netdev(ndev);
	free_netdev(ndev);
	return 0;
}
EXPORT_SYMBOL(snf_channel_remove);

/* Send a packet to user space for a sniffer match event */
int snf_channel_notify_match(struct snf_chan *sch, struct snf_match_evt *mt)
{
	struct net_device *ndev = (struct net_device *)sch->cstate;
	struct snf_ndev_state *priv = netdev_priv(ndev);
	struct sk_buff *skb;
	struct skb_shared_hwtstamps *skts;

	skb = netdev_alloc_skb(ndev, mt->len);
	if (!skb) {
		ndev->stats.rx_dropped++;
		return -ENOMEM;
	}

	skb_put(skb, mt->len);
	skb_copy_to_linear_data(skb, mt->data, mt->len);
	if (mt->ts_valid && priv->rx_tstamp_enabled) {
		skts = skb_hwtstamps(skb);
		skts->hwtstamp = ns_to_ktime(mt->ts);
	}
	ndev->stats.rx_packets++;
	ndev->stats.rx_bytes += mt->len;
	netif_rx(skb);
	return 0;
}
EXPORT_SYMBOL(snf_channel_notify_match);

/* Suspend the interface */
int snf_channel_suspend(struct snf_chan *sch)
{
	struct net_device *ndev = (struct net_device *)sch->cstate;
	struct snf_ndev_state *priv = netdev_priv(ndev);
	unsigned long flags;
	int ret;

	if (!netif_running(ndev))
		return 0;

	spin_lock_irqsave(&priv->lock, flags);
	ret = sch->stop(sch);
	spin_unlock_irqrestore(&priv->lock, flags);
	netif_device_detach(ndev);
	return ret;
}
EXPORT_SYMBOL(snf_channel_suspend);

/* Resume the interface */
int snf_channel_resume(struct snf_chan *sch)
{
	struct net_device *ndev = (struct net_device *)sch->cstate;
	struct snf_ndev_state *priv = netdev_priv(ndev);
	unsigned long flags;
	int ret;

	if (!netif_running(ndev))
		return 0;

	netif_device_attach(ndev);
	spin_lock_irqsave(&priv->lock, flags);
	ret = sch->start(sch);
	spin_unlock_irqrestore(&priv->lock, flags);
	return ret;
}
EXPORT_SYMBOL(snf_channel_resume);

static int __init snf_core_init(void)
{
	return 0;
}

static void __exit snf_core_cleanup(void)
{
}

module_init(snf_core_init);
module_exit(snf_core_cleanup);

MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("Core packet sniffer driver");
MODULE_AUTHOR("Linn Products Ltd");

