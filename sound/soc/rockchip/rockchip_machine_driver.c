/*
 * Rockchip machine ASoC driver for boards for multi-codecs.
 *
 * Copyright (c) 2015, ROCKCHIP CORPORATION.  All rights reserved.
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms and conditions of the GNU General Public License,
 * version 2, as published by the Free Software Foundation.
 *
 * This program is distributed in the hope it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/slab.h>
#include <linux/gpio.h>
#include <linux/of_gpio.h>
#include <linux/delay.h>
#include <sound/core.h>
#include <sound/jack.h>
#include <sound/pcm.h>
#include <sound/pcm_params.h>
#include <sound/soc.h>

#include "rockchip_i2s.h"
#include "rockchip_machine_driver.h"

#define DRV_NAME "rockchip-snd-machine"

/* rockchip supports codes. */
static struct rk_snd_soc_cards rk_snd_cards[] = {
#ifdef CONFIG_SND_SOC_ROCKCHIP_RT5645
	{
		.name = RK_SND_CARD_RT5645,
		.preinit = rk_machine_preinit_rt5645,
	},
#endif
#ifdef CONFIG_SND_SOC_ROCKCHIP_MAX98090
	{
		.name = RK_SND_CARD_MAX98090,
		.preinit = rk_machine_preinit_max98090,
	},
#endif
};

static int snd_rk_mc_preinit(void)
{
	int id, ret;

	for (id = 0; id < ARRAY_SIZE(rk_snd_cards); ++id) {
		struct rk_snd_soc_cards *rk_snd_card = &rk_snd_cards[id];

		ret = rk_snd_card->preinit(rk_snd_card);
		if (ret < 0)
			pr_warn("card: %s preinit failed!\n",
				rk_snd_card->name);
	}

	return 0;
}

static int snd_rk_mc_probe(struct platform_device *pdev)
{
	struct rk_mc_private *drv;
	struct snd_soc_card *card;
	struct device_node *parent = pdev->dev.of_node;
	struct device_node *node;
	int found = 0;
	int ret;

	/* pre-init sound cards that rockchip supports. */
	snd_rk_mc_preinit();

	drv = devm_kzalloc(&pdev->dev, sizeof(*drv), GFP_KERNEL);
	if (!drv)
		return -ENOMEM;

	/* attach matched codec. */
	for_each_available_child_of_node(parent, node) {
		int id;

		for (id = 0; id < ARRAY_SIZE(rk_snd_cards); ++id) {
			struct rk_snd_soc_cards *rk_snd_card =
					&rk_snd_cards[id];

			ret = of_device_is_compatible(node,
				rk_snd_card->compatible);
			if (ret) {
				/* match compatible. */
				card = rk_snd_card->card;
				if (!card || !card->dai_link) {
					dev_err(&pdev->dev,
							"card or dai_link is null!\n");
					continue;
				}

				card->dev = &pdev->dev;
				platform_set_drvdata(pdev, card);
				snd_soc_card_set_drvdata(card, drv);

				/* set dai link node. */
				card->dai_link->codec_of_node =
					of_parse_phandle(node,
						"rockchip,audio-codec",
						0);
				if (!card->dai_link->codec_of_node) {
					dev_err(&pdev->dev,
						"Property 'rockchip,audio-codec' missing or invalid\n");
					continue;
				}

				card->dai_link->cpu_of_node =
					of_parse_phandle(node,
						"rockchip,i2s-controller",
						0);
				if (!card->dai_link->cpu_of_node) {
					dev_err(&pdev->dev,
						"Property 'rockchip,i2s-controller' missing or invalid\n");
					continue;
				}

				if (card->aux_dev) {
					/* set aux_dev for max98090. */
					card->aux_dev->codec_of_node =
						of_parse_phandle(node,
							"rockchip,headset-codec",
							0);
					if (!card->aux_dev->codec_of_node) {
						dev_err(&pdev->dev,
							"Property 'rockchip,headset-codec' missing or invalid\n");
						continue;
					}
				}

				card->dai_link->platform_of_node =
					card->dai_link->cpu_of_node;

				ret = snd_soc_of_parse_card_name(card,
							"rockchip,model");
				if (ret)
					continue;

				/* register the soc card. */
				ret = snd_soc_register_card(card);
				if (!ret) {
					/*
					 * register sound card ok,
					 * and found matched codec.
					 */
					dev_info(&pdev->dev,
							"card:[%s] snd_soc_register_card success!\n",
							card->name);

					found = 1;
					goto found_codec;
				} else {
					/* register sound card failed */
					dev_err(&pdev->dev,
							"card:[%s] snd_soc_register_card failed! (%d)\n",
							card->name, ret);

					card->dev = NULL;
				}
			}
		}
	}

	if (!found) {
		dev_err(&pdev->dev,
					"Not found matched codec!\n");
		return -ENODEV;
	}

found_codec:
	dev_info(&pdev->dev,
					"Found matched codec: %s!\n",
					card->name);

	return 0;
}

static int snd_rk_mc_remove(struct platform_device *pdev)
{
	struct snd_soc_card *card = platform_get_drvdata(pdev);

	snd_soc_card_set_drvdata(card, NULL);
	snd_soc_unregister_card(card);
	platform_set_drvdata(pdev, NULL);

	return 0;
}

static const struct of_device_id rockchip_machine_of_match[] = {
	{ .compatible = "rockchip,rockchip-audio-machine", },
	{},
};

static struct platform_driver snd_rk_mc_driver = {
	.probe = snd_rk_mc_probe,
	.remove = snd_rk_mc_remove,
	.driver = {
		.name = DRV_NAME,
		.owner = THIS_MODULE,
		.pm = &snd_soc_pm_ops,
		.of_match_table = rockchip_machine_of_match,
	},
};

module_platform_driver(snd_rk_mc_driver);

MODULE_AUTHOR("Xing Zheng <zhengxing@rock-chips.com>");
MODULE_DESCRIPTION("Rockchip general machine ASoC driver");
MODULE_LICENSE("GPL v2");
MODULE_ALIAS("platform:" DRV_NAME);
MODULE_DEVICE_TABLE(of, rockchip_machine_of_match);
