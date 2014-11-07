/*
 * Copyright (c) 2010-2011,2013-2014 The Linux Foundation. All rights reserved.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 and
 * only version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include <linux/clk.h>
#include <linux/io.h>
#include <linux/module.h>
#include <sound/soc.h>

#define DRV_NAME	"ipq806x-asoc-snd"

enum pinctrl_pin_state {
	STATE_DISABLED = 0,
	STATE_ENABLED = 1
};
static const char *const pin_states[] = {"Disabled", "Enabled"};

struct ipq806x_pinctrl_info {
	struct pinctrl *pinctrl;
	struct pinctrl_state *disabled;
	struct pinctrl_state *enabled;
	enum pinctrl_pin_state curr_state;
};

struct ipq806x_asoc_mach_data {
	struct clk *ahbix_clk;
	struct ipq806x_pinctrl_info mi2s_pinfo;
};

static int ipq806x_set_pinctrl(struct ipq806x_pinctrl_info *pinctrl_info)
{
	int ret = 0;

	if (pinctrl_info == NULL) {
		pr_err("%s: pinctrl_info is NULL\n", __func__);
		ret = -EINVAL;
		goto err;
	}
	pr_debug("%s: curr_state = %s\n", __func__,
			pin_states[pinctrl_info->curr_state]);

	switch (pinctrl_info->curr_state) {
	case STATE_DISABLED:
		ret = pinctrl_select_state(pinctrl_info->pinctrl,
				pinctrl_info->enabled);
		if (ret) {
			pr_err("%s: pinctrl_select_state failed with %d\n",
					__func__, ret);
			ret = -EIO;
			goto err;
		}
		pinctrl_info->curr_state = STATE_ENABLED;
		break;
	case STATE_ENABLED:
		pr_err("%s: GPIO pin(s) already enabled\n", __func__);
		break;
	default:
		pr_err("%s: GPIO pin state is invalid: %d\n",
				__func__, pinctrl_info->curr_state);
		return -EINVAL;
	}

err:
	return ret;
}

static int ipq806x_reset_pinctrl(struct ipq806x_pinctrl_info *pinctrl_info)
{
	int ret = 0;

	if (pinctrl_info == NULL) {
		pr_err("%s: pinctrl_info is NULL\n", __func__);
		ret = -EINVAL;
		goto err;
	}
	pr_debug("%s: curr_state = %s\n", __func__,
			pin_states[pinctrl_info->curr_state]);

	switch (pinctrl_info->curr_state) {
	case STATE_ENABLED:
		ret = pinctrl_select_state(pinctrl_info->pinctrl,
				pinctrl_info->disabled);
		if (ret) {
			pr_err("%s: pinctrl_select_state failed with %d\n",
					__func__, ret);
			ret = -EIO;
			goto err;
		}
		pinctrl_info->curr_state = STATE_DISABLED;
		break;
	case STATE_DISABLED:
		pr_err("%s: GPIO pin(s) already disabled\n", __func__);
		break;
	default:
		pr_err("%s: GPIO pin state is invalid: %d\n",
				__func__, pinctrl_info->curr_state);
		return -EINVAL;
	}

err:
	return ret;
}

static void ipq806x_mi2s_release_pinctrl(struct platform_device *pdev)
{
	struct snd_soc_card *card = platform_get_drvdata(pdev);
	struct ipq806x_asoc_mach_data *pdata = snd_soc_card_get_drvdata(card);
	struct ipq806x_pinctrl_info *pinctrl_info = &pdata->mi2s_pinfo;

	devm_pinctrl_put(pinctrl_info->pinctrl);
}

static int ipq806x_mi2s_get_pinctrl(struct platform_device *pdev)
{
	struct snd_soc_card *card = platform_get_drvdata(pdev);
	struct ipq806x_asoc_mach_data *pdata = snd_soc_card_get_drvdata(card);
	struct ipq806x_pinctrl_info *pinctrl_info = &pdata->mi2s_pinfo;
	struct pinctrl *pinctrl;
	int ret;

	pinctrl = devm_pinctrl_get(&pdev->dev);
	if (IS_ERR_OR_NULL(pinctrl)) {
		pr_err("%s: Unable to get pinctrl handle: %d\n",
				__func__, PTR_ERR_OR_ZERO(pinctrl));
		return -EINVAL;
	}
	pinctrl_info->pinctrl = pinctrl;

	/* get all the states handles from Device Tree */
	pinctrl_info->disabled = pinctrl_lookup_state(pinctrl,
			"mi2s-disabled");
	if (IS_ERR(pinctrl_info->disabled)) {
		pr_err("%s: could not get disabled pinstate: %d\n", __func__,
				PTR_ERR_OR_ZERO(pinctrl_info->disabled));
		goto err;
	}

	pinctrl_info->enabled = pinctrl_lookup_state(pinctrl, "mi2s-enabled");
	if (IS_ERR(pinctrl_info->enabled)) {
		pr_err("%s: could not get enabled pinstate: %d\n", __func__,
				PTR_ERR_OR_ZERO(pinctrl_info->enabled));
		goto err;
	}

	/* Reset the MI2S pins to the disabled state */
	ret = pinctrl_select_state(pinctrl_info->pinctrl,
			pinctrl_info->disabled);
	if (ret != 0) {
		pr_err("%s: Disable MI2S pins failed with %d\n",
				__func__, ret);
		ret = -EIO;
		goto err;
	}
	pinctrl_info->curr_state = STATE_DISABLED;

	return 0;

