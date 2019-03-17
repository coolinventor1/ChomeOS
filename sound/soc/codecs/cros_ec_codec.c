// SPDX-License-Identifier: GPL-2.0
/*
 * Driver for ChromeOS Embedded Controller codec.
 *
 * This driver uses the cros-ec interface to communicate with the ChromeOS
 * EC for audio function.
 */
#define DEBUG

#include <linux/delay.h>
#include <linux/device.h>
#include <linux/kernel.h>
#include <linux/mfd/cros_ec.h>
#include <linux/mfd/cros_ec_commands.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <sound/pcm.h>
#include <sound/pcm_params.h>
#include <sound/soc.h>
#include <sound/tlv.h>
#include <linux/debugfs.h>
#include <linux/io.h>

#include "cros_ec_codec.h"

/**
 * struct cros_ec_codec_priv - ChromeOS EC codec driver data.
 * @dev:		Device structure used in sysfs.
 * @ec_device:		cros_ec_device structure to talk to the physical device.
 */
struct cros_ec_codec_priv {
	struct device *dev;
	struct cros_ec_device *ec_device;

	struct snd_kcontrol_new *controls;
	size_t num_controls;

	struct snd_soc_dapm_widget *dapm_widgets;
	size_t num_dapm_widgets;

	struct snd_soc_dapm_route *dapm_routes;
	size_t num_dapm_routes;

	struct snd_soc_dai_driver *dai_drivers;
	size_t num_dai_drivers;

	struct notifier_block notifier;

	/* common */
	uintptr_t ec_shm_addr;
	uint32_t ec_shm_len;

	/* for EC_CODEC_FEATURE_WOV */
	u8 *audio_shm_p;
	u8 *lang_shm_p;

#ifdef CONFIG_DEBUG_FS
	struct dentry *debug_entry;
#endif
};

#ifdef CONFIG_DEBUG_FS
static u8 buf[32768];

static int send_wov_host_command(struct cros_ec_device *ec_dev, int subcmd,
				 u8 *out, u8 *in, size_t insize)
{
	struct cros_ec_command *msg = (struct cros_ec_command *)buf;
	struct ec_param_ec_codec_wov *param =
		(struct ec_param_ec_codec_wov *)msg->data;
	int ret;

	msg->version = 0;
	msg->command = EC_CMD_EC_CODEC_WOV;
	msg->outsize = sizeof(*param);
	msg->insize = insize;

	if (out)
		memcpy(msg->data, out, sizeof(*param));
	param->cmd = subcmd;

	ret = cros_ec_cmd_xfer_status(ec_dev, msg);
	if (ret < 0)
		goto leave;

	if (insize)
		memcpy(in, msg->data, insize);

leave:
	return ret;
}

static void handle_get_capabilities(struct cros_ec_codec_priv *priv)
{
	struct ec_response_ec_codec_wov_get_capabilities r;

	dev_dbg(priv->dev, "%s\n", __func__);

	if (send_wov_host_command(priv->ec_device,
				  EC_CODEC_WOV_GET_CAPABILITIES,
				  NULL, (u8 *)&r, sizeof(r)) < 0) {
		dev_err(priv->dev, "failed to send_wov_host_command\n");
		return;
	}

	printk(KERN_ERR "Capabilities:\n");
	if (r.capabilities & BIT(EC_CODEC_WOV_CAP_AUDIO_SHM))
		dev_dbg(priv->dev, "EC_CODEC_WOV_CAP_AUDIO_SHM\n");
	if (r.capabilities & BIT(EC_CODEC_WOV_CAP_LANG_SHM))
		dev_dbg(priv->dev, "EC_CODEC_WOV_CAP_LANG_SHM\n");
}

