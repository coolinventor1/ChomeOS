/*
 * Packet sniffer core driver: generic netlink interface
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
#include <linux/version.h>
#include <net/netlink.h>
#include <net/genetlink.h>
#include <linux/slab.h>
#include <linux/module.h>
#include <linux/pkt_sniffer.h>
#include "snf_core.h"
#include "nl.h"

/* Netlink API data for a sniffer channel */
struct snf_netlink {
	/* genl family */
	struct genl_family           fml;
	/* genl operations */
	struct genl_ops             *ops;
	/* genl mcast group, where sniffer match
	 * events will be sent
	 */
	struct genl_multicast_group  grp;
};

/* Attribute policies */
static struct nla_policy snf_policy[SNF_ATTR_MAX + 1] = {
	[SNF_ATTR_PATTERN] = { .type = NLA_NESTED },
};

static struct nla_policy snf_ptn_policy[SNF_ATTR_PTN_MAX + 1] = {
	[SNF_ATTR_PTN_ENTRY] = { .type = NLA_U16 },
};

/* Generic Netlink family template definition */
static int pre_doit_func(const struct genl_ops *ops,
			 struct sk_buff *skb,
			 struct genl_info *info);

static void post_doit_func(const struct genl_ops *ops,
			   struct sk_buff *skb,
			   struct genl_info *info);

static struct genl_family snf_family_tmpl = {
	.id = GENL_ID_GENERATE,
	.hdrsize = 0,
	.version = SNF_GNL_VERSION,
	.maxattr = SNF_ATTR_MAX,
	.pre_doit = pre_doit_func,
	.post_doit = post_doit_func
};

static int send_reply_uint32(
			struct genl_info *info,
			int cmd,
			int attr,
			u32 val);

/* Generic Netlink operations template definition */

static int do_it_start(struct sk_buff *skb, struct genl_info *info);
static int do_it_stop(struct sk_buff *skb, struct genl_info *info);
static int do_it_set_pattern(struct sk_buff *skb, struct genl_info *info);
static int do_it_num_rec_avail(struct sk_buff *skb, struct genl_info *info);
static int do_it_ptn_max_cmds(struct sk_buff *skb, struct genl_info *info);
static int do_it_max_match_bytes(struct sk_buff *skb, struct genl_info *info);

#define SNF_GENL_OP(_cmd, _func)	 \
	{				 \
		.cmd	= _cmd,          \
		.policy = snf_policy,    \
		.doit   = _func,         \
		.dumpit = NULL,          \
		.flags  = 0,             \
		.internal_flags = 0      \
	}

#define SNF_CHAN_OPS							   \
	{								   \
		SNF_GENL_OP(SNF_CMD_START,         do_it_start),	   \
		SNF_GENL_OP(SNF_CMD_STOP,          do_it_stop),		   \
		SNF_GENL_OP(SNF_CMD_SETPATTERN,    do_it_set_pattern),     \
		SNF_GENL_OP(SNF_CMD_NUMRECAVAIL,   do_it_num_rec_avail),   \
		SNF_GENL_OP(SNF_CMD_PTNMAXCMDS,    do_it_ptn_max_cmds),    \
		SNF_GENL_OP(SNF_CMD_MAXMATCHBYTES, do_it_max_match_bytes)  \
	}

static struct genl_ops snf_ops_tmpl[] = SNF_CHAN_OPS;

#define NUM_GENL_OPS ARRAY_SIZE(snf_ops_tmpl)

