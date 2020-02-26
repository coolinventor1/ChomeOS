// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2020, The Linux Foundation. All rights reserved.
 *
 * lpass-platform-v2.c -- ALSA SoC platform driver for QTi LPASS
 */

#include <linux/dma-mapping.h>
#include <linux/export.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <sound/pcm_params.h>
#include <linux/regmap.h>
#include <sound/soc.h>

#include "lpass-v2.h"
#include "lpass-sc7180.h"

#define DRV_NAME "lpass-platform"

struct lpass_pcm_data {
	int dma_ch;
	int i2s_port;
};

#define LPASS_PLATFORM_BUFFER_SIZE	(16 * 1024)
#define LPASS_PLATFORM_PERIODS		2

static const struct snd_pcm_hardware lpass_platform_pcm_hardware = {
	.info			=	SNDRV_PCM_INFO_MMAP |
					SNDRV_PCM_INFO_MMAP_VALID |
					SNDRV_PCM_INFO_INTERLEAVED |
					SNDRV_PCM_INFO_PAUSE |
					SNDRV_PCM_INFO_RESUME,
	.formats		=	SNDRV_PCM_FMTBIT_S16 |
					SNDRV_PCM_FMTBIT_S24 |
					SNDRV_PCM_FMTBIT_S32,
	.rates			=	SNDRV_PCM_RATE_8000_192000,
	.rate_min		=	48000,
	.rate_max		=	48000,
	.channels_min		=	2,
	.channels_max		=	2,
	.buffer_bytes_max	=	LPASS_PLATFORM_BUFFER_SIZE,
	.period_bytes_max	=	LPASS_PLATFORM_BUFFER_SIZE /
						LPASS_PLATFORM_PERIODS,
	.period_bytes_min	=	LPASS_PLATFORM_BUFFER_SIZE /
						LPASS_PLATFORM_PERIODS,
	.periods_min		=	LPASS_PLATFORM_PERIODS,
	.periods_max		=	LPASS_PLATFORM_PERIODS,
	.fifo_size		=	0,
};

static int lpass_platform_pcmops_open(struct snd_pcm_substream *substream)
{

	struct snd_pcm_runtime *runtime = substream->runtime;
	struct snd_soc_pcm_runtime *soc_runtime = substream->private_data;
	struct snd_soc_dai *cpu_dai = soc_runtime->cpu_dai;

	struct snd_soc_component *component = snd_soc_rtdcom_lookup(soc_runtime, DRV_NAME);

	struct lpass_drvdata *drvdata = snd_soc_component_get_drvdata(component);

	int ret, dma_ch =0;
	struct lpass_pcm_data *data;

	dma_ch = cpu_dai->driver->id;
	data = devm_kzalloc(soc_runtime->dev, sizeof(*data), GFP_KERNEL);
	if (!data)
		return -ENOMEM;

	drvdata->substream[dma_ch] = substream;

	switch (dma_ch) {

	case 0:
		/* Reset and Initilaize I2S0 DMA */
		if (substream->stream == SNDRV_PCM_STREAM_PLAYBACK) {

		regmap_write(drvdata->lpaif_map, LPASS_LPAIF_RDDMA_CTLa, 0x80000000);
		regmap_write(drvdata->lpaif_map, LPASS_LPAIF_RDDMA_CTLa, 0x0);
		regmap_write(drvdata->lpaif_map, LPASS_LPAIF_RDDMA_BASEa, 0x0);
		regmap_write(drvdata->lpaif_map, LPASS_LPAIF_RDDMA_BUFF_LENa, 0x3);
		regmap_write(drvdata->lpaif_map, LPASS_LPAIF_RDDMA_PER_LENa, 0x0);

		} else {

		regmap_write(drvdata->lpaif_map, LPASS_LPAIF_WRDMA_CTLa, 0x80000000);
		regmap_write(drvdata->lpaif_map, LPASS_LPAIF_WRDMA_CTLa, 0x0);
		regmap_write(drvdata->lpaif_map, LPASS_LPAIF_WRDMA_BASEa, 0x0);
		regmap_write(drvdata->lpaif_map, LPASS_LPAIF_WRDMA_BUFF_LENa, 0x0);
		regmap_write(drvdata->lpaif_map, LPASS_LPAIF_WRDMA_PER_LENa, 0x0);
		}

		break;

	case 1:
		/* Reset and Initilaize I2S1 DMA */
		regmap_write(drvdata->lpaif_map, LPASS_LPAIF_RDDMA_CTLb, 0x80000000);
		regmap_write(drvdata->lpaif_map, LPASS_LPAIF_RDDMA_CTLb, 0x0);
		regmap_write(drvdata->lpaif_map, LPASS_LPAIF_RDDMA_BASEb, 0x0);
		regmap_write(drvdata->lpaif_map, LPASS_LPAIF_RDDMA_BUFF_LENb, 0x3);
		regmap_write(drvdata->lpaif_map, LPASS_LPAIF_RDDMA_PER_LENb, 0x0);
		break;

	default:
		dev_err(soc_runtime->dev, "Invalid dma ch: %d\n", dma_ch);
		break;
	}

	data->dma_ch = dma_ch;

	snd_soc_set_runtime_hwparams(substream, &lpass_platform_pcm_hardware);

	runtime->private_data = data;
	runtime->dma_bytes = lpass_platform_pcm_hardware.buffer_bytes_max;

	ret = snd_pcm_hw_constraint_integer(runtime,
			SNDRV_PCM_HW_PARAM_PERIODS);
	if (ret < 0) {
		dev_err(soc_runtime->dev, "setting constraints failed: %d\n",
			ret);
		return -EINVAL;
	}

	snd_pcm_set_runtime_buffer(substream, &substream->dma_buffer);

	return 0;
}

