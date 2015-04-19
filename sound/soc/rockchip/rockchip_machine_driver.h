/*
 * sound/soc/rockchip/rockchip_machine_driver.h
 *
 * ALSA SoC Audio Layer - Rockchip Machine driver
 *
 * Copyright (c) 2015 Rockchip Electronics Co. Ltd.
 * Author: Xing Zheng <zhengxing@rock-chips.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#ifndef __ROCKCHIP_MACHINE_DRIVER_H__
#define __ROCKCHIP_MACHINE_DRIVER_H__

struct rk_mc_private {
	struct snd_soc_jack headphone_jack;
	struct snd_soc_jack mic_jack;
	struct snd_soc_jack btn_jack;
};

struct rk_snd_soc_cards {
	char name[32];
	char compatible[128];
	struct snd_soc_card *card;
	int (*preinit)(struct rk_snd_soc_cards *soc_card);
};

/* the sound cards of rockchp supports. */
#ifdef CONFIG_SND_SOC_ROCKCHIP_RT5645
#define RK_SND_CARD_RT5645					"rk_snd_rt5645"
extern int rk_machine_preinit_rt5645(struct rk_snd_soc_cards *soc_card);
#endif

#ifdef CONFIG_SND_SOC_ROCKCHIP_MAX98090
#define RK_SND_CARD_MAX98090				"rk_snd_max98090"
extern int rk_machine_preinit_max98090(struct rk_snd_soc_cards *soc_card);
#endif

#endif /* __ROCKCHIP_MACHINE_DRIVER_H__ */