err:
	devm_pinctrl_put(pinctrl);
	return -EINVAL;
}

static int ipq806x_snd_startup(struct snd_pcm_substream *substream)
{
	int ret = 0;
	struct snd_soc_pcm_runtime *rtd = substream->private_data;
	struct snd_soc_card *card = rtd->card;
	struct ipq806x_asoc_mach_data *pdata = snd_soc_card_get_drvdata(card);
	struct ipq806x_pinctrl_info *mi2s_pinfo = &pdata->mi2s_pinfo;

	pr_debug("%s: substream = %s; stream = %d\n", __func__,
			substream->name, substream->stream);

	ret = ipq806x_set_pinctrl(mi2s_pinfo);
	if (ret) {
		pr_err("%s: MI2S pinctrl set failed with %d\n", __func__, ret);
		return ret;
	}

	return ret;
}

static void ipq806x_snd_shutdown(struct snd_pcm_substream *substream)
{
	struct snd_soc_pcm_runtime *rtd = substream->private_data;
	struct snd_soc_card *card = rtd->card;
	struct ipq806x_asoc_mach_data *pdata = snd_soc_card_get_drvdata(card);
	struct ipq806x_pinctrl_info *mi2s_pinfo = &pdata->mi2s_pinfo;
	int ret;

	pr_debug("%s: substream = %s; stream = %d\n", __func__,
			substream->name, substream->stream);

	ret = ipq806x_reset_pinctrl(mi2s_pinfo);
	if (ret)
		pr_err("%s: MI2S pinctrl set failed with %d\n", __func__, ret);
}

static struct snd_soc_ops ipq808x_snd_ops = {
	.startup = ipq806x_snd_startup,
	.shutdown = ipq806x_snd_shutdown,
};

static struct snd_soc_dai_link ipq_snd_dai[] = {
	/* Front end DAI Links */
	{
		.name		= "IPQ806x Media1",
		.stream_name	= "MultiMedia1",
		.cpu_dai_name	= "lpass-cpu-dai",
		.platform_name	= "lpass-pcm-mi2s",
		.codec_dai_name	= "max98357a-codec-dai",
		.codec_name	= "max98357a-codec",
		.ops		= &ipq808x_snd_ops,
	},
};

static int ipq806x_populate_dai_link_component_of_node(
		struct snd_soc_card *card)
{
	int i, index;
	int ret = 0;
	struct device *cdev = card->dev;
	struct snd_soc_dai_link *dai_link = card->dai_link;
	struct device_node *np;

	if (!cdev) {
		pr_err("%s: Sound card device memory NULL\n", __func__);
		return -ENODEV;
	}

	for (i = 0; i < card->num_links; i++) {
		if (dai_link[i].platform_of_node && dai_link[i].cpu_of_node)
			continue;

		/* populate platform_of_node for snd card dai links */
		if (dai_link[i].platform_name &&
				!dai_link[i].platform_of_node) {
			index = of_property_match_string(cdev->of_node,
					"asoc-platform-names",
					dai_link[i].platform_name);
			if (index < 0) {
				pr_err("%s: No match found for platform name: %s\n",
						__func__,
						dai_link[i].platform_name);
				ret = index;
				goto err;
			}
			np = of_parse_phandle(cdev->of_node, "asoc-platform",
					index);
			if (!np) {
				pr_err("%s: retrieving phandle for platform %s, index %d failed\n",
						__func__,
						dai_link[i].platform_name,
						index);
				ret = -ENODEV;
				goto err;
			}
			dai_link[i].platform_of_node = np;
			dai_link[i].platform_name = NULL;
		}

		/* populate cpu_of_node for snd card dai links */
		if (dai_link[i].cpu_dai_name && !dai_link[i].cpu_of_node) {
			index = of_property_match_string(cdev->of_node,
					"asoc-cpu-names",
					dai_link[i].cpu_dai_name);
			if (index >= 0) {
				np = of_parse_phandle(cdev->of_node,
						"asoc-cpu", index);
				if (!np) {
					pr_err("%s: retrieving phandle for cpu dai %s failed\n",
						__func__,
						dai_link[i].cpu_dai_name);
					ret = -ENODEV;
					goto err;
				}
				dai_link[i].cpu_of_node = np;
				dai_link[i].cpu_dai_name = NULL;
			}
		}

		/* populate codec_of_node for snd card dai links */
		if (dai_link[i].codec_name && !dai_link[i].codec_of_node) {
			index = of_property_match_string(cdev->of_node,
					"asoc-codec-names",
					dai_link[i].codec_name);
			if (index < 0)
				continue;
			np = of_parse_phandle(cdev->of_node, "asoc-codec",
					index);
			if (!np) {
				pr_err("%s: retrieving phandle for codec %s failed\n",
						__func__,
						dai_link[i].codec_name);
				ret = -ENODEV;
				goto err;
			}
			dai_link[i].codec_of_node = np;
			dai_link[i].codec_name = NULL;
		}
	}

err:
	return ret;
}