static int lpass_platform_pcmops_close(struct snd_pcm_substream *substream)
{
	struct snd_pcm_runtime *runtime = substream->runtime;
	struct snd_soc_pcm_runtime *soc_runtime = substream->private_data;

	struct snd_soc_component *component = snd_soc_rtdcom_lookup(soc_runtime, DRV_NAME);

	struct lpass_drvdata *drvdata = snd_soc_component_get_drvdata(component);
	struct lpass_pcm_data *data;
	int ret;

	data = runtime->private_data;
	if (!data) {
		dev_err(soc_runtime->dev, "Invalid private data\n");
		return -1;
	}
	drvdata->substream[data->dma_ch] = NULL;

	/* Reset DMA configuration */
	switch (data->dma_ch) {

	case 0:
		if (substream->stream == SNDRV_PCM_STREAM_PLAYBACK) {
			ret = regmap_write(drvdata->lpaif_map, LPASS_LPAIF_RDDMA_CTLa,
					   0x00200000);
		} else {
			ret = regmap_write(drvdata->lpaif_map, LPASS_LPAIF_WRDMA_CTLa,
					   0x00400000);
		}
		break;
	case 1:
		ret = regmap_write(drvdata->lpaif_map, LPASS_LPAIF_RDDMA_CTLb, 0x00200000);
		break;
	default:
		dev_err(soc_runtime->dev, "Invalid dma ch: %d\n", data->dma_ch);
		break;
	}

	return 0;
}

static int lpass_platform_pcmops_hw_params(struct snd_pcm_substream *substream,
		struct snd_pcm_hw_params *params)
{
	struct snd_pcm_runtime *runtime = substream->runtime;
	struct snd_soc_pcm_runtime *soc_runtime = substream->private_data;
	struct snd_soc_component *component = snd_soc_rtdcom_lookup(soc_runtime, DRV_NAME);
	struct lpass_drvdata *drvdata = snd_soc_component_get_drvdata(component);
	struct lpass_pcm_data *data;
	int ret;

