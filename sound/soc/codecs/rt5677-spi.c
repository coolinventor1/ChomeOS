/*
 * rt5677-spi.c  --  RT5677 ALSA SoC audio codec driver
 *
 * Copyright 2013 Realtek Semiconductor Corp.
 * Author: Oder Chiou <oder_chiou@realtek.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#include <linux/module.h>
#include <linux/input.h>
#include <linux/spi/spi.h>
#include <linux/device.h>
#include <linux/init.h>
#include <linux/delay.h>
#include <linux/interrupt.h>
#include <linux/irq.h>
#include <linux/slab.h>
#include <linux/gpio.h>
#include <linux/sched.h>
#include <linux/kthread.h>
#include <linux/uaccess.h>
#include <linux/miscdevice.h>
#include <linux/regulator/consumer.h>
#include <linux/pm_qos.h>
#include <linux/sysfs.h>
#include <linux/clk.h>
#include <linux/firmware.h>
#include <linux/acpi.h>

#include <sound/soc.h>

#include "rt5677-spi.h"

#define SPI_BURST_LEN		240
#define SPI_HEADER		5
#define SPI_READ_FREQ		1000000

#define RT5677_SPI_WRITE_BURST	0x5
#define RT5677_SPI_READ_BURST	0x4
#define RT5677_SPI_WRITE_32	0x3
#define RT5677_SPI_READ_32	0x2
#define RT5677_SPI_WRITE_16	0x1
#define RT5677_SPI_READ_16	0x0

#define RT5677_MIC_BUF_ADDR	0x60030000
#define RT5677_MODEL_ADDR	0x5FFC9800
#define RT5677_MIC_BUF_BYTES	0x20000

static struct spi_device *g_spi;
static DEFINE_MUTEX(spi_mutex);

struct rt5677_dsp {
	bool data_ready;
	unsigned int read_offset;
	u8 spi_read_buf[RT5677_MIC_BUF_BYTES];
};

static const struct snd_pcm_hardware rt5677_spi_pcm_hardware = {
	.info			= SNDRV_PCM_INFO_MMAP |
				  SNDRV_PCM_INFO_MMAP_VALID |
				  SNDRV_PCM_INFO_INTERLEAVED |
				  SNDRV_PCM_INFO_NO_PERIOD_WAKEUP,
	.formats		= SNDRV_PCM_FMTBIT_S16_LE,
	.period_bytes_min	= PAGE_SIZE,
	.period_bytes_max	= RT5677_MIC_BUF_BYTES / 2,
	.periods_min		= 2,
	.periods_max		= 2,
	.channels_min		= 1,
	.channels_max		= 1,
	.buffer_bytes_max	= RT5677_MIC_BUF_BYTES,
};

static int rt5677_spi_dai_hw_params(struct snd_pcm_substream *substream,
	struct snd_pcm_hw_params *params, struct snd_soc_dai *dai)
{
	printk(KERN_INFO "\x1b[32m[%d:%s:%s]\x1b[0m\n", current->pid, current->comm, __func__);
	return 0;
}

static struct snd_soc_dai_ops rt5677_spi_dai_ops = {
	.hw_params = rt5677_spi_dai_hw_params,
};

static struct snd_soc_dai_driver rt5677_spi_dai = {
	.name = "rt5677-dspread",
	.id = 0,
	.capture = {
		.stream_name = "DSP Capture",
		.channels_min = 1,
		.channels_max = 1,
		.rates = SNDRV_PCM_RATE_16000,
		.formats = SNDRV_PCM_FMTBIT_S16_LE,
	},
	.ops = &rt5677_spi_dai_ops,
};

/* PCM for streaming audio from the DSP buffer */
static int rt5677_spi_pcm_open(struct snd_pcm_substream *substream)
{
	struct snd_soc_pcm_runtime *rtd = substream->private_data;
	struct rt5677_dsp *rt5677_dsp =
		snd_soc_platform_get_drvdata(rtd->platform);
	printk(KERN_INFO "\x1b[32m[%d:%s:%s]\x1b[0m\n", current->pid, current->comm, __func__);
	snd_soc_set_runtime_hwparams(substream, &rt5677_spi_pcm_hardware);
	rt5677_dsp->data_ready = false;
	rt5677_dsp->read_offset = 0;

	return 0;
}

// TODO(dgreid) - set read_offset to and data_ready to 1 in wake irq.

