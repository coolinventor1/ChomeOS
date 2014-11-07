/* Copyright (c) 2010-2011,2013-2014 The Linux Foundation. All rights reserved.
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

#include <linux/module.h>
#include <linux/clk.h>
#include <sound/soc.h>
#include <linux/io.h>
#include "ipq806x.h"

#define DRV_NAME "ipq806x-asoc-snd"

struct ipq_lpass_clk_baseinfo {
	void __iomem *base;
};

struct ipq806x_asoc_mach_data {
	struct ipq_lpass_clk_baseinfo clk_base;
	struct clk *ahbex_clk;
	struct clk *ahbix_clk;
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
	},
};

static struct snd_soc_card snd_soc_card_ipq = {
	.name = DRV_NAME,
};

static int ipq806x_asoc_machine_probe(struct platform_device *pdev)
{
	struct snd_soc_card *card = &snd_soc_card_ipq;
	struct ipq806x_asoc_mach_data *pdata;
	struct resource *clk_res;
	int ret;

	pdata = devm_kzalloc(&pdev->dev,
			sizeof(struct ipq806x_asoc_mach_data), GFP_KERNEL);
	if (!pdata) {
		dev_err(&pdev->dev, "Can't allocate ipq806x_asoc_mach_data\n");
		return -ENOMEM;
	}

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

	clk_res = platform_get_resource_byname(pdev,
			IORESOURCE_MEM, "ipq-lpass-clk");

	if (!clk_res) {
		dev_err(&pdev->dev, "%s: mem resource for lpass failed\n",
				__func__);
		return -ENOMEM;
	}

	pdata->clk_base.base = ioremap(
			clk_res->start, (clk_res->end - clk_res->start) + 1);
	if (!pdata->clk_base.base) {
		dev_err(&pdev->dev, "%s: Error in lpass clk mem remap\n",
				__func__);
		return -ENOMEM;
	}

	pdata->ahbex_clk = devm_clk_get(&pdev->dev, "ahbex_clk");
	if (IS_ERR(pdata->ahbex_clk)) {
		dev_err(&pdev->dev, "%s: Error in getting ahbex_clk\n",
				__func__);
		ret = PTR_ERR(pdata->ahbex_clk);
		goto err;
	}
	pdata->ahbix_clk = devm_clk_get(&pdev->dev, "ahbix_clk");
	if (IS_ERR(pdata->ahbix_clk)) {
		dev_err(&pdev->dev, "%s: Error in getting ahbix_clk\n",
				__func__);
		ret = PTR_ERR(pdata->ahbix_clk);
		goto err;
	}

	ret = clk_prepare_enable(pdata->ahbex_clk);
	if (IS_ERR_VALUE(ret)) {
		dev_err(&pdev->dev, "%s: Error in enabling ahbex_clk\n",
				__func__);
		goto err;
	}
	clk_set_rate(pdata->ahbix_clk, 131072);
	ret = clk_prepare_enable(pdata->ahbix_clk);
	if (IS_ERR_VALUE(ret)) {
		dev_err(&pdev->dev, "%s: Error in enabling ahbix_clk\n",
				__func__);
		goto err;
	}

	ret = snd_soc_register_card(card);
	if (ret == -EPROBE_DEFER) {
		goto err;
	} else if (ret) {
		dev_err(&pdev->dev, "snd_soc_register_card failed (%d)\n",
				ret);
		goto err;
	}

	return 0;

err:
	return ret;
}

static int ipq806x_asoc_machine_remove(struct platform_device *pdev)
{
	struct snd_soc_card *card = platform_get_drvdata(pdev);
	struct ipq806x_asoc_mach_data *pdata = snd_soc_card_get_drvdata(card);

	snd_soc_unregister_card(card);

	clk_disable_unprepare(pdata->ahbex_clk);
	clk_disable_unprepare(pdata->ahbix_clk);

	iounmap(pdata->clk_base.base);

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
