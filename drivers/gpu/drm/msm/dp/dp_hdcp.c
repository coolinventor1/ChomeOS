// SPDX-License-Identifier: MIT
/*
 * Copyright (C) 2019 Google, Inc.
 *
 * Authors:
 * Sean Paul <seanpaul@chromium.org>
 */

#include "dp_display.h"
#include "dp_hdcp.h"
#include "dp_reg.h"

/* XXX: WIP */
#include "dp_hdcp_testkey.h"

#include <drm/drm_connector.h>
#include <drm/drm_device.h>
#include <drm/drm_dp_helper.h>
#include <drm/drm_hdcp.h>
#include <drm/drm_print.h>

#include <linux/bitfield.h>
#include <linux/bits.h>
#include <linux/iopoll.h>
#include <linux/random.h>
#include <linux/slab.h>

#define HDCP_KEY_LEN				7
#define HDCP_NUM_KEYS				40

/* Offsets based on hdcp_ksv mmio */
#define DP_HDCP_KSV_AN_LSB			0x0
#define DP_HDCP_KSV_AN_MSB			0x4
#define DP_HDCP_KSV_AKSV_MSB			0x1D8
#define DP_HDCP_KSV_AKSV_LSB			0x1DC

/* Key offsets based on hdcp_key mmio */
#define DP_HDCP_KEY_BASE			0x30
#define  DP_HDCP_KEY_MSB(x) 			(DP_HDCP_KEY_BASE + (x * 8))
#define  DP_HDCP_KEY_LSB(x) 			(DP_HDCP_KEY_MSB(x) + 4)
#define DP_HDCP_KEY_VALID			0x170
#define  DP_HDCP_SW_KEY_VALID			BIT(0)

struct drm_hdcp_ksv {
	union {
		u32 words[2];
		u8 bytes[DRM_HDCP_KSV_LEN];
	};
};

/*
 * dp_hdcp_key - structure which contains an HDCP key set
 * @ksv: The key selection vector
 * @keys: Contains 40 keys
 */
struct dp_hdcp_key {
	struct drm_hdcp_ksv ksv;
	union {
		u32 words[2];
		u8 bytes[HDCP_KEY_LEN];
	} keys[HDCP_NUM_KEYS];
};

struct dp_hdcp {
	struct drm_device *dev;
	struct drm_connector *connector;

	struct drm_dp_aux *aux;
	struct dp_parser *parser;

	bool key_loaded;
};

static inline void dp_hdcp_write_dp(struct dp_hdcp *hdcp, u32 offset, u32 val)
{
	static u32 last_val = 0xFEEDFACE;
	if (val != last_val)
		drm_err(hdcp->dev, "sphdcp: write_dp[%08x]=%08lx\n", offset, val);
	last_val = val;

	writel(val, hdcp->parser->io.dp_controller.base + offset);
}

static inline u32 dp_hdcp_read_dp(struct dp_hdcp *hdcp, u32 offset)
{
	static u32 last_val = 0xFEEDFACE;
	u32 val = readl(hdcp->parser->io.dp_controller.base + offset);
	if (val != last_val)
		drm_err(hdcp->dev, "sphdcp: read_dp[%08x]=%08lx\n",
			offset, val);
	last_val = val;
	return val;
}

static inline void dp_hdcp_write_hdcp(struct dp_hdcp *hdcp, u32 offset, u32 val)
{
	static u32 last_val = 0xFEEDFACE;
	if (val != last_val)
		drm_err(hdcp->dev, "sphdcp: write_hdcp[%08x]=%08lx\n", offset, val);
	last_val = val;

	writel(val, hdcp->parser->io.hdcp_key.base + offset);
}

static inline u32 dp_hdcp_read_hdcp(struct dp_hdcp *hdcp, u32 offset)
{
	static u32 last_val = 0xFEEDFACE;
	u32 val = readl(hdcp->parser->io.hdcp_key.base + offset);
	if (val != last_val)
		drm_err(hdcp->dev, "sphdcp: read_hdcp[%08x]=%08lx\n", offset, val);
	last_val = val;
	return val;
}

static inline void dp_hdcp_write_tz(struct dp_hdcp *hdcp, u32 offset, u32 val)
{
	static u32 last_val = 0xFEEDFACE;
	if (val != last_val)
		drm_err(hdcp->dev, "sphdcp: write_tz[%08x]=%08lx\n", offset, val);
	last_val = val;
	writel(val, hdcp->parser->io.hdcp_tz.base + offset);
}

static inline u32 dp_hdcp_read_tz(struct dp_hdcp *hdcp, u32 offset)
{
	static u32 last_val = 0xFEEDFACE;
	u32 val = readl(hdcp->parser->io.hdcp_tz.base + offset);
	if (val != last_val)
		drm_err(hdcp->dev, "sphdcp: read_tz[%08x]=%08lx\n", offset, val);
	last_val = val;
	return val;
}

