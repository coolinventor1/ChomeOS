/*
 * Copyright (C) 2014, Imagination Technologies
 * Author: Damien Horsley <Damien.Horsley@imgtec.com>
 *
 * Licensed under the GPL-2.
 */

#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/clk.h>
#include <linux/regmap.h>

#include <sound/core.h>
#include <sound/pcm.h>
#include <sound/pcm_params.h>
#include <sound/soc.h>
#include <sound/initval.h>
#include <sound/dmaengine_pcm.h>
#include <linux/reset.h>


#define	IMG_SPDIF_IN_RX_FIFO_OFFSET		0

#define	IMG_SPDIF_IN_CTL			0x4
#define	IMG_SPDIF_IN_CTL_LOCKLO_MASK		0xFF
#define	IMG_SPDIF_IN_CTL_LOCKLO_SHIFT		0
#define	IMG_SPDIF_IN_CTL_LOCKHI_MASK		0xFF00
#define	IMG_SPDIF_IN_CTL_LOCKHI_SHIFT		8
#define	IMG_SPDIF_IN_CTL_TRK_MASK		0xFF0000
#define	IMG_SPDIF_IN_CTL_TRK_SHIFT		16
#define	IMG_SPDIF_IN_CTL_SRD_MASK		0x70000000
#define	IMG_SPDIF_IN_CTL_SRD_SHIFT		28
#define	IMG_SPDIF_IN_CTL_SRT_MASK		BIT(31)

#define	IMG_SPDIF_IN_STATUS			0x8
#define	IMG_SPDIF_IN_STATUS_SAM_MASK		0x7000
#define	IMG_SPDIF_IN_STATUS_SAM_SHIFT		12
#define	IMG_SPDIF_IN_STATUS_LOCK_MASK		BIT(15)
#define	IMG_SPDIF_IN_STATUS_LOCK_SHIFT		15

#define	IMG_SPDIF_IN_CLKGEN			0x1C
#define	IMG_SPDIF_IN_CLKGEN_NOM_MASK		0x3FF
#define	IMG_SPDIF_IN_CLKGEN_NOM_SHIFT		0
#define	IMG_SPDIF_IN_CLKGEN_HLD_MASK		0x3FF0000
#define	IMG_SPDIF_IN_CLKGEN_HLD_SHIFT		16

#define	IMG_SPDIF_IN_CSL			0x20

#define	IMG_SPDIF_IN_CSH			0x24
#define	IMG_SPDIF_IN_CSH_MASK			0xFF
#define	IMG_SPDIF_IN_CSH_SHIFT			0

#define	IMG_SPDIF_IN_SOFT_RESET			0x28
#define	IMG_SPDIF_IN_SOFT_RESET_MASK		BIT(0)

#define	IMG_SPDIF_IN_ACLKGEN_START		0x2C
#define	IMG_SPDIF_IN_ACLKGEN_NOM_MASK		0x3FF
#define	IMG_SPDIF_IN_ACLKGEN_NOM_SHIFT		0
#define	IMG_SPDIF_IN_ACLKGEN_HLD_MASK		0xFFC00
#define	IMG_SPDIF_IN_ACLKGEN_HLD_SHIFT		10
#define	IMG_SPDIF_IN_ACLKGEN_TRK_MASK		0xFF00000
#define	IMG_SPDIF_IN_ACLKGEN_TRK_SHIFT		20


struct img_spdif_in {
	spinlock_t	lock;
	void __iomem *base;
	struct clk *clk_sys;
	struct snd_dmaengine_dai_dma_data dma_data;
	struct platform_device *pdev;
	unsigned int trk;
	unsigned int multi_freq;
	int lock_acquire;
	int lock_release;
	unsigned int single_freq;
	unsigned int multi_freqs[4];
	struct mutex multi_freq_mutex;
	unsigned active;
	unsigned int aclkgen_regs[4]; /* These registers are write only */
};


static int img_spdif_in_do_clkgen(struct img_spdif_in *spdif,
		unsigned int single_freq, unsigned int multi_freq,
		unsigned int multi_freqs[]);


