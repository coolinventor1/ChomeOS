// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright 2022 Google LLC.
 */
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/interrupt.h>
#include <linux/delay.h>

#include "chv3-dp.h"

#define MODULE_NAME	"chv3-dp"

#define DPRX_RX_CONTROL   0x000
#define DPRX_RX_STATUS    0x001
#define DPRX0_VBID        0x02f
#define DPRX_MST_CONTROL1 0x0a0
#define DPRX_MST_STATUS1  0x0a1
#define DPRX_MST_VCPTAB0  0x0a2
#define DPRX_AUX_CONTROL  0x100
#define DPRX_AUX_STATUS   0x101
#define DPRX_AUX_COMMAND  0x102
#define DPRX_AUX_BYTE0    0x103
#define DPRX_AUX_BYTE1    0x104
#define DPRX_AUX_BYTE2    0x105
#define DPRX_AUX_BYTE3    0x106
#define DPRX_AUX_HPD      0x119

#define AUX_ACK 0x0
#define AUX_I2C_NACK 0x4

struct msg_transaction {
	u8 buf[256];
	int len;
	int written;
	u8 rad[8];
	int link_count_total;
};

struct dpcd_mem {
	u8 caps[0x10];        /* 00000 - 0000f */
	u8 mstm_cap;          /* 00021         */
	u8 guid[0x10];        /* 00030 - 0003f */
	u8 link_conf[0x3];    /* 00100 - 00102 */
	u8 mstm_ctrl;         /* 00111         */
	u8 vc_alloc[0x3];     /* 001c0 - 001c2 */
	u8 sink_count;        /* 00200         */
	u8 irq_vector;        /* 00201         */
	u8 lane_align_status; /* 00204         */
	u8 vc_table_status;   /* 0x2c0         */
	u8 vc_table[0x40];    /* 002c1 - 002ff */
	u8 sink_spec[0xc];    /* 00400 - 0040b */
	u8 down_req[0x30];    /* 01000 - 01030 */
	u8 down_rep[0x30];    /* 01400 - 01430 */
};

struct edid {
	u8 *data;
	int blocks;
	int offset;
	int segment;
};

struct chv3_dp {
	struct device *dev;
	void __iomem *iobase;
	void __iomem *iobase_irq;

	/* edid */
	struct edid edid[4];

	/* dpcd */
	struct dpcd_mem dpcd;

	/* msg transaction */
	struct msg_transaction mt_req[2];
	struct msg_transaction mt_rep[2];
	bool mt_seq_no;

	/* vc payload */
	int total_pbn;
	int sum_pbn;
	int pbn[4];
};

static void dp_wr(struct chv3_dp *dp, int addr, u32 val)
{
	writel(val, dp->iobase + (addr * 4));
}

static u32 dp_rd(struct chv3_dp *dp, int addr)
{
	return readl(dp->iobase + (addr * 4));
}

static void dp_set_irq(struct chv3_dp *dp, int state)
{
	u32 reg;

	reg = dp_rd(dp, DPRX_AUX_CONTROL);
	reg &= ~0x100;
	if (state)
		reg |= 0x100;
	dp_wr(dp, DPRX_AUX_CONTROL, reg);
}

static void dp_set_hpd(struct chv3_dp *dp, int state)
{
	u32 reg;

	reg = dp_rd(dp, DPRX_AUX_HPD);
	reg &= ~0x800;
	if (state)
		reg |= 0x800;
	dp_wr(dp, DPRX_AUX_HPD, reg);
}

static void dp_pulse_hpd(struct chv3_dp *dp)
{
	u32 reg;

	reg = dp_rd(dp, DPRX_AUX_HPD);
	reg |= 0x1000;
	dp_wr(dp, DPRX_AUX_HPD, reg);
}






static int edid_read(struct edid *edid, u8 addr, u8 *buf, int len)
{
	int offset;

	if (addr == 0x50) {
		offset = edid->offset + edid->segment * 256;
		if (len + offset > edid->blocks * 128)
			return -1;
		memcpy(buf, edid->data + offset, len);
		edid->offset += len;
	} else if (addr == 0x30) {
		if (len == 1)
			buf[0] = edid->segment;
		else if (len > 1)
			return -1;
	}

	return 0;
}

static int edid_write(struct edid *edid, u8 addr, u8 *buf, int len)
{
	if (addr == 0x50) {
		if (len == 1)
			edid->offset = buf[0];
		else if (len > 1)
			return -1;
	} else if (addr == 0x30) {
		if (len == 1)
			edid->segment = buf[0];
		else if (len > 1)
			return -1;
	} else {
		return -1;
	}

	return 0;
}