static int dp_hdcp_load_key(struct dp_hdcp *hdcp, const struct dp_hdcp_key *key)
{
	int ret, i;
	u32 val;

	dp_hdcp_write_dp(hdcp, 0x200 + DP_HDCP_SW_LOWER_AKSV, key->ksv.words[0]);
	dp_hdcp_write_dp(hdcp, 0x200 + DP_HDCP_SW_UPPER_AKSV, key->ksv.words[1]);

	for (i = 0; i < HDCP_NUM_KEYS; i++) {
		drm_err(hdcp->dev, "sphdcp: key[%d]=%x%x @ %lx/%lx\n",
			i, key->keys[i].words[1], key->keys[i].words[0],
			DP_HDCP_KEY_MSB(i), DP_HDCP_KEY_LSB(i));

		dp_hdcp_write_hdcp(hdcp, DP_HDCP_KEY_LSB(i), key->keys[i].words[0]);
		dp_hdcp_write_hdcp(hdcp, DP_HDCP_KEY_MSB(i), key->keys[i].words[1]);
	}

	dp_hdcp_write_hdcp(hdcp, DP_HDCP_KEY_VALID, DP_HDCP_SW_KEY_VALID);
	wmb();

	/* XXX: What's the offset here? */
	dp_hdcp_write_dp(hdcp, 0x400 + DP_HDCP_ENTROPY_CTRL0, get_random_u32());
	dp_hdcp_write_dp(hdcp, 0x400 + DP_HDCP_ENTROPY_CTRL1, get_random_u32());
	wmb();

	dp_hdcp_write_dp(hdcp, DP_HDCP_CTRL, 1);

	ret = read_poll_timeout(dp_hdcp_read_dp, val,
				FIELD_GET(DP_HDCP_KEY_STATUS, val) == DP_HDCP_KEY_STATUS_VALID,
				20 * 1000, 10 * 1000, true, hdcp, DP_HDCP_STATUS);
	if (ret) {
		drm_err(hdcp->dev, "HDCP keys invalid %x/%d\n", val, ret);
		return ret;
	}

	/* Clear AInfo */
	dp_hdcp_write_dp(hdcp, 0x200 + DP_HDCP_RCVPORT_DATA4, 0);

	return 0;
}

static int dp_hdcp_write_source_data(struct dp_hdcp *hdcp)
{
	union {
		u32 words[2];
		u8 bytes[DRM_HDCP_AN_LEN];
	} an = { { 0 } };
	struct drm_hdcp_ksv aksv;
	ssize_t ret;
	u32 val;

	ret = read_poll_timeout(dp_hdcp_read_dp, val,
				(val & DP_HDCP_AN_READY_MASK) == DP_HDCP_AN_READY_MASK,
				100, 10 * 1000, false, hdcp, DP_HDCP_STATUS);
	if (ret) {
		drm_err(hdcp->dev, "HDCP keys invalid %x/%d\n", val, ret);
		return ret;
	}

	/*
	 * Get An from hardware, for unknown reasons we need to read the reg
	 * twice to get valid data.
	 */
	dp_hdcp_read_dp(hdcp, DP_HDCP_RCVPORT_DATA5);
	an.words[0] = dp_hdcp_read_dp(hdcp, DP_HDCP_RCVPORT_DATA5);
	drm_err(hdcp->dev, "sphdcp: read An_lsb=%08x\n", an.words[0]);

	dp_hdcp_read_dp(hdcp, DP_HDCP_RCVPORT_DATA6);
	an.words[1] = dp_hdcp_read_dp(hdcp, DP_HDCP_RCVPORT_DATA6);
	drm_err(hdcp->dev, "sphdcp: read An_msb=%08x\n", an.words[1]);

	drm_err(hdcp->dev, "sphdcp: an=%*ph\n", DRM_HDCP_AN_LEN, an.bytes);

	aksv.words[0] = dp_hdcp_read_dp(hdcp, 0x200 + DP_HDCP_RCVPORT_DATA3);
	aksv.words[1] = GENMASK(7, 0) & dp_hdcp_read_dp(hdcp, 0x200 + DP_HDCP_RCVPORT_DATA4);

	drm_err(hdcp->dev, "READBACK AKSV %08lx %08lx %*ph\n",
		aksv.words[0], aksv.words[1], 5, aksv.bytes);

	ret = drm_dp_dpcd_write(hdcp->aux, DP_AUX_HDCP_AN, an.bytes,
				DRM_HDCP_AN_LEN);
	if (ret != DRM_HDCP_AN_LEN) {
		drm_err(hdcp->dev, "Failed to write An %d\n", ret);
		if (ret > 0)
			ret = -EIO;
		return ret;
	}

	ret = drm_dp_dpcd_write(hdcp->aux, DP_AUX_HDCP_AKSV, aksv.bytes,
				DRM_HDCP_KSV_LEN);
	if (ret != DRM_HDCP_KSV_LEN) {
		drm_err(hdcp->dev, "Failed to write Aksv %d\n", ret);
		if (ret > 0)
			ret = -EIO;
		return ret;
	}

	return 0;
}