static inline void img_spdif_in_wr_reg(struct img_spdif_in *spdif,
					u32 reg, u32 val)
{
	writel(val, spdif->base + reg);
}


static inline u32 img_spdif_in_rd_reg(struct img_spdif_in *spdif, u32 reg)
{
	return readl(spdif->base + reg);
}


static inline void img_spdif_in_write_aclkgen_reg(struct img_spdif_in *spdif,
						u32 index, u32 val)
{
	writel(val, spdif->base + IMG_SPDIF_IN_ACLKGEN_START +
			(index * 0x4));
}


static int img_spdif_in_iec958_info(struct snd_kcontrol *kcontrol,
		struct snd_ctl_elem_info *uinfo)
{
	uinfo->type = SNDRV_CTL_ELEM_TYPE_IEC958;
	uinfo->count = 1;
	return 0;
}


static int img_spdif_in_get_status_mask(struct snd_kcontrol *kcontrol,
				       struct snd_ctl_elem_value *ucontrol)
{
	ucontrol->value.iec958.status[0] = 0xff;
	ucontrol->value.iec958.status[1] = 0xff;
	ucontrol->value.iec958.status[2] = 0xff;
	ucontrol->value.iec958.status[3] = 0xff;
	ucontrol->value.iec958.status[4] = 0xff;
	return 0;
}


static int img_spdif_in_get_status(struct snd_kcontrol *kcontrol,
				  struct snd_ctl_elem_value *ucontrol)
{
	struct snd_soc_dai *cpu_dai = snd_kcontrol_chip(kcontrol);
	struct img_spdif_in *spdif = snd_soc_dai_get_drvdata(cpu_dai);
	u32 reg;

	reg = img_spdif_in_rd_reg(spdif, IMG_SPDIF_IN_CSL);
	ucontrol->value.iec958.status[0] = reg & 0xFF;
	ucontrol->value.iec958.status[1] = (reg >> 8) & 0xFF;
	ucontrol->value.iec958.status[2] = (reg >> 16) & 0xFF;
	ucontrol->value.iec958.status[3] = (reg >> 24) & 0xFF;
	reg = img_spdif_in_rd_reg(spdif, IMG_SPDIF_IN_CSH);
	ucontrol->value.iec958.status[4] = (reg & IMG_SPDIF_IN_CSH_MASK)
		>> IMG_SPDIF_IN_CSH_SHIFT;
	return 0;
}


static int img_spdif_in_info_multi_freq(struct snd_kcontrol *kcontrol,
		struct snd_ctl_elem_info *uinfo)
{
	uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
	uinfo->count = 4;
	uinfo->value.integer.min = 0;
	uinfo->value.integer.max = LONG_MAX;
	return 0;
}


static int img_spdif_in_get_multi_freq(struct snd_kcontrol *kcontrol,
				  struct snd_ctl_elem_value *ucontrol)
{
	struct snd_soc_dai *cpu_dai = snd_kcontrol_chip(kcontrol);
	struct img_spdif_in *spdif = snd_soc_dai_get_drvdata(cpu_dai);

	mutex_lock(&spdif->multi_freq_mutex);
	if (spdif->multi_freq) {
		ucontrol->value.integer.value[0] = spdif->multi_freqs[0];
		ucontrol->value.integer.value[1] = spdif->multi_freqs[1];
		ucontrol->value.integer.value[2] = spdif->multi_freqs[2];
		ucontrol->value.integer.value[3] = spdif->multi_freqs[3];
	} else {
		ucontrol->value.integer.value[0] = 0;
		ucontrol->value.integer.value[1] = 0;
		ucontrol->value.integer.value[2] = 0;
		ucontrol->value.integer.value[3] = 0;
	}
	mutex_unlock(&spdif->multi_freq_mutex);

	return 0;
}


static int img_spdif_in_set_multi_freq(struct snd_kcontrol *kcontrol,
				  struct snd_ctl_elem_value *ucontrol)
{
	struct snd_soc_dai *cpu_dai = snd_kcontrol_chip(kcontrol);
	struct img_spdif_in *spdif = snd_soc_dai_get_drvdata(cpu_dai);
	int ret = 0;
	unsigned int multi_freqs[4];
	unsigned int multi_freq;