static void *map_shm(struct cros_ec_codec_priv *priv, uint8_t shm_id)
{
	struct ec_param_ec_codec_wov p;
	struct ec_response_ec_codec_wov_get_shm_addr r;
	uint64_t addr;

	p.get_shm_addr_param.shm_id = shm_id;

	if (send_wov_host_command(priv->ec_device,
				  EC_CODEC_WOV_GET_SHM_ADDR,
				  (u8 *)&p, (u8 *)&r, sizeof(r)) < 0) {
		dev_err(priv->dev, "failed to send_wov_host_command\n");
		return NULL;
	}

	dev_dbg(priv->dev, "phys_addr=%16x, len=%d\n", r.phys_addr, r.len);

	switch (r.type) {
	case EC_CODEC_WOV_SHM_TYPE_SYSTEM_RAM:
		addr = r.phys_addr;
		break;
	case EC_CODEC_WOV_SHM_TYPE_EC_RAM:
		addr = r.phys_addr + priv->ec_shm_addr;
		break;
	default:
		return NULL;
	}

	return devm_ioremap_nocache(priv->dev, addr, r.len);
}

static void handle_set_lang_shm(struct cros_ec_codec_priv *priv)
{
	struct ec_param_ec_codec_wov p;

	dev_dbg(priv->dev, "%s\n", __func__);

	if (!priv->lang_shm_p) {
		priv->lang_shm_p = map_shm(priv, EC_CODEC_WOV_SHM_ID_LANG);
		if (!priv->lang_shm_p) {
			dev_err(priv->dev, "failed to map_shm\n");
			return;
		}
	}

	strcpy(priv->lang_shm_p, "Helo~");

	strcpy(p.set_lang_shm_param.name, "~Dummy");

	if (send_wov_host_command(priv->ec_device,
				  EC_CODEC_WOV_SET_LANG_SHM,
				  (u8 *)&p, NULL, 0) < 0) {
		dev_err(priv->dev, "failed to send_wov_host_command\n");
		return;
	}
}

static void handle_set_lang(struct cros_ec_codec_priv *priv)
{
	struct ec_param_ec_codec_wov p;
	struct ec_param_ec_codec_wov_set_lang *pp = &p.set_lang_param;

	dev_dbg(priv->dev, "%s\n", __func__);

	strncpy(pp->name, "++Dummy--", ARRAY_SIZE(pp->name));
	strncpy(pp->buf, "@@DeadBeef@@", ARRAY_SIZE(pp->buf));
	pp->total_len = strnlen(pp->buf, 100);
	pp->offset = 0;
	pp->len = strnlen(pp->buf, 100);
	if (send_wov_host_command(priv->ec_device,
				  EC_CODEC_WOV_SET_LANG,
				  (u8 *)&p, NULL, 0) < 0) {
		dev_err(priv->dev, "failed to send_wov_host_command\n");
		return;
	}
}

static void handle_get_lang(struct cros_ec_codec_priv *priv)
{
	struct ec_response_ec_codec_wov_get_lang r;

	dev_dbg(priv->dev, "%s\n", __func__);

	if (send_wov_host_command(priv->ec_device,
				  EC_CODEC_WOV_GET_LANG,
				  NULL, (u8 *)&r, sizeof(r)) < 0) {
		dev_err(priv->dev, "failed to send_wov_host_command\n");
		return;
	}

	dev_dbg(priv->dev, "%s\n", r.name);
}

static void handle_read_audio_shm(struct cros_ec_codec_priv *priv)
{
	struct ec_param_ec_codec_wov p;
	struct ec_response_ec_codec_wov_read_audio_shm r;
	int i;

	dev_dbg(priv->dev, "%s\n", __func__);

	if (!priv->audio_shm_p) {
		priv->audio_shm_p = map_shm(priv, EC_CODEC_WOV_SHM_ID_AUDIO);
		if (!priv->audio_shm_p) {
			dev_err(priv->dev, "failed to map_shm\n");
			return;
		}
	}

	if (send_wov_host_command(priv->ec_device,
				  EC_CODEC_WOV_READ_AUDIO_SHM,
				  (u8 *)&p, (u8 *)&r, sizeof(r)) < 0) {
		dev_err(priv->dev, "failed to send_wov_host_command\n");
		return;
	}

	dev_dbg(priv->dev, "audio data (SHM):\n");
	for (i = 0; i < r.len; ++i)
		dev_dbg(priv->dev, "[%c]\n", priv->audio_shm_p[r.offset + i]);
}