static void update_vc_payload_table(struct chv3_dp *dp, bool force)
{
	u8 id_map[64];
	int cnt = 0;
	int i, j;
	u32 reg;

	memset(id_map, 0, 64);

	for (i = 1; i < 64; i++) {
		if (dp->dpcd.vc_table[i] && !id_map[dp->dpcd.vc_table[i]]) {
			cnt = (cnt + 1) & 0xf;
			id_map[dp->dpcd.vc_table[i]] = cnt;
		}
	}

	for (i = 0; i < 8; i++) {
		reg = 0;
		for (j = 0; j < 8; j++)
			reg |= id_map[dp->dpcd.vc_table[i*8+j]] << (j * 4);
		dp_wr(dp, DPRX_MST_VCPTAB0 + i, reg);
	}
	reg = dp_rd(dp, DPRX_MST_CONTROL1);
	reg &= ~0xffff0;
	if (force) {
		reg |= 0xffff0;
		reg |= 1 << 31;
	} else {
		reg |= 0x43210;
		reg |= 1 << 30;
	}
	dp_wr(dp, DPRX_MST_CONTROL1, reg);

	dp->dpcd.vc_table_status |= 0x1;
}

static void clear_vc_payload_table(struct chv3_dp *dp)
{
	memset(dp->dpcd.vc_table, 0, 64);
	update_vc_payload_table(dp, true);
}

static void allocate_vc_payload(struct chv3_dp *dp, int start, int count, u8 id)
{
	if (count > 64 - start)
		count = 64 - start;

	memset(dp->dpcd.vc_table + start, id, count);
	update_vc_payload_table(dp, false);
}

static void deallocate_vc_payload(struct chv3_dp *dp, int start, u8 id)
{
	int i;
	int to = start;

	for (i = start; i < 64; i++) {
		if (dp->dpcd.vc_table[i] == id)
			dp->dpcd.vc_table[i] = 0;
		else
			dp->dpcd.vc_table[to++] = dp->dpcd.vc_table[i];
	}
	update_vc_payload_table(dp, false);
}

static void handle_payload_allocate(struct chv3_dp *dp)
{
	u8 id = dp->dpcd.vc_alloc[0x0];
	u8 start = dp->dpcd.vc_alloc[0x1];
	u8 count = dp->dpcd.vc_alloc[0x2];

	if (id == 0 && start == 0 && count == 0x3f)
		clear_vc_payload_table(dp);
	else if (count == 0)
		deallocate_vc_payload(dp, start, id);
	else
		allocate_vc_payload(dp, start, count, id);
}




static void execute_link_address(struct chv3_dp *dp,
				 struct msg_transaction *req,
				 struct msg_transaction *rep)
{
	rep->buf[0] = 0x01;
	memcpy(rep->buf + 1, dp->dpcd.guid, 16);
	rep->buf[17] = 3;    /* 3 ports */
	/* port 0 */
	rep->buf[18] = 0x90; /* input, source device, port 0 */
	rep->buf[19] = 0x40; /* no msg, connected */
	/* port 1 */
	rep->buf[20] = 0x31; /* output, sink device, port 1 */
	rep->buf[21] = 0x40; /* no msg, connected */
	rep->buf[22] = 0x12; /* DPCD 1.2 */
	memset(rep->buf + 23, 0, 16); /* GUID */
	rep->buf[39] = 0x11; /* 1 SDP stream, 1 SDP stream sink */
	/* port 2 */
	rep->buf[40] = 0x32; /* output, sink device, port 2 */
	rep->buf[41] = 0x40; /* no msg, connected */
	rep->buf[42] = 0x12; /* DPCD 1.2 */
	memset(rep->buf + 43, 0, 16); /* GUID */
	rep->buf[59] = 0x11; /* 1 SDP stream, 1 SDP stream sink */
	rep->len = 60;
}

static void execute_enum_path_resources(struct chv3_dp *dp,
					struct msg_transaction *req,
					struct msg_transaction *rep)
{
	u8 port;

	port = req->buf[1] >> 4;

	rep->buf[0] = 0x10;
	rep->buf[1] = port << 4;
	rep->buf[2] = dp->total_pbn >> 8;
	rep->buf[3] = dp->total_pbn & 0xff;
	rep->buf[4] = (dp->total_pbn - dp->sum_pbn) >> 8;
	rep->buf[5] = (dp->total_pbn - dp->sum_pbn) & 0xff;
	rep->len = 6;
}

static void execute_allocate_payload(struct chv3_dp *dp,
				     struct msg_transaction *req,
				     struct msg_transaction *rep)
{
	u8 port;
	u8 id;
	u16 pbn;

	port = req->buf[1] >> 4;
	id = req->buf[2] & 0x7f;
	pbn = req->buf[3] << 8 | req->buf[4];

	rep->buf[0] = 0x11;
	rep->buf[1] = port << 4;
	rep->buf[2] = id;
	rep->buf[3] = pbn >> 8;
	rep->buf[4] = pbn & 0xff;
	rep->len = 5;
}

