#
# Copyright (C) 2019 MediaTek Inc.
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License version 2 as
# published by the Free Software Foundation.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
# GNU General Public License for more details.
#

ccflags-y += -I$(srctree)/drivers/soc/mediatek/include/mt-plat/
ccflags-y += -I$(srctree)/drivers/soc/mediatek/apusys/power/3.0/inc/
ccflags-y += -I$(srctree)/drivers/soc/mediatek/apusys/power/3.0/inc/platform/
obj-$(CONFIG_MTK_APUSYS_SUPPORT) += power/

obj-$(CONFIG_MTK_APUSYS_PM) += mtk_apu_pm.o
obj-$(CONFIG_MTK_APUSYS_SUPPORT) += mtk_apu_hw_logger.o
obj-$(CONFIG_MTK_APUSYS_SUPPORT) += mtk_apu_mdw.o

# assign value
UTIL_DIR = util

# declare apusys version
APUSYS_VERSION_MIDWARE = 2.0

# middleware makefile
ccflags-y += -I$(srctree)/drivers/soc/mediatek/apusys/midware/$(APUSYS_VERSION_MIDWARE)/
ccflags-y += -I$(srctree)/drivers/soc/mediatek/apusys/midware/$(APUSYS_VERSION_MIDWARE)/rv/
ccflags-y += -I$(srctree)/drivers/soc/mediatek/apusys/$(UTIL_DIR)/

# ccflags-y += -I$(srctree)/include/linux/remoteproc/mediatek_apusys/

mtk_apu_mdw-objs += midware/$(APUSYS_VERSION_MIDWARE)/mdw_mem_drv.o
mtk_apu_mdw-objs += midware/$(APUSYS_VERSION_MIDWARE)/mdw_mem_rsc.o
mtk_apu_mdw-objs += midware/$(APUSYS_VERSION_MIDWARE)/mdw_mem.o
mtk_apu_mdw-objs += midware/$(APUSYS_VERSION_MIDWARE)/mdw_mem_dma.o
mtk_apu_mdw-objs += midware/$(APUSYS_VERSION_MIDWARE)/mdw_mem_pool.o
mtk_apu_mdw-objs += midware/$(APUSYS_VERSION_MIDWARE)/mdw_drv.o
mtk_apu_mdw-objs += midware/$(APUSYS_VERSION_MIDWARE)/mdw_ctx.o
mtk_apu_mdw-objs += midware/$(APUSYS_VERSION_MIDWARE)/mdw_dev.o
mtk_apu_mdw-objs += midware/$(APUSYS_VERSION_MIDWARE)/mdw_ioctl.o
# john temp mark due to 8195 cros no this path, and this will call reviser api
# apusys-objs += midware/$(APUSYS_VERSION_MIDWARE)/mdw_mem_aram.o
# apusys-objs += midware/$(APUSYS_VERSION_MIDWARE)/mdw_import.o
mtk_apu_mdw-objs += midware/$(APUSYS_VERSION_MIDWARE)/mdw_cmd.o
mtk_apu_mdw-objs += midware/$(APUSYS_VERSION_MIDWARE)/mdw_cmn.o
mtk_apu_mdw-objs += midware/$(APUSYS_VERSION_MIDWARE)/mdw_hs.o
mtk_apu_mdw-objs += midware/$(APUSYS_VERSION_MIDWARE)/mdw_sysfs.o
mtk_apu_mdw-objs += midware/$(APUSYS_VERSION_MIDWARE)/mdw_dbg.o
mtk_apu_mdw-objs += midware/$(APUSYS_VERSION_MIDWARE)/mdw_util.o
mtk_apu_mdw-objs += midware/$(APUSYS_VERSION_MIDWARE)/rv/mdw_rv.o
mtk_apu_mdw-objs += midware/$(APUSYS_VERSION_MIDWARE)/rv/mdw_rv_cmd.o
mtk_apu_mdw-objs += midware/$(APUSYS_VERSION_MIDWARE)/rv/mdw_rv_cmd_v3.o
mtk_apu_mdw-objs += midware/$(APUSYS_VERSION_MIDWARE)/rv/mdw_rv_dev.o
# john tmp mark due to cros build fail
# mtk_apu_mdw-objs += midware/$(APUSYS_VERSION_MIDWARE)/rv/mdw_rv_tag.o

mtk_apu_mdw-$(CONFIG_FTRACE) += $(UTIL_DIR)/apusys_trace.o
mtk_apu_mdw-objs += $(UTIL_DIR)/apu_bmap.o
