# SPDX-License-Identifier: GPL-2.0

ccflags-y += -I$(srctree)/drivers/misc/mediatek/include/
ccflags-y += -I$(srctree)/drivers/remoteproc/vcp
ccflags-y += -I$(srctree)/drivers/remoteproc/vcp/include

ifneq ($(wildcard $(srctree)/$(src)/mtk-vmm-notifier-mt8196.c),)
obj-$(CONFIG_MTK_VMM_NOTIFIER) += mtk-vmm-notifier-mt8196.o
endif