	data = runtime->private_data;
	if (!data) {
		dev_err(soc_runtime->dev, "Invalid private data\n");
		return -1;
	}
	/* Configure DMA for 16 bit stereo data from MI2S source */
	switch (data->dma_ch) {

	case 0:
		if (substream->stream == SNDRV_PCM_STREAM_PLAYBACK) {
			ret = regmap_write(drvdata->lpaif_map, LPASS_LPAIF_RDDMA_CTLa,
					   0x31100E);
		} else {
			ret = regmap_write(drvdata->lpaif_map, LPASS_LPAIF_WRDMA_CTLa,
					   0x62100E);
		}
		break;
	case 1:
		ret = regmap_write(drvdata->lpaif_map, LPASS_LPAIF_RDDMA_CTLb, 0x31200E);
		break;
	default:
		dev_err(soc_runtime->dev, "Invalid dma ch: %d\n", data->dma_ch);
		break;
	}

	return 0;
}

static int lpass_platform_pcmops_hw_free(struct snd_pcm_substream *substream)
{
	struct snd_pcm_runtime *runtime = substream->runtime;
	struct snd_soc_pcm_runtime *soc_runtime = substream->private_data;
	struct snd_soc_component *component = snd_soc_rtdcom_lookup(soc_runtime, DRV_NAME);
	struct lpass_drvdata *drvdata = snd_soc_component_get_drvdata(component);
	struct lpass_pcm_data *data;
	int ret;

	data = runtime->private_data;
	if (!data) {
		dev_err(soc_runtime->dev, "Invalid private data\n");
		return -1;
	}
	/* Reset DMA configuration */
	switch (data->dma_ch) {

	case 0:
		if (substream->stream == SNDRV_PCM_STREAM_PLAYBACK) {
			ret = regmap_write(drvdata->lpaif_map, LPASS_LPAIF_RDDMA_CTLa,
					   0x00200000);
		} else {
			ret = regmap_write(drvdata->lpaif_map, LPASS_LPAIF_WRDMA_CTLa,
					   0x00400000);
		}

		break;
	case 1:
		ret = regmap_write(drvdata->lpaif_map, LPASS_LPAIF_RDDMA_CTLb, 0x00200000);
		break;
	default:
		dev_err(soc_runtime->dev, "Invalid dma ch: %d\n", data->dma_ch);
		break;
	}
	return 0;
}