	mutex_lock(&spdif->multi_freq_mutex);

	if ((ucontrol->value.integer.value[0] == 0) &&
			(ucontrol->value.integer.value[1] == 0) &&
			(ucontrol->value.integer.value[2] == 0) &&
			(ucontrol->value.integer.value[3] == 0))
		multi_freq = 0;
	else {
		multi_freqs[0] = ucontrol->value.integer.value[0];
		multi_freqs[1] = ucontrol->value.integer.value[1];
		multi_freqs[2] = ucontrol->value.integer.value[2];
		multi_freqs[3] = ucontrol->value.integer.value[3];
		multi_freq = 1;
	}

	ret = img_spdif_in_do_clkgen(spdif, spdif->single_freq, multi_freq,
				multi_freqs);

	if (!ret) {
		spdif->multi_freq = multi_freq;
		spdif->multi_freqs[0] = multi_freqs[0];
		spdif->multi_freqs[1] = multi_freqs[1];
		spdif->multi_freqs[2] = multi_freqs[2];
		spdif->multi_freqs[3] = multi_freqs[3];
	}

	mutex_unlock(&spdif->multi_freq_mutex);

	return ret;
}


static int img_spdif_in_info_lock_freq(struct snd_kcontrol *kcontrol,
		struct snd_ctl_elem_info *uinfo)
{
	uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
	uinfo->count = 1;
	uinfo->value.integer.min = 0;
	uinfo->value.integer.max = LONG_MAX;
	return 0;
}


static int img_spdif_in_get_lock_freq(struct snd_kcontrol *kcontrol,
				  struct snd_ctl_elem_value *uc)
{
	struct snd_soc_dai *cpu_dai = snd_kcontrol_chip(kcontrol);
	struct img_spdif_in *spdif = snd_soc_dai_get_drvdata(cpu_dai);
	u32 reg;
	u32 temp;

	mutex_lock(&spdif->multi_freq_mutex);

	reg = img_spdif_in_rd_reg(spdif, IMG_SPDIF_IN_STATUS);
	if (reg & IMG_SPDIF_IN_STATUS_LOCK_MASK)
		if (spdif->multi_freq) {
			temp = ((reg & IMG_SPDIF_IN_STATUS_SAM_MASK) >>
					IMG_SPDIF_IN_STATUS_SAM_SHIFT) - 1;
			uc->value.integer.value[0] = spdif->multi_freqs[temp];
		} else
			uc->value.integer.value[0] = spdif->single_freq;
	else
		uc->value.integer.value[0] = 0;

	mutex_unlock(&spdif->multi_freq_mutex);

	return 0;
}



static int img_spdif_in_info_trk(struct snd_kcontrol *kcontrol,
		struct snd_ctl_elem_info *uinfo)
{
	uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
	uinfo->count = 1;
	uinfo->value.integer.min = 0;
	uinfo->value.integer.max = 255;
	return 0;
}


static int img_spdif_in_get_trk(struct snd_kcontrol *kcontrol,
				  struct snd_ctl_elem_value *ucontrol)
{
	struct snd_soc_dai *cpu_dai = snd_kcontrol_chip(kcontrol);
	struct img_spdif_in *spdif = snd_soc_dai_get_drvdata(cpu_dai);

	ucontrol->value.integer.value[0] = spdif->trk;
	return 0;
}


static int img_spdif_in_set_trk(struct snd_kcontrol *kcontrol,
				  struct snd_ctl_elem_value *ucontrol)
{
	struct snd_soc_dai *cpu_dai = snd_kcontrol_chip(kcontrol);
	struct img_spdif_in *spdif = snd_soc_dai_get_drvdata(cpu_dai);
	unsigned long flags;
	int ret = 0;
	int i;

	mutex_lock(&spdif->multi_freq_mutex);