static void execute_clear_payload_id_table(struct chv3_dp *dp,
					   struct msg_transaction *req,
					   struct msg_transaction *rep)
{
	clear_vc_payload_table(dp);

	rep->buf[0] = 0x14;
	rep->len = 1;
}

static void execute_remote_i2c_read(struct chv3_dp *dp,
				    struct msg_transaction *req,
				    struct msg_transaction *rep)
{
	u8 *req_buf = req->buf;
	u8 port;
	int num_write_transactions;
	u8 addr;
	int len;
	int i;

	port = req_buf[1] >> 4;
	num_write_transactions = req_buf[1] & 0x3;
	req_buf += 2;
	for (i = 0; i < num_write_transactions; i++) {
		addr = req_buf[0] & 0x7f;
		len = req_buf[1];
		edid_write(&dp->edid[port], addr, req_buf + 2, len);
		req_buf += len + 3;
	}
	addr = req_buf[0] & 0x7f;
	len = req_buf[1];

	rep->buf[0] = 0x22;
	rep->buf[1] = port;
	rep->buf[2] = len;
	edid_read(&dp->edid[port], addr, rep->buf + 3, len);
	rep->len = len + 3;
}

static void execute_power_up_phy(struct chv3_dp *dp,
				 struct msg_transaction *req,
				 struct msg_transaction *rep)
{
	u8 port;

	port = req->buf[1] >> 4;

	rep->buf[0] = 0x24;
	rep->buf[1] = port << 4;
	rep->len = 2;
}

static void execute_msg_transaction(struct chv3_dp *dp,
				    struct msg_transaction *req,
				    struct msg_transaction *rep)
{
	switch (req->buf[0] & 0x7f) {
	case 0x01:
		execute_link_address(dp, req, rep);
		break;
	case 0x10:
		execute_enum_path_resources(dp, req, rep);
		break;
	case 0x11:
		execute_allocate_payload(dp, req, rep);
		break;
	case 0x14:
		execute_clear_payload_id_table(dp, req, rep);
		break;
	case 0x22:
		execute_remote_i2c_read(dp, req, rep);
		break;
	case 0x24:
		execute_power_up_phy(dp, req, rep);
		break;
	default:
		rep->len = 0;
	}
}





static u8 get_hdr_crc4(const uint8_t *data, size_t num_nibbles)
{
	u8 bitmask = 0x80;
	u8 bitshift = 7;
	u8 array_index = 0;
	int number_of_bits = num_nibbles * 4;
	u8 remainder = 0;

	while (number_of_bits != 0) {
		number_of_bits--;
		remainder <<= 1;
		remainder |= (data[array_index] & bitmask) >> bitshift;
		bitmask >>= 1;
		bitshift--;
		if (bitmask == 0) {
			bitmask = 0x80;
			bitshift = 7;
			array_index++;
		}
		if ((remainder & 0x10) == 0x10)
			remainder ^= 0x13;
	}

	number_of_bits = 4;
	while (number_of_bits != 0) {
		number_of_bits--;
		remainder <<= 1;
		if ((remainder & 0x10) != 0)
			remainder ^= 0x13;
	}

	return remainder;
}

static u8 get_body_crc4(const uint8_t *data, u8 number_of_bytes)
{
	u8 bitmask = 0x80;
	u8 bitshift = 7;
	u8 array_index = 0;
	int number_of_bits = number_of_bytes * 8;
	u16 remainder = 0;

	while (number_of_bits != 0) {
		number_of_bits--;
		remainder <<= 1;
		remainder |= (data[array_index] & bitmask) >> bitshift;
		bitmask >>= 1;
		bitshift--;
		if (bitmask == 0) {
			bitmask = 0x80;
			bitshift = 7;
			array_index++;
		}
		if ((remainder & 0x100) == 0x100)
			remainder ^= 0xd5;
	}

	number_of_bits = 8;
	while (number_of_bits != 0) {
		number_of_bits--;
		remainder <<= 1;
		if ((remainder & 0x100) != 0)
			remainder ^= 0xd5;
	}

	return remainder & 0xff;
}


