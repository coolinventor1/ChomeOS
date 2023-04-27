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

#define MODULE_NAME	"chv3-dp"

#define DPRX_RX_CONTROL  0x000
#define DPRX_RX_STATUS   0x001

#define DPRX0_VBID       0x02f

#define DPRX_AUX_CONTROL 0x100
#define DPRX_AUX_STATUS  0x101
#define DPRX_AUX_COMMAND 0x102
#define DPRX_AUX_BYTE0   0x103
#define DPRX_AUX_BYTE1   0x104
#define DPRX_AUX_BYTE2   0x105
#define DPRX_AUX_HPD     0x119

struct chv3_dp {
	struct device *dev;
	void __iomem *iobase;
	void __iomem *iobase_irq;
};

static void dp_wr(struct chv3_dp *dp, int addr, u32 val)
{
	writel(val, dp->iobase + (addr * 4));
}

static u32 dp_rd(struct chv3_dp *dp, int addr)
{
	return readl(dp->iobase + (addr * 4));
}

static u32 read_request(struct chv3_dp *dp, u8 *data)
{
	u32 status;
	u32 len;
	int i;

	status = dp_rd(dp, DPRX_AUX_STATUS);
	if (!(status & (1 << 31)))
		return 0;

	len = dp_rd(dp, DPRX_AUX_CONTROL) & 0x1f;
	for (i = 0; i < len; i++)
		data[i] = dp_rd(dp, DPRX_AUX_COMMAND + i);

	return len;
}

static void write_response(struct chv3_dp *dp, u8 *data, u32 len)
{
	u32 status;
	u32 control;
	int i;

	status = dp_rd(dp, DPRX_AUX_STATUS);
	if (!(status & (1 << 30)))
		return;

	for (i = 0; i < len; i++)
		dp_wr(dp, DPRX_AUX_COMMAND + i, data[i]);
	control = dp_rd(dp, DPRX_AUX_CONTROL);
	control &= ~0x1f;
	control |= 1 << 7 | len;
	dp_wr(dp, DPRX_AUX_CONTROL, control);
}

static u8 edid[256] = {
	0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0x00,
	0x34,0xA9,0x96,0xA2,0x01,0x01,0x01,0x01,
	0x00,0x17,0x01,0x03,0x80,0x80,0x48,0x78,
	0x0A,0xDA,0xFF,0xA3,0x58,0x4A,0xA2,0x29,
	0x17,0x49,0x4B,0x21,0x08,0x00,0x31,0x40,
	0x45,0x40,0x61,0x40,0x81,0x80,0x01,0x01,
	0x01,0x01,0x01,0x01,0x01,0x01,0x08,0xE8,
	0x00,0x30,0xF2,0x70,0x5A,0x80,0xB0,0x58,
	0x8A,0x00,0xBA,0x88,0x21,0x00,0x00,0x1E,
	0x02,0x3A,0x80,0x18,0x71,0x38,0x2D,0x40,
	0x58,0x2C,0x45,0x00,0xBA,0x88,0x21,0x00,
	0x00,0x1E,0x00,0x00,0x00,0xFC,0x00,0x50,
	0x61,0x6E,0x61,0x73,0x6F,0x6E,0x69,0x63,
	0x2D,0x54,0x56,0x0A,0x00,0x00,0x00,0xFD,
	0x00,0x17,0x3D,0x0F,0x88,0x3C,0x00,0x0A,
	0x20,0x20,0x20,0x20,0x20,0x20,0x01,0xA0,
	0x02,0x03,0x4F,0xF0,0x57,0x1F,0x10,0x14,
	0x05,0x20,0x21,0x22,0x13,0x04,0x12,0x03,
	0x16,0x07,0x60,0x61,0x5D,0x5E,0x5F,0x65,
	0x66,0x62,0x63,0x64,0x23,0x09,0x07,0x01,
	0x7E,0x03,0x0C,0x00,0x40,0x00,0xB8,0x3C,
	0x2F,0xC8,0x90,0x01,0x02,0x03,0x04,0x81,
	0x41,0x01,0x9C,0x06,0x16,0x08,0x00,0x18,
	0x00,0x96,0xA6,0x98,0x00,0xA8,0x00,0x67,
	0xD8,0x5D,0xC4,0x01,0x78,0x80,0x03,0xE2,
	0x00,0x4B,0xE4,0x0F,0x00,0x60,0x0C,0x56,
	0x5E,0x00,0xA0,0xA0,0xA0,0x29,0x50,0x30,
	0x20,0x35,0x00,0xBA,0x88,0x21,0x00,0x00,
	0x1A,0x66,0x21,0x56,0xAA,0x51,0x00,0x1E,
	0x30,0x46,0x8F,0x33,0x00,0xBA,0x88,0x21,
	0x00,0x00,0x1E,0x00,0x00,0x00,0x00,0x00,
	0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x5F
};
static u8 edid_segment = 0;
static u8 edid_offset = 0;

u8 dpcd_cap[0x10] = {
	0x12, // DPCD 1.2
	0x14, // 5.4Gbps
	0xc4, // 4 lanes, enhanced framing, TPS3
	0x01, // down-spread
	0x00, // 1 reciever port
	0x00, // no downstream ports
	0x01, // 8b/10b support
	0x80, // no downstream ports, OUI support

	// receiver port 0
	0x02, // has local EDID
	0x00, // buffer size?

	// receiver port 1
	0x00,
	0x00,

	0x00, // no physical i2c bus
	0x00, // reserved for eDP
	0x00, // no extended receiver capability present
	0x00, // no legacy adaptor caps
};