static void handle_read_audio(struct cros_ec_codec_priv *priv)
{
	struct ec_response_ec_codec_wov_read_audio r;
	int i;

	dev_dbg(priv->dev, "%s\n", __func__);

	if (send_wov_host_command(priv->ec_device,
				  EC_CODEC_WOV_READ_AUDIO,
				  NULL, (u8 *)&r, sizeof(r)) < 0) {
		dev_err(priv->dev, "failed to send_wov_host_command\n");
		return;
	}

	dev_dbg(priv->dev, "audio data:\n");
	for (i = 0; i < r.len; ++i)
		dev_dbg(priv->dev, "[%c]\n", r.buf[i]);
}

static int cros_ec_codec_debug_open(struct inode *inode, struct file *file)
{
	file->private_data = inode->i_private;

	return nonseekable_open(inode, file);
}

static ssize_t cros_ec_codec_debug_write(struct file *file,
		const char __user *userbuf, size_t count, loff_t *ppos)
{
	char buf[128];
	size_t len, i;
	struct cros_ec_codec_priv *priv = file->private_data;
	struct {
		char *cmd;
		void (*handle)(struct cros_ec_codec_priv *);
	} cmds[] = {
		{ "get_capabilities", handle_get_capabilities },
		{ "set_lang_shm", handle_set_lang_shm },
		{ "set_lang", handle_set_lang },
		{ "get_lang", handle_get_lang },
		{ "read_audio_shm", handle_read_audio_shm },
		{ "read_audio", handle_read_audio },
		{ NULL, NULL }
	};

	len = min(count, ARRAY_SIZE(buf) - 1);
	if (copy_from_user(buf, userbuf, len))
		return -EFAULT;

	buf[len] = 0;
	if (buf[len - 1] == '\n')
		buf[len - 1] = 0;

	dev_dbg(priv->dev, "%s: receive cmd [%s]\n", __func__, buf);

	for (i = 0; cmds[i].cmd; ++i) {
		if (strcmp(cmds[i].cmd, buf) == 0) {
			cmds[i].handle(priv);
			break;
		}
	}

	return count;
}

static const struct file_operations cros_ec_codec_debug_fops = {
	.open = cros_ec_codec_debug_open,
	.write = cros_ec_codec_debug_write,
};
#endif


/* utility functions to send EC host commands */
static int ec_command_get_gain(struct snd_soc_component *component,
			       struct ec_param_codec_i2s *param,
			       struct ec_response_codec_gain *resp)
{
	struct cros_ec_codec_priv *priv =
			snd_soc_component_get_drvdata(component);
	struct cros_ec_device *ec_device = priv->ec_device;
	u8 buffer[sizeof(struct cros_ec_command) +
		  max(sizeof(struct ec_param_codec_i2s),
		      sizeof(struct ec_response_codec_gain))];
	struct cros_ec_command *msg = (struct cros_ec_command *)&buffer;
	int ret;

	msg->version = 0;
	msg->command = EC_CMD_CODEC_I2S;
	msg->outsize = sizeof(struct ec_param_codec_i2s);
	msg->insize = sizeof(struct ec_response_codec_gain);

	memcpy(msg->data, param, msg->outsize);

	ret = cros_ec_cmd_xfer_status(ec_device, msg);
	if (ret > 0)
		memcpy(resp, msg->data, msg->insize);

	return ret;
}

static int ec_command_no_resp(struct snd_soc_component *component,
			      struct ec_param_codec_i2s *param)
{
	struct cros_ec_codec_priv *priv =
			snd_soc_component_get_drvdata(component);
	struct cros_ec_device *ec_device = priv->ec_device;
	u8 buffer[sizeof(struct cros_ec_command) +
		  sizeof(struct ec_param_codec_i2s)];
	struct cros_ec_command *msg = (struct cros_ec_command *)&buffer;

	msg->version = 0;
	msg->command = EC_CMD_CODEC_I2S;
	msg->outsize = sizeof(struct ec_param_codec_i2s);
	msg->insize = 0;