static int dp_hdcp_read_sink_data(struct dp_hdcp *hdcp)
{
	union {
		u32 word;
		u8 bytes[1 + DRM_HDCP_BSTATUS_LEN];
	} bcaps_binfo = { 0 };
	struct drm_hdcp_ksv bksv = { { 0 } };
	ssize_t ret;
	unsigned hweight = 0;

	ret = drm_dp_dpcd_read(hdcp->aux, DP_AUX_HDCP_BKSV, &bksv.bytes,
			       DRM_HDCP_KSV_LEN);
	drm_err(hdcp->dev, "sphdcp: bksv=%*ph\n", 5, bksv.bytes);
	if (ret != DRM_HDCP_KSV_LEN) {
		drm_err(hdcp->dev, "Failed to read Bksv %zd\n", ret);
		if (ret > 0)
			ret = -EIO;
		return ret;
	}

	hweight += hweight32(bksv.words[0]);
	drm_err(hdcp->dev, "sphdcp: data0=%08x\n", bksv.words[0]);
	dp_hdcp_write_tz(hdcp, HDCP_SEC_DP_TZ_HV_HLOS_HDCP_RCVPORT_DATA0,
			 bksv.words[0]);

	hweight += hweight32(bksv.words[1]);
	drm_err(hdcp->dev, "sphdcp: data1=%08x\n", bksv.words[1]);
	dp_hdcp_write_tz(hdcp, HDCP_SEC_DP_TZ_HV_HLOS_HDCP_RCVPORT_DATA1,
			 bksv.words[1]);

	/* Valid Ksv has 20 0's and 20 1's */
	if (hweight != 20) {
		drm_err(hdcp->dev, "Invalid bksv received %*ph, weight %d\n",
			DRM_HDCP_KSV_LEN, bksv.bytes, hweight);
		return -EINVAL;
	}

	ret = drm_dp_dpcd_readb(hdcp->aux, DP_AUX_HDCP_BCAPS,
				&bcaps_binfo.bytes[0]);
	drm_err(hdcp->dev, "sphdcp: bcaps=%02x\n", bcaps_binfo.bytes[0]);
	if (ret != 1) {
		drm_err(hdcp->dev, "Failed to read Bcaps %zd\n", ret);
		if (ret == 0)
			ret = -EIO;
		return ret;
	}

	ret = drm_dp_dpcd_read(hdcp->aux, DP_AUX_HDCP_BINFO,
			       &bcaps_binfo.bytes[1], DRM_HDCP_BSTATUS_LEN);
	drm_err(hdcp->dev, "sphdcp: binfo=%*ph\n", 2, &bcaps_binfo.bytes[1]);
	if (ret != DRM_HDCP_BSTATUS_LEN) {
		drm_err(hdcp->dev, "Failed to read Binfo %zd\n", ret);
		if (ret > 0)
			ret = -EIO;
		return ret;
	}

	drm_err(hdcp->dev, "sphdcp: data12=%08x\n", bcaps_binfo.word);
	dp_hdcp_write_tz(hdcp, HDCP_SEC_DP_TZ_HV_HLOS_HDCP_RCVPORT_DATA12,
			 bcaps_binfo.word);

	return 0;
}

