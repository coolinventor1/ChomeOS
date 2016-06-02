/*
 * Copyright (C) Fuzhou Rockchip Electronics Co.Ltd
 * Author: Yakir Yang <ykk@rock-chips.com>
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include "rockchip_drm_notify.h"

static RAW_NOTIFIER_HEAD(psr_ready_chain);
static DEFINE_MUTEX(psr_ready_lock);

int rockchip_drm_psr_ready_register_notifier(struct notifier_block *nb)
{
	int ret = 0;

	if (!nb)
		return -EINVAL;

	ret = raw_notifier_chain_register(&psr_ready_chain, nb);
	return ret;
}
EXPORT_SYMBOL_GPL(rockchip_drm_psr_ready_register_notifier);

int rockchip_drm_psr_ready_unregister_notifier(struct notifier_block *nb)
{
	int ret = 0;

	if (!nb)
		return -EINVAL;

	ret = raw_notifier_chain_unregister(&psr_ready_chain, nb);
	return ret;
}
EXPORT_SYMBOL_GPL(rockchip_drm_psr_ready_unregister_notifier);

int rockchip_psr_ready_wait(void)
{
	int ret;

	ret = raw_notifier_call_chain(&psr_ready_chain, 0, 0);
	if (ret == NOTIFY_BAD)
		return -ETIMEDOUT;

	return 0;
}
EXPORT_SYMBOL_GPL(rockchip_psr_ready_wait);