static void write_sideband_msg(struct chv3_dp *dp)
{
	u8 *buf = dp->dpcd.down_rep;
	int rad_len;
	int hdr_len;
	int body_len;
	bool start;
	bool end;
	u8 hdr_crc4;
	u8 body_crc4;
	struct msg_transaction *rep;

	rep = &dp->mt_rep[dp->mt_seq_no];
	if (rep->len == 0) {
		dp->mt_seq_no ^= 1;
		rep = &dp->mt_rep[dp->mt_seq_no];
		if (rep->len == 0)
			return;
	}

	rad_len = rep->link_count_total / 2;
	hdr_len = rad_len + 3;
	body_len = min(rep->len - rep->written + 1, 48 - hdr_len);

	start = (rep->written == 0);
	end   = (rep->written + body_len - 1 == rep->len);

	buf[0] = rep->link_count_total << 4 | ((rep->link_count_total - 1) & 0xf);
	memcpy(buf + 1, rep->rad, rad_len);
	buf[rad_len + 1] = body_len;
	buf[rad_len + 2] = start << 7 | end << 6 | dp->mt_seq_no << 4;
	hdr_crc4 = get_hdr_crc4(buf, hdr_len * 2 - 1);
	buf[rad_len + 2] |= hdr_crc4;
	memcpy(buf + hdr_len, rep->buf + rep->written, body_len - 1);
	body_crc4 = get_body_crc4(buf + hdr_len, body_len - 1);
	buf[hdr_len + body_len - 1] = body_crc4;

	rep->written += body_len - 1;
	dp->dpcd.irq_vector |= 1 << 4;
	dp_pulse_hpd(dp);

	if (end) {
		rep->len = 0;
		rep->written = 0;
		dp->mt_seq_no ^= 1;
	}
}

static void handle_sideband_msg_data(struct chv3_dp *dp, u8 *buf, int len)
{
	int link_count_total;
	int rad_len;
	int hdr_len;
	int body_len;
	bool start;
	bool end;
	int seq_no;
	struct msg_transaction *req;
	struct msg_transaction *rep;

	link_count_total = buf[0] >> 4;
	rad_len = link_count_total / 2;
	hdr_len = rad_len + 3;
	body_len = buf[rad_len + 1] & 0x3f;
	if (hdr_len + body_len > len)
		return;

	start  = (buf[rad_len + 2] >> 7) & 1;
	end    = (buf[rad_len + 2] >> 6) & 1;
	seq_no = (buf[rad_len + 2] >> 4) & 1;

	req = &dp->mt_req[seq_no];
	rep = &dp->mt_rep[seq_no];

	/* TODO: check header and body crc */

	if (start)
		req->len = 0;

	/* TODO: check req->len */
	memcpy(req->buf + req->len, buf + hdr_len, body_len - 1);
	req->len += body_len - 1;

	if (end) {
		execute_msg_transaction(dp, req, rep);
		rep->written = 0;
		memcpy(rep->rad, buf + 1, rad_len);
		rep->link_count_total = link_count_total;
		if (!(dp->dpcd.irq_vector & (1 << 4))) {
			dp->mt_seq_no = seq_no;
			write_sideband_msg(dp);
		}
	}
}







static void dpcd_init(struct dpcd_mem *dpcd)
{
	memset(dpcd, 0, sizeof(struct dpcd_mem));

	dpcd->caps[0x0] = 0x12, // DPCD 1.2
	dpcd->caps[0x1] = 0x14, // 5.4Gbps
	dpcd->caps[0x2] = 0xc4, // 4 lanes, enhanced framing, TPS3
	dpcd->caps[0x3] = 0x01, // down-spread
	dpcd->caps[0x4] = 0x00, // 1 reciever port
	dpcd->caps[0x5] = 0x00, // no downstream ports
	dpcd->caps[0x6] = 0x01, // 8b/10b support
	dpcd->caps[0x7] = 0x80, // no downstream ports, OUI present
	dpcd->caps[0x8] = 0x02, // has local EDID
	dpcd->caps[0x9] = 0x00, // buffer size?
	dpcd->caps[0xa] = 0x06,
	dpcd->caps[0xb] = 0x00,
	dpcd->caps[0xc] = 0x00, // no physical i2c bus
	dpcd->caps[0xd] = 0x00, // reserved for eDP
	dpcd->caps[0xe] = 0x00, // no extended receiver capability present
	dpcd->caps[0xf] = 0x00, // no legacy adaptor caps

	dpcd->mstm_cap = 0x01;
	dpcd->sink_count = 0x02;

	dpcd->sink_spec[0x0] = 0x12;
	dpcd->sink_spec[0x1] = 0x34;
	dpcd->sink_spec[0x2] = 0x56;
	dpcd->sink_spec[0x3] = 'c';
	dpcd->sink_spec[0x4] = 'h';
	dpcd->sink_spec[0x5] = 'a';
	dpcd->sink_spec[0x6] = 'm';
	dpcd->sink_spec[0x7] = 'e';
	dpcd->sink_spec[0x8] = 'l';
	dpcd->sink_spec[0x9] = 0x30;
	dpcd->sink_spec[0xa] = 0x00;
	dpcd->sink_spec[0xb] = 0x00;
};

/* 100h */
static void dpcd_write_link_bw_set(struct chv3_dp *dp, u8 val)
{
	u32 reg;

	dp->dpcd.link_conf[0x0] = val;

	reg = dp_rd(dp, DPRX_RX_CONTROL);
	reg &= ~0xff0000;
	reg |= val << 16;
	reg |= 1 << 13;
	dp_wr(dp, DPRX_RX_CONTROL, reg);
}