	memcpy(msg->data, param, msg->outsize);

	return cros_ec_cmd_xfer_status(ec_device, msg);
}


/* for EC_CODEC_FEATURE_DMIC */
static int dmic_gain_get(struct snd_kcontrol *kcontrol,
		struct snd_ctl_elem_value *ucontrol)
{
	struct snd_soc_component *component =
			snd_soc_kcontrol_component(kcontrol);
	struct ec_param_codec_i2s param;
	struct ec_response_codec_gain resp;
	int ret;

	param.cmd = EC_CODEC_GET_GAIN;

	ret = ec_command_get_gain(component, &param, &resp);
	if (ret < 0)
		return ret;

	ucontrol->value.integer.value[0] = resp.left;
	ucontrol->value.integer.value[1] = resp.right;

	return 0;
}

static int dmic_gain_put(struct snd_kcontrol *kcontrol,
		struct snd_ctl_elem_value *ucontrol)
{
	struct snd_soc_component *component =
			snd_soc_kcontrol_component(kcontrol);
	struct soc_mixer_control *control =
			(struct soc_mixer_control *)kcontrol->private_data;
	int max_dmic_gain = control->max;
	int left = ucontrol->value.integer.value[0];
	int right = ucontrol->value.integer.value[1];
	struct ec_param_codec_i2s param;

	if (left > max_dmic_gain || right > max_dmic_gain)
		return -EINVAL;

	dev_dbg(component->dev, "%s set mic gain to %u, %u\n",
		__func__, left, right);

	param.cmd = EC_CODEC_SET_GAIN;
	param.gain.left = left;
	param.gain.right = right;

	return ec_command_no_resp(component, &param);
}

static const DECLARE_TLV_DB_SCALE(dmic_gain_tlv, 0, 100, 0);

enum {
	DMIC_CTL_GAIN = 0,
};

static struct snd_kcontrol_new dmic_controls[] = {
	[DMIC_CTL_GAIN] = SOC_DOUBLE_EXT_TLV("EC Mic Gain", SND_SOC_NOPM,
					     SND_SOC_NOPM, 0, 0, 0,
					     dmic_gain_get, dmic_gain_put,
					     dmic_gain_tlv),
};

static struct snd_soc_dapm_widget dmic_dapm_widgets[] = {
};

static struct snd_soc_dapm_route dmic_dapm_routes[] = {
};

static struct snd_soc_dai_driver dmic_dai_drivers[] = {
};


/* EC_CODEC_FEATURE_WOV */
static struct snd_kcontrol_new wov_controls[] = {
};

static struct snd_soc_dapm_widget wov_dapm_widgets[] = {
};

static struct snd_soc_dapm_route wov_dapm_routes[] = {
};

static struct snd_soc_dai_driver wov_dai_drivers[] = {
	{
		.name = "EC Codec WoV",
		.id = EC_CODEC_DAI_WOV,
		.capture = {
			.stream_name = "EC Codec WoV Capture",
			.channels_min = 1,
			.channels_max = 1,
			.rates = SNDRV_PCM_RATE_16000,
			.formats = SNDRV_PCM_FMTBIT_S16_LE,
		},
	},
};


/* EC_CODEC_FEATURE_I2S_RX */
static int set_i2s_config(struct snd_soc_component *component,
			  enum ec_i2s_config i2s_config)
{
	struct ec_param_codec_i2s param;

	dev_dbg(component->dev, "%s set I2S format to %u\n", __func__,
		i2s_config);

	param.cmd = EC_CODEC_I2S_SET_CONFIG;
	param.i2s_config = i2s_config;

	return ec_command_no_resp(component, &param);
}

