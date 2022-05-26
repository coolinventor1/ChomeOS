/* SPDX-License-Identifier: GPL-2.0 */
#ifndef __LINUX_RESET_MEDIATEK_SYSCLK_H__
#define __LINUX_RESET_MEDIATEK_SYSCLK_H__

int mtk_reset_init_with_node(struct device_node *np, const char *name);
void mtk_rst_remove_with_node(struct device_node *np, const char *name);

#endif /* __LINUX_RESET_MEDIATEK_SYSCLK_H__ */