static int lpass_platform_pcmops_prepare(struct snd_pcm_substream *substream)
{

	struct snd_pcm_runtime *runtime = substream->runtime;
	struct snd_soc_pcm_runtime *soc_runtime = substream->private_data;
	struct snd_soc_component *component = snd_soc_rtdcom_lookup(soc_runtime, DRV_NAME);
	struct lpass_drvdata *drvdata = snd_soc_component_get_drvdata(component);
	struct lpass_pcm_data *data;
	int ret;

	data = runtime->private_data;
	if (!data) {
		dev_err(soc_runtime->dev, "Invalid private data\n");
		return -1;
	}

	switch (data->dma_ch) {

	case 0:
		if (substream->stream == SNDRV_PCM_STREAM_PLAYBACK) {

		ret = regmap_write(drvdata->lpaif_map,
				   LPASS_LPAIF_RDDMA_BASEa, runtime->dma_addr);

		ret = regmap_write(drvdata->lpaif_map,
				   LPASS_LPAIF_RDDMA_BUFF_LENa,
				   (snd_pcm_lib_buffer_bytes(substream) >> 2) - 1);

		ret = regmap_write(drvdata->lpaif_map,
				   LPASS_LPAIF_RDDMA_PER_LENa,
				   (snd_pcm_lib_period_bytes(substream) >> 2) - 1);

		ret = regmap_update_bits(drvdata->lpaif_map,
					 LPASS_LPAIF_RDDMA_CTLa,
					 LPAIF_DMACTL_ENABLE_MASK, LPAIF_DMACTL_ENABLE_ON);
		} else {

		ret = regmap_write(drvdata->lpaif_map,
				   LPASS_LPAIF_WRDMA_BASEa, runtime->dma_addr);

		ret = regmap_write(drvdata->lpaif_map,
				   LPASS_LPAIF_WRDMA_BUFF_LENa,
				   (snd_pcm_lib_buffer_bytes(substream) >> 2) - 1);

		ret = regmap_write(drvdata->lpaif_map,
				   LPASS_LPAIF_WRDMA_PER_LENa,
				   (snd_pcm_lib_period_bytes(substream) >> 2) - 1);

		ret = regmap_update_bits(drvdata->lpaif_map,
					 LPASS_LPAIF_WRDMA_CTLa,
					 LPAIF_DMACTL_ENABLE_MASK, LPAIF_DMACTL_ENABLE_ON);
		}
		break;
	case 1:
		ret = regmap_write(drvdata->lpaif_map,
				   LPASS_LPAIF_RDDMA_BASEb, runtime->dma_addr);

		ret = regmap_write(drvdata->lpaif_map,
				   LPASS_LPAIF_RDDMA_BUFF_LENb,
				   (snd_pcm_lib_buffer_bytes(substream) >> 2) - 1);

		ret = regmap_write(drvdata->lpaif_map,
				   LPASS_LPAIF_RDDMA_PER_LENb,
				   (snd_pcm_lib_period_bytes(substream) >> 2) - 1);

		ret = regmap_update_bits(drvdata->lpaif_map,
					 LPASS_LPAIF_RDDMA_CTLb,
					 LPAIF_DMACTL_ENABLE_MASK, LPAIF_DMACTL_ENABLE_ON);

		break;
	default:
		dev_err(soc_runtime->dev, "Invalid dma ch: %d\n", data->dma_ch);
		break;
	}


	return 0;
}

static int lpass_platform_pcmops_trigger(struct snd_pcm_substream *substream,
		int cmd)
{
	struct snd_soc_pcm_runtime *soc_runtime = substream->private_data;
	struct snd_soc_component *component = snd_soc_rtdcom_lookup(soc_runtime, DRV_NAME);
	struct lpass_drvdata *drvdata = snd_soc_component_get_drvdata(component);

	struct snd_pcm_runtime *rt = substream->runtime;
	struct lpass_pcm_data *pcm_data = rt->private_data;
	int ret;
	int ch;

	ch = pcm_data->dma_ch;

	switch (cmd) {
	case SNDRV_PCM_TRIGGER_START:
	case SNDRV_PCM_TRIGGER_RESUME:
	case SNDRV_PCM_TRIGGER_PAUSE_RELEASE:
		/* clear status before enabling interrupts */
		ret = regmap_write(drvdata->lpaif_map,
				LPASS_LPAIF_IRQ_CLEAR,
				0xFFFFFFFF);
		ret = regmap_write(drvdata->lpaif_map,
				LPASS_LPAIF_IRQ_EN,
				0xFFFFFFFF);
		if (ch == 0 && substream->stream == SNDRV_PCM_STREAM_PLAYBACK) {

			ret = regmap_update_bits(drvdata->lpaif_map,
						 LPASS_LPAIF_RDDMA_CTLa,
						 LPAIF_DMACTL_ENABLE_MASK,
						 LPAIF_DMACTL_ENABLE_ON);
		} else if (ch == 0 && substream->stream == SNDRV_PCM_STREAM_CAPTURE) {

			ret = regmap_update_bits(drvdata->lpaif_map,
						 LPASS_LPAIF_WRDMA_CTLa,
						 LPAIF_DMACTL_ENABLE_MASK,
						 LPAIF_DMACTL_ENABLE_ON);
		} else if (ch == 1) {
			ret = regmap_update_bits(drvdata->lpaif_map,
						 LPASS_LPAIF_RDDMA_CTLb,
						 LPAIF_DMACTL_ENABLE_MASK,
						 LPAIF_DMACTL_ENABLE_ON);
		} else {
			dev_err(soc_runtime->dev, "Invalid dma ch: %d\n", ch);
		}

		break;
	case SNDRV_PCM_TRIGGER_STOP:
	case SNDRV_PCM_TRIGGER_SUSPEND:
	case SNDRV_PCM_TRIGGER_PAUSE_PUSH:
		if (ch == 0 && substream->stream == SNDRV_PCM_STREAM_PLAYBACK) {
			ret = regmap_update_bits(drvdata->lpaif_map,
						 LPASS_LPAIF_RDDMA_CTLa,
						 LPAIF_DMACTL_ENABLE_MASK,
						 LPAIF_DMACTL_ENABLE_OFF);

		} else if (ch == 0 && substream->stream == SNDRV_PCM_STREAM_CAPTURE) {

			ret = regmap_update_bits(drvdata->lpaif_map,
						 LPASS_LPAIF_WRDMA_CTLa,
						 LPAIF_DMACTL_ENABLE_MASK,
						 LPAIF_DMACTL_ENABLE_OFF);
		} else if (ch == 1) {
			ret = regmap_update_bits(drvdata->lpaif_map,
						 LPASS_LPAIF_RDDMA_CTLb,
						 LPAIF_DMACTL_ENABLE_MASK,
						 LPAIF_DMACTL_ENABLE_OFF);
		} else {
			dev_err(soc_runtime->dev, "Invalid dma ch: %d\n", ch);
		}

		ret = regmap_write(drvdata->lpaif_map,
				LPASS_LPAIF_IRQ_EN,
				0x0);

		break;
	}

	return 0;
}