	spin_lock_irqsave(&spdif->lock, flags);
	if (spdif->active)
		ret = -EBUSY;
	else {
		spdif->trk = ucontrol->value.integer.value[0];

		img_spdif_in_wr_reg(spdif, IMG_SPDIF_IN_CTL,
			(img_spdif_in_rd_reg(spdif, IMG_SPDIF_IN_CTL) &
			~IMG_SPDIF_IN_CTL_TRK_MASK) |
			(spdif->trk << IMG_SPDIF_IN_CTL_TRK_SHIFT));

		for (i = 0; i < 4; i++) {
			spdif->aclkgen_regs[i] = (spdif->aclkgen_regs[i] &
				~IMG_SPDIF_IN_ACLKGEN_TRK_MASK) |
				(spdif->trk << IMG_SPDIF_IN_ACLKGEN_TRK_SHIFT);

			img_spdif_in_write_aclkgen_reg(spdif, i,
				spdif->aclkgen_regs[i]);
		}
	}
	spin_unlock_irqrestore(&spdif->lock, flags);

	mutex_unlock(&spdif->multi_freq_mutex);

	return ret;
}


static int img_spdif_in_info_lock(struct snd_kcontrol *kcontrol,
		struct snd_ctl_elem_info *uinfo)
{
	uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
	uinfo->count = 1;
	uinfo->value.integer.min = -128;
	uinfo->value.integer.max = 127;
	return 0;
}


static int img_spdif_in_get_lock_acquire(struct snd_kcontrol *kcontrol,
				  struct snd_ctl_elem_value *ucontrol)
{
	struct snd_soc_dai *cpu_dai = snd_kcontrol_chip(kcontrol);
	struct img_spdif_in *spdif = snd_soc_dai_get_drvdata(cpu_dai);

	ucontrol->value.integer.value[0] = spdif->lock_acquire;
	return 0;
}


static int img_spdif_in_set_lock_acquire(struct snd_kcontrol *kcontrol,
				  struct snd_ctl_elem_value *ucontrol)
{
	struct snd_soc_dai *cpu_dai = snd_kcontrol_chip(kcontrol);
	struct img_spdif_in *spdif = snd_soc_dai_get_drvdata(cpu_dai);
	unsigned long flags;
	int ret = 0;

	spin_lock_irqsave(&spdif->lock, flags);
	if (spdif->active)
		ret = -EBUSY;
	else {
		spdif->lock_acquire = ucontrol->value.integer.value[0];

		img_spdif_in_wr_reg(spdif, IMG_SPDIF_IN_CTL,
			(img_spdif_in_rd_reg(spdif, IMG_SPDIF_IN_CTL) &
			~IMG_SPDIF_IN_CTL_LOCKHI_MASK) |
			((spdif->lock_acquire <<
			IMG_SPDIF_IN_CTL_LOCKHI_SHIFT) &
			IMG_SPDIF_IN_CTL_LOCKHI_MASK));
	}
	spin_unlock_irqrestore(&spdif->lock, flags);

	return ret;
}


static int img_spdif_in_get_lock_release(struct snd_kcontrol *kcontrol,
				  struct snd_ctl_elem_value *ucontrol)
{
	struct snd_soc_dai *cpu_dai = snd_kcontrol_chip(kcontrol);
	struct img_spdif_in *spdif = snd_soc_dai_get_drvdata(cpu_dai);

	ucontrol->value.integer.value[0] = spdif->lock_release;
	return 0;
}


static int img_spdif_in_set_lock_release(struct snd_kcontrol *kcontrol,
				  struct snd_ctl_elem_value *ucontrol)
{
	struct snd_soc_dai *cpu_dai = snd_kcontrol_chip(kcontrol);
	struct img_spdif_in *spdif = snd_soc_dai_get_drvdata(cpu_dai);
	unsigned long flags;
	int ret = 0;

	spin_lock_irqsave(&spdif->lock, flags);
	if (spdif->active)
		ret = -EBUSY;
	else {
		spdif->lock_release = ucontrol->value.integer.value[0];

		img_spdif_in_wr_reg(spdif, IMG_SPDIF_IN_CTL,
			(img_spdif_in_rd_reg(spdif, IMG_SPDIF_IN_CTL) &
			~IMG_SPDIF_IN_CTL_LOCKLO_MASK) |
			((spdif->lock_release <<
			IMG_SPDIF_IN_CTL_LOCKLO_SHIFT) &
			IMG_SPDIF_IN_CTL_LOCKLO_MASK));
	}
	spin_unlock_irqrestore(&spdif->lock, flags);