static struct snd_soc_card snd_soc_card_ipq = {
	.name = DRV_NAME,
};

static int ipq806x_asoc_machine_probe(struct platform_device *pdev)
{
	struct snd_soc_card *card = &snd_soc_card_ipq;
	struct ipq806x_asoc_mach_data *pdata;
	int ret;

	pdata = devm_kzalloc(&pdev->dev, sizeof(struct ipq806x_asoc_mach_data),
			GFP_KERNEL);
	if (!pdata)
		return -ENOMEM;

	card->dev = &pdev->dev;
	platform_set_drvdata(pdev, card);
	snd_soc_card_set_drvdata(card, pdata);

	ret = snd_soc_of_parse_card_name(card, "qcom,model");
	if (ret) {
		dev_err(&pdev->dev, "parse card name failed, err:%d\n",
				ret);
		goto err;
	}
	card->dai_link	= ipq_snd_dai;
	card->num_links	= ARRAY_SIZE(ipq_snd_dai);

	ret = ipq806x_populate_dai_link_component_of_node(card);
	if (ret) {
		ret = -EPROBE_DEFER;
		goto err;
	}

	pdata->ahbix_clk = devm_clk_get(&pdev->dev, "ahbix_clk");
	if (IS_ERR(pdata->ahbix_clk)) {
		dev_err(&pdev->dev, "%s: Error in getting ahbix_clk\n",
				__func__);
		ret = PTR_ERR(pdata->ahbix_clk);
		goto err;
	}

	clk_set_rate(pdata->ahbix_clk, 131072);
	ret = clk_prepare_enable(pdata->ahbix_clk);
	if (IS_ERR_VALUE(ret)) {
		dev_err(&pdev->dev, "%s: Error in enabling ahbix_clk\n",
				__func__);
		goto err;
	}

	ret = ipq806x_mi2s_get_pinctrl(pdev);
	if (!ret) {
		pr_debug("%s: MI2S pinctrl parsing successful\n", __func__);
	} else {
		dev_info(&pdev->dev, "%s: Parsing MI2S pinctrl failed: %d\n",
				__func__, ret);
		goto err_clock;
	}

	ret = snd_soc_register_card(card);
	if (ret == -EPROBE_DEFER) {
		goto err_mi2s;
	} else if (ret) {
		dev_err(&pdev->dev, "snd_soc_register_card failed: %d\n",
				ret);
		goto err_mi2s;
	}

	return 0;

err_mi2s:
	ipq806x_mi2s_release_pinctrl(pdev);

err_clock:
	clk_disable_unprepare(pdata->ahbix_clk);

err:
	return ret;
}

static int ipq806x_asoc_machine_remove(struct platform_device *pdev)
{
	struct snd_soc_card *card = platform_get_drvdata(pdev);
	struct ipq806x_asoc_mach_data *pdata = snd_soc_card_get_drvdata(card);

	clk_disable_unprepare(pdata->ahbix_clk);

	ipq806x_mi2s_release_pinctrl(pdev);

	snd_soc_unregister_card(card);

	return 0;
}

static const struct of_device_id ipq806x_asoc_machine_of_match[]  = {
	{ .compatible = "qcom,ipq806x-snd-card", },
	{},
};

static struct platform_driver ipq806x_asoc_machine_driver = {
	.driver = {
		.name = DRV_NAME,
		.owner = THIS_MODULE,
		.pm = &snd_soc_pm_ops,
		.of_match_table = ipq806x_asoc_machine_of_match,
	},
	.probe = ipq806x_asoc_machine_probe,
	.remove = ipq806x_asoc_machine_remove,
};
module_platform_driver(ipq806x_asoc_machine_driver);

MODULE_DESCRIPTION("ALSA SoC IPQ806x Machine Driver");
MODULE_LICENSE("GPL v2");
MODULE_ALIAS("platform:" DRV_NAME);
MODULE_DEVICE_TABLE(of, ipq806x_asoc_machine_of_match);
