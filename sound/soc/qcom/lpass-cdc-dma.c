// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2021 The Linux Foundation. All rights reserved.
 *
 * lpass-cdc-dma.c -- ALSA SoC WCD -CPU DAI driver for QTi LPASS WCD
 */

#include <linux/clk.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <sound/pcm_params.h>
#include <linux/regmap.h>
#include <sound/soc.h>
#include <sound/soc-dai.h>
//#include <dt-bindings/sound/qcom,lpass.h>
#include "lpass-lpaif-reg.h"
#include "lpass.h"
#include "common.h"

static int __lpass_platform_codec_intf_init(struct snd_soc_dai *dai,
					 struct snd_pcm_substream *substream)
{
	struct snd_soc_pcm_runtime *soc_runtime = asoc_substream_to_rtd(substream);
	struct snd_soc_dai *cpu_dai = asoc_rtd_to_cpu(soc_runtime, 0);
	struct lpass_data *drvdata = snd_soc_dai_get_drvdata(dai);
	struct snd_pcm_runtime *rt = substream->runtime;
	struct lpass_pcm_data *pcm_data = rt->private_data;
	struct lpass_variant *v = drvdata->variant;
	struct lpaif_dmactl *dmactl;
	struct regmap *map;
	int dir = substream->stream;
	int ret, id;
	unsigned int dai_id = cpu_dai->driver->id;

	if (dir ==  SNDRV_PCM_STREAM_PLAYBACK) {
		dmactl = drvdata->rxtx_rd_dmactl;
		map = drvdata->rxtx_lpaif_map;
		id = pcm_data->dma_ch;
	} else {
		if(dai_id == LPASS_CDC_DMA_TX3) {
			dmactl = drvdata->rxtx_wr_dmactl;
			map = drvdata->rxtx_lpaif_map;
			id = pcm_data->dma_ch - v->rxtx_wrdma_channel_start;
		} else if(dai_id == LPASS_CDC_DMA_VA_TX0) {
			dmactl = drvdata->va_wr_dmactl;
			map = drvdata->va_lpaif_map;
			id = pcm_data->dma_ch - v->va_wrdma_channel_start;
		}
	}

	if (dir ==  SNDRV_PCM_STREAM_PLAYBACK) {
		ret = regmap_fields_write(dmactl->codec_intf, id, LPASS_CDC_DMA_RX0_INTERFACE);
		if (ret) {
			dev_err(soc_runtime->dev,
				"error writing to rdmactl reg: %d\n", ret);
			return ret;
		}
	    ret = regmap_fields_write(dmactl->codec_fs_sel, id, 0x0);
		if (ret) {
			dev_err(soc_runtime->dev,
				"error writing to rdmactl reg: %d\n", ret);
			return ret;
		}
		ret = regmap_fields_write(dmactl->codec_fs_delay, id, 0x0);
		if (ret) {
			dev_err(soc_runtime->dev,
				"error writing to rdmactl codec_fs_delay reg field: %d\n", ret);
			return ret;
		}
		ret = regmap_fields_write(dmactl->codec_pack, id, 0x1);
		if (ret) {
			dev_err(soc_runtime->dev,
				"error writing to rdmactl codec_pack reg field: %d\n", ret);
			return ret;
		}
		ret = regmap_fields_write(dmactl->codec_enable, id, LPAIF_DMACTL_ENABLE_ON);
		if (ret) {
			dev_err(soc_runtime->dev,
				"error writing to rdmactl reg: %d\n", ret);
			return ret;
		}

	}else {
		ret = regmap_fields_write(dmactl->codec_intf, id, LPASS_CDC_DMA_INTERFACE(dai_id));
		if (ret) {
			dev_err(soc_runtime->dev,
				"error writing to wrdmactl codec_intf reg field: %d\n", ret);
			return ret;
		}
	    ret = regmap_fields_write(dmactl->codec_fs_sel, id, 0x0);
		if (ret) {
			dev_err(soc_runtime->dev,
				"error writing to wrdmactl codec_fs_sel reg field: %d\n", ret);
			return ret;
		}
		ret = regmap_fields_write(dmactl->codec_fs_delay, id, 0x0);
		if (ret) {
			dev_err(soc_runtime->dev,
				"error writing to wrdmactl codec_fs_delay reg field: %d\n", ret);
			return ret;
		}
		ret = regmap_fields_write(dmactl->codec_pack, id, 0x1);
		if (ret) {
			dev_err(soc_runtime->dev,
				"error writing to wrdmactl codec_pack reg field: %d\n", ret);
			return ret;
		}
		ret = regmap_fields_write(dmactl->codec_enable, id, LPAIF_DMACTL_ENABLE_ON);
		if (ret) {
			dev_err(soc_runtime->dev,
				"error writing to wrdmactl codec_enable reg field: %d\n", ret);
			return ret;
		}
	}