	return ret;
}


static struct snd_kcontrol_new img_spdif_in_controls[] = {
	{
		.access = SNDRV_CTL_ELEM_ACCESS_READ,
		.iface = SNDRV_CTL_ELEM_IFACE_PCM,
		.name = SNDRV_CTL_NAME_IEC958("", CAPTURE, MASK),
		.info = img_spdif_in_iec958_info,
		.get = img_spdif_in_get_status_mask
	},
	{
		.access = SNDRV_CTL_ELEM_ACCESS_READ |
			SNDRV_CTL_ELEM_ACCESS_VOLATILE,
		.iface = SNDRV_CTL_ELEM_IFACE_PCM,
		.name = SNDRV_CTL_NAME_IEC958("", CAPTURE, DEFAULT),
		.info = img_spdif_in_iec958_info,
		.get = img_spdif_in_get_status
	},
	{
		.iface = SNDRV_CTL_ELEM_IFACE_PCM,
		.name = "Multi Freq Acquire",
		.info = img_spdif_in_info_multi_freq,
		.get = img_spdif_in_get_multi_freq,
		.put = img_spdif_in_set_multi_freq
	},
	{
		.access = SNDRV_CTL_ELEM_ACCESS_READ |
			SNDRV_CTL_ELEM_ACCESS_VOLATILE,
		.iface = SNDRV_CTL_ELEM_IFACE_PCM,
		.name = "Lock Frequency",
		.info = img_spdif_in_info_lock_freq,
		.get = img_spdif_in_get_lock_freq
	},
	{
		.iface = SNDRV_CTL_ELEM_IFACE_PCM,
		.name = "Lock TRK",
		.info = img_spdif_in_info_trk,
		.get = img_spdif_in_get_trk,
		.put = img_spdif_in_set_trk
	},
	{
		.iface = SNDRV_CTL_ELEM_IFACE_PCM,
		.name = "Lock Acquire Threshold",
		.info = img_spdif_in_info_lock,
		.get = img_spdif_in_get_lock_acquire,
		.put = img_spdif_in_set_lock_acquire
	},
	{
		.iface = SNDRV_CTL_ELEM_IFACE_PCM,
		.name = "Lock Release Threshold",
		.info = img_spdif_in_info_lock,
		.get = img_spdif_in_get_lock_release,
		.put = img_spdif_in_set_lock_release
	},
};



static int img_spdif_in_trigger(struct snd_pcm_substream *substream, int cmd,
	struct snd_soc_dai *dai)
{
	unsigned long flags;
	struct img_spdif_in *spdif = snd_soc_dai_get_drvdata(dai);

	dev_dbg(&spdif->pdev->dev, "trigger cmd %d\n", cmd);

	spin_lock_irqsave(&spdif->lock, flags);
	switch (cmd) {
	case SNDRV_PCM_TRIGGER_START:
	case SNDRV_PCM_TRIGGER_RESUME:
	case SNDRV_PCM_TRIGGER_PAUSE_RELEASE:
		img_spdif_in_wr_reg(spdif, IMG_SPDIF_IN_CTL,
			img_spdif_in_rd_reg(spdif, IMG_SPDIF_IN_CTL) |
			IMG_SPDIF_IN_CTL_SRT_MASK);
		spdif->active = 1;
		break;
	case SNDRV_PCM_TRIGGER_STOP:
	case SNDRV_PCM_TRIGGER_SUSPEND:
	case SNDRV_PCM_TRIGGER_PAUSE_PUSH:
		img_spdif_in_wr_reg(spdif, IMG_SPDIF_IN_CTL,
			img_spdif_in_rd_reg(spdif, IMG_SPDIF_IN_CTL) &
			~IMG_SPDIF_IN_CTL_SRT_MASK);
		spdif->active = 0;
		break;
	default:
		return -EINVAL;
	}
	spin_unlock_irqrestore(&spdif->lock, flags);