/* 101h */
static void dpcd_write_lane_count_set(struct chv3_dp *dp, u8 val)
{
	u32 reg;

	val &= 0x1f;
	dp->dpcd.link_conf[0x1] = val;

	reg = dp_rd(dp, DPRX_RX_CONTROL);
	reg &= ~0x1f;
	reg |= val;
	dp_wr(dp, DPRX_RX_CONTROL, reg);
}

/* 102h */
static void dpcd_write_training_pattern_set(struct chv3_dp *dp, u8 val)
{
	u32 reg;

	val &= 0x23;
	dp->dpcd.link_conf[0x2] = val;

	reg = dp_rd(dp, DPRX_RX_CONTROL);
	reg &= ~0x780;
	reg |= (val & 0x20) << 7;
	reg |= (val & 0x3) << 8;
	dp_wr(dp, DPRX_RX_CONTROL, reg);
}

/* 111h */
static void dpcd_write_mstm_ctrl(struct chv3_dp *dp, u8 *src, u32 offset, u32 count)
{
	u32 reg;
	u8 val = *src;

	val &= 0x1;
	dp->dpcd.mstm_ctrl = val;

	reg = dp_rd(dp, DPRX_MST_CONTROL1);
	reg &= ~0x1;
	reg |= val;
	dp_wr(dp, DPRX_MST_CONTROL1, reg);
}

/* 1c0h */
static void dpcd_write_payload_allocate_set(struct chv3_dp *dp, u8 val)
{
	dp->dpcd.vc_alloc[0x0] = val & 0x7f;
}

/* 1c1h */
static void dpcd_write_payload_allocate_start_time_slot(struct chv3_dp *dp, u8 val)
{
	dp->dpcd.vc_alloc[0x1] = val & 0x3f;
}

/* 1c2h */
static void dpcd_write_payload_allocate_time_slot_count(struct chv3_dp *dp, u8 val)
{
	dp->dpcd.vc_alloc[0x2] = val & 0x3f;
	handle_payload_allocate(dp);
}

/* 201h */
static void dpcd_write_device_service_irq_vector(struct chv3_dp *dp, u8 val)
{
	dp->dpcd.irq_vector &= ~val;
	write_sideband_msg(dp);
}

/* 202h */
static u8 dpcd_read_lane01_status(struct chv3_dp *dp)
{
	u32 st;
	u8 res = 0;

	st = dp_rd(dp, DPRX_RX_STATUS);

	res |= (st & 0x1)  ? 0x1 : 0;
	res |= (st & 0x10) ? 0x2 : 0;
	res |= (st & 0x10) ? 0x4 : 0;

	res |= (st & 0x2)  ? 0x10 : 0;
	res |= (st & 0x20) ? 0x20 : 0;
	res |= (st & 0x20) ? 0x40 : 0;

	return res;
}

/* 203h */
static u8 dpcd_read_lane23_status(struct chv3_dp *dp)
{
	u32 st;
	u8 res = 0;

	st = dp_rd(dp, DPRX_RX_STATUS);

	res |= (st & 0x4)  ? 0x1 : 0;
	res |= (st & 0x40) ? 0x2 : 0;
	res |= (st & 0x40) ? 0x4 : 0;

	res |= (st & 0x8)  ? 0x10 : 0;
	res |= (st & 0x80) ? 0x20 : 0;
	res |= (st & 0x80) ? 0x40 : 0;

	return res;
}

/* 204h */
static u8 dpcd_read_lane_align_status(struct chv3_dp *dp)
{
	u32 st;
	u8 res;

	st = dp_rd(dp, DPRX_RX_STATUS);
	res = (st >> 8) & 1;

	if (res != (dp->dpcd.lane_align_status & 1))
		res |= 0x80;
	dp->dpcd.lane_align_status = res;

	return res;
}

/* 205h */
static u8 dpcd_read_sink_status(struct chv3_dp *dp)
{
	u32 reg;

	reg = dp_rd(dp, DPRX0_VBID);

	return (reg & 0xc8) == 0xc0;
}

/* 2c0h */
static void dpcd_read_payload_table_update_status(struct chv3_dp *dp, u8 *dest, u32 offset, u32 count)
{
	u32 reg;

	reg = dp_rd(dp, DPRX_MST_STATUS1);
	if (reg & (1 << 30)) {
		reg = dp_rd(dp, DPRX_MST_CONTROL1);
		reg &= ~(1 << 30);
		dp_wr(dp, DPRX_MST_CONTROL1, reg);
		dp->dpcd.vc_table_status |= 0x2;
	}

	*dest = dp->dpcd.vc_table_status;
}