static unsigned int rt5677_mic_write_offset(void)
{
	u32 mic_write_offset;
	int ret;

	/* Grab the first 4 bytes that hold the write pointer on the
	 * dsp, and check to make sure that it points somewhere inside the
	 * buffer.
	 */
	ret = rt5677_spi_read(RT5677_MIC_BUF_ADDR, (u8 *)&mic_write_offset, 4);
	if (ret)
		return 0;

	mic_write_offset = le32_to_cpu(mic_write_offset);

	if (mic_write_offset < sizeof(u32) ||
	    mic_write_offset >= RT5677_MIC_BUF_BYTES)
		return 0;

	return mic_write_offset;
}

static snd_pcm_uframes_t rt5677_spi_pcm_pointer(
		struct snd_pcm_substream *substream)
{
	struct snd_soc_pcm_runtime *rtd = substream->private_data;
	struct rt5677_dsp *rt5677_dsp =
		snd_soc_platform_get_drvdata(rtd->platform);

	printk(KERN_INFO "\x1b[32m[%d:%s:%s]\x1b[0m\n", current->pid, current->comm, __func__);
	if (!rt5677_dsp->data_ready)
		return 0;

	return rt5677_mic_write_offset();
}

static int rt5677_spi_pcm_copy(struct snd_pcm_substream *substream, int channel,
			       snd_pcm_uframes_t pos, void __user *buf,
			       snd_pcm_uframes_t count)
{
	struct snd_pcm_runtime *runtime = substream->runtime;
	struct snd_soc_pcm_runtime *rtd = substream->private_data;
	struct rt5677_dsp *rt5677_dsp =
		snd_soc_platform_get_drvdata(rtd->platform);
	unsigned int bytes_read;
	unsigned int bytes_avail;
	unsigned int mic_write_offset;
	int ret;

	printk(KERN_INFO "\x1b[32m[%d:%s:%s]\x1b[0m\n", current->pid, current->comm, __func__);

	if (!rt5677_dsp->data_ready)
		return 0;

	bytes_read = frames_to_bytes(runtime, count);

	mic_write_offset = rt5677_mic_write_offset();

	if (mic_write_offset > rt5677_dsp->read_offset)
		bytes_avail = mic_write_offset - rt5677_dsp->read_offset;
	else
		bytes_avail = RT5677_MIC_BUF_BYTES - rt5677_dsp->read_offset;

	bytes_read = min(bytes_read, bytes_avail);

	printk(KERN_ERR "%s %d %u\n", __func__, channel, bytes_read);
	ret = rt5677_spi_read(RT5677_MIC_BUF_ADDR + rt5677_dsp->read_offset,
			      rt5677_dsp->spi_read_buf, bytes_read);
	if (ret)
		return ret;

	ret = copy_to_user(buf, rt5677_dsp->spi_read_buf, bytes_read);
	if (ret < 0)
		return ret;

	rt5677_dsp->read_offset += bytes_read;
	if (rt5677_dsp->read_offset >= RT5677_MIC_BUF_BYTES)
		rt5677_dsp->read_offset %= RT5677_MIC_BUF_BYTES;

	return bytes_to_frames(runtime, bytes_read);
}

static int rt5677_spi_pcm_mmap(struct snd_pcm_substream *substream,
		struct vm_area_struct *vma)
{
	printk(KERN_INFO "\x1b[32m[%d:%s:%s]\x1b[0m\n", current->pid, current->comm, __func__);

	return 0;
}

static int rt5677_spi_hw_params(struct snd_pcm_substream *substream,
			       struct snd_pcm_hw_params *hw_params)
{
	/* runtime->dma_bytes has to be set manually to allow mmap */
	substream->runtime->dma_bytes = params_buffer_bytes(hw_params);
	printk(KERN_INFO "\x1b[32m[%d:%s:%s]%zu\x1b[0m\n", current->pid, current->comm, __func__,
			substream->runtime->dma_bytes);
	return 0;

}

static struct snd_pcm_ops rt5677_spi_pcm_ops = {
	.open		= rt5677_spi_pcm_open,
	.pointer	= rt5677_spi_pcm_pointer,
	.copy		= rt5677_spi_pcm_copy,
	.mmap		= rt5677_spi_pcm_mmap,
	.hw_params	= rt5677_spi_hw_params,
};

static int rt5677_spi_pcm_probe(struct snd_soc_platform *platform)
{
	struct rt5677_dsp *rt5677_dsp;

	rt5677_dsp =
		devm_kzalloc(platform->dev, sizeof(*rt5677_dsp), GFP_KERNEL);
	snd_soc_platform_set_drvdata(platform, rt5677_dsp);

	return 0;
}

