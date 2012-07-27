/* sound/soc/samsung/i2s.c
 *
 * ALSA SoC Audio Layer - Samsung I2S Controller driver
 *
 * Copyright (c) 2010 Samsung Electronics Co. Ltd.
 *	Jaswinder Singh <jassisinghbrar@gmail.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#include <linux/init.h>
#include <linux/module.h>
#include <linux/device.h>
#include <sound/core.h>
#include <sound/pcm.h>
#include <sound/pcm_params.h>
#include <sound/initval.h>
#include <sound/soc.h>
#include <linux/delay.h>
#include <linux/slab.h>
#include <linux/io.h>

#include <plat/audio.h>
#include <linux/of.h>
#include <linux/of_device.h>

#include "dma.h"
#include "idma.h"
#include "dai_plugin.h"
#include "i2s.h"
#include "hdmi_audio.h"

#define DRV_NAME "exynos-hdmi-audio"

static inline u32 hdmi_reg_read(struct hdmi_audio_context *ctx, u32 reg_id)
{
	return readl(ctx->regs + reg_id);
}

static inline void hdmi_reg_writeb(struct hdmi_audio_context *ctx,
				 u32 reg_id, u8 value)
{
	writeb(value, ctx->regs + reg_id);
}

static inline void hdmi_reg_writemask(struct hdmi_audio_context *ctx,
				 u32 reg_id, u32 value, u32 mask)
{
	u32 old = readl(ctx->regs + reg_id);
	value = (value & mask) | (old & ~mask);
	writel(value, ctx->regs + reg_id);
}

static void hdmi_set_acr(u32 freq, u8 *acr)
{
	u32 n, cts;

	switch (freq) {
	case 32000:
		n = 4096;
		cts = 27000;
		break;
	case 44100:
		n = 6272;
		cts = 30000;
		break;
	case 88200:
		n = 12544;
		cts = 30000;
		break;
	case 176400:
		n = 25088;
		cts = 30000;
		break;
	case 48000:
		n = 6144;
		cts = 27000;
		break;
	case 96000:
		n = 12288;
		cts = 27000;
		break;
	case 192000:
		n = 24576;
		cts = 27000;
		break;
	default:
		n = 0;
		cts = 0;
		break;
	}

	acr[1] = cts >> 16;
	acr[2] = cts >> 8 & 0xff;
	acr[3] = cts & 0xff;

	acr[4] = n >> 16;
	acr[5] = n >> 8 & 0xff;
	acr[6] = n & 0xff;
}

static void hdmi_reg_acr(struct hdmi_audio_context *ctx, u8 *acr)
{
	hdmi_reg_writeb(ctx, HDMI_ACR_N0, acr[6]);
	hdmi_reg_writeb(ctx, HDMI_ACR_N1, acr[5]);
	hdmi_reg_writeb(ctx, HDMI_ACR_N2, acr[4]);
	hdmi_reg_writeb(ctx, HDMI_ACR_MCTS0, acr[3]);
	hdmi_reg_writeb(ctx, HDMI_ACR_MCTS1, acr[2]);
	hdmi_reg_writeb(ctx, HDMI_ACR_MCTS2, acr[1]);
	hdmi_reg_writeb(ctx, HDMI_ACR_CTS0, acr[3]);
	hdmi_reg_writeb(ctx, HDMI_ACR_CTS1, acr[2]);
	hdmi_reg_writeb(ctx, HDMI_ACR_CTS2, acr[1]);

	hdmi_reg_writeb(ctx, HDMI_ACR_CON, 4);
}

static void hdmi_audio_i2s_init(struct device *dev)
{
	struct hdmi_audio_context *ctx = NULL;
	u32 sample_rate, bits_per_sample, frame_size_code;
	u32 data_num, bit_ch, sample_frq;
	u32 val;
	u8 acr[7];

	if (!dev) {
		dev_err(dev, "invalid device.\n");
		return;
	}

	ctx = dev_get_drvdata(dev);

	sample_rate = ctx->audio_params.sample_rate;
	bits_per_sample = ctx->audio_params.bits_per_sample;
	frame_size_code = 0;


	switch (bits_per_sample) {
	case 16:
		data_num = 1;
		bit_ch = 0;
		break;
	case 20:
		data_num = 2;
		bit_ch  = 1;
		break;
	case 24:
		data_num = 3;
		bit_ch  = 1;
		break;
	case 32:
		data_num = 1;
		bit_ch  = 2;
		break;
	default:
		data_num = 1;
		bit_ch  = 0;
		break;
	}

	hdmi_set_acr(sample_rate, acr);
	hdmi_reg_acr(ctx, acr);

	hdmi_reg_writeb(ctx, HDMI_I2S_MUX_CON, HDMI_I2S_IN_DISABLE
				| HDMI_I2S_AUD_I2S | HDMI_I2S_CUV_I2S_ENABLE
				| HDMI_I2S_MUX_ENABLE);

	hdmi_reg_writeb(ctx, HDMI_I2S_MUX_CH, HDMI_I2S_CH0_EN
			| HDMI_I2S_CH1_EN | HDMI_I2S_CH2_EN);

	hdmi_reg_writeb(ctx, HDMI_I2S_MUX_CUV, HDMI_I2S_CUV_RL_EN);

	sample_frq = (sample_rate == 44100) ? 0 :
			(sample_rate == 88200) ? 8 :
			(sample_rate == 176400) ? 0xc :
			(sample_rate == 48000) ? 2 :
			(sample_rate == 32000) ? 3 :
			(sample_rate == 96000) ? 0xa :
			(sample_rate == 192000) ? 0xe : 0x1;

	hdmi_reg_writeb(ctx, HDMI_I2S_CLK_CON, HDMI_I2S_CLK_DIS);
	hdmi_reg_writeb(ctx, HDMI_I2S_CLK_CON, HDMI_I2S_CLK_EN);

	val = hdmi_reg_read(ctx, HDMI_I2S_DSD_CON) | 0x01;
	hdmi_reg_writeb(ctx, HDMI_I2S_DSD_CON, val);

	/* Configuration I2S input ports. Configure I2S_PIN_SEL_0~4 */
	hdmi_reg_writeb(ctx, HDMI_I2S_PIN_SEL_0, HDMI_I2S_SEL_SCLK(5)
			| HDMI_I2S_SEL_LRCK(6));
	hdmi_reg_writeb(ctx, HDMI_I2S_PIN_SEL_1, HDMI_I2S_SEL_SDATA1(1)
			| HDMI_I2S_SEL_SDATA2(4));
	hdmi_reg_writeb(ctx, HDMI_I2S_PIN_SEL_2, HDMI_I2S_SEL_SDATA3(1)
			| HDMI_I2S_SEL_SDATA2(2));
	hdmi_reg_writeb(ctx, HDMI_I2S_PIN_SEL_3, HDMI_I2S_SEL_DSD(0));

	/* I2S_CON_1 & 2 */
	hdmi_reg_writeb(ctx, HDMI_I2S_CON_1, HDMI_I2S_SCLK_FALLING_EDGE
			| HDMI_I2S_L_CH_LOW_POL);
	hdmi_reg_writeb(ctx, HDMI_I2S_CON_2, HDMI_I2S_MSB_FIRST_MODE
			| HDMI_I2S_SET_BIT_CH(bit_ch)
			| HDMI_I2S_SET_SDATA_BIT(data_num)
			| HDMI_I2S_BASIC_FORMAT);

	/* Configure register related to CUV information */
	hdmi_reg_writeb(ctx, HDMI_I2S_CH_ST_0, HDMI_I2S_CH_STATUS_MODE_0
			| HDMI_I2S_2AUD_CH_WITHOUT_PREEMPH
			| HDMI_I2S_COPYRIGHT
			| HDMI_I2S_LINEAR_PCM
			| HDMI_I2S_CONSUMER_FORMAT);
	hdmi_reg_writeb(ctx, HDMI_I2S_CH_ST_1, HDMI_I2S_CD_PLAYER);
	hdmi_reg_writeb(ctx, HDMI_I2S_CH_ST_2, HDMI_I2S_SET_SOURCE_NUM(0));
	hdmi_reg_writeb(ctx, HDMI_I2S_CH_ST_3, HDMI_I2S_CLK_ACCUR_LEVEL_2
			| HDMI_I2S_SET_SMP_FREQ(sample_frq));
	hdmi_reg_writeb(ctx, HDMI_I2S_CH_ST_4,
			HDMI_I2S_ORG_SMP_FREQ_44_1
			| HDMI_I2S_WORD_LEN_MAX24_24BITS
			| HDMI_I2S_WORD_LEN_MAX_24BITS);

	hdmi_reg_writeb(ctx, HDMI_I2S_CH_ST_CON, HDMI_I2S_CH_STATUS_RELOAD);
}