/* Multicast a netlink event containing data from a sniffer match event.
 * Data are included in the netlink message as a nested attribute
 * containing the timestamp (optional) and matching packet bytes
*/
int snf_channel_notify_match(struct snf_chan *dev, struct snf_match_evt *mt)
{
	int i, ret = 0;
	struct sk_buff *msg = NULL;
	void *msg_hdr, *nest_hdr;
	struct snf_netlink *nl = (struct snf_netlink *)dev->cstate;

	if (!nl) {
		ret = -EINVAL;
		goto fail;
	}

	msg = genlmsg_new(NLMSG_GOODSIZE, GFP_ATOMIC);
	if (!msg) {
		ret = -ENOMEM;
		goto fail;
	}

	msg_hdr = genlmsg_put(msg,
			      0,
			      0,
			      &nl->fml,
			      0,
			      SNF_CMD_MATCHEVENT);
	if (!msg_hdr) {
		ret = -EMSGSIZE;
		goto fail;
	}

	/* Add the nested attribute with the data */
	if ((mt->ts_valid) || (mt->len > 0)) {
		nest_hdr = nla_nest_start(msg, SNF_ATTR_MATCHEVENT);
		if (!nest_hdr) {
			ret = -EMSGSIZE;
			goto fail;
		}
		if (mt->ts_valid) {
			ret = nla_put_u64(msg, SNF_ATTR_MATCH_TS, mt->ts);
			if (ret < 0)
				goto fail;
		}
		for (i = 0; i < mt->len; i++) {
			ret = nla_put_u8(msg,
					 SNF_ATTR_MATCH_PKTBYTE,
					 mt->data[i]);
			if (ret < 0)
				goto fail;
		}
		nla_nest_end(msg, nest_hdr);
	}

	ret = genlmsg_end(msg, msg_hdr);
	if (ret < 0)
		goto fail;
	ret = genlmsg_multicast(&nl->fml, msg, 0, 0, GFP_ATOMIC);

	/* The ESRCH code is returned when there is no socket listening on the
	 * multicast group, so we do not really treat is as an error
	 */
	if (ret == -ESRCH)
		ret = 0;
	return ret;

fail:
	if (msg)
		nlmsg_free(msg);
	return ret;
}
EXPORT_SYMBOL(snf_channel_notify_match);

/* Initialise the generic netlink API for a sniffer channel
 * Registers family, ops and multicast group for events
 */
int snf_netlink_init(int id, struct snf_chan *dev, const char *name)
{
	int i, ret;
	struct snf_netlink *nl = NULL;

	nl = kmalloc(sizeof(*nl), GFP_KERNEL);
	if (!nl) {
		ret = -ENOMEM;
		goto fail1;
	}

	nl->fml = snf_family_tmpl;

	/* Set the family name */
	strncpy(nl->fml.name, name, GENL_NAMSIZ-1);

	/* Allocate ops array and copy template data */
	nl->ops = kmalloc(sizeof(snf_ops_tmpl), GFP_KERNEL);
	if (!nl->ops) {
		ret = -ENOMEM;
		goto fail2;
	}
	memcpy(nl->ops, snf_ops_tmpl, sizeof(snf_ops_tmpl));

	/* In the internal_flags field we store the id
	 * of the device the ops belong to
	 */
	for (i = 0; i < NUM_GENL_OPS; i++)
		nl->ops[i].internal_flags = id;

	snprintf(nl->grp.name, GENL_NAMSIZ-1, SNF_EVENT_GRP);

	ret = _genl_register_family_with_ops_grps(
						&nl->fml,
						nl->ops,
						NUM_GENL_OPS,
						&nl->grp,
						1);
	if (ret < 0) {
		pr_err("%s: failed to register family %s (%d)\n",
		       KBUILD_MODNAME, name, ret);
		goto fail3;
	}

	pr_info("%s: registered genl family for channel %d: %s\n",
		KBUILD_MODNAME, id, name);
	dev->cstate = nl;

	return 0;

fail3:
	kfree(nl->ops);
fail2:
	kfree(nl);
fail1:
	return ret;
}

/* Shuts down the netlink API for a sniffer channel
 * and frees resources
 */
void snf_netlink_release(struct snf_chan *dev)
{
	struct snf_netlink *nl = (struct snf_netlink *)dev->cstate;
	/* Unregister family and free ops
	 * NOTE: this will also unregister the ops and the mcast group
	 */
	genl_unregister_family(&nl->fml);
	pr_info("%s: unregistered genl family: %s\n",
		KBUILD_MODNAME, nl->fml.name);

	kfree(nl->ops);
	kfree(nl);
	dev->cstate = NULL;
}

/* pre_doit function that retrieves a pointer to the sniffer channel device
 * from the instance and channel number stored in the ops internal_flag field
 */
static int pre_doit_func(const struct genl_ops *ops,
			 struct sk_buff *skb,
			 struct genl_info *info)
{
	info->user_ptr[0] = snf_channel_get(ops->internal_flags);
	return info->user_ptr[0] ? 0 : -ENODEV;
}

/* post_doit function that releases a sniffer channel device */
static void post_doit_func(const struct genl_ops *ops,
			   struct sk_buff *skb,
			   struct genl_info *info)
{
	snf_channel_put(ops->internal_flags);
}

/* doit command handlers */

/* Start the sniffer channel */
static int do_it_start(struct sk_buff *skb, struct genl_info *info)
{
	struct snf_chan *dev = (struct snf_chan *)info->user_ptr[0];

	return dev->start(dev);
}