u8 dpcd_link_conf[0x3] = {
	0x06,
	0x04,
	0x00,
};

static u8 dpcd_lane01_status(struct chv3_dp *dp)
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

static u8 dpcd_lane23_status(struct chv3_dp *dp)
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

static u8 align_status_prev = 0;
static u8 dpcd_lane_align_status(struct chv3_dp *dp)
{
	u32 st;
	u8 res;

	st = dp_rd(dp, DPRX_RX_STATUS);
	res = (st >> 8) & 1;

	if (res != align_status_prev)
		res |= 0x80;
	align_status_prev = res;

	return res;
}

static u8 dpcd_sink_status(struct chv3_dp *dp)
{
	u32 reg;

	reg = dp_rd(dp, DPRX0_VBID);

	return (reg & 0xc8) == 0xc0;
}

static u8 dpcd_read(struct chv3_dp *dp, u32 addr)
{
	if (0 <= addr && addr < 0x10)
		return dpcd_cap[addr];
	if (0x100 <= addr && addr < 0x103)
		return dpcd_link_conf[addr-0x100];
	if (addr == 0x200)
		return 0x01;
	if (addr == 0x202)
		return dpcd_lane01_status(dp);
	if (addr == 0x203)
		return dpcd_lane23_status(dp);
	if (addr == 0x204)
		return dpcd_lane_align_status(dp);
	if (addr == 0x205)
		return dpcd_sink_status(dp);
	return 0;
}

static void init_rx(struct chv3_dp *dp)
{
	dp_wr(dp, DPRX_RX_CONTROL, 0x20);
}

static void set_link_rate(struct chv3_dp *dp, u8 val)
{
	u32 reg;

	reg = dp_rd(dp, DPRX_RX_CONTROL);
	reg &= ~0xff0000;
	reg |= val << 16;
	reg |= 1 << 13;
	dp_wr(dp, DPRX_RX_CONTROL, reg);

	while (dp_rd(dp, DPRX_RX_STATUS) & (1 << 17))
		;
}

static void set_lane_count(struct chv3_dp *dp, u8 val)
{
	u32 reg;

	reg = dp_rd(dp, DPRX_RX_CONTROL);
	reg &= ~0x1f;
	reg |= val;
	dp_wr(dp, DPRX_RX_CONTROL, reg);

	while (dp_rd(dp, DPRX_RX_STATUS) & (1 << 17))
		;
}

static void set_training_pattern(struct chv3_dp *dp, u8 val)
{
	u32 reg;

	reg = dp_rd(dp, DPRX_RX_CONTROL);
	reg &= ~0x780;
	reg |= (val & 0x20) << 7;
	reg |= (val & 0x3) << 8;
	dp_wr(dp, DPRX_RX_CONTROL, reg);

	while (dp_rd(dp, DPRX_RX_STATUS) & (1 << 17))
		;
}

static void dpcd_write(struct chv3_dp *dp, u32 addr, u8 val)
{
	if (0x100 <= addr && addr < 0x103) {
		dpcd_link_conf[addr-0x100] = val;
		switch (addr) {
		case 0x100:
			set_link_rate(dp, val);
			break;
		case 0x101:
			set_lane_count(dp, val);
			break;
		case 0x102:
			set_training_pattern(dp, val);
			break;
		}
	}
}

static void dump(struct chv3_dp *dp, char *str, u8 *data, u32 len)
{
	char buf[128];
	char *ptr = buf;
	int i;

	for (i = 0; i < len; i++)
		ptr += sprintf(ptr, "%02x ", data[i]);

	dev_info(dp->dev, "%s: %s\n", str, buf);
}

static u32 handle_request(struct chv3_dp *dp, u8 *data, u32 len)
{
	u8 cmd = data[0] >> 4;
	u32 addr;
	u32 tlen;
	int i;

	addr = (data[0] & 0xf) << 16 | data[1] << 8 | data[2];
	tlen = data[3] + 1;

	if (cmd & 8) {
		if (cmd & 1) {
			for (i = 0; i < tlen; i++)
				data[i+1] = dpcd_read(dp, addr + i);
			len = tlen + 1;
		} else {
			for (i = 0; i < tlen; i++)
				dpcd_write(dp, addr + i, data[i+4]);
			len = 1;
		}
		data[0] = 0;
	} else {
		if (cmd & 1) {
			if (addr == 0x50) {
				memcpy(&data[1], edid + 256 * edid_segment + edid_offset, tlen);
				edid_offset += tlen;
				data[0] = 0;
				len = tlen + 1;
			} else {
				data[0] = 0;
				len = 1;
			}
		} else {
			data[0] = 0;
			len = 1;
		}
	}

	return len;
}

static irqreturn_t dp_isr(int irq, void *userp)
{
	struct chv3_dp *dp = userp;
	unsigned int clr;
	unsigned int len;
	u8 data[17];

	clr = readl(dp->iobase_irq + 0xc);
	len = read_request(dp, data);
	if (len) {
		len = handle_request(dp, data, len);
		write_response(dp, data, len);
	}
	writel(clr, dp->iobase_irq + 0xc);

	return IRQ_HANDLED;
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