/* 2c0h */
static void dpcd_write_payload_table_update_status(struct chv3_dp *dp, u8 *src, u32 offset, u32 count)
{
	u8 val = *src;

	if (val & 0x1)
		dp->dpcd.vc_table_status = 0;
}





static void dpcd_read_caps(struct chv3_dp *dp, u8 *dest, u32 offset, u32 count)
{
	memcpy(dest, dp->dpcd.caps + offset, count);
}

static void dpcd_read_mstm_cap(struct chv3_dp *dp, u8 *dest, u32 offset, u32 count)
{
	*dest = dp->dpcd.mstm_cap;
}

static void dpcd_read_guid(struct chv3_dp *dp, u8 *dest, u32 offset, u32 count)
{
	memcpy(dest, dp->dpcd.guid + offset, count);
}

static void dpcd_write_guid(struct chv3_dp *dp, u8 *src, u32 offset, u32 count)
{
	memcpy(dp->dpcd.guid + offset, src, count);
}

static void dpcd_read_link_conf(struct chv3_dp *dp, u8 *dest, u32 offset, u32 count)
{
	memcpy(dest, dp->dpcd.link_conf + offset, count);
}

static void dpcd_write_link_conf(struct chv3_dp *dp, u8 *src, u32 offset, u32 count)
{
	if (offset <= 0 && 0 < offset + count)
		dpcd_write_link_bw_set(dp, src[0 - offset]);
	if (offset <= 1 && 1 < offset + count)
		dpcd_write_lane_count_set(dp, src[1 - offset]);
	if (offset <= 2 && 2 < offset + count)
		dpcd_write_training_pattern_set(dp, src[2 - offset]);

	while (dp_rd(dp, DPRX_RX_STATUS) & (1 << 17)) {}
}

static void dpcd_read_mstm_ctrl(struct chv3_dp *dp, u8 *dest, u32 start, u32 count)
{
	*dest = dp->dpcd.mstm_ctrl;
}

static void dpcd_read_vc_alloc(struct chv3_dp *dp, u8 *dest, u32 offset, u32 count)
{
	memcpy(dest, dp->dpcd.vc_alloc + offset, count);
}

static void dpcd_write_vc_alloc(struct chv3_dp *dp, u8 *src, u32 offset, u32 count)
{
	if (offset <= 0 && 0 < offset + count)
		dpcd_write_payload_allocate_set(dp, src[0 - offset]);
	if (offset <= 1 && 1 < offset + count)
		dpcd_write_payload_allocate_start_time_slot(dp, src[1 - offset]);
	if (offset <= 2 && 2 < offset + count)
		dpcd_write_payload_allocate_time_slot_count(dp, src[2 - offset]);
}

static void dpcd_read_sink_stat(struct chv3_dp *dp, u8 *dest, u32 offset, u32 count)
{
	if (offset <= 0 && 0 < offset + count)
		dest[0 - offset] = dp->dpcd.sink_count;
	if (offset <= 1 && 1 < offset + count)
		dest[1 - offset] = dp->dpcd.irq_vector;
}

static void dpcd_write_sink_stat(struct chv3_dp *dp, u8 *src, u32 offset, u32 count)
{
	if (offset <= 1 && 1 < offset + count)
		dpcd_write_device_service_irq_vector(dp, src[1 - offset]);
}

static void dpcd_read_link_stat(struct chv3_dp *dp, u8 *dest, u32 offset, u32 count)
{
	if (offset <= 0 && 0 < offset + count)
		dest[0 - offset] = dpcd_read_lane01_status(dp);
	if (offset <= 1 && 1 < offset + count)
		dest[1 - offset] = dpcd_read_lane23_status(dp);
	if (offset <= 2 && 2 < offset + count)
		dest[2 - offset] = dpcd_read_lane_align_status(dp);
	if (offset <= 3 && 3 < offset + count)
		dest[3 - offset] = dpcd_read_sink_status(dp);
	if (offset <= 4 && 4 < offset + count)
		dest[4 - offset] = 0x55;
	if (offset <= 5 && 5 < offset + count)
		dest[5 - offset] = 0x55;
}

static void dpcd_read_vc_table(struct chv3_dp *dp, u8 *dest, u32 offset, u32 count)
{
	memcpy(dest, dp->dpcd.vc_table + offset + 1, count);
}

static void dpcd_read_sink_spec(struct chv3_dp *dp, u8 *dest, u32 offset, u32 count)
{
	memcpy(dest, dp->dpcd.sink_spec + offset, count);
}

static void dpcd_read_down_req(struct chv3_dp *dp, u8 *dest, u32 offset, u32 count)
{
	memcpy(dest, dp->dpcd.down_req + offset, count);
}