static snd_pcm_uframes_t lpass_platform_pcmops_pointer(
		struct snd_pcm_substream *substream)
{
	struct snd_soc_pcm_runtime *soc_runtime = substream->private_data;
	struct snd_soc_component *component = snd_soc_rtdcom_lookup(soc_runtime, DRV_NAME);
	struct lpass_drvdata *drvdata = snd_soc_component_get_drvdata(component);
	struct snd_pcm_runtime *rt = substream->runtime;
	struct lpass_pcm_data *pcm_data = rt->private_data;
	unsigned int base_addr = 0, curr_addr = 0;
	int ret, ch;

	ch = pcm_data->dma_ch;
	switch (ch) {
	case 0:
		if (substream->stream == SNDRV_PCM_STREAM_PLAYBACK) {
			ret = regmap_read(drvdata->lpaif_map,
					  LPASS_LPAIF_RDDMA_BASEa, &base_addr);

			if (ret) {
				dev_err(soc_runtime->dev,
					"error reading from rdmabase reg: %d\n", ret);
				return ret;
			}

			ret = regmap_read(drvdata->lpaif_map,
					  LPASS_LPAIF_RDDMA_CURR_ADDRa, &curr_addr);

			if (ret) {
				dev_err(soc_runtime->dev,
					"error reading from rdmacurr reg: %d\n", ret);
				return ret;
			}
		} else {
			ret = regmap_read(drvdata->lpaif_map,
					  LPASS_LPAIF_WRDMA_BASEa, &base_addr);

			if (ret) {
				dev_err(soc_runtime->dev,
					"error reading from wrdmabase reg: %d\n", ret);
				return ret;
			}

			ret = regmap_read(drvdata->lpaif_map,
					  LPASS_LPAIF_WRDMA_CURR_ADDRa, &curr_addr);

			if (ret) {
				dev_err(soc_runtime->dev,
					"error reading from wrdmacurr reg: %d\n", ret);
				return ret;
			}
		}

		break;
	case 1:
		ret = regmap_read(drvdata->lpaif_map,
				  LPASS_LPAIF_RDDMA_BASEb, &base_addr);
		if (ret) {
			dev_err(soc_runtime->dev,
				"error reading from rdmabase reg: %d\n", ret);
			return ret;
		}

		ret = regmap_read(drvdata->lpaif_map,
				 LPASS_LPAIF_RDDMA_CURR_ADDRb, &curr_addr);
		if (ret) {
			dev_err(soc_runtime->dev,
				"error reading from rdmacurr reg: %d\n", ret);
			return ret;
		}
		break;

	default:
		dev_err(soc_runtime->dev, "Invalid dma ch: %d\n", ch);
		break;
	}