static int dp_hdcp_wait_for_r0(struct dp_hdcp *hdcp)
{
	union {
		u32 word;
		u8 bytes[DRM_HDCP_RI_LEN];
	} r0_prime = { 0 };
	ssize_t dp_ret;
	int ret, i;
	u8 bstatus;
	u32 val;

	ret = read_poll_timeout(dp_hdcp_read_dp, val, (val & DP_HDCP_R0_READY),
				100, 1000, false, hdcp,
				DP_HDCP_STATUS);
	if (ret) {
		drm_err(hdcp->dev, "HDCP R0 not ready %x/%d\n", val, ret);
		return ret;
	}

	ret = read_poll_timeout(drm_dp_dpcd_readb, dp_ret,
				dp_ret == 1 &&
				(bstatus & DP_BSTATUS_R0_PRIME_READY),
				200, 300 * 1000, false, hdcp->aux,
				DP_AUX_HDCP_BSTATUS, &bstatus);
	drm_err(hdcp->dev, "sphdcp: ret=%d bstatus=%02x\n", ret, bstatus);
	if (ret) {
		drm_err(hdcp->dev, "R0' Failed to become ready %d/%02x\n", ret,
			bstatus);
		return ret;
	}

	for (i = 0; i < 5; i++) {
		ret = drm_dp_dpcd_read(hdcp->aux, DP_AUX_HDCP_RI_PRIME,
				       r0_prime.bytes, DRM_HDCP_RI_LEN);
		if (ret != DRM_HDCP_RI_LEN) {
			drm_err(hdcp->dev, "Read R0' from DP/AUX failed %zd\n",
				ret);
			return ret >= 0 ? -EIO : ret;
		}
		drm_err(hdcp->dev, "Read R0' val=%*ph", 2, r0_prime.bytes);

		drm_err(hdcp->dev, "R0' packed=%08x", r0_prime.word);
		dp_hdcp_write_dp(hdcp, DP_HDCP_RCVPORT_DATA2_0, r0_prime.word);

		ret = read_poll_timeout(dp_hdcp_read_dp, val, (val & DP_HDCP_RI_MATCH),
					20 * 1000, 100 * 1000, false, hdcp,
					DP_HDCP_STATUS);
		if (!ret)
			break;
	}
	if (ret) {
		drm_err(hdcp->dev, "Failed to match R0' %d/%x\n", ret,
			val);
		return ret;
	}

	return 0;
}

static int dp_hdcp_authenticate(struct dp_hdcp *hdcp)
{
	int ret;

	ret = dp_hdcp_write_source_data(hdcp);
	if (ret) {
		drm_err(hdcp->dev, "Failed to write source data %d\n", ret);
		return ret;
	}

	ret = dp_hdcp_read_sink_data(hdcp);
	if (ret) {
		drm_err(hdcp->dev, "Failed to read sink data %d\n", ret);
		return ret;
	}

	ret = dp_hdcp_wait_for_r0(hdcp);
	if (ret) {
		drm_err(hdcp->dev, "Failed to acquire R0 %d\n", ret);
		return ret;
	}

	drm_dbg_kms(hdcp->dev, "HDCP part1 authenticated\n");
	drm_hdcp_update_content_protection(hdcp->connector,
					   DRM_MODE_CONTENT_PROTECTION_ENABLED);
	return 0;
}

static void dp_hdcp_ingest_key(const u8 *raw, struct dp_hdcp_key *key)
{
	int i;
	const u8 *ptr = raw;

	memcpy(key->ksv.bytes, ptr, DRM_HDCP_KSV_LEN);
	ptr += DRM_HDCP_KSV_LEN;
	for (i = 0; i < HDCP_NUM_KEYS; i++) {
		memcpy(key->keys[i].bytes, ptr, HDCP_KEY_LEN);
		ptr += HDCP_KEY_LEN;
	}
}

int dp_hdcp_enable(struct dp_hdcp *hdcp)
{
	int ret, i, tries = 5;
	struct dp_hdcp_key *key;

	key = kzalloc(sizeof(*key), GFP_KERNEL);
	if (!key)
		return -ENOMEM;

	dp_hdcp_ingest_key(test_key, key);

	drm_err(hdcp->dev, "ENABLING HDCP!\n");
	ret = dp_hdcp_load_key(hdcp, key);
	kfree(key);
	if (ret) {
		drm_err(hdcp->dev, "Could not load keys, %d\n", ret);
		return ret;
	}

	for (i = 0; i < tries; i++) {
		ret = dp_hdcp_authenticate(hdcp);
		if (!ret)
			break;
	}
	return ret;
}

int dp_hdcp_disable(struct dp_hdcp *hdcp)
{
	return 0;
}

int dp_hdcp_attach(struct dp_hdcp *hdcp, struct drm_connector *connector)
{
	struct drm_device *dev = connector->dev;
	int ret;

	/* HDCP is not configured for this device */
	if (!hdcp || !hdcp->parser || hdcp->parser->io.hdcp_key.len == 0) {
		drm_err(dev, "sphdcp: hdcp_key len zero\n");
		return 0;
	}

	ret = drm_connector_attach_content_protection_property(connector, false);
	if (ret) {
		drm_err(dev, "Failed to attach content protection prop %d\n", ret);
		return ret;
	}

	hdcp->dev = connector->dev;
	hdcp->connector = connector;

	return 0;
}

struct dp_hdcp *dp_hdcp_get(struct dp_parser *parser, struct drm_dp_aux *aux)
{
	struct dp_hdcp *hdcp;

	hdcp = devm_kzalloc(&parser->pdev->dev, sizeof(*hdcp), GFP_KERNEL);
	if (!hdcp)
		return ERR_PTR(-ENOMEM);

	hdcp->parser = parser;
	hdcp->aux = aux;

	return hdcp;
}