	return 0;
}


static int img_spdif_in_set_rate(struct img_spdif_in *spdif,
		long int max_sample_rate, long int *actual_freq)
{
	unsigned long int min_freq;
	unsigned long int freq_t;
	unsigned long int freq_low;
	unsigned long int freq_high;

	min_freq = max_sample_rate * 2 * 32 * 24;

	/*
	 * Try the min_freq first, exit early if the returned
	 * freq is >= the min freq as this will be the optimal freq
	 */
	freq_t = clk_round_rate(spdif->clk_sys, min_freq);
	if (freq_t >= min_freq)
		freq_high = freq_t;
	else {
		freq_low = freq_t;

		/*
		 * Now try max possible freq. Exit with failure if the returned
		 * freq is lower than the min_freq
		 */
		freq_t = clk_round_rate(spdif->clk_sys, ULONG_MAX);
		if (freq_t < min_freq)
			return -EINVAL;

		freq_high = freq_t;

		/*
		 * Perform binary search between the high and min
		 * frequencies until optimal freq is found
		 */
		while (1) {
			freq_t = ((freq_high - freq_low) / 2) + freq_low;
			freq_t = clk_round_rate(spdif->clk_sys, freq_t);
			if ((freq_t == freq_low) || (freq_t == freq_high))
				break;
			else if ((freq_t < min_freq) || (freq_t > freq_high))
				return -EINVAL;
			freq_high = freq_t;
		}
	}

	if (clk_set_rate(spdif->clk_sys, freq_high))
		return -EINVAL;

	*actual_freq = freq_high;

	return 0;
}


static int img_spdif_in_do_clkgen(struct img_spdif_in *spdif,
		unsigned int single_freq, unsigned int multi_freq,
		unsigned int multi_freqs[])
{
	int i;
	int nfreqs = (multi_freq) ? (4) : (1);
	unsigned ori, nom, hld, trk;
	unsigned long flags;
	int ret = 0;
	unsigned int rate = single_freq;
	unsigned int max_rate = rate;
	long int clk_rate;
	u32 tmp_regs[4];

	trk = spdif->trk;

	if (multi_freq) {
		max_rate = max_t(unsigned int,
			max_t(unsigned int, multi_freqs[0], multi_freqs[1]),
			max_t(unsigned int, multi_freqs[2], multi_freqs[3]));
	}

	ret = img_spdif_in_set_rate(spdif, max_rate, &clk_rate);

	if (ret)
		return ret;

	for (i = 0; i < nfreqs; i++) {
		rate = (multi_freq) ? (multi_freqs[i]) : (rate);

		if (!rate)
			return -EINVAL;

		ori = clk_rate/(rate*64);

		if (!ori)
			return -EINVAL;

		nom = (4096 / ori) + 1;
		do
			hld = 4096 - (--nom * (ori - 1));
		while (hld < 120);

		if (multi_freq) {
			tmp_regs[i] =
				((nom << IMG_SPDIF_IN_ACLKGEN_NOM_SHIFT) &
				IMG_SPDIF_IN_ACLKGEN_NOM_MASK) |
				((hld << IMG_SPDIF_IN_ACLKGEN_HLD_SHIFT) &
				IMG_SPDIF_IN_ACLKGEN_HLD_MASK) |
				((trk << IMG_SPDIF_IN_ACLKGEN_TRK_SHIFT) &
				IMG_SPDIF_IN_ACLKGEN_TRK_MASK);
		} else {
			tmp_regs[0] = ((nom << IMG_SPDIF_IN_CLKGEN_NOM_SHIFT) &
				IMG_SPDIF_IN_CLKGEN_NOM_MASK) |
				((hld << IMG_SPDIF_IN_CLKGEN_HLD_SHIFT) &
				IMG_SPDIF_IN_CLKGEN_HLD_MASK);
		}
	}

	spin_lock_irqsave(&spdif->lock, flags);

	if (spdif->active)
		ret = -EBUSY;
	else if (multi_freq) {
		for (i = 0; i < nfreqs; i++) {
			spdif->aclkgen_regs[i] = tmp_regs[i];
			img_spdif_in_write_aclkgen_reg(spdif, i, tmp_regs[i]);
		}

		img_spdif_in_wr_reg(spdif, IMG_SPDIF_IN_CTL,
			img_spdif_in_rd_reg(spdif, IMG_SPDIF_IN_CTL) &
			~IMG_SPDIF_IN_CTL_SRD_MASK);
	} else {
		img_spdif_in_wr_reg(spdif, IMG_SPDIF_IN_CLKGEN, tmp_regs[0]);

		img_spdif_in_wr_reg(spdif, IMG_SPDIF_IN_CTL,
			img_spdif_in_rd_reg(spdif, IMG_SPDIF_IN_CTL) |
			(1 << IMG_SPDIF_IN_CTL_SRD_SHIFT));
	}

	spin_unlock_irqrestore(&spdif->lock, flags);

	return ret;
}