	return bytes_to_frames(substream->runtime, curr_addr - base_addr);

	return 0;
}

static int lpass_platform_pcmops_mmap(struct snd_pcm_substream *substream,
		struct vm_area_struct *vma)
{

	struct snd_pcm_runtime *runtime = substream->runtime;

	return dma_mmap_coherent(substream->pcm->card->dev, vma,
			runtime->dma_area, runtime->dma_addr,
			runtime->dma_bytes);

	return 0;
}

static const struct snd_pcm_ops lpass_platform_pcm_ops = {
	.open		= lpass_platform_pcmops_open,
	.close		= lpass_platform_pcmops_close,
	.ioctl		= snd_pcm_lib_ioctl,
	.hw_params	= lpass_platform_pcmops_hw_params,
	.hw_free	= lpass_platform_pcmops_hw_free,
	.prepare	= lpass_platform_pcmops_prepare,
	.trigger	= lpass_platform_pcmops_trigger,
	.pointer	= lpass_platform_pcmops_pointer,
	.mmap		= lpass_platform_pcmops_mmap,
};

static irqreturn_t lpass_dma_interrupt_handler(
			struct snd_pcm_substream *substream,
			struct lpass_drvdata *drvdata,
			int chan, u32 interrupts)
{

	struct snd_soc_pcm_runtime *soc_runtime = substream->private_data;
	irqreturn_t ret = IRQ_NONE;
	int rv;

	if (interrupts & LPAIF_IRQ_PER(chan) || (interrupts & (1<<15))) {

		rv = regmap_write(drvdata->lpaif_map,
				LPASS_LPAIF_IRQ_CLEAR,
				LPAIF_IRQ_PER(chan));
		if (rv) {
			dev_err(soc_runtime->dev,
				"error writing to irqclear reg: %d\n", rv);
			return IRQ_NONE;
		}
		snd_pcm_period_elapsed(substream);
		ret = IRQ_HANDLED;
	}

	if (interrupts & LPAIF_IRQ_XRUN(chan) || (interrupts & (1<<16))) {

		rv = regmap_write(drvdata->lpaif_map,
				LPASS_LPAIF_IRQ_CLEAR,
				LPAIF_IRQ_XRUN(chan));
		if (rv) {
			dev_err(soc_runtime->dev,
				"error writing to irqclear reg: %d\n", rv);
			return IRQ_NONE;
		}
		dev_warn(soc_runtime->dev, "xrun warning\n");
		snd_pcm_stop_xrun(substream);
		ret = IRQ_HANDLED;
	}

	if (interrupts & LPAIF_IRQ_ERR(chan) || (interrupts & (1<<17))) {

		rv = regmap_write(drvdata->lpaif_map,
				LPASS_LPAIF_IRQ_CLEAR,
				LPAIF_IRQ_ERR(chan));
		if (rv) {
			dev_err(soc_runtime->dev,
				"error writing to irqclear reg: %d\n", rv);
			return IRQ_NONE;
		}
		dev_err(soc_runtime->dev, "bus access error\n");
		snd_pcm_stop(substream, SNDRV_PCM_STATE_DISCONNECTED);
		ret = IRQ_HANDLED;
	}

	return ret;
}