static void hdmi_audio_init(struct device *dev)
{
	hdmi_audio_i2s_init(dev);
}

static void hdmi_audio_control(struct device *dev, bool onoff)
{
	struct hdmi_audio_context *ctx = NULL;
	u32 mod;

	if (!dev) {
		dev_err(dev, "invalid device.\n");
		return;
	}

	ctx = dev_get_drvdata(dev);

	mod = hdmi_reg_read(ctx, HDMI_MODE_SEL);
	if (mod & HDMI_DVI_MODE_EN)
		onoff = false;

	hdmi_reg_writeb(ctx, HDMI_AUI_CON, onoff ? 2 : 0);
	hdmi_reg_writemask(ctx, HDMI_CON_0, onoff ?
			HDMI_ASP_EN : HDMI_ASP_DIS, HDMI_ASP_MASK);
}

static int hdmi_audio_hw_params(struct device *dev,
		struct snd_pcm_substream *substream,
		struct snd_pcm_hw_params *params,
		struct snd_soc_dai *dai)
{
	struct hdmi_audio_context *ctx = NULL;
	int ret = 0;

	if (!dev) {
		dev_err(dev, "invalid device.\n");
		ret = -EINVAL;
		goto err;
	}

	ctx = dev_get_drvdata(dev);

	switch (params_channels(params)) {
	case 6:
	case 4:
	case 2:
	case 1:
		ctx->audio_params.chan_count = params_channels(params);
		break;
	default:
		dev_err(dev, "%d channels not supported\n",
				params_channels(params));
		ret = -EINVAL;
		goto err;
	}