static int img_spdif_in_hw_params(struct snd_pcm_substream *substream,
	struct snd_pcm_hw_params *params, struct snd_soc_dai *dai)
{
	struct img_spdif_in *spdif = snd_soc_dai_get_drvdata(dai);
	unsigned int rate = params_rate(params);
	int ret = 0;

	dev_dbg(&spdif->pdev->dev, "hw_params rate %u channels %u format %u\n",
			rate, (unsigned int)params_channels(params),
			(unsigned int)params_format(params));

	if (params_format(params) != SNDRV_PCM_FORMAT_S32_LE)
		return -EINVAL;

	if (params_channels(params) != 2)
		return -EINVAL;

	mutex_lock(&spdif->multi_freq_mutex);

	ret = img_spdif_in_do_clkgen(spdif, rate, spdif->multi_freq,
				spdif->multi_freqs);

	if (!ret)
		spdif->single_freq = rate;

	mutex_unlock(&spdif->multi_freq_mutex);

	return ret;
}


static int img_spdif_in_dai_probe(struct snd_soc_dai *dai)
{
	struct img_spdif_in *spdif = snd_soc_dai_get_drvdata(dai);

	snd_soc_dai_init_dma_data(dai, NULL, &spdif->dma_data);

	snd_soc_add_dai_controls(dai, img_spdif_in_controls,
			ARRAY_SIZE(img_spdif_in_controls));

	return 0;
}


static int img_spdif_in_set_fmt(struct snd_soc_dai *dai, unsigned int fmt)
{
	struct img_spdif_in *spdif = snd_soc_dai_get_drvdata(dai);
	dev_dbg(&spdif->pdev->dev, "set format 0x%08X\n", fmt);
	return 0;
}


static int img_spdif_in_set_sysclk(struct snd_soc_dai *dai,
		int clk_id, unsigned int freq, int dir)
{
	struct img_spdif_in *spdif = snd_soc_dai_get_drvdata(dai);
	dev_dbg(&spdif->pdev->dev, "set sysclk id %d freq %u dir %d\n",
			clk_id, freq, dir);
	return 0;
}


static const struct snd_soc_dai_ops img_spdif_in_dai_ops = {
	.trigger = img_spdif_in_trigger,
	.hw_params = img_spdif_in_hw_params,
	.set_fmt = img_spdif_in_set_fmt,
	.set_sysclk = img_spdif_in_set_sysclk
};


static struct snd_soc_dai_driver img_spdif_in_dai = {
	.probe = img_spdif_in_dai_probe,
	.capture = {
		.channels_min = 2,
		.channels_max = 2,
		.rates = SNDRV_PCM_RATE_8000_192000,
		.formats = SNDRV_PCM_FMTBIT_S32_LE,
	},
	.ops = &img_spdif_in_dai_ops,
};


static const struct snd_soc_component_driver img_spdif_in_component = {
	.name = "img-spdif-in",
};