static irqreturn_t lpass_platform_lpaif_irq(int irq, void *data)
{

	struct lpass_drvdata *drvdata = data;
	unsigned int irqs;
	int rv, chan;

	rv = regmap_read(drvdata->lpaif_map,
			LPASS_LPAIF_IRQ_STAT, &irqs);
	if (rv) {
		pr_err("error reading from irqstat reg: %d\n", rv);
		return IRQ_NONE;
	}

	/* Handle per channel interrupts */
	for (chan = 0; chan < LPASS_MAX_DMA_CHANNELS; chan++) {
		if (drvdata->substream[chan]) {
			rv = lpass_dma_interrupt_handler(
						drvdata->substream[chan],
						drvdata, chan, irqs);
			if (rv != IRQ_HANDLED)
				return rv;
		}
	}

	return IRQ_HANDLED;
}

static int lpass_platform_pcm_new(struct snd_soc_pcm_runtime *soc_runtime)
{
	struct snd_pcm *pcm = soc_runtime->pcm;
	struct snd_pcm_substream *psubstream, *csubstream;
	struct snd_soc_component *component = snd_soc_rtdcom_lookup(soc_runtime, DRV_NAME);
	int ret = -EINVAL;
	size_t size = lpass_platform_pcm_hardware.buffer_bytes_max;

	psubstream = pcm->streams[SNDRV_PCM_STREAM_PLAYBACK].substream;
	if (psubstream) {
		ret = snd_dma_alloc_pages(SNDRV_DMA_TYPE_DEV,
					component->dev,
					size, &psubstream->dma_buffer);
		if (ret) {
			dev_err(soc_runtime->dev, "Cannot allocate buffer(s)\n");
			return ret;
		}
	}

	csubstream = pcm->streams[SNDRV_PCM_STREAM_CAPTURE].substream;
	if (csubstream) {
		ret = snd_dma_alloc_pages(SNDRV_DMA_TYPE_DEV,
					component->dev,
					size, &csubstream->dma_buffer);
		if (ret) {
			dev_err(soc_runtime->dev, "Cannot allocate buffer(s)\n");
			if (psubstream)
				snd_dma_free_pages(&psubstream->dma_buffer);
			return ret;
		}

	}

	return 0;
}

static void lpass_platform_pcm_free(struct snd_pcm *pcm)
{
	struct snd_pcm_substream *substream;
	int i;

	for (i = 0; i < ARRAY_SIZE(pcm->streams); i++) {
		substream = pcm->streams[i].substream;
		if (substream) {
			snd_dma_free_pages(&substream->dma_buffer);
			substream->dma_buffer.area = NULL;
			substream->dma_buffer.addr = 0;
		}
	}
}

static const struct snd_soc_component_driver lpass_component_driver = {
	.name		= DRV_NAME,
	.pcm_new	= lpass_platform_pcm_new,
	.pcm_free	= lpass_platform_pcm_free,
	.ops		= &lpass_platform_pcm_ops,
};

int qcom_lpass_platform_register(struct platform_device *pdev)
{
	struct lpass_drvdata *drvdata = platform_get_drvdata(pdev);
	int ret;

	drvdata->lpaif_irq = platform_get_irq_byname(pdev, "lpass-irq-lpaif");
	if (drvdata->lpaif_irq < 0) {
		dev_err(&pdev->dev, "error getting irq handle: %d\n",
			drvdata->lpaif_irq);
		return -ENODEV;
	}

	ret = regmap_write(drvdata->lpaif_map, LPASS_LPAIF_IRQ_EN, 0);
	if (ret) {
		dev_err(&pdev->dev, "error writing to irqen reg: %d\n", ret);
		return ret;
	}


	ret = devm_request_irq(&pdev->dev, drvdata->lpaif_irq,
			lpass_platform_lpaif_irq, IRQF_TRIGGER_HIGH,
			"lpass-irq-lpaif", drvdata);
	if (ret) {
		dev_err(&pdev->dev, "irq request failed: %d\n", ret);
		return ret;
	}

	return devm_snd_soc_register_component(&pdev->dev,
			&lpass_component_driver, NULL, 0);
}
EXPORT_SYMBOL_GPL(qcom_lpass_platform_register);

MODULE_DESCRIPTION("QTi LPASS V2 Platform Driver");
MODULE_LICENSE("GPL v2");