static struct snd_soc_platform_driver rt5677_spi_platform = {
	.probe = rt5677_spi_pcm_probe,
//	.remove = sst_byt_pcm_remove,
	.ops = &rt5677_spi_pcm_ops,
//	.pcm_new = sst_byt_pcm_new,
//	.pcm_free = sst_byt_pcm_free,
};

static const struct snd_soc_component_driver rt5677_spi_dai_component = {
	.name		= "rt5677-spi-dai",
};

/* Read DSP memory using SPI. Addr and len have to be multiples of 16-bits. */
int rt5677_spi_read(u32 addr, u8 *rx_data, size_t len)
{
	unsigned int i, end, offset = 0;
	int status = 0;
	struct spi_transfer t[2];
	struct spi_message m;
	u8 *rx_buf;
	u8 buf[SPI_BURST_LEN + SPI_HEADER + 4];
	u8 spi_cmd;

	if (!g_spi)
		return -ENODEV;

	rx_buf = buf + SPI_HEADER + 4;
	memset(t, 0, sizeof(t));
	t[0].tx_buf = buf;
	t[0].len = SPI_HEADER + 4;
	t[0].speed_hz = SPI_READ_FREQ;
	t[1].rx_buf = rx_buf;
	t[1].speed_hz = SPI_READ_FREQ;
	spi_message_init(&m);
	spi_message_add_tail(&t[0], &m);
	spi_message_add_tail(&t[1], &m);

	while (offset < len) {
		switch ((addr + offset) & 0x7) {
		case 4:
			spi_cmd = RT5677_SPI_READ_32;
			end = 4;
			break;
		case 2:
		case 6:
			spi_cmd = RT5677_SPI_READ_16;
			end = 2;
			break;
		case 0:
			spi_cmd = RT5677_SPI_READ_BURST;
			if (offset + SPI_BURST_LEN <= len)
				end = SPI_BURST_LEN;
			else {
				end = len - offset;
				end = (((end - 1) >> 3) + 1) << 3;
			}
			break;
		default:
			pr_err("Bad section alignment\n");
			return -EACCES;
		}

		buf[0] = spi_cmd;
		buf[1] = ((addr + offset) & 0xff000000) >> 24;
		buf[2] = ((addr + offset) & 0x00ff0000) >> 16;
		buf[3] = ((addr + offset) & 0x0000ff00) >> 8;
		buf[4] = ((addr + offset) & 0x000000ff) >> 0;

		t[1].len = end;

		mutex_lock(&spi_mutex);
		status |= spi_sync(g_spi, &m);
		mutex_unlock(&spi_mutex);

		if (spi_cmd == RT5677_SPI_READ_BURST) {
			for (i = 0; i < end; i += 8) {
				rx_data[offset + i + 0] = rx_buf[i + 7];
				rx_data[offset + i + 1] = rx_buf[i + 6];
				rx_data[offset + i + 2] = rx_buf[i + 5];
				rx_data[offset + i + 3] = rx_buf[i + 4];
				rx_data[offset + i + 4] = rx_buf[i + 3];
				rx_data[offset + i + 5] = rx_buf[i + 2];
				rx_data[offset + i + 6] = rx_buf[i + 1];
				rx_data[offset + i + 7] = rx_buf[i + 0];
			}
		} else {
			for (i = 0; i < end; i++)
				rx_data[offset + i] = rx_buf[end - i - 1];
		}

		offset += end;
	}

	return status;
}
EXPORT_SYMBOL_GPL(rt5677_spi_read);

