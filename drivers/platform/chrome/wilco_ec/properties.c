// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright 2019 Google LLC
 */

#include <linux/string.h>
#include "properties.h"

struct ec_property_request {
	u8 op;
	u8 property_id[4];
	u8 length;
	u8 data[WILCO_EC_PROPERTY_MAX_SIZE];
} __packed;

struct ec_property_response {
	u8 reserved[2];
	u8 op;
	u8 property_id[4];
	u8 length;
	u8 data[WILCO_EC_PROPERTY_MAX_SIZE];
} __packed;

static inline void fill_request_property_id(struct ec_property_request *rq,
					    u32 property_id)
{
	rq->property_id[0] =  property_id        & 0xff;
	rq->property_id[1] = (property_id >> 8)  & 0xff;
	rq->property_id[2] = (property_id >> 16) & 0xff;
	rq->property_id[3] = (property_id >> 24) & 0xff;
}

static int send_property_msg(struct wilco_ec_device *ec,
			     struct ec_property_request *rq,
			     struct ec_property_response *rs)
{
	struct wilco_ec_message ec_msg;
	int ret;

	memset(&ec_msg, 0, sizeof(ec_msg));
	ec_msg.type = WILCO_EC_MSG_PROPERTY;
	ec_msg.request_data = rq;
	ec_msg.request_size = sizeof(*rq);
	ec_msg.response_data = rs;
	ec_msg.response_size = sizeof(*rs);
	ret = wilco_ec_mailbox(ec, &ec_msg);
	if (ret < 0)
		return ret;

	if (rs->op != rq->op)
		return -EBADMSG;
	if (memcmp(rq->property_id, rs->property_id, sizeof(rs->property_id)))
		return -EBADMSG;
	if (rs->length > sizeof(rs->data))
		return -EMSGSIZE;

	return 0;
}

int wilco_ec_get_property(struct wilco_ec_device *ec,
			  struct ec_property_get_msg *prop_msg)
{
	struct ec_property_request rq;
	struct ec_property_response rs;
	int ret;

	memset(&rq, 0, sizeof(rq));
	rq.op = OP_GET;
	fill_request_property_id(&rq, prop_msg->property_id);

	ret = send_property_msg(ec, &rq, &rs);
	if (ret < 0)
		return ret;

	prop_msg->length = rs.length;
	memcpy(prop_msg->data, rs.data, rs.length);

	return 0;
}

int wilco_ec_set_property(struct wilco_ec_device *ec,
			  struct ec_property_set_msg *prop_msg)
{
	struct ec_property_request rq;
	struct ec_property_response rs;
	int ret;

	memset(&rq, 0, sizeof(rq));
	rq.op = prop_msg->op;
	fill_request_property_id(&rq, prop_msg->property_id);
	rq.length = prop_msg->length;
	memcpy(rq.data, prop_msg->data, prop_msg->length);

	ret = send_property_msg(ec, &rq, &rs);
	if (ret < 0)
		return ret;

	if (rs.length != prop_msg->length)
		return -EBADMSG;

	return 0;
}

int wilco_ec_get_byte_property(struct wilco_ec_device *ec, u32 property_id,
			       u8 *val)
{
	struct ec_property_get_msg msg;
	int ret;

	msg.property_id = property_id;
	ret = wilco_ec_get_property(ec, &msg);
	if (ret)
		return ret;

	if (msg.length != 1)
		return -EBADMSG;

	*val = msg.data[0];

	return 0;
}

int wilco_ec_set_byte_property(struct wilco_ec_device *ec, u32 property_id,
			       u8 val)
{
	struct ec_property_set_msg msg;

	msg.property_id = property_id;
	msg.op = OP_SET;
	msg.data[0] = val;
	msg.length = 1;

	return wilco_ec_set_property(ec, &msg);
}