static void dpcd_write_down_req(struct chv3_dp *dp, u8 *src, u32 offset, u32 count)
{
	memcpy(dp->dpcd.down_req + offset, src, count);
	handle_sideband_msg_data(dp, dp->dpcd.down_req, offset + count);
}

static void dpcd_read_down_rep(struct chv3_dp *dp, u8 *dest, u32 offset, u32 count)
{
	memcpy(dest, dp->dpcd.down_rep + offset, count);
}

struct dpcd_range {
	u32 start;
	u32 end;
	void (*read) (struct chv3_dp *, u8 *, u32, u32);
	void (*write)(struct chv3_dp *, u8 *, u32, u32);
};

struct dpcd_range dpcd_ranges[] = {
	{ 0x00000, 0x00010, dpcd_read_caps,      NULL },
	{ 0x00021, 0x00022, dpcd_read_mstm_cap,  NULL },
	{ 0x00030, 0x00040, dpcd_read_guid,      dpcd_write_guid },
	{ 0x00100, 0x00103, dpcd_read_link_conf, dpcd_write_link_conf },
	{ 0x00111, 0x00112, dpcd_read_mstm_ctrl, dpcd_write_mstm_ctrl },
	{ 0x001c0, 0x001c3, dpcd_read_vc_alloc,  dpcd_write_vc_alloc },
	{ 0x00200, 0x00202, dpcd_read_sink_stat, dpcd_write_sink_stat },
	{ 0x00202, 0x00208, dpcd_read_link_stat, NULL },
	{ 0x002c0, 0x002c1, dpcd_read_payload_table_update_status, dpcd_write_payload_table_update_status },
	{ 0x002c1, 0x00300, dpcd_read_vc_table,  NULL },
	{ 0x00400, 0x0040c, dpcd_read_sink_spec, NULL },
	{ 0x01000, 0x01030, dpcd_read_down_req,  dpcd_write_down_req },
	{ 0x01400, 0x01430, dpcd_read_down_rep,  NULL },
	{ 0x02002, 0x02004, dpcd_read_sink_stat, dpcd_write_sink_stat },
	{ 0x0200c, 0x02010, dpcd_read_link_stat, NULL },
};

static void handle_dpcd_request(struct chv3_dp *dp, struct aux_msg *req,
				struct aux_msg *res)
{
	struct dpcd_range *range;
	struct dpcd_range *range_end = dpcd_ranges + ARRAY_SIZE(dpcd_ranges);
	bool read = req->cmd & 1;
	u32 start;
	u32 end;
	u8 *buf;
	u32 offset;
	u32 count;

	res->cmd = AUX_ACK;
	if (read) {
		res->len = req->len;
		memset(res->data, 0, res->len);
	} else {
		res->len = 0;
	}

	for (range = dpcd_ranges; range < range_end; range++) {
		if (range->end <= req->addr || req->addr + req->len <= range->start)
			continue;
		start = max(range->start, req->addr);
		end   = min(range->end,   req->addr + req->len);
		count = end - start;
		offset = start - range->start;
		if (read) {
			buf = res->data + (start - req->addr);
			range->read(dp, buf, offset, count);
		} else if (range->write) {
			buf = req->data + (start - req->addr);
			range->write(dp, buf, offset, count);
		}
	}
}

static void handle_edid_read_request(struct chv3_dp *dp, struct aux_msg *req,
				     struct aux_msg *res)
{
	int r;

	r = edid_read(&dp->edid[0], req->addr, res->data, req->len);
	if (!r) {
		res->cmd = AUX_ACK;
		res->len = req->len;
	} else {
		res->cmd = AUX_I2C_NACK;
		res->len = 0;
	}
}

static void handle_edid_write_request(struct chv3_dp *dp, struct aux_msg *req,
				      struct aux_msg *res)
{
	int r;

	r = edid_write(&dp->edid[0], req->addr, req->data, req->len);
	if (!r)
		res->cmd = AUX_ACK;
	else
		res->cmd = AUX_I2C_NACK;
	res->len = 0;
}

static void aux_handle_request(struct chv3_dp *dp, struct aux_msg *req,
			       struct aux_msg *res)
{
	if (req->cmd & 8) {
		handle_dpcd_request(dp, req, res);
	} else {
		if (req->cmd & 1)
			handle_edid_read_request(dp, req, res);
		else
			handle_edid_write_request(dp, req, res);
		if (!(req->cmd & 4))
			dp->edid[0].segment = 0;
	}
}