static int cros_ec_i2s_set_dai_fmt(struct snd_soc_dai *dai, unsigned int fmt)
{
	struct snd_soc_component *component = dai->component;
	enum ec_i2s_config i2s_config;

	switch (fmt & SND_SOC_DAIFMT_MASTER_MASK) {
	case SND_SOC_DAIFMT_CBS_CFS:
		break;
	default:
		return -EINVAL;
	}

	switch (fmt & SND_SOC_DAIFMT_INV_MASK) {
	case SND_SOC_DAIFMT_NB_NF:
		break;
	default:
		return -EINVAL;
	}

	switch (fmt & SND_SOC_DAIFMT_FORMAT_MASK) {
	case SND_SOC_DAIFMT_I2S:
		i2s_config = EC_DAI_FMT_I2S;
		break;

	case SND_SOC_DAIFMT_RIGHT_J:
		i2s_config = EC_DAI_FMT_RIGHT_J;
		break;

	case SND_SOC_DAIFMT_LEFT_J:
		i2s_config = EC_DAI_FMT_LEFT_J;
		break;

	case SND_SOC_DAIFMT_DSP_A:
		i2s_config = EC_DAI_FMT_PCM_A;
		break;

	case SND_SOC_DAIFMT_DSP_B:
		i2s_config = EC_DAI_FMT_PCM_B;
		break;

	default:
		return -EINVAL;
	}

	return set_i2s_config(component, i2s_config);
}

static int set_i2s_sample_depth(struct snd_soc_component *component,
				enum ec_sample_depth_value depth)
{
	struct ec_param_codec_i2s param;

	dev_dbg(component->dev, "%s set depth to %u\n", __func__, depth);

	param.cmd = EC_CODEC_SET_SAMPLE_DEPTH;
	param.depth = depth;

	return ec_command_no_resp(component, &param);
}

static int set_i2s_bclk(struct snd_soc_component *component, uint32_t bclk)
{
	struct ec_param_codec_i2s param;

	dev_dbg(component->dev, "%s set i2s bclk to %u\n", __func__, bclk);

	param.cmd = EC_CODEC_I2S_SET_BCLK;
	param.bclk = bclk;

	return ec_command_no_resp(component, &param);
}

static int cros_ec_i2s_hw_params(struct snd_pcm_substream *substream,
				 struct snd_pcm_hw_params *params,
				 struct snd_soc_dai *dai)
{
	struct snd_soc_component *component = dai->component;
	unsigned int rate, bclk;
	int ret;

	rate = params_rate(params);
	if (rate != 48000)
		return -EINVAL;

	switch (params_format(params)) {
	case SNDRV_PCM_FORMAT_S16_LE:
		ret = set_i2s_sample_depth(component, EC_CODEC_SAMPLE_DEPTH_16);
		break;
	case SNDRV_PCM_FORMAT_S24_LE:
		ret = set_i2s_sample_depth(component, EC_CODEC_SAMPLE_DEPTH_24);
		break;
	default:
		return -EINVAL;
	}
	if (ret < 0)
		return ret;

	bclk = snd_soc_params_to_bclk(params);
	return set_i2s_bclk(component, bclk);
}

static int enable_i2s(struct snd_soc_component *component, int enable)
{
	struct ec_param_codec_i2s param;

	dev_dbg(component->dev, "%s set i2s to %u\n", __func__, enable);

	param.cmd = EC_CODEC_I2S_ENABLE;
	param.i2s_enable = enable;

	return ec_command_no_resp(component, &param);
}

static int cros_ec_i2s_enable_event(struct snd_soc_dapm_widget *w,
				    struct snd_kcontrol *kcontrol, int event)
{
	struct snd_soc_component *component =
		snd_soc_dapm_to_component(w->dapm);

	switch (event) {
	case SND_SOC_DAPM_PRE_PMU:
		dev_dbg(component->dev,
			"%s got SND_SOC_DAPM_PRE_PMU event\n", __func__);
		return enable_i2s(component, 1);

	case SND_SOC_DAPM_PRE_PMD:
		dev_dbg(component->dev,
			"%s got SND_SOC_DAPM_PRE_PMD event\n", __func__);
		return enable_i2s(component, 0);
	}

	return 0;
}

static const struct snd_soc_dai_ops cros_ec_i2s_rx_dai_ops = {
	.hw_params = cros_ec_i2s_hw_params,
	.set_fmt = cros_ec_i2s_set_dai_fmt,
};

