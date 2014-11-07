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

#include <linux/clk.h>
#include <linux/gpio.h>
#include <sound/soc.h>
#include <linux/io.h>
#include "ipq806x.h"
#include "lpass-lpaif.h"

#define DRV_NAME "ipq806x-asoc-snd"

struct lpass_clk_baseinfo {
	void __iomem *base;
};

static struct lpass_clk_baseinfo lpass_clk_base;
static struct clk *lpass_ahbex_clk;
static struct clk *lpass_ahbix_clk;
static struct gpio_desc *dac_desc;

static struct snd_soc_dai_link ipq_snd_dai[] = {
	/* Front end DAI Links */
	{
		.name		= "IPQ806x Media1",
		.stream_name	= "MultiMedia1",
		.cpu_dai_name	= "lpass-cpu-dai",
		.platform_name	= "lpass-pcm-mi2s",
		.codec_dai_name	= "lpass-codec-max98357a-dai",
		.codec_name	= "lpass-codec-max98357a",
	},
};

static struct snd_soc_card snd_soc_card_ipq = {
	.name		= DRV_NAME,
};

static int ipq806x_asoc_machine_probe(struct platform_device *pdev)
{
	struct snd_soc_card *card = &snd_soc_card_ipq;
	struct resource *clk_res;
	int ret;

	card->dev = &pdev->dev;
	platform_set_drvdata(pdev, card);

	ret = snd_soc_of_parse_card_name(card, "qcom,model");
	if (ret) {
		dev_err(&pdev->dev, "parse card name failed, err:%d\n",
				ret);
		goto err;
	}
	card->dai_link	= ipq_snd_dai;
	card->num_links	= ARRAY_SIZE(ipq_snd_dai);

	dac_desc = devm_gpiod_get(&pdev->dev, "dac");
	if (IS_ERR(dac_desc)) {
		pr_err("unable to get dac-gpio\n");
		return PTR_ERR(dac_desc);
	}
	gpiod_direction_output(dac_desc, 1);

	clk_res = platform_get_resource_byname(pdev,
			IORESOURCE_MEM, "ipq-lpass-clk");

	if (!clk_res) {
		dev_err(&pdev->dev, "%s: %d: mem resource for lpass failed\n",
				__func__, __LINE__);
		return -ENOMEM;
	}

	lpass_clk_base.base = ioremap(
			clk_res->start, (clk_res->end - clk_res->start) + 1);

	if (!lpass_clk_base.base) {
		dev_err(&pdev->dev, "%s: %d: Error in lpass clk mem remap\n",
				__func__, __LINE__);
		return -ENOMEM;
	}

	lpass_ahbex_clk = devm_clk_get(&pdev->dev, "ahbex_clk");
	if (IS_ERR(lpass_ahbex_clk)) {
		dev_err(&pdev->dev, "%s: %d: Error in getting ahbex_clk\n",
				__func__, __LINE__);
		ret = PTR_ERR(lpass_ahbex_clk);
		goto err;
	}
	lpass_ahbix_clk = devm_clk_get(&pdev->dev, "ahbix_clk");
	if (IS_ERR(lpass_ahbix_clk)) {
		dev_err(&pdev->dev, "%s: %d: Error in getting ahbix_clk\n",
				__func__, __LINE__);
		ret = PTR_ERR(lpass_ahbix_clk);
		goto err;
	}

	ret = clk_prepare_enable(lpass_ahbex_clk);
	if (IS_ERR_VALUE(ret)) {
		dev_err(&pdev->dev, "%s: %d: Error in enabling ahbex_clk\n",
				__func__, __LINE__);
		goto err;
	}
	clk_set_rate(lpass_ahbix_clk, 131072);
	ret = clk_prepare_enable(lpass_ahbix_clk);
	if (IS_ERR_VALUE(ret)) {
		dev_err(&pdev->dev, "%s: %d: Error in enabling ahbix_clk\n",
				__func__, __LINE__);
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
	snd_soc_unregister_card(card);

	clk_disable_unprepare(lpass_ahbex_clk);
	clk_disable_unprepare(lpass_ahbix_clk);

	iounmap(lpass_clk_base.base);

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