static bool aux_read_request(struct chv3_dp *dp, struct aux_msg *req)
{
	u32 total_len;
	u32 reg;
	int i;

	/* check MSG_READY */
	reg = dp_rd(dp, DPRX_AUX_STATUS);
	if (!(reg & (1 << 31)))
		return false;

	/* read LENGTH */
	total_len = dp_rd(dp, DPRX_AUX_CONTROL) & 0x1f;

	/* read request */
	reg = dp_rd(dp, DPRX_AUX_COMMAND);
	req->cmd  = reg >> 4;
	req->addr = (reg & 0xf) << 16 |
		    dp_rd(dp, DPRX_AUX_BYTE0) << 8 |
		    dp_rd(dp, DPRX_AUX_BYTE1);
	if (total_len < 4)
		req->len = 0;
	else
		req->len = dp_rd(dp, DPRX_AUX_BYTE2) + 1;
	for (i = 0; i < total_len - 3; i++)
		req->data[i] = dp_rd(dp, DPRX_AUX_BYTE3 + i);

	/* truncate request length */
	if (req->len > 16)
		req->len = 16;

	return true;
}

static void aux_write_response(struct chv3_dp *dp, struct aux_msg *res)
{
	u32 reg;
	int i;

	/* check READY_TO_TX */
	reg = dp_rd(dp, DPRX_AUX_STATUS);
	if (!(reg & (1 << 30)))
		return;

	/* write request */
	dp_wr(dp, DPRX_AUX_COMMAND, res->cmd << 4);
	for (i = 0; i < res->len; i++)
		dp_wr(dp, DPRX_AUX_BYTE0 + i, res->data[i]);

	/* write LENGTH and TX_STROBE */
	reg = dp_rd(dp, DPRX_AUX_CONTROL);
	reg &= ~0x1f;
	reg |= (res->len + 1) | (1 << 7);
	dp_wr(dp, DPRX_AUX_CONTROL, reg);
}

static irqreturn_t dp_isr(int irq, void *data)
{
	struct chv3_dp *dp = data;
	u32 clr;
	struct aux_msg req;
	struct aux_msg res;

	clr = readl(dp->iobase_irq + 0xc);
	if (aux_read_request(dp, &req)) {
		aux_handle_request(dp, &req, &res);
		aux_write_response(dp, &res);
		push_aux_msg(&req, AUX_MSG_REQUEST);
		push_aux_msg(&res, AUX_MSG_RESPONSE);
	}
	writel(clr, dp->iobase_irq + 0xc);

	return IRQ_HANDLED;
}





static void init_rx(struct chv3_dp *dp)
{
	dp_wr(dp, DPRX_RX_CONTROL, 0x20);
}

static void init_struct(struct chv3_dp *dp)
{
	int i;

	for (i = 0; i < 4; i++) {
		dp->edid[i].data = default_edid;
		dp->edid[i].blocks = default_edid_blocks;
	}
	dpcd_init(&dp->dpcd);
	dp->total_pbn = dp->dpcd.caps[1] * (dp->dpcd.caps[2] & 0x1f) * 32;
}

static ssize_t aux_store(struct device *dev, struct device_attribute *attr,
			 const char *buf, size_t count)
{
	print_aux_messages();
	return count;
}

static struct device_attribute dev_attr_aux = __ATTR_WO(aux);

static int dp_probe(struct platform_device *pdev)
{
	struct chv3_dp *dp;
	int irq;
	int res;

	dp = devm_kzalloc(&pdev->dev, sizeof(*dp), GFP_KERNEL);
	if (!dp)
		return -ENOMEM;
	dp->dev = &pdev->dev;
	platform_set_drvdata(pdev, dp);

	/* map register space */
	dp->iobase = devm_platform_ioremap_resource(pdev, 0);
	if (IS_ERR(dp->iobase))
		return -ENOMEM;

	dp->iobase_irq = devm_platform_ioremap_resource(pdev, 1);
	if (IS_ERR(dp->iobase_irq))
		return -ENOMEM;

	/* setup interrupts */
	irq = platform_get_irq(pdev, 0);
	if (irq < 0)
		return -ENXIO;
	res = devm_request_irq(dp->dev, irq, dp_isr, 0, MODULE_NAME, dp);
	if (res)
		return res;
	writel(1, dp->iobase_irq + 8);

	/* debug: create sysfs file */
	device_create_file(dp->dev, &dev_attr_aux);

	init_struct(dp);
	init_rx(dp);
	dp_set_irq(dp, 1);
	dp_set_hpd(dp, 1);

	dev_info(dp->dev, "probed\n");

	return 0;
}

static int dp_remove(struct platform_device *pdev)
{
	struct chv3_dp *dp = platform_get_drvdata(pdev);

	dev_info(dp->dev, "removed\n");
	return 0;
}

static const struct of_device_id dp_match_table[] = {
	{ .compatible = "google,chv3-dp" },
	{ },
};

static struct platform_driver dp_platform_driver = {
	.probe = dp_probe,
	.remove = dp_remove,
	.driver = {
		.name = MODULE_NAME,
		.of_match_table = dp_match_table,
	},
};

module_platform_driver(dp_platform_driver);

MODULE_LICENSE("GPL");