static struct snd_kcontrol_new i2s_rx_controls[] = {
};

static struct snd_soc_dapm_widget i2s_rx_dapm_widgets[] = {
	SND_SOC_DAPM_INPUT("DMIC"),

	/*
	 * Control EC to enable/disable I2S.
	 */
	SND_SOC_DAPM_SUPPLY("I2S Enable", SND_SOC_NOPM,
			    0, 0, cros_ec_i2s_enable_event,
			    SND_SOC_DAPM_PRE_PMU | SND_SOC_DAPM_PRE_PMD),

	SND_SOC_DAPM_AIF_OUT("I2STX", "I2S Capture", 0, SND_SOC_NOPM, 0, 0),
};

/*
 * The goal of this DAPM route is to turn on/off I2S using EC
 * host command when capture stream is started/stopped.
 */
static struct snd_soc_dapm_route i2s_rx_dapm_routes[] = {
	{ "I2STX", NULL, "DMIC" },
	{ "I2STX", NULL, "I2S Enable" },
};

struct snd_soc_dai_driver i2s_rx_dai_drivers[] = {
	{
		.name = "EC Codec I2S RX",
		.id = EC_CODEC_DAI_I2S_RX,
		.capture = {
			.stream_name = "EC Codec I2S RX Capture",
			.channels_min = 2,
			.channels_max = 2,
			.rates = SNDRV_PCM_RATE_48000,
			.formats = SNDRV_PCM_FMTBIT_S16_LE |
				   SNDRV_PCM_FMTBIT_S24_LE,
		},
		.ops = &cros_ec_i2s_rx_dai_ops,
	},
};

static struct snd_soc_component_driver cros_ec_codec_component_driver = {
	.name = "cros_ec_codec",
};

static int cros_ec_codec_host_event(struct notifier_block *nb,
		unsigned long queued_during_suspend, void *notify)
{
	struct cros_ec_codec_priv *priv;
	u32 host_event;

	priv = container_of(nb, struct cros_ec_codec_priv, notifier);
	host_event = cros_ec_get_host_event(priv->ec_device);
	if (host_event & EC_HOST_EVENT_MASK(EC_HOST_EVENT_WOV)) {
		return NOTIFY_OK;
	} else {
		return NOTIFY_DONE;
	}
}

static const struct {
	uint32_t feature;
	struct snd_kcontrol_new *controls;
	size_t num_controls;
	struct snd_soc_dapm_widget *dapm_widgets;
	size_t num_dapm_widgets;
	struct snd_soc_dapm_route *dapm_routes;
	size_t num_dapm_routes;
	struct snd_soc_dai_driver *dai_drivers;
	size_t num_dai_drivers;
} feature_table[] = {
	{
		.feature = EC_CODEC_FEATURE_DMIC,
		.controls = dmic_controls,
		.num_controls = ARRAY_SIZE(dmic_controls),
		.dapm_widgets = dmic_dapm_widgets,
		.num_dapm_widgets = ARRAY_SIZE(dmic_dapm_widgets),
		.dapm_routes = dmic_dapm_routes,
		.num_dapm_routes = ARRAY_SIZE(dmic_dapm_routes),
		.dai_drivers = dmic_dai_drivers,
		.num_dai_drivers = ARRAY_SIZE(dmic_dai_drivers),
	},
	{
		.feature = EC_CODEC_FEATURE_WOV,
		.controls = wov_controls,
		.num_controls = ARRAY_SIZE(wov_controls),
		.dapm_widgets = wov_dapm_widgets,
		.num_dapm_widgets = ARRAY_SIZE(wov_dapm_widgets),
		.dapm_routes = wov_dapm_routes,
		.num_dapm_routes = ARRAY_SIZE(wov_dapm_routes),
		.dai_drivers = wov_dai_drivers,
		.num_dai_drivers = ARRAY_SIZE(wov_dai_drivers),
	},
	{
		.feature = EC_CODEC_FEATURE_I2S_RX,
		.controls = i2s_rx_controls,
		.num_controls = ARRAY_SIZE(i2s_rx_controls),
		.dapm_widgets = i2s_rx_dapm_widgets,
		.num_dapm_widgets = ARRAY_SIZE(i2s_rx_dapm_widgets),
		.dapm_routes = i2s_rx_dapm_routes,
		.num_dapm_routes = ARRAY_SIZE(i2s_rx_dapm_routes),
		.dai_drivers = i2s_rx_dai_drivers,
		.num_dai_drivers = ARRAY_SIZE(i2s_rx_dai_drivers),
	},
};