	switch (params_format(params)) {
	case SNDRV_PCM_FORMAT_S8:
		ctx->audio_params.bits_per_sample = 8;
		break;
	case SNDRV_PCM_FORMAT_S16_LE:
		ctx->audio_params.bits_per_sample = 12;
		break;
	case SNDRV_PCM_FORMAT_S24_LE:
		ctx->audio_params.bits_per_sample = 16;
		break;
	default:
		dev_err(dev, "Format(%d) not supported\n",
				params_format(params));
		ret = -EINVAL;
		goto err;
	}

	switch (params_rate(params)) {
	case 32000:
	case 48000:
	case 96000:
	case 192000:
	case 44100:
	case 88200:
	case 176400:
		ctx->audio_params.sample_rate = params_rate(params);
		break;
	default:
		dev_err(dev, "Sampling Rate (%d) not supported\n",
				params_rate(params));
		ret = -EINVAL;
		goto err;
	}

	hdmi_audio_control(dev, false);
	hdmi_audio_init(dev);
	return ret;

err:
	hdmi_audio_control(dev, false);
	return ret;
}

static int hdmi_audio_trigger(struct device *dev,
				struct snd_pcm_substream *substream, int cmd,
				struct snd_soc_dai *dai)
{
	int err = 0;

	switch (cmd) {
	case SNDRV_PCM_TRIGGER_START:
		hdmi_audio_control(dev, true);
		break;
	case SNDRV_PCM_TRIGGER_STOP:
		hdmi_audio_control(dev, false);
		break;
	}
	return err;
}

static __devinit int hdmi_audio_probe(struct platform_device *pdev)
{
	int ret = 0;
	struct exynos_hdmi_audio_pdata *pdata;
	struct device_node *host_node = NULL;
	struct platform_device *host_pdev;
	struct i2s_dai *pri_dai = NULL;
	struct hdmi_audio_context *ctx;
	struct resource *res;

	pdata = pdev->dev.platform_data;

	host_node = of_find_node_by_name(NULL, pdata->host_dai_name);
	if (!host_node) {
		dev_err(&pdev->dev, "failed to get host dai node. name:%s\n",
			pdata->host_dai_name);
		ret = -EINVAL;
		goto err;
	}

	host_pdev = of_find_device_by_node(host_node);
	if (!host_pdev) {
		dev_err(&pdev->dev, "failed to get host pdev of host.\n");
		ret = -EINVAL;
		goto err;
	}

	pri_dai = dev_get_drvdata(&host_pdev->dev);
	if (!pri_dai) {
		dev_err(&pdev->dev, "failed to get host pri dai.\n");
		ret = -EINVAL;
		goto err;
	}

	ctx = kzalloc(sizeof(*ctx), GFP_KERNEL);
	if (!ctx) {
		dev_err(&pdev->dev, "failed to alloc common hdmi audio context.\n");
		ret = -ENOMEM;
		goto err;
	}

	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	if (!res) {
		dev_err(&pdev->dev, "failed to find registers.\n");
		ret = -ENOENT;
		goto err_mem;
	}

	ctx->regs = ioremap(res->start, resource_size(res));
	if (!ctx->regs) {
		dev_err(&pdev->dev, "failed to map registers\n");
		ret = -ENXIO;
		goto err_mem;
	}

	ctx->pdev = pdev;
	ctx->plugin.dev = &pdev->dev;
	ctx->plugin.ops.hw_params = hdmi_audio_hw_params;
	ctx->plugin.ops.trigger = hdmi_audio_trigger;
	ctx->audio_params.sample_rate = DEFAULT_RATE;
	ctx->audio_params.bits_per_sample = DEFAULT_BPS;

	ctx->pri_dai = pri_dai;
	ctx->sec_dai = pri_dai->sec_dai;
	ctx->pri_dai->plugin = &ctx->plugin;
	ctx->sec_dai->plugin = &ctx->plugin;

	dev_set_drvdata(&pdev->dev, ctx);

err_mem:
	kfree(ctx);

err:
	return ret;
}

static int __devexit hdmi_audio_remove(struct platform_device *pdev)
{
	struct hdmi_audio_context *ctx = NULL;
	int ret = 0;

	ctx = dev_get_drvdata(&pdev->dev);

	iounmap(ctx->regs);
	kfree(ctx);

	return ret;
}

static struct platform_driver hdmi_audio_driver = {
	.driver = {
		.name = DRV_NAME,
		.owner = THIS_MODULE,
	},
	.probe = hdmi_audio_probe,
	.remove = __devexit_p(hdmi_audio_remove),
};

module_platform_driver(hdmi_audio_driver);

MODULE_AUTHOR("Rahul Sharma <rahul.sharma@samsung.com>");
MODULE_DESCRIPTION("HDMI Audio Codec Plugin");
MODULE_LICENSE("GPL");
MODULE_ALIAS("platform:" DRV_NAME);