static int img_spdif_in_probe(struct platform_device *pdev)
{
	struct img_spdif_in *spdif;
	struct resource *res;
	void __iomem *base;
	int ret;
	struct reset_control *rst;
	int i;

	dev_dbg(&pdev->dev, "probe\n");

	spdif = devm_kzalloc(&pdev->dev, sizeof(*spdif), GFP_KERNEL);
	if (!spdif)
		return -ENOMEM;

	platform_set_drvdata(pdev, spdif);

	spdif->pdev = pdev;

	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	base = devm_ioremap_resource(&pdev->dev, res);
	if (IS_ERR(base))
		return PTR_ERR(base);

	spdif->base = base;

	spdif->clk_sys = devm_clk_get(&pdev->dev, "sys");
	if (IS_ERR(spdif->clk_sys))
		return PTR_ERR(spdif->clk_sys);

	ret = clk_prepare_enable(spdif->clk_sys);
	if (ret)
		return ret;

	rst = devm_reset_control_get(&pdev->dev, "rst");
	if (IS_ERR(rst)) {
		dev_dbg(&pdev->dev,
				"No top level reset found\n");
		img_spdif_in_wr_reg(spdif, IMG_SPDIF_IN_SOFT_RESET,
				IMG_SPDIF_IN_SOFT_RESET_MASK);
		img_spdif_in_wr_reg(spdif, IMG_SPDIF_IN_SOFT_RESET,
				0);
	} else {
		reset_control_assert(rst);
		reset_control_deassert(rst);
	}

	spin_lock_init(&spdif->lock);
	mutex_init(&spdif->multi_freq_mutex);

	spdif->dma_data.addr = res->start + IMG_SPDIF_IN_RX_FIFO_OFFSET;
	spdif->dma_data.addr_width = 4;
	spdif->dma_data.maxburst = 1;
	spdif->multi_freq = 0;
	spdif->trk = 0x80;
	spdif->active = 0;
	spdif->lock_acquire = 4;
	spdif->lock_release = -128;
	for (i = 0; i < 4; i++) {
		spdif->aclkgen_regs[i] = 0;
		spdif->multi_freqs[i] = 0;
	}
	spdif->single_freq = 0;

	img_spdif_in_wr_reg(spdif, IMG_SPDIF_IN_CTL,
		((spdif->lock_acquire << IMG_SPDIF_IN_CTL_LOCKHI_SHIFT) &
		IMG_SPDIF_IN_CTL_LOCKHI_MASK) |
		((spdif->lock_release << IMG_SPDIF_IN_CTL_LOCKLO_SHIFT) &
		IMG_SPDIF_IN_CTL_LOCKLO_MASK) |
		(1 << IMG_SPDIF_IN_CTL_SRD_SHIFT) |
		((spdif->trk << IMG_SPDIF_IN_CTL_TRK_SHIFT) &
		IMG_SPDIF_IN_CTL_TRK_MASK));

	ret = devm_snd_soc_register_component(&pdev->dev,
			&img_spdif_in_component, &img_spdif_in_dai, 1);
	if (ret)
		goto err_clk_disable;

	ret = devm_snd_dmaengine_pcm_register(&pdev->dev, NULL, 0);
	if (ret)
		goto err_clk_disable;

	dev_info(&pdev->dev, "Probe successful\n");

	return 0;

err_clk_disable:
	clk_disable_unprepare(spdif->clk_sys);
	return ret;
}


static int img_spdif_in_dev_remove(struct platform_device *pdev)
{
	struct img_spdif_in *spdif = platform_get_drvdata(pdev);

	clk_disable_unprepare(spdif->clk_sys);

	return 0;
}


static const struct of_device_id img_spdif_in_of_match[] = {
	{ .compatible = "img,spdif-in"},
	{},
};
MODULE_DEVICE_TABLE(of, img_spdif_of_match);


static struct platform_driver img_spdif_in_driver = {
	.driver = {
		.name = "img-spdif-in",
		.owner = THIS_MODULE,
		.of_match_table = img_spdif_in_of_match,
	},
	.probe = img_spdif_in_probe,
	.remove = img_spdif_in_dev_remove,
};
module_platform_driver(img_spdif_in_driver);


MODULE_AUTHOR("Damien Horsley <Damien.Horsley@imgtec.com>");
MODULE_DESCRIPTION("IMG SPDIF IN driver");
MODULE_LICENSE("GPL");