static int parse_features(struct cros_ec_codec_priv *priv)
{
	struct device *dev = priv->dev;
	uint32_t features;
	int i, val, ret;

	if (device_property_read_u32(dev, "features", &features) < 0) {
		dev_err(dev, "Failed to read 'features'\n");
		return -EINVAL;
	}

	dev_dbg(dev, "features = %x\n", features);

	priv->num_controls = 0;
	priv->num_dapm_widgets = 0;
	priv->num_dapm_routes = 0;
	priv->num_dai_drivers = 0;

	if (features & EC_CODEC_FEATURE_DMIC) {
		struct soc_mixer_control *control;

		ret = device_property_read_u32(dev, "max-dmic-gain", &val);
		if (ret) {
			dev_err(dev, "Failed to read 'max-dmic-gain'\n");
			return ret;
		}

		control = (struct soc_mixer_control *)
				dmic_controls[DMIC_CTL_GAIN].private_value;
		control->max = val;
		control->platform_max = val;
	}

	for (i = 0; i < ARRAY_SIZE(feature_table); ++i) {
		if (!(features & feature_table[i].feature))
			continue;

		priv->num_controls += feature_table[i].num_controls;
		priv->num_dapm_widgets += feature_table[i].num_dapm_widgets;
		priv->num_dapm_routes += feature_table[i].num_dapm_routes;
		priv->num_dai_drivers += feature_table[i].num_dai_drivers;
	}

	dev_dbg(dev, "num of controls: %zd\n", priv->num_controls);
	dev_dbg(dev, "num of dapm widgets: %zd\n", priv->num_dapm_widgets);
	dev_dbg(dev, "num of dapm routes: %zd\n", priv->num_dapm_routes);
	dev_dbg(dev, "num of dai drivers: %zd\n", priv->num_dai_drivers);

	if (!priv->num_dai_drivers)
		return 0;

	priv->controls = devm_kcalloc(dev, priv->num_controls,
				      sizeof(struct snd_kcontrol_new),
				      GFP_KERNEL);
	if (!priv->controls)
		return -ENOMEM;

	priv->dapm_widgets = devm_kcalloc(dev, priv->num_dapm_widgets,
					  sizeof(struct snd_soc_dapm_widget),
					  GFP_KERNEL);
	if (!priv->dapm_widgets)
		return -ENOMEM;

	priv->dapm_routes = devm_kcalloc(dev, priv->num_dapm_routes,
					 sizeof(struct snd_soc_dapm_route),
					 GFP_KERNEL);
	if (!priv->dapm_routes)
		return -ENOMEM;

	priv->dai_drivers = devm_kcalloc(dev, priv->num_dai_drivers,
					 sizeof(struct snd_soc_dai_driver),
					 GFP_KERNEL);
	if (!priv->dai_drivers)
		return -ENOMEM;

	priv->num_controls = 0;
	priv->num_dapm_widgets = 0;
	priv->num_dapm_routes = 0;
	priv->num_dai_drivers = 0;

	for (i = 0; i < ARRAY_SIZE(feature_table); ++i) {
		if (!(features & feature_table[i].feature))
			continue;

		memcpy(&priv->controls[priv->num_controls],
		       feature_table[i].controls,
		       feature_table[i].num_controls *
		       sizeof(struct snd_kcontrol_new));
		priv->num_controls += feature_table[i].num_controls;

		memcpy(&priv->dapm_widgets[priv->num_dapm_widgets],
		       feature_table[i].dapm_widgets,
		       feature_table[i].num_dapm_widgets *
		       sizeof(struct snd_soc_dapm_widget));
		priv->num_dapm_widgets += feature_table[i].num_dapm_widgets;

		memcpy(&priv->dapm_routes[priv->num_dapm_routes],
		       feature_table[i].dapm_routes,
		       feature_table[i].num_dapm_routes *
		       sizeof(struct snd_soc_dapm_route));
		priv->num_dapm_routes += feature_table[i].num_dapm_routes;

		memcpy(&priv->dai_drivers[priv->num_dai_drivers],
		       feature_table[i].dai_drivers,
		       feature_table[i].num_dai_drivers *
		       sizeof(struct snd_soc_dai_driver));
		priv->num_dai_drivers += feature_table[i].num_dai_drivers;
	}

	return 0;
}