	return 0;
}

int asoc_qcom_lpass_wcd_dai_probe(struct snd_soc_dai *dai)
{
	/* ensure audio hardware is disabled */

	return 0;
}
EXPORT_SYMBOL_GPL(asoc_qcom_lpass_wcd_dai_probe);


static int lpass_wcd_daiops_set_sysclk(struct snd_soc_dai *dai, int clk_id,
		unsigned int freq, int dir)
{

	return 0;
}


static int lpass_wcd_daiops_startup(struct snd_pcm_substream *substream,
		struct snd_soc_dai *dai)
{
	struct lpass_data *drvdata = snd_soc_dai_get_drvdata(dai);
	int ret = 0, i;

	for(i = 0; i < drvdata->cdc_num_clks; i++) {
		ret = clk_prepare_enable(drvdata->cdc_dma_clks[i]);
		if (ret) {
			dev_err(dai->dev, "error in enabling cdc dma clks: %d\n", ret);
			return ret;
		}
	}

	return 0;
}

static void lpass_wcd_daiops_shutdown(struct snd_pcm_substream *substream,
		struct snd_soc_dai *dai)
{

	int i;
	struct lpass_data *drvdata = snd_soc_dai_get_drvdata(dai);

	for(i = 0; i < drvdata->cdc_num_clks; i++) {
		clk_disable_unprepare(drvdata->cdc_dma_clks[i]);
	}
}


static int lpass_wcd_daiops_hw_params(struct snd_pcm_substream *substream,
		struct snd_pcm_hw_params *params, struct snd_soc_dai *dai)
{
	unsigned int ret = 0;
	unsigned int regval;
	unsigned int channels = params_channels(params);
	struct snd_soc_pcm_runtime *soc_runtime = asoc_substream_to_rtd(substream);
	struct snd_soc_dai *cpu_dai = asoc_rtd_to_cpu(soc_runtime, 0);
	struct lpaif_dmactl *dmactl;
	struct lpass_data *drvdata = snd_soc_dai_get_drvdata(dai);
	struct snd_pcm_runtime *rt = substream->runtime;
	struct lpass_pcm_data *pcm_data = rt->private_data;
	struct lpass_variant *v = drvdata->variant;
	struct regmap *map;
	int dir = substream->stream;
	int id;
	unsigned int dai_id = cpu_dai->driver->id;

	if (dir ==  SNDRV_PCM_STREAM_PLAYBACK) {
		dmactl = drvdata->rxtx_rd_dmactl;
		map = drvdata->rxtx_lpaif_map;
		id = pcm_data->dma_ch;
	} else {
		if(dai_id == LPASS_CDC_DMA_TX3) {
			dmactl = drvdata->rxtx_wr_dmactl;
			map = drvdata->rxtx_lpaif_map;
			id = pcm_data->dma_ch - v->rxtx_wrdma_channel_start;
		} else if(dai_id == LPASS_CDC_DMA_VA_TX0) {
			dmactl = drvdata->va_wr_dmactl;
			map = drvdata->va_lpaif_map;
			id = pcm_data->dma_ch - v->va_wrdma_channel_start;
		}
	}

