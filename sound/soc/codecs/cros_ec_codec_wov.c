// SPDX-License-Identifier: GPL-2.0
/*
 * Driver for ChromeOS Embedded Controller codec.
 *
 * This driver uses the cros-ec interface to communicate with the ChromeOS
 * EC for Wake-on-Voice.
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
#include <linux/debugfs.h>
#include <linux/io.h>

/**
 * struct cros_ec_codec_data - ChromeOS EC codec driver data.
 * @dev:		Device structure used in sysfs.
 * @ec_device:		cros_ec_device structure to talk to the physical device.
 * @component:		Pointer to the component.
 */
struct cros_ec_codec_wov_priv {
	struct device *dev;
	struct cros_ec_device *ec_device;

#ifdef CONFIG_DEBUG_FS
	struct dentry *debug_entry;
#endif
	struct notifier_block notifier;

	uintptr_t ec_shm_addr;
	uint32_t ec_shm_len;

	u8 *audio_shm_p;
	u8 *lang_shm_p;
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

static void handle_get_capabilities(struct cros_ec_codec_wov_priv *priv)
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

static void *map_shm(struct cros_ec_codec_wov_priv *priv, uint8_t shm_id)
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

static void handle_set_lang_shm(struct cros_ec_codec_wov_priv *priv)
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

static void handle_set_lang(struct cros_ec_codec_wov_priv *priv)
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

static void handle_get_lang(struct cros_ec_codec_wov_priv *priv)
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

static void handle_read_audio_shm(struct cros_ec_codec_wov_priv *priv)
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

static void handle_read_audio(struct cros_ec_codec_wov_priv *priv)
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

static int cros_ec_codec_wov_debug_open(struct inode *inode, struct file *file)
{
	file->private_data = inode->i_private;

	return nonseekable_open(inode, file);
}

static ssize_t cros_ec_codec_wov_debug_write(struct file *file,
		const char __user *userbuf, size_t count, loff_t *ppos)
{
	char buf[128];
	size_t len, i;
	struct cros_ec_codec_wov_priv *priv = file->private_data;
	struct {
		char *cmd;
		void (*handle)(struct cros_ec_codec_wov_priv *);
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

static const struct file_operations cros_ec_codec_wov_debug_fops = {
	.open = cros_ec_codec_wov_debug_open,
	.write = cros_ec_codec_wov_debug_write,
};
#endif

static int cros_ec_codec_wov_startup(struct snd_pcm_substream *substream,
		struct snd_soc_dai *dai)
{
	printk(KERN_ERR "TB: %s\n", __func__);

	return 0;
}

static void cros_ec_codec_wov_shutdown(struct snd_pcm_substream *substream,
		struct snd_soc_dai *dai)
{
	printk(KERN_ERR "TB: %s\n", __func__);
}

static int cros_ec_codec_wov_hw_params(struct snd_pcm_substream *substream,
		struct snd_pcm_hw_params *params, struct snd_soc_dai *dai)
{
	printk(KERN_ERR "TB: %s\n", __func__);

	return 0;
}

static int cros_ec_codec_wov_hw_free(struct snd_pcm_substream *substream,
		struct snd_soc_dai *dai)
{
	printk(KERN_ERR "TB: %s\n", __func__);

	return 0;
}

static int cros_ec_codec_wov_prepare(struct snd_pcm_substream *substream,
		struct snd_soc_dai *dai)
{
	printk(KERN_ERR "TB: %s\n", __func__);

	return 0;
}


static const struct snd_soc_dai_ops cros_ec_codec_wov_dai_ops = {
	.startup = cros_ec_codec_wov_startup,
	.shutdown = cros_ec_codec_wov_shutdown,
	.hw_params = cros_ec_codec_wov_hw_params,
	.hw_free = cros_ec_codec_wov_hw_free,
	.prepare = cros_ec_codec_wov_prepare,
};

struct snd_soc_dai_driver cros_ec_codec_wov_dai[] = {
	{
		.name = "EC Codec WoV",
		.id = 0,
		.capture = {
			.stream_name = "EC Codec WoV Capture",
			.channels_min = 1,
			.channels_max = 1,
			.rates = SNDRV_PCM_RATE_16000,
			.formats = SNDRV_PCM_FMTBIT_S16_LE,
		},
		.ops = &cros_ec_codec_wov_dai_ops,
	}
};

static int cros_ec_codec_wov_probe(struct snd_soc_component *component)
{
	dev_dbg(component->dev, "%s\n", __func__);

	return 0;
}

static const
struct snd_soc_component_driver cros_ec_codec_wov_component_driver = {
	.probe = cros_ec_codec_wov_probe,
};

static int cros_ec_codec_host_event(struct notifier_block *nb,
				    unsigned long queued_during_suspend,
				    void *_notify)
{
	struct cros_ec_codec_wov_priv *priv;
	u32 host_event;

	priv = container_of(nb, struct cros_ec_codec_wov_priv, notifier);
	host_event = cros_ec_get_host_event(priv->ec_device);
	if (host_event & EC_HOST_EVENT_MASK(EC_HOST_EVENT_WOV)) {
		return NOTIFY_OK;
	} else {
		return NOTIFY_DONE;
	}
}

static int cros_ec_codec_wov_platform_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct cros_ec_device *ec_device = dev_get_drvdata(pdev->dev.parent);
	struct cros_ec_codec_wov_priv *priv;
	uint32_t val[2];
	int ret;

	priv = devm_kzalloc(dev, sizeof(*priv), GFP_KERNEL);
	if (!priv)
		return -ENOMEM;

	priv->dev = dev;
	priv->ec_device = ec_device;

#ifdef CONFIG_DEBUG_FS
	priv->debug_entry = debugfs_create_file("ec_codec", 0644, NULL, priv,
					&cros_ec_codec_wov_debug_fops);
	if (!priv->debug_entry)
		return -ENOMEM;
#endif

	priv->notifier.notifier_call = cros_ec_codec_host_event;
	ret = blocking_notifier_chain_register(&ec_device->event_notifier,
					       &priv->notifier);
	if (ret) {
		dev_err(dev, "failed to register notifier\n");
		return ret;
	}

	if (device_property_read_u32_array(dev, "ec-shm", val, 2) == 0) {
		priv->ec_shm_addr = (uintptr_t)val[0];
		priv->ec_shm_len = val[1];
	}

	platform_set_drvdata(pdev, priv);

	return devm_snd_soc_register_component(dev,
			&cros_ec_codec_wov_component_driver,
			cros_ec_codec_wov_dai,
			ARRAY_SIZE(cros_ec_codec_wov_dai));
}

static int cros_ec_codec_wov_platform_remove(struct platform_device *pdev)
{
#ifdef CONFIG_DEBUG_FS
	struct cros_ec_codec_wov_priv *priv = platform_get_drvdata(pdev);
	debugfs_remove(priv->debug_entry);
#endif

	return 0;
}

#ifdef CONFIG_OF
static const struct of_device_id cros_ec_codec_wov_of_match[] = {
	{ .compatible = "google,cros-ec-codec-wov" },
	{},
};
MODULE_DEVICE_TABLE(of, cros_ec_codec_wov_of_match);
#endif

static struct platform_driver cros_ec_codec_wov_platform_driver = {
	.driver = {
		.name = "cros-ec-codec-wov",
		.of_match_table = of_match_ptr(cros_ec_codec_wov_of_match),
	},
	.probe = cros_ec_codec_wov_platform_probe,
	.remove = cros_ec_codec_wov_platform_remove,
};

module_platform_driver(cros_ec_codec_wov_platform_driver);

MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("ChromeOS EC codec WoV driver");
MODULE_AUTHOR("Cheng-Yi Chiang <cychiang@chromium.org>");