static int cros_ec_codec_platform_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct cros_ec_device *ec_device = dev_get_drvdata(pdev->dev.parent);
	struct cros_ec_codec_priv *priv;
	uint32_t val[2];
	int ret;

	priv = devm_kzalloc(dev, sizeof(struct cros_ec_codec_priv), GFP_KERNEL);
	if (!priv)
		return -ENOMEM;

	priv->dev = dev;
	priv->ec_device = ec_device;

	priv->notifier.notifier_call = cros_ec_codec_host_event;
	ret = blocking_notifier_chain_register(&ec_device->event_notifier,
					       &priv->notifier);
	if (ret) {
		dev_err(dev, "Failed to register notifier\n");
		return ret;
	}

	if (device_property_read_u32_array(dev, "ec-shm", val, 2) == 0) {
		priv->ec_shm_addr = (uintptr_t)val[0];
		priv->ec_shm_len = val[1];
	}

	ret = parse_features(priv);
	if (ret) {
		dev_err(dev, "Failed to parse features\n");
		return ret;
	}

	platform_set_drvdata(pdev, priv);

#ifdef CONFIG_DEBUG_FS
	priv->debug_entry = debugfs_create_file("ec_codec", 0644, NULL, priv,
						&cros_ec_codec_debug_fops);
	if (!priv->debug_entry)
		dev_warn(dev, "Failed to create debugfs");
#endif

	cros_ec_codec_component_driver.controls = priv->controls;
	cros_ec_codec_component_driver.num_controls = priv->num_controls;
	cros_ec_codec_component_driver.dapm_widgets = priv->dapm_widgets;
	cros_ec_codec_component_driver.num_dapm_widgets =
			priv->num_dapm_widgets;
	cros_ec_codec_component_driver.dapm_routes = priv->dapm_routes;
	cros_ec_codec_component_driver.num_dapm_routes = priv->num_dapm_routes;

	return snd_soc_register_component(dev, &cros_ec_codec_component_driver,
					  priv->dai_drivers,
					  priv->num_dai_drivers);
}

static int cros_ec_codec_platform_remove(struct platform_device *pdev)
{
#ifdef CONFIG_DEBUG_FS
	struct cros_ec_codec_priv *priv = platform_get_drvdata(pdev);

	if (priv->debug_entry)
		debugfs_remove(priv->debug_entry);
#endif

	return 0;
}

#ifdef CONFIG_OF
static const struct of_device_id cros_ec_codec_of_match[] = {
	{ .compatible = "google,cros-ec-codec" },
	{},
};
MODULE_DEVICE_TABLE(of, cros_ec_codec_of_match);
#endif

static struct platform_driver cros_ec_codec_platform_driver = {
	.driver = {
		.name = "cros-ec-codec",
		.of_match_table = of_match_ptr(cros_ec_codec_of_match),
	},
	.probe = cros_ec_codec_platform_probe,
	.remove = cros_ec_codec_platform_remove,
};

module_platform_driver(cros_ec_codec_platform_driver);

MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("ChromeOS EC codec driver");
MODULE_AUTHOR("Cheng-Yi Chiang <cychiang@chromium.org>");
MODULE_ALIAS("platform:cros-ec-codec");