	switch (channels) {
	case 1:
		regval = LPASS_CDC_DMA_INTF_ONE_CHANNEL;
		break;
	case 2:
		regval = LPASS_CDC_DMA_INTF_TWO_CHANNEL;
		break;
	case 4:
		regval = LPASS_CDC_DMA_INTF_FOUR_CHANNEL;
		break;
	case 6:
		regval = LPASS_CDC_DMA_INTF_SIX_CHANNEL;
		break;
	case 8:
		regval = LPASS_CDC_DMA_INTF_EIGHT_CHANNEL;
		break;
	default:
		dev_err(soc_runtime->dev, "invalid PCM config given: ch=%u, regval[%0X]\n", channels);
		return -EINVAL;
	}

	ret = regmap_fields_write(dmactl->codec_channel, id, regval);
	if (ret) {
		dev_err(soc_runtime->dev,
			"error writing to rdmactl codec_channel reg field: %d\n", ret);
		return ret;
	}
	return ret;
}


static int lpass_wcd_daiops_trigger(struct snd_pcm_substream *substream,
		int cmd, struct snd_soc_dai *dai)
{

	struct snd_soc_pcm_runtime *soc_runtime = asoc_substream_to_rtd(substream);
	struct snd_soc_dai *cpu_dai = asoc_rtd_to_cpu(soc_runtime, 0);
	struct lpass_data *drvdata = snd_soc_dai_get_drvdata(dai);
	struct snd_pcm_runtime *rt = substream->runtime;
	struct lpass_pcm_data *pcm_data = rt->private_data;
	struct lpass_variant *v = drvdata->variant;
	int dir = substream->stream;
	struct lpaif_dmactl *dmactl;
	struct regmap *map;
	unsigned int dai_id = cpu_dai->driver->id;
	int ret = 0, id;

	if (dir ==  SNDRV_PCM_STREAM_PLAYBACK) {
		dmactl = drvdata->rxtx_rd_dmactl;
		map = drvdata->rxtx_lpaif_map;
		id = pcm_data->dma_ch;
	} else {
		if(dai_id == LPASS_CDC_DMA_TX3) {
			dmactl = drvdata->rxtx_wr_dmactl;
			map = drvdata->rxtx_lpaif_map;
			id = pcm_data->dma_ch - v->rxtx_wrdma_channel_start;
		} else if(dai_id == LPASS_CDC_DMA_VA_TX0) {
			dmactl = drvdata->va_wr_dmactl;
			map = drvdata->va_lpaif_map;
			id = pcm_data->dma_ch - v->va_wrdma_channel_start;
		}
	}
	switch (cmd) {
	case SNDRV_PCM_TRIGGER_START:
	case SNDRV_PCM_TRIGGER_RESUME:
	case SNDRV_PCM_TRIGGER_PAUSE_RELEASE:
		__lpass_platform_codec_intf_init(dai, substream);
		break;
	case SNDRV_PCM_TRIGGER_STOP:
	case SNDRV_PCM_TRIGGER_SUSPEND:
	case SNDRV_PCM_TRIGGER_PAUSE_PUSH:
		ret = regmap_fields_write(dmactl->codec_enable, id, LPAIF_DMACTL_ENABLE_OFF);
		if (ret) {
			dev_err(soc_runtime->dev,
				"error writing to rdmactl reg: %d\n", ret);
			return ret;
		}

		break;
	}
	return ret;
}

const struct snd_soc_dai_ops asoc_qcom_lpass_wcd_dai_ops = {
	.set_sysclk	= lpass_wcd_daiops_set_sysclk,
	.startup	= lpass_wcd_daiops_startup,
	.shutdown	= lpass_wcd_daiops_shutdown,
	.hw_params	= lpass_wcd_daiops_hw_params,
	.trigger	= lpass_wcd_daiops_trigger,
};
EXPORT_SYMBOL_GPL(asoc_qcom_lpass_wcd_dai_ops);

MODULE_DESCRIPTION("QTi LPASS CDC DMA Driver");
MODULE_LICENSE("GPL v2");