int rt5677_spi_write(u32 addr, const u8 *txbuf, size_t len)
{
	unsigned int i, end, offset = 0;
	int status = 0;
	u8 write_buf[SPI_BURST_LEN + SPI_HEADER + 1];
	u8 spi_cmd;

	if (!g_spi)
		return -ENODEV;

	while (offset < len) {
		switch ((addr + offset) & 0x7) {
		case 4:
			spi_cmd = RT5677_SPI_WRITE_32;
			end = 4;
			break;
		case 2:
		case 6:
			spi_cmd = RT5677_SPI_WRITE_16;
			end = 2;
			break;
		case 0:
			spi_cmd = RT5677_SPI_WRITE_BURST;
			if (offset + SPI_BURST_LEN <= len)
				end = SPI_BURST_LEN;
			else {
				end = len - offset;
				end = (((end - 1) >> 3) + 1) << 3;
			}
			break;
		default:
			pr_err("Bad section alignment\n");
			return -EACCES;
		}

		write_buf[0] = spi_cmd;
		write_buf[1] = ((addr + offset) & 0xff000000) >> 24;
		write_buf[2] = ((addr + offset) & 0x00ff0000) >> 16;
		write_buf[3] = ((addr + offset) & 0x0000ff00) >> 8;
		write_buf[4] = ((addr + offset) & 0x000000ff) >> 0;

		if (spi_cmd == RT5677_SPI_WRITE_BURST) {
			for (i = 0; i < end; i += 8) {
				write_buf[i + 12] = txbuf[offset + i + 0];
				write_buf[i + 11] = txbuf[offset + i + 1];
				write_buf[i + 10] = txbuf[offset + i + 2];
				write_buf[i +  9] = txbuf[offset + i + 3];
				write_buf[i +  8] = txbuf[offset + i + 4];
				write_buf[i +  7] = txbuf[offset + i + 5];
				write_buf[i +  6] = txbuf[offset + i + 6];
				write_buf[i +  5] = txbuf[offset + i + 7];
			}
		} else {
			unsigned int j = end + (SPI_HEADER - 1);
			for (i = 0; i < end; i++, j--) {
				if (offset + i < len)
					write_buf[j] = txbuf[offset + i];
				else
					write_buf[j] = 0;
			}
		}
		write_buf[end + SPI_HEADER] = spi_cmd;

		mutex_lock(&spi_mutex);
		status |= spi_write(g_spi, write_buf, end + SPI_HEADER + 1);
		mutex_unlock(&spi_mutex);

		offset += end;
	}

	return status;
}
EXPORT_SYMBOL_GPL(rt5677_spi_write);

void rt5677_spi_hotword_detected(void)
{
	struct snd_soc_platform *platform;
	struct rt5677_dsp *rt5677_dsp;
	if (!g_spi)
		return;
	platform = snd_soc_lookup_platform(&g_spi->dev);
	if (!platform) {
		dev_err(&g_spi->dev, "Can't get snd_soc_platform\n");
		return;
	}
	rt5677_dsp = snd_soc_platform_get_drvdata(platform);
	if (!rt5677_dsp) {
		dev_err(&g_spi->dev, "Can't get rt5677_dsp\n");
		return;
	}

	rt5677_dsp->read_offset = 0;
	rt5677_dsp->data_ready = true;
	dev_info(&g_spi->dev, "Hotword detected\n");
}
EXPORT_SYMBOL_GPL(rt5677_spi_hotword_detected);

static int rt5677_spi_probe(struct spi_device *spi)
{
	int ret;

	printk(KERN_INFO "\x1b[32m[%d:%s:%s]\x1b[0m\n", current->pid, current->comm, __func__);

	g_spi = spi;

	printk(KERN_ERR "dg-- asdf spi probe\n");

	ret = snd_soc_register_platform(&spi->dev, &rt5677_spi_platform);
	if (ret < 0) {
		dev_err(&spi->dev, "Failed to register platform.\n");
		goto err_plat;
	}
	else
		dev_err(&spi->dev, "register platform success.\n");

	ret = snd_soc_register_component(&spi->dev, &rt5677_spi_dai_component,
					 &rt5677_spi_dai, 1);
	if (ret < 0)
		goto err_comp;
	else
		dev_err(&spi->dev, "register component success.\n");

	return 0;

err_comp:
	snd_soc_unregister_platform(&spi->dev);
err_plat:
	return ret;
}

static int rt5677_spi_remove(struct spi_device *spi)
{
	snd_soc_unregister_component(&spi->dev);
	snd_soc_unregister_platform(&spi->dev);
	return 0;
}

#ifdef CONFIG_ACPI
static const struct acpi_device_id rt5677_spi_acpi_id[] = {
	{ "RT5677AA", 0 },
	{ }
};
MODULE_DEVICE_TABLE(acpi, rt5677_spi_acpi_id);
#endif

static struct spi_driver rt5677_spi_driver = {
	.driver = {
		.name = "rt5677spi",
		.owner = THIS_MODULE,
		.acpi_match_table = ACPI_PTR(rt5677_spi_acpi_id),
	},
	.probe = rt5677_spi_probe,
	.remove = rt5677_spi_remove,
};
module_spi_driver(rt5677_spi_driver);

MODULE_DESCRIPTION("ASoC RT5677 SPI driver");
MODULE_AUTHOR("Oder Chiou <oder_chiou@realtek.com>");
MODULE_LICENSE("GPL v2");