/* Stop the sniffer channel */
static int do_it_stop(struct sk_buff *skb, struct genl_info *info)
{
	int ret;
	struct snf_match_evt mt;
	struct snf_chan *dev = (struct snf_chan *)info->user_ptr[0];

	ret = dev->stop(dev);
	if (ret < 0)
		return ret;

	/* Multicast an empty match event to notify any user-space
	 * listeners that the sniffer is stopping
	 */
	memset(&mt, 0, sizeof(mt));
	return snf_channel_notify_match(dev, &mt);
}

/* Set the command pattern. The string is received in a nested
 * attribute containing a sequence of 16-bit valued.
 * Each value consists of a command (8 bits) and data (8 bits)
*/
static int do_it_set_pattern(struct sk_buff *skb, struct genl_info *info)
{
	int ret = 0;
	int rem, count;
	struct nlattr *nla;
	u16 entry;
	u8 *buf = NULL;
	struct snf_chan *dev = (struct snf_chan *)info->user_ptr[0];
	int max_entries = dev->max_ptn_entries(dev);

	if (!info->attrs[SNF_ATTR_PATTERN]) {
		ret = -EINVAL;
		goto fail;
	}

	ret = nla_validate_nested(info->attrs[SNF_ATTR_PATTERN],
				  SNF_ATTR_PTN_ENTRY, snf_ptn_policy);
	if (ret < 0)
		goto fail;

	buf = kmalloc(max_entries*2, GFP_KERNEL);
	if (!buf) {
		ret = -ENOMEM;
		goto fail;
	}

	/* Iterate over the contents of the nested attribute
	 * and extract into the buffer
	 */
	count = 0;
	nla_for_each_nested(nla, info->attrs[SNF_ATTR_PATTERN], rem) {
		if (count >= max_entries) {
			ret = -EINVAL;
			goto fail;
		}
		entry = nla_get_u16(nla);
		buf[2*count] = PTNENTRY_CMD(entry);
		buf[2*count + 1] = PTNENTRY_DATA(entry);
		count++;
	}

	ret = dev->set_pattern(dev, buf, count);

fail:
	kfree(buf);
	return ret;
}

/* Number of pending match events */
static int do_it_num_rec_avail(struct sk_buff *skb, struct genl_info *info)
{
	struct snf_chan *dev = (struct snf_chan *)info->user_ptr[0];

	return send_reply_uint32(
			info,
			SNF_CMD_NUMRECAVAIL,
			SNF_ATTR_NUMRECAVAIL,
			dev->num_recs_avail(dev));
}

/* Max number of commands that are supported in the command pattern */
static int do_it_ptn_max_cmds(struct sk_buff *skb, struct genl_info *info)
{
	struct snf_chan *dev = (struct snf_chan *)info->user_ptr[0];

	return send_reply_uint32(
			info,
			SNF_CMD_PTNMAXCMDS,
			SNF_ATTR_PTNMAXCMDS,
			dev->max_ptn_entries(dev));
}

/* Max bytes that can be returned by a packet match event */
static int do_it_max_match_bytes(struct sk_buff *skb, struct genl_info *info)
{
	struct snf_chan *dev = (struct snf_chan *)info->user_ptr[0];

	return send_reply_uint32(
			info,
			SNF_CMD_MAXMATCHBYTES,
			SNF_ATTR_MAXMATCHBYTES,
			dev->max_match_bytes(dev));
}

/* Helper function for sending a reply containing a single u32 attribute */
static int send_reply_uint32(struct genl_info *info, int cmd, int attr, u32 val)
{
	void *hdr;
	int ret = 0;
	struct sk_buff *msg;
	struct snf_chan *dev = (struct snf_chan *)info->user_ptr[0];
	struct snf_netlink *nl = (struct snf_netlink *)dev->cstate;

	msg = genlmsg_new(NLMSG_GOODSIZE, GFP_KERNEL);
	if (!msg) {
		ret = -ENOMEM;
		goto fail;
	}

	hdr = genlmsg_put_reply(msg, info, &nl->fml, 0, cmd);
	if (!hdr) {
		ret = -EMSGSIZE;
		goto fail;
	}
	ret = nla_put_u32(msg, attr, val);
	if (ret < 0)
		goto fail;
	ret = genlmsg_end(msg, hdr);
	if (ret < 0)
		goto fail;

	return genlmsg_reply(msg, info);

fail:
	if (msg)
		nlmsg_free(msg);
	return ret;
}

